# ============================================================================
# tools/clean_build.ps1 -- remove generated build outputs and temp cache.
#
# Keeps repository sources untouched. All deletion targets are resolved and
# checked to stay inside <repo>\build or <repo>\temp first.
# ============================================================================
[CmdletBinding()]
param(
    [switch]$IncludeTemp
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

$running = @(Get-Process -Name ZufyUI, ZufyUIDebugger -ErrorAction SilentlyContinue)
if ($running.Count -gt 0) {
    throw 'ZufyUI or ZufyUIDebugger is running; close it before cleaning build outputs.'
}

function Clear-SafeDirectory([string]$path) {
    if (-not (Test-Path -LiteralPath $path)) { return }
    $resolved = (Resolve-Path -LiteralPath $path).Path.TrimEnd('\')
    $prefix = $resolved + '\'
    foreach ($item in @(Get-ChildItem -LiteralPath $resolved -Force)) {
        $itemPath = $item.FullName
        if (-not $itemPath.StartsWith($prefix, [System.StringComparison]::OrdinalIgnoreCase)) {
            throw "Refusing to remove path outside target directory: $itemPath"
        }
        Remove-Item -LiteralPath $itemPath -Recurse -Force
    }
}

$buildDir = Join-Path $root 'build'
Clear-SafeDirectory $buildDir
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
Write-Host "Cleaned build/: $buildDir" -ForegroundColor Green

if ($IncludeTemp) {
    $tempDir = Join-Path $root 'temp'
    Clear-SafeDirectory $tempDir
    Write-Host "Cleaned temp/: $tempDir" -ForegroundColor Green
}
exit 0
