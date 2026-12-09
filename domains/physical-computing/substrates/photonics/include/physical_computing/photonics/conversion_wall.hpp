// The conversion wall: what an optical matrix–vector product costs at the wall plug once its converters, laser and
// phase shifters are counted, where it can beat a digital multiply–accumulate, the shot-noise floor beneath it, and
// what passive optics before the converters saves (substrates/photonics/README.md, simulator 6; the monograph's
// ch. 33, Theorems ch33_adc_crossover and ch33_shot_noise_floor, and ch. 34, Theorem ch34_preadc_advantage and
// Proposition ch34_workload_criterion; suite EC5's pre-ADC ratio).
//
// An active N × N product (ch. 33). Each of the N input channels pays E_ch = E_DAC + E_MOD + E_TIA + E_ADC + E_laser
// per symbol (eq. ch33_channel_budget: 12 + 3 + 4 + 18 + 8 = 45 pJ, declared), the N² weights a holding and control
// energy E_mesh per MAC, so that per MAC
//     E_phot(N) = E_ch/N + E_mesh                                    (eq. ch33_phot_amort),
// below a digital E_CMOS exactly for N > N_crit = E_ch/(E_CMOS − E_mesh), and never when E_mesh ≥ E_CMOS. With loss
// γ = (ln 10/10) α per stage over a depth-N mesh, the laser must deliver E_det,0 to each detector through
// η_coup e^{−γN}, so (eq. ch33_lossy_Ephot)
//     E_lossy(N) = E_EOE/N + E_det,0 e^{γN}/(η_WPE η_coup N) + E_mesh,     E_EOE = E_ch − E_laser,
// strictly convex with its minimum where (γN − 1) e^{γN} = η_WPE η_coup E_EOE/E_det,0 (eq. ch33_Nopt); the advantage
// window is where E_lossy < E_CMOS, and it closes at a critical loss per stage. The monograph's table of the sweep
// (tab. ch33_adc_wall_sweep) adds the loss term to E_ch/N, so that the laser is counted twice; both are offered.
//
// Weights written once and reused R times (ch. 33 §ch33 weight reuse; ch. 34's R_w): a batch of R products costs
// N² E_prog + R (N E_ch + N² E_mesh) against R N² E_CMOS, an affine crossover (computer::crossover) at
// R* = E_prog/(E_CMOS − E_phot(N)).
//
// The shot-noise floor (Theorem ch33_shot_noise_floor): b effective bits at an output need (3/8) 2^{2b} coth(ħω/2kT)
// detected photons in balanced homodyne detection and (3/2) 2^{2b} in direct detection (physis::optics::detection),
// spread over the N MACs of the row.
//
// Passive pre-ADC compression (ch. 34): a digital frame pays N_samp E_ADC,full + M_CNN E_MAC + M_mem E_mem; the passive
// optics E_TIA,fr + K (E_ADC,low + C E_lin) (eqs. ch34_E_dig_frame, ch34_E_phot_frame), every figure declared (EC5's).
// The digital matched filter on the same samples (C N_samp MACs and as many weight fetches), which
// tests/check_diffractive.cpp shows classifies EC5's plumes, is offered as a second baseline.
//
// Accounts. Each energy is placed at a boundary of computer::WallPlugAccount: converters (DAC, ADC, TIA) at
// conversion; the modulator, the laser and the phase shifters at drive; the optical energy reaching the detectors at
// core; the CNN's or matched filter's arithmetic at core, their fetches at memory and I/O. What is not modelled
// (memory traffic of the active product, cooling of lasers) is left missing, never zero.
//
// Limits: every figure is declared (the monograph's, ch. 33–34) unless computed by a simulator of this family; one
// product at a time, no pipelining; loss uniform per stage; the pre-ADC comparison assumes equal accuracy, which is the
// caller's to show.
//
// Checks: tests/check_conversion_wall.cpp.
#pragma once

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#include <physis/optics/detection.hpp>

#include <physical_computing/computer/cost.hpp>
#include <physical_computing/computer/wallplug.hpp>

namespace physical_computing::photonics {

// J per input channel per symbol (ch. 33, eq. ch33_channel_budget), declared.
struct ChannelBudget {
  double dac = 12e-12, modulator = 3e-12, tia = 4e-12, adc = 18e-12, laser = 8e-12;
  double eoe() const { return dac + modulator + tia + adc; }
  double total() const { return eoe() + laser; }
};

// An N × N coherent product against a digital MAC (ch. 33's figures, declared).
struct ActiveMatrix {
  ChannelBudget channel;
  double mesh = 0.04e-12;               // J/MAC: phase shifters' holding and control, E_mesh
  double cmos = 1.5e-12;                // J/MAC: INT8 digital, E_CMOS
  double wall_plug_efficiency = 0.25;   // η_WPE of the laser
  double coupling = 0.5;                // η_coup, fibre to chip
  double detected = 0.25e-15;           // J per output channel per symbol at the detector, E_det,0
  double loss_db = 0.1;                 // dB per stage of the mesh
  double programming = 0;               // J per weight written, E_prog
};

inline double energy_per_mac(const ActiveMatrix& a, double n) { return a.channel.total() / n + a.mesh; }
inline double critical_width(const ActiveMatrix& a) {
  return a.mesh >= a.cmos ? std::numeric_limits<double>::infinity() : a.channel.total() / (a.cmos - a.mesh);
}
inline double loss_rate(const ActiveMatrix& a) { return std::log(10.0) / 10 * a.loss_db; }
// The theorem's lossy energy per MAC; laser_twice adds the loss term to E_ch/N as the monograph's table does.
inline double lossy_energy_per_mac(const ActiveMatrix& a, double n, bool laser_twice = false) {
  const double conv = (laser_twice ? a.channel.total() : a.channel.eoe()) / n;
  return conv + a.detected * std::exp(loss_rate(a) * n) / (a.wall_plug_efficiency * a.coupling * n) + a.mesh;
}
// The width of least lossy energy, from (γN − 1) e^{γN} = η_WPE η_coup E_EOE/E_det,0.
inline double optimal_width(const ActiveMatrix& a) {
  const double g = loss_rate(a);
  if (!(g > 0)) return std::numeric_limits<double>::infinity();
  const double rhs = a.wall_plug_efficiency * a.coupling * a.channel.eoe() / a.detected;
  double hi = 2;
  while ((hi - 1) * std::exp(hi) < rhs) hi *= 2;
  const auto f = [rhs](double x) { return (x - 1) * std::exp(x) - rhs; };
  // Bisection on the increasing function f over (1, hi].
  double lo = 1;
  for (int i = 0; i < 200; i++) {
    const double m = 0.5 * (lo + hi);
    (f(m) < 0 ? lo : hi) = m;
  }
  return 0.5 * (lo + hi) / g;
}
// The widths between which the lossy product beats the digital MAC: {N_min, N_max}, or NaNs when it never does.
inline std::pair<double, double> advantage_window(const ActiveMatrix& a, bool laser_twice = false) {
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double ns = optimal_width(a);
  if (!std::isfinite(ns)) return {critical_width(a), std::numeric_limits<double>::infinity()};
  const auto f = [&](double n) { return lossy_energy_per_mac(a, n, laser_twice) - a.cmos; };
  if (!(f(ns) < 0)) return {nan, nan};
  auto root = [&](double lo, double hi) {  // f changes sign on [lo, hi]
    const bool up = f(lo) < 0;
    for (int i = 0; i < 200; i++) {
      const double m = 0.5 * (lo + hi);
      ((f(m) < 0) == up ? lo : hi) = m;
    }
    return 0.5 * (lo + hi);
  };
  double lo = ns, hi = ns;
  while (f(lo) < 0 && lo > 1e-9) lo *= 0.5;
  while (f(hi) < 0) hi *= 2;
  return {root(lo, ns), root(ns, hi)};
}
// The loss per stage (dB) at which the least lossy energy equals the digital MAC: the window closes there.
inline double critical_loss_db(ActiveMatrix a) {
  auto gap = [&a](double db) {
    a.loss_db = db;
    const double n = optimal_width(a);
    return lossy_energy_per_mac(a, n) - a.cmos;
  };
  double lo = 1e-6, hi = 1;
  while (gap(hi) < 0) hi *= 2;
  for (int i = 0; i < 200; i++) {
    const double m = 0.5 * (lo + hi);
    (gap(m) < 0 ? lo : hi) = m;
  }
  return 0.5 * (lo + hi);
}

// The wall-plug account of one MAC of an N × N product (loss-negligible).
inline computer::WallPlugAccount active_account(const ActiveMatrix& a, double n) {
  using computer::Basis;
  using computer::Boundary;
  const std::string src = "the monograph's ch. 33 (eq. ch33_channel_budget, Theorem ch33_adc_crossover), declared";
  computer::WallPlugAccount w;
  w.add({"optical energy reaching the detectors", Boundary::core, a.detected / n, Basis::declared, src});
  w.add({"DAC and driver", Boundary::conversion, a.channel.dac / n, Basis::declared, src});
  w.add({"ADC", Boundary::conversion, a.channel.adc / n, Basis::declared, src});
  w.add({"TIA and clock", Boundary::conversion, a.channel.tia / n, Basis::declared, src});
  w.add({"modulator", Boundary::drive, a.channel.modulator / n, Basis::declared, src});
  w.add({"laser at the wall plug", Boundary::drive, a.channel.laser / n, Basis::declared, src});
  w.add({"phase shifters and control", Boundary::drive, a.mesh, Basis::declared, src});
  return w;
}

// A batch of R products after writing the N² weights once, against R digital products: the reuse at which it wins.
inline computer::Crossover reuse_crossover(const ActiveMatrix& a, double n) {
  const computer::Affine phot{n * n * a.programming, n * a.channel.total() + n * n * a.mesh};
  const computer::Affine digital{0, n * n * a.cmos};
  return computer::crossover(phot, digital);
}

// Detected photons, and optical energy, for b effective bits at one output (homodyne or direct).
inline double photons_for_bits(double bits, bool homodyne, double wavelength = 1.55e-6, double temperature = 300) {
  return homodyne ? physis::optics::photons_for_bits_homodyne(bits, wavelength, temperature) : physis::optics::photons_for_bits_direct(bits);
}
inline double detected_energy_for_bits(double bits, bool homodyne, double wavelength = 1.55e-6, double temperature = 300) {
  return photons_for_bits(bits, homodyne, wavelength, temperature) * physis::optics::photon_energy(wavelength);
}
// The effective bits a detected energy supports in homodyne detection.
inline double bits_at_detected_energy(double joules, double wavelength = 1.55e-6, double temperature = 300) {
  const double n = joules / physis::optics::photon_energy(wavelength);
  return physis::optics::effective_bits(physis::optics::homodyne_snr(n, wavelength, temperature));
}

// --- Passive compression before the converters (ch. 34; EC5's figures, declared) ---

struct PreAdcFrame {
  double samples = 65536;      // N_samp = 64 × 64 × 16
  double adc_full = 50e-12;    // J per sample, 12-bit
  double cnn_macs = 8.5e7;     // M_CNN
  double mac = 0.5e-12;        // J per MAC, INT8
  double fetches = 1.2e7;      // M_mem
  double fetch = 4e-12;        // J per fetch
  double detectors = 8;        // K_det
  double tia_frame = 1.2e-6;   // J per frame, all TIAs together (E_TIA,fr)
  double adc_low = 25e-12;     // J per sample, 10-bit
  double classes = 3;          // C
  double linear = 1e-12;       // J per MAC of the linear head
};

inline computer::WallPlugAccount digital_cnn_frame(const PreAdcFrame& f) {
  using computer::Basis;
  using computer::Boundary;
  const std::string src = "the monograph's ch. 34 (eq. ch34_E_dig_frame, EC5), declared";
  computer::WallPlugAccount w;
  w.add({"full-frame ADC", Boundary::conversion, f.samples * f.adc_full, Basis::declared, src});
  w.add({"CNN multiply–accumulates", Boundary::core, f.cnn_macs * f.mac, Basis::declared, src});
  w.add({"CNN weight and activation fetches", Boundary::memory_io, f.fetches * f.fetch, Basis::declared, src});
  return w;
}
// The digital matched filter on the same samples: C N_samp MACs, each weight fetched once a frame when fetch is true.
inline computer::WallPlugAccount digital_matched_frame(const PreAdcFrame& f, bool fetch) {
  using computer::Basis;
  using computer::Boundary;
  const std::string src = "EC5's declared figures applied to C N_samp MACs (tests/check_diffractive.cpp shows the matched filter suffices)";
  computer::WallPlugAccount w;
  w.add({"full-frame ADC", Boundary::conversion, f.samples * f.adc_full, Basis::declared, src});
  w.add({"matched-filter multiply–accumulates", Boundary::core, f.classes * f.samples * f.mac, Basis::declared, src});
  w.add({"template fetches", Boundary::memory_io, fetch ? f.classes * f.samples * f.fetch : 0.0, Basis::declared, src});
  return w;
}
inline computer::WallPlugAccount passive_frame(const PreAdcFrame& f) {
  using computer::Basis;
  using computer::Boundary;
  const std::string src = "the monograph's ch. 34 (eq. ch34_E_phot_frame, EC5), declared";
  computer::WallPlugAccount w;
  w.add({"TIA bias", Boundary::conversion, f.tia_frame, Basis::declared, src});
  w.add({"low-rate ADC", Boundary::conversion, f.detectors * f.adc_low, Basis::declared, src});
  w.add({"linear head", Boundary::core, f.detectors * f.classes * f.linear, Basis::declared, src});
  w.add({"passive optics (ambient light, no laser)", Boundary::drive, 0.0, Basis::declared, src});
  return w;
}
// ch. 34's compression identity (eq. ch34_gain_identity), in terms of ρ = N_samp/K.
inline double compression_identity(const PreAdcFrame& f) {
  const double rho = f.samples / f.detectors;
  return (rho * f.adc_full + (f.cnn_macs * f.mac + f.fetches * f.fetch) / f.detectors) / (f.tia_frame / f.detectors + f.adc_low + f.classes * f.linear);
}
// The passive regime's compression threshold as Proposition ch34_workload_criterion states it, ρ > E_TIA,fr/e, and as
// the frame's energies give it when the low-rate ADC and head are negligible, ρ > E_TIA,fr/(K e), e the digital energy
// per sample.
inline double stated_compression_threshold(const PreAdcFrame& f, double per_sample) { return f.tia_frame / per_sample; }
inline double frame_compression_threshold(const PreAdcFrame& f, double per_sample) { return f.tia_frame / (f.detectors * per_sample); }

}  // namespace physical_computing::photonics
