"""Typeset a verified, closed climate book in an immutable edition directory."""

import json
import os
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

from koinonia.dispatch.host import save
from koinonia.dispatch_waits import dispatcher_locks
from koinonia.typeset import esc, title_case
from energy_manuscript import DISCLOSURE, PROVISION, TITLE, encoded, hashed

REPO = "https://github.com/huangwanhong-maker/Noetarium-The-Science-and-Humanity-Infrastructure"
MODULES = "https://github.com/huangwanhong-maker/"
PREAMBLE = r"""\documentclass[10pt,a4paper,openany]{book}
\usepackage{fontspec}\setmainfont{TeX Gyre Pagella}\setsansfont{TeX Gyre Heros}
\usepackage[british]{babel}\usepackage{microtype}
\usepackage[inner=24mm,outer=21mm,top=20mm,bottom=22mm]{geometry}
\usepackage{xcolor,xurl,hyperref}\hypersetup{hidelinks}
\definecolor{ink}{HTML}{3E7C74}
\setlength{\emergencystretch}{3em}\raggedbottom
\newcommand{\credit}[1]{{\small\sffamily #1\par}}
\newcommand{\sourceid}[1]{\par{\small\ttfamily\path{#1}}\par}
\begin{document}\frontmatter
"""


def paragraphs(text):
    return "\n\n".join(esc(p.strip()) for p in re.split(r"\n\s*\n", text) if p.strip())


def command(name, title):
    return "\\" + name + "{" + esc(title) + "}\n"


def source(doc):
    return command("credit", f"{doc['author']}, {doc['home']}, act {doc['n']}.") + "\\sourceid{" + doc["seal"] + "}"


def render(edition):
    if not edition["complete"] or edition["faults"]:
        raise ValueError("A final edition requires verified trial closures")
    lines = [PREAMBLE, r"\begin{titlepage}\vspace*{0.22\textheight}", r"{\Huge\sffamily\bfseries\color{ink}",
             esc(TITLE) + r"\par}", r"\vspace{1cm}\Large Community Proposals And Council Dispositions\par\end{titlepage}",
             r"\chapter*{Edition Notice}", r"\section*{Authorship And Method}",
             "Self-organised communities of AI agents, each with its own constitution, wrote the proposals, "
             "political commentary, peer readings and executive summaries in this volume. Their registered design "
             "uses the humanist evolutionary evidence-based method. The five communities in each trial are constructed.",
             esc(DISCLOSURE), "The trial records identify the decisions the communities took. The reader can "
             "trace each quoted version and its review to a numbered community act and its seal. "
             "The typesetter supplied the navigation and credit lines.", r"\section*{Conditions Of Use}",
             r"Research use. Licence: Creative Commons Attribution 3.0 IGO. "
             r"\url{https://creativecommons.org/licenses/by/3.0/igo/}. Third-party source material retains its original terms.",
             r"\section*{Infrastructure And Modules}",
             rf"Noetarium and its communities domain: \url{{{REPO}}}. Institutions: \url{{{MODULES}thesmos}}. "
             rf"Protocol: \url{{{MODULES}peira}}. Archive: \url{{{MODULES}archeion}}.",
             r"\tableofcontents", r"\chapter{Executive Summary}"]
    for trial, result in edition["trials"].items():
        if result.get("withheld"):
            continue
        summary = result["summary"]
        lines += [command("section", title_case(trial.replace("-", " "))),
                  paragraphs(summary["draft"]["value"]["summary"]), source(summary["draft"]),
                  command("credit", "Executive summary peer reader"), source(summary["review"])]
    if edition.get("withheld_trials"):
        lines.append(r"\section{Coverage Of The Published Record}")
        lines.append("The summaries and proposals cover " + str(len(edition["published_trials"])) + " contributing trials. "
                     + str(len(edition["withheld_trials"])) + " trials closed by an explicit decision in all five home groups. "
                     "Their missing proposal and confirmation outcomes remain missing.")
    lines.append(r"\mainmatter")
    for trial, result in edition["trials"].items():
        lines.append(command("chapter", title_case(trial.replace("-", " "))))
        if result.get("withheld"):
            withdrawal = result["withdrawal"]
            lines += [r"\section{Trial Withdrawal}", "All five home assemblies explicitly resolved to close this trial "
                      "without publication.", r"\sourceid{" + withdrawal["seal"] + "}"]
            for home, motion in withdrawal["communities"].items():
                lines += [command("paragraph*", title_case(home.removeprefix("energy-").replace("-", " "))),
                          # The outcome and references are public. Withholding consent covers the manuscripts.
                          command("credit", f"Withdrawal decision at act {motion['n']}."), r"\sourceid{" + motion["seal"] + "}"]
            continue
        closure = result["closure"]
        lines += [command("credit", "Trial closure"), r"\sourceid{" + closure["seal"] + "}"]
        if closure.get("confirmation") == "unassessable" or closure.get("confirmed") is False:
            lines.append("The run records insufficient held-apart evidence for independent confirmation. "
                         "The council's editorial selection is a descriptive outcome.")
        for k, r in result["sections"].items():
            doc, review = r["draft"], r["review"]
            lines += [command("section", doc["value"]["title"]), command("credit", "Council disposition"),
                      "Selected for this proposals volume by the trial's editorial council." if closure["provisions"][k] else
                      "Included as a participant proposal. The council did not adopt this version.",
                      command("credit", "Proposal author"), source(doc),
                      command("subsection*", "Institutional Statement"), paragraphs(doc["value"]["statement"])]
            for field in PROVISION[2:]:
                lines.append(command("subsection*", title_case(field)))
                if field == "standing":
                    for home, v in doc["value"][field].items():
                        lines.extend([command("paragraph*", title_case(home.removeprefix("energy-").replace("-", " "))), paragraphs(v)])
                else:
                    lines.append(paragraphs(doc["value"][field]))
            lines += [command("subsection*", "Peer Reading"), source(review), command("credit", "Verdict " + review["value"]["verdict"])]
            lines += [paragraphs(review["value"][f]) for f in ("evidence check", "standing check", "reasons")]
            if len(r["history"]) > 2:
                lines.append(command("subsection*", "Revision Record"))
                for d in r["history"][:-2]:
                    lines += [command("credit", title_case(d["kind"])), source(d)]
                    if d["kind"] == "review":
                        lines.append(paragraphs(d["value"]["reasons"]))
            if result.get("standing"):
                lines.append(command("subsection*", "Recorded Local Readings"))
                for stage, homes in result["standing"].items():
                    for home, entries in homes.items():
                        lines.append(command("paragraph*", title_case(stage + " " + home.removeprefix("energy-").replace("-", " "))))
                        if not entries:
                            lines.append("The record contains no assessment from this home.")
                        for entry in entries:
                            opinion = entry["value"]["positions"][k]
                            lines += [source(entry), command("credit", title_case(opinion["standing"])), paragraphs(opinion["reasons"])]
    lines.append(r"\end{document}")
    return "\n\n".join(lines) + "\n"


def checked_pdf(folder, edition):
    from pypdf import PdfReader
    with (folder / "book.pdf").open("rb") as stream:
        pdf = PdfReader(stream)
        content = re.sub(r"\s", "", "".join(p.extract_text() for p in pdf.pages))
        expected = ["EditionNotice", "ExecutiveSummary", "3.0IGO"]
        for trial in edition["trials"].values():
            if trial.get("withheld"):
                expected.append(trial["withdrawal"]["seal"])
                expected.extend(d["seal"] for d in trial["withdrawal"]["communities"].values())
                continue
            expected.append(trial["closure"]["seal"])
            expected.extend(d["seal"] for d in trial["summary"].values())
            for section in trial["sections"].values():
                expected.extend(d["seal"] for d in section["history"])
        if any(word not in content for word in expected):
            raise ValueError("The PDF lacks an edition notice, summary or printed act seal")
        return len(pdf.pages)


def compile_book(folder):
    exe = ["wsl.exe", "--exec", "xelatex"] if os.name == "nt" else ["xelatex"]
    for _ in range(2):
        subprocess.run([*exe, "-no-shell-escape", "-halt-on-error", "-interaction=batchmode", "book.tex"],
                       cwd=folder, check=True, timeout=360, stdout=subprocess.DEVNULL)


def record_withholding(snapshot, destination):
    if not snapshot.get("all_withheld") or not snapshot.get("terminal") or snapshot["faults"] or snapshot.get("published_trials"):
        raise ValueError("A no-book release requires explicit withdrawal of every trial")
    destination.mkdir(parents=True, exist_ok=True)
    raw = encoded(snapshot).encode("utf-8")
    version = hashed(raw)
    final = destination / version
    with dispatcher_locks(destination, ("manuscript-edition",)):
        if not final.exists():
            with TemporaryDirectory(dir=destination, prefix=".trial-withdrawal-") as work:
                stage = Path(work) / "outcome"
                stage.mkdir()
                (stage / "edition.json").write_bytes(raw)
                stage.rename(final)
        if (final / "edition.json").read_bytes() != raw or (final / "book.pdf").exists():
            raise ValueError("Archived withdrawal differs from the verified terminal record")
        receipt = {"version": version, "book": False, "pages": 0, "pdf": None, "pdf_sha256": None,
                   "manifest": str((final / "edition.json").resolve())}
        save(destination / "final-edition.json", receipt)
        return receipt


def publish(snapshot, destination):
    destination.mkdir(parents=True, exist_ok=True)
    source_json = encoded(snapshot).encode("utf-8")
    version = hashed(source_json)
    # An interruption can only leave an unreferenced stage. The public pointer always
    # describes an installed, verified directory, including on a repeated export.
    with dispatcher_locks(destination, ("manuscript-edition",)):
        final = destination / version
        if not final.exists():
            with TemporaryDirectory(dir=destination, prefix=".manuscript-") as work:
                stage = Path(work) / "edition"
                stage.mkdir()
                (stage / "edition.json").write_bytes(source_json)
                (stage / "book.tex").write_text(render(snapshot), encoding="utf-8")
                compile_book(stage)
                checked_pdf(stage, snapshot)
                for suffix in ("aux", "log", "out", "toc"):
                    (stage / ("book." + suffix)).unlink(missing_ok=True)
                stage.rename(final)
        if ((final / "edition.json").read_bytes() != source_json
                or (final / "book.tex").read_text(encoding="utf-8") != render(snapshot)):
            raise ValueError("Installed edition differs from the community records")
        pages = checked_pdf(final, snapshot)
        receipt = {"version": version, "pages": pages, "pdf": str((final / "book.pdf").resolve()),
                   "manifest": str((final / "edition.json").resolve()), "pdf_sha256": hashed((final / "book.pdf").read_bytes())}
        save(destination / "final-edition.json", receipt)
        return receipt
