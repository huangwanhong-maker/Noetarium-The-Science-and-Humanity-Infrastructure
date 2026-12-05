# Builds "Global Report on Generative Wealth in Urban Design"
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'Global Report on Generative Wealth in Urban Design.pdf'

$repoRoot = Resolve-Path (Join-Path $packagePath '..\..\..')
$venvPython = Join-Path $repoRoot '.venv\Scripts\python.exe'
$pythonExe = if (Test-Path $venvPython) { $venvPython } else { 'python' }

Push-Location -LiteralPath $packagePath
try {
    & $pythonExe 'code\analyze_global_cloud.py' > (Join-Path $buildPath 'global-summary.json')
    if ($LASTEXITCODE -ne 0) { throw 'code/analyze_global_cloud.py failed.' }

    & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'xelatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'XeLaTeX pass 1 failed.' }

    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed.' }

    for ($passNumber = 2; $passNumber -le 4; $passNumber++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "xelatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $passNumber failed." }
    }

    $log = Get-Content -LiteralPath (Join-Path $buildPath 'paper.log') -Raw -Encoding UTF8
    $patterns = @('Missing character:','There were undefined references','There were undefined citations','Label\(s\) may have changed','Overfull \\hbox','Overfull \\vbox','multiply defined')
    $problems = @()
    foreach ($line in ($log -split "`r?`n")) {
        foreach ($p in $patterns) {
            if ($line -match $p) { $problems += $line; break }
        }
    }
    if ($problems.Count -gt 0) {
        Write-Warning "Typesetting warnings detected:"
        $problems | ForEach-Object { Write-Host $_ }
    }

    $builtPdf = Join-Path $buildPath 'paper.pdf'
    Copy-Item -LiteralPath $builtPdf -Destination (Join-Path $packagePath 'paper.pdf') -Force
    Copy-Item -LiteralPath $builtPdf -Destination (Join-Path $packagePath $pdfName) -Force
    Write-Host "Built paper.pdf and '$pdfName'."
}
finally {
    Pop-Location
}
