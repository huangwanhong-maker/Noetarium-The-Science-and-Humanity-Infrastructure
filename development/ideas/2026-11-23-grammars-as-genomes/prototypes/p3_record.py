"""P3. Stochastic grammars induced from a real record: the commit histories of this repository and of its submodules,
each commit read as the set of kinds of act it performed (a decision recorded, a decision indexed, a day of release
notes begun, code changed, tests changed, a foundation's pointer moved, ...). Only paths, their status (added or
modified) and dates are read; no content.

Three grammars are induced from the first 80% of each repository's commits and judged on the rest:
  replay       Commit -> one of the commits seen, with their frequencies (the record replayed; its language is the record)
  independent  Commit -> each kind of act present or absent independently (one rule per kind; over-general)
  kinds        Commit -> Kind_j (j = 1..k); Kind_j -> each act present or absent with its own probability; k chosen by
               a two-part code (description length of the grammar plus that of the record given it), fitted by EM
The repository's own discipline (CLAUDE.md, sections 6.3 and 6.4) gives what holds:
  H1 a decision record added is indexed in development/decisions/README.md;
  H2 a day of release notes added is indexed in development/release-notes/README.md;
  H3 a commit that changes code, tests, tools, data, the build or a foundation's pointer carries release notes
     (applied from the repository's first release note on).
Generativity is estimated by sampling: Gen = E[new * holds * own], new = the word is absent from the training
record, holds = H1-H3, own = P_G(x) / (P_G(x) + P_U(x)) against the uniform law on sets of acts.

    python p3_record.py            writes results/p3.json
Standard library only; reads git through subprocess.
"""
from __future__ import annotations

import json
import math
import random
import re
import subprocess
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
OUT = Path(__file__).resolve().parent / "results"
OUT.mkdir(exist_ok=True)
CODE = {"K", "T", "F", "A", "P", "V", "Da", "To", "B"}


def repositories():
    out = [ROOT]
    for line in (ROOT / ".gitmodules").read_text(encoding="utf-8").splitlines():
        m = re.match(r"\s*path\s*=\s*(.+)", line)
        if m and (ROOT / m.group(1).strip() / ".git").exists():
            out.append(ROOT / m.group(1).strip())
    return out


def act(status: str, path: str, gitlinks: set[str]) -> str:
    added = status.startswith("A")
    if path in gitlinks:
        return "F"
    if re.match(r"development/decisions/\d{4}-", path):
        return "D+" if added else "D"
    if path == "development/decisions/README.md":
        return "Dx"
    if re.match(r"development/release-notes/\d{4}-\d{2}-\d{2}", path):
        return "R+" if added else "R"
    if path == "development/release-notes/README.md":
        return "Rx"
    if path.startswith("development/ideas/"):
        return "I"
    if path.startswith("development/tools/"):
        return "To"
    if path == "CLAUDE.md":
        return "C"
    if path == "README.md":
        return "Rm"
    if path in ("CONTRIBUTORS.txt", "LICENSE", "LICENSE.txt", "LICENCE"):
        return "L"
    if path.endswith("CMakeLists.txt") or path.endswith(".cmake"):
        return "B"
    parts = path.split("/")
    if "tests" in parts or re.search(r"(^|/)test[_-]|_test\.|\.test\.|check_", path):
        return "T"
    if "theory" in parts or path.startswith("docs/theory"):
        return "Th"
    top = parts[0]
    if top == "applications":
        return "A"
    if top == "api":
        return "P"
    if top == "visualization":
        return "V"
    if top == "data":
        return "Da"
    if top == "research":
        return "Re"
    if top == "docs":
        return "Do"
    if parts[-1] in ("README.md", "module.json"):
        return "Mr"
    if re.search(r"\.(hpp|cpp|h|c|js|mjs|py|ts)$", path):
        return "K"
    return "O"


def record(repo: Path):
    gitlinks = set()
    if (repo / ".gitmodules").exists():
        gitlinks = {m.strip() for m in re.findall(r"path\s*=\s*(.+)", (repo / ".gitmodules").read_text(encoding="utf-8"))}
    text = subprocess.run(["git", "-C", str(repo), "log", "--reverse", "--no-merges", "--format=@@%h %ad", "--date=short",
                           "--name-status", "--no-renames"], capture_output=True, text=True, encoding="utf-8").stdout
    commits = []
    for block in text.split("@@")[1:]:
        lines = [l for l in block.splitlines() if l.strip()]
        sha, date = lines[0].split()
        acts = set()
        for l in lines[1:]:
            status, _, path = l.partition("\t")
            acts.add(act(status, path.strip(), gitlinks))
        if acts:
            commits.append({"sha": sha, "date": date, "acts": sorted(acts)})
    return commits


def holds(word: frozenset, notes_era: bool = True) -> bool:
    if "D+" in word and "Dx" not in word:
        return False
    if "R+" in word and "Rx" not in word:
        return False
    if notes_era and word & CODE and not ({"R", "R+"} & word):
        return False
    return True


# ------------------------------------------------------------------------------------------------- the grammars
class Replay:
    def __init__(self, words):
        c = Counter(words)
        self.n, self.p = len(words), {w: k / len(words) for w, k in c.items()}

    def prob(self, w):
        return self.p.get(w, 0.0)

    def sample(self, rng):
        r, acc = rng.random(), 0.0
        for w, p in self.p.items():
            acc += p
            if r <= acc:
                return w
        return w

    def params(self):
        return len(self.p) - 1

    def rule_bits(self, alphabet):
        """The right-hand side of every rule is a set of acts, written in one bit per kind of act."""
        return len(self.p) * len(alphabet)


class Kinds:
    """A mixture of k products of Bernoulli rules: Commit -> Kind_j; Kind_j -> a? b? c? ...; k = 1 is 'independent'."""

    def __init__(self, words, alphabet, k, rng, restarts=8, iters=200):
        self.alphabet, self.k = alphabet, k
        X = [[1 if a in w else 0 for a in alphabet] for w in words]
        best = None
        for _ in range(restarts):
            pi = [1.0 / k] * k
            th = [[min(0.95, max(0.05, rng.random())) for _ in alphabet] for _ in range(k)]
            ll_old = -1e300
            for _ in range(iters):
                resp, ll = [], 0.0
                for x in X:
                    logs = [math.log(pi[j]) + sum(math.log(th[j][i] if xi else 1 - th[j][i]) for i, xi in enumerate(x)) for j in range(k)]
                    m = max(logs)
                    s = sum(math.exp(l - m) for l in logs)
                    ll += m + math.log(s)
                    resp.append([math.exp(l - m) / s for l in logs])
                nj = [sum(r[j] for r in resp) for j in range(k)]
                pi = [(n + 1e-9) / (len(X) + k * 1e-9) for n in nj]
                th = [[(sum(r[j] * x[i] for r, x in zip(resp, X)) + 0.5) / (nj[j] + 1.0) for i in range(len(alphabet))] for j in range(k)]
                if ll - ll_old < 1e-7:
                    break
                ll_old = ll
            if best is None or ll > best[0]:
                best = (ll, pi, th)
        self.ll, self.pi, self.th = best

    def prob(self, w):
        return sum(self.pi[j] * math.prod(self.th[j][i] if a in w else 1 - self.th[j][i] for i, a in enumerate(self.alphabet)) for j in range(self.k))

    def sample(self, rng):
        r, acc, j = rng.random(), 0.0, 0
        for j, p in enumerate(self.pi):
            acc += p
            if r <= acc:
                break
        return frozenset(a for i, a in enumerate(self.alphabet) if rng.random() < self.th[j][i])

    def params(self):
        return (self.k - 1) + self.k * len(self.alphabet)

    def rule_bits(self, alphabet):
        return 0                                              # the rules' shapes are fixed by the alphabet


def bits_record(g, words):
    return -sum(math.log2(max(g.prob(w), 1e-300)) for w in words)


def two_part(g, words, alphabet):
    """Description length in bits: the rules' right-hand sides, half log2 n per probability, and the record given the
    grammar."""
    return g.rule_bits(alphabet) + 0.5 * g.params() * math.log2(len(words)) + bits_record(g, words)


def generativity(g, train_words: set, alphabet, rng, samples=20000):
    u = 2.0 ** -len(alphabet)
    n_new = n_holds = n_both = 0
    gen = own_sum = 0.0
    for _ in range(samples):
        w = g.sample(rng)
        p = g.prob(w)
        own = p / (p + u)
        new, ok = w not in train_words, holds(w)
        n_new += new
        n_holds += ok
        n_both += new and ok
        own_sum += own
        gen += new * ok * own
    return {"new": round(n_new / samples, 4), "holds": round(n_holds / samples, 4), "new_and_holds": round(n_both / samples, 4),
            "own_mean": round(own_sum / samples, 4), "generativity": round(gen / samples, 4)}


if __name__ == "__main__":
    rng = random.Random(23)
    repos = repositories()
    train, test, per_repo = [], [], {}
    for repo in repos:
        commits = record(repo)
        first_notes = next((i for i, c in enumerate(commits) if {"R", "R+"} & set(c["acts"])), len(commits))
        era = commits[first_notes:]
        cut = int(0.8 * len(era))
        train += [frozenset(c["acts"]) for c in era[:cut]]
        test += [frozenset(c["acts"]) for c in era[cut:]]
        name = repo.name if repo != ROOT else "root"
        per_repo[name] = {"commits": len(commits), "in_the_era_of_release_notes": len(era),
                          "holds_share": round(sum(holds(frozenset(c["acts"])) for c in era) / max(1, len(era)), 4)}
    alphabet = sorted(set().union(*train, *test))
    train_set = set(train)
    replay = Replay(train)
    candidates = {}
    for k in range(1, 9):
        g = Kinds(train, alphabet, k, rng)
        candidates[k] = {"grammar": g, "two_part_bits": two_part(g, train, alphabet)}
    k_best = min(candidates, key=lambda k: candidates[k]["two_part_bits"])
    indep, kinds = candidates[1]["grammar"], candidates[k_best]["grammar"]
    grammars = {"replay": replay, "independent": indep, "kinds": kinds}
    result = {
        "repositories": per_repo,
        "commits_train": len(train), "commits_test": len(test), "alphabet": alphabet,
        "distinct_words_train": len(train_set),
        "test_words_unseen_in_train": round(sum(w not in train_set for w in test) / len(test), 4),
        "record_holds_share_train": round(sum(holds(w) for w in train) / len(train), 4),
        "record_holds_share_test": round(sum(holds(w) for w in test) / len(test), 4),
        "two_part_bits_by_k": {k: round(v["two_part_bits"], 1) for k, v in candidates.items()},
        "k_chosen": k_best,
        "grammars": {},
    }
    for name, g in grammars.items():
        covered = sum(g.prob(w) > 0 for w in test) / len(test)
        result["grammars"][name] = {
            "parameters": g.params(),
            "two_part_bits_train": round(two_part(g, train, alphabet), 1),
            "test_coverage": round(covered, 4),
            "test_bits_per_commit": None if covered < 1 else round(bits_record(g, test) / len(test), 3),
            **generativity(g, train_set, alphabet, random.Random(5)),
        }
    result["kinds"] = sorted(
        ({"weight": round(kinds.pi[j], 3),
          "acts_likely": [a for i, a in enumerate(alphabet) if kinds.th[j][i] >= 0.5],
          "acts_possible": [a for i, a in enumerate(alphabet) if 0.2 <= kinds.th[j][i] < 0.5],
          "theta": [round(x, 4) for x in kinds.th[j]]} for j in range(kinds.k)),
        key=lambda d: -d["weight"])
    (OUT / "p3.json").write_text(json.dumps(result, indent=1), encoding="utf-8")
    print(json.dumps({k: v for k, v in result.items() if k != "kinds"}, indent=1))
    print(json.dumps(result["kinds"], indent=1))
