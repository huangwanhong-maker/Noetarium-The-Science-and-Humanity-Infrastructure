"""Checks of the FITS reader (data/formats/fits.py).

- On files written here card by card and byte by byte from the standard, with no FITS library: values of every kind, quotes
  within strings, strings carried over CONTINUE, HIERARCH, undefined values; images with BSCALE, BZERO and BLANK; a table of
  every type read, unsigned integers, TNULL and TDIM; DATASUM and CHECKSUM computed, and one changed byte found.
- What is refused: no SIMPLE, a file cut short in its header and in its data, variable-length columns, ASCII tables read as
  binary ones, a column that is not there.
- Against astropy (a cross-check, skipped without it): the same files written by astropy read alike, and its checksums hold.

    python data/tests/check_fits.py
"""

from __future__ import annotations

import gzip
import io
import struct

import numpy as np

from checks import assert_, check, skip

import fits


def card(keyword: str, value: str = "") -> bytes:
    return f"{keyword:<8}= {value}".ljust(80).encode("ascii")[:80]


def block(data: bytes, fill: bytes) -> bytes:
    return data + fill * (-len(data) % 2880)


def hdu(cards: list, data: bytes = b"") -> bytes:
    return block(b"".join(cards) + b"END".ljust(80), b" ") + block(data, b"\0")


def refused(f, what: str = "") -> bool:
    try:
        f()
    except fits.FitsError as e:
        return what in str(e)
    return False


def primary() -> bytes:
    return hdu([card("SIMPLE", "T".rjust(20)), card("BITPIX", "16".rjust(20)), card("NAXIS", "2".rjust(20)), card("NAXIS1", "3".rjust(20)), card("NAXIS2", "2".rjust(20)),
                card("BSCALE", "0.5"), card("BZERO", "10.0"), card("BLANK", "-1"), card("OBJECT", "'O''Neill   ' / a name"), card("EMPTY", "''"), card("NONE", " / undefined"),
                card("GAIN", "-1.25D-3 / with a D"), card("FLAG", "F"), card("PAIR", "(1.5, -2)"), card("LONG", "'a string that goes on&'"), "CONTINUE  ' and on&'".ljust(80).encode(),
                "CONTINUE  ' and ends'".ljust(80).encode(), "HIERARCH ESO TEL ALT = 45.5 / deg".ljust(80).encode(), "HISTORY made by hand".ljust(80).encode()],
               struct.pack(">6h", 0, 1, 2, 3, -1, 5))


def table() -> bytes:
    row = struct.Struct(">d f h i q B 5s c B 4h i")
    rows = b"".join(row.pack(k + 0.5, -k, k - 32768, 7 if k == 1 else -99, 2 ** 40 + k, 200 + k, b"ab" + bytes([48 + k]) + b" \0", b"T" if k else b"F", 0b10100000, *range(4 * k, 4 * k + 4), 10 * k) for k in range(3))
    names = [("TIME", "D"), ("FLUX", "1E"), ("U16", "I"), ("NULLED", "J"), ("BIG", "K"), ("BYTE", "B"), ("NAME", "5A"), ("OK", "L"), ("BITS", "3X"), ("GRID", "4I"), ("SCALED", "J")]
    cards = [card("XTENSION", "'BINTABLE'"), card("BITPIX", "8"), card("NAXIS", "2"), card("NAXIS1", str(row.size)), card("NAXIS2", "3"), card("PCOUNT", "0"), card("GCOUNT", "1"), card("TFIELDS", str(len(names))), card("EXTNAME", "'ROWS    '")]
    for i, (n, f) in enumerate(names, 1):
        cards += [card(f"TTYPE{i}", f"'{n}'"), card(f"TFORM{i}", f"'{f}'")]
    cards += [card("TZERO3", "32768"), card("TNULL4", "-99"), card("TDIM10", "'(2,2)'"), card("TSCAL11", "0.1"), card("TZERO11", "5.0"), card("TUNIT1", "'d'")]
    return hdu(cards, rows)


def summed(raw: bytes) -> bytes:
    """An HDU with its DATASUM and CHECKSUM written as the standard's appendix J has them (J.1, J.3)."""
    end = raw.index(b"END".ljust(80))
    head, data = raw[:end], raw[(end // 2880 + 1) * 2880:]
    words = lambda b: sum(struct.unpack(f">{len(b) // 4}I", b))
    fold = lambda s: s if s < 2 ** 32 else fold((s & 0xFFFFFFFF) + (s >> 32))
    datasum = fold(words(data))
    body = block(head + card("DATASUM", f"'{datasum}'") + card("CHECKSUM", "'0000000000000000'") + b"END".ljust(80), b" ")
    c = 0xFFFFFFFF ^ fold(words(body) + datasum)
    code = [[0] * 4 for _ in range(4)]
    for i, byte in enumerate(struct.pack(">I", c)):
        q, r = divmod(byte, 4)
        ch = [q + r + 48, q + 48, q + 48, q + 48]
        while any(x in (*range(0x3A, 0x41), *range(0x5B, 0x61)) for x in ch):
            for j in (0, 2):
                if any(ch[j + k] in (*range(0x3A, 0x41), *range(0x5B, 0x61)) for k in (0, 1)):
                    ch[j] += 1
                    ch[j + 1] -= 1
        for j in range(4):
            code[j][i] = ch[j]
    text = bytes(x for r in code for x in r)
    text = text[-1:] + text[:-1]
    return body.replace(b"0000000000000000", text) + data


def main() -> None:
    raw = primary() + table()
    h = fits.read(raw)
    p, t = h
    assert_("two HDUs, named, of their kinds", len(h) == 2 and p.name == "PRIMARY" and p.kind == "IMAGE" and t.name == "ROWS" and t.kind == "BINTABLE")
    x = p.header
    assert_("cards: a quote within a string, the null string, an undefined value, a D exponent, a logical, a complex number",
            x["OBJECT"] == "O'Neill" and x["EMPTY"] == "" and x["NONE"] is None and x["GAIN"] == -1.25e-3 and x["FLAG"] is False and x["PAIR"] == 1.5 - 2j, str({k: x[k] for k in ("OBJECT", "GAIN", "PAIR")}))
    assert_("cards: a string over two CONTINUE cards, a HIERARCH keyword, HISTORY", x["LONG"] == "a string that goes on and on and ends" and x["ESO TEL ALT"] == 45.5 and x["HISTORY"] == ["made by hand"], x["LONG"])
    a = p.image()
    assert_("an image: NAXIS1 runs fastest, BSCALE and BZERO applied, BLANK no value", a.shape == (2, 3) and a[0].tolist() == [10, 10.5, 11] and a[1, 0] == 11.5 and np.isnan(a[1, 1]) and a[1, 2] == 12.5, str(a.tolist()))
    assert_("an image as stored", p.image(scaled=False).tolist() == [[0, 1, 2], [3, -1, 5]])
    assert_("a table: doubles, floats, 64-bit integers, bytes, strings, logicals, bits",
            t.column("time").tolist() == [0.5, 1.5, 2.5] and t.column("FLUX").tolist() == [0, -1, -2] and t.column("BIG").tolist() == [2 ** 40, 2 ** 40 + 1, 2 ** 40 + 2] and t.column("BYTE").tolist() == [200, 201, 202]
            and t.column("NAME").tolist() == ["ab0", "ab1", "ab2"] and t.column("OK").tolist() == [False, True, True] and t.column("BITS")[0].tolist() == [True, False, True] and t.unit("TIME") == "d")
    u = t.column("U16")
    assert_("a table: unsigned integers by TZERO kept as integers", u.dtype == np.uint16 and u.tolist() == [0, 1, 2], f"{u.dtype} {u.tolist()}")
    n = t.values("NULLED")
    assert_("a table: TNULL as NaN, TDIM's shape, TSCAL and TZERO", np.isnan(n[0]) and n[1] == 7 and np.isnan(n[2]) and t.column("GRID")[1].tolist() == [[4, 5], [6, 7]])
    check("a table: TSCAL and TZERO", float(np.abs(t.values("SCALED") - [5, 6, 7]).max()), 1e-12)
    g = fits.read(gzip.compress(raw))
    assert_("gzip is opened when met", g[1].column("TIME").tolist() == [0.5, 1.5, 2.5])

    s = summed(primary()) + summed(table())
    ok = [q.verify() for q in fits.read(s)]
    assert_("DATASUM and CHECKSUM written by the standard's appendix J hold", all(v == {"datasum": True, "checksum": True} for v in ok), str(ok))
    broken = bytearray(s)
    broken[-2880 + 5] ^= 4
    v = fits.read(bytes(broken))[1].verify()
    assert_("one bit changed is found by both sums", v == {"datasum": False, "checksum": False}, str(v))
    assert_("no sums recorded, none claimed", p.verify() == {"datasum": None, "checksum": None})

    varying = table().replace(card("TFORM5", "'K'"), card("TFORM5", "'1P'"))
    ascii_table = hdu([card("XTENSION", "'TABLE   '"), card("BITPIX", "8"), card("NAXIS", "2"), card("NAXIS1", "4"), card("NAXIS2", "1"), card("PCOUNT", "0"), card("GCOUNT", "1"), card("TFIELDS", "1")], b"1234")
    assert_("refused: no SIMPLE, a header cut short, data cut short",
            refused(lambda: fits.read(b"GIF89a"), "SIMPLE") and refused(lambda: fits.read(raw[:2000]), "header") and refused(lambda: fits.read(raw[:-2880]), "ends within the data"))
    assert_("refused by name: a column of varying length, an ASCII table, a column that is not there, a string as numbers",
            refused(lambda: fits.read(primary() + varying)[1].column("BIG"), "varying length") and refused(lambda: fits.read(primary() + ascii_table)[1].columns, "not a binary table")
            and refused(lambda: t.column("MASS"), "no column") and refused(lambda: t.values("NAME"), "no real numbers"))

    try:
        from astropy.io import fits as astropy_fits
    except ImportError:
        skip("fits: no astropy in this environment for the cross-check")
        return
    rng = np.random.default_rng(1)
    cols = {"D": rng.standard_normal(50), "E": rng.standard_normal(50).astype("f4"), "J": rng.integers(-2 ** 31, 2 ** 31, 50).astype("i4"), "U": rng.integers(0, 2 ** 32, 50).astype("u4"),
            "K": rng.integers(0, 2 ** 63, 50).astype("u8"), "V": rng.standard_normal((50, 3, 2)), "S": np.array([f"star {i}" for i in range(50)])}
    from astropy.table import Table
    buffer = io.BytesIO()
    image = rng.integers(0, 2 ** 16, (7, 11)).astype("u2")
    astropy_fits.HDUList([astropy_fits.PrimaryHDU(image), astropy_fits.table_to_hdu(Table(cols))]).writeto(buffer, checksum=True)
    q = fits.read(buffer.getvalue())
    assert_("astropy's table and image read alike (cross-check)", all(np.array_equal(q[1].column(k), v) for k, v in cols.items()) and np.array_equal(q[0].image(), image), ", ".join(k for k, v in cols.items() if not np.array_equal(q[1].column(k), v)))
    assert_("astropy's checksums hold (cross-check)", all(d.verify() == {"datasum": True, "checksum": True} for d in q), str([d.verify() for d in q]))


if __name__ == "__main__":
    main()
