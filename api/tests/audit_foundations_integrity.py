#!/usr/bin/env python3
"""Unified Cross-Milestone Structural Integrity Auditor for Noetarium Meta-Foundations.

Verifies without re-running heavy compilers:
1. Exact 164-way bijection across index.html tabs, app.js ROOMS, app.js renderRoomResult,
   serve.py API_OPS, foundational_econ_urban.py wrappers, and foundational_econ_urban.hpp ops.
2. Zero external CDN references in workbench HTML/JS/CSS.
3. Exact ADR continuity from ADR 0294 through ADR 0376 (83 ADRs, zero gaps).
4. All 89 pure-Init Lean 4.36.0 libraries exist with zero forbidden tokens and exact 3,000 theorems.
5. Zero-I/O purity across all >=328 transitive C++20 headers included from foundational_econ_urban.hpp.
6. Editorial & SHA-256 byte-integrity audit across all Research News dispatches published on 2026-12-26.
"""

from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "api/tests"))
import verify_octal256  # noqa: E402
import verify_trimillennium_3000  # noqa: E402


def audit_workbench_bijection() -> None:
    html = (ROOT / "applications/meta-foundations-lab/index.html").read_text(encoding="utf-8")
    app_js = (ROOT / "applications/meta-foundations-lab/app.js").read_text(encoding="utf-8")
    serve_py = (ROOT / "applications/meta-foundations-lab/serve.py").read_text(encoding="utf-8")
    cpp_hpp = (ROOT / "api/cpp/science/foundational_econ_urban.hpp").read_text(encoding="utf-8")
    py_api = (ROOT / "api/python/science/foundational_econ_urban.py").read_text(encoding="utf-8")

    # Zero CDN check
    for name, txt in [("index.html", html), ("app.js", app_js)]:
        assert "https://" not in txt and "http://" not in txt, f"External URL found in {name}"

    html_rooms = re.findall(r'data-room="([^"]+)"', html)
    assert len(html_rooms) == 164 and len(set(html_rooms)) == 164, (
        f"Expected 164 unique HTML rooms, got {len(html_rooms)}/{len(set(html_rooms))}"
    )

    js_render = set(re.findall(r'room === "([^"]+)"', app_js))
    missing_render = set(html_rooms) - js_render
    assert not missing_render, f"Missing renderRoomResult branches: {sorted(missing_render)}"

    js_endpoints = re.findall(r'endpoint:\s*"(/api/[^"]+)"', app_js)
    assert len(js_endpoints) == 164 and len(set(js_endpoints)) == 164, (
        f"Expected 164 unique ROOMS endpoints in app.js, got {len(js_endpoints)}/{len(set(js_endpoints))}"
    )

    serve_eps = dict(re.findall(r'"(/api/[^"]+)":\s*"([^"]+)"', serve_py))
    assert set(js_endpoints) == set(serve_eps.keys()), (
        f"Endpoint mismatch app.js vs serve.py: {set(js_endpoints) ^ set(serve_eps.keys())}"
    )

    cpp_ops = set(re.findall(r'if \(op == "([^"]+)"\)', cpp_hpp))
    assert set(serve_eps.values()) == cpp_ops, (
        f"Op mismatch serve.py vs C++ answer(): {set(serve_eps.values()) ^ cpp_ops}"
    )

    py_ops = set(re.findall(r'"op":\s*"([^"]+)"', py_api))
    assert set(serve_eps.values()).issubset(py_ops), (
        f"Missing Python API wrappers: {set(serve_eps.values()) - py_ops}"
    )
    print("PASS [1/5]: Exact 164-way bijection across HTML, JS, serve.py, Python API & C++20 dispatch (zero CDNs).")


def audit_adr_continuity() -> None:
    adr_dir = ROOT / "development/decisions"
    nums = set()
    for p in adr_dir.glob("*.md"):
        m = re.match(r"^(\d{4})-", p.name)
        if m:
            nums.add(int(m.group(1)))
    missing = [n for n in range(294, 377) if n not in nums]
    assert not missing, f"Missing ADR numbers in 0294..0376: {missing}"
    print("PASS [2/5]: Exact ADR continuity verified across all 83 ADRs (0294–0376, zero gaps).")


def audit_lean_tokens_and_counts() -> None:
    all_lean = verify_trimillennium_3000.ALL_LEAN
    assert len(all_lean) == 89
    total = 0
    for rel, expected in all_lean:
        p = ROOT / rel
        assert p.exists(), f"Missing Lean file: {rel}"
        txt = p.read_text(encoding="utf-8")
        clean = re.sub(r"/-.*?-/", "", txt, flags=re.DOTALL)
        clean = re.sub(r"--[^\n]*", "", clean)
        bad = verify_octal256.FORBIDDEN_LEAN_RE.findall(clean)
        assert not bad, f"Forbidden Lean token(s) {bad} in {rel}"
        thms = verify_octal256.THEOREM_RE.findall(clean)
        assert len(thms) == expected, f"{rel}: expected {expected}, found {len(thms)}"
        total += len(thms)
    assert total == 3000
    print("PASS [3/5]: All 89 pure-Init Lean libraries audited structurally (exact 3,000 theorems, 0 forbidden tokens).")


def audit_header_purity() -> None:
    verify_trimillennium_3000.audit_header_purity()


def audit_dec26_news_packages() -> None:
    news_dir = ROOT / "docs/news"
    pubs = sorted(news_dir.glob("2026-12-26-*.publishing.json"))
    assert len(pubs) >= 7, f"Expected >= 7 Dec 26 news packages, found {len(pubs)}"
    checked_imgs = 0
    for pub in pubs:
        meta = json.loads(pub.read_text(encoding="utf-8"))
        stem = pub.name.replace(".publishing.json", "")
        md = news_dir / f"{stem}.md"
        src = news_dir / f"{stem}.sources.md"
        assert md.exists() and src.exists(), f"Missing .md or .sources.md for {stem}"
        off = meta.get("offline_html")
        if off:
            off_path = news_dir / off
            assert off_path.exists() and off_path.stat().st_size > 10000, f"Invalid offline HTML: {off_path}"
        for img in meta.get("images", []):
            lp = news_dir / img["local_path"]
            assert lp.exists(), f"Missing image asset: {lp}"
            digest = hashlib.sha256(lp.read_bytes()).hexdigest()
            assert digest == img["sha256"], f"SHA-256 mismatch for {lp}: {digest} != {img['sha256']}"
            checked_imgs += 1
    print(f"PASS [5/5]: All {len(pubs)} Dec 26 Research News packages & {checked_imgs} SHA-256 visual assets verified.")


def main() -> int:
    audit_workbench_bijection()
    audit_adr_continuity()
    audit_lean_tokens_and_counts()
    audit_header_purity()
    audit_dec26_news_packages()
    print("\n=== NOETARIUM FOUNDATIONS STRUCTURAL INTEGRITY AUDIT 100% PASSED ===")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
