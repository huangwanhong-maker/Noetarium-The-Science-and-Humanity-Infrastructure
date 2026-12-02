# Builds "Testing Urban Generative Wealth Across Comparative City Cases" (Paper 1B)
# Runs the 6-suite empirical + C++20 verification pipeline (unless -SkipAnalysis is passed)
# and compiles paper.tex cleanly via WSL LuaLaTeX + BibTeX.
param(
    [switch]$SkipAnalysis
)
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'Testing Urban Generative Wealth Across Comparative City Cases.pdf'

$repoRoot = Resolve-Path (Join-Path $packagePath '..\..\..')
$venvPython = Join-Path $repoRoot '.venv\Scripts\python.exe'
$pythonExe = if (Test-Path $venvPython) { $venvPython } else { 'python' }

Push-Location -LiteralPath $packagePath
try {
    if (-not $SkipAnalysis) {
        & $pythonExe 'code\analyze_cities.py' > (Join-Path $buildPath 'analyze-summary.txt')
        if ($LASTEXITCODE -ne 0) { throw 'code/analyze_cities.py failed.' }
    }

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
    $blg = Get-Content -LiteralPath (Join-Path $buildPath 'paper.blg') -Raw -Encoding UTF8
    $patterns = @(
        'Missing character:',
        'There were undefined references',
        'There were undefined citations',
        'Label\(s\) may have changed',
        'Overfull \\hbox',
        'Overfull \\vbox',
        'Underfull \\hbox',
        'Underfull \\vbox',
        'multiply defined',
        'LaTeX Font Warning',
        'LaTeX Warning:',
        'Package .* Warning'
    )
    $problems = @()
    foreach ($line in ($log -split "`r?`n")) {
        foreach ($p in $patterns) {
            if ($line -match $p) { $problems += $line; break }
        }
    }
    foreach ($line in ($blg -split "`r?`n")) {
        if ($line -match '^Warning--') {
            $problems += "BibTeX: $line"
        }
    }
    if ($problems.Count -gt 0) {
        Write-Warning ("Typesetting/BibTeX warnings detected:`n" + ($problems -join "`n"))
    } else {
        Write-Output 'Log audit clean: 0 errors, 0 Overfull, 0 Underfull, 0 LaTeX/package/font warnings, 0 BibTeX warnings.'
    }

    $builtPdf = Join-Path $buildPath 'paper.pdf'
    Copy-Item -LiteralPath $builtPdf -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath $builtPdf -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Output "Built paper.pdf and '$pdfName'."
}
finally {
    Pop-Location
}
