#!/usr/bin/env bash
# Build and run the regimes of norm formation, then draw their figures.
#
#   bash research/experiments/2026-12-04-norms-as-constraints/run.sh
#
# Needs g++ 11 or later (in WSL on the development machine) and Python with matplotlib. The program is built under
# ~/.cache/science-build/, never in the repository; it writes regimes.json beside this file, and figures.py writes
# assets/gallery/norms-01-regimes.jpg and norms-02-stochastic-stability.jpg. Every draw comes from a keyed stream,
# so a run reproduces regimes.json byte for byte.
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
root="$(cd "$here/../../.." && pwd)"
flags=()
while IFS= read -r d; do flags+=("-I$d"); done < <(
  for lib in calx morphe physis tyche nomos; do find "$root/foundations/$lib" -type d -name include -prune; done)
build="${HOME}/.cache/science-build/norms-regimes"
mkdir -p "$build"
g++ -std=c++20 -O2 "${flags[@]}" "$here/regimes.cpp" -o "$build/regimes"
"$build/regimes" "$here/regimes.json"
python3 "$here/figures.py"
