# ============================================================================
# tools/run_tests.ps1 -- module test build, shared PCH and parallel runner.
#
# USAGE
#   powershell -ExecutionPolicy Bypass -File tools/run_tests.ps1
#   ... -Suite flyout
#   ... -ListSuites
#   ... -BuildOnly
#   ... -ForceRebuild
#   ... -Configuration Debug
#   ... -Platform x86
#   ... -MaxParallel 4
#   ... -BuildParallel 4
#
# The expensive ZufyUI headers are compiled once into test_pch.pch per
# platform/configuration. Each src/tests/modules/test_*.cpp then compiles only
# its own test body and links its own executable. Executables are launched in
# parallel and each run keeps per-module stdout/stderr logs plus summary.txt
# Test EXEs live in build\tests\bin, PDBs in build\tests\symbols, logs in
# build\tests\logs and summaries in build\tests\results. Shared compile cache
# lives separately under temp\test-cache.
# ============================================================================
[CmdletBinding()]
param(
    [string]$VsRoot = '',
    [string]$Platform = 'x64',
    [ValidateSet('Release', 'Debug')] [string]$Configuration = 'Release',
    [string]$Suite = 'all',
    [switch]$ForceRebuild,
    [switch]$BuildOnly,
    [switch]$ListSuites,
    [int]$MaxParallel = 0,
    [int]$BuildParallel = 0
)

$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

$root = Split-Path -Parent $PSScriptRoot
$sourceRoot = Join-Path $root 'src'
$testsDir = Join-Path $sourceRoot 'tests'
$modulesDir = Join-Path $testsDir 'modules'
$includeDir = Join-Path $sourceRoot 'include'
$pchHeader = Join-Path $testsDir 'test_pch.h'
$pchSource = Join-Path $testsDir 'test_pch.cpp'
$harnessHeader = Join-Path $testsDir 'test_harness.h'
foreach ($required in @($modulesDir, $includeDir, $pchHeader, $pchSource, $harnessHeader)) {
    if (-not (Test-Path -LiteralPath $required)) { throw "Test input not found: $required" }
}
$moduleSources = @(Get-ChildItem -LiteralPath $modulesDir -File -Filter '*.cpp' | Sort-Object Name)
if ($moduleSources.Count -eq 0) { throw "No test modules found under $modulesDir" }

. (Join-Path $PSScriptRoot 'vs_tools.ps1')
$vcvars = Resolve-VcVars $VsRoot $Platform

$cacheRoot = Join-Path $root 'temp\test-cache'
$outDir = Join-Path $cacheRoot (Join-Path $Platform $Configuration)
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$runId = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + $PID
$testRoot = Join-Path $root 'build\tests'
$binDir = Join-Path $testRoot "bin\$Platform\$Configuration"
$symbolsDir = Join-Path $testRoot "symbols\$Platform\$Configuration"
$logsRoot = Join-Path $testRoot "logs\$Platform\$Configuration"
$resultRoot = Join-Path $testRoot "results\$Platform\$Configuration"
$helpersDir = Join-Path $testRoot 'helpers'
$runLogDir = Join-Path $logsRoot $runId
$compileLogDir = Join-Path $runLogDir 'compile'
$runResultDir = Join-Path $resultRoot $runId
New-Item -ItemType Directory -Force -Path $binDir, $symbolsDir, $runLogDir, $compileLogDir, $runResultDir, $helpersDir | Out-Null

function Get-Digest([string]$path) {
    return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash
}

function Get-CombinedHash([string]$text) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try {
        $bytes = $sha.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($text))
    } finally {
        $sha.Dispose()
    }
    return ([System.BitConverter]::ToString($bytes)).Replace('-', '').ToLowerInvariant()
}

$pchFile = Join-Path $outDir 'test_pch.pch'
$pchObj = Join-Path $outDir 'test_pch.obj'
$pchPdb = Join-Path $outDir 'test_pch.pdb'
$pchStamp = Join-Path $outDir 'pch.sha256'

$configFlags = if ($Configuration -eq 'Debug') {
    @('/D_DEBUG', '/DZufyUI_DEBUG', '/Od', '/Z7', '/RTC1', '/MDd')
} else {
    @('/DNDEBUG', '/O2', '/Oi', '/Gy', '/MD')
}
$commonFlags = @(
    '/nologo', '/std:c++20', '/EHsc', '/bigobj', '/W3', '/permissive-', '/utf-8',
    '/DUNICODE', '/D_UNICODE', '/DWIN32', '/D_WINDOWS'
) + $configFlags
$includeFlags = @("/I`"$includeDir`"", "/I`"$testsDir`"")
$libArgs = @(
    'user32.lib', 'gdi32.lib', 'ole32.lib', 'oleaut32.lib', 'shell32.lib',
    'shlwapi.lib', 'advapi32.lib', 'comdlg32.lib', 'uiautomationcore.lib'
)
$linkFlags = if ($Configuration -eq 'Debug') { @('/link', '/DEBUG', '/INCREMENTAL:NO') } else { @() }

# Shared PCH key: every library header, the PCH source/header, toolchain and
# compile flags. Runner-only edits and module test edits do not invalidate it.
$pchInputs = @()
foreach ($pattern in @('*.h', '*.hpp', '*.hh', '*.inl', '*.ixx')) {
    $pchInputs += Get-ChildItem -LiteralPath $includeDir -Recurse -File -Filter $pattern -ErrorAction SilentlyContinue
}
$pchInputs += Get-Item -LiteralPath $pchHeader, $pchSource
$pchInputs = @($pchInputs | Sort-Object FullName -Unique)
$vcvarsTicks = (Get-Item -LiteralPath $vcvars).LastWriteTimeUtc.Ticks
$pchMaterial = New-Object System.Collections.Generic.List[string]
$pchMaterial.Add("test-cache-v4|$Platform|$Configuration|$vcvars|$vcvarsTicks|" + ($commonFlags -join ','))
foreach ($file in $pchInputs) {
    $rel = $file.FullName.Substring($sourceRoot.Length).TrimStart('\')
    $pchMaterial.Add($rel + ':' + (Get-Digest $file.FullName))
}
$pchKey = Get-CombinedHash ($pchMaterial -join "`n")
$cachedPchKey = if (Test-Path -LiteralPath $pchStamp) { (Get-Content -LiteralPath $pchStamp -Raw).Trim() } else { '' }

function Invoke-Cl([string]$argumentLine, [string]$logPath) {
    $command = "`"$vcvars`" >nul 2>&1 && cl $argumentLine >`"$logPath`" 2>&1"
    cmd /c $command
    return $LASTEXITCODE
}

$buildClock = [System.Diagnostics.Stopwatch]::StartNew()
$pchCached = $false
if (-not $ForceRebuild -and (Test-Path -LiteralPath $pchFile) -and
    (Test-Path -LiteralPath $pchObj) -and $cachedPchKey -eq $pchKey) {
    $pchCached = $true
    Write-Host "[PCH] cache hit ($Platform|$Configuration)" -ForegroundColor DarkGray
} else {
    foreach ($stale in @($pchFile, $pchObj, $pchPdb, $pchStamp)) {
        if (Test-Path -LiteralPath $stale) { Remove-Item -LiteralPath $stale -Force }
    }
    $pchArgs = @()
    $pchArgs += $commonFlags
    $pchArgs += '/c'
    $pchArgs += $includeFlags
    $pchArgs += '/Yc"test_pch.h"'
    $pchArgs += ('/Fp"' + $pchFile + '"')
    $pchArgs += ('/Fo"' + $pchObj + '"')
    $pchArgs += ('"' + $pchSource + '"')
    $pchLog = Join-Path $compileLogDir 'test_pch.log'
    Write-Host "[PCH] compile shared headers ($Platform|$Configuration)" -ForegroundColor Cyan
    $pchCode = Invoke-Cl ($pchArgs -join ' ') $pchLog
    if ($pchCode -ne 0) {
        Write-Host "Shared PCH compilation failed (exit $pchCode). Log: $pchLog" -ForegroundColor Red
        if (Test-Path -LiteralPath $pchLog) { Get-Content -LiteralPath $pchLog | ForEach-Object { Write-Host $_ } }
        exit $pchCode
    }
    Set-Content -LiteralPath $pchStamp -Value $pchKey -Encoding ASCII
}
$pchMs = [int]$buildClock.ElapsedMilliseconds
$pchState = if ($pchCached) { 'cache-hit' } else { 'built' }

$moduleRecords = @()
$pendingBuilds = @()
foreach ($module in $moduleSources) {
    $base = $module.BaseName
    $exe = Join-Path $binDir ($base + '.exe')
    $obj = Join-Path $outDir ($base + '.obj')
    $moduleStamp = Join-Path $outDir ($base + '.sha256')
    $moduleLog = Join-Path $compileLogDir ($base + '.log')
    $modLinkSignature = ($libArgs + $linkFlags) -join ','
    if ($Configuration -eq 'Debug') { $modLinkSignature += '|pdb-in-symbols-v1' }
    $modInputSignature = if ($Configuration -eq 'Debug') {
        ($commonFlags -join ',') + '|' + $modLinkSignature
    } else {
        ($commonFlags + $libArgs + $linkFlags) -join ','
    }
    $modMaterial = @(
        "module-v1|$pchKey|$base|" +
        (Get-Digest $module.FullName) + '|' +
        (Get-Digest $harnessHeader) + '|' +
        $modInputSignature
    ) -join "`n"
    $moduleKey = Get-CombinedHash $modMaterial
    $cachedModuleKey = if (Test-Path -LiteralPath $moduleStamp) {
        (Get-Content -LiteralPath $moduleStamp -Raw).Trim()
    } else { '' }

    $record = [pscustomobject]@{
        Name = $base
        Source = $module.FullName
        Exe = $exe
        Obj = $obj
        Stamp = $moduleStamp
        ModuleKey = $moduleKey
        CompileLog = $moduleLog
        BuildStatus = 'pending'
        CompileExit = 0
        LogExists = $false
    }
    if (-not $ForceRebuild -and (Test-Path -LiteralPath $exe) -and $cachedModuleKey -eq $moduleKey) {
        $record.BuildStatus = 'cache-hit'
        $moduleRecords += $record
        continue
    }
    $moduleRecords += $record
    $pendingBuilds += $record
}

if ($pendingBuilds.Count -gt 0) {
    $cmdExe = if ($env:ComSpec) { $env:ComSpec } else { 'cmd.exe' }
    $buildBatchSize = if ($BuildParallel -gt 0) {
        $BuildParallel
    } else {
        [Math]::Min($pendingBuilds.Count, [Math]::Max(1, [Math]::Min(4, [Environment]::ProcessorCount)))
    }
    for ($offset = 0; $offset -lt $pendingBuilds.Count; $offset += $buildBatchSize) {
        $launched = @()
        $end = [Math]::Min($offset + $buildBatchSize, $pendingBuilds.Count)
        for ($i = $offset; $i -lt $end; ++$i) {
            $plan = $pendingBuilds[$i]
            $base = $plan.Name
            foreach ($stale in @(
                $plan.Obj,
                $plan.Stamp,
                $plan.Exe,
                (Join-Path $symbolsDir ($base + '.pdb')),
                (Join-Path $binDir ($base + '.pdb')),
                (Join-Path $binDir ($base + '.ilk')),
                (Join-Path $binDir ($base + '.idb'))
            )) {
                if (Test-Path -LiteralPath $stale) { Remove-Item -LiteralPath $stale -Force }
            }
            $compileArgs = @()
            $compileArgs += $commonFlags
            $compileArgs += $includeFlags
            $compileArgs += '/Yu"test_pch.h"'
            $compileArgs += ('/Fp"' + $pchFile + '"')
            $compileArgs += ('/Fo"' + $plan.Obj + '"')
            $compileArgs += ('/Fe"' + $plan.Exe + '"')
            $compileArgs += ('"' + $plan.Source + '"')
            $compileArgs += ('"' + $pchObj + '"')
            $compileArgs += $libArgs
            if ($Configuration -eq 'Debug') {
                $compileArgs += @(
                    '/link', '/DEBUG', '/INCREMENTAL:NO',
                    ('/PDB:"' + (Join-Path $symbolsDir ($base + '.pdb')) + '"')
                )
            }

            $wrapper = Join-Path $compileLogDir ($base + '.cmd')
            $wrapperLines = @(
                '@echo off',
                "call `"$vcvars`" >nul 2>&1",
                'if errorlevel 1 exit /b %errorlevel%',
                "cl.exe $($compileArgs -join ' ') >`"$($plan.CompileLog)`" 2>&1",
                'exit /b %errorlevel%'
            )
            Set-Content -LiteralPath $wrapper -Value $wrapperLines -Encoding ASCII
            Write-Host "[MOD] compile $base.cpp ($Platform|$Configuration)" -ForegroundColor Cyan
            try {
                $process = Start-Process -FilePath $cmdExe `
                    -ArgumentList "/d /s /c `"`"$wrapper`"`"" `
                    -WorkingDirectory $root -PassThru -WindowStyle Hidden
            } catch {
                Add-Content -LiteralPath $plan.CompileLog -Value $_.Exception.Message -Encoding ASCII
                $process = $null
            }
            $launched += [pscustomobject]@{ Plan = $plan; Process = $process }
        }
        foreach ($item in $launched) {
            if ($null -eq $item.Process) {
                $code = 127
            } else {
                $item.Process.WaitForExit()
                $code = $item.Process.ExitCode
            }
            $item.Plan.CompileExit = $code
            $item.Plan.LogExists = Test-Path -LiteralPath $item.Plan.CompileLog
            if ($code -ne 0) {
                $item.Plan.BuildStatus = 'compile-failed'
                if (Test-Path -LiteralPath $item.Plan.Exe) { Remove-Item -LiteralPath $item.Plan.Exe -Force }
                Write-Host "  compile failed: $($item.Plan.Name) (exit $code)" -ForegroundColor Red
            } else {
                $item.Plan.BuildStatus = 'built'
                Set-Content -LiteralPath $item.Plan.Stamp -Value $item.Plan.ModuleKey -Encoding ASCII
            }
        }
    }
}
$buildClock.Stop()
$compileFailures = @($moduleRecords | Where-Object { $_.BuildStatus -eq 'compile-failed' })
$builtModules = @($moduleRecords | Where-Object { $_.BuildStatus -ne 'compile-failed' })

if ($ListSuites) {
    if ($compileFailures.Count -gt 0) {
        Write-Host ("Cannot list complete suite set; {0} module(s) failed to compile." -f $compileFailures.Count) -ForegroundColor Red
    }
    foreach ($record in $builtModules) {
        & $record.Exe --list
        if ($LASTEXITCODE -ne 0) {
            Write-Host "Failed to list suites in $($record.Name) (exit $LASTEXITCODE)." -ForegroundColor Red
            $compileFailures += $record
        }
    }
    if ($compileFailures.Count -gt 0) { exit 1 }
    exit 0
}

if ($BuildOnly) {
    Write-Host "Build ready in $($buildClock.ElapsedMilliseconds) ms (PCH $pchState, modules: $($builtModules.Count) ok, $($compileFailures.Count) failed)"
    foreach ($record in $moduleRecords) { Write-Host ("  {0,-22} {1}" -f $record.Name, $record.BuildStatus) }
    Write-Host "Compile logs: $runLogDir"
    $buildLines = New-Object System.Collections.Generic.List[string]
    $buildLines.Add('ZufyUI module test build summary')
    $buildLines.Add("platform=$Platform configuration=$Configuration run=$runId")
    $buildLines.Add("pch=$pchState build_ms=$($buildClock.ElapsedMilliseconds) modules_ok=$($builtModules.Count) compile_failed=$($compileFailures.Count)")
    foreach ($record in $moduleRecords) {
        $buildLines.Add(("BUILD {0,-22} {1}" -f $record.Name, $record.BuildStatus))
    }
    $summaryPath = Join-Path $runResultDir 'summary.txt'
    Set-Content -LiteralPath $summaryPath -Value $buildLines -Encoding ASCII
    Set-Content -LiteralPath (Join-Path $resultRoot 'latest.txt') -Value $runResultDir -Encoding ASCII
    Set-Content -LiteralPath (Join-Path $resultRoot 'latest-log.txt') -Value $runLogDir -Encoding ASCII
    if ($compileFailures.Count -gt 0) { exit 1 }
    exit 0
}

$selectedRuns = @()
if ($Suite -and $Suite -ne 'all') {
    foreach ($record in $builtModules) {
        $names = @(& $record.Exe --list 2>$null)
        if ($LASTEXITCODE -ne 0) { continue }
        $matched = $false
        foreach ($name in $names) {
            if ([string]::IsNullOrEmpty($name)) { continue }
            if ($name.Contains($Suite)) { $matched = $true; break }
        }
        if ($matched) {
            $selectedRuns += [pscustomobject]@{
                Record = $record
                Args = @('--suite', $Suite)
            }
        }
    }
    if ($selectedRuns.Count -eq 0) {
        Write-Host "No suite matched `"$Suite`" across built modules." -ForegroundColor Red
        exit 2
    }
} else {
    foreach ($record in $builtModules) {
        $selectedRuns += [pscustomobject]@{
            Record = $record
            Args = @()
        }
    }
}

Write-Host "[RUN] launching $($selectedRuns.Count) module test(s) in parallel" -ForegroundColor Cyan
$runClock = [System.Diagnostics.Stopwatch]::StartNew()
$runResults = @()
$batchSize = if ($MaxParallel -gt 0) { $MaxParallel } else { [Math]::Max(1, $selectedRuns.Count) }
for ($offset = 0; $offset -lt $selectedRuns.Count; $offset += $batchSize) {
    $batch = @()
    $end = [Math]::Min($offset + $batchSize, $selectedRuns.Count)
    for ($i = $offset; $i -lt $end; ++$i) {
        $selected = $selectedRuns[$i]
        $record = $selected.Record
        $stdoutLog = Join-Path $runLogDir ($record.Name + '.stdout.log')
        $stderrLog = Join-Path $runLogDir ($record.Name + '.stderr.log')
        try {
            $psi = New-Object System.Diagnostics.ProcessStartInfo
            $psi.FileName = $record.Exe
            $psi.WorkingDirectory = $root
            $psi.UseShellExecute = $false
            $psi.CreateNoWindow = $true
            $psi.RedirectStandardOutput = $true
            $psi.RedirectStandardError = $true
            if ($selected.Args.Count -gt 0) {
                $psi.Arguments = (($selected.Args | ForEach-Object {
                    if ($_ -match '[\s"]') { '"' + ($_ -replace '"', '\"') + '"' } else { $_ }
                }) -join ' ')
            }
            $process = [System.Diagnostics.Process]::Start($psi)
            $outTask = $process.StandardOutput.ReadToEndAsync()
            $errTask = $process.StandardError.ReadToEndAsync()
            $batch += [pscustomobject]@{
                Record = $record
                Process = $process
                OutTask = $outTask
                ErrTask = $errTask
                Stdout = $stdoutLog
                Stderr = $stderrLog
                StartError = ''
            }
        } catch {
            $batch += [pscustomobject]@{
                Record = $record
                Process = $null
                OutTask = $null
                ErrTask = $null
                Stdout = $stdoutLog
                Stderr = $stderrLog
                StartError = $_.Exception.Message
            }
        }
    }
    foreach ($item in $batch) {
        if ($null -eq $item.Process) {
            $exitCode = 127
            $stdoutText = ''
            $stderrText = $item.StartError
            [System.IO.File]::WriteAllText($item.Stdout, '', (New-Object System.Text.UTF8Encoding($false)))
            [System.IO.File]::WriteAllText($item.Stderr, [string]$item.StartError, (New-Object System.Text.UTF8Encoding($false)))
        } else {
            $item.Process.WaitForExit()
            $exitCode = $item.Process.ExitCode
            $stdoutText = [string]$item.OutTask.Result
            $stderrText = [string]$item.ErrTask.Result
            [System.IO.File]::WriteAllText($item.Stdout, $stdoutText, (New-Object System.Text.UTF8Encoding($false)))
            [System.IO.File]::WriteAllText($item.Stderr, $stderrText, (New-Object System.Text.UTF8Encoding($false)))
            $item.Process.Dispose()
        }
        $match = [regex]::Match([string]$stdoutText, 'Passed (\d+), failed (\d+)')
        $passed = if ($match.Success) { [int]$match.Groups[1].Value } else { 0 }
        $failed = if ($match.Success) { [int]$match.Groups[2].Value } else { 0 }
        $status = if ($exitCode -eq 0 -and $match.Success -and $failed -eq 0) { 'PASS' } else { 'FAIL' }
        $runResults += [pscustomobject]@{
            Name = $item.Record.Name
            Status = $status
            ExitCode = $exitCode
            Passed = $passed
            Failed = $failed
            Stdout = $item.Stdout
            Stderr = $item.Stderr
            StartError = $item.StartError
        }
    }
}
$runClock.Stop()

$totalPassed = 0
$totalFailed = 0
foreach ($result in $runResults) { $totalPassed += $result.Passed; $totalFailed += $result.Failed }
$failedRun = @($runResults | Where-Object { $_.Status -ne 'PASS' })
$summaryLines = New-Object System.Collections.Generic.List[string]
$summaryLines.Add("ZufyUI module test summary")
$summaryLines.Add("platform=$Platform configuration=$Configuration run=$runId")
$summaryLines.Add("pch=$pchState pch_ms=$pchMs build_ms=$($buildClock.ElapsedMilliseconds) run_ms=$($runClock.ElapsedMilliseconds)")
$summaryLines.Add("passed=$totalPassed failed=$totalFailed modules=$($runResults.Count) failed_modules=$($failedRun.Count) compile_failed=$($compileFailures.Count)")
foreach ($record in $moduleRecords) {
    $summaryLines.Add(("BUILD {0,-22} {1}" -f $record.Name, $record.BuildStatus))
}
foreach ($result in $runResults) {
    $summaryLines.Add(("TEST  {0,-22} {1} exit={2} passed={3} failed={4} log={5}" -f `
        $result.Name, $result.Status, $result.ExitCode, $result.Passed, $result.Failed, $result.Stdout))
    if ($result.StartError) { $summaryLines.Add("  start-error: $($result.StartError)") }
}
$summaryPath = Join-Path $runResultDir 'summary.txt'
Set-Content -LiteralPath $summaryPath -Value $summaryLines -Encoding ASCII
Set-Content -LiteralPath (Join-Path $resultRoot 'latest.txt') -Value $runResultDir -Encoding ASCII
Set-Content -LiteralPath (Join-Path $resultRoot 'latest-log.txt') -Value $runLogDir -Encoding ASCII

Write-Host ''
Write-Host "=== ZufyUI module test summary ($Platform|$Configuration) ===" -ForegroundColor Cyan
Write-Host "run: $runId"
Write-Host "pch: $pchState | build: $($buildClock.ElapsedMilliseconds) ms | run: $($runClock.ElapsedMilliseconds) ms"
foreach ($record in $moduleRecords) {
    $color = if ($record.BuildStatus -eq 'compile-failed') { 'Red' } else { 'DarkGray' }
    Write-Host ("  [BUILD {0,-13}] {1}" -f $record.BuildStatus, $record.Name) -ForegroundColor $color
}
foreach ($result in $runResults) {
    $color = if ($result.Status -eq 'PASS') { 'Green' } else { 'Red' }
    Write-Host ("  [{0}] {1,-22} passed={2} failed={3} exit={4}" -f `
        $result.Status, $result.Name, $result.Passed, $result.Failed, $result.ExitCode) -ForegroundColor $color
}
Write-Host "Total: passed=$totalPassed failed=$totalFailed; compile-failed=$($compileFailures.Count)"
Write-Host "Result: $summaryPath"
Write-Host "Logs: $runLogDir"

foreach ($result in $failedRun) {
    Write-Host ''
    Write-Host "--- FAILED: $($result.Name) ---" -ForegroundColor Red
    if ($result.StartError) { Write-Host $result.StartError -ForegroundColor Red }
    if (Test-Path -LiteralPath $result.Stdout) {
        Get-Content -LiteralPath $result.Stdout -Tail 80 -Encoding UTF8 | ForEach-Object { Write-Host $_ }
    }
    if ((Test-Path -LiteralPath $result.Stderr) -and
        (Get-Item -LiteralPath $result.Stderr).Length -gt 0) {
        Write-Host "stderr:" -ForegroundColor Yellow
        Get-Content -LiteralPath $result.Stderr -Tail 80 -Encoding UTF8 | ForEach-Object { Write-Host $_ }
    }
    Write-Host "stdout: $($result.Stdout)" -ForegroundColor Yellow
    Write-Host "stderr: $($result.Stderr)" -ForegroundColor Yellow
}
foreach ($record in $compileFailures) {
    Write-Host ''
    Write-Host "--- COMPILE FAILED: $($record.Name) ---" -ForegroundColor Red
    if ($record.LogExists -and (Test-Path -LiteralPath $record.CompileLog)) {
        Get-Content -LiteralPath $record.CompileLog | ForEach-Object { Write-Host $_ }
    }
    Write-Host "compile-log: $($record.CompileLog)" -ForegroundColor Yellow
}

if ($failedRun.Count -gt 0 -or $compileFailures.Count -gt 0) { exit 1 }
exit 0
