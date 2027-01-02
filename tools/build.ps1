# ============================================================================
# tools/build.ps1 -- one-shot ZufyUI build (BOM guard runs first).
#
# ASCII-ONLY ON PURPOSE: see the note at the top of ensure_bom.ps1. A build
# entry point that cannot be parsed is useless exactly when it is needed, and
# PowerShell 5.1 misparses a BOM-less script containing non-ASCII.
#
# USAGE
#   powershell -ExecutionPolicy Bypass -File tools/build.ps1
#   ... -Configuration Debug        build Debug|x64
#   ... -Platform x86               build x86 (default x64)
#   ... -VsRoot "C:\path\to\VS"     override Visual Studio auto-detection
#   ... -SkipDebugger               do not build the in-repo ZufyUIDebugger
#   ... -SkipDesigner               do not build the in-repo ZufyUIDesigner
#   ... -SkipDeclarativeDemo        do not build ZufyUIDeclarativeDemo
#   ... -SkipTests                  do not run the ZufyUI self-test
#   ... -ForceTestRebuild           ignore the self-test executable cache
#   ... -SkipBomFix                 skip the BOM step
#   ... -CheckBomOnly               only verify BOMs (no writes); exit 1 if missing
#
# PIPELINE
#   1. BOM guard (fix missing UTF-8 BOMs)
#   2. kill processes holding the output files
#   3. build ZufyUI (the demo / smoke test)
#   4. build ZufyUIDebugger (library changes must be verified against it too)
#   5. run the ZufyUI self-test
#
# Exit code: 0 = everything passed; non-zero = the failing step's code.
# ============================================================================
[CmdletBinding()]
param(
    [ValidateSet('Release', 'Debug')] [string]$Configuration = 'Release',
    [string]$Platform = 'x64',

    # Optional: point at a Visual Studio install. Auto-detected via vswhere when omitted.
    [string]$VsRoot = '',

    # Optional: override the in-repo debugger project location.
    [string]$DebuggerProject = '',

    [switch]$SkipBomFix,
    [switch]$CheckBomOnly,
    [switch]$SkipDebugger,
    [switch]$SkipDesigner,
    [switch]$SkipDeclarativeDemo,
    [switch]$SkipTests,
    [switch]$ForceTestRebuild,

    # Processes killed before building (open file handles break the link step)
    [string[]]$KillProcesses = @('ZufyUI', 'ZufyUIDebugger', 'ZufyUIDesigner', 'ZufyUIDeclarativeDemo')
)

$ErrorActionPreference = 'Stop'
$buildWatch = [System.Diagnostics.Stopwatch]::StartNew()

# The ZufyUI test writes UTF-8; PowerShell 5.1 would otherwise decode its output as ANSI.
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

$root = Split-Path -Parent $PSScriptRoot
$sourceRoot = Join-Path $root 'src'
if (-not $DebuggerProject) { $DebuggerProject = Join-Path $sourceRoot 'ZufyUIDebugger\ZufyUIDebugger.vcxproj' }
$project = Join-Path $sourceRoot 'ZufyUI.vcxproj'

# The .vcxproj configurations are Win32/x64; the solution calls Win32 "x86".
$msbuildPlatform = if ($Platform -eq 'x86' -or $Platform -eq 'Win32') { 'Win32' } else { $Platform }
$artifactPlatform = if ($Platform -eq 'Win32') { 'x86' } else { $Platform }
$demoDir = Join-Path $root "build\demo\$artifactPlatform\$Configuration"
$debuggerDir = Join-Path $root "build\debugger\$artifactPlatform\$Configuration"
$designerProject = Join-Path $sourceRoot 'ZufyUIDesigner\ZufyUIDesigner.vcxproj'
$designerDir = Join-Path $root "build\designer\$artifactPlatform\$Configuration"
$declarativeDemoProject = Join-Path $sourceRoot 'ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj'
$declarativeDemoDir = Join-Path $root "build\declarative-demo\$artifactPlatform\$Configuration"

. (Join-Path $PSScriptRoot 'vs_tools.ps1')
try { $msbuild = Resolve-MSBuild $VsRoot }
catch { Write-Host $_.Exception.Message -ForegroundColor Red; exit 2 }

function Step([string]$text) { Write-Host "`n=== $text ===" -ForegroundColor Cyan }
function Ok([string]$text) { Write-Host $text -ForegroundColor Green }
function Bad([string]$text) { Write-Host $text -ForegroundColor Red }

# ---------- 1. BOM guard ----------
if ($CheckBomOnly) {
    & (Join-Path $PSScriptRoot 'ensure_bom.ps1') -Root $root -Check
    exit $LASTEXITCODE
}

if (-not $SkipBomFix) {
    Step '1/4 ensure UTF-8 BOM'
    & (Join-Path $PSScriptRoot 'ensure_bom.ps1') -Root $root
    if ($LASTEXITCODE -ne 0) { Bad 'BOM step failed.'; exit $LASTEXITCODE }
}
else {
    Step '1/4 BOM check skipped (-SkipBomFix)'
}

if (-not (Test-Path -LiteralPath $project)) { Bad "Project not found: $project"; exit 2 }

# ---------- 2. kill holders ----------
Step '2/4 stop processes holding output files'
foreach ($name in $KillProcesses) {
    $procs = Get-Process -Name $name -ErrorAction SilentlyContinue
    if ($procs) { $procs | Stop-Process -Force; Write-Host "  stopped $name ($($procs.Count))" }
}
Write-Host '  done (silent when nothing was running)'

$symbolArgs = if ($Configuration -eq 'Release') {
    @('/p:DebugSymbols=false', '/p:DebugType=None', '/p:GenerateDebugInformation=false')
} else {
    @('/p:DebugSymbols=true', '/p:DebugType=ProgramDatabase', '/p:GenerateDebugInformation=true')
}
$msbArgs = @(
    "/p:Configuration=$Configuration", "/p:Platform=$msbuildPlatform"
) + $symbolArgs + @('/m', '/nologo', '/v:minimal')

# ---------- 3. build ----------
Step "3/4 build ZufyUI ($Configuration|$Platform)"
& $msbuild $project @msbArgs
if ($LASTEXITCODE -ne 0) { Bad "ZufyUI build failed (exit $LASTEXITCODE)."; exit $LASTEXITCODE }
Ok "  -> $(Join-Path $demoDir 'ZufyUI.exe')"

if (-not $SkipDebugger) {
    if (Test-Path -LiteralPath $DebuggerProject) {
        Step "3b/4 build ZufyUIDebugger ($Configuration|$Platform) -- verify library changes here too"
        & $msbuild $DebuggerProject @msbArgs
        if ($LASTEXITCODE -ne 0) { Bad "ZufyUIDebugger build failed (exit $LASTEXITCODE)."; exit $LASTEXITCODE }
        $dbgExe = Join-Path $debuggerDir 'ZufyUIDebugger.exe'
        Ok "  -> $dbgExe"
    }
    else {
        Write-Host "  skipped: $DebuggerProject not found" -ForegroundColor Yellow
    }
}

if (-not $SkipDesigner) {
    if (Test-Path -LiteralPath $designerProject) {
        Step "3c/4 build ZufyUIDesigner ($Configuration|$Platform)"
        & $msbuild $designerProject @msbArgs
        if ($LASTEXITCODE -ne 0) { Bad "ZufyUIDesigner build failed (exit $LASTEXITCODE)."; exit $LASTEXITCODE }
        Ok "  -> $(Join-Path $designerDir 'ZufyUIDesigner.exe')"
    }
    else {
        Write-Host "  skipped: $designerProject not found" -ForegroundColor Yellow
    }
}

if (-not $SkipDeclarativeDemo) {
    if (Test-Path -LiteralPath $declarativeDemoProject) {
        Step "3d/4 build ZufyUIDeclarativeDemo ($Configuration|$Platform)"
        & $msbuild $declarativeDemoProject @msbArgs
        if ($LASTEXITCODE -ne 0) { Bad "ZufyUIDeclarativeDemo build failed (exit $LASTEXITCODE)."; exit $LASTEXITCODE }
        Ok "  -> $(Join-Path $declarativeDemoDir 'ZufyUIDeclarativeDemo.exe')"
    }
    else {
        Write-Host "  skipped: $declarativeDemoProject not found" -ForegroundColor Yellow
    }
}

# ---------- 4. self-test ----------
$testExit = 0
if (-not $SkipTests) {
    Step '4/4 ZufyUI self-test'
    & (Join-Path $PSScriptRoot 'run_tests.ps1') -VsRoot $VsRoot -Platform $Platform `
        -Configuration $Configuration -ForceRebuild:$ForceTestRebuild
    $testExit = $LASTEXITCODE
    if ($testExit -ne 0) { Bad "ZufyUI self-test failed (exit $testExit)." }
}
else {
    Step '4/4 ZufyUI self-test skipped (-SkipTests)'
}

if ($testExit -ne 0) { exit $testExit }
$buildWatch.Stop()
Ok "`nAll steps passed: build + self-test. ($([int]$buildWatch.Elapsed.TotalSeconds) s)"
exit 0
