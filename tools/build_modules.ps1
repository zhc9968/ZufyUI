# ============================================================================
# tools/build_modules.ps1 -- optional C++20 named-module build and smoke test.
#
# Builds public header units and ZufyUI.Core / Widgets / Data / Professional
# module interfaces under build\cmake\modules\<platform>\<config>.
# Default header-only builds do not depend on this script.
# ============================================================================
[CmdletBinding()]
param(
    [string]$VsRoot = '',
    [ValidateSet('x64', 'x86')] [string]$Platform = 'x64',
    [ValidateSet('Release', 'Debug')] [string]$Configuration = 'Release',
    [switch]$ForceRebuild
)

$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }
$root = Split-Path -Parent $PSScriptRoot
$sourceRoot = Join-Path $root 'src'
$include = Join-Path $sourceRoot 'include'
$modules = Join-Path $include 'ZufyUI\modules'
$outDir = Join-Path $root "build\cmake\modules\$Platform\$Configuration"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

. (Join-Path $PSScriptRoot 'vs_tools.ps1')
$vcvars = Resolve-VcVars $VsRoot $Platform

$configFlags = if ($Configuration -eq 'Debug') {
    '/D_DEBUG /DZufyUI_DEBUG /Od /Z7 /RTC1 /MDd'
} else {
    '/DNDEBUG /O2 /Oi /MD'
}
$common = "/nologo /std:c++20 /EHsc /bigobj /W3 /permissive- /utf-8 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS $configFlags /I`"$include`""
$headerNames = @('ZufyUI.h', 'ZufyUIWindowTool.h', 'ZufyUIWidgets.h', 'ZDataViewer.h', 'ZufyUIProfessional.h', 'ModuleData.h')
$moduleFiles = @(
    'ZufyUI.Core.ixx', 'ZufyUI.Widgets.ixx', 'ZufyUI.Data.ixx', 'ZufyUI.Professional.ixx'
)
$moduleHeader = @{
    'ZufyUI.Core.ixx' = 'ZufyUI.h'
    'ZufyUI.Widgets.ixx' = 'ZufyUIWidgets.h'
    'ZufyUI.Data.ixx' = 'ModuleData.h'
    'ZufyUI.Professional.ixx' = 'ZufyUIProfessional.h'
}
$moduleRefsFor = @{
    'ZufyUI.Core.ixx' = ''
    'ZufyUI.Widgets.ixx' = ''
    'ZufyUI.Data.ixx' = ''
    'ZufyUI.Professional.ixx' = '/reference "ZufyUI.Data=' + (Join-Path $outDir 'ZufyUI.Data.ifc') + '" /reference "ZufyUI.Widgets=' + (Join-Path $outDir 'ZufyUI.Widgets.ifc') + '"'
}

function Invoke-ClLine([string]$line) {
    $log = Join-Path $outDir 'module-build.log'
    cmd /c "`"$vcvars`" >nul 2>&1 && cl $line >`"$log`" 2>&1"
    $code = $LASTEXITCODE
    if ($code -ne 0 -and (Test-Path -LiteralPath $log)) {
        Get-Content -LiteralPath $log | ForEach-Object { Write-Host $_ }
    }
    return $code
}

function Quote([string]$value) { return '"' + $value + '"' }

function Get-Sha256([string]$path) {
    return (Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash.ToLowerInvariant()
}

$unitStamp = Join-Path $outDir 'header-units.sha256'
$hashInputs = @(Get-ChildItem -LiteralPath $include -Recurse -File |
    Where-Object { $_.Extension -in '.h', '.inl' } |
    Sort-Object FullName)
$keyMaterial = New-Object System.Collections.Generic.List[string]
$keyMaterial.Add("header-units-v1|$Platform|$Configuration|$common|$headerNames|" + (Get-Sha256 $vcvars))
foreach ($inputFile in $hashInputs) {
    $rel = $inputFile.FullName.Substring($include.Length).TrimStart('\')
    $keyMaterial.Add($rel + ':' + (Get-Sha256 $inputFile.FullName))
}
$unitKey = [System.BitConverter]::ToString(
    [System.Security.Cryptography.SHA256]::Create().ComputeHash(
        [System.Text.Encoding]::UTF8.GetBytes(($keyMaterial -join "`n"))
    )
).Replace('-', '').ToLowerInvariant()
$cachedUnitKey = if (Test-Path -LiteralPath $unitStamp) {
    (Get-Content -LiteralPath $unitStamp -Raw).Trim()
} else {
    ''
}
$reuseHeaderUnits = (-not $ForceRebuild) -and ($cachedUnitKey -eq $unitKey)
if ($reuseHeaderUnits) {
    foreach ($header in $headerNames) {
        if (-not (Test-Path -LiteralPath (Join-Path $outDir ($header + '.ifc'))) -or
            -not (Test-Path -LiteralPath (Join-Path $outDir ($header + '.obj')))) {
            $reuseHeaderUnits = $false
            break
        }
    }
}
if (-not $reuseHeaderUnits -and (Test-Path -LiteralPath $unitStamp)) {
    Remove-Item -LiteralPath $unitStamp -Force
}

$headerObjs = @()
foreach ($header in $headerNames) {
    $src = if ($header -eq 'ModuleData.h') { Join-Path $modules 'ModuleData.h' } else { Join-Path $include $header }
    $ifc = Join-Path $outDir ($header + '.ifc')
    $obj = Join-Path $outDir ($header + '.obj')
    $headerObjs += $obj
    if ($reuseHeaderUnits) {
        Write-Host "[module] header unit cache hit $header" -ForegroundColor DarkGray
        continue
    }
    foreach ($stale in @($ifc, $obj)) {
        if (Test-Path -LiteralPath $stale) { Remove-Item -LiteralPath $stale -Force }
    }
    Write-Host "[module] header unit $header" -ForegroundColor Cyan
    $line = "$common /c /exportHeader /headerName:quote /ifcOutput$(Quote $ifc) /Fo$(Quote $obj) $(Quote $src)"
    $code = Invoke-ClLine $line
    if ($code -ne 0) { Write-Host "header unit failed: $header" -ForegroundColor Red; exit $code }
}
if (-not $reuseHeaderUnits) {
    Set-Content -LiteralPath $unitStamp -Value $unitKey -Encoding ASCII
}

$headerUnitArgs = @()
$headerUnitCanonicalArgs = @()
foreach ($header in $headerNames) {
    $ifc = Join-Path $outDir ($header + '.ifc')
    $headerUnitArgs += ('/headerUnit:quote "' + $header + '=' + $ifc + '"')
    $srcForUnit = if ($header -eq 'ModuleData.h') { Join-Path $modules 'ModuleData.h' } else { Join-Path $include $header }
    $headerUnitCanonicalArgs += ('/headerUnit:quote "' + $srcForUnit + '=' + $ifc + '"')
}
$unitLine = $headerUnitArgs -join ' '
$unitCanonicalLine = $headerUnitCanonicalArgs -join ' '
$windowToolUnit = @($headerUnitArgs | Where-Object { $_ -match 'ZufyUIWindowTool\.h=' }) -join ' '
$dataViewerUnit = @($headerUnitCanonicalArgs | Where-Object { $_ -match 'ZDataViewer\.h=' }) -join ' '
$moduleDataUnit = @($headerUnitCanonicalArgs | Where-Object { $_ -match 'ModuleData\.h=' }) -join ' '
$moduleExtraUnits = @{
    'ZufyUI.Core.ixx' = ''
    'ZufyUI.Widgets.ixx' = $windowToolUnit
    'ZufyUI.Data.ixx' = ''
    'ZufyUI.Professional.ixx' = ($moduleDataUnit + ' ' + $dataViewerUnit).Trim()
}

$moduleObjs = @()
foreach ($ixx in $moduleFiles) {
    $name = [IO.Path]::GetFileNameWithoutExtension($ixx)
    $src = Join-Path $modules $ixx
    $ifc = Join-Path $outDir ($name + '.ifc')
    $obj = Join-Path $outDir ($name + '.obj')
    $interfaceStamp = Join-Path $outDir ($name + '.sha256')
    $moduleObjs += $obj
    $header = $moduleHeader[$ixx]
    $headerIfc = Join-Path $outDir ($header + '.ifc')
    $interfaceMaterial = @(
        "module-interface-v1|$name|$Platform|$Configuration|$common",
        (Get-Sha256 $src),
        (Get-Sha256 $headerIfc)
    )
    foreach ($extra in @($moduleExtraUnits[$ixx] -split '\s+' | Where-Object { $_ })) {
        if ($extra -match '=([^"]+\.ifc)"') {
            $extraIfc = $Matches[1]
            if (Test-Path -LiteralPath $extraIfc) {
                $interfaceMaterial += (Get-Sha256 $extraIfc)
            }
        }
    }
    if ($moduleRefsFor[$ixx]) {
        foreach ($match in [regex]::Matches($moduleRefsFor[$ixx], '=([^"]+\.ifc)"')) {
            $refIfc = $match.Groups[1].Value
            if (Test-Path -LiteralPath $refIfc) {
                $interfaceMaterial += (Get-Sha256 $refIfc)
            }
        }
    }
    $interfaceKey = [System.BitConverter]::ToString(
        [System.Security.Cryptography.SHA256]::Create().ComputeHash(
            [System.Text.Encoding]::UTF8.GetBytes(($interfaceMaterial -join "`n"))
        )
    ).Replace('-', '').ToLowerInvariant()
    $cachedInterfaceKey = if (Test-Path -LiteralPath $interfaceStamp) {
        (Get-Content -LiteralPath $interfaceStamp -Raw).Trim()
    } else {
        ''
    }
    if (-not $ForceRebuild -and $cachedInterfaceKey -eq $interfaceKey -and
        (Test-Path -LiteralPath $ifc) -and (Test-Path -LiteralPath $obj)) {
        Write-Host "[module] interface cache hit $name" -ForegroundColor DarkGray
        continue
    }
    foreach ($stale in @($ifc, $obj, $interfaceStamp)) {
        if (Test-Path -LiteralPath $stale) { Remove-Item -LiteralPath $stale -Force }
    }
    Write-Host "[module] interface $name" -ForegroundColor Cyan
    $oneUnit = '/headerUnit:quote "' + $header + '=' + $headerIfc + '"'
    $line = "$common /c /interface $($moduleRefsFor[$ixx]) $($moduleExtraUnits[$ixx]) $oneUnit /ifcOutput$(Quote $ifc) /Fo$(Quote $obj) $(Quote $src)"
    $code = Invoke-ClLine $line
    if ($code -ne 0) { Write-Host "module interface failed: $name" -ForegroundColor Red; exit $code }
    Set-Content -LiteralPath $interfaceStamp -Value $interfaceKey -Encoding ASCII
}

$libs = 'user32.lib gdi32.lib ole32.lib oleaut32.lib shell32.lib shlwapi.lib advapi32.lib comdlg32.lib uiautomationcore.lib'
$refs = (@('ZufyUI.Core', 'ZufyUI.Widgets', 'ZufyUI.Data', 'ZufyUI.Professional') |
    ForEach-Object { '/reference "' + $_ + '=' + (Join-Path $outDir ($_ + '.ifc')) + '"' }) -join ' '
$smokeUnits = $unitCanonicalLine
$smokeObj = Join-Path $outDir 'module_smoke.obj'
$smokeExe = Join-Path $outDir 'module_smoke.exe'
$smokeSrc = Join-Path $sourceRoot 'tests\module_smoke.cpp'
$bridgeObj = Join-Path $outDir 'module_wrl_bridge.obj'
$bridgeSrc = Join-Path $sourceRoot 'tests\module_wrl_bridge.cpp'
Write-Host '[module] compile WRL inline-state bridge' -ForegroundColor Cyan
$bridgeLine = "$common /c /Fo$(Quote $bridgeObj) $(Quote $bridgeSrc)"
$code = Invoke-ClLine $bridgeLine
if ($code -ne 0) { exit $code }
Write-Host '[module] build/run smoke import' -ForegroundColor Cyan
$line = "$common $refs $smokeUnits /Fo$(Quote $smokeObj) /Fe$(Quote $smokeExe) $(Quote $smokeSrc) " +
    (($headerObjs + $moduleObjs + @($bridgeObj) | ForEach-Object { Quote $_ }) -join ' ') + " $libs"
$code = Invoke-ClLine $line
if ($code -ne 0) { exit $code }
& $smokeExe
if ($LASTEXITCODE -ne 0) { Write-Host 'module smoke failed.' -ForegroundColor Red; exit $LASTEXITCODE }
Write-Host "C++20 modules OK: $smokeExe" -ForegroundColor Green
exit 0
