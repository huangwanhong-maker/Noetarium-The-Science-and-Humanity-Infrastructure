# Builds the paper:  powershell -NoProfile -File .\build.ps1
# The numbers are written by values.py from the two case records (it runs the earlier paper's values.py, which verifies every journal
# and replays every chronicle), from checks.py (the propositions held to Koinonia's own books on constructed instances) and from the
# completion's record, whose journal it verifies. check.py then refuses lists, em dashes, titles that are not in Title Case, undefined
# values, citations and labels. XeLaTeX and BibTeX run in WSL. The outputs are paper.pdf and a copy under the paper's title.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'Foundations of a Society of Human and AI Agent Communities.pdf'

Push-Location -LiteralPath $packagePath
try {
    $env:PYTHONIOENCODING = 'utf-8'
    & python values.py
    if ($LASTEXITCODE -ne 0) { throw 'values.py failed: a record is missing, a journal does not hold, a check of a proposition fails, or a value differs from what the text says.' }
    & python check.py
    if ($LASTEXITCODE -ne 0) { throw 'check.py found a list, an em dash, a title not in Title Case, or an undefined value, citation or label.' }
    & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'xelatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'XeLaTeX pass 1 failed. See .build/xelatex-pass-1.txt.' }
    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    Copy-Item -LiteralPath (Join-Path $packagePath 'noetarium-plainnat.bst') -Destination (Join-Path $buildPath 'noetarium-plainnat.bst') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed. See .build/bibtex.txt.' }
    for ($passNumber = 2; $passNumber -le 3; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed. See .build/xelatex-pass-$passNumber.txt." }
    }
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output 'Built paper.pdf.'
}
finally { Pop-Location }
