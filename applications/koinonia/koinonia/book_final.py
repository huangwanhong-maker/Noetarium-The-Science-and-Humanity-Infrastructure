"""Build a local completed edition from the completion's accepted versions."""

from __future__ import annotations

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from uuid import uuid4

from . import book_edition, typeset
from .dispatch.host import save
from .dispatch_waits import dispatcher_locks

ROOT = Path(__file__).resolve().parents[3]
DATA = ROOT / "data/cache/koinonia"


def ready(work: list[dict]) -> bool:
    items = [w for w in work if w.get("kind") in ("section", "overview")]
    return (any(w["kind"] == "section" for w in items) and sum(w["kind"] == "overview" for w in items) == 1
            and all(w.get("state") == "accepted" for w in items))


def _official_build(stage, store, society):
    shell = shutil.which("powershell") or shutil.which("pwsh")
    if not shell:
        raise RuntimeError("PowerShell is required for the book's build.ps1")
    subprocess.run([shell, "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(typeset.REPORT / "build.ps1"),
                    "-Society", str(society), "-NodeStore", str(store), "-OutputDirectory", str(stage)],
                   cwd=ROOT, check=True)


def _manifest(store, society):
    raw = (society / "society.json").read_bytes()
    original = json.loads(raw)
    digest = book_edition.sha(raw)
    edition = book_edition.read(store, digest)
    if not edition.plan or edition.remaining or edition.sections.keys() != edition.plan.keys():
        raise ValueError(f"{len(edition.remaining)} planned items await acceptance; final edition unavailable")
    adopted = {sid: typeset.original_credit(original, sid) for sid in original["book"]["sections"]
               if typeset.adopted(original["book"], sid)}
    if adopted.keys() & edition.sections.keys() or not edition.sections.keys() <= original["book"]["sections"].keys():
        raise ValueError("completion items conflict with the original book")
    accepted = {sid: {**s["evidence"], "writer": s["body"]["by"], "reviewer": s["review"]["by"],
                      "verdict": s["review"]["verdict"]} for sid, s in edition.sections.items()}
    return {"head": edition.head, "original society sha256": digest, "original sections": adopted,
            "pending": [], "accepted": accepted}


def _source_stamp(store, society):
    hosted = json.loads((store / "communities/completion/hosted.json").read_bytes())
    # Polls can change the conduct journal throughout XeLaTeX's two passes without changing an act.
    chronicle = json.dumps([hosted["constitution"], hosted["record"], hosted["seals"]], sort_keys=True,
                           ensure_ascii=False, separators=(",", ":")).encode()
    return book_edition.sha(chronicle), book_edition.sha((society / "society.json").read_bytes())


def _check_pages(pages, count, manifest):
    head = manifest["head"]
    needed = set(manifest["original sections"]) | set(manifest["accepted"])
    marker = f"Thelocalsnapshotendsatact{head['size']}.Itschronicleheadis{head['root']}"
    cover = "".join(next(pages, "").split()).upper()
    if "COMPLETEDEDITION" not in cover or "PARTIALPROOF" in cover:
        raise ValueError("PDF cover does not identify the completed edition")
    notice = False
    seen = set()
    previous = ""
    provenance = {sid: (f"Section{sid}.Acceptedversion", section["sha256"])
                  for sid, section in manifest["accepted"].items()}
    for raw in pages:
        lines = [line for line in raw.splitlines() if line.strip()]
        page = "".join(raw.split())
        if "AuthorshipOfThisEditionCompletedEdition" in page and marker in page:
            notice = True
        if notice:
            seen.update(re.findall(r"(c\d+-\d+)(?:Originalcommunities|Foundingdecision|Completioncommunity)", page))
            # The typesetter prints this pair after the body of each accepted continuation.
            # A long printed hash may span a page break with a running title and folio in between.
            joined = previous + page
            without_header = previous + "".join("".join(lines[1:]).split())
            for sid, (label, digest) in list(provenance.items()):
                if label in joined and (digest in joined or digest in without_header):
                    del provenance[sid]
            if seen == needed and not provenance:
                return count
        if lines and re.fullmatch(r"\d{1,5}", lines[-1].strip()):
            lines.pop()
        previous = "".join("".join(lines).split())
    raise ValueError("PDF credits, section provenance or snapshot differ from the accepted edition")


def _verify_pdf(path, manifest):
    try:
        from pypdf import PdfReader
    except ImportError:
        # The official Windows build already uses the WSL TeX distribution.
        cmd = ["wsl", "--exec", "pdftotext"] if os.name == "nt" else ["pdftotext"]
        run = subprocess.run([*cmd, "-enc", "UTF-8", path.name, "-"], cwd=path.parent,
                             stdout=subprocess.PIPE, check=True)
        pages = run.stdout.decode("utf-8").split("\f")
        if pages and not pages[-1].strip():
            pages.pop()
        return _check_pages(iter(pages), len(pages), manifest)
    from pypdf.errors import PyPdfError
    try:
        with path.open("rb") as source:
            reader = PdfReader(source)
            return _check_pages((page.extract_text() for page in reader.pages), len(reader.pages), manifest)
    except PyPdfError as error:
        raise ValueError("cannot verify the final book PDF") from error


def _verify(folder, manifest):
    manifest_file = folder / "edition.json"
    pdf = folder / "book.pdf"
    if any(path.is_symlink() for path in (folder, manifest_file, pdf)):
        raise ValueError("expected local edition files")
    if json.loads(manifest_file.read_bytes()) != manifest:
        raise ValueError("the rendered edition manifest differs from the sealed snapshot")
    return {"head": manifest["head"], "pages": _verify_pdf(pdf, manifest),
            "pdf_sha256": book_edition.sha(pdf.read_bytes())}


def build(directory: Path, *, store: Path = DATA / "node", society: Path = DATA / "societies/book-models",
          builder=None) -> dict:
    """Install one verified generation and return its PDF, manifest, head, page count and PDF hash."""
    directory, store, society = (Path(p).resolve() for p in (directory, store, society))
    if any(directory.is_relative_to(p) for p in (store, society, typeset.REPORT.resolve())):
        raise ValueError("choose a separate output directory for completed editions")
    directory.mkdir(parents=True, exist_ok=True)
    with dispatcher_locks(directory, ("final-build",)):
        stamp = _source_stamp(store, society)
        manifest = _manifest(store, society)
        prefix = "edition-" + manifest["head"]["root"][:16] + "-"
        for folder in sorted(directory.glob(prefix + "*")):
            try:
                expected = json.loads((folder / "build-receipt.json").read_bytes())
                verified = _verify(folder, manifest)
                if verified == expected:
                    break
            except (OSError, ValueError, subprocess.CalledProcessError):
                continue
        else:
            with TemporaryDirectory(prefix=".book-build-", dir=directory) as temporary:
                stage = Path(temporary) / "edition"
                stage.mkdir()
                (builder or _official_build)(stage, store, society)
                verified = _verify(stage, manifest)
                save(stage / "build-receipt.json", verified)
                folder = directory / (prefix + uuid4().hex[:16])
                stage.rename(folder)
        if stamp != _source_stamp(store, society) and _manifest(store, society) != manifest:
            raise ValueError("the source snapshot changed during the final build; retry against the current record")
        result = {**verified, "pdf": str(folder / "book.pdf"), "manifest": str(folder / "edition.json")}
        save(directory / "final-edition.json", result)
        return result
