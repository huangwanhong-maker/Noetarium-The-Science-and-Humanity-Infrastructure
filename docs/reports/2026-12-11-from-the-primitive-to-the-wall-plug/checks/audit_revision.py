"""Run the workspace paper audit against paper.tex, paper.log and native pdftotext.

The shared auditor defaults to manuscript.log and a Windows PDF-text fallback.
This adapter retains its source, density and notice checks while selecting this
report's actual build log and the locally available PDF text extractor.
"""

from __future__ import annotations

import importlib.util
import json
import re
import subprocess
import sys
from pathlib import Path


REPORT = Path(__file__).resolve().parents[1]
ROOT = REPORT.parents[2]
AUDITOR = ROOT / ".agents/skills/publishable-paper-checklist/scripts/audit_paper.py"


def extract_pages(path: Path) -> list[str]:
    text = subprocess.check_output(["pdftotext", str(path), "-"], text=True)
    pages = text.split("\f")
    return pages[:-1] if not pages[-1].strip() else pages


def audit_log(directory: Path) -> dict:
    path = directory / ".build/paper.log"
    if not path.exists():
        return {"exists": 0}
    text = path.read_text(encoding="utf-8", errors="replace")
    return {
        "exists": 1,
        "errors": len(re.findall(r"^! ", text, re.MULTILINE)),
        "overfull_hbox": text.count(r"Overfull \hbox"),
        "underfull_hbox": text.count(r"Underfull \hbox"),
        "overfull_vbox": text.count(r"Overfull \vbox"),
        "underfull_vbox": text.count(r"Underfull \vbox"),
        "warnings": len(re.findall(r"(?:LaTeX|Package|Class|Font|hyperref)\s+\S*\s*Warning:", text)),
    }


def main() -> int:
    spec = importlib.util.spec_from_file_location("workspace_paper_audit", AUDITOR)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Cannot load paper auditor: {AUDITOR}")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.extract_pdf_pages = extract_pages
    module.audit_log = audit_log
    record = {
        "sources": module.audit_sources(REPORT),
        "log": audit_log(REPORT),
        "pdf": module.audit_pdf_density(REPORT, 1200),
        "scope": "source, compilation and text-layout checks; visual review is separate",
    }
    (REPORT / ".build/revision-audit.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")
    sys.argv = [str(AUDITOR), str(REPORT), "--max-show", "60"]
    return module.main()


if __name__ == "__main__":
    raise SystemExit(main())
