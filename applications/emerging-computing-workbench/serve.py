"""Serve the Emerging Computing Workbench on this computer.

The Emerging Computing Workbench runs the physical-computing domain's simulators as experiments and books the energy of each
verified result with every overhead, from the wall plug down to the primitive, beside its physical floors (ADR 0223), on a
declared profile or on a system of devices in their thermal zones and environment (ADR 0224). The page is served from
this directory, and the code it shares from the repository's ``domains/``, ``foundations/`` and ``visualization/`` under the
same paths, with the data cache at ``/data/``. Every number is the API's engines' (``science.physical_computing``): one for
each family of substrates and one for the account alone, kept running by this server, a request a line. The profiles of
declared energy, the device presets and the example systems are the domain's data (``domains/physical-computing/profiles/``,
``devices/``, ``systems/``), read here and sent whole.

    GET  /api/status            the engines: written, built, current; the limits of a request
    GET  /api/catalogue         every built family's experiments, with their parameters, profiles and baselines
    GET  /api/profiles          the declared profiles by id, each parameter with its value, grade and source
    GET  /api/keys              the parameters a profile may declare: unit, direction, admissible range, stage
    GET  /api/floors?temperature=&wavelength=&precision=&cold=
                                the physical floors
    GET  /api/kinds             the kinds of device a system may use, with their inputs
    GET  /api/devices           the device presets by id, each parameter with its value, grade and source
    GET  /api/systems           the example systems by id, their presets resolved
    POST /api/run               {experiment, params, profile? | system?, overrides? | system_overrides?, baseline?,
                                baseline_overrides?, baseline_system?, rule?}: a run and the account of its result
    POST /api/account           {profile | system, overrides? | system_overrides?, workload, rule?, baseline?, baseline_overrides?,
                                baseline_system?, baseline_workload?}: the account alone, for figures changed by hand, with no run
    POST /api/translate         {profile, overrides?}: the system of devices whose account is the profile's
    POST /api/sweep             {system, system_overrides?, variable, values, workload | experiment and params, rule?}: the
                                account with one variable held at each value in turn

A system is named by its id among the examples or given whole (``noetarium.hardware/1``); its overrides are keyed by variable
ids (``environment.ambient_temperature``, ``device.<id>.<key>``, ``zone.<id>.temperature``, ``operation.<name>``).

The engines are built by the application's recipe (``recipe.json``), which the page may run:

    GET  /setup                 its steps, and which are done
    POST /setup/run[?again=1]   build the engines (again)

Only 127.0.0.1 is bound unless ``--host`` says otherwise. On a public address nothing is built without the server's token
(``--token``), and runs are held within smaller limits.

Usage::

    python applications/emerging-computing-workbench/serve.py [--host 127.0.0.1] [--port 9270] [--open]

then open http://127.0.0.1:9270/ in a browser.
"""

from __future__ import annotations

import argparse
import http.server
import json
import sys
import threading
import urllib.parse
import webbrowser
from pathlib import Path

APP = Path(__file__).resolve().parent
ROOT = APP.parents[1]
sys.path.insert(0, str(ROOT / "api" / "python"))

from science import physical_computing as pc  # noqa: E402
from science.engines import EngineError  # noqa: E402

MOUNTS = {
    "/domains/": ROOT / "domains",
    "/foundations/": ROOT / "foundations",
    "/visualization/": ROOT / "visualization",
    "/data/": ROOT / "data" / "cache",
}
TYPES = {
    ".html": "text/html; charset=utf-8",
    ".js": "text/javascript; charset=utf-8",
    ".mjs": "text/javascript; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".json": "application/json",
    ".svg": "image/svg+xml",
    ".png": "image/png",
}
RECIPE = None
WRITES = {"allowed": True, "token": None}
# The limits of a request: its bytes and the seconds a run may take.
LIMITS = {"bytes": 2_000_000, "seconds": 300.0}

_KEPT: set[str] = set()
_KEPT_LOCK = threading.Lock()
_CATALOGUE: dict[str, tuple] = {}


def kept(name: str):
    """A family's engine (or the ledger's), its process kept running after its first request."""
    e = pc.engine(name)
    with _KEPT_LOCK:
        if name not in _KEPT:
            e.keep(1)
            _KEPT.add(name)
    return e


def ask(name: str, op: str, **request) -> dict:
    e = kept(name)
    if not e.program.exists():
        raise EngineError(f"the engine {name} is not built: build the engines first")
    return e.ask(op, timeout=LIMITS["seconds"], **request)


def status() -> dict:
    engines = []
    for name in ["ledger", *pc.FAMILIES]:
        written = name == "ledger" or name in pc.families()
        s = pc.engine(name).status() if written else {"name": name, "built": False, "current": False}
        engines.append({"name": name, "written": written, **{k: s.get(k) for k in ("built", "current", "built_at", "toolchain")}})
    return {"engines": engines, "limits": LIMITS,
            "built": sum(1 for e in engines if e["built"]), "written": sum(1 for e in engines if e["written"])}


def catalogue() -> list[dict]:
    """Every built family's experiments, each family's list kept while its engine is not rebuilt."""
    out: list[dict] = []
    for name in pc.families():
        e = pc.engine(name)
        if not e.program.exists():
            continue
        stamp = (e.record() or {}).get("built_at"), e.program.stat().st_mtime_ns
        if _CATALOGUE.get(name, (None,))[0] != stamp:
            _CATALOGUE[name] = (stamp, ask(name, "catalogue")["experiments"])
        out += _CATALOGUE[name][1]
    return out


def profile_given(given, overrides) -> dict:
    """A profile named by its id, or given whole, with its parameters overridden."""
    if isinstance(given, str):
        if given not in pc.profiles():
            raise ValueError(f"no profile named {given}")
        return pc.profile(given, overrides)
    if isinstance(given, dict):
        return pc.profile(given, overrides) if overrides else given
    raise ValueError("a profile is named by its id or given whole")


def system_given(given, overrides) -> dict:
    """A system named by its id among the examples, or given whole, its presets resolved and its variables overridden."""
    if isinstance(given, str):
        if given not in pc.systems():
            raise ValueError(f"no example system named {given}")
        return pc.system(given, overrides)
    if isinstance(given, dict):
        return pc.system(given, overrides)
    raise ValueError("a system is named by its id or given whole")


def substrate_of(body: dict, desc: dict | None = None) -> dict:
    """The substrate's side of a request: a system where one is given, else a profile."""
    if body.get("system") is not None:
        return {"system": system_given(body["system"], body.get("system_overrides"))}
    given = body.get("profile") or (desc or {}).get("profile")
    return {"profile": profile_given(given, body.get("overrides"))}


def baseline_of(body: dict, desc: dict | None = None) -> dict:
    if body.get("baseline_system") is not None:
        return {"baseline_system": system_given(body["baseline_system"], body.get("baseline_system_overrides"))}
    base = body.get("baseline", (desc or {}).get("baseline"))
    return {"baseline": profile_given(base, body.get("baseline_overrides"))} if base else {}


def systems() -> dict:
    out = {}
    for sid, raw in pc.systems().items():
        try:
            out[sid] = {**pc.system(sid), "file": raw.get("file", "")}
        except ValueError as error:  # a preset not in the catalogues: shown with its fault, not dropped
            out[sid] = {**raw, "fault": str(error)}
    return out


def sweep_request(body: dict) -> dict:
    if body.get("system") is None:
        raise ValueError("a sweep needs a system")
    values = body.get("values")
    if not isinstance(values, list) or not values or len(values) > 200 or not all(isinstance(v, (int, float)) for v in values):
        raise ValueError("a sweep takes from 1 to 200 values")
    req: dict = {"system": system_given(body["system"], body.get("system_overrides")), "variable": str(body.get("variable") or "environment.ambient_temperature"),
                 "values": values, "rule": body.get("rule") or "none"}
    if isinstance(body.get("workload"), dict):
        return ask("ledger", "sweep", workload=body["workload"], **req)
    experiment = body.get("experiment")
    if not isinstance(experiment, str):
        raise ValueError("a sweep needs a workload, or an experiment whose run gives one")
    return ask(pc.family_of(experiment), "sweep", experiment=experiment, params=body.get("params") or {}, **req)


def run_request(body: dict) -> dict:
    experiment = body.get("experiment")
    if not isinstance(experiment, str):
        raise ValueError("a run names its experiment")
    fam = pc.family_of(experiment)
    desc = next((e for e in catalogue() if e["id"] == experiment), None)
    if desc is None:
        raise ValueError(f"no experiment named {experiment} among the built engines")
    req: dict = {"experiment": experiment, "params": body.get("params") or {}, **substrate_of(body, desc), **baseline_of(body, desc),
                 "utilisations": body.get("utilisations") or [0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]}
    if body.get("rule"):
        req["rule"] = body["rule"]
    return ask(fam, "run_account", **req)


def account_request(body: dict) -> dict:
    if not isinstance(body.get("workload"), dict):
        raise ValueError("an account needs the workload of a result")
    req: dict = {**substrate_of(body), **baseline_of(body), "workload": body["workload"], "rule": body.get("rule") or "none",
                 "utilisations": body.get("utilisations") or [0.01, 0.02, 0.05, 0.1, 0.2, 0.3, 0.5, 0.7, 0.9, 1.0]}
    if isinstance(body.get("baseline_workload"), dict):
        req["baseline_workload"] = body["baseline_workload"]
    for k in ("latency", "ceiling"):
        if isinstance(body.get(k), (int, float)):
            req[k] = body[k]
    return ask("ledger", "account", **req)


def write_refusal(handler) -> str | None:
    if not WRITES["allowed"]:
        return "this server builds nothing: start it with --token to allow it with a token"
    if WRITES["token"] and handler.headers.get("Authorization", "") != f"Bearer {WRITES['token']}":
        return "building on this server needs its token"
    origin = handler.headers.get("Origin")
    if origin is not None and urllib.parse.urlparse(origin).netloc != handler.headers.get("Host", ""):
        return "this server builds only at its own page's asking"
    return None


def recipe_job():
    global RECIPE
    if RECIPE is None:
        sys.path.insert(0, str(ROOT / "data" / "acquisition"))
        import recipe
        RECIPE = recipe.Job(APP / "recipe.json", ROOT)
    return RECIPE


class Handler(http.server.SimpleHTTPRequestHandler):
    extensions_map = {**http.server.SimpleHTTPRequestHandler.extensions_map, **TYPES}

    def translate_path(self, path: str) -> str:
        path = urllib.parse.unquote(path.split("?", 1)[0].split("#", 1)[0])
        prefix = next((p for p in MOUNTS if path.startswith(p)), None)
        base, rel = (MOUNTS[prefix], path[len(prefix):]) if prefix else (APP, path.lstrip("/"))
        target = (base / rel).resolve()
        if target != base and base not in target.parents:
            return str(base / "__outside__")
        return str(target)

    def json_body(self) -> dict | None:
        length = int(self.headers.get("Content-Length", "0") or 0)
        if length > LIMITS["bytes"]:
            if length <= 16 * 1024 * 1024:
                self.rfile.read(length)  # taken and dropped, so that the sender hears the refusal
            self.reply_json({"message": f"the request is longer than this server takes ({LIMITS['bytes']:,} bytes)"}, 413)
            return None
        try:
            body = json.loads(self.rfile.read(length).decode("utf-8") or "{}")
            if not isinstance(body, dict):
                raise ValueError("a request is a JSON object")
            return body
        except ValueError as error:
            self.reply_json({"message": f"not a request: {error}"}, 400)
            return None

    def do_GET(self) -> None:
        url = urllib.parse.urlparse(self.path)
        if url.path == "/api/status":
            return self.reply_json({**status(), "builds": write_refusal(self) is None}, 200)
        if url.path == "/api/catalogue":
            return self.answer(catalogue)
        if url.path == "/api/profiles":
            return self.answer(pc.profiles)
        if url.path == "/api/keys":
            return self.answer(lambda: ask("ledger", "keys")["keys"])
        if url.path == "/api/kinds":
            return self.answer(lambda: ask("ledger", "kinds")["kinds"])
        if url.path == "/api/devices":
            return self.answer(pc.devices)
        if url.path == "/api/systems":
            return self.answer(systems)
        if url.path == "/api/floors":
            query = dict(urllib.parse.parse_qsl(url.query))
            try:
                numbers = {k: float(v) for k, v in query.items() if k in ("temperature", "wavelength", "precision", "cold")}
            except ValueError:
                return self.reply_json({"message": "the floors take numbers: temperature, wavelength, precision, cold"}, 400)
            return self.answer(lambda: ask("ledger", "floors", **numbers))
        if url.path == "/setup":
            return self.reply_json(*self.recipe_request(url))
        return super().do_GET()

    def do_POST(self) -> None:
        url = urllib.parse.urlparse(self.path)
        if url.path == "/setup/run":
            return self.reply_json(*self.recipe_request(url))
        handlers = {"/api/run": run_request, "/api/account": account_request, "/api/sweep": sweep_request,
                    "/api/translate": lambda b: {"system": ask("ledger", "translate", profile=profile_given(b.get("profile"), b.get("overrides")))["system"]}}
        if url.path in handlers:
            body = self.json_body()
            if body is None:
                return None
            return self.answer(lambda: handlers[url.path](body))
        self.send_error(404)

    def answer(self, compute) -> None:
        try:
            self.reply_json(compute(), 200)
        except (ValueError, KeyError) as error:
            self.reply_json({"message": str(error)}, 400)
        except EngineError as error:
            text = str(error)
            self.reply_json({"message": text}, 503 if "not built" in text else 422)

    def recipe_request(self, url) -> tuple[dict, int]:
        refusal = write_refusal(self)
        policy = {"writable": refusal is None, "refusal": refusal}
        try:
            if url.path == "/setup":
                return {**recipe_job().view(), **policy}, 200
            if refusal:
                return {"message": refusal, **policy}, 403
            query = dict(urllib.parse.parse_qsl(url.query))
            return {**recipe_job().start(None, again=query.get("again") == "1"), **policy}, 200
        except RuntimeError as error:
            return {"message": str(error)}, 409

    def reply_json(self, body, code: int) -> None:
        data = json.dumps(body, ensure_ascii=False, allow_nan=False, default=str).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def end_headers(self) -> None:
        self.send_header("Cache-Control", "no-cache")
        super().end_headers()

    def log_message(self, format: str, *args) -> None:
        if args and str(args[1]).startswith(("4", "5")):
            super().log_message(format, *args)


class Server(http.server.ThreadingHTTPServer):
    request_queue_size = 64
    daemon_threads = True


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Serve the Emerging Computing Workbench locally.")
    parser.add_argument("--host", default="127.0.0.1", help="the address to bind; 0.0.0.0 for every interface")
    parser.add_argument("--port", type=int, default=9270)
    parser.add_argument("--open", action="store_true", help="open the page in the default browser")
    parser.add_argument("--token", help="on a public address, the token that allows building the engines")
    args = parser.parse_args(argv)
    public = args.host not in ("127.0.0.1", "localhost", "::1")
    if public:
        WRITES.update(allowed=bool(args.token), token=args.token)
        LIMITS.update(bytes=200_000, seconds=30.0)
    server = Server((args.host, args.port), Handler)

    def tell_status() -> None:
        # judging every engine's staleness follows its includes, a minute for all of them: the page is served meanwhile
        s = status()
        if s["built"] < s["written"]:
            print(f"{s['built']} of {s['written']} engines are built. Build them from the page, or run:\n"
                  "  python applications/emerging-computing-workbench/engine.py build", file=sys.stderr, flush=True)

    threading.Thread(target=tell_status, daemon=True).start()
    url = f"http://127.0.0.1:{args.port}/"
    print(f"The Emerging Computing Workbench at {url if not public else f'{url} and on {args.host}'}  (Ctrl+C to stop)", flush=True)
    if args.open:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
