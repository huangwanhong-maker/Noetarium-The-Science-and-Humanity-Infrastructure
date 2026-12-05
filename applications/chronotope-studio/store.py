"""SQLite + content-addressed holding vault + archeion hash-chained journal store for Chronotope Studio (ADR 0214)."""

from __future__ import annotations

import base64
import datetime as dt
import hashlib
import io
import json
import mimetypes
import re
import shutil
import sqlite3
import zipfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_STORE = ROOT / "data" / "cache" / "chronotope-studio" / "projects"
SLUG_RE = re.compile(r"^[a-z0-9][a-z0-9_-]{0,63}$")


def utc_now_iso() -> str:
    return dt.datetime.now(dt.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S.%fZ")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def journal_genesis() -> str:
    return hashlib.sha256(b"").hexdigest()


def journal_seal(previous: str, when: str, who: str, what: str, about: str, note: str) -> str:
    fields = [when, who, what, about, note]
    for f in fields:
        if "\x1f" in f:
            raise ValueError("journal field may not contain unit separator 0x1F")
    canon = "".join(f + "\x1f" for f in fields)
    return hashlib.sha256((previous + "\x00" + canon).encode("utf-8")).hexdigest()


def slugify(name: str) -> str:
    s = re.sub(r"[^a-z0-9_-]+", "-", name.strip().lower()).strip("-")
    if not s:
        s = "project"
    return s[:64]


class ProjectStore:
    """Manages project-based event-relational history corpora on disk."""

    def __init__(self, base_dir: Path | None = None) -> None:
        self.base_dir = Path(base_dir or DEFAULT_STORE)
        self.base_dir.mkdir(parents=True, exist_ok=True)

    def project_dir(self, slug: str) -> Path:
        if not SLUG_RE.match(slug):
            raise ValueError(f"invalid project slug: {slug!r}")
        return self.base_dir / slug

    def _connect(self, slug: str) -> sqlite3.Connection:
        pdir = self.project_dir(slug)
        if not pdir.exists():
            raise FileNotFoundError(f"project not found: {slug}")
        conn = sqlite3.connect(str(pdir / "corpus.sqlite"))
        conn.row_factory = sqlite3.Row
        conn.execute("PRAGMA foreign_keys = ON;")
        return conn

    def _init_db(self, conn: sqlite3.Connection) -> None:
        conn.executescript(
            """
            CREATE TABLE IF NOT EXISTS meta (
                key TEXT PRIMARY KEY,
                value TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS entities (
                id TEXT PRIMARY KEY,
                kind TEXT NOT NULL,
                label TEXT NOT NULL,
                authority_uri TEXT NOT NULL DEFAULT '',
                born TEXT NOT NULL DEFAULT '',
                ended TEXT NOT NULL DEFAULT ''
            );
            CREATE TABLE IF NOT EXISTS conventions (
                id TEXT PRIMARY KEY,
                scheme TEXT NOT NULL,
                version TEXT NOT NULL DEFAULT '',
                holding_digest TEXT NOT NULL DEFAULT '',
                description TEXT NOT NULL DEFAULT ''
            );
            CREATE TABLE IF NOT EXISTS holdings (
                digest TEXT PRIMARY KEY,
                name TEXT NOT NULL,
                media_type TEXT NOT NULL,
                size INTEGER NOT NULL,
                custodian TEXT NOT NULL,
                since TEXT NOT NULL,
                convention_id TEXT NOT NULL DEFAULT ''
            );
            CREATE TABLE IF NOT EXISTS custody_transfers (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                digest TEXT NOT NULL,
                when_iso TEXT NOT NULL,
                from_custodian TEXT NOT NULL,
                to_custodian TEXT NOT NULL,
                observed_digest TEXT NOT NULL,
                note TEXT NOT NULL DEFAULT ''
            );
            CREATE TABLE IF NOT EXISTS events (
                id TEXT PRIMARY KEY,
                title TEXT NOT NULL,
                kind TEXT NOT NULL,
                stamp_json TEXT NOT NULL,
                participants_json TEXT NOT NULL,
                relations_json TEXT NOT NULL,
                states_json TEXT NOT NULL,
                materials_json TEXT NOT NULL,
                provenance_activity TEXT NOT NULL DEFAULT '',
                restriction_id TEXT NOT NULL DEFAULT ''
            );
            CREATE TABLE IF NOT EXISTS restrictions (
                id TEXT PRIMARY KEY,
                ground TEXT NOT NULL,
                trigger_condition TEXT NOT NULL,
                restricted_object TEXT NOT NULL,
                mandatory_residue TEXT NOT NULL,
                declared_by TEXT NOT NULL,
                when_iso TEXT NOT NULL
            );
            CREATE TABLE IF NOT EXISTS corrective_routes (
                id TEXT PRIMARY KEY,
                recipient_authority TEXT NOT NULL,
                contestable_scope TEXT NOT NULL,
                accepts_new_evidence INTEGER NOT NULL,
                requires_reasoned_reply INTEGER NOT NULL,
                open INTEGER NOT NULL
            );
            """
        )
        conn.commit()

    def _append_journal(self, slug: str, who: str, what: str, about: str, note: str) -> dict[str, str]:
        jpath = self.project_dir(slug) / "journal.jsonl"
        prev = journal_genesis()
        last_when = ""
        if jpath.exists():
            lines = [ln for ln in jpath.read_text(encoding="utf-8").splitlines() if ln.strip()]
            if lines:
                last = json.loads(lines[-1])
                prev = last["seal"]
                last_when = last["when"]
        when = utc_now_iso()
        if last_when and when < last_when:
            when = last_when
        seal = journal_seal(prev, when, who, what, about, note)
        entry = {"when": when, "who": who, "what": what, "about": about, "note": note, "seal": seal}
        with jpath.open("a", encoding="utf-8") as fh:
            fh.write(json.dumps(entry, ensure_ascii=False) + "\n")
        return entry

    def read_journal(self, slug: str) -> list[dict[str, str]]:
        jpath = self.project_dir(slug) / "journal.jsonl"
        if not jpath.exists():
            return []
        return [json.loads(ln) for ln in jpath.read_text(encoding="utf-8").splitlines() if ln.strip()]

    def list_projects(self) -> list[dict[str, Any]]:
        out: list[dict[str, Any]] = []
        for p in sorted(self.base_dir.iterdir()):
            if not p.is_dir() or not (p / "corpus.sqlite").exists():
                continue
            try:
                with self._connect(p.name) as conn:
                    meta = {r["key"]: r["value"] for r in conn.execute("SELECT key, value FROM meta")}
                    n_ev = conn.execute("SELECT COUNT(*) FROM events").fetchone()[0]
                    n_ent = conn.execute("SELECT COUNT(*) FROM entities").fetchone()[0]
                    n_hold = conn.execute("SELECT COUNT(*) FROM holdings").fetchone()[0]
                out.append(
                    {
                        "slug": p.name,
                        "title": meta.get("title", p.name),
                        "description": meta.get("description", ""),
                        "default_metric": meta.get("default_metric", "wgs84_3d"),
                        "created": meta.get("created", ""),
                        "events": n_ev,
                        "entities": n_ent,
                        "holdings": n_hold,
                    }
                )
            except Exception:
                continue
        return out

    def create_project(
        self,
        title: str,
        slug: str | None = None,
        description: str = "",
        default_metric: str = "wgs84_3d",
        keeper: str = "steward",
    ) -> dict[str, Any]:
        base_slug = slugify(slug or title)
        final_slug = base_slug
        k = 2
        while (self.base_dir / final_slug).exists():
            final_slug = f"{base_slug[:58]}-{k}"
            k += 1
        pdir = self.project_dir(final_slug)
        (pdir / "holdings").mkdir(parents=True, exist_ok=True)
        conn = sqlite3.connect(str(pdir / "corpus.sqlite"))
        try:
            self._init_db(conn)
            now = utc_now_iso()
            meta = {
                "id": final_slug,
                "title": title,
                "description": description,
                "default_metric": default_metric,
                "created": now,
                "keeper": keeper,
            }
            conn.executemany("INSERT OR REPLACE INTO meta(key, value) VALUES (?, ?)", list(meta.items()))
            # Default CIDOC-CRM + GeoSPARQL convention and open corrective route
            conn.execute(
                "INSERT INTO conventions(id, scheme, version, holding_digest, description) VALUES (?, ?, ?, ?, ?)",
                ("cidoc-crm-geosparql", "CIDOC-CRM + GeoSPARQL", "7.1.3 / 1.1", "", "Default event-based 3D spacetime & relational coding scheme"),
            )
            conn.execute(
                "INSERT INTO corrective_routes(id, recipient_authority, contestable_scope, accepts_new_evidence, requires_reasoned_reply, open) VALUES (?, ?, ?, 1, 1, 1)",
                ("steward-review", f"{title} Stewardship Council", "all events, relations, and classifications"),
            )
            conn.commit()
        finally:
            conn.close()
        self._append_journal(final_slug, keeper, "create_project", final_slug, f"initialized corpus '{title}'")
        return {"slug": final_slug, "title": title, "default_metric": default_metric}

    def delete_project(self, slug: str) -> None:
        pdir = self.project_dir(slug)
        if not pdir.exists():
            raise FileNotFoundError(slug)
        shutil.rmtree(pdir)

    def upsert_entity(self, slug: str, entity: dict[str, Any], who: str = "steward") -> dict[str, Any]:
        eid = str(entity["id"]).strip()
        if not eid:
            raise ValueError("entity id is required")
        with self._connect(slug) as conn:
            conn.execute(
                "INSERT OR REPLACE INTO entities(id, kind, label, authority_uri, born, ended) VALUES (?, ?, ?, ?, ?, ?)",
                (
                    eid,
                    str(entity.get("kind", "entity")),
                    str(entity.get("label", eid)),
                    str(entity.get("authority_uri", "")),
                    str(entity.get("born", "")),
                    str(entity.get("ended", "")),
                ),
            )
            conn.commit()
        self._append_journal(slug, who, "upsert_entity", eid, f"{entity.get('kind', 'entity')}: {entity.get('label', eid)}")
        return entity

    def upsert_convention(self, slug: str, conv: dict[str, Any], who: str = "steward") -> dict[str, Any]:
        cid = str(conv["id"]).strip()
        with self._connect(slug) as conn:
            conn.execute(
                "INSERT OR REPLACE INTO conventions(id, scheme, version, holding_digest, description) VALUES (?, ?, ?, ?, ?)",
                (cid, str(conv.get("scheme", "")), str(conv.get("version", "")), str(conv.get("holding_digest", "")), str(conv.get("description", ""))),
            )
            conn.commit()
        self._append_journal(slug, who, "upsert_convention", cid, str(conv.get("scheme", "")))
        return conv

    def add_holding(
        self,
        slug: str,
        name: str,
        raw_bytes: bytes,
        media_type: str = "",
        custodian: str = "steward",
        convention_id: str = "cidoc-crm-geosparql",
    ) -> dict[str, Any]:
        digest = sha256_bytes(raw_bytes)
        if not media_type:
            guessed, _ = mimetypes.guess_type(name)
            media_type = guessed or "application/octet-stream"
        hpath = self.project_dir(slug) / "holdings" / digest
        if not hpath.exists():
            hpath.write_bytes(raw_bytes)
        now = utc_now_iso()
        with self._connect(slug) as conn:
            conn.execute(
                "INSERT OR IGNORE INTO holdings(digest, name, media_type, size, custodian, since, convention_id) VALUES (?, ?, ?, ?, ?, ?, ?)",
                (digest, name, media_type, len(raw_bytes), custodian, now, convention_id),
            )
            conn.commit()
        self._append_journal(slug, custodian, "ingest_holding", digest, f"{name} ({media_type}, {len(raw_bytes)} bytes)")
        return {"digest": digest, "name": name, "media_type": media_type, "size": len(raw_bytes), "custodian": custodian, "since": now}

    def add_custody_transfer(
        self, slug: str, digest: str, from_cust: str, to_cust: str, note: str = "", observed_digest: str = ""
    ) -> dict[str, Any]:
        hpath = self.project_dir(slug) / "holdings" / digest
        obs = observed_digest or (sha256_bytes(hpath.read_bytes()) if hpath.exists() else "")
        now = utc_now_iso()
        with self._connect(slug) as conn:
            conn.execute(
                "INSERT INTO custody_transfers(digest, when_iso, from_custodian, to_custodian, observed_digest, note) VALUES (?, ?, ?, ?, ?, ?)",
                (digest, now, from_cust, to_cust, obs, note),
            )
            conn.commit()
        self._append_journal(slug, from_cust, "custody_transfer", digest, f"{from_cust} -> {to_cust}: {note}")
        return {"digest": digest, "when": now, "from": from_cust, "to": to_cust, "observed": obs, "note": note}

    def read_holding_bytes(self, slug: str, digest: str) -> tuple[bytes, str, str]:
        if not re.match(r"^[0-9a-f]{64}$", digest):
            raise ValueError("invalid sha256 digest")
        hpath = self.project_dir(slug) / "holdings" / digest
        if not hpath.exists():
            raise FileNotFoundError(digest)
        with self._connect(slug) as conn:
            row = conn.execute("SELECT name, media_type FROM holdings WHERE digest = ?", (digest,)).fetchone()
        name = row["name"] if row else digest
        media = row["media_type"] if row else "application/octet-stream"
        return hpath.read_bytes(), media, name

    def upsert_event(self, slug: str, event: dict[str, Any], who: str = "steward") -> dict[str, Any]:
        eid = str(event["id"]).strip()
        if not eid:
            raise ValueError("event id is required")
        with self._connect(slug) as conn:
            conn.execute(
                """INSERT OR REPLACE INTO events(
                    id, title, kind, stamp_json, participants_json, relations_json, states_json, materials_json, provenance_activity, restriction_id
                ) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)""",
                (
                    eid,
                    str(event.get("title", eid)),
                    str(event.get("kind", "encounter")),
                    json.dumps(event.get("stamp", {}), ensure_ascii=False),
                    json.dumps(event.get("participants", []), ensure_ascii=False),
                    json.dumps(event.get("relations", []), ensure_ascii=False),
                    json.dumps(event.get("states", []), ensure_ascii=False),
                    json.dumps(event.get("materials", []), ensure_ascii=False),
                    str(event.get("provenance_activity", "")),
                    str(event.get("restriction_id", "")),
                ),
            )
            conn.commit()
        self._append_journal(slug, who, "upsert_event", eid, f"{event.get('kind', 'encounter')}: {event.get('title', eid)}")
        return event

    def upsert_restriction(self, slug: str, res: dict[str, Any], who: str = "steward") -> dict[str, Any]:
        rid = str(res["id"]).strip()
        now = str(res.get("when", utc_now_iso()))
        with self._connect(slug) as conn:
            conn.execute(
                "INSERT OR REPLACE INTO restrictions(id, ground, trigger_condition, restricted_object, mandatory_residue, declared_by, when_iso) VALUES (?, ?, ?, ?, ?, ?, ?)",
                (rid, str(res.get("ground", "none")), str(res.get("trigger_condition", "")), str(res.get("restricted_object", "")),
                 str(res.get("mandatory_residue", "")), str(res.get("declared_by", who)), now),
            )
            conn.commit()
        self._append_journal(slug, who, "declare_restriction", rid, f"ground={res.get('ground', 'none')}")
        return res

    def load_project_bundle(self, slug: str) -> dict[str, Any]:
        """Load the full project state plus LIVE SHA-256 re-digests of every holding on disk (detecting tampering!)."""
        pdir = self.project_dir(slug)
        with self._connect(slug) as conn:
            meta = {r["key"]: r["value"] for r in conn.execute("SELECT key, value FROM meta")}
            entities = [dict(r) for r in conn.execute("SELECT * FROM entities ORDER BY id")]
            conventions = [dict(r) for r in conn.execute("SELECT * FROM conventions ORDER BY id")]
            holdings = [dict(r) for r in conn.execute("SELECT * FROM holdings ORDER BY since")]
            transfers = [dict(r) for r in conn.execute("SELECT * FROM custody_transfers ORDER BY id")]
            restrictions = [
                {
                    "id": r["id"],
                    "ground": r["ground"],
                    "trigger_condition": r["trigger_condition"],
                    "restricted_object": r["restricted_object"],
                    "mandatory_residue": r["mandatory_residue"],
                    "declared_by": r["declared_by"],
                    "when": r["when_iso"],
                }
                for r in conn.execute("SELECT * FROM restrictions ORDER BY id")
            ]
            routes = [
                {
                    "id": r["id"],
                    "recipient_authority": r["recipient_authority"],
                    "contestable_scope": r["contestable_scope"],
                    "accepts_new_evidence": bool(r["accepts_new_evidence"]),
                    "requires_reasoned_reply": bool(r["requires_reasoned_reply"]),
                    "open": bool(r["open"]),
                }
                for r in conn.execute("SELECT * FROM corrective_routes ORDER BY id")
            ]
            events = []
            for r in conn.execute("SELECT * FROM events ORDER BY id"):
                events.append(
                    {
                        "id": r["id"],
                        "title": r["title"],
                        "kind": r["kind"],
                        "stamp": json.loads(r["stamp_json"]),
                        "participants": json.loads(r["participants_json"]),
                        "relations": json.loads(r["relations_json"]),
                        "states": json.loads(r["states_json"]),
                        "materials": json.loads(r["materials_json"]),
                        "provenance_activity": r["provenance_activity"],
                        "restriction_id": r["restriction_id"],
                    }
                )

        # Live disk re-digesting for every registered holding (never trusting cached digest!)
        observed_digests: dict[str, str] = {}
        transfers_by_dig: dict[str, list[dict[str, str]]] = {}
        for t in transfers:
            transfers_by_dig.setdefault(t["digest"], []).append(
                {"when": t["when_iso"], "from": t["from_custodian"], "to": t["to_custodian"], "digest": t["observed_digest"], "note": t["note"]}
            )
        custody_chains = []
        for h in holdings:
            hp = pdir / "holdings" / h["digest"]
            obs = sha256_bytes(hp.read_bytes()) if hp.exists() else ""
            observed_digests[h["digest"]] = obs
            h["observed_digest"] = obs
            h["fixity"] = "missing" if not obs else ("intact" if obs == h["digest"] else "altered")
            custody_chains.append(
                {
                    "digest": h["digest"],
                    "custodian": h["custodian"],
                    "since": h["since"],
                    "transfers": transfers_by_dig.get(h["digest"], []),
                }
            )

        corpus = {
            "id": meta.get("id", slug),
            "title": meta.get("title", slug),
            "default_metric": meta.get("default_metric", "wgs84_3d"),
            "entities": entities,
            "conventions": conventions,
            "events": events,
        }
        journal = self.read_journal(slug)
        return {
            "meta": meta,
            "corpus": corpus,
            "holdings": holdings,
            "observed_digests": observed_digests,
            "custody_chains": custody_chains,
            "restrictions": restrictions,
            "corrective_routes": routes,
            "journal": journal,
            "journal_head": journal[-1]["seal"] if journal else journal_genesis(),
        }

    def build_bagit_zip(self, slug: str, bag_tags: dict[str, str], rdf_turtle: str) -> bytes:
        """Assemble a complete RFC 8493 BagIt zip archive containing corpus.json, rdf.ttl, journal, and all holdings."""
        bundle = self.load_project_bundle(slug)
        pdir = self.project_dir(slug)
        buf = io.BytesIO()
        with zipfile.ZipFile(buf, "w", compression=zipfile.ZIP_DEFLATED) as zf:
            for tag_name, tag_body in bag_tags.items():
                zf.writestr(f"{slug}-bag/{tag_name}", tag_body.encode("utf-8"))
            zf.writestr(f"{slug}-bag/data/corpus.json", json.dumps(bundle["corpus"], indent=2, ensure_ascii=False))
            zf.writestr(f"{slug}-bag/data/corpus.ttl", rdf_turtle.encode("utf-8"))
            jpath = pdir / "journal.jsonl"
            if jpath.exists():
                zf.writestr(f"{slug}-bag/data/journal.jsonl", jpath.read_bytes())
            for h in bundle["holdings"]:
                hp = pdir / "holdings" / h["digest"]
                if hp.exists():
                    zf.writestr(f"{slug}-bag/data/holdings/{h['digest']}_{h['name']}", hp.read_bytes())
        return buf.getvalue()
