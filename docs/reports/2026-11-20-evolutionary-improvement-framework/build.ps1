# Builds the paper from the parts in manuscript/:  powershell -NoProfile -File .\build.ps1
# Pandoc, citeproc, the local cross-reference filter and XeLaTeX run in WSL. The outputs are report.tex and
# the PDF (report.pdf, with a copy under the paper's title). After the build script of the kybernesis report
# (2026-11-19); here the manuscript is kept in parts, joined in name order.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$linuxPackage = (& wsl --exec wslpath -a $packagePath).Trim()
if ($LASTEXITCODE -ne 0 -or -not $linuxPackage) { throw 'WSL could not resolve the paper directory.' }
$utf8 = [System.Text.UTF8Encoding]::new($false)
$pdfName = 'Towards a Non-Equilibrium Evolutionary Agent Ecology for Science Infrastructure under Evidentially and Humanistically Reconstructed World Dynamics.pdf'

Push-Location -LiteralPath $packagePath
try {
    $parts = Get-ChildItem -LiteralPath (Join-Path $packagePath 'manuscript') -Filter '*.md' | Sort-Object Name
    if (-not $parts) { throw 'No parts found in manuscript/.' }
    $sourceText = ($parts | ForEach-Object { [System.IO.File]::ReadAllText($_.FullName, [System.Text.Encoding]::UTF8).TrimEnd() }) -join "`n`n"
    $printText = $sourceText -replace '(figures/fig-\d+-[a-z-]+)\.svg', '$1.pdf'
    [System.IO.File]::WriteAllText((Join-Path $buildPath 'print.md'), $printText, $utf8)

    # Citations are resolved before the filter, so that those inside tables are set. The table of contents
    # is placed by the manuscript itself, after the front pages.
    $arguments = @('--from=markdown+tex_math_dollars-subscript-strikeout', '--standalone', '--citeproc', '--lua-filter=crossrefs.lua', '--number-sections', "--resource-path=$linuxPackage")
    & wsl --exec pandoc @arguments '--output=report.tex' '.build/print.md'
    if ($LASTEXITCODE -ne 0) { throw 'Pandoc LaTeX conversion failed.' }

    for ($passNumber = 1; $passNumber -le 3; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'report.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed. See .build/xelatex-pass-$passNumber.txt." }
    }
    Copy-Item -LiteralPath (Join-Path $buildPath 'report.pdf') -Destination (Join-Path $packagePath 'report.pdf') -Force
    Copy-Item -LiteralPath (Join-Path $buildPath 'report.pdf') -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output 'Built report.tex and report.pdf from the parts in manuscript/.'
}
finally { Pop-Location }
