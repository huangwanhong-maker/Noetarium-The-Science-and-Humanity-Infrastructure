#pragma once
// Joules per novel semantic bit: the monograph's four architectures put into wall-plug accounts, the weight-streaming
// bound read per decode step, and the proposition on sparsity and in-memory weights.
//
// Model. Chapter 67 of the monograph (Huang 2026, "Emerging Computing for Climate Changes": Theorem "Anti-LLM-Illusion
// Thermodynamic Waste Theorem", Proposition "Hardware Sparsity, Chain-of-Thought Blowup, and In-Memory Crossover
// Bounds", Lemma "Rate-Distortion Ceiling and Landauer–Still Thermodynamic Floor") and its engine (EC12's
// anti_llm_illusion_energy; EC14's W12 column). There is no dynamics here: e = P/İ_sem, with every power and every
// throughput a declaration of the chapter:
//
//   symbolic grammar 15 W at 3·10⁴ bit/s;  human deliberation 20 W (the brain) at 40 bit/s;
//   LLM inference 400 W at 35 tok/s × 1.2 bit/tok;  the full pipeline PUE·[e_inf (1 + r_rag)(1 + r_retry) + e_train].
//
// Each architecture becomes a WallPlugAccount (computer/wallplug.hpp) per novel semantic bit, terms at the boundaries
// the chapter's figure covers and none elsewhere, so missing() lists what each claim leaves out:
//
//   - the LLM's inference energy is split into weight streaming (memory_io, the share f_wt = 0.70 the proposition
//     declares) and the rest (core);
//   - the full pipeline takes PUE 1.3 and (1 + r_rag)(1 + r_retry) = 10.5 (r_rag = 2.5, r_retry = 2.0, inside the
//     chapter's ranges [1.5, 4.0] and [1.5, 3.5]);
//   - training is consumables: the energy embodied in the checkpoint at its own facility's wall plug, 50 J per bit
//     (the chapter's "≈ 38 J/bit" inside the bracket, times the same PUE), so that the total is the engine's 180.
//
// Streaming: a decode step of a dense model streams its N weights once whatever the batch B, and each of the B
// tokens costs its own multiply–accumulates; with the chapter's 25 pJ per parameter (EC6) split into 24.5 pJ of
// transport and 0.5 pJ of INT8 MAC (the engine's own figure in EC5), the step is Affine{N·24.5 pJ, N·0.5 pJ}, and
// crossover() against human deliberation's 0.6 J per token (1.2 bit at 0.5 J/bit) gives the batch above which the
// chapter's "strict architectural lower bound" is below the human figure. The KV-cache term is left out (the
// chapter gives no L_ctx or d_kv), which lowers the step's energy: the bound computed is a floor of the bound.
//
// Limits. Nothing here measures a semantic bit; every ratio is a ratio of declarations, and a simulator cannot back
// the throughputs. What the module can test is arithmetic, boundaries and internal consistency. No noise.
//
// Checks: tests/check_semantic_energy.cpp.

#include <cmath>
#include <string>

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/runtime/backend.hpp>
#include <physis/statistical_mechanics/fluctuations.hpp>

namespace physical_computing::language {

class SemanticAudit {
 public:
  // The chapter's declarations.
  double sym_watts = 15, sym_rate = 3e4;
  double brain_watts = 20, human_rate = 40;
  double gpu_watts = 400, tokens_per_s = 35, bits_per_token = 1.2;
  double pue = 1.3, r_rag = 2.5, r_retry = 2.0, f_wt = 0.70, train_wallplug = 50.0;
  // Streaming (EC6's 25 pJ per parameter; EC5's 0.5 pJ per INT8 MAC).
  double parameters = 1e11, e_param = 25e-12, e_mac = 0.5e-12;

  double e_sym() const { return sym_watts / sym_rate; }
  double e_human() const { return brain_watts / human_rate; }
  double e_inference() const { return gpu_watts / (tokens_per_s * bits_per_token); }
  double multiplier() const { return (1 + r_rag) * (1 + r_retry); }

  static computer::BoundaryTerm term(std::string name, computer::Boundary b, double joules, std::string source) {
    return {std::move(name), b, joules, computer::Basis::declared, std::move(source)};
  }
  computer::WallPlugAccount symbolic() const {
    computer::WallPlugAccount a;
    a.add(term("CPU core", computer::Boundary::core, e_sym(), "ch. 67, Theorem part 3: 15 W at 3e4 bit/s"));
    return a;
  }
  // The brain alone, or the whole body at a declared intake (kcal per day) with the rest of it as life support.
  computer::WallPlugAccount human(double kcal_per_day = 0) const {
    computer::WallPlugAccount a;
    a.add(term("brain", computer::Boundary::core, e_human(), "ch. 67, Theorem part 3: 20 W at 40 bit/s"));
    if (kcal_per_day > 0) {
      const double body = kcal_per_day * 4184.0 / 86400.0;
      a.add(term("the rest of the body", computer::Boundary::drive, (body - brain_watts) / human_rate, "declared intake"));
    }
    return a;
  }
  computer::WallPlugAccount inference() const {
    computer::WallPlugAccount a;
    a.add(term("decode, not weights", computer::Boundary::core, (1 - f_wt) * e_inference(), "ch. 67: 400 W at 35 tok/s x 1.2 bit/tok; f_wt from the proposition"));
    a.add(term("weight streaming", computer::Boundary::memory_io, f_wt * e_inference(), "as above"));
    return a;
  }
  computer::WallPlugAccount pipeline() const {
    computer::WallPlugAccount a(pue);
    a.add(term("decode with retrieval and retries, not weights", computer::Boundary::core, (1 - f_wt) * e_inference() * multiplier(), "ch. 67, Theorem part 2"));
    a.add(term("weight streaming with retrieval and retries", computer::Boundary::memory_io, f_wt * e_inference() * multiplier(), "as above"));
    a.add(term("training embodied at its wall plug", computer::Boundary::consumables, train_wallplug, "ch. 67: 'about 38 J/bit' times PUE"));
    return a;
  }

  // A decode step of batch B: the weights once, the MACs per token. Per bit at batch B.
  computer::Affine step() const { return {parameters * (e_param - e_mac), parameters * e_mac}; }
  double streaming_per_bit(double batch) const { return step().at(batch) / (batch * bits_per_token); }

  // The proposition's identity, part 1: e = PUE (f_wt α/G + 1 − f_wt) e_inf (1 + r_rag) κ_CoT/(1 − q) + e_train, and its
  // floor as α/G → 0.
  static double sensitivity(double e_inf, double f_wt, double alpha_over_G, double rag, double q, double kcot, double pue, double e_train) {
    return pue * (f_wt * alpha_over_G + 1 - f_wt) * e_inf * (1 + rag) * kcot / (1 - q) + e_train;
  }
  // The Theorem's pipeline with weight transport divided by G: the most any memory technology can save.
  double pipeline_with_memory(double G) const {
    return pue * ((f_wt / G + 1 - f_wt) * e_inference() * multiplier()) + train_wallplug;
  }

  static double landauer(double temperature) { return physis::statistical_mechanics::landauer_bound(temperature); }

  runtime::TargetDescription describe() const {
    runtime::TargetDescription d;
    d.family = "language", d.substrate = "energy per declared semantic bit of four architectures (an audit; no material substrate)";
    d.accepts = {tasks::Kind::phenomenon};
    d.outputs = {{"energy per novel semantic bit", "J/bit"}, {"advantage ratio", "1"}};
    d.model = "e = P / I_sem, wall-plug accounts at the seven boundaries of ch. 5 (Huang 2026, ch. 67; engine EC12)";
    d.limits = {"every throughput is a declaration; no semantic bit is measured", "the KV-cache term is omitted (no L_ctx, d_kv given)"};
    return d;
  }
};

}  // namespace physical_computing::language
