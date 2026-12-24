"""Check manuscript cross-references and agreement with the packaged supplementary data.

Run from any directory. This reader checks the distributed files without Git or TeX.
To recompute the evidence from the original Git objects, use audit.py --check.
"""

from collections import Counter
import csv
from pathlib import Path
import re


PAPER = Path(__file__).resolve().parents[1]
FLOAT = re.compile(r"\\begin\{(table|figure)(\*?)\}(.*?)\\end\{\1\2\}", re.DOTALL)
LABEL = re.compile(r"\\label\{([^{}]+)\}")
REFERENCE = re.compile(r"\\(?:ref|pageref|eqref|autoref)\{([^{}]+)\}")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_table(relative):
    with (PAPER / relative).open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream, delimiter="\t"))


def read_tex(relative):
    source = (PAPER / relative).read_text(encoding="utf-8")
    source = re.sub(r"(?<!\\)%[^\n]*", "", source)
    return re.sub(r"\\(?:input|include)\{([^{}]+)\}",
                  lambda m: read_tex(Path(m[1]).with_suffix(".tex")), source)


def check_citations(tex):
    files = re.search(r"\\bibliography\{([^}]+)\}", tex)
    require(files, "Missing bibliography declaration")
    keys = {}
    for name in files[1].split(","):
        bib = (PAPER / name.strip()).with_suffix(".bib").read_text(encoding="utf-8")
        for key in re.findall(r"^\s*@\w+\s*\{\s*([^,\s]+)\s*,", bib, re.MULTILINE):
            require(key not in keys, f"Duplicate bibliography key: {key}")
            keys[key] = name.strip()
    citations = re.findall(r"\\cite\w*\*?(?:\[[^\]]*\])*\{([^{}]+)\}", tex)
    cited = {key.strip() for group in citations for key in group.split(",")}
    require(cited == keys.keys(), f"Cited keys and bibliography differ: {sorted(cited ^ keys.keys())}")
    ledger = read_table("refs/VERIFICATION_LEDGER.tsv")
    verified = {row["key"] for row in ledger if row["status"] == "VERIFIED"}
    external = {key for key, source in keys.items() if source == "refs/references"}
    require(verified == external and len(ledger) == len(verified), "External source ledger mismatch")
    materials = (PAPER / "refs/project.bib").read_text(encoding="utf-8")
    project = set(re.findall(r"^\s*@\w+\s*\{\s*([^,\s]+)\s*,", materials, re.MULTILINE))
    inventory = read_table("refs/PROJECT_SOURCES.tsv")
    require(project == {row["key"] for row in inventory}, "Project source inventory mismatch")
    require(all(re.fullmatch(r"[0-9a-fA-F]{64}", row["sha256"]) for row in inventory),
            "Project source inventory contains an invalid SHA-256 digest")
    return len(external), len(project)


def check_headings(tex):
    headings = re.findall(r"\\(?:section|subsection|lead|term)\*?\{([^{}]+)\}", tex)
    require(r"\section{Introduction}" in tex, "Missing Introduction")
    captions = re.findall(r"\\caption\{([^{}]+)\}", tex)
    for heading in headings + [caption.split(".")[0] for caption in captions]:
        words = re.findall(r"[A-Za-z]+(?:'[a-z]+)?", heading)
        require("?" not in heading and all(word[0].isupper() for word in words),
                f"Review title capitalization or form: {heading}")


def check_floats(tex):
    labels = Counter(LABEL.findall(tex))
    duplicates = [key for key, count in labels.items() if count > 1]
    require(not duplicates, f"Duplicate manuscript labels: {duplicates}")
    unresolved = set(REFERENCE.findall(tex)) - labels.keys()
    require(not unresolved, f"Unresolved cross-references: {sorted(unresolved)}")
    prose = FLOAT.sub("", tex)
    blocks = {}
    for match in FLOAT.finditer(tex):
        kind, _, contents = match.groups()
        local = LABEL.findall(contents)
        require(len(local) == 1 and re.search(r"\\caption(?:\[[^\]]*\])?\{\s*[^}\s]", contents),
                f"{kind} needs a caption and a unique label")
        key = local[0]
        reference = rf"\b{kind.capitalize()}(?:~|\s)+\\ref\{{{re.escape(key)}\}}"
        require(re.search(reference, prose), f"{key} has no named reference in the prose")
        blocks[key] = contents
    return blocks


def check_audit(table):
    fields = ("rounds", "submissions", "admitted", "refused", "release_submissions",
              "release_admitted", "withheld_entries")
    runs = read_table("analysis/results.tsv")
    releases = read_table("analysis/release-events.tsv")
    names = {r["arrangement"] for r in runs}
    require(len(runs) == len(names), "Duplicate arrangements in the results")
    identities = {(r["arrangement"], r["journal_entry"]) for r in releases}
    require(len(identities) == len(releases), "Duplicate release event")
    require(all(r["arrangement"] in names and r["admitted"] in ("0", "1") for r in releases),
            "Unknown release arrangement or outcome")
    expected = {}
    for run in runs:
        name = run["arrangement"]
        label = "Bilateral credit" if name == "credit" else name.replace("-", " ").capitalize()
        values = [int(run[k]) for k in fields]
        rounds, submissions, admitted, refused, attempted_release, admitted_release, _ = values
        require(submissions == admitted + refused, f"{name}: submission counts differ")
        events = [r for r in releases if r["arrangement"] == name]
        require(len(events) == attempted_release and sum(int(r["admitted"]) for r in events) == admitted_release,
                f"{name}: release-event coverage differs")
        require(all(0 <= int(r["round"]) <= rounds and 1 <= int(r["journal_entry"]) <= int(run["journal_entries"])
                    for r in events), f"{name}: release event lies outside the archived run")
        expected[label] = values
    expected["Total"] = [None] + [sum(int(r[k]) for r in runs) for k in fields[1:]]
    printed = {}
    for line in table.splitlines():
        cells = [c.strip() for c in line.strip().removesuffix(r"\\").split("&")]
        if len(cells) == len(fields) + 1 and re.fullmatch(r"(?:\d+(?:,\d{3})*)?", cells[1]):
            require(cells[0] not in printed, f"Duplicate typeset row: {cells[0]}")
            printed[cells[0]] = [int(c.replace(",", "")) if c else None for c in cells[1:]]
    require(printed == expected, f"Audit table differs from supplements.\nPrinted {printed}\nExpected {expected}")
    return len(runs), len(releases)


if __name__ == "__main__":
    manuscript = read_tex("paper.tex")
    check_headings(manuscript)
    external, project = check_citations(manuscript)
    floats = check_floats(manuscript)
    runs, releases = check_audit(floats["tab:archival-outcomes"])
    print(f"Verified {external} external keys, {project} project keys, {len(floats)} referenced floats, "
          f"{runs} audit rows and their total, and {releases} release events.")
