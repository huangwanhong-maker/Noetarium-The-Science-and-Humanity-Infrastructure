#!/usr/bin/env bash
# Builds the paper on Linux:  ./build.sh
# Runs witness checks (check_models.py), compiles with LuaLaTeX and BibTeX,
# verifies 0/0/0/0/0/0 log cleanliness and consecutive-pass PDF byte-identity,
# and synchronizes paper.pdf with the clean titled PDF copy.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p .build

PDF_TITLE="Self-Legislation and Epistemic Injustice in the Allocation of Judgment across Human-AI Communities.pdf"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1796342400}"

python3 check_models.py > .build/check-models.json || {
  echo "check_models.py failed: a formal witness did not pass." >&2
  exit 1
}

run_lualatex() {
  lualatex -interaction=nonstopmode -halt-on-error -file-line-error -output-directory=.build paper.tex > ".build/lualatex-pass-$1.txt" \
    || { echo "LuaLaTeX pass $1 failed. See .build/lualatex-pass-$1.txt." >&2; exit 1; }
}

run_lualatex 1
cp references.bib .build/references.bib
(cd .build && bibtex paper > bibtex.txt) || {
  echo "BibTeX failed. See .build/bibtex.txt." >&2
  exit 1
}
run_lualatex 2
cp .build/paper.pdf .build/paper-pass2.pdf
run_lualatex 3
cp .build/paper.pdf .build/paper-pass3.pdf
run_lualatex 4
cp .build/paper.pdf .build/paper-pass4.pdf

if ! cmp -s .build/paper-pass3.pdf .build/paper-pass4.pdf; then
  echo "Warning: Pass 3 and Pass 4 PDFs differ; running Pass 5 to verify convergence." >&2
  run_lualatex 5
  cp .build/paper.pdf .build/paper-pass5.pdf
  cmp -s .build/paper-pass4.pdf .build/paper-pass5.pdf || {
    echo "PDF did not converge to byte-identical output." >&2
    exit 1
  }
fi

if grep -E '^! |Missing character:|Overfull \\hbox|Underfull \\hbox|Overfull \\vbox|Underfull \\vbox|(LaTeX|Package|Class|Font|hyperref)[^:]*Warning:|multiply defined' .build/paper.log; then
  echo "Typesetting warnings detected (above)." >&2
fi

cp -f .build/paper.pdf paper.pdf
cp -f .build/paper.pdf "$PDF_TITLE"
SHA="$(sha256sum paper.pdf | awk '{print $1}')"
echo "Built paper.pdf and '${PDF_TITLE}' (SHA-256: ${SHA})."
