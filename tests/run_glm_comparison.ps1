#requires -Version 7.0
param(
    [ValidateRange(64, 1048576)][int]$Count = 4096,
    [ValidateScript({ $_ -ge 3 -and $_ -le 15 -and $_ % 2 -ne 0 })][int]$Samples = 7,
    [ValidateScript({ [double]::IsFinite($_) -and $_ -ge 1 -and $_ -le 200 })][double]$MinSampleMs = 12,
    [ValidateRange(0, 2147483647)][int]$Cpu = 2,
    [ValidateSet('m3', 'glm')][string]$First = 'm3',
    [string]$Mingw = '',
    [string]$OutputDirectory = 'build/glm-comparison'
)

. "$PSScriptRoot/support/benchmark_comparison.ps1"
Invoke-BenchmarkComparison -Target benchmark_glm -Count $Count -Samples $Samples `
    -MinSampleMs $MinSampleMs -Cpu $Cpu -Mingw $Mingw -OutputDirectory $OutputDirectory -First $First
