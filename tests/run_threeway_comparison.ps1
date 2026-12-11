#requires -Version 7.0
param(
    [ValidateRange(64, 1048576)][int]$Count = 4096,
    [ValidateScript({ $_ -ge 6 -and $_ -le 60 -and $_ % 6 -eq 0 })][int]$Samples = 12,
    [ValidateScript({ [double]::IsFinite($_) -and $_ -ge 1 -and $_ -le 200 })][double]$MinSampleMs = 12,
    [int]$Cpu = 2,
    [string]$Mingw = '',
    [string]$OutputDirectory = 'build/threeway-comparison'
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$comparisonRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
Push-Location -LiteralPath $comparisonRoot
try {
    foreach ($dependency in @(
        @{ header = 'tests/third_party/glm/glm/glm.hpp'; script = 'tests/clone_glm.py' },
        @{ header = 'tests/third_party/DirectXMath/Inc/DirectXMath.h'; script = 'tests/clone_directxmath.py' }
    )) {
        if (-not (Test-Path -LiteralPath $dependency.header)) {
            throw "Missing $($dependency.header). Run $($dependency.script) first."
        }
    }
    $comparisonOutput = if ([IO.Path]::IsPathRooted($OutputDirectory)) {
        [IO.Path]::GetFullPath($OutputDirectory)
    } else { [IO.Path]::GetFullPath((Join-Path $comparisonRoot $OutputDirectory)) }
    New-Item -ItemType Directory -Path $comparisonOutput -Force | Out-Null

    function Invoke-ComparisonXmake {
        param([string[]]$Arguments, [string]$LogName)
        $comparisonLog = Join-Path $comparisonOutput $LogName
        & xmake @Arguments *> $comparisonLog
        if ($LASTEXITCODE -ne 0) {
            Get-Content -LiteralPath $comparisonLog -Tail 45 | Write-Output
            throw "xmake failed; see $comparisonLog"
        }
    }

    Write-Output 'Configuring the Release three-library comparison'
    $comparisonConfig = @('f', '-m', 'release')
    if ($Mingw) {
        $comparisonConfig += '--toolchain=mingw'
        $comparisonConfig += '--mingw=' + $Mingw
    }
    Invoke-ComparisonXmake -Arguments $comparisonConfig -LogName 'release-config.log'

    # Prepare all explicit targets so compile_commands never visits an unscanned
    # test or benchmark target, including on a fresh build directory.
    Write-Output 'Building all targets, then running Release regression tests'
    Invoke-ComparisonXmake -Arguments @('build', '-v', '--all') -LogName 'benchmark-build.log'
    Invoke-ComparisonXmake -Arguments @('test', '-v') -LogName 'release-tests.log'
    Get-Content -LiteralPath (Join-Path $comparisonOutput 'release-tests.log') |
        Select-String -Pattern 'checks,|tests passed' | ForEach-Object { $_.Line }

    Invoke-ComparisonXmake -Arguments @('project', '-k', 'compile_commands', '-t', 'benchmark_threeway', $comparisonOutput) -LogName 'compile-commands.log'
    $comparisonDatabase = Get-Content -Raw -LiteralPath (Join-Path $comparisonOutput 'compile_commands.json') | ConvertFrom-Json
    $comparisonCommands = @(foreach ($sourceName in @('benchmark_threeway.cpp', 'benchmark_platform.cpp')) {
        $entries = @($comparisonDatabase | Where-Object { [IO.Path]::GetFileName($_.file) -eq $sourceName })
        if ($entries.Count -eq 0) { throw "Compilation database has no entry for $sourceName" }
        $entries
    })
    $comparisonTargetJson = (& xmake show -t benchmark_threeway --format=json) -join "`n"
    if ($LASTEXITCODE -ne 0) { throw 'Cannot resolve benchmark_threeway executable' }
    $comparisonTarget = ($comparisonTargetJson | ConvertFrom-Json).targetfile
    $comparisonExecutable = if ([IO.Path]::IsPathRooted($comparisonTarget)) {
        [IO.Path]::GetFullPath($comparisonTarget)
    } else { [IO.Path]::GetFullPath((Join-Path $comparisonRoot $comparisonTarget)) }
    if (-not (Test-Path -LiteralPath $comparisonExecutable -PathType Leaf)) {
        throw "Benchmark executable not found: $comparisonExecutable"
    }
    $comparisonCsv = Join-Path $comparisonOutput 'results.csv'
    $comparisonRaw = Join-Path $comparisonOutput 'samples.csv'
    $comparisonEnvironment = Join-Path $comparisonOutput 'benchmark-environment.txt'
    $comparisonMinMs = $MinSampleMs.ToString([Globalization.CultureInfo]::InvariantCulture)
    Write-Output 'Running serial, pinned samples with all six library orders balanced'
    & $comparisonExecutable --count $Count --samples $Samples --min-ms $comparisonMinMs `
        --cpu $Cpu --raw-output $comparisonRaw > $comparisonCsv 2> $comparisonEnvironment
    if ($LASTEXITCODE -ne 0) {
        Get-Content -LiteralPath $comparisonEnvironment | Write-Output
        throw 'The benchmark failed verification or execution; no successful comparison is reported.'
    }

    $comparisonRows = @(Import-Csv -LiteralPath $comparisonCsv)
    if ($comparisonRows.Count -eq 0) { throw 'No performance rows were produced' }
    $comparisonCpuName = [Runtime.InteropServices.RuntimeInformation]::ProcessArchitecture.ToString()
    if ($IsWindows) {
        $comparisonCpuName = (Get-ItemProperty -LiteralPath `
            'HKLM:\HARDWARE\DESCRIPTION\System\CentralProcessor\0' -Name ProcessorNameString).ProcessorNameString.Trim()
    } elseif (Test-Path -LiteralPath '/proc/cpuinfo') {
        $comparisonCpuLine = Get-Content -LiteralPath '/proc/cpuinfo' |
            Select-String -Pattern '^model name\s*:' | Select-Object -First 1
        if ($comparisonCpuLine) { $comparisonCpuName = ($comparisonCpuLine.Line -split ':', 2)[1].Trim() }
    }
    $comparisonSourceFiles = @(Get-ChildItem -LiteralPath 'm3' -Recurse -Filter '*.cppm') +
        @(Get-ChildItem -LiteralPath 'tests' -Filter '*.cpp') +
        @(Get-ChildItem -LiteralPath 'tests/support' -File | Where-Object Extension -in '.hpp', '.cpp', '.cppm') +
        @(Get-Item -LiteralPath 'tests/run_threeway_comparison.ps1', 'tests/xmake.lua', 'xmake.lua', 'm3/xmake.lua', 'mcpp.toml')
    $comparisonSourceHashes = @($comparisonSourceFiles | ForEach-Object { [pscustomobject]@{
        path = [IO.Path]::GetRelativePath($comparisonRoot, $_.FullName)
        sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
    } })
    [ordered]@{
        timestamp = (Get-Date -Format o)
        cpu = $comparisonCpuName
        os = [Runtime.InteropServices.RuntimeInformation]::OSDescription
        m3_git_head = (& git rev-parse HEAD).Trim()
        m3_worktree_status = @(& git status --short)
        glm_git_head = (& git -C tests/third_party/glm rev-parse HEAD).Trim()
        glm_origin = (& git -C tests/third_party/glm remote get-url origin).Trim()
        glm_worktree_status = @(& git -C tests/third_party/glm status --short)
        directxmath_git_head = (& git -C tests/third_party/DirectXMath rev-parse HEAD).Trim()
        directxmath_origin = (& git -C tests/third_party/DirectXMath remote get-url origin).Trim()
        directxmath_worktree_status = @(& git -C tests/third_party/DirectXMath status --short)
        benchmark_environment = @(Get-Content -LiteralPath $comparisonEnvironment)
        compile_commands = $comparisonCommands
        source_sha256 = $comparisonSourceHashes
        count = $Count
        samples = $Samples
        minimum_sample_ms = $MinSampleMs
        performance_cases = $comparisonRows.Count
    } | ConvertTo-Json -Depth 9 | Set-Content -LiteralPath (Join-Path $comparisonOutput 'environment.json') -Encoding utf8

    $comparisonSummary = [Collections.Generic.List[string]]::new()
    $comparisonSummary.Add('# M3 / GLM / DirectXMath comparison')
    $comparisonSummary.Add('')
    $comparisonSummary.Add("CPU: $comparisonCpuName")
    $comparisonSummary.Add('')
    $comparisonSummary.Add('Times are median nanoseconds per object in a batch. M3/reference > 1 means M3 took longer. The six library execution orders occur equally often.')
    $comparisonSummary.Add('')
    $comparisonSummary.Add('| Case | M3 ns | GLM ns | DirectXMath ns | M3/GLM | M3/DirectXMath |')
    $comparisonSummary.Add('|---|---:|---:|---:|---:|---:|')
    foreach ($comparisonRow in $comparisonRows) {
        $comparisonSummary.Add([string]::Format([Globalization.CultureInfo]::InvariantCulture,
            '| {0} | {1:F3} | {2:F3} | {3:F3} | {4:F2} | {5:F2} |',
            $comparisonRow.case, [double]$comparisonRow.m3_median_ns, [double]$comparisonRow.glm_median_ns,
            [double]$comparisonRow.directxmath_median_ns, [double]$comparisonRow.m3_over_glm,
            [double]$comparisonRow.m3_over_directxmath))
    }
    $comparisonSummary.Add('')
    $comparisonSummary.Add('GLM_FORCE_PURE and _XM_NO_INTRINSICS_ select scalar library backends. Compiler auto-vectorization remains enabled with the recorded Release flags.')
    $comparisonSummary.Add('')
    $comparisonSummary.Add('These measurements use native library storage: M3 and GLM use packed float vectors, while DirectXMath uses a four-lane XMVECTOR even for 2D/3D operations. Record size and alignment are reported in benchmark-environment.txt; different memory traffic is part of this workload.')
    $comparisonSummary.Add('')
    $comparisonSummary.Add('Input conversion, matrix transposition, result verification, allocation and checksum reduction are outside timing. DirectXMath matrix inputs are prepared for its row-vector convention, with multiplication order adjusted accordingly. Only 4x4 matrix operations have three-library results.')
    $comparisonSummary.Add('')
    $comparisonSummary.Add('Inverse cases use strictly diagonally dominant inputs. multiply_precomputed_inverse_right/left time multiplication only: GLM generates a shared inverse before timing. Component division is element-wise, not inverse-based matrix division.')
    $comparisonSummary.Add('')
    $comparisonSummary.Add('Results are local microbenchmarks for the recorded compiler, layout and input distribution, not application-level speed measurements.')
    $comparisonSummary | Set-Content -LiteralPath (Join-Path $comparisonOutput 'summary.md') -Encoding utf8
    Write-Output "Completed $($comparisonRows.Count) performance cases. Results: $comparisonOutput"
} finally {
    Pop-Location
}
