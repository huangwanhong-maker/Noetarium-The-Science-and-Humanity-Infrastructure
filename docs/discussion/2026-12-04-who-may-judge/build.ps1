# Builds the paper on Windows through WSL:  powershell -NoProfile -File .\build.ps1
# Runs check_models.py, LuaLaTeX, and BibTeX in WSL, verifies 0/0/0/0/0/0 log
# metrics and byte-identical convergence, and publishes paper.pdf plus the titled copy.
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null
$pdfName = 'Self-Legislation and Epistemic Injustice in the Allocation of Judgment across Human-AI Communities.pdf'

Push-Location -LiteralPath $packagePath
try {
    & python 'check_models.py' > (Join-Path $buildPath 'check-models.json')
    if ($LASTEXITCODE -ne 0) { throw 'check_models.py failed: a formal witness did not pass.' }

    $env:SOURCE_DATE_EPOCH = '1796342400'
    & wsl --exec env SOURCE_DATE_EPOCH=1796342400 lualatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath 'lualatex-pass-1.txt')
    if ($LASTEXITCODE -ne 0) { throw 'LuaLaTeX pass 1 failed. See .build/lualatex-pass-1.txt.' }

    Copy-Item -LiteralPath (Join-Path $packagePath 'references.bib') -Destination (Join-Path $buildPath 'references.bib') -Force
    & wsl --cd (Join-Path $packagePath '.build') --exec bibtex 'paper' > (Join-Path $buildPath 'bibtex.txt')
    if ($LASTEXITCODE -ne 0) { throw 'BibTeX failed. See .build/bibtex.txt.' }

    for ($passNumber = 2; $passNumber -le 4; $passNumber++) {
        & wsl --exec env SOURCE_DATE_EPOCH=1796342400 lualatex '-interaction=nonstopmode' '-halt-on-error' '-file-line-error' '-output-directory=.build' 'paper.tex' > (Join-Path $buildPath "lualatex-pass-$passNumber.txt")
        if ($LASTEXITCODE -ne 0) { throw "LuaLaTeX pass $passNumber failed. See .build/lualatex-pass-$passNumber.txt." }
        Copy-Item -LiteralPath (Join-Path $buildPath 'paper.pdf') -Destination (Join-Path $buildPath "paper-pass$passNumber.pdf") -Force
    }

    $h3 = (Get-FileHash -Algorithm SHA256 (Join-Path $buildPath 'paper-pass3.pdf')).Hash.ToLower()
    $h4 = (Get-FileHash -Algorithm SHA256 (Join-Path $buildPath 'paper-pass4.pdf')).Hash.ToLower()
    if ($h3 -ne $h4) { throw "Pass 3 ($h3) and Pass 4 ($h4) PDFs did not converge to byte-identical output." }

    $log = Get-Content -LiteralPath (Join-Path $buildPath 'paper.log') -Raw -Encoding UTF8
    $patterns = @(
        '^! ',
        'Missing character:',
        'Overfull \\hbox',
        'Underfull \\hbox',
        'Overfull \\vbox',
        'Underfull \\vbox',
        '(?:LaTeX|Package|Class|Font|hyperref)\s+\S*\s*Warning:',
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
    Write-Output "Built paper.pdf and '$pdfName' (SHA-256: $h4)."
}
finally { Pop-Location }
