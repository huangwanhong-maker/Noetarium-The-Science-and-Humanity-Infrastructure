#!/usr/bin/env bash
# Scrutinise the invented Gratuities Relief Act, its variations and the enforcement sweep, then draw the figures.
#
#   bash research/experiments/2026-12-04-scrutiny-of-a-law/run.sh
#
# Needs g++ 11 or later (in WSL on the development machine) and Python with numpy and matplotlib. The API's legislation engine is
# built by science.engines under data/cache/engines/ when stale; run.py writes scrutiny.json beside this file and figures.py writes
# assets/gallery/scrutiny-01-standings.jpg to scrutiny-04-enforcement.jpg. Every draw comes from a keyed stream, so a second run
# writes the same scrutiny.json.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
python3 "$here/run.py"
python3 "$here/figures.py"
