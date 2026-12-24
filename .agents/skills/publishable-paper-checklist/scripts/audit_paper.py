#!/usr/bin/env python3
"""
Automated pre-flight auditor for publishable academic papers in the Noetarium / KDS workspace.

Checks the seven core release gates defined in:
  knowlege-dissimulation-space/00-environment/15-publishable-paper-final-checklist.md

Usage:
  python .agents/skills/publishable-paper-checklist/scripts/audit_paper.py <paper_dir>
"""

from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path


# Gate 1: Colorful Markdown-like reference blocks and colored badges
GATE1_PATTERNS = [
    (re.compile(r"\\usepackage(?:\[[^\]]*\])?\{tcolorbox\}"), "tcolorbox package loaded"),
    (re.compile(r"\\begin\{(?:tcolorbox|keybox|formalbox|firewallbox|thirdpartybox)\b"), "Markdown-style callout box environment"),
    (re.compile(r"\\(?:colorbox|fcolorbox)\b"), "colored inline badge box"),
    (re.compile(r"\\textcolor\{(?!limf_pink|black|darkgray|gray)[^}]+\}"), "non-template colored text in manuscript"),
]

# Gate 2: Negative and defensive rhetorical forms (advisory / editorial review)
GATE2_PATTERNS = [
    (re.compile(r"\brather than\b", re.IGNORECASE), "negative contrast phrase ('rather than')"),
    (re.compile(r"\bnot\s+merely\b", re.IGNORECASE), "defensive contrast phrase ('not merely')"),
    (re.compile(r"\bnot\s+only\b[^.]{0,90}\bbut\b", re.IGNORECASE), "correlative negative contrast ('not only ... but')"),
    (re.compile(r"\bnot\s+[^.,;!?]{1,50},\s*but\b", re.IGNORECASE), "negative contrast ('not X, but Y')"),
    (re.compile(r"\binstead of\b", re.IGNORECASE), "negative framing ('instead of')"),
    (re.compile(r"\bdoes not\b[^.]{0,60}\brather\b", re.IGNORECASE), "defensive framing ('does not ... rather')"),
    (re.compile(r"\bdo not\b[^.]{0,60}\brather\b", re.IGNORECASE), "defensive framing ('do not ... rather')"),
]

# Gate 3: Em dashes
GATE3_UNICODE_EM = re.compile("\u2014")
GATE3_TEX_EM = re.compile(r"(?<!-)---(?!-)")

# Gate 4: Float-flushing and sparse-page triggers
GATE4_PATTERNS = [
    (re.compile(r"\\usepackage(?:\[[^\]]*\])?\{placeins\}"), "placeins package loaded"),
    (re.compile(r"\\FloatBarrier\b"), "manual \\FloatBarrier"),
    (re.compile(r"\\(?:clearpage|newpage)\b"), "manual page break (verify no sparse page created)"),
]

# Gate 5: Questioning forms and keyword-list-like titles
HEADING_RE = re.compile(r"\\(title|section|subsection|subsubsection|paragraph)\*?\{([^}]*)\}")
SLASH_OR_AMP_LIST_RE = re.compile(r"(?:/|\\&)")

# Gate 6: Strict top-of-page float placement
FLOAT_BEGIN_RE = re.compile(r"\\begin\{(figure|table)\*?\}(?:\[([^\]]*)\])?")

# Gate 9b: Internal series-number self-citations prohibited in standalone scholarly manuscripts
GATE9_SERIES_PATTERNS = [
    (re.compile(r"\bMonographs?[\s~]+(?:[IVX]+|\d+)\b"), "internal series-number label ('Monograph I..XIV'); use standard author-year \\citep{...}"),
    (re.compile(r"\bM-(?:I|II|III|IV|V|VI|VII|VIII|IX|X|XI|XII|XIII|XIV|XV)\b"), "internal series shorthand ('M-I..M-XIV'); use domain name or \\citep{...}"),
    (re.compile(r"\b(?:Ten|Eleven|Twelve|Thirteen|Fourteen|Fifteen)-Monograph\b", re.IGNORECASE), "internal series count label; use standalone domain framing"),
    (re.compile(r"\((?:VIII|IX|XI|XII|XIII|XIV|XV)\)"), "parenthetical internal series numeral ('(XIII)/(XIV)'); remove series numbering"),
]


def strip_tex_comments(line: str) -> str:
    """Remove unescaped TeX comments from a line."""
    out = []
    escaped = False
    for ch in line:
        if ch == "%" and not escaped:
            break
        out.append(ch)
        escaped = (ch == "\\") and not escaped
    return "".join(out)


def is_keyword_list_title(title_text: str) -> str | None:
    """Detect headings structured as comma-, slash-, ampersand-, or colon-stacked keyword lists."""
    clean = re.sub(r"\\[a-zA-Z]+\*?\{([^}]*)\}", r"\1", title_text)
    clean = re.sub(r"\s+", " ", clean).strip()
    if not clean:
        return None
    comma_count = clean.count(",")
    # Ignore C++ scope-resolution operators '::' when counting heading colons
    colon_count = re.sub(r"::", "", clean).count(":")
    slash_amp_count = len(SLASH_OR_AMP_LIST_RE.findall(clean))
    if comma_count >= 2:
        return f"possible keyword-list heading ({comma_count} commas): '{clean}'"
    if colon_count >= 2:
        return f"possible multi-colon stacked heading ({colon_count} colons): '{clean}'"
    if slash_amp_count >= 2:
        return f"possible slash/ampersand keyword pile ({slash_amp_count} separators): '{clean}'"
    return None


def collect_tex_files(paper_dir: Path) -> list[Path]:
    files: list[Path] = []
    for path in sorted(paper_dir.rglob("*.tex")):
        rel = path.relative_to(paper_dir).as_posix()
        if any(part.startswith(".") for part in path.relative_to(paper_dir).parts):
            continue
        if "build/" in rel or rel.startswith("build"):
            continue
        files.append(path)
    return files


def audit_sources(paper_dir: Path) -> dict[str, list[str]]:
    findings: dict[str, list[str]] = {
        "gate1_hard": [],
        "gate2_review": [],
        "gate3_hard": [],
        "gate4_review": [],
        "gate5_question_titles": [],
        "gate5_question_prose": [],
        "gate5_keyword_titles": [],
        "gate6_hard": [],
        "gate9_series_hard": [],
        "template_checks": [],
    }

    tex_files = collect_tex_files(paper_dir)
    bib_files = sorted(paper_dir.glob("*.bib"))
    readme_files = [p for p in [paper_dir / "README.md"] if p.exists()]

    for path in tex_files:
        rel = path.relative_to(paper_dir).as_posix()
        is_figure_file = rel.startswith("figures/") or "/figures/" in rel
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        in_verbatim_or_math = False
        for idx, raw in enumerate(lines, start=1):
            line = strip_tex_comments(raw)
            loc = f"{rel}:{idx}"

            # Gate 1
            if not is_figure_file:
                for pat, msg in GATE1_PATTERNS:
                    if pat.search(line):
                        findings["gate1_hard"].append(f"{loc}: {msg} -> {line.strip()[:100]}")

            # Gate 3 (Em dashes anywhere in TeX)
            if GATE3_UNICODE_EM.search(line) or GATE3_TEX_EM.search(line):
                findings["gate3_hard"].append(f"{loc}: em dash detected -> {line.strip()[:100]}")

            # Gate 4
            if not is_figure_file:
                for pat, msg in GATE4_PATTERNS:
                    if pat.search(line):
                        findings["gate4_review"].append(f"{loc}: {msg} -> {line.strip()[:100]}")

            # Gate 6 (Floats strictly [!t] or [t])
            if not is_figure_file:
                for m in FLOAT_BEGIN_RE.finditer(line):
                    env, opt = m.group(1), m.group(2)
                    if opt not in ("!t", "t"):
                        findings["gate6_hard"].append(
                            f"{loc}: \\begin{{{env}}}[{opt or ''}] must use [!t] or [t]"
                        )

            # Gate 9b (No internal series-number self-citations in prose/titles/tables)
            if not is_figure_file:
                line_no_code = re.sub(r"\\(?:code|nolinkurl|label|ref|eqref|cite[a-z]*)\{[^}]*\}", "", line)
                for pat, msg in GATE9_SERIES_PATTERNS:
                    if pat.search(line_no_code):
                        findings["gate9_series_hard"].append(f"{loc}: {msg} -> {line.strip()[:100]}")

            # Gate 5 (Headings)
            if not is_figure_file:
                for m in HEADING_RE.finditer(line):
                    cmd, text = m.group(1), m.group(2)
                    if "?" in text:
                        findings["gate5_question_titles"].append(
                            f"{loc}: questioning-form \\{cmd}: '{text}'"
                        )
                    kw_issue = is_keyword_list_title(text)
                    if kw_issue:
                        findings["gate5_keyword_titles"].append(f"{loc}: \\{cmd}: {kw_issue}")

            # Gate 2 & Gate 5 prose checks (skip figure files and preamble lines in manuscript.tex)
            if not is_figure_file and not (rel == "manuscript.tex" and idx < 180):
                if re.search(r"\\begin\{(?:equation|align|gather|multline|verbatim|lstlisting)\*?\}", line):
                    in_verbatim_or_math = True
                if re.search(r"\\end\{(?:equation|align|gather|multline|verbatim|lstlisting)\*?\}", line):
                    in_verbatim_or_math = False
                    continue
                if not in_verbatim_or_math:
                    for pat, msg in GATE2_PATTERNS:
                        if pat.search(line):
                            findings["gate2_review"].append(f"{loc}: {msg} -> {line.strip()[:110]}")
                    # Question mark outside URLs/citations/commands
                    prose_no_urls = re.sub(r"\\(?:url|href|cite[a-z]*)\{[^}]*\}", "", line)
                    if "?" in prose_no_urls and not HEADING_RE.search(line):
                        findings["gate5_question_prose"].append(
                            f"{loc}: interrogative sentence in prose -> {line.strip()[:110]}"
                        )

    # Check BibTeX and README for em dashes, and BibTeX for internal series labels
    for extra in bib_files + readme_files:
        rel = extra.relative_to(paper_dir).as_posix()
        for idx, raw in enumerate(extra.read_text(encoding="utf-8", errors="replace").splitlines(), start=1):
            if GATE3_UNICODE_EM.search(raw) or (extra.suffix == ".bib" and GATE3_TEX_EM.search(raw)):
                findings["gate3_hard"].append(f"{rel}:{idx}: em dash detected -> {raw.strip()[:100]}")
            if extra.suffix == ".bib":
                for pat, msg in GATE9_SERIES_PATTERNS:
                    if pat.search(raw):
                        findings["gate9_series_hard"].append(f"{rel}:{idx}: {msg} -> {raw.strip()[:100]}")

    # House template checks & citation-free abstract check on manuscript.tex
    ms = paper_dir / "manuscript.tex"
    if ms.exists():
        ms_text = ms.read_text(encoding="utf-8", errors="replace")
        ab_m = re.search(r"\\begin\{abstract\}(.*?)\\end\{abstract\}", ms_text, re.S)
        if ab_m and re.search(r"\\cite[a-z]*\{", ab_m.group(1)):
            findings["gate9_series_hard"].append("manuscript.tex: citation command inside abstract (keep abstracts citation-free)")
        if r"\pagestyle{plain}" not in ms_text:
            findings["template_checks"].append("manuscript.tex missing \\pagestyle{plain}")
        if "983765" not in ms_text.upper() and "983765" not in ms_text.lower():
            findings["template_checks"].append("manuscript.tex missing LIMF pink accent #983765")
        if re.search(r"\\usepackage(?:\[[^\]]*\])?\{fancyhdr\}", ms_text):
            findings["template_checks"].append("manuscript.tex loads fancyhdr (verify zero top running header/rule)")

    return findings


def audit_log(paper_dir: Path) -> dict[str, int | list[str]]:
    candidates = [paper_dir / "manuscript.log", paper_dir / ".build" / "manuscript.log"]
    log_path = next((p for p in candidates if p.exists()), None)
    if log_path is None:
        return {"exists": 0}
    text = log_path.read_text(encoding="utf-8", errors="replace")
    return {
        "exists": 1,
        "errors": len(re.findall(r"^! ", text, re.MULTILINE)),
        "overfull_hbox": len(re.findall(r"Overfull \\hbox", text)),
        "underfull_hbox": len(re.findall(r"Underfull \\hbox", text)),
        "overfull_vbox": len(re.findall(r"Overfull \\vbox", text)),
        "underfull_vbox": len(re.findall(r"Underfull \\vbox", text)),
        "warnings": len(re.findall(r"(?:LaTeX|Package|Class|Font|hyperref)\s+\S*\s*Warning:", text)),
    }


def extract_pdf_pages(pdf_path: Path) -> list[str] | None:
    """Extract per-page text using pypdf if available, else WSL pdftotext."""
    try:
        from pypdf import PdfReader  # type: ignore

        reader = PdfReader(str(pdf_path))
        return [(p.extract_text() or "") for p in reader.pages]
    except Exception:
        pass

    if shutil.which("pdftotext"):
        proc = subprocess.run(
            ["pdftotext", str(pdf_path.resolve()), "-"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        if proc.returncode == 0 and proc.stdout:
            pages = proc.stdout.split("\x0c")
            if pages and not pages[-1].strip():
                pages.pop()
            return pages

    if shutil.which("wsl"):
        win_path = str(pdf_path.resolve()).replace("\\", "/")
        if len(win_path) > 2 and win_path[1] == ":":
            wsl_path = f"/mnt/{win_path[0].lower()}/{win_path[3:]}"
        else:
            wsl_path = win_path
        proc = subprocess.run(
            ["wsl", "pdftotext", wsl_path, "-"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        if proc.returncode == 0 and proc.stdout:
            pages = proc.stdout.split("\x0c")
            if pages and not pages[-1].strip():
                pages.pop()
            return pages
    return None


def audit_pdf_density(paper_dir: Path, min_chars: int, doc_format: str = "paper") -> dict[str, object]:
    pdf_candidates = [
        paper_dir / "manuscript.pdf",
        paper_dir / "paper.pdf",
        paper_dir / "report_4a.pdf",
        paper_dir / "proposal_4b.pdf",
        paper_dir / "proposal.pdf",
    ]
    pdf_path = next((p for p in pdf_candidates if p.exists()), None)
    if pdf_path is None:
        return {"exists": False}
    pages = extract_pdf_pages(pdf_path)
    if pages is None:
        return {"exists": True, "extracted": False}

    n = len(pages)
    sparse_pages: list[tuple[int, int, str]] = []
    float_pages: list[tuple[int, int, list[str]]] = []
    char_counts: list[int] = []

    for idx, text in enumerate(pages, start=1):
        compact = re.sub(r"\s+", " ", text).strip()
        chars = len(compact)
        char_counts.append(chars)
        figs = sorted(set(re.findall(r"\bFigure\s+\d+(?=[:.])", compact)))
        tabs = sorted(set(re.findall(r"\bTable\s+\d+(?=[:.])", compact)))
        tags = figs + tabs
        if tags:
            float_pages.append((idx, chars, tags))
        # Ignore the very last page when checking sparse density
        if idx < n and chars < min_chars:
            sparse_pages.append((idx, chars, ", ".join(tags) if tags else "prose-only"))

    # Gate 8: License & AI Disclosure statement near Page 1-2 (or frontmatter colophon p. 1-6 for books/proposals)
    window = 2 if doc_format == "paper" else min(6, n)
    front_text = " ".join(re.sub(r"\s+", " ", pages[i]) for i in range(min(window, n)))
    if doc_format == "paper":
        expected_license = "CC BY-NC 4.0"
        has_license = bool(re.search(r"CC\s*BY[-\s]?NC\s*4\.0|Attribution-NonCommercial\s+4\.0", front_text, re.I))
    else:
        expected_license = "CC BY 3.0 IGO"
        has_license = bool(re.search(r"CC\s*BY\s*3\.0\s*IGO|Attribution\s+3\.0\s+IGO", front_text, re.I))
    has_ai_disclosure = bool(
        re.search(
            r"AI\s+Disclosure|Artificial\s+Intelligence|language[- ]model|Statement\s+on\s+the\s+use\s+of\s+(?:AI|language\s+models)",
            front_text,
            re.I,
        )
    )

    return {
        "exists": True,
        "extracted": True,
        "num_pages": n,
        "min_chars_nonfinal": min(char_counts[:-1]) if n > 1 else (char_counts[0] if n == 1 else 0),
        "median_chars": sorted(char_counts)[n // 2] if n else 0,
        "sparse_pages": sparse_pages,
        "float_pages": float_pages,
        "gate8_window": window,
        "gate8_expected_license": expected_license,
        "gate8_has_license": has_license,
        "gate8_has_ai": has_ai_disclosure,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="Pre-flight publishable academic paper auditor.")
    parser.add_argument("paper_dir", type=Path, help="Path to the paper directory containing manuscript.tex")
    parser.add_argument("--min-chars", type=int, default=1200, help="Minimum characters expected on non-final pages")
    parser.add_argument("--max-show", type=int, default=25, help="Max findings printed per category")
    parser.add_argument(
        "--format",
        choices=("paper", "report", "proposal"),
        default="paper",
        help="Publication format for Gate 8 license standard (paper=CC BY-NC 4.0 on p.1-2; report/proposal=CC BY 3.0 IGO on p.1-6)",
    )
    args = parser.parse_args()

    paper_dir = args.paper_dir.resolve()
    if not paper_dir.is_dir():
        print(f"ERROR: directory not found: {paper_dir}", file=sys.stderr)
        return 2

    print(f"=== Publishable Paper Pre-Flight Audit: {paper_dir.name} ===")
    src = audit_sources(paper_dir)

    def report_bucket(label: str, items: list[str], hard: bool) -> None:
        tag = "FAIL" if (items and hard) else ("REVIEW" if items else "PASS")
        print(f"\n[{tag}] {label}: {len(items)}")
        for entry in items[: args.max_show]:
            print(f"  - {entry}")
        if len(items) > args.max_show:
            print(f"  ... ({len(items) - args.max_show} more)")

    report_bucket("Gate 1: Colorful Markdown-like blocks / colored badges", src["gate1_hard"], hard=True)
    report_bucket("Gate 2: Negative / defensive rhetorical constructions", src["gate2_review"], hard=False)
    report_bucket("Gate 3: Em dashes (U+2014 or ---)", src["gate3_hard"], hard=True)
    report_bucket("Gate 4: Placeins / FloatBarrier / manual page breaks", src["gate4_review"], hard=False)
    report_bucket("Gate 5a: Questioning-form titles", src["gate5_question_titles"], hard=True)
    report_bucket("Gate 5b: Interrogative sentences in prose", src["gate5_question_prose"], hard=False)
    report_bucket("Gate 5c: Possible keyword-list-like titles", src["gate5_keyword_titles"], hard=False)
    report_bucket("Gate 6: Non-top float placement specifiers", src["gate6_hard"], hard=True)
    report_bucket("Gate 9b: Internal series-number self-citations / abstract citations", src["gate9_series_hard"], hard=True)
    report_bucket("House template checks (LIMF)", src["template_checks"], hard=False)

    # Stray PNG check
    stray_pngs = [p.relative_to(paper_dir).as_posix() for p in paper_dir.rglob("*.png")]
    report_bucket("Hygiene: Stray PNG preview artifacts in paper folder", stray_pngs, hard=True)

    # Log audit
    log = audit_log(paper_dir)
    if log.get("exists"):
        tuple_str = (
            f"{log['errors']}/{log['overfull_hbox']}/{log['underfull_hbox']}/"
            f"{log['overfull_vbox']}/{log['underfull_vbox']}/{log['warnings']}"
        )
        log_ok = all(log[k] == 0 for k in ("errors", "overfull_hbox", "underfull_hbox", "overfull_vbox", "underfull_vbox", "warnings"))
        print(f"\n[{'PASS' if log_ok else 'FAIL'}] Build log (err/ohb/uhb/ovb/uvb/warn): {tuple_str}")
    else:
        log_ok = False
        print("\n[REVIEW] manuscript.log not found (compile manuscript first)")

    # PDF density, Gate 8 License/AI disclosure, & visual QA page list
    pdf = audit_pdf_density(paper_dir, args.min_chars, doc_format=args.format)
    pdf_ok = True
    gate8_ok = True
    if not pdf.get("exists"):
        print("\n[REVIEW] Compiled PDF not found (compile manuscript first)")
    elif not pdf.get("extracted"):
        print("\n[REVIEW] Could not extract PDF text (install pypdf or ensure WSL pdftotext is available)")
    else:
        sparse = pdf["sparse_pages"]
        floats = pdf["float_pages"]
        pdf_ok = len(sparse) == 0
        print(
            f"\n[{'PASS' if pdf_ok else 'FAIL'}] Gate 4 PDF Density: {pdf['num_pages']} pages | "
            f"min non-final chars={pdf['min_chars_nonfinal']} | median={pdf['median_chars']}"
        )
        for pno, chars, tags in sparse:
            print(f"  - Page {pno}: {chars} chars ({tags})")
        has_lic = bool(pdf["gate8_has_license"])
        has_ai = bool(pdf["gate8_has_ai"])
        gate8_ok = has_lic and has_ai
        print(
            f"\n[{'PASS' if gate8_ok else 'FAIL'}] Gate 8 Frontmatter Notices (Pages 1-{pdf['gate8_window']}): "
            f"License ({pdf['gate8_expected_license']})={'OK' if has_lic else 'MISSING'} | "
            f"AI Disclosure={'OK' if has_ai else 'MISSING'}"
        )
        print(f"\n[ACTION] Gate 7 Visual Inspection Required for {len(floats)} float page(s) (plus Pages 1, 2, and final):")
        for pno, chars, tags in floats:
            print(f"  - Page {pno} ({chars} chars): {', '.join(tags)}")

    hard_failures = (
        len(src["gate1_hard"])
        + len(src["gate3_hard"])
        + len(src["gate5_question_titles"])
        + len(src["gate6_hard"])
        + len(src["gate9_series_hard"])
        + len(stray_pngs)
        + (0 if log_ok else 1)
        + (0 if pdf_ok else 1)
        + (0 if gate8_ok else 1)
    )
    print(f"\n=== Summary: {hard_failures} hard failure count(s) ===")
    return 1 if hard_failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
