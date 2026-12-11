"""The Emerging Computing Workbench's engines, built.

The Emerging Computing Workbench asks the API's physical-computing engines (``science.physical_computing``): one for the account alone (``ledger``)
and one for each family of substrates, each a program around ``api/cpp/science/physical_computing/<family>.hpp`` and the
domain's simulators, built by ``science.engines`` into ``data/cache/engines/api/physical-computing/<name>/`` and current while
none of the files it was built from changes. No engine holds every simulator, so that each builds in its own time and a
family that fails to build leaves the others working.

Usage::

    python applications/emerging-computing-workbench/engine.py build [<name> …] [--force]   the ledger and the named families (all written ones)
    python applications/emerging-computing-workbench/engine.py status                        which are built and current
    python applications/emerging-computing-workbench/engine.py recipe                        write recipe.json, a step for each engine written
"""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402

DONE = "data/cache/engines/api/physical-computing/{name}/build.json"


def recipe() -> dict:
    """The recipe the page runs: the ledger first, then a step for each family whose engine is written."""
    steps = [{"id": "ledger", "title": "The ledger: the account of a verified result alone", "run": ["applications/emerging-computing-workbench/engine.py", "build", "ledger"],
              "done": DONE.format(name="ledger")}]
    for name in pc.families():
        steps.append({"id": name, "title": f"The {name.replace('_', ' ')} family's simulators", "run": ["applications/emerging-computing-workbench/engine.py", "build", name],
                      "done": DONE.format(name=name)})
    return {"title": "The Emerging Computing Workbench's engines",
            "about": ("The API's physical-computing engines, compiled with g++ 11 or later into data/cache/engines/api/physical-computing/: the ledger "
                      "and one engine for each family of substrates, a minute or two each. Each is compiled again when its sources change. The workbench "
                      "needs no data: every run is a simulation, and every figure of energy is declared in the domain's profiles, systems "
                      "and device presets."),
            "steps": steps}


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Build the Emerging Computing Workbench's engines.")
    parser.add_argument("command", choices=["build", "status", "recipe"])
    parser.add_argument("names", nargs="*", help="the engines to build (ledger and families); all written ones by default")
    parser.add_argument("--force", action="store_true")
    args = parser.parse_args(argv)
    if args.command == "status":
        print(json.dumps(pc.status(), indent=2))
        return 0
    if args.command == "recipe":
        (APP / "recipe.json").write_text(json.dumps(recipe(), indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print(f"recipe.json: {len(recipe()['steps'])} steps")
        return 0
    names = args.names or ["ledger", *pc.families()]
    ok = True
    for name in names:
        ok = pc.engine(name).build(force=args.force) and ok
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
