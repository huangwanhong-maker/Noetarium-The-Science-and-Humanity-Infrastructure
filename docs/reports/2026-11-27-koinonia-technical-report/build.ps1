# Builds the technical report:  powershell -NoProfile -File .\build.ps1
# The numbers are written from the code, the checks' outputs and the records by values.py (which verifies every journal, chronicle and
# bag of both records on the way), the pre-build check is run, and XeLaTeX and BibTeX run in WSL.
# The outputs are paper.pdf and a copy under the report's title. Auxiliary files are kept in .build/.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'The Agent Community Infrastructure Of Noetarium.pdf'

Push-Location -LiteralPath $packagePath
try {
    & python values.py
    if ($LASTEXITCODE -ne 0) { throw 'values.py failed: a record does not verify, a check failed, or a result differs from what the text says.' }
    & python check.py
    if ($LASTEXITCODE -ne 0) { throw 'check.py found a value, a citation, a figure, a label or a turn of style that is wrong.' }
    & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'xelatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'XeLaTeX pass 1 failed. See .build/xelatex-pass-1.txt.' }
    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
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
