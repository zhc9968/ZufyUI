# ============================================================================
# tools/package_demo.ps1 -- package an existing Release|x64 demo for GitHub Releases
#
# ASCII-ONLY ON PURPOSE so Windows PowerShell 5.1 parses it reliably.
# Requires build.ps1 -Configuration Release -Platform x64 to have run first.
# Outputs the zip path and sha256 path (one absolute path per line).
# ============================================================================
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Tag
)

$ErrorActionPreference = 'Stop'

if ([string]::IsNullOrWhiteSpace($Tag)) {
    throw 'Tag is required.'
}

$root = Split-Path -Parent $PSScriptRoot
$demoDir = Join-Path $root 'build\demo\x64\Release'
$outRoot = [System.IO.Path]::GetFullPath((Join-Path $root 'temp\release-demo'))
$safeTag = ($Tag.Trim() -replace '[^A-Za-z0-9._-]', '_').Trim('._')
if (-not $safeTag) {
    throw "Tag '$Tag' does not contain a usable filename component."
}

$stage = [System.IO.Path]::GetFullPath((Join-Path $outRoot ("ZufyUI-$safeTag-win64")))
if (-not $stage.StartsWith($outRoot + '\', [System.StringComparison]::OrdinalIgnoreCase)) {
    throw "Unsafe staging path: $stage"
}

$files = [ordered]@{
    'ZufyUI.exe'                 = Join-Path $demoDir 'ZufyUI.exe'
    'WebView2Loader.dll'         = Join-Path $demoDir 'WebView2Loader.dll'
    'README.md'                  = Join-Path $root 'README.md'
    'README.en.md'               = Join-Path $root 'README.en.md'
    'LICENSE'                    = Join-Path $root 'LICENSE'
    'THIRD_PARTY_NOTICES.md'     = Join-Path $root 'THIRD_PARTY_NOTICES.md'
    'WebView2-LICENSE.txt'       = Join-Path $root 'src\demo\third_party\webview2\LICENSE.txt'
    'WebView2-NOTICE.txt'        = Join-Path $root 'src\demo\third_party\webview2\NOTICE.txt'
}

foreach ($name in $files.Keys) {
    if (-not (Test-Path -LiteralPath $files[$name] -PathType Leaf)) {
        throw "Required demo payload is missing: $($files[$name])"
    }
}

if (-not (Test-Path -LiteralPath $outRoot -PathType Container)) {
    $null = New-Item -ItemType Directory -Path $outRoot -Force
}
if (Test-Path -LiteralPath $stage) {
    Remove-Item -LiteralPath $stage -Recurse -Force
}
$null = New-Item -ItemType Directory -Path $stage -Force

foreach ($name in $files.Keys) {
    Copy-Item -LiteralPath $files[$name] -Destination (Join-Path $stage $name) -Force
}

$zipPath = Join-Path $outRoot ("ZufyUI-$safeTag-win64.zip")
$hashPath = "$zipPath.sha256"
if (Test-Path -LiteralPath $zipPath) {
    Remove-Item -LiteralPath $zipPath -Force
}
if (Test-Path -LiteralPath $hashPath) {
    Remove-Item -LiteralPath $hashPath -Force
}

Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zipPath -CompressionLevel Optimal
$hash = (Get-FileHash -LiteralPath $zipPath -Algorithm SHA256).Hash.ToLowerInvariant()
$line = "$hash  $([System.IO.Path]::GetFileName($zipPath))"
[System.IO.File]::WriteAllText($hashPath, $line + "`r`n", [System.Text.Encoding]::ASCII)

Write-Output $zipPath
Write-Output $hashPath
