"""Extract compact ASTEC radial benchmarks and MIST nonrotating tracks from public data."""
import argparse
import hashlib
import math
import pathlib
import tarfile
from urllib.request import urlretrieve

ASTEC = "https://users-phys.au.dk/jcd/ASTEC_results/"
MIST = "MIST_v1.2_feh_p0.00_afe_p0.0_vvcrit0.0_EEPS"
OUT = pathlib.Path(__file__).parent / "fixtures"


def source(cache, url, digest):
    path = cache / url.split("/")[-1]
    if not path.exists():
        urlretrieve(url, path)
    if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
        raise ValueError(f"Unexpected checksum for {path}")
    return path


def solar(cache):
    # Christensen-Dalsgaard (2019), no diffusion. FGONG 210, 5E16.9 per row.
    structure = source(cache, ASTEC + "fgong.l9bi.03c", "2cb8f119c47594e5db0b164b12321ae5df3307c1a7a2622ca45f45737a1d0bd0")
    modes = source(cache, ASTEC + "fobs.l9bi.03c.prxt5", "3e0775b1c4db410baa2502ea56eb7136fa910f08222b1452433e6bcee914e232")
    lines = structure.read_text().splitlines()
    nn, globals_count, width, version = map(int, lines[4].split())
    assert version == 210
    values = [float(line[j:j + 16]) for line in lines[5:] for j in range(0, 80, 16)]
    mass = values[0] * 1e-3
    data = values[globals_count:]
    assert len(data) == nn * width
    # Keep dense sampling around the centre and decimate the outer mesh.
    with (OUT / "astec-03c.txt").open("w") as out:
        print("# ASTEC 03c   radius_m   enclosed_kg   density_kg_m3   pressure_Pa   Gamma1", file=out)
        for i in range(nn):
            if i >= 40 and i != nn - 1 and i % 3:
                continue
            j = (nn - 1 - i) * width
            row = data[j:j + width]
            fields = (row[0] / 100 if i else 0, mass * math.exp(row[1]) if i else 0,
                      row[4] * 1000, row[3] / 10, row[9])
            print(*(f"{x:.14g}" for x in fields), file=out)
    with (OUT / "astec-03c-modes.txt").open("w") as out:
        print("# ASTEC 03c   radial_order   frequency_microHz", file=out)
        for line in modes.read_text().splitlines():
            if not line.startswith("#") and line.strip():
                degree, order, nu, *_ = line.split()
                if int(degree) == 0 and int(order) <= 10:
                    print(order, nu, file=out)


def tracks(cache):
    path = source(cache, f"https://mist.science/data/tarballs_v1.2/{MIST}.txz",
                  "a445d926c1765e951eb1bf6811dbfb14635725efcf63aaaa883d02f36cc58741")
    names = {f"{MIST}/{mass:05d}M.track.eep" for mass in (80, 90, 100, 110, 120)}
    results = []
    with tarfile.open(path, "r|xz") as archive:
        for item in archive:
            if item.name not in names:
                continue
            rows = archive.extractfile(item).read().decode().splitlines()
            fields = rows[11].split()[1:]
            mass = float(rows[7].split()[1])
            for index in (202, 215, 225, 240, 255, 270, 285, 300, 315, 330, 345, 353, 370, 390, 410, 430, 450, 454):
                row = dict(zip(fields, map(float, rows[11 + index].split())))
                results.append((mass, index, row["star_age"], 10**row["log_R"], 10**row["log_L"], row["center_h1"]))
    if len(results) != 90:
        raise ValueError("MIST grid incomplete")
    with (OUT / "mist-v12-ms.txt").open("w") as out:
        print("# MIST 1.2 solar nonrotating   initial_Msun   EEP   age_yr   radius_Rsun   L_Lsun   central_X", file=out)
        for row in sorted(results):
            print(*(f"{x:.13g}" for x in row), file=out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=pathlib.Path, help="scratch directory for the original files, about 100 MB")
    cache = parser.parse_args().cache
    cache.mkdir(parents=True, exist_ok=True)
    solar(cache)
    tracks(cache)
