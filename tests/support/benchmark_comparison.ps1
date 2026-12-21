# Shared by run_glm_comparison.ps1 and run_threeway_comparison.ps1.
function Get-BenchmarkCases {
    param([bool]$Threeway)

    foreach ($dimension in 2..4) {
        foreach ($op in 'add', 'subtract', 'multiply', 'divide', 'scalar_divide',
                 'dot', 'length', 'distance', 'normalize') {
            "vec$dimension/$op"
        }
    }
    if (!$Threeway) { 'vec3/add_into' }
    'vec3/cross', 'vec3/reflect', 'vec3/refract'
    if (!$Threeway) { 'vec4/chain' }
    'vec4/mix', 'vec4/clamp'
    if (!$Threeway) {
        'vec4/mod', 'vec4/smoothstep', 'vec4/sin', 'vec4/atan2', 'vec4/pow', 'vec4/exp', 'vec4/log'
    }
    'vec4/sqrt'
    foreach ($dimension in 2..4) {
        if ($Threeway -and $dimension -ne 4) { continue }
        foreach ($op in 'add', 'multiply', 'component_multiply', 'component_divide', 'inverse', 'try_inverse',
                 'multiply_precomputed_inverse_right', 'multiply_precomputed_inverse_left',
                 'matrix_vector', 'vector_matrix') {
            "mat$dimension/$op"
        }
    }
    'mat4/projective_point', 'mat4/direction'
}

function Read-BenchmarkMetric {
    param($Row, [string]$Name)

    $n = 0.0
    if (![double]::TryParse($Row.$Name, [Globalization.NumberStyles]::Float,
            [Globalization.CultureInfo]::InvariantCulture, [ref]$n) -or ![double]::IsFinite($n)) {
        throw "Missing or invalid $Name for $($Row.case)"
    }
    $n
}

function Assert-BenchmarkResults {
    param([array]$Rows, [array]$Raw, [int]$Count, [int]$Samples, [bool]$Threeway, [string]$First)

    $cases = @(Get-BenchmarkCases $Threeway)
    if ($Rows.Count -ne $cases.Count -or $Raw.Count -ne ($cases.Count * $Samples)) {
        throw "Expected $($cases.Count) cases and $Samples samples per case"
    }
    $libraries = @('m3', 'glm')
    $orderColumn = 'order'
    $orders = @('M3-first', 'GLM-first')
    if ($Threeway) {
        $libraries += 'directxmath'
        $orderColumn = 'order_0_M3_1_GLM_2_DX'
        $orders = @('012', '120', '201', '210', '102', '021')
    } elseif ($First -eq 'glm') {
        [array]::Reverse($orders)
    }

    for ($i = 0; $i -lt $cases.Count; ++$i) {
        $name = $cases[$i]
        $row = $Rows[$i]
        $repetitions = [int]$row.repetitions
        if ($row.case -cne $name -or $row.objects -cne "$Count" -or $row.samples -cne "$Samples" -or
            $row.repetitions -cne "$repetitions" -or $repetitions -lt 1 -or $repetitions -gt 16777216 -or
            ($repetitions -band ($repetitions - 1)) -ne 0) {
            throw "Unexpected case or configuration at row $i (expected $name)"
        }
        $batch = $Raw[($i * $Samples)..(($i + 1) * $Samples - 1)]
        for ($j = 0; $j -lt $Samples; ++$j) {
            $sample = $batch[$j]
            if ($sample.case -cne $name -or $sample.sample -cne "$j" -or
                $sample.$orderColumn -cne $orders[$j % $orders.Count]) {
                throw "Unexpected case, index or execution order for $name sample $j"
            }
        }
        foreach ($lib in $libraries) {
            $times = @(foreach ($sample in $batch) { Read-BenchmarkMetric $sample "$($lib)_ns" })
            [array]::Sort($times)
            $median = ($times[($Samples - 1) -shr 1] + $times[$Samples -shr 1]) / 2
            if ($times[0] -le 0 -or (Read-BenchmarkMetric $row "$($lib)_min_ns") -ne $times[0] -or
                (Read-BenchmarkMetric $row "$($lib)_median_ns") -ne $median -or
                (Read-BenchmarkMetric $row "$($lib)_max_ns") -ne $times[-1]) {
                throw "Statistics disagree with raw samples for $name ($lib)"
            }
            $null = Read-BenchmarkMetric $row "$($lib)_checksum"
            if ($lib -ne 'glm') {
                $scaled = Read-BenchmarkMetric $row "$($lib)_max_scaled_error"
                if ($scaled -lt 0 -or $scaled -gt 64 / 8388608) { throw "Verification error for $name ($lib)" }
            }
            if ($lib -ne 'm3') {
                $ratio = Read-BenchmarkMetric $row "m3_over_$lib"
                if ($ratio -ne (Read-BenchmarkMetric $row 'm3_median_ns') / $median) {
                    throw "Incorrect M3/$lib ratio for $name"
                }
            }
        }
    }
}

function Get-BenchmarkRepository {
    param([string]$Path)

    $root = (Get-Item -LiteralPath $Path).FullName
    $repo = @{ head = 'unknown'; origin = 'unknown'; status = @() }
    if ((Test-Path -LiteralPath (Join-Path $root '.git')) -and (Get-Command git -ErrorAction SilentlyContinue)) {
        $top = & git -C $root rev-parse --show-toplevel 2>$null
        if ($LASTEXITCODE -eq 0 -and [IO.Path]::GetRelativePath($root, $top) -eq '.') {
            $head = & git -C $root rev-parse --verify HEAD 2>$null
            if ($LASTEXITCODE -eq 0) { $repo.head = $head }
            $origin = & git -C $root remote get-url origin 2>$null
            if ($LASTEXITCODE -eq 0) {
                # Do not copy userinfo, query parameters or local paths into shared reports.
                $repo.origin = 'custom'
                if ($origin -match '^https?://' -and [Uri]::IsWellFormedUriString($origin, 'Absolute')) {
                    $uri = [Uri]$origin
                    $repo.origin = $uri.Scheme + '://' + $uri.Authority + $uri.AbsolutePath
                }
            }
            $repo.status = @(& git -C $root status --short)
            if ($LASTEXITCODE -ne 0) { throw "Cannot read Git status for $root" }
        }
    }
    $repo
}

function Get-BenchmarkCpu {
    if ($IsWindows) {
        $key = 'HKLM:\HARDWARE\DESCRIPTION\System\CentralProcessor\0'
        return (Get-ItemProperty -LiteralPath $key -Name ProcessorNameString).ProcessorNameString.Trim()
    }
    if (Test-Path -LiteralPath '/proc/cpuinfo') {
        $line = Get-Content -LiteralPath '/proc/cpuinfo' |
            Select-String -Pattern '^model name\s*:' | Select-Object -First 1
        if ($line) { return ($line.Line -split ':', 2)[1].Trim() }
    }
    [Runtime.InteropServices.RuntimeInformation]::ProcessArchitecture.ToString()
}

function Invoke-ComparisonXmake {
    param([string]$Log, [string[]]$Arguments)

    & xmake @Arguments *> $Log
    if ($LASTEXITCODE -ne 0) {
        Get-Content -LiteralPath $Log -Tail 45 | Write-Output
        throw "xmake failed. See $Log"
    }
}

function Invoke-BenchmarkComparison {
    param([ValidateSet('benchmark_glm', 'benchmark_threeway')][string]$Target,
          [int]$Count, [int]$Samples, [double]$MinSampleMs, [int]$Cpu, [string]$Mingw,
          [string]$OutputDirectory, [string]$First)

    $ErrorActionPreference = 'Stop'
    $PSNativeCommandUseErrorActionPreference = $false
    $threeway = $Target -eq 'benchmark_threeway'
    $root = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
    Push-Location -LiteralPath $root
    try {
        $glmPath = 'tests/third_party/glm'
        $dxPath = 'tests/third_party/DirectXMath'
        foreach ($header in "$glmPath/glm/glm.hpp", "$dxPath/Inc/DirectXMath.h", "$dxPath/Inc/DirectXMathVector.inl") {
            if (!(Test-Path -LiteralPath $header -PathType Leaf)) {
                throw "Missing $header. Run tests/clone_glm.py and tests/clone_directxmath.py first."
            }
        }
        $base = [IO.Path]::GetFullPath($OutputDirectory, $root)
        $output = Join-Path $base ("{0:yyyyMMdd-HHmmss}-{1:N}" -f (Get-Date), [guid]::NewGuid())
        New-Item -ItemType Directory -Path $output | Out-Null
        Write-Output "Saving $Target run in $output"

        $modes = if ($threeway) { 'release' } else { 'debug', 'release' }
        foreach ($mode in $modes) {
            $options = @('f', '-m', $mode)
            if ($Mingw) { $options += '--toolchain=mingw', "--mingw=$Mingw" }
            Invoke-ComparisonXmake "$output/$mode-config.log" $options
            if ($mode -eq 'release') {
                # Refresh the module scans and capture the compile and link commands even on reruns.
                Invoke-ComparisonXmake "$output/benchmark-build.log" @('build', '-v', '-r', '--all')
            }
            Invoke-ComparisonXmake "$output/$mode-tests.log" @('test', '-v')
            Get-Content -LiteralPath "$output/$mode-tests.log" |
                Select-String -Pattern 'checks,|tests passed' | ForEach-Object { $_.Line }
        }

        Invoke-ComparisonXmake "$output/compile-commands.log" @('project', '-k', 'compile_commands', '-t', $Target, $output)
        $database = Get-Content -Raw -LiteralPath "$output/compile_commands.json" | ConvertFrom-Json
        $sources = @("$Target.cpp", 'benchmark_platform.cpp', 'glm_reference.cppm', 'reference_checks.cppm')
        if ($threeway) { $sources += 'directxmath_reference.cppm' }
        $commands = @(foreach ($source in $sources) {
            $entries = @($database | Where-Object { [IO.Path]::GetFileName($_.file) -eq $source })
            if (!$entries.Count -and $source.EndsWith('.cpp')) { throw "Missing compile command for $source" }
            # Xmake can include the same module for every regression target.
            $matching = @($entries | Where-Object {
                ($_.arguments -join ' ') -match "[\\/]$Target[\\/]" -or $_.command -match "[\\/]$Target[\\/]"
            })
            if ($matching.Count) { $matching } else { $entries }
        })
        $compiler = 'unknown'
        if ($commands[0].arguments) {
            $tool = $commands[0].arguments[0]
            $version = & $tool --version 2>&1
            if ($LASTEXITCODE -eq 0) { $compiler = @($version)[0].ToString() }
        }

        $targetJson = (& xmake show -t $Target --format=json) -join [Environment]::NewLine
        if ($LASTEXITCODE -ne 0) { throw "Cannot resolve $Target executable" }
        $targetJson | Set-Content -LiteralPath "$output/target.json" -Encoding utf8
        $exe = [IO.Path]::GetFullPath(($targetJson | ConvertFrom-Json).targetfile, $root)
        if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Missing benchmark executable $exe" }

        $argsList = @('--count', $Count, '--samples', $Samples, '--cpu', $Cpu,
            '--min-ms', $MinSampleMs.ToString([Globalization.CultureInfo]::InvariantCulture),
            '--raw-output', (Join-Path $output 'samples.csv'))
        if (!$threeway) { $argsList += '--first', $First.ToLowerInvariant() }
        & $exe @argsList > "$output/results.csv" 2> "$output/benchmark-environment.txt"
        if ($LASTEXITCODE -ne 0) {
            Get-Content -LiteralPath "$output/benchmark-environment.txt" | Write-Output
            throw 'The benchmark failed verification or execution.'
        }
        $rows = @(Import-Csv -LiteralPath "$output/results.csv")
        $raw = @(Import-Csv -LiteralPath "$output/samples.csv")
        Assert-BenchmarkResults $rows $raw $Count $Samples $threeway $First

        $cpuName = Get-BenchmarkCpu
        $m3 = Get-BenchmarkRepository $root
        $glm = Get-BenchmarkRepository $glmPath
        $dx = Get-BenchmarkRepository $dxPath
        $files = @(Get-ChildItem -LiteralPath 'm3', 'tests/support' -Recurse -File |
                Where-Object Extension -in '.cpp', '.cppm', '.hpp', '.lua', '.ps1') +
            @(Get-ChildItem -LiteralPath "$glmPath/glm", "$dxPath/Inc" -Recurse -File) +
            @(Get-ChildItem -LiteralPath 'tests' -File | Where-Object Extension -in '.cpp', '.ps1', '.lua') +
            @(Get-Item -LiteralPath 'xmake.lua', 'mcpp.toml')
        $hashes = @(foreach ($file in $files) {
            [pscustomobject]@{
                path = [IO.Path]::GetRelativePath($root, $file.FullName)
                sha256 = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
            }
        })
        [ordered]@{
            timestamp = (Get-Date -Format o)
            cpu = $cpuName
            os = [Runtime.InteropServices.RuntimeInformation]::OSDescription
            compiler = $compiler
            m3_git_head = $m3.head
            m3_worktree_status = $m3.status
            glm_git_head = $glm.head
            glm_origin = $glm.origin
            glm_worktree_status = $glm.status
            directxmath_git_head = $dx.head
            directxmath_origin = $dx.origin
            directxmath_worktree_status = $dx.status
            benchmark_environment = @(Get-Content -LiteralPath "$output/benchmark-environment.txt")
            benchmark_arguments = $argsList
            benchmark_sha256 = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
            compile_commands = $commands
            source_sha256 = $hashes
            count = $Count
            samples = $Samples
            minimum_sample_ms = $MinSampleMs
            performance_cases = $rows.Count
        } | ConvertTo-Json -Depth 9 | Set-Content -LiteralPath "$output/environment.json" -Encoding utf8

        $summary = @(
            if ($threeway) { '# M3 / GLM / DirectXMath' } else { '# M3 / GLM' }
            ''
            "$cpuName · $compiler"
            ''
            "Each time is the median nanoseconds per object for batches of $Count objects over $Samples samples."
            'A ratio above 1 means M3 took longer. See tests/BENCHMARKS.md for inputs and measurement limits.'
            'In try_inverse rows only M3 performs checked inversion. Reference libraries time ordinary inversion.'
            ''
            if ($threeway) {
                '| Case | M3 ns | GLM ns | DirectXMath ns | M3/GLM | M3/DirectXMath |'
                '|---|---:|---:|---:|---:|---:|'
            } else {
                '| Case | M3 ns | GLM ns | M3/GLM |'
                '|---|---:|---:|---:|'
            }
            foreach ($row in $rows) {
                $format = if ($threeway) { '| {0} | {1:F3} | {2:F3} | {3:F3} | {4:F2} | {5:F2} |' }
                          else { '| {0} | {1:F3} | {2:F3} | {4:F2} |' }
                [string]::Format([Globalization.CultureInfo]::InvariantCulture, $format,
                    $row.case, [double]$row.m3_median_ns, [double]$row.glm_median_ns,
                    [double]$row.directxmath_median_ns, [double]$row.m3_over_glm,
                    [double]$row.m3_over_directxmath)
            }
        )
        $summary | Set-Content -LiteralPath "$output/summary.tmp" -Encoding utf8
        [IO.File]::Move("$output/summary.tmp", "$output/summary.md")
        Write-Output "Completed $($rows.Count) performance cases in $output"
    } finally {
        Pop-Location
    }
}
