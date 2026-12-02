"""Makes the catalogue's form charters for the six kinds whose charters the presets first gave (commons, guild, cooperative, polity,
foundation, league): each preset's charter with the parts that a group formed within another needs (the design record of 2026-12-02,
*Groups At Every Scale*; thesmos's decisions 0016 to 0019). The presets stay as they are, since records sealed on them replay; the
forms are what a new group is founded on.

What each form gains over its preset:

- levels of amendment that bind (``amendment.parts``), and proposals that lapse (``tempi``);
- continuity: a residual decision by which its widest body fills an office no ordinary rule can fill, holdover where an office has a
  term, and an acting holder where the charter has a second office;
- formation: working groups formed as of right by two holders, and committees chartered by a count of its widest body, each bound
  to answer outsiders' claims and to form nothing itself;
- passports accepted from upstream, and reports for the office of status taken from upstream too, so that the group works from its
  first day whoever holds its offices;
- no route that names a group outside it (the presets' petitions carried to a league of a study).

    python domains/communities/forms/tests/make_forms.py            # writes domains/communities/forms/data/<kind>.json
    python domains/communities/forms/tests/make_forms.py --check    # exits 1 if a file on disk differs from what it would write

The files it writes are kept in the repository and are what the catalogue names; a check of the domain (``check_forms``) holds each
to admission and viability, and this script's own ``--check`` holds the files to this description.
"""

from __future__ import annotations

import copy
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
DATA = HERE.parent / "data"
PRESETS = HERE.parents[1] / "presets" / "data"

GROUPS_WITHIN = ["claims.outsiders is 'true'", "not formation is present"]

# For each kind: its purpose as a form; the office that keeps its register (and decides nothing alone here); its widest body, which
# reviews, fills vacancies and charters committees, with the unit its counts use; who may sit on a committee; the office that acts
# while the first is vacant, if the charter has one.
FORMS = {
    "commons": {
        "purpose": "A shared holding kept open: anyone answerable may contribute to it, and what is deposited is checked by another origin before it is kept.",
        "registrar": "steward", "body": "reviewers", "count by": "origin", "committee": ["steward", "reviewer", "contributor"], "if vacant": ["reviewer"]},
    "guild": {
        "purpose": "Specialists in one method: entered by assessed competence, with a bench of tools its members use.",
        "registrar": "steward", "body": "members", "count by": "origin", "committee": ["member", "reviewer", "steward"], "if vacant": ["reviewer"]},
    "cooperative": {
        "purpose": "Members who pool means and draw on them by quota, by mandate and by need, one vote an origin.",
        "registrar": "board", "body": "assembly", "count by": "origin", "committee": ["member", "board"], "if vacant": []},
    "polity": {
        "purpose": "A group that governs a common matter by an assembly, magistrates and juries drawn by lot, with public records.",
        "registrar": "magistrate", "body": "assembly", "count by": "person", "committee": ["citizen", "magistrate"], "if vacant": []},
    "foundation": {
        "purpose": "Trustees who hold an endowment for the purpose its deed states and award grants from it as posted work.",
        "registrar": "trustee", "body": "trustees", "count by": "person", "committee": ["trustee", "officer"], "if vacant": []},
    "league": {
        "purpose": "A group whose members are groups, each speaking through its envoys, with offices that serve them and a panel for their disputes.",
        "registrar": "secretary", "body": "council", "count by": "community", "committee": ["envoy", "secretary"], "if vacant": []},
}


def form(kind: str) -> dict:
    f = FORMS[kind]
    c = copy.deepcopy(json.loads((PRESETS / f"{kind}.json").read_text(encoding="utf-8")))
    c["name"], c["order"], c["purpose"] = kind, kind, f["purpose"]

    # Levels that bind, and proposals that lapse.
    c["amendment"]["parts"] = {}
    c["tempi"] = {"operative": 0, "deliberative": 1, "constitutional": 2, "proposals lapse after": 20}

    # Continuity: the widest body fills what no ordinary rule can; an office with a term is held over; a second office acts in a vacancy.
    c["aggregation"]["fill a vacancy"] = {"body": f["body"], "rule": "any one", "count by": f["count by"], "tempo": "operative"}
    c["continuity"] = {"residual": "fill a vacancy"}
    office = c["boundary"][f["registrar"]]
    if "term" in office:
        office["on expiry"] = "holdover"
    if f["if vacant"]:
        office["if vacant"] = list(f["if vacant"])

    # Formation: working groups as of right, committees by a count of the widest body.
    c["aggregation"]["charter a group"] = {"body": f["body"], "rule": "majority", "count by": f["count by"], "tempo": "deliberative"}
    c["formation"] = {
        "registrar": f["registrar"], "review": f["body"], "term": 3, "silence": "review",
        "kinds": {
            "working group": {"founders": {"who": "any position", "at least": 2}, "by": "rule", "requires": list(GROUPS_WITHIN), "limit": 12, "term": 60,
                              "binding": "amendments", "note": "Formed as of right by two holders for one task, for a term."},
            "committee": {"founders": list(f["committee"]), "by": {"decision": "charter a group"}, "requires": list(GROUPS_WITHIN), "limit": 6,
                          "binding": "amendments", "note": f"Chartered by a count of the {f['body']} to prepare or decide one kind of matter."},
        },
    }

    # Passports from upstream, and reports for the office of status from upstream too.
    c["passports"] = {"accepted from": "upstream", "require": list((c.get("passports") or {}).get("require", [])),
                      "status by": c["passports"]["status by"], "status also by": "upstream"}

    # No route that names a group outside this one; no compact named that the charter does not hold.
    petitions = (c.get("routes") or {}).get("petitions") or {}
    for name in [n for n, r in petitions.items() if isinstance(r, dict) and r.get("by") == "carried"]:
        del petitions[name]
    if isinstance(c.get("external"), dict):
        c["external"]["compacts"] = []
        c["external"].pop("listed in", None)
    return c


def written(c: dict) -> str:
    """The charter as the forms are kept: one part a line where it fits, two spaces of indentation."""
    lines = ["{"]
    keys = list(c)
    for i, k in enumerate(keys):
        v = c[k]
        tail = "," if i < len(keys) - 1 else ""
        flat = json.dumps(v, ensure_ascii=False)
        if not isinstance(v, (dict, list)) or len(flat) <= 150:
            lines.append(f"  {json.dumps(k)}: {flat}{tail}")
            continue
        if isinstance(v, dict):
            lines.append(f"  {json.dumps(k)}: {{")
            inner = list(v)
            for j, kk in enumerate(inner):
                lines.append(f"    {json.dumps(kk, ensure_ascii=False)}: {json.dumps(v[kk], ensure_ascii=False)}{',' if j < len(inner) - 1 else ''}")
            lines.append(f"  }}{tail}")
        else:
            lines.append(f"  {json.dumps(k)}: [")
            for j, x in enumerate(v):
                lines.append(f"    {json.dumps(x, ensure_ascii=False)}{',' if j < len(v) - 1 else ''}")
            lines.append(f"  ]{tail}")
    lines.append("}")
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    check = "--check" in argv
    differ = []
    for kind in FORMS:
        text = written(form(kind))
        assert json.loads(text) == form(kind)
        path = DATA / f"{kind}.json"
        if check:
            if not path.is_file() or path.read_text(encoding="utf-8").replace("\r\n", "\n") != text:
                differ.append(path.name)
        else:
            path.write_text(text, encoding="utf-8", newline="\n")
            print("wrote", path.relative_to(HERE.parents[3]).as_posix())
    if check:
        print("the forms on disk are as this script writes them" if not differ else "these forms differ from what this script writes: " + ", ".join(differ))
    return 1 if differ else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
