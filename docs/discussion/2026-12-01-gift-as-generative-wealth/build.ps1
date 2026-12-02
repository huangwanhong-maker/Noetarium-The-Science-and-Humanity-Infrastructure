# Builds "The Gift as Generative Wealth in Relations and Diplomacy"
# Executes the reproducible verification suite and compiles paper.tex via WSL LuaLaTeX + BibTeX.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'The Gift as Generative Wealth in Relations and Diplomacy.pdf'

$repoRoot = Resolve-Path (Join-Path $packagePath '..\..\..')
$venvPython = Join-Path $repoRoot '.venv\Scripts\python.exe'
$pythonExe = if (Test-Path $venvPython) { $venvPython } else { 'python' }

Push-Location -LiteralPath $packagePath
try {
    & $pythonExe 'code\simulate_gift_gw.py' > (Join-Path $buildPath 'simulate-summary.json')
    if ($LASTEXITCODE -ne 0) { throw 'code/simulate_gift_gw.py failed.' }

    & wsl --exec lualatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'lualatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'LuaLaTeX pass 1 failed.' }

    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed.' }

    for ($passNumber = 2; $passNumber -le 4; $passNumber++) {
        & wsl --exec lualatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "lualatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "LuaLaTeX pass $passNumber failed." }
    }

    $log = Get-Content -LiteralPath (Join-Path $buildPath 'paper.log') -Raw -Encoding UTF8
    $blg = if (Test-Path (Join-Path $buildPath 'paper.blg')) { Get-Content -LiteralPath (Join-Path $buildPath 'paper.blg') -Raw -Encoding UTF8 } else { '' }
    $patterns = @(
        'Missing character:',
        'There were undefined references',
        'There were undefined citations',
        'Label\(s\) may have changed',
        'Overfull \\hbox',
        'Overfull \\vbox',
        'multiply defined',
        'Package unicode-math Warning',
        'Package fancyhdr Warning',
        'Package hyperref Warning',
        'LaTeX Font Warning',
        'LaTeX Warning:'
    )
    $problems = @()
    foreach ($line in ($log -split "`r?`n")) {
        foreach ($p in $patterns) {
            if ($line -match $p) { $problems += $line; break }
        }
        if ($line -match 'Underfull \\hbox \(badness (\d+)\)') {
            if ([int]$Matches[1] -gt 1000) {
                $problems += $line
            }
        }
    }
    foreach ($line in ($blg -split "`r?`n")) {
        if ($line -match 'Warning--' -or $line -match 'error message') {
            $problems += "[BibTeX] $line"
        }
    }
    if ($problems.Count -gt 0) {
        Write-Warning ("Typesetting/BibTeX warnings detected:`n" + ($problems -join "`n"))
    } else {
        Write-Output 'Log audit clean: 0 errors, 0 Overfull, 0 Underfull (>1000), 0 fancyhdr/hyperref/unicode-math/Font/LaTeX warnings, 0 BibTeX warnings.'
    }

    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output "Built paper.pdf and '$pdfName'."
}
finally { Pop-Location }
