// Checks of the energy-per-semantic-bit audit (semantic_energy.hpp).
//
// - The engine's four figures follow from the chapter's declarations: 5e−4, 0.5 and 9.5238 J/bit, and the pipeline's
//   wall-plug account totals 180 J/bit with PUE 1.3, a multiplier 10.5 and training at 50 J/bit; the ratios are 360 and
//   3.6e5 (inference only 19.05 and 19 048, which the chapter rounds through 9.52 to 19.04 and 19 040).
// - The accounts: the symbolic and human figures cover one boundary of seven, inference two, the pipeline three; the
//   pipeline's core share is 0.217.
// - The advantage of human deliberation over the pipeline is 360 on mismatched boundaries; with the whole body (2000
//   kcal a day) it is 74; the cheapest CMOS program on the same workload, by the chapter's own figures, is the symbolic
//   grammar, against which human deliberation plus a symbolic audit has R ≈ 0.001: EC14's 360x for S13 over CMOS rests
//   on the choice of baseline.
// - Over the chapter's own ranges of r_rag and r_retry the pipeline is 127–329 J/bit, the ratio to humans 255–657.
// - The weight-streaming bound, 2.083 J/bit at batch 1, holds per decode step: crossover() puts the batch above which
//   it is below human deliberation at 4.45 tokens.
// - The proposition: its floor's arithmetic (26.28) is right; its part 3 (memristors at 6.43 J/bit) lies below its
//   part 1 floor; removing all weight transport saves at most a factor 2.27 on its parameters and 2.02 on the
//   Theorem's, never 28.
// - Landauer's floor at 300 K is 2.87e−21 J/bit, 17 orders below the cheapest figure: the lemma's floor plays no part.

#include <physical_computing/language/semantic_energy.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <cstdio>

using namespace physical_computing::language;
namespace pc = physical_computing::computer;

int main() {
  calx::verification::Suite s;
  const SemanticAudit A;
  const auto sym = A.symbolic(), hum = A.human(), inf = A.inference(), full = A.pipeline();

  // 1. The engine's figures from the declarations.
  s.check("figures: symbolic 15 W / 3e4 bit/s = 0.0005 J/bit", sym.total() - 0.0005, 1e-15);
  s.check("figures: human 20 W / 40 bit/s = 0.50 J/bit", hum.total() - 0.5, 1e-15);
  s.check("figures: inference 400 W / (35 tok/s x 1.2 bit/tok) = 9.5238 J/bit (the engine's 9.52)", inf.total() - 400.0 / 42.0, 1e-12);
  s.check("figures: the pipeline's account totals the engine's 180 J/bit", full.total() - 180.0, 1e-12);
  const double r_hum = pc::advantage(hum, full, 1.0 / 40, 1).ratio, r_sym = pc::advantage(sym, full, 1.0 / 3e4, 1).ratio;
  s.check("figures: ratios 360 and 360 000", std::max(std::fabs(r_hum - 360), std::fabs(r_sym - 3.6e5) / 1e3), 1e-9);
  const double i_hum = inf.total() / hum.total(), i_sym = inf.total() / sym.total();
  std::printf("      inference-only ratios %.3f and %.0f (chapter: 19.04, 19 040 through 9.52); Gamma_pipe %.3f (chapter 18.91)\n", i_hum, i_sym,
              full.total() / inf.total());

  // 2. Boundaries.
  s.require("accounts: symbolic and human cover 1 boundary of 7, inference 2, the pipeline 3 (with PUE)",
            sym.missing().size() == 6 && hum.missing().size() == 6 && inf.missing().size() == 5 && full.missing().size() == 4);
  s.check("accounts: the pipeline's core share is PUE x 30 / 180", full.core_share() - 1.3 * 30.0 / 180.0, 1e-12);
  s.require("accounts: weight streaming dominates the pipeline", full.dominant() == pc::Boundary::memory_io);
  std::printf("      core shares: pipeline %.4f, inference %.2f; pipeline's missing boundaries:", full.core_share(), inf.core_share());
  for (auto b : full.missing()) std::printf(" %s;", std::string(pc::name(b)).c_str());
  std::printf("\n");

  // 3. The advantage on matched boundaries and against the matched baseline.
  {
    const auto body = A.human(2000);
    const double r_body = pc::advantage(body, full, 1.0 / 40, 1).ratio;
    s.check("advantage: with the whole body at 2000 kcal/day (96.85 W) human deliberation is 2.421 J/bit, 74.3x the pipeline",
            std::max(std::fabs(body.total() - 96.8519 / 40), std::fabs(r_body - 180 / (96.8519 / 40)) ), 1e-4);
    pc::WallPlugAccount s13;
    s13.add(SemanticAudit::term("brain", pc::Boundary::core, A.e_human(), "ch. 67"));
    s13.add(SemanticAudit::term("symbolic audit", pc::Boundary::control, A.e_sym(), "ch. 67"));
    const auto against_cmos = pc::advantage(s13, sym, 1.0 / 40, 1);
    s.check("advantage: S13 (deliberation plus symbolic audit) against the cheapest CMOS program on W12 has R = 0.0005/0.5005", against_cmos.ratio - 0.0005 / 0.5005, 1e-15);
    s.require("advantage: so S13 is superior to the LLM pipeline and not to matched CMOS", pc::advantage(s13, full, 1.0 / 40, 1).superior() && !against_cmos.superior());
    std::printf("      human with body %.3f J/bit, ratio %.1f; S13 against symbolic CMOS R = %.2e\n", body.total(), r_body, against_cmos.ratio);
  }

  // 4. The pipeline over the chapter's ranges.
  {
    SemanticAudit lo = A, hi = A;
    lo.r_rag = 1.5, lo.r_retry = 1.5, hi.r_rag = 4.0, hi.r_retry = 3.5;
    const double el = lo.pipeline().total(), eh = hi.pipeline().total();
    s.check("ranges: r_rag in [1.5, 4.0], r_retry in [1.5, 3.5] give 1.3 x 9.5238 x {6.25, 22.5} + 50 J/bit",
            std::max(std::fabs(el - (1.3 * 400.0 / 42 * 6.25 + 50)), std::fabs(eh - (1.3 * 400.0 / 42 * 22.5 + 50))), 1e-12);
    std::printf("      pipeline %.1f to %.1f J/bit; ratio to humans %.0f to %.0f\n", el, eh, el / 0.5, eh / 0.5);
  }

  // 5. The weight-streaming bound, per decode step.
  {
    s.check("streaming: N e_HBM / b_sem at batch 1 = 1e11 x 25 pJ / 1.2 = 2.0833 J/bit (the chapter's bound, KV omitted)", A.streaming_per_bit(1) - 2.5 / 1.2, 1e-12);
    const auto c = pc::crossover(A.step(), pc::Affine{0, 1.2 * A.e_human()});
    s.require("streaming: the step (setup 2.45 J, 0.05 J a token) against 0.6 J a token crosses beyond 2.45/0.55 = 4.45 tokens",
              c.kind == pc::CrossoverKind::beyond && std::fabs(c.threshold - 2.45 / 0.55) < 1e-9);
    s.require("streaming: at batch 5 the bound is below human deliberation's 0.5 J/bit; at batch 4 above", A.streaming_per_bit(5) < 0.5 && A.streaming_per_bit(4) > 0.5);
    std::printf("      streaming per bit: B=1 %.4f, B=4 %.4f, B=5 %.4f, B=64 %.4f J/bit; crossover at %.4f tokens\n", A.streaming_per_bit(1), A.streaming_per_bit(4),
                A.streaming_per_bit(5), A.streaming_per_bit(64), c.threshold);
  }

  // 6. The proposition on sparsity and in-memory weights.
  {
    const double floor = SemanticAudit::sensitivity(9.52, 0.70, 0.0, 2.0, 0.25, 1, 1.25, 12.0);
    s.check("proposition: its floor 1.25 x 0.30 x 9.52 x 3 x 4/3 + 12 = 26.28 J/bit", floor - 26.28, 1e-9);
    const double memristor = SemanticAudit::sensitivity(9.52, 0.70, 1 / 138.89, 2.0, 0.25, 1, 1.25, 12.0), base = SemanticAudit::sensitivity(9.52, 0.70, 1.0, 2.0, 0.25, 1, 1.25, 12.0);
    s.require("proposition: part 3's 180/28 = 6.43 J/bit lies below part 1's floor; with G = 138.89 part 1 gives 26.52", 180.0 / 28 < floor && memristor >= floor);
    const double best_theorem = 180.0 / A.pipeline_with_memory(1e300);
    s.require("proposition: removing all weight transport saves at most 2.27x (its parameters) and 2.02x (the Theorem's), never 28x",
              base / floor < 2.3 && best_theorem < 2.1 && 1 / (1 - A.f_wt) < 28);
    std::printf("      floor %.2f, memristor %.2f, baseline %.2f J/bit (most saved %.2fx); Theorem's pipeline with no weight transport %.2f J/bit (%.2fx)\n", floor,
                memristor, base, base / floor, A.pipeline_with_memory(1e300), best_theorem);
  }

  // 7. Landauer's floor.
  {
    const double kT = SemanticAudit::landauer(300);
    s.check("Landauer: k_B T ln 2 at 300 K = 2.871e−21 J (relative)", kT / (1.380649e-23 * 300 * std::log(2.0)) - 1, 1e-15);
    s.require("Landauer: the floor is over 1e17 below every architecture's figure", sym.total() / kT > 1e17);
    std::printf("      Landauer %.4e J/bit; symbolic / floor %.2e, human %.2e, pipeline %.2e\n", kT, sym.total() / kT, hum.total() / kT, full.total() / kT);
  }

  s.require("describe: an audit with no material substrate", A.describe().family == "language" && !A.describe().limits.empty());
  return s.done();
}
