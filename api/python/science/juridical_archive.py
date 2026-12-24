"""Independent Python 3 standard-library cross-verifier for CRJA-1.0 RFC 8493 BagIt
containers and RFC 6962 Merkle trees (Archeion Invariant 8 / Infrastructure ADR 0217).

Hardened per forensic audit: enforces unlisted data/ detection, tagmanifest path safety
and mandatory tag coverage, bagit.txt & Payload-Oxum checks, single-pass RFC 8493
percent-decoding, strict '\\n' leaf splitting, RFC 6962 tree-size pinning, warrant journal
chain verification, role-commitment k/l + residue coverage checks, SLVV summary commitment
verification, and transitive tagmanifest bundle-seal pinning with zero uncaught exceptions.
"""

from __future__ import annotations

import hashlib
import json
import pathlib
import sys
from typing import Dict, List, Optional, Tuple


def sha256_bytes(data: bytes) -> bytes:
    return hashlib.sha256(data).digest()


def sha256_hex(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _rfc6962_split(n: int) -> int:
    k = 1
    while 2 * k < n:
        k *= 2
    return k


def rfc6962_merkle_root(leaves: List[bytes]) -> bytes:
    """Computes the RFC 6962 §2.1 Merkle tree root over ordered byte leaves."""
    if not leaves:
        return sha256_bytes(b"")
    hashed = [sha256_bytes(b"\x00" + leaf) for leaf in leaves]

    def _root(start: int, count: int) -> bytes:
        if count == 1:
            return hashed[start]
        k = _rfc6962_split(count)
        left = _root(start, k)
        right = _root(start + k, count - k)
        return sha256_bytes(b"\x01" + left + right)

    return _root(0, len(hashed))


def verify_rfc6962_inclusion(leaf: bytes, index: int, size: int, path_hex: List[str], root_hex: str) -> bool:
    """Verifies an RFC 6962 §2.1.1 inclusion proof independently using hashlib."""
    if index < 0 or index >= size:
        return False
    sides: List[bool] = []
    n, i = size, index
    while n > 1:
        k = _rfc6962_split(n)
        if i < k:
            sides.append(False)
            n = k
        else:
            sides.append(True)
            i -= k
            n -= k
    if len(sides) != len(path_hex):
        return False
    h = sha256_bytes(b"\x00" + leaf)
    try:
        for step, sib_hex in enumerate(path_hex):
            if len(sib_hex) != 64:
                return False
            sib = bytes.fromhex(sib_hex)
            is_right = sides[len(sides) - 1 - step]
            h = sha256_bytes(b"\x01" + (sib + h if is_right else h + sib))
    except ValueError:
        return False
    return h.hex() == root_hex


def _safe_rel_path(rel: str) -> bool:
    if not rel or rel.startswith("/") or "\\" in rel:
        return False
    for part in rel.split("/"):
        if part in ("", ".", ".."):
            return False
    return True


def _decode_bagit_path(p: str) -> str:
    """Single-pass RFC 8493 §2.1.3 percent-decoder matching archeion::packages::decode_path."""
    out: List[str] = []
    i = 0
    n = len(p)
    while i < n:
        if p[i] == "%" and i + 2 < n:
            code = p[i + 1 : i + 3].upper()
            if code == "25":
                out.append("%")
                i += 3
                continue
            if code == "0D":
                out.append("\r")
                i += 3
                continue
            if code == "0A":
                out.append("\n")
                i += 3
                continue
        out.append(p[i])
        i += 1
    return "".join(out)


def _parse_manifest(text: str) -> Tuple[Dict[str, str], List[str]]:
    digests: Dict[str, str] = {}
    faults: List[str] = []
    for idx, raw in enumerate(text.split("\n"), 1):
        if raw.endswith("\r"):
            raw = raw[:-1]
        if not raw:
            continue
        sp = -1
        for k, ch in enumerate(raw):
            if ch in (" ", "\t"):
                sp = k
                break
        if sp != 64:
            faults.append(f"line {idx}: expected 64-hex SHA-256 digest")
            continue
        dig = raw[:64]
        if any(ch not in "0123456789abcdefABCDEF" for ch in dig):
            faults.append(f"line {idx}: non-hex digest")
            continue
        rest_idx = sp
        while rest_idx < len(raw) and raw[rest_idx] in (" ", "\t"):
            rest_idx += 1
        if rest_idx >= len(raw):
            faults.append(f"line {idx}: missing path")
            continue
        path = _decode_bagit_path(raw[rest_idx:])
        if path in digests:
            faults.append(f"line {idx}: duplicate manifest path {path}")
            continue
        digests[path] = dig.lower()
    return digests, faults


def _verify_journal_chain(journal_text: str, expected_head: str) -> Tuple[bool, int, str]:
    prev = sha256_hex(b"")
    prev_when = ""
    count = 0
    for idx, line in enumerate(journal_text.split("\n"), 1):
        if not line:
            continue
        try:
            obj = json.loads(line)
        except Exception as exc:
            return False, count, f"warrant_journal line {idx} invalid JSON: {exc}"
        fields = [obj.get("when"), obj.get("who"), obj.get("what"), obj.get("about"), obj.get("note")]
        seal = obj.get("seal")
        if any(not isinstance(f, str) for f in fields) or not isinstance(seal, str):
            return False, count, f"warrant_journal line {idx} missing required fields"
        if any("\x1f" in f for f in fields):
            return False, count, f"warrant_journal line {idx} contains forbidden 0x1F"
        if count > 0 and fields[0] < prev_when:
            return False, count, f"warrant_journal line {idx} timestamp earlier than predecessor"
        canon = "".join(f + "\x1f" for f in fields)
        calc = sha256_hex((prev + "\x00" + canon).encode("utf-8"))
        if calc != seal:
            return False, count, f"warrant_journal line {idx} seal mismatch"
        prev = seal
        prev_when = fields[0]
        count += 1
    if prev != expected_head:
        return False, count, f"warrant_journal head mismatch: computed={prev} expected={expected_head}"
    return True, count, ""


def verify_crja_bag_directory(
    bag_dir: str | pathlib.Path,
    expected_bundle_seal_sha256: Optional[str] = None,
    expected_tree_size: Optional[int] = None,
    required_k: int = 3,
    required_l: int = 2,
) -> Tuple[bool, Dict[str, object]]:
    """Independently validates an exported CRJA-1.0 RFC 8493 BagIt directory offline."""
    root = pathlib.Path(bag_dir)
    report: Dict[str, object] = {
        "bag_dir": str(root),
        "valid": False,
        "utf8_valid": True,
        "payload_files_checked": 0,
        "tag_files_checked": 0,
        "leaves_verified": 0,
        "journal_entries_verified": 0,
        "residues_verified": 0,
        "slvv_proofs_verified": 0,
        "merkle_root_sha256": "",
        "bundle_seal_sha256": "",
        "faults": [],
    }
    faults: List[str] = report["faults"]  # type: ignore[assignment]

    try:
        for req in ("bagit.txt", "bag-info.txt", "manifest-sha256.txt", "tagmanifest-sha256.txt"):
            fp = root / req
            if not fp.is_file() or fp.is_symlink():
                faults.append(f"Missing required BagIt file: {req}")
        if faults:
            return False, report

        bagit_text = (root / "bagit.txt").read_bytes().decode("utf-8")
        if not bagit_text.startswith("BagIt-Version: 1.0"):
            faults.append("bagit.txt does not start with BagIt-Version: 1.0")

        tm_bytes = (root / "tagmanifest-sha256.txt").read_bytes()
        bundle_seal = sha256_hex(tm_bytes)
        report["bundle_seal_sha256"] = bundle_seal
        if expected_bundle_seal_sha256 and bundle_seal != expected_bundle_seal_sha256:
            faults.append("CRJA bundle seal mismatch against pinned tagmanifest-sha256.txt digest")

        tag_manifest, tm_faults = _parse_manifest(tm_bytes.decode("utf-8"))
        faults.extend(f"tagmanifest: {f}" for f in tm_faults)
        for req_tag in ("bagit.txt", "bag-info.txt", "manifest-sha256.txt"):
            if req_tag not in tag_manifest:
                faults.append(f"tagmanifest omits mandatory tag file: {req_tag}")
        for rel, expected in tag_manifest.items():
            if not _safe_rel_path(rel):
                faults.append(f"Unsafe tag path: {rel}")
                continue
            fp = root / rel
            if not fp.is_file() or fp.is_symlink():
                faults.append(f"Missing or symlinked tag file: {rel}")
                continue
            raw = fp.read_bytes()
            if sha256_hex(raw) != expected:
                faults.append(f"Tag digest mismatch: {rel}")
            raw.decode("utf-8")
            report["tag_files_checked"] = int(report["tag_files_checked"]) + 1  # type: ignore[arg-type]

        pay_manifest, pm_faults = _parse_manifest((root / "manifest-sha256.txt").read_bytes().decode("utf-8"))
        faults.extend(f"manifest: {f}" for f in pm_faults)

        # Walk disk under data/ to reject unlisted payload files and symlinks (RFC 8493 §3).
        data_dir = root / "data"
        disk_payload_paths: set[str] = set()
        octets = 0
        if data_dir.is_dir():
            for fp in data_dir.rglob("*"):
                if fp.is_symlink():
                    faults.append(f"Forbidden symlink under data/: {fp}")
                    continue
                if fp.is_file():
                    rel = fp.relative_to(root).as_posix()
                    disk_payload_paths.add(rel)
                    octets += fp.stat().st_size
                    if rel not in pay_manifest:
                        faults.append(f"Unlisted payload file under data/: {rel}")
        else:
            faults.append("Missing data/ payload directory")

        secret_markers = (
            "ephemeral_witness_secret",
            "epoch_salt_raw",
            '"epoch_salt":',
            '"role_secret":',
            "local_ephemeral_keys",
        )
        for rel, expected in pay_manifest.items():
            if not rel.startswith("data/") or not _safe_rel_path(rel):
                faults.append(f"Unsafe payload path: {rel}")
                continue
            fp = root / rel
            if not fp.is_file() or fp.is_symlink():
                faults.append(f"Missing payload file: {rel}")
                continue
            raw = fp.read_bytes()
            if sha256_hex(raw) != expected:
                faults.append(f"Payload digest mismatch: {rel}")
            try:
                low = raw.decode("utf-8").lower()
                for m in secret_markers:
                    if m in low:
                        faults.append(f"Ephemeral witness secret marker '{m}' leaked in {rel}")
            except UnicodeDecodeError:
                report["utf8_valid"] = False
                faults.append(f"Invalid UTF-8 bytes in {rel}")
            report["payload_files_checked"] = int(report["payload_files_checked"]) + 1  # type: ignore[arg-type]

        # Check Payload-Oxum and CRJA-R3-Merkle-Root in bag-info.txt.
        bag_info = (root / "bag-info.txt").read_bytes().decode("utf-8")
        bag_info_map: Dict[str, str] = {}
        for ln in bag_info.split("\n"):
            if ": " in ln:
                k, v = ln.split(": ", 1)
                bag_info_map[k] = v
        expected_oxum = f"{octets}.{len(disk_payload_paths)}"
        if bag_info_map.get("Payload-Oxum") != expected_oxum:
            faults.append(f"Payload-Oxum mismatch: bag-info={bag_info_map.get('Payload-Oxum')} actual={expected_oxum}")

        # Verify mandatory CRJA-1.0 files & cross-stream consistency.
        req_crja = (
            "data/crja/records_r3.jsonl",
            "data/crja/merkle_leaves_r3.txt",
            "data/crja/warrant_journal.jsonl",
            "data/crja/role_commitments.jsonl",
            "data/crja/mandatory_public_residues.jsonl",
            "data/crja/slvv_views.jsonl",
            "data/crja/offline_anchor.txt",
        )
        for rf in req_crja:
            if not (root / rf).is_file():
                faults.append(f"Missing mandatory CRJA file: {rf}")
        if faults:
            return False, report

        # Strict '\n' splitting matching C++ split_strict_lf_nonempty() identically.
        leaves_raw = (root / "data/crja/merkle_leaves_r3.txt").read_bytes().decode("utf-8")
        leaves = [ln.encode("utf-8") for ln in leaves_raw.split("\n") if ln]
        recomputed_root = rfc6962_merkle_root(leaves).hex()
        report["leaves_verified"] = len(leaves)
        report["merkle_root_sha256"] = recomputed_root

        if expected_tree_size is not None and len(leaves) != expected_tree_size:
            faults.append(f"Pinned tree size mismatch: actual={len(leaves)} expected={expected_tree_size}")

        rec_lines = [ln for ln in (root / "data/crja/records_r3.jsonl").read_bytes().decode("utf-8").split("\n") if ln]
        if len(rec_lines) != len(leaves):
            faults.append("records_r3.jsonl line count mismatches merkle_leaves_r3.txt")
        else:
            for idx, (rl, lf) in enumerate(zip(rec_lines, leaves)):
                obj = json.loads(rl)
                if obj.get("r3_digest") != sha256_hex(lf):
                    faults.append(f"records_r3.jsonl line {idx+1} r3_digest mismatches leaf")

        anchor_map: Dict[str, str] = {}
        for ln in (root / "data/crja/offline_anchor.txt").read_bytes().decode("utf-8").split("\n"):
            if ": " in ln:
                k, v = ln.split(": ", 1)
                anchor_map[k] = v

        if anchor_map.get("R3-Merkle-Root-SHA256") != recomputed_root:
            faults.append("offline_anchor R3-Merkle-Root-SHA256 mismatch")
        if bag_info_map.get("CRJA-R3-Merkle-Root") != recomputed_root:
            faults.append("bag-info CRJA-R3-Merkle-Root mismatch")
        if anchor_map.get("Record-Count") != str(len(leaves)):
            faults.append("offline_anchor Record-Count mismatch")
        if anchor_map.get("Ephemeral-Witness-Keys-Included") != "0":
            faults.append("offline_anchor Ephemeral-Witness-Keys-Included is not 0")

        j_ok, j_cnt, j_err = _verify_journal_chain(
            (root / "data/crja/warrant_journal.jsonl").read_bytes().decode("utf-8"),
            anchor_map.get("Warrant-Journal-Head-SHA256", ""),
        )
        report["journal_entries_verified"] = j_cnt
        if not j_ok:
            faults.append(j_err)

        res_lines = [ln for ln in (root / "data/crja/mandatory_public_residues.jsonl").read_bytes().decode("utf-8").split("\n") if ln]
        report["residues_verified"] = len(res_lines)
        if anchor_map.get("Public-Residue-Count") != str(len(res_lines)):
            faults.append("offline_anchor Public-Residue-Count mismatch")
        residue_cids = set()
        for ln in res_lines:
            robj = json.loads(ln)
            if not robj.get("statement"):
                faults.append("Empty Mandatory Public Residue statement")
            residue_cids.add(robj.get("commitment_id"))

        bkt_cnt: Dict[str, int] = {}
        bkt_roles: Dict[str, set[str]] = {}
        for ln in (root / "data/crja/role_commitments.jsonl").read_bytes().decode("utf-8").split("\n"):
            if not ln:
                continue
            cobj = json.loads(ln)
            if cobj.get("witness_protected"):
                bkt = str(cobj.get("quasi_id_bucket", ""))
                bkt_cnt[bkt] = bkt_cnt.get(bkt, 0) + 1
                bkt_roles.setdefault(bkt, set()).add(str(cobj.get("role_class", "")))
            if cobj.get("consent") == "revoked_shredded" and cobj.get("commitment_id") not in residue_cids:
                faults.append(f"Revoked commitment {cobj.get('commitment_id')} missing Mandatory Public Residue")
        for bkt, cnt in bkt_cnt.items():
            if cnt < required_k or len(bkt_roles.get(bkt, set())) < required_l:
                faults.append(f"Offline k/l anonymity failed for bucket {bkt}")

        # Verify every SLVV RFC 6962 inclusion proof + size pin + full_r3_digest + SUM commitment!
        slvv_raw = (root / "data/crja/slvv_views.jsonl").read_bytes().decode("utf-8")
        for ln in slvv_raw.split("\n"):
            if not ln:
                continue
            obj = json.loads(ln)
            idx = int(obj["leaf_index"])
            sz = int(obj["tree_size"])
            sibs = list(obj["proof_siblings"])
            if sz != len(leaves) or idx < 0 or idx >= len(leaves):
                faults.append(f"SLVV size/index mismatch for {obj.get('record_id')}")
                continue
            lf = leaves[idx]
            lf_str = lf.decode("utf-8")
            sum_marker = ";SUM=" + str(obj.get("summary_commitment", "")) + ";"
            if (
                obj.get("archive_merkle_root") != recomputed_root
                or obj.get("full_r3_digest") != sha256_hex(lf)
                or sum_marker not in lf_str
                or not verify_rfc6962_inclusion(lf, idx, sz, sibs, recomputed_root)
            ):
                faults.append(f"SLVV proof or summary commitment failed for {obj.get('record_id')}")
            else:
                report["slvv_proofs_verified"] = int(report["slvv_proofs_verified"]) + 1  # type: ignore[arg-type]

    except Exception as exc:
        faults.append(f"Verifier exception: {exc}")

    report["valid"] = len(faults) == 0
    return bool(report["valid"]), report


def main() -> int:
    if len(sys.argv) < 2 or len(sys.argv) > 3:
        print("Usage: python3 juridical_archive.py <crja_bag_dir> [expected_bundle_seal_sha256]", file=sys.stderr)
        return 2
    pin = sys.argv[2] if len(sys.argv) == 3 else None
    ok, rep = verify_crja_bag_directory(sys.argv[1], expected_bundle_seal_sha256=pin)
    print(json.dumps(rep, indent=2, sort_keys=True))
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
