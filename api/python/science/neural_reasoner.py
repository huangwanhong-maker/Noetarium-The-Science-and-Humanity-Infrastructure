"""Local Neural Network & Small LLM Semantic Reasoners at the Python Edge (Step 4, ADR 0185).

Implements two concrete neural/LLM semantic reasoners running strictly OFFLINE on locally cached
HuggingFace weights (zero network downloads, zero extra disk), enforcing every Noetarium epistemic
safety invariant:

  1. `LocalEmbeddingLipschitzReasoner` (opt-in `metric_lipschitz` space):
     - Encodes legal provisions, doctrinal anchors `(positive, negative)`, and factual scenarios
       onto the unit sphere S^{d-1} using real cached neural transformer encoders
       (`sentence-transformers/all-MiniLM-L6-v2`, `thenlper/gte-small`, or `all-mpnet-base-v2`).
     - Computes exact cosine-margin diagnostic `f(z) = <w_pos - w_neg, z>` whose provable global
       Euclidean Lipschitz constant is `L = ||w_pos - w_neg||_2 <= 2` (by Cauchy-Schwarz).
     - Certifies formal threshold verdicts `f(z) > θ` or `f(z) < θ` under embedding/measurement
       perturbation radius `ε` via exact rational bounds AND real Lean 4 proofs invoking
       `Noetarium.Category.lipschitz_threshold_certificate` / `lipschitz_enclosure_certificate`.
     - Emits auditable 7-component InterpretationPackage records unconditionally clamped to Grade C.
     - Compares two independent neural encoders (`compare_neural_models`) via readout-preserving
       relation verification (separating readout preservation from subset coverage).

  2. `LocalSmallLLMReasoner` (Grade C proposal oracle, `science.models`-compatible provider):
     - Runs a real local small LLM from cache (`t5-small` by default, or `microsoft/Phi-3-mini-4k-instruct`)
       with deterministic greedy decoding (`do_sample=False`, `local_files_only=True`).
     - Proposes structured reading summaries, candidate syntax trees, and 4-valued `SupportStatus`
       partitions strictly clamped to Grade C.
     - Never silently repairs LLM output: catches omitted statutory disjuncts / dropped clauses,
       verifies SHA-256 request-bound provider submissions (`science.semantics.check_provider_submission`),
       and records an epistemic `ReasoningTrajectory` contrasting LLM consultation against formal doctrine.
"""

from __future__ import annotations

import hashlib
import json
import math
import os
import subprocess
import sys
from fractions import Fraction
from pathlib import Path
from typing import Any, Callable, Mapping, Sequence

from . import lean, semantics

DEFAULT_WSL_TORCH_PYTHON = "/home/usayui3939/anaconda3/bin/python"
DEFAULT_EMBEDDING_MODEL = "sentence-transformers/all-MiniLM-L6-v2"
DEFAULT_RIVAL_EMBEDDING_MODEL = "thenlper/gte-small"
DEFAULT_SMALL_LLM = "t5-small"


def _is_windows() -> bool:
    return sys.platform == "win32"


def _sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def _model_cache_dir_name(model_id: str) -> str:
    return "models--" + model_id.replace("/", "--")


def _torch_python_command() -> str:
    return os.environ.get("NOETARIUM_TORCH_PYTHON", DEFAULT_WSL_TORCH_PYTHON)


def _run_torch_worker(payload: dict[str, Any], *, timeout: int = 180) -> dict[str, Any]:
    """Execute a batched offline PyTorch/Transformers worker via WSL Anaconda (Windows) or local Python (POSIX).

    Using a single JSON-in / JSON-out worker process amortises CUDA + PyTorch startup across
    multiple neural encoders and small LLMs while enforcing `HF_HUB_OFFLINE=1` and `local_files_only=True`.
    """
    worker_py = r"""
import hashlib, json, os, sys
from pathlib import Path

os.environ["HF_HUB_OFFLINE"] = "1"
os.environ["TRANSFORMERS_OFFLINE"] = "1"
os.environ["TOKENIZERS_PARALLELISM"] = "false"

req = json.loads(sys.stdin.read())
win_user = req.get("win_user", "")
cache_roots = []
if win_user:
    cache_roots.append(Path(f"/mnt/c/Users/{win_user}/.cache/huggingface/hub"))
cache_roots.append(Path("/mnt/c/Users/Micro/.cache/huggingface/hub"))
cache_roots.append(Path.home() / ".cache/huggingface/hub")
env_cache = os.environ.get("HF_HOME")
if env_cache:
    cache_roots.append(Path(env_cache) / "hub")

def find_snapshot(model_id: str) -> Path | None:
    folder = "models--" + model_id.replace("/", "--")
    seen = set()
    for root in cache_roots:
        key = str(root)
        if key in seen or not root.exists():
            continue
        seen.add(key)
        snaps_dir = root / folder / "snapshots"
        if not snaps_dir.exists():
            continue
        for snap in sorted(snaps_dir.iterdir()):
            if not snap.is_dir():
                continue
            has_weights = any(
                f.name.endswith((".safetensors", ".bin"))
                for f in snap.iterdir()
                if f.is_file()
            )
            if has_weights:
                return snap
    return None

op = req.get("op")
if op == "discover":
    found = {}
    for mid in req.get("models", []):
        p = find_snapshot(mid)
        if p is not None:
            found[mid] = {"snapshot_dir": str(p), "snapshot_id": p.name}
    try:
        import torch, transformers
        cuda = bool(torch.cuda.is_available())
        gpu = torch.cuda.get_device_name(0) if cuda else "cpu"
        print(json.dumps({
            "ok": True,
            "torch_version": torch.__version__,
            "transformers_version": transformers.__version__,
            "cuda": cuda,
            "device": "cuda" if cuda else "cpu",
            "gpu_name": gpu,
            "models": found,
        }))
    except Exception as e:
        print(json.dumps({"ok": False, "error": str(e), "models": found}))
    sys.exit(0)

import torch
from transformers import AutoModel, AutoModelForCausalLM, AutoModelForSeq2SeqLM, AutoTokenizer

device = "cuda" if torch.cuda.is_available() else "cpu"
results = []

for task in req.get("tasks", []):
    kind = task["kind"]
    model_id = task["model_id"]
    snap = find_snapshot(model_id)
    if snap is None:
        results.append({"ok": False, "model_id": model_id, "error": f"cached weights not found for {model_id}"})
        continue

    if kind == "embed":
        texts = list(task["texts"])
        tok = AutoTokenizer.from_pretrained(str(snap), local_files_only=True)
        mdl = AutoModel.from_pretrained(str(snap), local_files_only=True).to(device).eval()
        with torch.no_grad():
            enc = tok(texts, return_tensors="pt", padding=True, truncation=True, max_length=256).to(device)
            out = mdl(**enc)
            mask = enc["attention_mask"].unsqueeze(-1).float()
            pooled = (out.last_hidden_state * mask).sum(dim=1) / mask.sum(dim=1).clamp(min=1e-9)
            normed = torch.nn.functional.normalize(pooled, p=2, dim=-1)
            vecs = normed.detach().cpu().tolist()
        del mdl
        if device == "cuda":
            torch.cuda.empty_cache()
        results.append({
            "ok": True,
            "kind": "embed",
            "model_id": model_id,
            "snapshot_id": snap.name,
            "device": device,
            "dim": len(vecs[0]) if vecs else 0,
            "embeddings": vecs,
        })
    elif kind == "generate":
        prompts = list(task["prompts"])
        max_new_tokens = int(task.get("max_new_tokens", 64))
        tok = AutoTokenizer.from_pretrained(str(snap), local_files_only=True)
        # Detect seq2seq vs causal LM from config.json
        cfg_text = (snap / "config.json").read_text(encoding="utf-8")
        cfg = json.loads(cfg_text)
        archs = " ".join(cfg.get("architectures", []))
        is_seq2seq = any(k in archs for k in ("ConditionalGeneration", "Seq2Seq", "T5", "Bart", "Marian"))
        if is_seq2seq:
            mdl = AutoModelForSeq2SeqLM.from_pretrained(str(snap), local_files_only=True).to(device).eval()
        else:
            mdl = AutoModelForCausalLM.from_pretrained(
                str(snap),
                local_files_only=True,
                torch_dtype=torch.float16 if device == "cuda" else torch.float32,
            ).to(device).eval()
        outputs = []
        with torch.no_grad():
            for prompt in prompts:
                inp = tok(prompt, return_tensors="pt", truncation=True, max_length=512).to(device)
                gen = mdl.generate(**inp, max_new_tokens=max_new_tokens, do_sample=False)
                if not is_seq2seq:
                    gen = gen[:, inp["input_ids"].shape[1]:]
                txt = tok.decode(gen[0], skip_special_tokens=True).strip()
                outputs.append(txt)
        del mdl
        if device == "cuda":
            torch.cuda.empty_cache()
        results.append({
            "ok": True,
            "kind": "generate",
            "model_id": model_id,
            "snapshot_id": snap.name,
            "device": device,
            "architecture": "seq2seq" if is_seq2seq else "causal_lm",
            "outputs": outputs,
        })
    else:
        results.append({"ok": False, "model_id": model_id, "error": f"unknown task kind {kind}"})

print(json.dumps({"ok": True, "device": device, "results": results}))
"""
    payload_copy = dict(payload)
    if _is_windows():
        payload_copy.setdefault("win_user", os.environ.get("USERNAME", "Micro"))
        py_bin = _torch_python_command()
        import base64

        worker_b64 = base64.b64encode(worker_py.encode("utf-8")).decode("ascii")
        req_b64 = base64.b64encode(json.dumps(payload_copy, ensure_ascii=False).encode("utf-8")).decode("ascii")
        bash_script = (
            "set -euo pipefail\n"
            f'PY="{py_bin}"\n'
            'if [ ! -x "$PY" ]; then PY="$(command -v python3)"; fi\n'
            f'echo "{req_b64}" | base64 -d | "$PY" -c \'import base64, sys; exec(base64.b64decode("{worker_b64}").decode("utf-8"))\'\n'
        )
        proc = subprocess.run(
            ["wsl", "--exec", "bash", "-s"],
            input=bash_script.encode("utf-8"),
            capture_output=True,
            timeout=timeout,
            check=False,
        )
        stdout = proc.stdout.decode("utf-8", errors="replace").strip()
        stderr = proc.stderr.decode("utf-8", errors="replace").strip()
    else:
        proc = subprocess.run(
            [sys.executable, "-c", worker_py],
            input=json.dumps(payload_copy, ensure_ascii=False).encode("utf-8"),
            capture_output=True,
            timeout=timeout,
            check=False,
        )
        stdout = proc.stdout.decode("utf-8", errors="replace").strip()
        stderr = proc.stderr.decode("utf-8", errors="replace").strip()

    if proc.returncode != 0:
        raise RuntimeError(f"local torch worker failed (exit {proc.returncode}): {stderr or stdout}")
    lines = [ln for ln in stdout.splitlines() if ln.strip().startswith("{")]
    if not lines:
        raise RuntimeError(f"local torch worker emitted no JSON payload: {stdout!r} | {stderr!r}")
    return json.loads(lines[-1])


def discover_local_models(
    candidates: Sequence[str] = (
        DEFAULT_EMBEDDING_MODEL,
        DEFAULT_RIVAL_EMBEDDING_MODEL,
        "sentence-transformers/all-mpnet-base-v2",
        DEFAULT_SMALL_LLM,
        "microsoft/Phi-3-mini-4k-instruct",
    ),
) -> dict[str, Any]:
    """Probe the local offline PyTorch + HuggingFace cache without downloading anything."""
    return _run_torch_worker({"op": "discover", "models": list(candidates)}, timeout=60)


def _dot(u: Sequence[float], v: Sequence[float]) -> float:
    return sum(a * b for a, b in zip(u, v))


def _norm2(u: Sequence[float]) -> float:
    return math.sqrt(sum(a * a for a in u))


def _normalize(u: Sequence[float]) -> list[float]:
    n = _norm2(u)
    return [a / n for a in u] if n > 0.0 else [0.0 for _ in u]


def _mean_unit_vector(vectors: Sequence[Sequence[float]]) -> list[float]:
    dim = len(vectors[0])
    acc = [0.0] * dim
    for v in vectors:
        for i, x in enumerate(v):
            acc[i] += x
    return _normalize([x / len(vectors) for x in acc])


def _rational_str(x: float, *, denom: int = 10000, round_up: bool = False) -> str:
    scaled = math.ceil(x * denom) if round_up else math.floor(x * denom)
    frac = Fraction(scaled, denom)
    return f"({frac.numerator} / {frac.denominator} : ℝ)"


def certify_lipschitz_in_lean(
    *,
    L: float,
    eps: float,
    a: float,
    b: float,
    threshold: float,
    theorem_name: str = "neural_lipschitz_cert",
) -> dict[str, Any]:
    """Emit and type-check a real Lean 4 kernel certificate for a neural Lipschitz threshold enclosure.

    Uses exact rational upper/lower bounds (`L_up`, `eps_up`, `a_low`, `b_high`) so floating-point
    rounding is ALWAYS conservative and Lean 4's kernel proves the exact real inequality via
    `Noetarium.Category.lipschitz_threshold_certificate` / `lipschitz_enclosure_certificate` + `norm_num`.
    """
    L_up = math.ceil(L * 10000) / 10000.0
    eps_up = math.ceil(eps * 10000) / 10000.0
    a_low = math.floor(a * 10000) / 10000.0
    b_high = math.ceil(b * 10000) / 10000.0
    th_rat = Fraction(round(threshold * 10000), 10000)

    L_expr = _rational_str(L_up, round_up=True)
    eps_expr = _rational_str(eps_up, round_up=True)
    a_expr = _rational_str(a_low, round_up=False)
    b_expr = _rational_str(b_high, round_up=True)
    th_expr = f"({th_rat.numerator} / {th_rat.denominator} : ℝ)"

    if a_low - L_up * eps_up > float(th_rat):
        direction = "above_threshold"
        lean_src = f"""import Noetarium.Category.AlgebraicSpaces

namespace Noetarium.NeuralCert

theorem {theorem_name} {{Z : Type*}} [PseudoMetricSpace Z]
    {{f : Z → ℝ}} (hLip : LipschitzWith ⟨{L_expr}, by norm_num⟩ f)
    {{z zHat : Z}} (hDist : dist z zHat ≤ {eps_expr})
    (hLow : {a_expr} ≤ f zHat) (hHigh : f zHat ≤ {b_expr}) :
    {th_expr} < f z := by
  exact Noetarium.Category.lipschitz_threshold_certificate hLip hDist hLow hHigh
    (by change {th_expr} < {a_expr} - {L_expr} * {eps_expr}; norm_num)

#print axioms {theorem_name}

end Noetarium.NeuralCert
"""
    elif b_high + L_up * eps_up < float(th_rat):
        direction = "below_threshold"
        lean_src = f"""import Noetarium.Category.AlgebraicSpaces

namespace Noetarium.NeuralCert

theorem {theorem_name} {{Z : Type*}} [PseudoMetricSpace Z]
    {{f : Z → ℝ}} (hLip : LipschitzWith ⟨{L_expr}, by norm_num⟩ f)
    {{z zHat : Z}} (hDist : dist z zHat ≤ {eps_expr})
    (hLow : {a_expr} ≤ f zHat) (hHigh : f zHat ≤ {b_expr}) :
    f z < {th_expr} := by
  have ⟨_, hU⟩ := Noetarium.Category.lipschitz_enclosure_certificate hLip hDist hLow hHigh
  change f z ≤ {b_expr} + {L_expr} * {eps_expr} at hU
  have hCmp : {b_expr} + {L_expr} * {eps_expr} < {th_expr} := by norm_num
  linarith

#print axioms {theorem_name}

end Noetarium.NeuralCert
"""
    else:
        return {
            "direction": "straddling_undecided",
            "certified": False,
            "lean": None,
            "enclosure": [a_low - L_up * eps_up, b_high + L_up * eps_up],
            "threshold": float(th_rat),
        }

    cert = lean.check_source(lean_src, filename=f"{theorem_name}.lean")
    return {
        "direction": direction,
        "certified": bool(cert["ok"]),
        "enclosure": [a_low - L_up * eps_up, b_high + L_up * eps_up],
        "threshold": float(th_rat),
        "lean_source": lean_src,
        "lean": cert,
    }


def _build_lipschitz_case_report(
    *,
    model_id: str,
    snapshot_id: str,
    device: str,
    pos_vecs: Sequence[Sequence[float]],
    neg_vecs: Sequence[Sequence[float]],
    cases: Sequence[Mapping[str, str]],
    case_vecs: Sequence[Sequence[float]],
    positive_label: str,
    negative_label: str,
    eps: float,
    threshold: float,
    rounding_pad: float = 1e-4,
) -> dict[str, Any]:
    w_pos = _mean_unit_vector(pos_vecs)
    w_neg = _mean_unit_vector(neg_vecs)
    diff = [p - n for p, n in zip(w_pos, w_neg)]
    # Exact Euclidean Lipschitz constant of f(z) = <w_pos - w_neg, z> by Cauchy-Schwarz:
    L_exact = _norm2(diff)
    L_safe = L_exact + 1e-5

    case_results = []
    for case, z in zip(cases, case_vecs):
        score = _dot(diff, z)
        a = score - rounding_pad
        b = score + rounding_pad
        low = a - L_safe * eps
        high = b + L_safe * eps
        if low > threshold:
            status = "holds"
            proposed = positive_label
        elif high <= threshold:
            status = "fails"
            proposed = negative_label
        else:
            status = "undecided"
            proposed = "straddling_undecided"
        case_results.append(
            {
                "case_id": case["id"],
                "text": case["text"],
                "score": round(score, 6),
                "a": round(a, 6),
                "b": round(b, 6),
                "lipschitz_L": round(L_safe, 6),
                "eps": eps,
                "threshold": threshold,
                "enclosure": [round(low, 6), round(high, 6)],
                "verdict_status": status,
                "proposed_label": proposed,
                "grade": "C",  # Unconditional epistemic clamp
            }
        )

    package = {
        "package_id": f"neural_embed_{model_id.split('/')[-1]}",
        "space_id": f"metric_sphere_{len(w_pos)}d",
        "candidate_reading": f"cosine_margin({positive_label} vs {negative_label})",
        "provenance": {
            "interpreter_id": model_id,
            "kind": "neural_llm",
            "model_version": snapshot_id,
            "device": device,
            "grade": "C",
        },
        "assumptions": [
            {
                "id": "asm_anchor_projection",
                "kind": "empirical",
                "statement": f"Diagnostic f(z)=<w_pos-w_neg, z> is {L_safe:.5f}-Lipschitz on unit sphere S^{len(w_pos)-1}.",
            }
        ],
        "cases": case_results,
    }
    package["package_digest_sha256"] = semantics.canonical_sha256(package)
    return {
        "runtime_mode": "real_local_weights",
        "model_id": model_id,
        "snapshot_id": snapshot_id,
        "device": device,
        "embedding_dim": len(w_pos),
        "lipschitz_L": round(L_safe, 6),
        "eps": eps,
        "threshold": threshold,
        "cases": case_results,
        "package": package,
    }


def run_batched_neural_and_llm_suite(
    *,
    positive_anchors: Sequence[str],
    negative_anchors: Sequence[str],
    cases: Sequence[Mapping[str, str]],
    llm_prompts: Sequence[Mapping[str, Any]],
    positive_label: str = "full_island",
    negative_label: str = "rock_121_3",
    embedding_models: Sequence[str] = (DEFAULT_EMBEDDING_MODEL, DEFAULT_RIVAL_EMBEDDING_MODEL),
    llm_model: str = DEFAULT_SMALL_LLM,
    eps: float = 0.02,
    threshold: float = 0.0,
) -> dict[str, Any]:
    """Run multiple local neural encoders AND a local small LLM in a single GPU worker pass."""
    all_texts = list(positive_anchors) + list(negative_anchors) + [c["text"] for c in cases]
    n_pos = len(positive_anchors)
    n_neg = len(negative_anchors)

    tasks: list[dict[str, Any]] = [
        {"kind": "embed", "model_id": mid, "texts": all_texts} for mid in embedding_models
    ]
    if llm_prompts:
        tasks.append(
            {
                "kind": "generate",
                "model_id": llm_model,
                "prompts": [p["prompt"] for p in llm_prompts],
                "max_new_tokens": 64,
            }
        )

    raw = _run_torch_worker({"op": "batch", "tasks": tasks}, timeout=180)
    embed_reports: dict[str, dict[str, Any]] = {}
    llm_report: dict[str, Any] = {}

    for res in raw["results"]:
        if not res.get("ok"):
            raise RuntimeError(f"local neural/LLM task failed: {res}")
        if res["kind"] == "embed":
            vecs = res["embeddings"]
            embed_reports[res["model_id"]] = _build_lipschitz_case_report(
                model_id=res["model_id"],
                snapshot_id=res["snapshot_id"],
                device=res["device"],
                pos_vecs=vecs[:n_pos],
                neg_vecs=vecs[n_pos : n_pos + n_neg],
                cases=cases,
                case_vecs=vecs[n_pos + n_neg :],
                positive_label=positive_label,
                negative_label=negative_label,
                eps=eps,
                threshold=threshold,
            )
        elif res["kind"] == "generate":
            items = []
            for spec, gen_text in zip(llm_prompts, res["outputs"]):
                required_terms = list(spec.get("required_terms", []))
                lower = gen_text.lower()
                omitted = [t for t in required_terms if t.lower() not in lower]
                items.append(
                    {
                        "id": spec["id"],
                        "prompt": spec["prompt"],
                        "raw_output": gen_text,  # Preserved verbatim — NEVER silently repaired!
                        "required_terms": required_terms,
                        "omitted_terms": omitted,
                        "anti_silent_repair_clean": len(omitted) == 0,
                        "grade": "C",
                    }
                )
            llm_report = {
                "runtime_mode": "real_local_weights",
                "model_id": res["model_id"],
                "snapshot_id": res["snapshot_id"],
                "device": res["device"],
                "architecture": res["architecture"],
                "grade": "C",
                "outputs": items,
            }

    return {
        "device": raw["device"],
        "embedding_models": embed_reports,
        "small_llm": llm_report,
    }


def compare_neural_model_readouts(
    left_report: Mapping[str, Any],
    right_report: Mapping[str, Any],
) -> dict[str, Any]:
    """Compare discrete readouts of two independent neural models on the same cases.

    Mirrors `kategoria::spaces::verify_readout_preserving_relation` (separating readout
    preservation from subset coverage so agreements and disagreements are explicit witnesses).
    """
    left_map = {c["case_id"]: c["proposed_label"] for c in left_report["cases"]}
    right_map = {c["case_id"]: c["proposed_label"] for c in right_report["cases"]}
    shared_ids = sorted(set(left_map) & set(right_map))
    agreements = []
    disagreements = []
    for cid in shared_ids:
        if left_map[cid] == right_map[cid]:
            agreements.append({"case_id": cid, "label": left_map[cid]})
        else:
            disagreements.append(
                {
                    "case_id": cid,
                    "left_model": left_report["model_id"],
                    "left_label": left_map[cid],
                    "right_model": right_report["model_id"],
                    "right_label": right_map[cid],
                }
            )
    preserves_readout = len(disagreements) == 0
    covers_all = set(left_map) == set(right_map)
    return {
        "left_model": left_report["model_id"],
        "right_model": right_report["model_id"],
        "preserves_readout": preserves_readout,
        "covers_all_cases": covers_all,
        "agreements": agreements,
        "disagreements": disagreements,
        "status": "holds" if (preserves_readout and covers_all) else "fails",
    }


class LocalEmbeddingLipschitzReasoner:
    """Metric/Lipschitz semantic reasoner powered by a real locally cached transformer encoder."""

    def __init__(self, model_id: str = DEFAULT_EMBEDDING_MODEL, *, eps: float = 0.02, threshold: float = 0.0):
        self.model_id = model_id
        self.eps = eps
        self.threshold = threshold

    def evaluate_cases(
        self,
        *,
        positive_anchors: Sequence[str],
        negative_anchors: Sequence[str],
        cases: Sequence[Mapping[str, str]],
        positive_label: str = "full_island",
        negative_label: str = "rock_121_3",
        verify_lean_case_id: str | None = None,
    ) -> dict[str, Any]:
        suite = run_batched_neural_and_llm_suite(
            positive_anchors=positive_anchors,
            negative_anchors=negative_anchors,
            cases=cases,
            llm_prompts=[],
            positive_label=positive_label,
            negative_label=negative_label,
            embedding_models=[self.model_id],
            eps=self.eps,
            threshold=self.threshold,
        )
        rep = suite["embedding_models"][self.model_id]
        if verify_lean_case_id is not None:
            target = next((c for c in rep["cases"] if c["case_id"] == verify_lean_case_id), None)
            if target is not None:
                rep["lean_certificate"] = certify_lipschitz_in_lean(
                    L=target["lipschitz_L"],
                    eps=target["eps"],
                    a=target["a"],
                    b=target["b"],
                    threshold=target["threshold"],
                    theorem_name=f"cert_{verify_lean_case_id}",
                )
        return rep


class LocalSmallLLMReasoner:
    """Offline local small LLM proposal oracle (Grade C) with `science.models`-compatible provider interface."""

    id = "local_small_llm"
    name = "Local Small LLM (HuggingFace offline)"

    def __init__(self, model_id: str = DEFAULT_SMALL_LLM, *, max_new_tokens: int = 64):
        self.model_id = model_id
        self.max_new_tokens = max_new_tokens

    def unavailable(self) -> str | None:
        try:
            info = discover_local_models([self.model_id])
        except Exception as err:
            return str(err)
        if not info.get("ok"):
            return str(info.get("error", "torch worker unavailable"))
        if self.model_id not in info.get("models", {}):
            return f"local cached weights for {self.model_id} not found"
        return None

    def answer(
        self,
        system: str,
        prompt: str,
        schema: dict[str, Any],
        *,
        cached: str | None = None,
    ) -> tuple[dict[str, Any], str]:
        """`science.models`-compatible provider method returning Grade C structured JSON proposal."""
        combined = "\n".join(part for part in (system, cached or "", prompt) if part).strip()
        raw = _run_torch_worker(
            {
                "op": "batch",
                "tasks": [
                    {
                        "kind": "generate",
                        "model_id": self.model_id,
                        "prompts": [combined],
                        "max_new_tokens": self.max_new_tokens,
                    }
                ],
            },
            timeout=120,
        )
        res = raw["results"][0]
        if not res.get("ok"):
            raise RuntimeError(str(res.get("error", "generation failed")))
        text = res["outputs"][0]
        data = {
            "raw_proposal": text,
            "grade": "C",
            "schema_title": schema.get("title", "proposal") if isinstance(schema, dict) else "proposal",
            "snapshot_id": res["snapshot_id"],
            "device": res["device"],
        }
        return data, f"{self.model_id}@{res['snapshot_id'][:10]}"

    def propose_and_audit_partition(
        self,
        *,
        package_snapshot: Mapping[str, Any],
        reading: str,
        case_id: str,
        support: Sequence[str],
        question: str,
        true_means: str,
        prompt: str,
        required_terms: Sequence[str],
        local_judge: Callable[[str], bool],
        precomputed_llm_output: Mapping[str, Any] | None = None,
    ) -> dict[str, Any]:
        """Generate a Grade C local small LLM proposal, bind it via SHA-256 request, and audit without silent repair."""
        req_env = semantics.make_provider_request(
            package_snapshot,
            reading=reading,
            case_id=case_id,
            support=support,
            question=question,
            true_means=true_means,
            source_reference=f"local_llm:{self.model_id}",
        )
        if precomputed_llm_output is not None:
            raw_text = str(precomputed_llm_output["raw_output"])
            omitted = list(precomputed_llm_output["omitted_terms"])
            snapshot_id = str(precomputed_llm_output.get("snapshot_id", "cached"))
        else:
            out, ver = self.answer("", prompt, {"title": "reading_proposal"})
            raw_text = out["raw_proposal"]
            snapshot_id = out["snapshot_id"]
            lower = raw_text.lower()
            omitted = [t for t in required_terms if t.lower() not in lower]

        # If the small LLM silently dropped a statutory clause/disjunct, DO NOT silently repair it:
        # emit an explicit `needs_review` referral so human deliberation sees the exact omission!
        if omitted:
            submission: dict[str, Any] = {
                "kind": "needs_review",
                "provider": f"{self.model_id}@{snapshot_id[:10]}",
                "request_sha256": req_env["request_sha256"],
                "reason": f"LLM proposal omitted statutory term(s): {', '.join(omitted)} (raw: {raw_text!r})",
            }
        else:
            part = semantics.evaluate_support_partition(support, local_judge)
            submission = {
                "kind": "answer",
                "provider": f"{self.model_id}@{snapshot_id[:10]}",
                "request_sha256": req_env["request_sha256"],
                "status": part["status"],
                "false_witnesses": part["false_witnesses"],
                "true_witnesses": part["true_witnesses"],
            }

        audit = semantics.check_provider_submission(req_env, submission, local_judge)
        return {
            "request_envelope": req_env,
            "raw_llm_output": raw_text,
            "omitted_terms": omitted,
            "submission": submission,
            "provider_audit": audit,
            "grade": "C",
            "trajectory": {
                "actor": f"local_small_llm:{self.model_id}",
                "consulted_terms": [t for t in required_terms if t not in omitted],
                "omitted_terms": omitted,
                "disposition": audit["disposition"],
            },
        }
