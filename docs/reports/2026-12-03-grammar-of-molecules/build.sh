#!/bin/sh
# Builds the paper:  sh build.sh   (in Linux or WSL, from any directory)
# The numbers are written from the experiment's results by values.py, which also holds the text's statements to them, and
# the tables that list a grammar or a derivation by listings.py; the
# figures are copied from the experiment's figures/ (drawn by its figures.py); XeLaTeX and BibTeX make paper.pdf, and a copy
# is kept under the paper's title. Auxiliary files are kept in .build/. The build stops on a missing value, citation or label.
set -e
here=$(cd "$(dirname "$0")" && pwd)
cd "$here"
figures="../../../research/experiments/2026-12-03-grammar-of-molecules/figures"
mkdir -p .build figures
python3 values.py
python3 listings.py
cp "$figures"/ladder.pdf "$figures"/curve.pdf "$figures"/sizes.pdf "$figures"/told.pdf "$figures"/classes.pdf "$figures"/strain.pdf figures/
xelatex -interaction=nonstopmode -halt-on-error -output-directory=.build paper.tex > .build/xelatex-1.txt
cp references.bib .build/
(cd .build && bibtex paper > bibtex.txt)
for pass in 2 3; do
    xelatex -interaction=nonstopmode -halt-on-error -output-directory=.build paper.tex > .build/xelatex-$pass.txt
done
if grep -E "Citation .* undefined|Reference .* undefined|There were undefined" .build/paper.log; then
    echo "undefined citations or references: see .build/paper.log" >&2
    exit 1
fi
if grep -q "Warning--I didn't find a database entry" .build/bibtex.txt; then
    grep "Warning--I didn't find" .build/bibtex.txt >&2
    exit 1
fi
cp .build/paper.pdf paper.pdf
cp .build/paper.pdf "Simplicial Stochastic Grammars of Molecules.pdf"
echo "Built paper.pdf."
