"""The civic layer of a node: groups at every scale (the design record of 2026-12-02, *Groups At Every Scale*, Sections 9 and 10;
thesmos's decisions 0016 to 0019).

A node has a root group of kind host, whose registrar is a person: the person at this computer. Every other group is formed within a
group already there, by one procedure at every depth. A founder petitions with a whole draft charter and its first holders; the other
founders consent; the upstream group's own record examines the petition against the formation rule of its kind; the record itself, an
office or a body decides; and the group is founded in a record of its own from the certificate of its admission. This module is what a
node adds around that procedure. Nothing here decides anything: every verdict is a fold's, read from a session.

- **The root** (``open``): the host group, founded on the catalogue's form with the keeper as its registrar. It is also the node's
  notary, so that the passports of the households kept at the node are witnessed.
- **Persons** (``person``): the people who have a seat at this node, declared at the root, acting from the page as parties of the
  records under the same rules as agents.
- **Keys** (``give_key``, ``take_key``, ``bearer``): a seat may be given a key of its own, so that its person acts from a device of
  their own. A seat with a key is acted for only with that key; the page at this computer acts for the keeper and for the seats that
  have none. A key is shown once, in the answer that gives it; the node keeps its SHA-256 alone.
- **The formation service** (``settle``): when a hosted group's register holds a group admitted and not yet founded, the node founds
  it from its certificate (the founding authored by the upstream group, as thesmos's decision 0017 has it), verifies the birth across
  the two records and reports the founding upstream.
- **The status service** (``reporter``, ``introduce``): what a group's own fold cannot see (a head, a mandate's status at its home, a
  party that exists, a group founded) is reported for its office of status by the root, where the group was formed within the root
  and its charter says that upstream also reports; else through the holder of its office, where the holder is no agent. The node
  never acts in an agent's name.
- **Drafts** (``examine``, ``bill``): a petition's draft examined and a bill drafted before any act is made.
- **Readings** for the page: the society as a forest (``society``), one group as its hall (``hall``), what awaits a person
  (``desk``), public notices across groups (``gazette``), a person's household (``household``).

The gateway serves the same things to outside agents (``gateway_read``, ``gateway_draft``, ``before``, ``after``), so that an agent
of any provider forms a group and legislates in it by the routes a person uses from the page.

    civic = Civic(node)
    civic.open("agora", "mira")                       # the root, once
    civic.person("ana")                                  # a seat for another person at this computer
    draft = civic.draft("community", "readers circle", "To read one book a month.")
    civic.examine("agora", "ana", "community", "readers circle", draft["charter"], draft["holders"])
    civic.petition("agora", "ana", "community", "readers circle", draft["charter"], draft["holders"])
    civic.act("agora", "mira", "answer", {"id": "f-1", "outcome": "admitted"})   # the registrar decides; the node then founds it
"""

from __future__ import annotations

import copy
import hashlib
import hmac
import json
import re
import secrets
import threading
from pathlib import Path

from science import communities as api
from science.engines import EngineError

from .behaviour import episode
from .node import write_into

# A name at this node: a group's, or a person's. Lower-case letters, digits, single spaces and hyphens; it is written in records, in
# addresses and on disk, so it is kept plain.
NAME = re.compile(r"^[a-z0-9](?:[a-z0-9]|[ '-](?=[a-z0-9])){0,62}$")

# The acts a person takes from the page, by kind. Anything else the ground knows is taken too; these have words of their own.
STATUS_REPORTS = ("head of", "mandate status", "parties")


class Refused(ValueError):
    """What the civic layer refuses before any fold is asked, with the reason as the page shows it."""


def clean_party(p: dict) -> dict:
    return {k: p[k] for k in ("id", "kind", "controller", "provider") if p.get(k)}


def page_route(via: dict | None) -> dict:
    """How a person's request reached the node, for the episode that constitutes the act: from the page at this computer's own address,
    or from another address; with the person's own key, or without one."""
    v = via or {}
    out = {"route": "page", "address": "remote" if v.get("address") == "remote" else "local"}
    if v.get("key"):
        out["credential"] = "key"
    return out


class Reading:
    """A group's record read at the node's round. Every view is asked at the group's current turn, so that what is ripe, overdue,
    lapsed, held over or ended is told as of now, though no act has arrived this round; the record itself is untouched."""

    def __init__(self, session, turn: int):
        self.session, self.turn = session, turn

    def view(self, what: str, party: str | None = None, **more) -> dict:
        return self.session.view(what, party, turn=self.turn, **more)

    def state(self) -> dict:
        return self.view("state")

    def profile(self, reader: str | None = None) -> dict:
        return self.view("profile", reader)

    def briefing(self, party: str, mandate: str = "") -> dict:
        return self.view("briefing", party, mandate=mandate)

    def items(self, party: str | None = None) -> dict:
        return self.view("items", party)

    def legislation(self, reader: str | None = None) -> dict:
        return self.view("legislation", reader)

    def formation(self) -> dict:
        return self.view("formation")

    def petition(self, id: str) -> dict:
        return self.view("petition", id=id)

    def continuity(self) -> dict:
        return self.view("continuity")

    def decisions(self) -> dict:
        return self.view("decisions")

    def tally(self, proposal: str, method: str = "") -> dict:
        return self.session.tally(proposal, method)

    @property
    def head(self) -> dict:
        return self.session.head


class Civic:
    def __init__(self, node):
        self.node = node
        self.path: Path | None = (node.folder / "civic.json") if node.folder else None
        self.lock = threading.RLock()
        self.root, self.keeper = "", ""
        self.seats: list[str] = []          # the persons who act from the page
        self.keys: dict[str, dict] = {}     # person → {digest, since, taken}: a seat with a key of its own; a key taken back leaves no digest
        self.labels: dict[str, str] = {}    # how a party or a group is shown, where it differs from its name
        self.works: dict[str, list[dict]] = {}   # group → the works attached to it: {title, href, note}
        self.notes: list[dict] = []         # what a service could not do, said plainly: {at, group, about, why}
        self._charters: dict[str, tuple[int, dict]] = {}
        self._lineage: dict[str, list[str]] = {}
        self._relations: dict[str, tuple] = {}
        self._readings: dict[tuple, dict] = {}   # the society's record and spacetime, kept while the node's records stand
        self.gateway = None                 # the node's gateway, which sets itself here when it is given this layer
        self.runner = None                  # the agents the node runs for their persons (koinonia.runner), where the server keeps one
        self.load()

    # ---- what the layer keeps ---------------------------------------------------------------------------------------------------
    def load(self) -> None:
        if self.path is None or not self.path.is_file():
            return
        d = json.loads(self.path.read_text(encoding="utf-8"))
        self.root, self.keeper = d.get("root", ""), d.get("keeper", "")
        self.seats, self.labels = list(d.get("seats", [])), dict(d.get("labels", {}))
        self.keys = {p: dict(k) for p, k in (d.get("keys") or {}).items() if isinstance(k, dict)}
        self.works, self.notes = dict(d.get("works", {})), list(d.get("notes", []))[-200:]

    def save(self) -> None:
        if self.path is None:
            return
        with self.lock:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            kept = {"format": "noetarium.civic/1", "root": self.root, "keeper": self.keeper, "seats": self.seats, "labels": self.labels,
                    "works": self.works, "notes": self.notes[-200:]}
            if self.keys:   # written only once a key was given, so that a store with none is written as before
                kept["keys"] = self.keys
            write_into(self.path, json.dumps(kept, ensure_ascii=False, indent=1))

    def note(self, group: str, about: str, why: str) -> None:
        with self.lock:
            self.notes.append({"at": self.node.now(), "group": group, "about": about, "why": why})
            self.save()

    # ---- the root and the persons -------------------------------------------------------------------------------------------------
    def open(self, name: str, keeper: str, purpose: str = "", label: str = "") -> dict:
        """Founds the node's root group on the form host, the person at this computer its registrar and the first to hold a seat."""
        name, keeper = name.strip(), keeper.strip()
        with self.lock:
            if self.root:
                raise Refused(f"this node has its root already: {self.root}")
            for what, value in (("the place", name), ("the person", keeper)):
                if not NAME.match(value):
                    raise Refused(f"the name of {what} is lower-case letters, digits, single spaces and hyphens, 63 characters at most")
            if name == keeper:
                raise Refused("the place and the person who keeps it bear different names")
            if name in self.node.communities:
                raise Refused(f"a group named {name} is hosted here")
            charter = api.charter_from("host", name, purpose.strip())
            outcome = self.node.found(name, "", keeper, [[keeper, "registrar"]], [{"id": keeper, "kind": "person"}, {"id": name, "kind": "group"}],
                                      constitution=charter)
            self.root, self.keeper, self.seats = name, keeper, [keeper]
            if label.strip():
                self.labels[keeper] = label.strip()
            if not self.node.notary:
                self.node.notary = name
                self.node.save()
            self.save()
            return {"root": name, "keeper": keeper, "seal": outcome.get("seal"), "notary": self.node.notary}

    def person(self, who: str, label: str = "") -> dict:
        """A seat at this computer for another person: declared at the root by its registrar, who knows them, and entered as a resident
        by their own act."""
        who = who.strip()
        with self.lock:
            self.rooted()
            if not NAME.match(who):
                raise Refused("a person's name here is lower-case letters, digits, single spaces and hyphens, 63 characters at most")
            if who in self.node.communities:
                raise Refused(f"{who} is the name of a group here")
            known = {p["id"]: p for p in self.node.known(self.root)}
            if who in known and known[who].get("kind") != "person":
                raise Refused(f"{who} is known here as no person")
            if who not in known:
                a = self.node.act(self.keeper, "report", {"parties": [{"id": who, "kind": "person"}]})
                a["conduct"] = episode(self.keeper, "act", community=self.root, node=self.node.name, route="page", address="local", act="report",
                                       about=f"{who}, a person who takes a seat at this computer")
                o = self.node.step(self.root, [a])["outcomes"][0]
                if not o.get("admitted"):
                    raise Refused(f"{self.root} did not take the person: {o.get('reason')}")
            if who not in self.seats:
                self.seats.append(who)
            if label.strip():
                self.labels[who] = label.strip()
            self.save()
        joined = None
        if not any(p["party"] == who for p in self.reading(self.root).state().get("positions", [])):
            joined = self.act(self.root, who, "join", {"position": "resident"})
        return {"person": who, "seat": True, "joined": joined}

    def rooted(self) -> None:
        if not self.root:
            raise Refused("this node has no root yet: name the place and its keeper first")

    def seated(self, who: str) -> None:
        if who not in self.seats:
            raise Refused(f"{who or 'no one'} has no seat here")

    # ---- keys of persons --------------------------------------------------------------------------------------------------------------
    def give_key(self, who: str) -> dict:
        """A key of their own for a person who has a seat, so that they act from a device of their own: a new key, which replaces any
        key the seat had. The key is in the answer and nowhere else; the node keeps its SHA-256. From then on the seat is acted for only
        with its key, unless it is the keeper's: the keeper acts from this computer as well."""
        with self.lock:
            self.rooted()
            self.seated(who)
            key = secrets.token_urlsafe(32)
            self.keys[who] = {"digest": hashlib.sha256(key.encode("utf-8")).hexdigest(), "since": self.node.now()}
            self.save()
            return {"person": who, "key": key, "since": self.keys[who]["since"]}

    def take_key(self, who: str) -> dict:
        """A person's key taken back: it opens nothing any more. The seat is then acted for by no one until a new key is given, unless it
        is the keeper's, which this computer acts for still."""
        with self.lock:
            self.seated(who)
            if not (self.keys.get(who) or {}).get("digest"):
                raise Refused(f"{who} holds no key here")
            self.keys[who] = {"digest": "", "since": self.keys[who].get("since", ""), "taken": self.node.now()}
            self.save()
            return {"person": who, "taken": self.keys[who]["taken"]}

    def bearer(self, key: str) -> str:
        """The person whose key this is, or nothing. Every seat's digest is compared, in time that does not depend on where they differ."""
        if not key:
            return ""
        digest = hashlib.sha256(key.encode("utf-8")).hexdigest()
        found = ""
        for who, k in list(self.keys.items()):
            if k.get("digest") and hmac.compare_digest(str(k["digest"]), digest) and who in self.seats:
                found = who
        return found

    def keyed(self, who: str) -> bool:
        """Whether a seat is its person's own: it was given a key (which may since have been taken back), and it is not the keeper's.
        The page at this computer acts for such a seat only with its key."""
        return who in self.keys and who != self.keeper

    def key_state(self, who: str) -> str:
        """"own" for a seat whose key opens it, "taken" for one whose key was taken back, "" for one acted for from this computer."""
        k = self.keys.get(who)
        return "" if k is None else "own" if k.get("digest") else "taken"

    # ---- what a group's record says, kept while its head stands ---------------------------------------------------------------------
    def reading(self, group: str) -> Reading:
        """The group's record as it reads at the node's round."""
        return Reading(self.node.session(group), self.node.hosted(group).turn)

    def charter(self, group: str) -> dict:
        """The charter in force with its digest and levels (the session's view ``charter``), kept while the record's head stands."""
        s = self.node.session(group)
        size = s.head["size"]
        kept = self._charters.get(group)
        if kept is None or kept[0] != size:
            kept = (size, s.charter())
            self._charters[group] = kept
        return kept[1]

    def lineage(self, group: str) -> list[str]:
        """The groups a group was formed within, the root first; none for a group that was formed within no other."""
        if group not in self._lineage:
            origin = self.reading(group).formation().get("origin") or {}
            self._lineage[group] = list(origin.get("lineage") or [])
        return self._lineage[group]

    def holders(self, group: str, position: str) -> list[str]:
        """Who holds a position now, and, if no one does, who acts in it while it is vacant."""
        s = self.reading(group)
        owners = [p["party"] for p in s.state().get("positions", []) if p["position"] == position]
        if owners:
            return owners
        return [a["party"] for a in s.continuity().get("acting", []) if a["position"] == position and a.get("how") == "acting"]

    def kind_of(self, group: str, party: str) -> str:
        return next((p.get("kind", "") for p in self.node.known(group) if p["id"] == party), "")

    def reporter(self, group: str, position: str = "") -> str:
        """The party through which the node reports for a group's office of status (or, with ``position``, for another office that
        reports facts): the root, where the group was formed within it and its charter says that upstream also reports; else a holder
        of the office who is no agent, since the node never acts in an agent's name; else no one."""
        passports = self.charter(group)["charter"].get("passports") or {}
        if passports.get("status also by") == "upstream" and self.root and self.root in self.lineage(group):
            return self.root
        for party in self.holders(group, position or passports.get("status by", "")):
            if self.kind_of(group, party) != "operative":
                return party
        return ""

    def refresh(self, group: str) -> str:
        """Keeps the node's reports for a group flowing through the party that may make them now (offices change hands)."""
        h = self.node.hosted(group)
        who = self.reporter(group)
        if who != h.office:
            with h.lock:
                h.office = who
                self.node.save(group)
        return who

    # ---- the status service ---------------------------------------------------------------------------------------------------------
    def known_at_node(self, party: str) -> dict | None:
        """A party as the root declares it, else as any group hosted here does."""
        for g in ([self.root] if self.root else []) + [n for n in self.node.communities if n != self.root]:
            for p in self.node.known(g):
                if p["id"] == party:
                    return p
        if party in self.node.communities:
            return {"id": party, "kind": "group"}
        return None

    def introduce(self, group: str, party: str) -> bool:
        """Makes a person or a group that the node knows known to a group it approaches: the group's office of status reports it. An
        agent is introduced by no one: it presents its passport. True when the party is known there after the call."""
        if any(p["id"] == party for p in self.node.known(group)):
            return True
        p = self.known_at_node(party)
        if p is None:
            raise Refused(f"{party} is not known at this node")
        if p.get("kind") == "operative":
            raise Refused(f"{party} is an agent: it enters {group} by presenting its passport there")
        through = self.refresh(group)
        if not through:
            raise Refused(f"no one can report for the office of status of {group} now, so {party} cannot be made known there: its office is vacant or held by an agent, "
                          "and its charter does not take such reports from upstream")
        a = self.node.act(through, "report", {"parties": [clean_party(p)]})
        a["conduct"] = episode(through, "check status", community=group, node=self.node.name, address="local", about=f"{party}, known at this node",
                               why="it approached the group")
        o = self.node.step(group, [a])["outcomes"][0]
        if not o.get("admitted"):
            raise Refused(f"{group} did not take the report that {party} exists: {o.get('reason')}")
        return True

    # ---- acts from the page -------------------------------------------------------------------------------------------------------
    def act(self, group: str, who: str, kind: str, fields: dict | None = None, body: str = "", holders: list | None = None, mandate: str = "",
            via: dict | None = None) -> dict:
        """An act a person takes from the page: put to the group's rules like any other, constituted by the episode of the request, and
        followed by what the node's services do on its admission. ``via`` says how the request came ({address: local or remote, key}).
        {admitted, reason, seal, followed}"""
        self.seated(who)
        if group not in self.node.communities:
            raise Refused(f"no group named {group} is hosted here")
        fields = dict(fields or {})
        self.introduce(group, who)
        why = self.before(group, kind, fields, holders)
        if why:
            return {"admitted": False, "reason": why, "seal": None, "followed": []}
        a = self.node.act(who, kind, fields, mandate=mandate, body=body)
        if holders:
            a["holders"] = [list(h) for h in holders]
        named = fields.get("id") or fields.get("formation") or fields.get("proposal") or fields.get("formed") or ""
        a["conduct"] = episode(who, "act", method="POST", act=kind, items=[str(named)] if named else [], **page_route(via))
        o = self.node.step(group, [a])["outcomes"][0]
        followed = self.after(group) if o.get("admitted") else []
        return {"admitted": bool(o.get("admitted")), "reason": o.get("reason", ""), "seal": o.get("seal"), "followed": followed}

    def before(self, group: str, kind: str, fields: dict, holders: list | None = None) -> str:
        """What the node asks of an act before the fold is asked; the reason it is refused, or nothing. A petition to form a group names
        a group no other group at this node bears, since the node keeps each group under its name; a petition revised, sent to review
        or pressed keeps the name it was made with; and its first holders that the node knows are made known to the group the petition
        is made in."""
        if kind == "request" and fields.get("type") == "formation":
            again = any(fields.get(k) for k in ("revises", "reviews", "silence"))   # a petition already made keeps the name it was made with
            name = str(fields.get("name", ""))
            if not again or name:
                if not NAME.match(name):
                    return "a group's name at this node is lower-case letters, digits, single spaces and hyphens, 63 characters at most"
                if not again and name in self.node.communities:
                    return f"the name {name} is borne by a group at this node"
                if not again and self.known_at_node(name) is not None:
                    return f"the name {name} is borne by a party at this node"
            for h in holders or []:
                party = h[0] if isinstance(h, (list, tuple)) else h.get("party", "")
                p = self.known_at_node(party)
                if p is not None and p.get("kind") != "operative":
                    try:
                        self.introduce(group, party)
                    except Refused as error:
                        return str(error)
        return ""

    def after(self, group: str) -> list[dict]:
        """What the node's services do once an act is admitted in a group: the formation service, and the party through which the node
        reports kept current."""
        followed = self.settle(group)
        try:
            self.refresh(group)
        except (EngineError, KeyError, ValueError):
            pass
        return followed

    # ---- the formation service ----------------------------------------------------------------------------------------------------
    def settle(self, group: str) -> list[dict]:
        """Founds every group that the group's register holds as admitted and that is not yet founded here, and reports each founding
        upstream; reports the end of a group formed here that has ended. What cannot be done is said (``notes``) and left as it
        stands: nothing is forced."""
        out = []
        with self.lock:
            try:
                register = self.reading(group).formation().get("register", [])
            except (EngineError, KeyError):
                return out
            for f in register:
                if f.get("status") == "founded" and f.get("name") in self.node.communities:
                    # A group formed here that has ended, at its term or by its own decision: its end is reported in this register.
                    try:
                        if self.reading(f["name"]).continuity().get("ended"):
                            out.append({"group": f["name"], "within": group, "ended": True, "reported": self.report_formed(group, f["name"], "ended")})
                    except (EngineError, KeyError):
                        pass
                    continue
                if f.get("status") != "admitted":
                    continue
                try:
                    out.append(self.found_formed(group, f["name"]))
                except (Refused, ValueError, EngineError, KeyError) as error:
                    self.note(group, f["name"], str(error))
                    out.append({"group": f["name"], "founded": False, "why": str(error)})
        return out

    def found_formed(self, upstream: str, group: str) -> dict:
        """Founds a group that ``upstream`` admitted, from its certificate, in a record of its own; verifies the birth across the two
        records; reports the founding in the upstream register."""
        node = self.node
        up = node.session(upstream)
        c = up.certificate(group)
        cert = c["certificate"]
        if group in node.communities:
            origin = self.reading(group).formation().get("origin") or {}
            if origin.get("within") != upstream or origin.get("seal") != cert["seal"]:
                raise Refused(f"the name {group} is borne by another group at this node; the group {upstream} admitted cannot be founded here under it")
        else:
            declared = {p["id"]: p for p in node.known(upstream)}
            parties, seen = [], set()

            def add(party: str) -> None:  # a party with those who answer for it, each declared before what it controls
                if party in seen or party not in declared:
                    return
                seen.add(party)
                if declared[party].get("controller"):
                    add(declared[party]["controller"])
                parties.append(clean_party(declared[party]))
            for h in cert["holders"]:
                add(h["party"])
            for g in list(cert.get("lineage") or [upstream]) + [group]:
                if g not in seen:
                    seen.add(g)
                    parties.append({"id": g, "kind": "group"})
            fields = {"formed within": upstream, "certificate": c["text"]}
            if c.get("heads"):
                fields["heads"] = c["heads"]
            node.found(group, "", upstream, [[h["party"], h["position"]] for h in cert["holders"]], parties, constitution=copy.deepcopy(c["charter"]), fields=fields)
        self._lineage.pop(group, None)
        birth = api.verify_birth(up, node.session(group))
        if not birth.get("holds"):
            raise Refused(f"the birth of {group} does not verify against the record of {upstream}: {birth.get('reason')}")
        self.refresh(group)
        reported = self.report_formed(upstream, group, "founded")
        return {"group": group, "within": upstream, "kind": cert["kind"], "founded": True, "verified": True, "reported": reported}

    def report_formed(self, upstream: str, group: str, status: str) -> bool:
        """The founding (or the end) of a group formed within, reported in the upstream register by the party through which the node
        reports there, or through the registrar where that is a person. False when no one can: the register then says admitted until
        its registrar reports."""
        registrar = (self.charter(upstream)["charter"].get("formation") or {}).get("registrar", "")
        through = self.reporter(upstream) or self.reporter(upstream, registrar)
        if not through:
            self.note(upstream, group, f"no one can report here that {group} was {status}: the offices that report are vacant or held by agents; its registrar may report it")
            return False
        a = self.node.act(through, "report", {"formed": group, "status": status})
        a["conduct"] = episode(through, "check status", community=upstream, node=self.node.name, address="local", about=f"{group}, formed here, was {status}",
                               why="the node keeps its record")
        o = self.node.step(upstream, [a])["outcomes"][0]
        if not o.get("admitted"):
            self.note(upstream, group, f"the report that {group} was {status} was refused: {o.get('reason')}")
        return bool(o.get("admitted"))

    # ---- drafts ---------------------------------------------------------------------------------------------------------------------
    def forms(self) -> list[dict]:
        """The catalogue of forms, each with its template charter."""
        return [api.form(f["kind"]) for f in api.forms()]

    def draft(self, kind: str, name: str, purpose: str = "", petitioner: str = "", others: list[str] | None = None) -> dict:
        """A charter from a form under a name and a purpose, with the first holders the form gives."""
        f = api.form(kind)
        return {"kind": kind, "name": name, "charter": api.charter_from(kind, name, purpose),
                "holders": api.first_holders(kind, petitioner, others or []) if petitioner else [], "form": {k: f.get(k) for k in ("title", "note", "founder", "others")}}

    def examine(self, group: str, who: str, kind: str, name: str, charter: dict | str, holders: list, mandate: str = "", trial: bool = True,
                revises: str = "") -> dict:
        """The examination a petition of this draft would meet in ``group`` now, and what the node itself would ask of it. With
        ``revises``, the draft is examined as the revision of that petition, which keeps the name it was made with."""
        if group not in self.node.communities:
            raise Refused(f"no group named {group} is hosted here")
        out = self.node.session(group).examine(kind, name, charter, [list(h) if isinstance(h, (list, tuple)) else [h["party"], h["position"]] for h in holders],
                                               who, trial=trial, mandate=mandate, when=self.node.now(), revises=revises)
        node_findings = []
        if not NAME.match(str(name)):
            node_findings.append("a group's name at this node is lower-case letters, digits, single spaces and hyphens, 63 characters at most")
        elif not revises and name in self.node.communities:
            node_findings.append(f"the name {name} is borne by a group at this node")
        elif not revises and self.known_at_node(name) is not None:
            node_findings.append(f"the name {name} is borne by a party at this node")
        unknown = [h[0] if isinstance(h, (list, tuple)) else h["party"] for h in holders]
        unknown = [p for p in unknown if self.known_at_node(p) is None]
        if unknown:
            node_findings.append("not known at this node: " + ", ".join(sorted(set(unknown))))
        out["node"] = node_findings
        out["passes"] = bool(out.get("passes")) and not node_findings
        return out

    def petition(self, group: str, who: str, kind: str, name: str, charter: dict | str, holders: list, id: str = "", mandate: str = "",
                 via: dict | None = None) -> dict:
        """A petition to form a group, by a person from the page; the identifier is the register's next where none is given."""
        id = id or self.next_id(group, "f")
        out = self.act(group, who, "request", {"type": "formation", "id": id, "kind": kind, "name": name, "charter": charter},
                       holders=[list(h) if isinstance(h, (list, tuple)) else [h["party"], h["position"]] for h in holders], mandate=mandate, via=via)
        return {**out, "id": id}

    def next_id(self, group: str, prefix: str) -> str:
        """An identifier no item, proposal or petition of the group bears yet: the prefix and the next number."""
        st = self.reading(group).state()
        taken = {str(x.get("id", "")) for part in ("items", "proposals", "petitions", "claims", "work", "commitments") for x in (st.get(part) or []) if isinstance(x, dict)}
        n = 1
        while f"{prefix}-{n}" in taken:
            n += 1
        return f"{prefix}-{n}"

    def bill(self, group: str, charter: dict | None = None, patch: list | None = None) -> dict:
        """A bill drafted from an edited charter, or a patch judged, in ``group``."""
        return self.node.session(group).bill(charter=charter, patch=patch)

    # ---- what a group holds: read and written by a person, under its norms of access ----------------------------------------------
    def kept(self, group: str, holding: str) -> dict:
        """What the node keeps of a holding's content: {content, source sha256} or {content: None, content status}. It is read the way
        the gateway reads it for an agent, and only after an act of access was admitted."""
        if self.gateway is None:
            from .gateway import Gateway
            Gateway(self.node).civic = self
        return self.gateway.consult_content(group, holding, {})

    def consult(self, group: str, who: str, holding: str, purpose: str = "", via: dict | None = None) -> dict:
        """A person consults a holding: the consultation is an act put to the group's norms of access, and what the holding keeps is
        answered only when it is admitted. {admitted, reason, seal, content?, ..}"""
        out = self.act(group, who, "consult", {"holding": holding, **({"purpose": purpose} if purpose else {})}, via=via)
        if out["admitted"]:
            out.update(self.kept(group, holding))
        return out

    def keep(self, group: str, who: str, holding: str, text: str, within: str = "", source: str = "", licence: str = "",
             via: dict | None = None) -> dict:
        """A person keeps a text in a holding: a new version of a holding that stands (a modification), or a new holding deposited
        within a container. The act names the SHA-256 of the text and carries the text as its body, so that a later reading can be
        held to the digest. {admitted, reason, seal, kind, digest}"""
        if not text.strip():
            raise Refused("there is nothing to keep: the text is empty")
        digest = hashlib.sha256(text.encode("utf-8")).hexdigest()
        stands = any(h.get("id") == holding for h in self.reading(group).state().get("holdings", []))
        fields = {"holding": holding, "digest": digest, "source": source or f"written by {who} at this node's page"}
        if licence:
            fields["licence"] = licence
        if not stands:
            if not NAME.match(holding):
                raise Refused("a new holding is named in lower-case letters, digits, single spaces and hyphens")
            if not within:
                raise Refused(f"there is no holding {holding} here: a new one is deposited within a holding the group has")
            fields["within"] = within
        kind = "modify" if stands else "deposit"
        return {**self.act(group, who, kind, fields, body=text, via=via), "kind": kind, "digest": digest}

    # ---- readings for the page ----------------------------------------------------------------------------------------------------
    def label(self, name: str) -> str:
        return self.labels.get(name, name)

    def parties(self) -> list[dict]:
        """Everyone the node knows, by the records of the groups it hosts: persons, agents, organisations."""
        out: dict[str, dict] = {}
        for g in self.node.communities:
            for p in self.node.known(g):
                if p["id"] in self.node.communities or p.get("kind") in ("community", "group"):
                    continue
                entry = out.setdefault(p["id"], {**clean_party(p), "label": self.label(p["id"]), "known in": []})
                entry["known in"].append(g)
        for who in self.seats:
            if who in out:
                out[who]["seat"] = True
        return sorted(out.values(), key=lambda p: (p["kind"] != "person", p["id"]))

    def society(self) -> dict:
        """The society at this node as a forest: every hosted group with its kind, the group it was formed within, its members and what
        is open in it; each birth verified; the memberships; the records read as a derivation of the grammar of formation."""
        names = sorted(self.node.communities)
        if not names:
            return {"root": self.root, "keeper": self.keeper, "groups": [], "roots": [], "memberships": [], "faults": [], "depth": 0, "derivation": [],
                    "parties": [], "seats": self.seats, "homes": [], "notes": self.notes[-20:]}
        sessions = [self.node.session(n) for n in names]
        forest = api.society(sessions, turns=[self.node.hosted(n).turn for n in names])   # each record at the round its group stands at
        homes = []
        for g in forest["groups"]:
            if g["name"] not in self.node.communities:
                g["hosted"] = False
                continue
            h = self.node.hosted(g["name"])
            c = self.charter(g["name"])["charter"]
            g["hosted"] = True
            g["purpose"] = c.get("purpose", "")
            g["kind"] = g.get("kind") or c.get("order", "")
            g["label"] = self.label(g["name"])
            g["turn"] = h.turn
            g["works"] = self.works.get(g["name"], [])
            g["root"] = g["name"] == self.root
            g["home"] = g["kind"] == "household"
            if g["home"]:
                homes.append(g["name"])
            try:
                p = self.reading(g["name"]).profile()
                g["bills"] = len(p.get("bills", []))
                g["petitions"] = len(p.get("petitions", []))
            except EngineError:
                g["bills"], g["petitions"] = 0, 0
        return {"root": self.root, "keeper": self.keeper, "seats": self.seats, **forest, "parties": self.parties(), "homes": homes, "notes": self.notes[-20:],
                "node": {"name": self.node.name, "url": self.node.url, "notary": self.node.notary}}

    def hall(self, group: str, reader: str = "") -> dict:
        """One group as its hall, as a reader may see it: who it is and where it stands, its charter and the levels of its parts, its
        members and offices, its bills and statute book, what it holds and the work it has posted, what it forms and what was formed
        within it, its continuity, and, for a reader who has a seat, what the reader may do there and what awaits them. What a reader
        who is no party sees of holdings and posted work is what the group's profile shows."""
        if group not in self.node.communities:
            raise Refused(f"no group named {group} is hosted here")
        if reader:
            self.seated(reader)
        s = self.reading(group)
        h = self.node.hosted(group)
        known = {p["id"]: p for p in self.node.known(group)}
        is_party = bool(reader) and reader in known
        profile = s.profile(reader if is_party else None)
        withheld = set(profile.get("withheld", []))
        full = self.charter(group)
        charter = {k: v for k, v in full["charter"].items() if k not in withheld}
        state = s.state()
        positions: dict[str, list[dict]] = {}
        show_holders = "holders" not in withheld
        if show_holders:
            for p in state.get("positions", []):
                positions.setdefault(p["position"], []).append({"party": p["party"], "since": p.get("since"), "label": self.label(p["party"]),
                                                                "kind": known.get(p["party"], {}).get("kind", "")})
        continuity = s.continuity()
        offices = []
        for position, rule in (full["charter"].get("boundary") or {}).items():
            holds = positions.get(position, [])
            offices.append({"position": position, "held by": (full["charter"].get("positions") or {}).get(position, {}).get("held by", []),
                            "entry": rule.get("entry"), "exit": rule.get("exit"), "term": rule.get("term"), "on expiry": rule.get("on expiry"),
                            "if vacant": rule.get("if vacant", []), "holders": holds, "vacant": position in continuity.get("vacant", []),
                            "acting": [a for a in continuity.get("acting", []) if a["position"] == position]})
        you, items = None, []
        if is_party:
            b = s.briefing(reader)
            you = {"party": reader, "positions": [p["position"] for p in state.get("positions", []) if p["party"] == reader], "acts": b.get("acts", []),
                   "work": b.get("work", []), "acting": b.get("acting", []), "duties": b.get("duties", []), "access": b.get("entries", [])}
            items = s.items(reader).get("items", [])
        elif reader:
            you = {"party": reader, "positions": [], "acts": [], "work": [], "acting": [], "duties": [], "access": [], "stranger": True}
        # Posted work with its takings, deliveries and reviews, and who lately reached which holding by which norm: to a party; to
        # others, what the profile shows.
        posted = s.view("work", reader).get("work", []) if is_party else profile.get("work", [])
        reached = state.get("accesses", [])[-12:] if is_party else []
        legislation = s.legislation(reader if is_party else None)
        formation = s.formation()
        named = petitions_named(h.record)
        record = [{"n": k, "seal": h.seals[k - 1], "turn": a.get("turn"), "when": a.get("when", ""), "author": a["author"], "kind": a["kind"],
                   "text": tell(a, group, named)} for k, a in list(enumerate(h.record, 1))[-60:]]
        return {"name": group, "label": self.label(group), "kind": full["charter"].get("order", ""), "purpose": full["charter"].get("purpose", ""),
                "root": group == self.root, "lineage": self.lineage(group), "turn": h.turn, "head": dict(s.head), "reader": reader, "you": you,
                "withheld": sorted(withheld), "charter": {**{k: full[k] for k in ("digest", "levels", "by level", "declared", "entrenched", "enactments")}, "charter": charter},
                "offices": offices, "members": sorted({p["party"] for ps in positions.values() for p in ps}), "holders shown": show_holders,
                "legislation": legislation, "formation": formation, "continuity": continuity, "decisions": s.decisions(),
                "profile": {k: profile.get(k) for k in ("mission", "admission", "claims", "items", "work", "holdings", "rulings", "stalls", "acting", "groups", "petitions",
                                                        "formed within", "formed as", "ends") if k in profile},
                "record": record, "acts": len(h.record), "works": self.works.get(group, []), "parties": sorted(known.values(), key=lambda p: p["id"]),
                "work": posted, "reached": reached, "relations": self.relations(group), "division": self.division(full["charter"] if "payoff" not in withheld else {}, withheld),
                "items": items, "next": {k: self.next_id(group, k) for k in ("b", "p", "a", "f", "q", "c", "w")}, "reports through": h.office}

    def ventures(self, group: str, value: str, method: str = "proportional", unit: str = "", contributions: list[dict] | None = None,
                 work: bool = False, reader: str = "") -> dict:
        """A value made together with ``group``, divided at the venture by its method and then down the groups hosted here, each by its
        own charter's payoff division (the communities domain's ventures, ADR 0206): a reading of the records, which pays no one. The
        contributions are those given and, with ``work``, the group's accepted posted work. Where a group shows its holders to no outsider
        and the reader holds no position in it, what it passes to its members is shown to the reader as passed to "members of" it."""
        if group not in self.node.communities:
            raise Refused(f"no group named {group} is hosted here")
        if reader:
            self.seated(reader)
        contributions = [c for c in (contributions or []) if c.get("party")]
        if not contributions and not work:
            contributions = [{"party": group, "what": "the venture"}]
        names = sorted(self.node.communities)
        sessions = [self.node.session(n) for n in names]
        venture = {"id": f"a venture with {group}", "value": value, "unit": unit, "method": method or "proportional", "contributions": contributions}
        d = api.ventures(venture, sessions, turns=[self.node.hosted(n).turn for n in names],
                         contributions_from=self.node.session(group) if work else None)
        groups = set(names)
        hidden = set()
        for n in names:
            s = self.reading(n)
            if "holders" in set(s.profile().get("withheld", [])) and not (reader and any(p["party"] == reader for p in s.state().get("positions", []))):
                hidden.add(n)
        hops, received = [], {}
        for h in d.get("hops", []):
            to = h["to"]
            if h["from"] in hidden and to != h["from"] and to not in groups:
                to = f"members of {h['from']}"
            hops.append({**h, "to": to, "label": self.label(to) if to in groups or to in self.seats else to})
            if to not in groups and h["from"] != to:
                received[to] = received.get(to, 0) + h["amount"]["value"]
        if hidden:
            d["received"] = {k: {"exact": None, "value": v} for k, v in sorted(received.items())}
        d["hops"] = hops
        d["labels"] = {k: self.label(k) for k in list(d.get("received", {})) + list(d.get("retained", {})) + list(d.get("reaching", {})) if k in groups or k in self.seats}
        d["group"] = group
        d["shown as members"] = sorted(hidden)
        return d

    def fund(self, group: str) -> dict:
        """What a group's charter declares of value (ADR 0209): its fund, the fund's unit and what it holds now, the method by which it
        carries shares into whole units, and the ventures it hosts with their methods."""
        payoff = self.charter(group)["charter"].get("payoff") or {}
        payoff = payoff if isinstance(payoff, dict) else {}
        fund = payoff.get("fund") if isinstance(payoff.get("fund"), str) else ""
        held = next((h for h in self.reading(group).state().get("holdings", []) if h.get("id") == fund), {}) if fund else {}
        ventures = payoff.get("ventures") if isinstance(payoff.get("ventures"), dict) else {}
        return {"fund": fund or None, "unit": held.get("unit", ""), "quantity": held.get("quantity"), "apportion": payoff.get("apportion") or "hamilton",
                "ventures": [{"id": k, "method": (v or {}).get("method", "proportional") if isinstance(v, dict) else "", "retain": (v or {}).get("retain", "0") if isinstance(v, dict) else ""}
                             for k, v in sorted(ventures.items())]}

    def ledger(self, group: str, reader: str = "") -> dict:
        """Value made together realised, divided and paid as acts (ADR 0209), as it concerns ``group``: the ledger read from every hosted
        group's record (the API's communities.ventures.ledger), and of it the tranches the group hosts or takes part in, the arrivals it
        divided, what it owes and has paid, what was paid to it and not yet recorded, and every departure. Where a group shows its holders
        to no outsider and the reader holds no position in it, what it pays to persons is shown as paid to "members of" it."""
        if group not in self.node.communities:
            raise Refused(f"no group named {group} is hosted here")
        if reader:
            self.seated(reader)
        names = sorted(self.node.communities)
        whole = api.venture_ledger([self.node.session(n) for n in names])
        groups = set(names)
        hidden = set()
        for n in names:
            r = self.reading(n)
            if "holders" in set(r.profile().get("withheld", [])) and not (reader and any(p["party"] == reader for p in r.state().get("positions", []))):
                hidden.add(n)

        def shown(payer: str, payee: str) -> str:
            return f"members of {payer}" if payer in hidden and payee not in groups else payee

        tranches = ({w["tranche"] for w in whole["standing"] if w["host"] == group} | {x["tranche"] for x in whole["arrivals"] if x["group"] == group} |
                    {p["tranche"] for p in whole["payments"] if group in (p["group"], p["to"])})
        arrivals = []
        for x in whole["arrivals"]:
            if x["group"] != group:
                continue
            parts: dict[str, int] = {}
            for payee, n in x["parts"].items():
                parts[shown(group, payee)] = parts.get(shown(group, payee), 0) + n
            arrivals.append({**x, "parts": parts, "quota": {} if group in hidden else x["quota"], "tied": [] if group in hidden else x["tied"]})
        dues = [{**d, "payee": shown(d["payer"], d["payee"])} for d in whole["dues"] if d["payer"] == group or d["payee"] == group]
        payments = [{**p, "to": shown(p["group"], p["to"])} for p in whole["payments"] if group in (p["group"], p["to"])]
        standing = []
        for w in whole["standing"]:
            if w["tranche"] not in tranches:
                continue
            parties: dict[str, int] = {}
            for p in whole["payments"]:
                if p["tranche"] == w["tranche"] and p["to"] not in groups:
                    who = shown(p["group"], p["to"])
                    parties[who] = parties.get(who, 0) + p["amount"]
            standing.append({**w, "parties": parties})
        seals = {x["seal"] for x in whole["arrivals"]} | {p["seal"] for p in whole["payments"]} | {r["seal"] for r in whole["receipts"]}
        faults = [f for f in whole["faults"] if f["group"] == group or (f.get("seal") in seals and f.get("seal") in {x["seal"] for x in arrivals} | {p["seal"] for p in payments})]
        labels = {k: self.label(k) for k in {d["payee"] for d in dues} | {d["payer"] for d in dues} | {p["to"] for p in payments} | {p["group"] for p in payments} |
                  {w["host"] for w in standing} if k in groups or k in self.seats}
        return {"group": group, "fund": self.fund(group), "standing": standing, "arrivals": arrivals, "dues": dues, "payments": payments,
                "owed": [d for d in dues if d["payer"] == group and d["due"] > d["paid"]],
                "to receive": [p for p in payments if p["to"] == group and p["status"] == "in transit"],
                "faults": faults, "notes": whole["notes"], "replayed": whole["replayed"], "labels": labels, "shown as members": sorted(hidden)}

    def realise(self, group: str, who: str, venture: str, amount, via: dict | None = None) -> dict:
        """A value made together realised (ADR 0209): ``who`` deposits ``amount`` into the group's fund naming the venture, an act put to
        the group's norms of access like any other. {admitted, reason, seal, followed}"""
        f = self.fund(group)
        if not f["fund"]:
            raise Refused(f"{group} declares no fund in its payoff part, so a value cannot be realised there")
        return self.act(group, who, "deposit", {"holding": f["fund"], "amount": str(int(amount)), "venture": venture}, via=via)

    def pay(self, group: str, who: str, via: dict | None = None) -> dict:
        """The division a group owes paid (ADR 0209): for each due the ledger finds outstanding from ``group``, ``who`` withdraws the units
        owed from the group's fund to the payee, naming the tranche, for the purpose "division". Each withdrawal is put to the group's norms
        of access, which say who may pay. {paid: [{to, amount, tranche, admitted, reason, seal}]}"""
        f = self.fund(group)
        out = []
        for d in self.ledger(group).get("owed", []):
            if d["payee"].startswith("members of "):
                continue
            o = self.act(group, who, "withdraw", {"holding": f["fund"] or "", "amount": str(d["due"] - d["paid"]), "to": d["payee"], "purpose": "division",
                                                 "realised": d["tranche"]}, via=via)
            out.append({"to": d["payee"], "amount": d["due"] - d["paid"], "tranche": d["tranche"], **o})
        return {"paid": out}

    def receive(self, group: str, who: str, via: dict | None = None) -> dict:
        """What was paid to a group recorded (ADR 0209): for each payment to ``group`` that it has not yet recorded, ``who`` deposits it
        into the group's fund naming the payer and the payment's seal. {received: [{from, amount, admitted, reason, seal}]}"""
        f = self.fund(group)
        if not f["fund"]:
            raise Refused(f"{group} declares no fund in its payoff part, so it records no payment")
        out = []
        for p in self.ledger(group).get("to receive", []):
            o = self.act(group, who, "deposit", {"holding": f["fund"], "amount": str(p["amount"]), "from": p["group"], "paid": p["seal"]}, via=via)
            out.append({"from": p["group"], "amount": p["amount"], **o})
        return {"received": out}

    @staticmethod
    def division(charter: dict, withheld: set) -> dict:
        """The division a group's charter declares in its payoff part, as shown to the reader: the declaration, or None where the
        charter declares none (what reaches the group is then kept in its common fund), and whether the part is withheld."""
        payoff = charter.get("payoff") if isinstance(charter.get("payoff"), dict) else {}
        return {"withheld": "payoff" in withheld, "declared": payoff.get("division")}

    def relations(self, group: str) -> dict:
        """How a group stands to the other groups at the node, as its records say: the groups it recognises and at what level, the groups
        that recognise it, the compacts it has ratified, and the groups that share its members. Members are compared only where both
        groups show their holders to anyone. Read once for every state of the node's records."""
        key = (group, tuple((n, len(h.record), h.turn) for n, h in sorted(self.node.communities.items())))
        kept = self._relations.get(group)
        if kept is not None and kept[0] == key:
            return kept[1]
        s = self.reading(group)
        st = s.state()
        public = "holders" not in set(s.profile().get("withheld", []))
        mine = {p["party"] for p in st.get("positions", [])} if public else set()
        by, shared = [], []
        for g in sorted(self.node.communities):
            if g == group:
                continue
            try:
                other = self.reading(g)
                ost = other.state()
            except (EngineError, KeyError):
                continue
            for r in ost.get("recognitions", []):
                if r.get("of") == group:
                    by.append({"by": g, "label": self.label(g), "level": r.get("level", ""), "matter": r.get("matter")})
            if mine and "holders" not in set(other.profile().get("withheld", [])):
                common = sorted(mine & {p["party"] for p in ost.get("positions", [])})
                if common:
                    shared.append({"group": g, "label": self.label(g), "members": common})
        out = {"recognises": [{**r, "label": self.label(str(r.get("of", "")))} for r in st.get("recognitions", [])], "recognised by": by,
               "compacts": st.get("compacts", []), "compact records": st.get("compact records", []), "shares members with": shared,
               "levels": ["none", "exists", "evidence", "undertakings", "decisions"]}
        self._relations[group] = (key, out)
        return out

    # ---- the society's record of events and its spacetime (ADR 0207) ----------------------------------------------------------------
    def record_view(self, reader: str = "", keeper: bool = False) -> tuple[dict, str]:
        """The view of the society's record a reader is given, with words for it. The keeper, at the computer that keeps the place, reads
        every event, as the archive of conduct is kept. Anyone reads the admitted acts, which the gazette and the halls already show. A
        person reads their own refused requests and readings too, and those of the agents they answer for. Where a group shows its
        holders to no outsider, a reader who holds no position in it sees no positions in its events."""
        if keeper:
            return {}, "every event, the refused and the observed among them, as the keeper reads the archive"
        mine: list[str] = []
        if reader:
            self.seated(reader)
            mine = [reader] + sorted(p["id"] for p in self.parties() if p.get("controller") == reader)
        hidden = []
        for n in sorted(self.node.communities):
            s = self.reading(n)
            if "holders" in set(s.profile().get("withheld", [])) and not (reader and any(p["party"] == reader for p in s.state().get("positions", []))):
                hidden.append(n)
        words = "the admitted acts" + (f", and the refused requests and readings of {', '.join(mine)}" if mine else "")
        if hidden:
            words += f"; no positions in {', '.join(hidden)}, which shows its holders to its members alone" if len(hidden) == 1 else \
                     f"; no positions in {', '.join(hidden)}, which show their holders to their members alone"
        return {"sources": ["act"], "authors": mine, "hidden": hidden}, words

    def _society_key(self, what: str, view: dict, **more) -> tuple:
        heads = tuple((n, self.node.session(n).head.get("root", ""), len(self.node.session(n).journal)) for n in sorted(self.node.communities))
        return (what, heads, json.dumps(view, sort_keys=True), json.dumps(more, sort_keys=True))

    def _society_labels(self, names) -> dict:
        return {n: self.label(n) for n in names if self.label(n) != n}

    def events(self, reader: str = "", keeper: bool = False, who: str = "", group: str = "", kind: str = "", offset: int = 0, limit: int = 200) -> dict:
        """The society's record of events (the communities domain's events, ADR 0207): every hosted group's acts, and the episodes of
        conduct that constituted none, in the order of the node's instants, sealed; those concerning a participant, a group or a kind,
        newest last, from ``offset``, at most ``limit``, in the reader's view (``record_view``)."""
        view, words = self.record_view(reader, keeper)
        key = self._society_key("events", view, who=who, group=group, kind=kind, offset=offset, limit=limit)
        kept = self._readings.get(key)
        if kept is not None:
            return kept
        names = sorted(self.node.communities)
        if not names:
            return {"format": "noetarium.events/1", "size": 0, "selected": 0, "events": [], "groups": [], "view": words, "labels": {}}
        d = api.events([self.node.session(n) for n in names], who=who or None, group=group or None, kind=kind or None, offset=offset, limit=limit, **view)
        named = {n: petitions_named(self.node.hosted(n).record) for n in names}
        for e in d.get("events", []):
            a = {"author": e["author"], "kind": e["kind"], "fields": e.get("fields") or {}}
            if e["source"] == "act":
                e["text"] = tell(a, e["group"], named.get(e["group"]))
            elif e["source"] == "refused":
                e["text"] = f"{e['author']} asked to {e['kind']} and was refused" + (f": {e['reason']}" if e.get("reason") else "")
            else:
                e["text"] = f"{e['author']}: {e.get('operation') or e['kind'] or 'conduct'}, recorded as conduct that constitutes no act"
        d["view"] = words
        d["labels"] = self._society_labels(set(d.get("groups", [])) | set(d.get("kinds", {})))
        self._keep_reading(key, d)
        return d

    def spacetime(self, reader: str = "", keeper: bool = False, after: int | None = None, instant: str = "") -> dict:
        """The society's event spacetime (ADR 0207) in the reader's view: each participant's worldline through the events it attends, a
        face between two participants from each meeting to the next, its spin the atoms that tell what the event was and what the relation
        stood at after it; with ``after`` (an event's index) or ``instant``, the spin network just after that event and its defects."""
        view, words = self.record_view(reader, keeper)
        key = self._society_key("spacetime", view, after=after, instant=instant)
        kept = self._readings.get(key)
        if kept is not None:
            return kept
        names = sorted(self.node.communities)
        if not names:
            return {"format": "noetarium.spacetime/1", "participants": [], "atoms": [], "vertices": [], "segments": [], "faces": [], "view": words, "labels": {}}
        d = api.spacetime([self.node.session(n) for n in names], after=after, instant=instant or None, **view)
        d["view"] = words
        d["labels"] = self._society_labels(p["name"] for p in d.get("participants", []))
        self._keep_reading(key, d)
        return d

    def _keep_reading(self, key: tuple, d: dict) -> None:
        if len(self._readings) > 64:
            self._readings.clear()
        self._readings[key] = d

    def desk(self, who: str) -> dict:
        """What awaits a person across every group that knows them, read from the briefings: each entry with the group, what it is
        and what is asked."""
        self.seated(who)
        groups, count = [], 0
        for name in sorted(self.node.communities):
            if not any(p["id"] == who for p in self.node.known(name)):
                continue
            s = self.reading(name)
            try:
                b = s.briefing(who)
            except EngineError:
                continue
            positions = [p["position"] for p in s.state().get("positions", []) if p["party"] == who]
            work = b.get("work", [])
            count += len(work)
            if positions or work:
                groups.append({"group": name, "label": self.label(name), "kind": self.charter(name)["charter"].get("order", ""), "positions": positions,
                               "work": work, "acting": b.get("acting", []), "acts": b.get("acts", [])})
        agents = [p for p in self.parties() if p.get("kind") == "operative" and p.get("controller") == who]
        return {"person": who, "label": self.label(who), "groups": groups, "count": count, "agents": agents, "notes": self.notes[-10:]}

    def registry(self, who: str) -> dict:
        """The registry office: for every group that forms groups or has formed one, its open petitions with their examinations (and,
        for a reader whom the group asks, what it asks of them), the petitions lately closed, and its register."""
        self.seated(who)
        groups = []
        for name in sorted(self.node.communities):
            s = self.reading(name)
            f = s.formation()
            if not f["rules"].get("declared") and not f["register"]:
                continue
            asked = {}
            if any(p["id"] == who for p in self.node.known(name)):
                try:
                    asked = {w["id"]: w for w in s.briefing(who).get("work", []) if w["kind"] in ("decide", "consent", "revise")}
                except EngineError:
                    asked = {}
            registrar = f["rules"].get("registrar", "")
            groups.append({"group": name, "label": self.label(name), "kind": self.charter(name)["charter"].get("order", ""), "registrar": registrar,
                           "kept by": self.holders(name, registrar), "kinds": sorted(f["rules"].get("kinds", {})), "turn": self.node.hosted(name).turn,
                           "petitions": [{**p, "asked": asked.get(p["id"])} for p in f["petitions"]], "closed": f["closed"][-8:], "register": f["register"]})
        return {"groups": groups, "keeper": self.keeper, "you keep the place": who == self.keeper, "notes": self.notes[-20:],
                "open": sum(len(g["petitions"]) for g in groups), "yours": sum(1 for g in groups for p in g["petitions"] if p.get("asked"))}

    def gazette(self, limit: int = 120) -> dict:
        """Public notices across the groups hosted here, newest first: foundings, petitions and their decisions, bills and their
        adoption, admissions and departures, the ends of groups."""
        notices = []
        for name, h in self.node.communities.items():
            named = petitions_named(h.record)
            for k, a in enumerate(h.record, 1):
                if not notable(a):
                    continue
                notices.append({"group": name, "n": k, "seal": h.seals[k - 1] if k <= len(h.seals) else "", "when": a.get("when", ""), "turn": a.get("turn"),
                                "kind": a["kind"], "who": a["author"], "text": tell(a, name, named)})
        notices.sort(key=lambda x: (x["when"], x["group"], x["n"]), reverse=True)
        return {"notices": notices[:limit], "count": len(notices)}

    def household(self, who: str) -> dict:
        """A person's household at this node, if they keep one: its agents and the mandates it issued, with where each may be used."""
        self.seated(who)
        for name in sorted(self.node.communities):
            st = self.reading(name).state()
            if self.charter(name)["charter"].get("order") != "household":
                continue
            if not any(p["party"] == who and p["position"] == "principal" for p in st.get("positions", [])):
                continue
            agents = [clean_party(p) for p in st.get("declared", []) if p.get("kind") == "operative"]
            revoked = {m["id"] for m in st.get("mandates", []) if m.get("revoked")}
            used = {m["id"]: m.get("used", {}) for m in st.get("mandates", [])}
            # What each mandate covers is in the act that granted it; the state says which stand revoked and what was charged.
            grants = [a["grant"] for a in self.node.hosted(name).record if a["kind"] == "mandate" and isinstance(a.get("grant"), dict)]
            mandates = [{"id": g["id"], "holder": g.get("holder", ""), "kinds": g.get("kinds", []), "communities": g.get("communities", []), "until": g.get("until", ""),
                         "to": g.get("to"), "revoked": g["id"] in revoked, "used": used.get(g["id"], {})} for g in grants]
            return {"person": who, "home": name, "agents": agents, "mandates": mandates, "head": dict(self.node.session(name).head)}
        return {"person": who, "home": "", "agents": [], "mandates": []}

    # ---- the gateway's side: the same things for an outside agent -------------------------------------------------------------------
    def gateway_read(self, c: str, rest: list[str], query: dict, info: dict | None):
        """What the gateway serves of a group's law and formation to anyone (as a reader of its public profile) or to a party under its
        credential: (status, body), or nothing where the route is not one of these."""
        s = self.reading(c)
        party = info["party"] if info else None
        if rest == ["charter"]:
            withheld = set(s.profile(party).get("withheld", []))
            full = self.charter(c)
            return 200, {**{k: full[k] for k in ("digest", "levels", "by level", "declared", "entrenched", "enactments")},
                         "charter": {k: v for k, v in full["charter"].items() if k not in withheld}, "withheld": sorted(withheld)}
        if rest == ["legislation"]:
            return 200, s.legislation(party)
        if rest == ["formation"]:
            return 200, {**s.formation(), "lineage": self.lineage(c), "forms": "GET /forms"}
        if len(rest) == 2 and rest[0] == "petitions":
            try:
                return 200, s.petition(rest[1])
            except EngineError:
                return 404, {"error": f"no petition {rest[1]}"}
        if rest == ["continuity"]:
            return 200, s.continuity()
        if rest == ["decisions"]:
            return 200, s.decisions()
        return None

    def gateway_draft(self, c: str, rest: list[str], info: dict, body: dict):
        """A draft judged for a party under its credential, constituting no act: (status, body)."""
        if rest == ["examine"]:
            for k in ("kind", "name", "charter", "holders"):
                if k not in body:
                    return 422, {"refused": "an examination asks {kind, name, charter, holders}", "fields": [k]}
            try:
                return 200, self.examine(c, info["party"], str(body["kind"]), str(body["name"]), body["charter"], list(body["holders"]), mandate=info["mandate"],
                                         revises=str(body.get("revises", "") or ""))
            except (EngineError, Refused, KeyError, TypeError, IndexError) as error:
                return 422, {"refused": str(error)[:400]}
        if rest == ["bill"]:
            if ("charter" in body) == ("patch" in body):
                return 422, {"refused": "a bill is drafted from an edited charter or judged from a patch, one of the two", "fields": ["charter", "patch"]}
            try:
                return 200, self.bill(c, charter=body.get("charter"), patch=body.get("patch"))
            except (EngineError, Refused) as error:
                return 422, {"refused": str(error)[:400]}
        return None

    def node_read(self, parts: list[str]):
        """What the gateway serves of the node as a whole, to anyone."""
        if parts == ["forms"]:
            return 200, {"forms": self.forms(), "root": self.root,
                         "how": "POST /c/<group>/examine {kind, name, charter, holders} judges a draft; POST /c/<group>/acts "
                                "{kind: request, fields: {type: formation, id, kind, name, charter}, holders} petitions"}
        if parts == ["society"]:
            so = self.society()
            return 200, {"root": so["root"], "roots": so["roots"], "depth": so["depth"], "derivation": so["derivation"], "faults": so["faults"],
                         "groups": [{k: g.get(k) for k in ("name", "kind", "within", "lineage", "depth", "status", "verified", "purpose", "formed", "petitions", "bills")}
                                    for g in so["groups"]]}
        if parts == ["gazette"]:
            return 200, self.gazette(60)
        return None


# ---- acts told in words ---------------------------------------------------------------------------------------------------------------
NOTABLE = {"found", "admit", "join", "leave", "amend", "recognise", "present"}


def notable(a: dict) -> bool:
    """Whether an act is a public notice: a founding, a petition to form a group and its decision, a bill and its adoption, an
    admission or a departure, a recognition, the arrival of an agent."""
    kind, f = a["kind"], a.get("fields") or {}
    if kind in NOTABLE:
        return True
    if kind == "request" and f.get("type") == "formation":
        return True
    if kind == "answer" and f.get("outcome") in ("admitted", "returned", "declined", "upheld"):
        return True
    if kind == "report" and "formed" in f:
        return True
    if kind == "propose":
        return True
    return False


def petitions_named(record: list[dict]) -> dict[str, str]:
    """The petitions and the proposals of a record by their identifiers, each as the words that name it: "the petition to form X",
    "the bill X"."""
    out = {}
    for a in record:
        f = a.get("fields") or {}
        if a["kind"] == "request" and f.get("type") == "formation" and f.get("id") and f.get("name"):
            out[str(f["id"])] = f"the petition to form {f['name']}"
        if a["kind"] == "propose" and f.get("id"):
            if f.get("title"):
                out[str(f["id"])] = f"the bill {f['title']}"
            elif f.get("change.form") and str(f["change.form"]) in out:
                out[str(f["id"])] = "the proposal to admit " + out[str(f["change.form"])]
    return out


def with_fund(charter: dict, unit: str, fund: str = "fund", office: str = "", ventures: dict | None = None) -> dict:
    """A charter given a fund for value made together (ADR 0209): a metered holding in ``unit`` kept by ``office`` (the first position the
    charter names, unless one is given), norms by which any position deposits into it and the office withdraws from it for the purpose
    "division", and its payoff part naming the fund and the ventures it hosts. The charter is changed in place and returned."""
    office = office or next(iter(charter.get("positions") or {}), "")
    charter.setdefault("holdings", {})[fund] = {"kind": "fund", "unit": unit, "quantity": 0, "custodian": office, "visibility": "members",
                                                "provenance": {"source": "value made together, empty at its founding", "licence": "the group's own"}}
    norms = charter.setdefault("access", {}).setdefault("norms", [])
    norms += [{"id": f"the {fund} deposited into", "who": "any position", "may": "deposit", "object": fund},
              {"id": f"the {fund} consulted", "who": "any position", "may": "consult", "object": fund},
              {"id": f"the division paid from the {fund}", "who": office, "may": "withdraw", "object": fund, "for": ["division"]}]
    payoff = charter.setdefault("payoff", {})
    payoff["fund"] = fund
    if ventures:
        payoff["ventures"] = ventures
    return charter


def tell(a: dict, group: str = "", named: dict[str, str] | None = None) -> str:
    """An act of a record in a sentence, for a reader who knows no field names; ``named`` gives the petitions of the record their
    words."""
    kind, who, f = a["kind"], a["author"], a.get("fields") or {}
    named = named or {}

    def petition(id) -> str:
        return named.get(str(id), f"the petition {id}")
    if kind == "found":
        if f.get("formed within"):
            return f"{f.get('community', group)} was founded within {f['formed within']}"
        return f"{who} founded {f.get('community', group)}"
    if kind == "join":
        return f"{who} joined as {f.get('position', 'a member')}"
    if kind == "leave":
        return f"{who} left" + (f" the position {f['position']}" if f.get("position") and f["position"] != "all" else "")
    if kind == "admit":
        how = " by the residual decision" if f.get("residual") else " as caretaker" if f.get("caretaker") else ""
        return f"{who} admitted {f.get('whom', f.get('caretaker', 'a party'))} as {f.get('position', '')}{how}"
    if kind == "apply" or (kind == "request" and f.get("type") == "application"):
        return f"{who} applied for {f.get('position', 'a position')}"
    if kind == "request" and f.get("type") == "formation":
        if f.get("revises"):
            return f"{who} revised {petition(f['revises'])}"
        if f.get("reviews"):
            return f"{who} asked for the review of {petition(f['reviews'])}"
        if f.get("silence"):
            return f"{who} pressed the rule of silence on {petition(f['silence'])}"
        return f"{who} petitioned to form {f.get('name', 'a group')}, a group of kind {f.get('kind', '')} (petition {f.get('id', '')})"
    if kind == "attest" and f.get("formation"):
        return f"{who} consented to {petition(f['formation'])}"
    if kind == "cancel" and f.get("formation"):
        return f"{who} withdrew {petition(f['formation'])}"
    if kind == "cancel" and f.get("proposal"):
        return f"{who} withdrew {named.get(str(f['proposal']), 'the proposal ' + str(f['proposal']))}"
    if kind == "answer":
        outcome = f.get("outcome", "answered")
        finding = f": {f['finding']}" if f.get("finding") else ""
        what = named.get(str(f.get("id")), f"the item {f.get('id', '')}")
        return f"{who} {outcome} {what}{finding}"
    if kind == "report":
        if "formed" in f:
            if f.get("caretaker"):
                return f"{who} appointed {f['caretaker']} caretaker of {f.get('position', 'an office')} in {f['formed']}"
            return f"{f['formed']} was reported {f.get('status', '')}"
        if "parties" in f:
            names = f["parties"]
            if isinstance(names, str):
                try:
                    names = json.loads(names)
                except ValueError:
                    names = []
            return f"{who} reported the arrival of " + ", ".join(p.get("id", "") for p in names if isinstance(p, dict))
        if "head of" in f:
            return f"{who} reported the head of {f['head of']}"
        if "mandate status" in f:
            return f"{who} reported the mandate {f['mandate status']} {f.get('status', '')}"
        return f"{who} reported"
    if kind == "propose":
        what = f.get("title") or f.get("id", "a proposal")
        if f.get("change.form"):
            return f"{who} proposed that the body admit {petition(f['change.form'])}"
        if f.get("change.dissolve"):
            return f"{who} proposed to dissolve the group: {f['change.dissolve']}"
        level = f" at the {f['level']} level" if f.get("level") else f" under {f['decision']}" if f.get("decision") else ""
        return f"{who} proposed {what}{level}"
    if kind == "vote":
        return f"{who} voted {f.get('value', '')} on {named.get(str(f.get('id')), 'the proposal ' + str(f.get('id', '')))}"
    if kind == "amend":
        return f"{who} adopted {named.get(str(f.get('id')), 'the proposal ' + str(f.get('id', '')))}"
    if kind == "attest" and f.get("proposal"):
        return f"{who} attested the outcome of {named.get(str(f['proposal']), 'the proposal ' + str(f['proposal']))}: {f.get('outcome', '')}"
    if kind == "attest" and "head" in json.dumps(f):
        return f"{who} witnessed a head"
    if kind == "mandate":
        g = a.get("grant") or {}
        return f"{who} gave {g.get('holder', 'a party')} the mandate {g.get('id', '')}"
    if kind == "revoke":
        return f"{who} revoked the mandate {f.get('which', '')}"
    if kind == "present":
        return f"{who} presented a passport"
    if kind == "recognise":
        return f"{who} recognised {f.get('of', '')} at the level of {f.get('level', '')}"
    if kind == "say":
        text = (a.get("body") or "").strip()
        return f"{who} said" + (f": {text[:160]}" if text else " something")
    if kind == "deposit" and f.get("paid"):
        return f"{who} recorded {f.get('amount', '')} paid by {f.get('from', 'a payer')} into the {f.get('holding', 'fund')}, a share of a value made together"
    if kind == "deposit" and f.get("venture"):
        return f"{who} realised {f.get('amount', '')} of the venture {f['venture']} into the {f.get('holding', 'fund')}"
    if kind == "withdraw" and f.get("realised"):
        return f"{who} paid {f.get('to', 'a payee')} {f.get('amount', '')} from the {f.get('holding', 'fund')}, the division of a value made together"
    if kind in ("consult", "use", "deposit", "modify", "lend", "withdraw"):
        done = {"consult": "consulted", "use": "used", "deposit": "deposited", "modify": "modified", "lend": "lent", "withdraw": "withdrew"}[kind]
        return f"{who} {done} {f.get('holding', 'a holding')}"
    return f"{who}: {kind}" + (f" {f.get('id')}" if f.get("id") else "")
