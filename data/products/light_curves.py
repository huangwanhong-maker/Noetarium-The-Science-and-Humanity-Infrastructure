"""The brightness of a star over time, from Kepler's archive, in a form small enough to keep many.

For each star asked for (its number in the Kepler Input Catalog, KIC), the quarters of long-cadence data in MAST's archive
(data/registry/kepler-light-curves.json) are fetched into memory, their FITS checksums verified, and four columns kept:
the time, the flux with the instrument's common trends removed (PDCSAP_FLUX), its error, and the quality bits. Rows whose
time or flux is missing are left out; nothing else is: what to do with a flagged cadence is the reader's decision. The FITS
files are not written to disk. Kepler-10 goes from 5.7 MB to 1.2 MB.

    data/cache/products/light-curves/kic-011904151.lc     the light curve, in the form below
    data/cache/products/light-curves/index.json           every star held, with the files it came from and their digests

The form, noetarium.light-curve/1: lines of text, each a key, a space and a value, ended by a line "end"; then the columns
the line "columns" names, one after another, little-endian, each of "count" numbers (f8, f4, u4, u2: 8- and 4-byte floats, 4-
and 2-byte unsigned integers). Times are barycentric (BJD in TDB) less the "epoch", in days. "segment" is the quarter: the
star falls on another detector in each, so that the level of one is no measure of the level of the next. The star's values
(effective temperature, log g in cgs, radius in solar radii) are the Kepler Input Catalog's, whose radii are uncertain by
some 40% for dwarfs (Brown et al. 2011, AJ 142, 112); a key whose value the header leaves undefined is left out.

    python data/products/light_curves.py 11904151 [KIC ...] [--refresh]
"""

from __future__ import annotations

import argparse
import concurrent.futures
import datetime as dt
import hashlib
import http.client
import json
import re
import socket
import ssl
import sys
import threading
import urllib.parse
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "data"))

from formats import fits  # noqa: E402

OUT = ROOT / "data" / "cache" / "products" / "light-curves"
MANIFEST = json.loads((ROOT / "data" / "registry" / "kepler-light-curves.json").read_text(encoding="utf-8"))
EPOCH = 2454833.0
COLUMNS = [("time", "<f8"), ("flux", "<f4"), ("error", "<f4"), ("quality", "<u4"), ("segment", "<u2")]
STAR = [("teff", "TEFF"), ("logg", "LOGG"), ("feh", "FEH"), ("radius", "RADIUS"), ("kepmag", "KEPMAG"), ("ra", "RA_OBJ"), ("dec", "DEC_OBJ")]


class Archive(http.client.HTTPSConnection):
    """A connection that gives each of the server's addresses a few seconds in turn, IPv4 first: where IPv6 is announced and
    does not answer, the standard library would wait half a minute for it at every connection."""

    def connect(self) -> None:
        found = sorted(socket.getaddrinfo(self.host, self.port, type=socket.SOCK_STREAM), key=lambda a: a[0] != socket.AF_INET)
        error: OSError = OSError(f"{self.host}: no address")
        for family, kind, protocol, _, address in found:
            sock = socket.socket(family, kind, protocol)
            sock.settimeout(8)
            try:
                sock.connect(address)
                sock.settimeout(90)
                self.sock = ssl.create_default_context().wrap_socket(sock, server_hostname=self.host)
                return
            except OSError as e:
                sock.close()
                error = e
        raise error


_kept = threading.local()


def get(url: str) -> bytes:
    """A document of the archive, over a connection kept open for each thread."""
    part = urllib.parse.urlsplit(url)
    error: Exception | None = None
    for _ in range(4):
        try:
            if getattr(_kept, "connection", None) is None:
                _kept.connection = Archive(part.netloc)
            _kept.connection.request("GET", part.path + ("?" + part.query if part.query else ""), headers={"User-Agent": "light-curves/1", "Accept-Encoding": "identity"})
            r = _kept.connection.getresponse()
            body = r.read()
            if r.status == 200:
                return body
            if r.status == 404:
                raise ValueError(f"nothing at {url}")
            error = OSError(f"{url}: {r.status} {r.reason}")
        except (OSError, http.client.HTTPException) as e:
            error = e
        _kept.connection.close()
        _kept.connection = None
    raise OSError(f"{url}: {error}")


def quarter(data: bytes) -> tuple[dict, dict]:
    """One quarter's file: its columns, and what its headers say of the star and the exposure."""
    hdus = fits.read(data)
    for h in hdus:
        if h.verify()["checksum"] is False or h.verify()["datasum"] is False:
            raise ValueError(f"{h.name}: its checksum does not hold")
    p, t = hdus[0].header, fits.named(hdus, "LIGHTCURVE")
    h = t.header
    if h["TIMESYS"] != "TDB" or h["BJDREFI"] + h["BJDREFF"] != EPOCH or h["TIMEUNIT"] != "d":
        raise ValueError(f"times in {h['TIMESYS']} {h['TIMEUNIT']} from {h['BJDREFI'] + h['BJDREFF']}, not TDB days from {EPOCH}")
    time, flux, error = t.values("TIME"), t.values("PDCSAP_FLUX"), t.values("PDCSAP_FLUX_ERR")
    ok = np.isfinite(time) & np.isfinite(flux) & np.isfinite(error)
    out = {"time": time[ok], "flux": flux[ok], "error": error[ok], "quality": t.column("SAP_QUALITY")[ok], "segment": np.full(ok.sum(), p["QUARTER"])}
    about = {k: p.get(c) for k, c in STAR} | {"name": p["OBJECT"], "mode": p["OBSMODE"], "exposure": h["TIMEDEL"], "release": p.get("DATA_REL"), "cadences": len(ok)}
    return out, about


def encode(head: dict, columns: dict) -> bytes:
    """noetarium.light-curve/1."""
    n = len(columns["time"])
    lines = ["noetarium.light-curve/1"] + [f"{k} {v}" for k, v in head.items() if v is not None] + [f"count {n}", "columns " + " ".join(f"{c}:{t[1:]}" for c, t in COLUMNS), "end"]
    return ("\n".join(lines) + "\n").encode("ascii") + b"".join(np.ascontiguousarray(columns[c], dtype=t).tobytes() for c, t in COLUMNS)


def decode(data: bytes) -> tuple[dict, dict]:
    """The inverse of encode, for Python; the C++ reader is the astronomy domain's transits/light_curve.hpp."""
    text, body = data.split(b"\nend\n", 1)
    lines = text.decode("ascii").split("\n")
    if lines[0] != "noetarium.light-curve/1":
        raise ValueError("not a noetarium.light-curve/1")
    head = dict(line.split(" ", 1) for line in lines[1:])
    n, at, columns = int(head["count"]), 0, {}
    for item in head["columns"].split():
        name, kind = item.split(":")
        columns[name] = np.frombuffer(body, dtype="<" + kind, count=n, offset=at)
        at += columns[name].nbytes
    if at != len(body):
        raise ValueError(f"{len(body)} bytes of columns where {at} are declared")
    return head, columns


def build(kic: int, refresh: bool = False) -> Path:
    path = OUT / f"kic-{kic:09d}.lc"
    if path.is_file() and not refresh:
        return path
    folder = MANIFEST["service"].format(first4=f"{kic:09d}"[:4], kic=f"{kic:09d}")
    names = sorted(set(re.findall(rf"kplr{kic:09d}-\d{{13}}_llc\.fits", get(folder).decode("utf-8", "replace"))))
    if not names:
        raise ValueError(f"KIC {kic}: no long-cadence light curves at {folder}")
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        raw = list(pool.map(lambda n: get(folder + n), names))
    quarters = [quarter(r) for r in raw]
    first = quarters[0][1]
    columns = {c: np.concatenate([q[c] for q, _ in quarters]) for c, _ in COLUMNS}
    if not (np.diff(columns["time"]) > 0).all():
        raise ValueError(f"KIC {kic}: times out of order")
    head = {"name": first["name"], "source": "Kepler, long cadence, PDCSAP", "epoch": EPOCH, "scale": "TDB", "exposure": first["exposure"]} | {k: first[k] for k, _ in STAR}
    data = encode(head, columns)
    OUT.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    index_path = OUT / "index.json"
    index = json.loads(index_path.read_text(encoding="utf-8")) if index_path.is_file() else {"schema": "noetarium.light-curve/1", "credit": MANIFEST["credit"], "stars": {}}
    index["stars"][path.name] = {
        "name": first["name"], "cadences": int(len(columns["time"])), "of": sum(a["cadences"] for _, a in quarters), "quarters": sorted({int(s) for s in columns["segment"]}), "release": first["release"],
        "sha256": hashlib.sha256(data).hexdigest(), "retrieved": dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds"),
        "source": folder, "files": {n: hashlib.sha256(r).hexdigest() for n, r in zip(names, raw)}}
    index_path.write_text(json.dumps(index, indent=1, ensure_ascii=False), encoding="utf-8")
    return path


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("kic", type=int, nargs="+", help="numbers in the Kepler Input Catalog")
    parser.add_argument("--refresh", action="store_true", help="fetch again what is held")
    a = parser.parse_args()
    failed = 0
    for kic in a.kic:
        try:
            p = build(kic, a.refresh)
            print(f"{p.name}  {p.stat().st_size / 1e6:.2f} MB", flush=True)
        except (OSError, ValueError) as e:
            failed += 1
            print(f"KIC {kic}: {e}", file=sys.stderr, flush=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
