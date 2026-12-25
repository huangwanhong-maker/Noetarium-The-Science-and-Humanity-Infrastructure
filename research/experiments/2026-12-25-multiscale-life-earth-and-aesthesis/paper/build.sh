#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
lualatex -interaction=nonstopmode manuscript.tex
bibtex manuscript
lualatex -interaction=nonstopmode manuscript.tex
lualatex -interaction=nonstopmode manuscript.tex
echo "BUILD_COMPLETE: manuscript.pdf"
