$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$linuxPackage = (& wsl --exec wslpath -a $packagePath).Trim()
if ($LASTEXITCODE -ne 0 -or -not $linuxPackage) { throw 'WSL could not resolve the report directory.' }

Push-Location -LiteralPath $packagePath
try {
    $commonArguments = @('--from=markdown+tex_math_dollars', '--standalone', '--lua-filter=crossrefs.lua', '--citeproc', '--number-sections', "--resource-path=$linuxPackage")
    $sourceText = [System.IO.File]::ReadAllText((Join-Path $packagePath 'manuscript.md'), [System.Text.Encoding]::UTF8)
    $printText = $sourceText -replace '(figures/fig-[1-7]-[a-z-]+)\.svg', '$1.pdf'
    [System.IO.File]::WriteAllText((Join-Path $buildPath 'print.md'), $printText, [System.Text.UTF8Encoding]::new($false))
    & wsl --exec pandoc @commonArguments '--output=report.tex' '.build/print.md'
    if ($LASTEXITCODE -ne 0) { throw 'Pandoc LaTeX conversion failed.' }

    for ($passNumber = 1; $passNumber -le 3; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'report.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed. See .build/xelatex-pass-$passNumber.txt." }
    }
    Copy-Item -LiteralPath (Join-Path $buildPath 'report.pdf') -Destination (Join-Path $packagePath 'report.pdf') -Force

    # Use the same source and bibliography; SVG is the original vector browser asset.
    & wsl --exec pandoc @commonArguments '--mathml' '--embed-resources' '--css=browser.css' '--output=report.html' 'manuscript.md'
    if ($LASTEXITCODE -ne 0) { throw 'Pandoc HTML conversion failed.' }

    # Word uses the supplied high-resolution PNGs and native editable equations.
    $wordText = $sourceText -replace '(figures/fig-[1-7]-[a-z-]+)\.svg', '$1.png'
    [System.IO.File]::WriteAllText((Join-Path $buildPath 'word.md'), $wordText, [System.Text.UTF8Encoding]::new($false))
    & wsl --exec pandoc @commonArguments '--output=report.docx' '.build/word.md'
    if ($LASTEXITCODE -ne 0) { throw 'Pandoc Word conversion failed.' }
    Write-Output 'Built report.pdf, report.html, report.docx and report.tex from manuscript.md.'
}
finally { Pop-Location }
