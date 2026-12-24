"""Build the manuscript from its typesetting sources using XeLaTeX and BibTeX."""

from pathlib import Path
import shutil
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parent


def run(command, cwd):
    result = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True, errors="replace")
    if result.returncode:
        raise RuntimeError(result.stdout)


def typeset_document(output, name, bibliography=False):
    typeset = ["xelatex", "-interaction=nonstopmode", "-halt-on-error",
               "-file-line-error", f"-output-directory={output}", f"{name}.tex"]
    run(typeset, ROOT)
    if bibliography:
        run(["bibtex", name], output)
    for _ in range(3 if bibliography else 1):
        run(typeset, ROOT)
    log = (output / f"{name}.log").read_text(encoding="utf-8", errors="replace")
    problems = [line for line in log.splitlines() if any(term in line for term in (
        "Missing character:", "undefined references", "undefined citations",
        "Overfull \\hbox", "Overfull \\vbox", "multiply defined",
        "Rerun to get cross-references right",
    ))]
    if problems:
        raise RuntimeError(f"{name}.tex\n" + "\n".join(problems))


def build():
    with tempfile.TemporaryDirectory(prefix="behavior-taxonomy-") as staging:
        output = Path(staging)
        shutil.copytree(ROOT / "refs", output / "refs")
        typeset_document(output, "paper", bibliography=True)
        typeset_document(output, "figures")
        for name in ("paper.pdf", "figures.pdf"):
            with tempfile.NamedTemporaryFile(dir=ROOT, suffix=".pdf", delete=False) as final:
                new_pdf = Path(final.name)
            try:
                shutil.copyfile(output / name, new_pdf)
                new_pdf.replace(ROOT / name)
            finally:
                new_pdf.unlink(missing_ok=True)
    print("Built paper.pdf and figures.pdf with complete glyphs and no overfull boxes.")


if __name__ == "__main__":
    build()
