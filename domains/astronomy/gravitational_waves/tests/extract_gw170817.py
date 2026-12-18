"""Extract posterior luminosity distances after fetch.py gw170817-low-spin."""
import argparse
import hashlib
import json
import math
from pathlib import Path


def main():
    data = Path(__file__).resolve().parents[4] / "data"
    folder = data / "cache" / "gw170817-low-spin"
    manifest = json.loads((data / "registry" / "gw170817-low-spin.json").read_text())
    entry = manifest["files"][0]
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--source", type=Path, default=folder / entry["file"])
    cli.add_argument("--output", type=Path, default=folder / "distances.txt")
    args = cli.parse_args()
    if args.source.resolve() == args.output.resolve():
        cli.error("choose a separate output path")
    raw = args.source.read_bytes()
    if hashlib.sha256(raw).hexdigest() != entry["sha256"]:
        cli.error("posterior checksum mismatch")
    lines = raw.decode("ascii").splitlines()
    header = lines[0].split()
    column = header.index("luminosity_distance_Mpc")
    values = []
    for line in lines[1:]:
        fields = line.split()
        if len(fields) != len(header):
            cli.error("unexpected posterior row length")
        value = float(fields[column])
        if not (math.isfinite(value) and value > 0):
            cli.error("invalid luminosity distance")
        values.append(fields[column])
    if len(values) != 3952:
        cli.error("unexpected sample count")
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(values) + "\n", encoding="ascii")
    print(f"Saved {len(values)} distances in Mpc to {args.output}")


if __name__ == "__main__":
    main()
