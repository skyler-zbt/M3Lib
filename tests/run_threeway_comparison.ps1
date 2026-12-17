#requires -Version 7.0
param(
    [ValidateRange(64, 1048576)][int]$Count = 4096,
    [ValidateScript({ $_ -ge 6 -and $_ -le 60 -and $_ % 6 -eq 0 })][int]$Samples = 12,
    [ValidateScript({ [double]::IsFinite($_) -and $_ -ge 1 -and $_ -le 200 })][double]$MinSampleMs = 12,
    [ValidateRange(0, 2147483647)][int]$Cpu = 2,
    [string]$Mingw = '',
    [string]$OutputDirectory = 'build/threeway-comparison'
)

. "$PSScriptRoot/support/benchmark_comparison.ps1"
Invoke-BenchmarkComparison -Target benchmark_threeway -Count $Count -Samples $Samples `
    -MinSampleMs $MinSampleMs -Cpu $Cpu -Mingw $Mingw -OutputDirectory $OutputDirectory
