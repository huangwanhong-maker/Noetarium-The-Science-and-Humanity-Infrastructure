# Builds the book the communities wrote:  powershell -NoProfile -File .\build.ps1 [society folder]
# The secretariat's typesetter (applications/koinonia/koinonia/typeset.py) sets the adopted book from the society's record into
# book.tex, chapters/, annex-statistics.tex and annex-making.tex; XeLaTeX then runs twice in WSL (the contents need the second pass).
# Nothing here writes a word of the book. Auxiliary files are kept in .build/.
# -CommunitiesOnly sets the communities' edition: their adopted sections alone, without the sections completed after the run.
param([string]$Society = '', [switch]$CommunitiesOnly, [string]$NodeStore = '',
      [switch]$PartialProof, [string]$OutputDirectory = '')
$ErrorActionPreference = 'Stop'
$packagePath = $PSScriptRoot
$root = Resolve-Path (Join-Path $packagePath '..\..\..')
if (-not $Society) { $Society = Join-Path $root 'data\cache\koinonia\societies\book-models' }
if ($NodeStore) {
    if ($CommunitiesOnly) { throw 'Choose either the communities edition or the completion node edition.' }
    $NodeStore = (Resolve-Path -LiteralPath $NodeStore).Path
    $Society = (Resolve-Path -LiteralPath $Society).Path
    if (-not $OutputDirectory) {
        $editionName = if ($PartialProof) { 'node-proof' } else { 'completed' }
        $OutputDirectory = Join-Path $root "data\cache\koinonia-editions\$editionName"
    }
    $packagePath = [IO.Path]::GetFullPath($OutputDirectory)
    if ($packagePath -eq $PSScriptRoot -or $packagePath.StartsWith($PSScriptRoot + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw 'Choose a separate output folder for the node edition.'
    }
} elseif ($PartialProof -or $OutputDirectory) { throw '-PartialProof and -OutputDirectory require -NodeStore.' }
$buildPath = Join-Path $packagePath '.build'
New-Item -ItemType Directory -Path $buildPath -Force | Out-Null

Push-Location -LiteralPath $packagePath
try {
    $env:PYTHONIOENCODING = 'utf-8'
    $env:PYTHONPATH = (Join-Path $root 'applications\koinonia') + ';' + (Join-Path $root 'api\python')
    Push-Location -LiteralPath (Join-Path $root 'applications\koinonia')
    $edition = @()
    if ($CommunitiesOnly) { $edition = @('--communities-only') }
    if ($NodeStore) {
        $edition = @('--node-store', $NodeStore)
        if ($PartialProof) { $edition += '--partial-proof' }
    }
    try { & python -m koinonia.typeset $Society $packagePath @edition } finally { Pop-Location }
    if ($LASTEXITCODE -ne 0) { throw 'The typesetter failed.' }
    for ($pass = 1; $pass -le 2; $pass++) {
        & wsl --exec xelatex '-interaction=nonstopmode' '-halt-on-error' '-output-directory=.build' 'book.tex' > (Join-Path $buildPath "xelatex-pass-$pass.txt")
        if ($LASTEXITCODE -ne 0) { throw "XeLaTeX pass $pass failed. See .build/xelatex-pass-$pass.txt." }
    }
    Copy-Item -LiteralPath (Join-Path $buildPath 'book.pdf') -Destination (Join-Path $packagePath 'book.pdf') -Force
    if ($CommunitiesOnly) {
        Copy-Item -LiteralPath (Join-Path $buildPath 'book.pdf') -Destination (Join-Path $packagePath "Seventeen Goals, Fifteen Years (The Communities' Edition).pdf") -Force
    }
    Write-Output 'Built book.pdf.'
}
finally { Pop-Location }
