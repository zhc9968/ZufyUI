# ============================================================================
# tools/run_multi_tu_test.ps1 -- compile and link several independent TUs
# against focused header-only module headers. Verifies inline theme/shared
# state, ODR and basic API usability without aggregate facades or a shared PCH.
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
$srcDir = Join-Path $sourceRoot 'tests\multi_tu'
$outDir = Join-Path $root "build\tests\helpers\multi_tu\$Platform\$Configuration"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

. (Join-Path $PSScriptRoot 'vs_tools.ps1')
$vcvars = Resolve-VcVars $VsRoot $Platform
$configFlags = if ($Configuration -eq 'Debug') {
    '/D_DEBUG /DZufyUI_DEBUG /Od /Z7 /RTC1 /MDd'
} else {
    '/DNDEBUG /O2 /Oi /Gy /MD'
}
$sources = @('core_tu.cpp', 'widgets_tu.cpp', 'data_tu.cpp', 'professional_tu.cpp', 'main.cpp') |
    ForEach-Object { '"' + (Join-Path $srcDir $_) + '"' }
$objs = @('core_tu.obj', 'widgets_tu.obj', 'data_tu.obj', 'professional_tu.obj', 'main.obj') |
    ForEach-Object { '"' + (Join-Path $outDir $_) + '"' }
$exe = Join-Path $outDir 'multi_tu_smoke.exe'
$log = Join-Path $outDir 'build.log'
$common = "/nologo /std:c++20 /EHsc /bigobj /W3 /permissive- /utf-8 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS $configFlags /I`"$(Join-Path $sourceRoot 'include')`""
$compile = "$common /c /MP5 /Fo`"$outDir\\`" $($sources -join ' ')"
Write-Host "[multi-tu] compile 5 TUs ($Platform|$Configuration)" -ForegroundColor Cyan
cmd /c "`"$vcvars`" >nul 2>&1 && cl $compile >`"$log`" 2>&1"
if ($LASTEXITCODE -ne 0) { Get-Content -LiteralPath $log | ForEach-Object { Write-Host $_ }; exit $LASTEXITCODE }
$libs = 'user32.lib gdi32.lib ole32.lib oleaut32.lib shell32.lib shlwapi.lib advapi32.lib comdlg32.lib uiautomationcore.lib'
$link = "$common /Fe`"$exe`" $($objs -join ' ') $libs"
cmd /c "`"$vcvars`" >nul 2>&1 && cl $link >>`"$log`" 2>&1"
if ($LASTEXITCODE -ne 0) { Get-Content -LiteralPath $log | ForEach-Object { Write-Host $_ }; exit $LASTEXITCODE }
& $exe
if ($LASTEXITCODE -ne 0) { Write-Host 'multi-TU smoke failed.' -ForegroundColor Red; exit $LASTEXITCODE }
Write-Host "Multi-TU link OK: $exe" -ForegroundColor Green
exit 0
