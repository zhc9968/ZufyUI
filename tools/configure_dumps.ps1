# ============================================================================
# tools/configure_dumps.ps1 -- point WER LocalDumps at the executable directory.
#
# The demo writes a local minidump beside the running executable by itself.
# Running this script once from an elevated PowerShell also redirects Windows
# Error Reporting's LocalDumps for ZufyUI.exe, avoiding duplicate dumps under
# the old repository-level SystemDump directory.
#
# USAGE (elevated)
#   powershell -ExecutionPolicy Bypass -File tools/configure_dumps.ps1
#   ... -Platform x86 -Configuration Debug
# ============================================================================
[CmdletBinding()]
param(
    [ValidateSet('x64', 'x86')] [string]$Platform = 'x64',
    [ValidateSet('Release', 'Debug')] [string]$Configuration = 'Release'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$dumpFolder = Join-Path $root "build\demo\$Platform\$Configuration\SystemDump"
New-Item -ItemType Directory -Force -Path $dumpFolder | Out-Null

$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host "Target dump folder: $dumpFolder" -ForegroundColor Cyan
    Write-Host 'Run this script from an elevated PowerShell to update HKLM WER LocalDumps.' -ForegroundColor Yellow
    exit 2
}

$key = 'HKLM:\SOFTWARE\Microsoft\Windows\Windows Error Reporting\LocalDumps\ZufyUI.exe'
if (-not (Test-Path -LiteralPath $key)) {
    New-Item -Path $key -Force | Out-Null
}
$current = Get-ItemProperty -Path $key -ErrorAction SilentlyContinue
New-ItemProperty -Path $key -Name DumpFolder -PropertyType ExpandString -Value $dumpFolder -Force | Out-Null
if ($null -eq $current.DumpCount) {
    New-ItemProperty -Path $key -Name DumpCount -PropertyType DWord -Value 20 -Force | Out-Null
}
if ($null -eq $current.DumpType) {
    New-ItemProperty -Path $key -Name DumpType -PropertyType DWord -Value 2 -Force | Out-Null
}
Write-Host "WER LocalDumps for ZufyUI.exe now targets: $dumpFolder" -ForegroundColor Green
exit 0
