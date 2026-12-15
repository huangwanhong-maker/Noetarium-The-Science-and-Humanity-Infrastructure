"""Checks of the light curves' product (data/products/light_curves.py), without the archive.

- The form noetarium.light-curve/1 written and read back, to the bit; a body cut short refused.
- A star of two quarters, its FITS files made here byte by byte with their checksums, read through a stand-in for the archive:
  the rows without a flux left out and nothing else, the quarters' order and numbers, a value the header leaves undefined left
  out of the head, the file's digest in the index, and no second request for a star held.
- Refused: a file whose checksum does not hold, times in another scale.
- A star held in the cache (skipped where there is none): its file's digest is the index's, and its times rise.

    python data/tests/check_light_curves.py
"""

from __future__ import annotations

import hashlib
import json
import struct
import tempfile
from pathlib import Path

import numpy as np

from checks import PRODUCTS, assert_, check, skip
from check_fits import card, hdu, summed

import light_curves as lc


def quarter(number: int, start: float, flux: list, timesys: str = "TDB") -> bytes:
    """A long-cadence file as the archive lays it out, with the columns and cards that are read and no others."""
    row = struct.Struct(">d f f i")
    data = b"".join(row.pack(start + 0.0204336 * i, f, 1.5, 128 if i == 1 else 0) for i, f in enumerate(flux))
    head = hdu([card("SIMPLE", "T"), card("BITPIX", "8"), card("NAXIS", "0"), card("OBJECT", "'KIC 1   '"), card("QUARTER", str(number)), card("OBSMODE", "'long cadence'"), card("DATA_REL", "25"),
                card("TEFF", "5627"), card("LOGG", "4.34"), card("FEH", " / undefined"), card("RADIUS", "1.065"), card("KEPMAG", "10.961"), card("RA_OBJ", "285.67942"), card("DEC_OBJ", "50.24131")])
    cards = [card("XTENSION", "'BINTABLE'"), card("BITPIX", "8"), card("NAXIS", "2"), card("NAXIS1", str(row.size)), card("NAXIS2", str(len(flux))), card("PCOUNT", "0"), card("GCOUNT", "1"), card("TFIELDS", "4"),
             card("EXTNAME", "'LIGHTCURVE'"), card("TIMESYS", f"'{timesys}'"), card("TIMEUNIT", "'d'"), card("BJDREFI", "2454833"), card("BJDREFF", "0.0"), card("TIMEDEL", "0.0204336")]
    for i, (n, f) in enumerate([("TIME", "D"), ("PDCSAP_FLUX", "E"), ("PDCSAP_FLUX_ERR", "E"), ("SAP_QUALITY", "J")], 1):
        cards += [card(f"TTYPE{i}", f"'{n}'"), card(f"TFORM{i}", f"'{f}'")]
    return summed(head) + summed(hdu(cards, data))


def refused(f, what: str) -> bool:
    try:
        f()
    except ValueError as e:
        return what in str(e)
    return False


def main() -> None:
    rng = np.random.default_rng(3)
    columns = {"time": np.sort(rng.uniform(100, 200, 1000)), "flux": rng.normal(1e5, 10, 1000).astype("f4"), "error": np.full(1000, 7, "f4"), "quality": rng.integers(0, 2 ** 32, 1000).astype("u4"), "segment": np.repeat([3, 4], 500).astype("u2")}
    raw = lc.encode({"name": "a star", "exposure": 0.0204336, "feh": None}, columns)
    head, back = lc.decode(raw)
    assert_("light curves: written and read back to the bit", all(np.array_equal(back[k], v) for k, v in columns.items()) and head["name"] == "a star" and "feh" not in head and float(head["exposure"]) == 0.0204336)
    assert_("a body cut short is refused", refused(lambda: lc.decode(raw[:-8]), ""))

    a, b = quarter(1, 131.5, [100.0, 101.0, float("nan"), 103.0]), quarter(2, 169.0, [90.0, 91.0, 92.0])
    names = ["kplr000000001-2009166043257_llc.fits", "kplr000000001-2009259160929_llc.fits"]
    files = dict(zip(names, (a, b)))
    asked: list[str] = []

    def get(url: str) -> bytes:
        asked.append(url)
        return files.get(url.rsplit("/", 1)[1]) or "".join(f'<a href="{n}">{n}</a>' for n in names).encode()

    kept = lc.get, lc.OUT
    with tempfile.TemporaryDirectory() as folder:
        lc.get, lc.OUT = get, Path(folder)
        try:
            path = lc.build(1)
            head, c = lc.decode(path.read_bytes())
            assert_("a star of two quarters: the row without a flux left out, the flagged one kept", c["flux"].tolist() == [100, 101, 103, 90, 91, 92] and c["quality"].tolist() == [0, 128, 0, 0, 128, 0] and c["segment"].tolist() == [1, 1, 1, 2, 2, 2], str(c["flux"].tolist()))
            check("its times, days", float(np.abs(c["time"] - [131.5, 131.5204336, 131.5613008, 169.0, 169.0204336, 169.0408672]).max()), 1e-9)
            assert_("the star's values, and none that the header leaves undefined", head["radius"] == "1.065" and head["scale"] == "TDB" and "feh" not in head)
            index = json.loads((Path(folder) / "index.json").read_text(encoding="utf-8"))["stars"][path.name]
            assert_("the index holds the digests of what was read and what was written", index["sha256"] == hashlib.sha256(path.read_bytes()).hexdigest() and index["files"] == {n: hashlib.sha256(f).hexdigest() for n, f in files.items()})
            n = len(asked)
            lc.build(1)
            assert_("a star held is not asked for again", len(asked) == n == 3, str(len(asked)))
            broken = bytearray(a)
            broken[-2880 + 9] ^= 1
            files[names[0]] = bytes(broken)
            assert_("a file whose checksum does not hold is refused", refused(lambda: lc.build(1, refresh=True), "checksum"))
            files[names[0]] = quarter(1, 131.5, [1.0, 2.0], timesys="UTC")
            assert_("times in another scale are refused", refused(lambda: lc.build(1, refresh=True), "UTC"))
        finally:
            lc.get, lc.OUT = kept

    held = PRODUCTS / "light-curves" / "kic-011904151.lc"
    if not held.is_file():
        skip("light curves: Kepler-10's is not held (python data/products/light_curves.py 11904151)")
        return
    raw = held.read_bytes()
    head, c = lc.decode(raw)
    index = json.loads((held.parent / "index.json").read_text(encoding="utf-8"))["stars"][held.name]
    assert_("Kepler-10's file is the one the index tells of, its times rising", hashlib.sha256(raw).hexdigest() == index["sha256"] and bool((np.diff(c["time"]) > 0).all()) and len(c["time"]) == index["cadences"], f"{len(c['time'])} observations")


if __name__ == "__main__":
    main()
