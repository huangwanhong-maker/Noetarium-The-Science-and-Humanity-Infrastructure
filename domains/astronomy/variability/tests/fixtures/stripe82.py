"""Prepare the optional SDSS Stripe 82 RR Lyrae comparison.

Pass an ignored scratch directory. Network access is opt-in via --download.
The program reads one member of the archive without unpacking other files.
"""
import argparse
import gzip
import hashlib
from pathlib import Path
import tarfile
from urllib.request import urlopen


BASE = "https://raw.githubusercontent.com/astroML/astroML-data/main/datasets/S82_RRLyr/"
CHECKSUMS = {
    "table1.tar.gz": "f6e767f6b3713f9024e1a33d530cc054f9decb071483ebc794465c478de6c53a",
    "table2.dat.gz": "17dfa90d65d2c91b15b21d76f00d7067266058cc9b2885b44d366f464fcb7614",
}
STAR = 1019544


def source(directory, filename, download):
    path = directory / filename
    if not path.exists() and download:
        with urlopen(BASE + filename, timeout=120) as response:
            data = response.read()
        if hashlib.sha256(data).hexdigest() != CHECKSUMS[filename]:
            raise ValueError("Unexpected archive digest for " + filename)
        path.write_bytes(data)
    if hashlib.sha256(path.read_bytes()).hexdigest() != CHECKSUMS[filename]:
        raise ValueError("Unexpected local digest for " + filename)
    return path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    observations = source(args.output, "table1.tar.gz", args.download)
    catalog = source(args.output, "table2.dat.gz", args.download)
    with gzip.open(catalog, "rt") as stream:
        row = next(line.split() for line in stream if line.startswith(str(STAR) + " "))
    print("Catalog ID, type and period (days)", *row[:3])
    keep = []
    with tarfile.open(observations) as archive:
        with archive.extractfile(f"table1/{STAR}.dat") as stream:
            for line in stream:
                fields = line.split()
                if len(fields) != 17:
                    raise ValueError("Unexpected number of observation fields")
                for band in range(5):
                    i = 2 + band * 3
                    t, y, dy = map(float, fields[i:i + 3])
                    if y != -99.99 and dy > 0:
                        keep.append(f"{t}\t{y}\t{dy}\t{band}\n")
    target = args.output / f"stripe82-{STAR}.tsv"
    target.write_text("".join(keep), encoding="ascii")
    print(len(keep), "observations in", target)


if __name__ == "__main__":
    main()
