#!/bin/bash
# Builds check_humanist.cpp against the foundations' headers with g++ in WSL, into checks/.build, and writes its answer to
# checks/humanist-check.txt. Run from WSL:  bash checks/run.sh   (or through build.ps1 when the answer is missing).
set -e
here="$(cd "$(dirname "$0")" && pwd)"
root="$(cd "$here/../../../.." && pwd)"
mkdir -p "$here/.build"
includes=()
for d in "$root"/foundations/*/*/include "$root"/foundations/*/*/*/include; do
  [ -d "$d" ] && includes+=("-I$d")
done
g++ -std=c++20 -O1 "${includes[@]}" -o "$here/.build/check_humanist" "$here/check_humanist.cpp"
set +e
"$here/.build/check_humanist" "$root/foundations/kybernesis/architectures/standard.arch" "$here/humanist.arch" > "$here/humanist-check.txt"
status=$?
set -e
cat "$here/humanist-check.txt"
exit $status
