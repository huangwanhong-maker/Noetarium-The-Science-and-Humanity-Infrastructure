"""Build the editable edition using XeLaTeX and an explicit local output directory."""
from pathlib import Path
import argparse
import subprocess

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("output",type=Path)
parser.add_argument("--passes",type=int,default=2)
args=parser.parse_args()
out=args.output.resolve()
out.mkdir(parents=True,exist_ok=True)
edition=Path(__file__).resolve().parent.parent
for i in range(args.passes):
    console=out/f"pass-{i+1}.txt"
    with console.open("wb") as log:
        run=subprocess.run(["xelatex","-interaction=nonstopmode","-halt-on-error","-output-directory="+str(out),"book.tex"],
                           cwd=edition,stdin=subprocess.DEVNULL,stdout=log,stderr=subprocess.STDOUT)
    print("\n".join(console.read_text(errors="replace").splitlines()[-9:]),flush=True)
    if run.returncode:
        raise SystemExit(run.returncode)
