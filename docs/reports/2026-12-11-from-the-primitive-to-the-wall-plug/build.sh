#!/bin/sh
# Builds the technical note:  sh build.sh   (in Linux or WSL, from any directory)
# The numbers and tables are written from the study's results by values.py, which also holds the text's statements to
# them; the figures are drawn from the same results by figures.py; XeLaTeX and BibTeX make paper.pdf, and a copy is kept
# under the note's title. Auxiliary files are kept in .build/. The build stops on a missing value, citation or label.
set -e
here=$(cd "$(dirname "$0")" && pwd)
cd "$here"
mkdir -p .build figures tables
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-1797033600}
export SOURCE_DATE_EPOCH
export FORCE_SOURCE_DATE=1
python3 checks/verify_formal_examples.py
python3 values.py
python3 figures.py
xelatex -interaction=nonstopmode -halt-on-error -output-directory=.build paper.tex > .build/xelatex-1.txt
cp references.bib .build/
(cd .build && bibtex paper > bibtex.txt)
for pass in 2 3 4 5; do
    xelatex -interaction=nonstopmode -halt-on-error -output-directory=.build paper.tex > .build/xelatex-$pass.txt
    if [ "$pass" -ge 3 ]; then
        sha256sum .build/paper.pdf > .build/pdf-pass-$pass.sha256
    fi
done
cmp .build/pdf-pass-3.sha256 .build/pdf-pass-4.sha256
cmp .build/pdf-pass-4.sha256 .build/pdf-pass-5.sha256
if grep -E "Citation .* undefined|Reference .* undefined|There were undefined" .build/paper.log; then
    echo "undefined citations or references: see .build/paper.log" >&2
    exit 1
fi
if grep -q "Warning--I didn't find a database entry" .build/bibtex.txt; then
    grep "Warning--I didn't find" .build/bibtex.txt >&2
    exit 1
fi
cp .build/paper.pdf paper.pdf
cp .build/paper.pdf "Towards Simulators of Emerging Computing and Their Energy Profiling from an Integrative Dynamical Systems View.pdf"
python3 checks/audit_revision.py
echo "Built paper.pdf."
