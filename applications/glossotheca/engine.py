"""Glossotheca's engine: the API's linguistics engine (``api/cpp/engines/linguistics/main.cpp``, a program around
``api/cpp/science/linguistics.hpp``), compiled by ``science.engines`` with g++ (natively, or in WSL under the sessions' shared
lock) into ``data/cache/engines/api/linguistics/``, and current while none of the files it was built from changes. The server keeps
it running and asks it through ``science.linguistics``; a script asks the same engine.

Usage::

    python applications/glossotheca/engine.py build [--force]
    python applications/glossotheca/engine.py status
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import linguistics  # noqa: E402

ENGINE = linguistics.ENGINE


def status() -> dict:
    s = ENGINE.status()
    return {"built": s["built"], "current": s["current"], "engines": {"linguistics": s}}


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Glossotheca's engine")
    sub = parser.add_subparsers(dest="command", required=True)
    b = sub.add_parser("build")
    b.add_argument("--force", action="store_true")
    sub.add_parser("status")
    args = parser.parse_args(argv)
    if args.command == "status":
        print(json.dumps(status(), indent=1))
        return 0
    return 0 if ENGINE.build(force=args.force) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
