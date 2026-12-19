# ============================================================================
# tools/benchmark_build.ps1 -- quick local compile-cache benchmark.
#
# Measures (1) warm test-cache preparation, (2) one test module compiled
# against the shared PCH, and (3) a focused Core header versus the aggregate
# widgets header in clean, PCH-free compilations. Results are written as JSON
# under build\cmake\benchmarks\latest.json (ignored build output).
# ============================================================================
[CmdletBinding()]
param(
    [string]$VsRoot = '',
    [ValidateSet('x64', 'x86')] [string]$Platform = 'x64',
    [ValidateSet('Release', 'Debug')] [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$sourceRoot = Join-Path $root 'src'
$include = Join-Path $sourceRoot 'include'
$tests = Join-Path $sourceRoot 'tests'
$probeCore = Join-Path $tests 'benchmarks\core_probe.cpp'
$probeWidgets = Join-Path $tests 'benchmarks\widgets_probe.cpp'
$outDir = Join-Path $root "build\cmake\benchmarks"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

. (Join-Path $PSScriptRoot 'vs_tools.ps1')
$vcvars = Resolve-VcVars $VsRoot $Platform

$cachedWatch = [System.Diagnostics.Stopwatch]::StartNew()
$runArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', (Join-Path $PSScriptRoot 'run_tests.ps1'))
if ($VsRoot) { $runArgs += @('-VsRoot', $VsRoot) }
$runArgs += @('-Platform', $Platform, '-Configuration', $Configuration, '-BuildOnly')
$prepOutput = & powershell @runArgs 2>&1
$cachedCode = $LASTEXITCODE
$cachedWatch.Stop()
if ($cachedCode -ne 0) {
    $prepOutput | ForEach-Object { Write-Host $_ }
    throw "test-cache preparation failed (exit $cachedCode)"
}

$pch = Join-Path $root "temp\test-cache\$Platform\$Configuration\test_pch.pch"
$pchObj = Join-Path $root "temp\test-cache\$Platform\$Configuration\test_pch.obj"
$stamp = Join-Path $root "temp\test-cache\$Platform\$Configuration\test_signals.sha256"
if (-not (Test-Path -LiteralPath $pch) -or -not (Test-Path -LiteralPath $pchObj)) {
    throw 'Shared test PCH is missing; run tools\run_tests.ps1 -BuildOnly first.'
}
$benchDir = Join-Path $root 'temp\benchmarks'
New-Item -ItemType Directory -Force -Path $benchDir | Out-Null
$configFlags = if ($Configuration -eq 'Debug') {
    '/D_DEBUG /DZufyUI_DEBUG /Od /Z7 /RTC1 /MDd'
} else {
    '/DNDEBUG /O2 /Oi /Gy /MD'
}
$src = Join-Path $tests 'modules\test_signals.cpp'
$obj = Join-Path $benchDir 'test_signals.obj'
$log = Join-Path $benchDir 'single-module.log'
$cl = "/nologo /c /std:c++20 /EHsc /bigobj /W3 /permissive- /utf-8 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS $configFlags " +
    "/I`"$include`" /I`"$tests`" /Yu`"test_pch.h`" /Fp`"$pch`" /Fo`"$obj`" `"$src`""
$moduleWatch = [System.Diagnostics.Stopwatch]::StartNew()
cmd /c "`"$vcvars`" >nul 2>&1 && cl $cl >`"$log`" 2>&1"
$moduleCode = $LASTEXITCODE
$moduleWatch.Stop()
if ($moduleCode -ne 0) { Get-Content -LiteralPath $log | ForEach-Object { Write-Host $_ }; exit $moduleCode }

function Invoke-CleanCompile([string]$source, [string]$object, [string]$compileLog) {
    foreach ($path in @($object, $compileLog)) {
        if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Force }
    }
    $compileLine = "/nologo /c /std:c++20 /EHsc /bigobj /W3 /permissive- /utf-8 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS $configFlags " +
        "/I`"$include`" /Fo`"$object`" `"$source`""
    $watch = [System.Diagnostics.Stopwatch]::StartNew()
    cmd /c "`"$vcvars`" >nul 2>&1 && cl $compileLine >`"$compileLog`" 2>&1"
    $code = $LASTEXITCODE
    $watch.Stop()
    if ($code -ne 0) {
        Get-Content -LiteralPath $compileLog | ForEach-Object { Write-Host $_ }
        exit $code
    }
    return [int]$watch.ElapsedMilliseconds
}

$coreProbeMs = Invoke-CleanCompile $probeCore (Join-Path $benchDir 'core_probe.obj') (Join-Path $benchDir 'core-probe.log')
$widgetsProbeMs = Invoke-CleanCompile $probeWidgets (Join-Path $benchDir 'widgets_probe.obj') (Join-Path $benchDir 'widgets-probe.log')
$ratioPercent = if ($widgetsProbeMs -gt 0) {
    [Math]::Round((1.0 - ($coreProbeMs / [double]$widgetsProbeMs)) * 100.0, 1)
} else {
    0.0
}

$report = [ordered]@{
    timestamp = (Get-Date).ToString('o')
    platform = $Platform
    configuration = $Configuration
    warm_test_prepare_ms = [int]$cachedWatch.ElapsedMilliseconds
    pch_backed_module_compile_ms = [int]$moduleWatch.ElapsedMilliseconds
    clean_core_probe_ms = $coreProbeMs
    clean_widgets_aggregate_probe_ms = $widgetsProbeMs
    core_vs_widgets_time_reduction_percent = $ratioPercent
    pch_bytes = (Get-Item -LiteralPath $pch).Length
}
$json = $report | ConvertTo-Json
Set-Content -LiteralPath (Join-Path $outDir 'latest.json') -Value $json -Encoding ASCII
Write-Host $json
exit 0
