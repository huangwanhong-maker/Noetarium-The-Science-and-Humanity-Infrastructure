# Builds the paper:  powershell -NoProfile -File .\build.ps1
# The answer of kybernesis's checks to the proposed architecture is made by checks/run.sh in WSL when it is missing (a build of
# some fifteen minutes on the Windows file system); the numbers and quotations are written from the records by values.py, which
# verifies the book's journal and bag; then XeLaTeX and BibTeX run in WSL. The outputs are paper.pdf and a copy under the title.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'Values Formed In History.pdf'

Push-Location -LiteralPath $packagePath
try {
    if (-not (Test-Path -LiteralPath (Join-Path $packagePath 'checks\humanist-check.txt'))) {
        & wsl --exec bash 'checks/run.sh' > (Join-Path $buildPath 'checks.txt')
        if ($LASTEXITCODE -ne 0) { throw 'checks/run.sh failed: the proposed architecture is not admitted. See .build/checks.txt.' }
    }
    $env:PYTHONIOENCODING = 'utf-8'
    & python values.py
    if ($LASTEXITCODE -ne 0) { throw 'values.py failed: a record is missing, a seal does not hold, or a reading differs from what the text says.' }
    & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'xelatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'XeLaTeX pass 1 failed. See .build/xelatex-pass-1.txt.' }
    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed. See .build/bibtex.txt.' }
    for ($passNumber = 2; $passNumber -le 4; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed. See .build/xelatex-pass-$passNumber.txt." }
    }
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output 'Built paper.pdf.'
}
finally { Pop-Location }
