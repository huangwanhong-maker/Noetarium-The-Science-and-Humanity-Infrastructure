"""A reader for FITS, the format in which astronomy keeps its images and tables.

A FITS file (IAU FITS Working Group, "Definition of the Flexible Image Transport
System (FITS)", version 4.0, 2018; the sections cited below are its own) is a run
of header and data units (HDUs), each a header of 80-character cards and the data it
describes, both filled out to blocks of 2880 bytes (section 3). The first is the
primary HDU, an image that is often empty; the others are extensions, whose XTENSION
says what they hold: an image (IMAGE), or a table of binary rows (BINTABLE).

    hdus = fits.read(path or bytes)         # gzip is opened when met
    hdus[0].header["KEPLERID"]              # a card's value: bool, int, float, complex, str, or None when undefined
    table = fits.named(hdus, "LIGHTCURVE")
    table.values("PDCSAP_FLUX")             # floats, scaled, nulls as NaN
    table.column("SAP_QUALITY")             # as stored, scaled only when the file says so
    hdus[0].image()                         # numpy, the last axis of the array the first of the file (NAXIS1)

What is read: cards with fixed and free values, long strings carried over CONTINUE
cards (section 4.2.1.2), and HIERARCH keywords (ESO's convention); images of every
BITPIX, scaled by BSCALE and BZERO with BLANK as no value; tables of the types L, X,
B, I, J, K, A, E, D, C and M with repeat counts and TDIM, TSCALn and TZEROn (by which
unsigned integers are kept) and TNULLn. What is not, and is refused by name: ASCII
tables, random groups, variable-length columns (P, Q) and tile-compressed images,
which are such tables (section 10).

Checking: an HDU may carry CHECKSUM and DATASUM, the ones' complement sums of 32-bit
words that guard it (section 4.4.2.7 and appendix J). `verify()` recomputes both; a
file cut short is refused when read.

A header's numbers are kept as Python's, and a duplicated keyword keeps its first
value, the others being in `cards`. COMMENT and HISTORY are lists of lines.

Headers need only the standard library; arrays are numpy's.
"""

from __future__ import annotations

import gzip
import re
import struct
from dataclasses import dataclass, field
from pathlib import Path

BLOCK = 2880
CARD = 80

# TFORMn's letters (table 18): numpy's big-endian type and the bytes of one element.
TYPES = {"L": ("S1", 1), "B": (">u1", 1), "I": (">i2", 2), "J": (">i4", 4), "K": (">i8", 8),
         "E": (">f4", 4), "D": (">f8", 8), "C": (">c8", 8), "M": (">c16", 16)}
IMAGE_TYPES = {8: ">u1", 16: ">i2", 32: ">i4", 64: ">i8", -32: ">f4", -64: ">f8"}


class FitsError(ValueError):
    """The bytes are not FITS as the standard has it, or not a part of it that is read here."""


# ---- cards (section 4) --------------------------------------------------------

_NUMBER = re.compile(r"[+-]?(\d+(\.\d*)?|\.\d+)([EeDd][+-]?\d+)?$")


def _value(text: str, keyword: str):
    """A card's value and whether it is a string that goes on in a CONTINUE card."""
    s = text.strip()
    if s.startswith("'"):
        out, i = [], 1
        while True:
            j = s.find("'", i)
            if j < 0:
                raise FitsError(f"{keyword}: a string without its closing quote")
            out.append(s[i:j])
            if s[j + 1:j + 2] == "'":      # a quote within a string is written twice
                out.append("'")
                i = j + 2
                continue
            break
        value = "".join(out)
        # Trailing spaces do not count, though a string of nothing but spaces is not the null string (4.2.1.1).
        value = value.rstrip(" ") if value.strip(" ") else ("" if value == "" else " ")
        return value, value.endswith("&")
    s = s.split("/", 1)[0].strip()
    if s == "":
        return None, False                  # an undefined value
    if s in ("T", "F"):
        return s == "T", False
    if s.startswith("("):
        re_, im = s.strip("()").split(",")
        return complex(float(re_.replace("D", "E")), float(im.replace("D", "E"))), False
    if not _NUMBER.match(s):
        raise FitsError(f"{keyword}: {s!r} is no value")
    return (int(s) if re.fullmatch(r"[+-]?\d+", s) else float(s.replace("D", "E").replace("d", "e"))), False


@dataclass
class Hdu:
    header: dict
    cards: list
    data: bytes = field(repr=False)
    raw_header: bytes = field(repr=False)

    @property
    def name(self) -> str:
        return str(self.header.get("EXTNAME") or ("PRIMARY" if "SIMPLE" in self.header else ""))

    @property
    def kind(self) -> str:
        return "IMAGE" if "SIMPLE" in self.header else str(self.header["XTENSION"]).strip()

    # ---- images (sections 5 and 7.1) ----
    def image(self, scaled: bool = True):
        import numpy as np
        if self.kind != "IMAGE":
            raise FitsError(f"{self.name}: a {self.kind}, not an image")
        shape = [self.header[f"NAXIS{i + 1}"] for i in range(self.header["NAXIS"])][::-1]
        if not shape:
            return None
        a = np.frombuffer(self.data, dtype=IMAGE_TYPES[self.header["BITPIX"]], count=int(np.prod(shape))).reshape(shape)
        scale, zero, blank = self.header.get("BSCALE", 1), self.header.get("BZERO", 0), self.header.get("BLANK")
        if not scaled or (scale == 1 and zero == 0 and blank is None):
            return a.astype(a.dtype.newbyteorder("="))
        out = a.astype(np.float64) * scale + zero
        if blank is not None and self.header["BITPIX"] > 0:
            out[a == blank] = np.nan
        return out

    # ---- binary tables (section 7.3) ----
    @property
    def columns(self) -> list:
        return [c["name"] for c in self._layout()]

    def _layout(self) -> list:
        if self.kind != "BINTABLE":
            raise FitsError(f"{self.name}: a {self.kind}, not a binary table")
        if self.header.get("ZIMAGE") is True:
            raise FitsError(f"{self.name}: a tile-compressed image, which is not read here")
        out, at = [], 0
        for i in range(1, self.header["TFIELDS"] + 1):
            form = str(self.header[f"TFORM{i}"]).strip()
            m = re.match(r"(\d*)([LXBIJKAEDCMPQ])", form)
            if not m:
                raise FitsError(f"{self.name}: TFORM{i} = {form!r}")
            n, letter = int(m[1]) if m[1] else 1, m[2]
            size = (n + 7) // 8 if letter == "X" else n if letter == "A" else n * 8 if letter == "P" else n * 16 if letter == "Q" else n * TYPES[letter][1]
            dim = self.header.get(f"TDIM{i}")
            out.append({"name": str(self.header.get(f"TTYPE{i}", f"col{i}")).strip(), "letter": letter, "repeat": n, "at": at, "size": size, "index": i,
                        "unit": self.header.get(f"TUNIT{i}"), "scale": self.header.get(f"TSCAL{i}", 1), "zero": self.header.get(f"TZERO{i}", 0),
                        "null": self.header.get(f"TNULL{i}"), "shape": tuple(int(x) for x in str(dim).strip("() ").split(","))[::-1] if dim else None})
            at += size
        if at != self.header["NAXIS1"]:
            raise FitsError(f"{self.name}: its columns take {at} bytes and its rows {self.header['NAXIS1']}")
        return out

    def _column(self, name: str) -> dict:
        found = [c for c in self._layout() if c["name"].upper() == name.upper()]     # names do not depend on case (7.3.1)
        if not found:
            raise FitsError(f"{self.name}: no column {name!r}; it has {', '.join(self.columns)}")
        return found[0]

    def unit(self, name: str):
        return self._column(name)["unit"]

    def _stored(self, c: dict):
        import numpy as np
        rows, width = self.header["NAXIS2"], self.header["NAXIS1"]
        if c["letter"] in "PQ":
            raise FitsError(f"{self.name}: {c['name']} holds arrays of varying length, which are not read here")
        cells = np.frombuffer(self.data, dtype=np.uint8, count=rows * width).reshape(rows, width)[:, c["at"]:c["at"] + c["size"]]
        block = np.ascontiguousarray(cells)
        if c["letter"] == "A":
            return np.array([bytes(r).split(b"\0", 1)[0].decode("ascii").rstrip(" ") for r in block])
        if c["letter"] == "X":
            return np.unpackbits(block, axis=1)[:, :c["repeat"]].astype(bool)
        kind = TYPES[c["letter"]][0]
        a = np.frombuffer(block.tobytes(), dtype=kind).reshape(rows, c["repeat"])
        if c["letter"] == "L":
            a = a == b"T"
        else:
            a = a.astype(a.dtype.newbyteorder("="))
        if c["shape"]:
            return a.reshape((rows, *c["shape"]))
        return a[:, 0] if c["repeat"] == 1 else a

    def column(self, name: str):
        """A column as stored; integers offset by TZERO alone (unsigned ones) as exact integers, others scaled."""
        import numpy as np
        c = self._column(name)
        a = self._stored(c)
        if c["letter"] in "AXL" or (c["scale"] == 1 and c["zero"] == 0):
            return a
        if c["letter"] in "BIJK" and c["scale"] == 1 and float(c["zero"]).is_integer():
            unsigned = {("I", 2 ** 15): np.uint16, ("J", 2 ** 31): np.uint32, ("K", 2 ** 63): np.uint64, ("B", -128): np.int8}.get((c["letter"], int(c["zero"])))
            if unsigned is np.uint64:
                return a.view(np.uint64) ^ np.uint64(2 ** 63)
            return (a.astype(np.int64) + int(c["zero"])).astype(unsigned or np.int64)
        return a * c["scale"] + c["zero"]

    def values(self, name: str):
        """A numeric column as floats, scaled, what the file calls null as NaN."""
        import numpy as np
        c = self._column(name)
        if c["letter"] in "AXLCM":
            raise FitsError(f"{self.name}: {name} holds no real numbers")
        a = self._stored(c)
        out = a.astype(np.float64) * c["scale"] + c["zero"]
        if c["null"] is not None and c["letter"] in "BIJK":
            out[a == c["null"]] = np.nan
        return out

    # ---- integrity (4.4.2.7) ----
    def verify(self) -> dict:
        """{"datasum": True | False | None, "checksum": …}: whether each recorded sum holds, None where none is recorded."""
        total = _sum32(self.data)
        recorded = self.header.get("DATASUM")
        whole = _sum32(self.raw_header, total)
        return {"datasum": None if recorded in (None, "") else int(recorded) == total,
                # With CHECKSUM as written, the sum over the whole HDU is minus zero: all ones.
                "checksum": None if self.header.get("CHECKSUM") in (None, "") else whole in (0, 0xFFFFFFFF)}


def _sum32(data: bytes, start: int = 0) -> int:
    """The ones' complement sum of big-endian 32-bit words (appendix J.2)."""
    total = start
    for i in range(0, len(data), BLOCK * 64):
        part = data[i:i + BLOCK * 64]
        total += sum(struct.unpack(f">{len(part) // 4}I", part))
        while total >> 32:
            total = (total & 0xFFFFFFFF) + (total >> 32)
    return total


def _header(data: bytes, at: int):
    header, cards, start, carry = {"COMMENT": [], "HISTORY": []}, [], at, None
    while True:
        block = data[at:at + BLOCK]
        if len(block) < BLOCK:
            raise FitsError("the file ends within a header")
        at += BLOCK
        for i in range(0, BLOCK, CARD):
            try:
                card = block[i:i + CARD].decode("ascii")
            except UnicodeDecodeError:
                raise FitsError("a header holds bytes that are not ASCII") from None
            keyword = card[:8].rstrip()
            if keyword == "END" and card[8:].strip() == "":
                return header, cards, data[start:at], at
            if keyword == "CONTINUE" and carry:
                value, more = _value(card[8:], carry)
                header[carry] = header[carry][:-1] + str(value)
                carry = carry if more else None
                continue
            carry = None
            if keyword in ("COMMENT", "HISTORY"):
                header[keyword].append(card[8:].rstrip())
            elif keyword == "HIERARCH" and "=" in card:
                keyword, text = card[8:].split("=", 1)
                keyword = keyword.strip()
                value, _ = _value(text, keyword)
                header.setdefault(keyword, value)
            elif card[8:10] == "= ":
                value, more = _value(card[10:], keyword)
                if keyword not in header:
                    header[keyword] = value
                    carry = keyword if more else None
            else:
                continue
            cards.append(card)


def read(source) -> list:
    """The HDUs of a FITS file, given its path or its bytes."""
    data = bytes(source) if isinstance(source, (bytes, bytearray, memoryview)) else Path(source).read_bytes()
    if data[:2] == b"\x1f\x8b":
        data = gzip.decompress(data)
    if not data.startswith(b"SIMPLE  ="):
        raise FitsError("not FITS: the first card is not SIMPLE")
    out, at = [], 0
    while at < len(data):
        if out and not data[at:at + BLOCK].strip(b"\0 "):
            break                           # padding after the last HDU
        header, cards, raw, at = _header(data, at)
        if header.get("GROUPS") is True:
            raise FitsError("random groups, which are not read here")
        if header.get("BITPIX") not in IMAGE_TYPES:
            raise FitsError(f"BITPIX = {header.get('BITPIX')!r}")
        size = 0
        if header.get("NAXIS", 0) > 0:
            size = abs(header["BITPIX"]) // 8 * header.get("GCOUNT", 1)
            cells = 1
            for i in range(header["NAXIS"]):
                cells *= header[f"NAXIS{i + 1}"]
            size *= header.get("PCOUNT", 0) + cells          # equation 2
        full = (size + BLOCK - 1) // BLOCK * BLOCK
        if at + full > len(data):
            raise FitsError(f"the file ends within the data of {header.get('EXTNAME') or 'HDU ' + str(len(out))}: {len(data) - at} of {full} bytes")
        out.append(Hdu(header, cards, data[at:at + full], raw))
        at += full
    return out


def named(hdus: list, name: str) -> Hdu:
    """The first HDU of that EXTNAME, whatever its case."""
    for h in hdus:
        if h.name.upper() == name.upper():
            return h
    raise FitsError(f"no HDU named {name!r}; there are {', '.join(h.name or '(unnamed)' for h in hdus)}")
