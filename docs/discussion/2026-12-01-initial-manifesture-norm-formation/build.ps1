# Builds "A Three-Register Operator Formalism for Initial Manifesture Norm Formation"
# Usage: powershell -NoProfile -File .\build.ps1
# Runs the Python verification/figure script, then XeLaTeX and BibTeX in WSL,
# and checks paper.log for missing glyphs, undefined refs/cites, and overfull boxes.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'A Three-Register Operator Formalism for Initial Manifesture Norm Formation.pdf'

# Resolve workspace .venv python if available, otherwise fallback to system python
$repoRoot = Resolve-Path (Join-Path $packagePath '..\..\..')
$venvPython = Join-Path $repoRoot '.venv\Scripts\python.exe'
$pythonExe = if (Test-Path $venvPython) { $venvPython } else { 'python' }

Push-Location -LiteralPath $packagePath
try {
    & $pythonExe 'code\simulate_formalism.py' > (Join-Path $buildPath 'simulate-summary.json')
    if ($LASTEXITCODE -ne 0) { throw 'code/simulate_formalism.py failed: a formal verification check did not pass.' }

    & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'xelatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'XeLaTeX pass 1 failed. See .build/xelatex-pass-1.txt.' }

    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed. See .build/bibtex.txt.' }

    for ($passNumber = 2; $passNumber -le 4; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed. See .build/xelatex-pass-$passNumber.txt." }
    }

    $log = Get-Content -LiteralPath (Join-Path $buildPath 'paper.log') -Raw -Encoding UTF8
    $patterns = @(
        'Missing character:',
        'There were undefined references',
        'There were undefined citations',
        'Label\(s\) may have changed',
        'Overfull \\hbox',
        'Overfull \\vbox',
        'multiply defined'
    )
    $problems = @()
    foreach ($line in ($log -split "`r?`n")) {
        foreach ($p in $patterns) {
            if ($line -match $p) {
                $problems += $line
                break
            }
        }
    }
    if ($problems.Count -gt 0) {
        Write-Warning ("Typesetting warnings detected:`n" + ($problems -join "`n"))
    }

    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output "Built paper.pdf and '$pdfName'."
}
finally { Pop-Location }
