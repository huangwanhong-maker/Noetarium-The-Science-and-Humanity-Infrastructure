"""The completion's authenticated bench on a temporary community and the original local data."""

import json
from pathlib import Path
from unittest.mock import patch
from urllib.parse import quote

import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))  # the study's scripts
import studypath  # noqa: E402,F401
sys.path.insert(0, str(studypath.APP / "tests"))  # the node case the framework's checks share
from nodecase import ROOT, Case
from koinonia import book_bench, completion, tools


def check(name, holds, detail=""):
    print(json.dumps({"kind": "assert", "name": "koinonia book bench: " + name, "ok": bool(holds),
                      "detail": "" if holds else str(detail)[:500]}), flush=True)


if not (book_bench.SOCIETY.is_file() and (book_bench.SHELF / "series").is_dir()):
    print(json.dumps({"kind": "skip", "name": "the original society or the book's WDI shelf is unavailable"}))
    raise SystemExit

k = Case(None, constitution=completion.constitution())
host = k.node.hosted("completion")
test = k.call
base = "/c/completion/"
fixture = ROOT / "docs/reports/2026-11-26-koinonia-book/completion/results"

def public_catalogue():
    return test("GET", base + "holdings/bench")[1].get("tools", [])


check("another community on the preset has its own bench", not public_catalogue())
deposit = k.local("completion", "keeper", "deposit", {"holding": "the society's sealed record", "within": "record of the run",
                                                     "kind": "record", "digest": book_bench.SOCIETY_SHA})
listing = public_catalogue()
check("the original founding reference discloses descriptions and digests of seven built-in and three admitted tools",
      deposit["admitted"] and len(listing) == 10 and sum("admission" in t for t in listing) == 3
      and all(len(t["digest"]) == 64 and "code" not in t for t in listing), listing)

def shelf(**args):
    return test("GET", base + "holdings/shelf", query={"content": "1", **args})[1]["content"]


page = shelf()
next_page = shelf(offset=str(page["next offset"]))
search = shelf(search="poverty")
single = shelf(series="SI.POV.DDAY")
check("the public shelf can be browsed, searched and read for an exact original series under its access norm",
      page["matches"] == 1498 and len(page["indicators"]) == 20 and page["indicators"] != next_page["indicators"]
      and 0 < search["matches"] < page["matches"] and single["matches"] == 1
      and single["indicators"][0]["series sha256"] == "8ca9d3b1409067424f078d70f0d339ed0bb73b87e780bece93ca481dddcd0a47"
      and single["indicators"][0]["organisation"] and single["indicators"][0]["note"])


def writer(identity):
    _, issued, _, _ = k.issue(k.principal_a, k.home_a, "author/" + identity, "fixture", slice={"bench runs": 11})
    token = issued["credential"]
    assert test("POST", base + "present", {"passport": issued["passport"]}, token)[0] == 201
    assert test("POST", base + "acts", {"kind": "apply", "fields": {"id": "app-" + identity, "position": "writer"}}, token)[0] == 201
    return token


token, other = writer("codex"), writer("gem")
from koinonia.dispatch.client import gateway_path

lookups = ({"search": "rural electricity"}, {"offset": "20"}, {"series": "SI.POV.DDAY"})
for lookup in lookups:
    key, value = next(iter(lookup.items()))
    _, route = gateway_path("GET", base + "holdings/shelf?content=1&" + key + "=" + value.replace(" ", "+"))
    status, admitted, _, _ = test("POST", base + "holdings/shelf/consult", {"purpose": "writing", **lookup}, token)
    check("the agent transport and the admitted shelf consultation both support " + key, route.startswith(base + "holdings/shelf?")
          and status == 201 and admitted.get("content") == shelf(**lookup))
request = {"item": "s-1", "into": "sections", "params": {"series": "SI.POV.DDAY"}}
before = len(host.record)
anonymous = test("POST", base + "tools/coverage/run", request)[0]
denied = test("POST", base + "tools/coverage/run", request, other)
check("an anonymous call and a provider outside the bench's access norm compute nothing and draw no capacity",
      anonymous == 401 and denied[0] == 403 and "result" not in denied[1] and len(host.record) == before,
      (anonymous, denied[:2], len(host.record) - before))
denied = test("POST", base + "tools/coverage/run", {**request, "into": "adopted"}, token)
check("a writer who cannot deposit the result receives a refusal before either use", denied[0] == 403 and len(host.record) == before)

# One recorded analysis per tool, retaining its original analyst's parameters.
cases = {"levels": "c02-1", "trend": "c02-1", "spread": "c02-1", "breaks": "c02-1", "links": "c02-4",
         "coverage": "c03-3", "convergence": "c03-6", "required-pace-comparison": "c04-2",
         "compound-annual-growth-rate-over-a-chose": "c08-4", "fixed-panel-national-poverty-comparison": "c08-5"}
for name, section in cases.items():
    former = next(r for r in json.loads((fixture / (section + ".json")).read_bytes()).values() if r["tool"] == name)
    st, out, _, _ = test("POST", base + "tools/" + name + "/run", {**request, "params": former["params"]}, token)
    actual = out.get("result", {})
    kept = host.payloads.get(out.get("digest"))
    check(name + " reproduces the original facts and input digests and seals the result with its inputs",
          st == 201 and actual.get("facts") == former["facts"] and actual.get("inputs") == former["inputs"] and
          tools.digest_of(kept) == out["digest"] and kept["inputs"]["WDI archive"] == book_bench.ARCHIVE_SHA
          and all(kept["inputs"][i["code"]] == i["sha256"] for i in former["inputs"])
          and [a["kind"] for a in host.record[-3:]] == ["use", "use", "deposit"], (st, out.get("refused"), name))
    if st == 201 and name == "coverage":
        route = base + "holdings/" + quote(out["holding"]) + "/consult"
        read = test("POST", route, {"purpose": "writing"}, token)
        refused = test("POST", route, {"purpose": "writing"}, other)
        check("the named result can be consulted and verified under the destination's transmission rule",
              read[0] == 201 and read[1].get("content") == kept and read[1].get("source sha256") == out["digest"]
              and refused[0] == 403 and "content" not in refused[1], (read[0], refused[0]))
        replay = test("POST", base + "tools/coverage/run", {**request, "params": former["params"]}, token)
        check("an independent rerun has its own deposit and the same scientific result digest",
              replay[0] == 201 and replay[1]["digest"] == out["digest"] and replay[1]["holding"] != out["holding"], replay[0])

st, spent, _, _ = test("POST", base + "tools/coverage/run", request, token)
check("the next use at the mandate's slice limit returns the fold's refusal and no facts",
      st == 403 and "slice" in spent["refused"] and "result" not in spent, (st, spent.get("refused")))
with patch.object(book_bench, "series_index", return_value={"SI.POV.DDAY.bulk.json": "0" * 64}):
    result, digests = book_bench.execute(book_bench.instruments(host)["coverage"], request["params"])
check("a result with a changed source series is withheld", "differs" in result.get("refused", "") and not digests)
