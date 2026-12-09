// Checks of the wave gates in the excitable BZ channel (wave_gates.hpp).
//
// - The collision gate's truth tables over the four inputs: the right detector gives A ∧ ¬B = (0, 1, 0, 0), the left
//   ¬A ∧ B = (0, 0, 1, 0), and their disjunction A ⊕ B = (0, 1, 1, 0) (exact Boolean values).
// - Its margins: every detector reading 1 saw a whole pulse (its peak within 1% of the amplitude of a free pulse
//   measured at x = 20 of a separate channel 23 long, 3 from its far wall as the detectors are), every one reading 0 stayed below 0.05 (u at rest is about 0.004).
// - Annihilation: when both inputs fire, no excitation is left anywhere at the end (largest departure from rest
//   below 0.01); nor when one fires (the pulse dies at the far no-flux end).
// - Mirror symmetry: with both inputs the field stays symmetric under x ↦ L − x to rounding (1e−9), as the
//   discretised equations are.
// - Light: for φ = 0.3 > 1/4 the fast subsystem has no excited branch, so a stretch of that light 3 long blocks a
//   pulse, while a gap of 0.2 (two sites) is crossed by diffusion.
// - The gap is a threshold: over widths 0.2, 0.5, 1, 2 and 3, once a width blocks every wider one blocks, and the
//   critical width found by bisection lies between the last crossed and the first blocked of them.

#include <physical_computing/chemical/wave_gates.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace physical_computing;

int main() {
  calx::verification::Suite s;
  const auto medium = chemical::excitable_medium();
  const chemical::CollisionGate gate(medium);

  int right[4], left[4], exor[4];
  double high = 1e300, low = 0, final_one = 0, final_both = 0, asymmetry = 0;
  for (int k = 0; k < 4; k++) {
    const bool a = k & 1, b = k & 2;
    const auto out = gate(a, b);
    // input order (A, B): (0,0), (1,0), (0,1), (1,1)
    right[k] = out.right, left[k] = out.left, exor[k] = out.xor_();
    for (const auto& [on, peak] : {std::pair{out.right, out.right_peak}, std::pair{out.left, out.left_peak}})
      on ? high = std::min(high, peak) : low = std::max(low, peak);
    if (k == 1) final_one = out.final_excitation;
    if (k == 3) final_both = out.final_excitation, asymmetry = out.asymmetry;
  }
  auto row = [](const int* v) { return std::to_string(v[0]) + std::to_string(v[1]) + std::to_string(v[2]) + std::to_string(v[3]); };
  s.require("collision gate: A∧¬B = 0100, ¬A∧B = 0010, A⊕B = 0110", row(right) == "0100" && row(left) == "0010" && row(exor) == "0110",
            row(right) + " " + row(left) + " " + row(exor) + ", pulse speed " + std::to_string(gate.speed()));
  double amplitude = 0;
  {
    chemical::ExcitableChannel free(medium, 23, 0.1);  // the probe 3 from the far wall, as the gate's detectors are
    free.excite(0, 1);
    std::vector<chemical::ExcitableChannel::Probe> p{{20.0}};
    free.run(4, p);
    amplitude = p[0].peak;
  }
  s.require("collision gate: every one a whole pulse (within 1%), every zero below 0.05", std::fabs(high / amplitude - 1) < 0.01 && low < 0.05,
            "lowest one " + std::to_string(high) + " against a free pulse's " + std::to_string(amplitude) + ", highest zero " + std::to_string(low));
  s.require("annihilation: nothing excited after the collision, nor after one pulse meets the wall", final_both < 0.01 && final_one < 0.01,
            std::to_string(final_both) + " " + std::to_string(final_one));
  s.check("collision gate: the field stays mirror symmetric with both inputs", asymmetry, 1e-9);

  {
    const double widths[] = {0.2, 0.5, 1.0, 2.0, 3.0};
    bool blocked = false, monotone = true;
    double last_crossed = 0, first_blocked = 0;
    std::string pattern;
    for (double w : widths) {
      const bool c = chemical::crosses_gap(medium, w, 0.3);
      pattern += c ? "1" : "0";
      if (c && blocked) monotone = false;
      if (c) last_crossed = w;
      if (!c && !blocked) first_blocked = w, blocked = true;
    }
    s.require("light: φ = 0.3 over 3 units blocks the pulse; a gap of 0.2 is crossed", pattern.front() == '1' && pattern.back() == '0');
    const double wc = blocked && last_crossed > 0 ? chemical::critical_gap(medium, 0.3, last_crossed, first_blocked) : -1;
    s.require("gap: a threshold in width, the bisected width inside the bracket", monotone && blocked && wc > last_crossed && wc < first_blocked,
              "crossed " + pattern + ", critical width " + std::to_string(wc));
  }
  return s.done();
}
