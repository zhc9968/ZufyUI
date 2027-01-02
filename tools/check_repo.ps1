# ============================================================================
# tools/check_repo.ps1 -- fast repository quality gate (no compiler needed).
#
# USAGE
#   powershell -ExecutionPolicy Bypass -File tools/check_repo.ps1
#   ... -SkipDocs
# ============================================================================
[CmdletBinding()]
param(
    [switch]$SkipDocs
)

$ErrorActionPreference = 'Stop'
try { [Console]::OutputEncoding = [System.Text.Encoding]::UTF8 } catch { }

$root = Split-Path -Parent $PSScriptRoot
$sourceRoot = Join-Path $root 'src'
$watch = [System.Diagnostics.Stopwatch]::StartNew()
Push-Location -LiteralPath $root
try {
    Write-Host '[1/7] API bilingual parity' -ForegroundColor Cyan
    & python (Join-Path $PSScriptRoot 'check_api_parity.py')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host '[2/7] UTF-8 BOM check' -ForegroundColor Cyan
    & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot 'ensure_bom.ps1') -Root $root -Check
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host '[3/7] source layout' -ForegroundColor Cyan
    $includeDir = Join-Path $sourceRoot 'include'
    $implHeaders = @(Get-ChildItem -LiteralPath $includeDir -File -Filter '*.h')
    if ($implHeaders.Count -eq 0) {
        throw 'src/include/*.h implementation headers are missing'
    }
    $strayRoot = @(Get-ChildItem -LiteralPath $root -File |
        Where-Object { $_.Extension -in '.h', '.hpp', '.c', '.cc', '.cpp', '.cxx', '.rc', '.ico' })
    if ($strayRoot.Count -gt 0) {
        $names = ($strayRoot | Select-Object -ExpandProperty Name) -join ', '
        throw "Source/resource files must live under src/: $names"
    }
    $required = @(
        'src\demo\ZufyUI.cpp', 'src\demo\ZufyUI.rc', 'src\tests\test_pch.h',
        'src\tests\test_pch.cpp', 'src\tests\test_harness.h',
        'src\tests\modules\test_core_layout.cpp',
        'src\ZufyUIDeclarativeDemo\ZufyUIDeclarativeDemo.vcxproj',
        'src\ZufyUI.slnx', 'src\ZufyUI.vcxproj', 'tools\build.ps1',
        'docs\site\index.html', 'docs\site.json'
    )
    foreach ($rel in $required) {
        if (-not (Test-Path -LiteralPath (Join-Path $root $rel))) {
            throw "Required organized project path is missing: $rel"
        }
    }
    # Gallery.rc and the C++ resource table consume the same list.
    $gallery = Join-Path $sourceRoot 'ZufyUIDeclarativeDemo'
    $entries = @(Get-Content -LiteralPath (Join-Path $gallery 'GalleryFiles.inc'))
    $ids = @{}
    $names = foreach ($line in $entries) {
        if ($line -cnotmatch '^GALLERY_FILE\(([1-9][0-9]*), "(ui/[^"]+)"\)$') {
            throw "Invalid gallery resource entry: $line"
        }
        $id = [int]$Matches[1]
        if ($id -gt 65535 -or $ids.ContainsKey($id) -or $id -in (301..305)) {
            throw "Duplicate or reserved gallery resource ID: $id"
        }
        $ids[$id] = $true
        $Matches[2]
    }
    $assets = @(Get-ChildItem -LiteralPath (Join-Path $gallery 'ui') -Recurse -File |
        Where-Object { $_.Extension -in '.json', '.png' } |
        ForEach-Object { $_.FullName.Substring($gallery.Length + 1).Replace('\','/') })
    $delta = @(Compare-Object $assets $names -CaseSensitive)
    if ($delta.Count) {
        throw "Synchronize GalleryFiles.inc with the UI files: $($delta.InputObject -join ', ')"
    }
    Write-Host "  Verified $($assets.Count) embedded gallery assets."
    $testModules = @(Get-ChildItem -LiteralPath (Join-Path $sourceRoot 'tests\modules') -File -Filter '*.cpp')
    if ($testModules.Count -lt 2) { throw 'Tests must stay split across multiple module source files' }
    $buildDir = Join-Path $root 'build'
    if (Test-Path -LiteralPath $buildDir) {
        $allowedBuild = @('cmake', 'declarative-demo', 'demo', 'debugger', 'designer', 'obj', 'tests')
        $unexpectedBuild = @(Get-ChildItem -LiteralPath $buildDir -Force |
            Where-Object { $_.Name -notin $allowedBuild })
        if ($unexpectedBuild.Count -gt 0) {
            $names = ($unexpectedBuild | Select-Object -ExpandProperty Name) -join ', '
            throw "Unexpected entry in build/ (old artifacts or cache belong elsewhere): $names"
        }
    }
    Write-Host "  $($implHeaders.Count) headers in src/include; root source tree is clear." -ForegroundColor Green

    Write-Host '[4/7] module dependency graph' -ForegroundColor Cyan
    & python (Join-Path $PSScriptRoot 'check_modules.py')
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host '[5/7] tool script syntax and ASCII' -ForegroundColor Cyan
    $psFiles = @(Get-ChildItem -LiteralPath $PSScriptRoot -File -Filter '*.ps1')
    foreach ($scriptFile in $psFiles) {
        $bytes = [System.IO.File]::ReadAllBytes($scriptFile.FullName)
        if (@($bytes | Where-Object { $_ -gt 127 }).Count -gt 0) {
            throw "PowerShell tool must stay pure ASCII for Windows PowerShell 5.1: $($scriptFile.Name)"
        }
        $tokens = $null
        $parseErrors = $null
        [void][System.Management.Automation.Language.Parser]::ParseFile(
            $scriptFile.FullName, [ref]$tokens, [ref]$parseErrors)
        if (@($parseErrors).Count -gt 0) {
            $first = @($parseErrors)[0]
            throw "PowerShell parse error in $($scriptFile.Name): $($first.Message)"
        }
    }
    $pyCheck = @'
import ast, pathlib
for source in pathlib.Path("tools").glob("*.py"):
    ast.parse(source.read_text(encoding="utf-8"), filename=str(source))
'@
    $pyCheck | & python -
    if ($LASTEXITCODE -ne 0) {
        throw 'Python tool syntax check failed'
    }
    Write-Host "  $($psFiles.Count) PowerShell script(s) and Python tools parsed." -ForegroundColor Green

    Write-Host '[6/7] tracked diff whitespace check' -ForegroundColor Cyan
    & git diff --check
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    if (-not $SkipDocs) {
        Write-Host '[7/7] committed docs/site internal links' -ForegroundColor Cyan
        $site = Join-Path $root 'docs\site'
        if (-not (Test-Path -LiteralPath (Join-Path $site 'index.html'))) {
            throw "docs/site/index.html is missing"
        }
        $siteRoot = [System.IO.Path]::GetFullPath($site).TrimEnd('\')
        $pages = Get-ChildItem -LiteralPath $site -Recurse -Filter '*.html'
        $missing = New-Object System.Collections.Generic.List[string]
        foreach ($page in $pages) {
            $html = Get-Content -LiteralPath $page.FullName -Raw -Encoding UTF8
            # Raw-source/reading-aid snapshots live inside <pre>; href/src text in
            # those escaped source listings is documentation content, not links.
            $scanHtml = [regex]::Replace($html, '(?is)<pre\b[^>]*>.*?</pre>', '')
            $scanHtml = [regex]::Replace($scanHtml, '(?is)<(?:script|style)\b[^>]*>.*?</(?:script|style)>', '')
            foreach ($match in [regex]::Matches($scanHtml, '(?:href|src)="([^"]+)"')) {
                $url = $match.Groups[1].Value
                if ($url -match '^(?:[a-zA-Z][a-zA-Z0-9+.-]*:|//|#)') { continue }
                $clean = [System.Uri]::UnescapeDataString($url.Split('#')[0].Split('?')[0])
                if ([string]::IsNullOrWhiteSpace($clean)) { continue }
                if ($clean.StartsWith('/')) {
                    $target = Join-Path $siteRoot $clean.TrimStart('/')
                } else {
                    $target = Join-Path $page.DirectoryName $clean
                }
                $target = [System.IO.Path]::GetFullPath($target)
                if ($clean.EndsWith('/') -or (Test-Path -LiteralPath $target -PathType Container)) {
                    $target = Join-Path $target 'index.html'
                }
                $insideSite = $target.StartsWith($siteRoot + '\', [System.StringComparison]::OrdinalIgnoreCase)
                if (-not $insideSite -or -not (Test-Path -LiteralPath $target)) {
                    $missing.Add($page.FullName + ': ' + $url)
                }
            }
        }
        if ($missing.Count -gt 0) {
            $missing | Select-Object -First 20 | ForEach-Object { Write-Host "  missing: $_" -ForegroundColor Red }
            throw "$($missing.Count) missing internal docs/site link(s)"
        }
        Write-Host "  $($pages.Count) HTML pages checked, 0 missing links." -ForegroundColor Green
    } else {
        Write-Host '[7/7] docs/site link scan skipped (-SkipDocs)' -ForegroundColor Yellow
    }
} finally {
    Pop-Location
}

$watch.Stop()
Write-Host "Repository checks passed in $([int]$watch.Elapsed.TotalSeconds) s." -ForegroundColor Green
exit 0
