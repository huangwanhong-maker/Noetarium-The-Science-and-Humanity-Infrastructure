// Checks of the conversion wall (conversion_wall.hpp): ch. 33's crossover width and its table, the lossy window and
// its optimum, the heater's holding energy measured by the mesh simulator, weight reuse as an affine crossover, the
// shot-noise floor against the detected energy ch. 33 assumes, and EC5's pre-ADC ratio with its accounts, a matched-
// filter baseline and ch. 34's passive criterion.
#include <cmath>
#include <cstdio>
#include <vector>

#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <physis/optics/unitary_meshes.hpp>

#include <physical_computing/photonics/conversion_wall.hpp>
#include <physical_computing/photonics/mesh.hpp>

namespace ph = physical_computing::photonics;
namespace pc = physical_computing::computer;
namespace po = physis::optics;

int main() {
  calx::verification::Suite s;
  const ph::ActiveMatrix a;

  // --- ch. 33's crossover ---
  {
    const double nc = ph::critical_width(a);
    std::printf("E_ch = %.1f pJ, N_crit = %.6f, E_phot(30) = %.4f, E_phot(31) = %.4f, E_phot(1000) = %.4f pJ/MAC, ceiling %.1f\n", a.channel.total() * 1e12, nc,
                ph::energy_per_mac(a, 30) * 1e12, ph::energy_per_mac(a, 31) * 1e12, ph::energy_per_mac(a, 1000) * 1e12, a.cmos / a.mesh);
    s.check("N_crit = 45/(1.50 − 0.04) = 30.8219 (eq. ch33_Ncrit_num)", std::fabs(nc - 30.8219178), 1e-6);
    s.require("the product beats the digital MAC at N = 31 and not at N = 30", ph::energy_per_mac(a, 31) < a.cmos && ph::energy_per_mac(a, 30) > a.cmos);
    // The table's ideal column.
    const double widths[] = {4, 16, 31, 64, 128, 256, 512, 1024};
    const double table[] = {11.290, 2.853, 1.492, 0.743, 0.392, 0.216, 0.128, 0.084};
    double worst = 0;
    for (int i = 0; i < 8; i++) worst = std::max(worst, std::fabs(ph::energy_per_mac(a, widths[i]) * 1e12 - table[i]));
    s.check("the table's ideal column (tab. ch33_adc_wall_sweep), to its rounding", worst, 6e-4);
    // The lossy columns: the theorem's formula against the table, which counts the laser twice.
    ph::ActiveMatrix a25 = a;
    a25.loss_db = 0.25;
    std::printf("lossy, α = 0.25 dB, N = 256: theorem %.3f, laser counted twice %.3f, table 19.840 pJ/MAC; α = 0.10 dB, N = 512: theorem %.3f, twice %.3f, "
                "table 0.643\n",
                ph::lossy_energy_per_mac(a25, 256) * 1e12, ph::lossy_energy_per_mac(a25, 256, true) * 1e12, ph::lossy_energy_per_mac(a, 512) * 1e12,
                ph::lossy_energy_per_mac(a, 512, true) * 1e12);
    s.require("the table's lossy entries are reproduced only with the laser counted twice (E_ch/N plus the loss term)",
              std::fabs(ph::lossy_energy_per_mac(a25, 256, true) * 1e12 - 19.840) < 1e-3 && std::fabs(ph::lossy_energy_per_mac(a, 512, true) * 1e12 - 0.643) < 1e-3 &&
                  std::fabs(ph::lossy_energy_per_mac(a25, 256) * 1e12 - 19.840) > 0.01 && std::fabs(ph::lossy_energy_per_mac(a, 512) * 1e12 - 0.643) > 0.01);
    // The theorem's formula without loss is E_EOE/N + E_mesh (the laser's 8 pJ gone), so its window opens at E_EOE/(E_CMOS − E_mesh).
    std::printf("the theorem's lossy formula opens its window at E_EOE/(E_CMOS − E_mesh) = %.2f, not part 1's %.2f\n", a.channel.eoe() / (a.cmos - a.mesh),
                ph::critical_width(a));
  }

  // --- The lossy window ---
  {
    double worst = 0;
    for (double db : {0.05, 0.1, 0.25, 0.5}) {
      ph::ActiveMatrix b = a;
      b.loss_db = db;
      const double ns = ph::optimal_width(b);
      // The minimum of the convex E_lossy by golden-section search, independent of the optimality condition.
      double lo = 1, hi = 20 * ns;
      for (int i = 0; i < 300; i++) {
        const double m1 = lo + (hi - lo) * 0.381966, m2 = lo + (hi - lo) * 0.618034;
        (ph::lossy_energy_per_mac(b, m1) < ph::lossy_energy_per_mac(b, m2) ? hi : lo) = (ph::lossy_energy_per_mac(b, m1) < ph::lossy_energy_per_mac(b, m2) ? m2 : m1);
      }
      worst = std::max(worst, std::fabs(0.5 * (lo + hi) - ns) / ns);
      const auto w = ph::advantage_window(b);
      std::printf("α = %.2f dB/stage: N* = %.1f (E = %.4f pJ/MAC), window (%.1f, %.1f)\n", db, ns, ph::lossy_energy_per_mac(b, ns) * 1e12, w.first, w.second);
    }
    s.check("N* from (γN − 1)e^{γN} = η η E_EOE/E_det,0 is the minimum of E_lossy (eq. ch33_Nopt)", worst, 1e-6);
    const double crit = ph::critical_loss_db(a);
    std::printf("the window closes at α = %.3f dB per stage\n", crit);
    // At the 8-bit homodyne floor in place of E_det,0 = 0.25 fJ.
    ph::ActiveMatrix f8 = a, f8b = a;
    f8.detected = ph::detected_energy_for_bits(8, true);
    f8b.detected = f8.detected, f8b.loss_db = 0.25;
    const auto w8 = ph::advantage_window(f8), w8b = ph::advantage_window(f8b);
    std::printf("with E_det,0 at the 8-bit homodyne floor (%.3f fJ): window (%.1f, %.1f) at 0.10 dB, (%.1f, %.1f) at 0.25 dB; closes at %.3f dB\n",
                f8.detected * 1e15, w8.first, w8.second, w8b.first, w8b.second, ph::critical_loss_db(f8));
    s.require("the window narrows when the detector receives what 8 bits need", w8.second < ph::advantage_window(a).second);
  }

  // --- The heaters' holding energy, measured on the mesh simulator ---
  {
    calx::random::Stream z(71, 0xc0a1, 1, 0);
    const ph::MeshDevice dev;  // P_π = 10 mW, 10 GHz
    std::printf("holding energy per MAC of the mesh simulator (P_π = %.0f mW, %.0f GHz):\n", dev.p_pi * 1e3, dev.symbol_rate * 1e-9);
    double e16 = 0;
    for (std::size_t n : {8, 16, 32}) {
      const auto u = po::haar_unitary(n, z);
      po::ComplexMatrix g(n, n);
      for (auto& v : g.a) v = po::Complex(z.normal(), z.normal());
      const ph::InterferometerMesh mu(u, dev), mg(g, dev);
      const double eu = mu.holding_energy_per_product() / double(n * n), eg = mg.holding_energy_per_product() / double(n * n);
      ph::ActiveMatrix b = a;
      b.mesh = eg;
      std::printf("  N = %2zu: unitary %.3f pJ/MAC, general %.3f pJ/MAC; with the general's, N_crit = %.1f (ch. 33 assumes 0.04)\n", n, eu * 1e12, eg * 1e12,
                  ph::critical_width(b));
      if (n == 16) e16 = eg;
    }
    ph::ActiveMatrix hot = a;
    hot.mesh = 10e-3 / 10e9 + 0.04e-12;
    ph::ActiveMatrix hotter = a;
    hotter.mesh = 20e-3 / 10e9;
    std::printf("ch. 33's own heater figure, 10 mW at 10 GHz = 1 pJ/MAC: N_crit = %.1f; at 20 mW: %s\n", ph::critical_width(hot),
                std::isinf(ph::critical_width(hotter)) ? "never" : "finite");
    s.require("the simulated holding energy exceeds ch. 33's E_mesh and moves N_crit beyond 31; 20 mW per weight leaves no crossover",
              e16 > a.mesh && ph::critical_width(hot) > 90 && std::isinf(ph::critical_width(hotter)));
  }

  // --- Weight reuse as an affine crossover ---
  {
    ph::ActiveMatrix pcm = a;
    pcm.programming = 10e-9;  // a chalcogenide pulse (ch. 33)
    const auto c = ph::reuse_crossover(pcm, 64);
    const double want = pcm.programming / (pcm.cmos - ph::energy_per_mac(pcm, 64));
    std::printf("non-volatile weights (10 nJ a write), N = 64: wins beyond %.0f products (E_prog/(E_CMOS − E_phot) = %.0f)\n", c.threshold, want);
    s.require("the reuse threshold is E_prog/(E_CMOS − E_phot(N)) (ch. 34's R_w)", c.kind == pc::CrossoverKind::beyond && std::fabs(c.threshold - want) / want < 1e-12);
    const auto c16 = ph::reuse_crossover(pcm, 16);
    s.require("below N_crit no reuse makes the product win", c16.kind == pc::CrossoverKind::never);
  }

  // --- The shot-noise floor ---
  {
    const double want[] = {24, 96, 384, 1536, 24576};
    const double bits[] = {3, 4, 5, 6, 8};
    double worst = 0;
    for (int i = 0; i < 5; i++) worst = std::max(worst, std::fabs(ph::photons_for_bits(bits[i], true) - want[i]) / want[i]);
    std::printf("homodyne photons for 3, 4, 5, 6, 8 bits: (3/8) 2^{2b} to %.2e; 8 bits = %.3f fJ at 1.55 µm (ch. 33: 3.150 fJ); direct %.3f fJ\n", worst,
                ph::detected_energy_for_bits(8, true) * 1e15, ph::detected_energy_for_bits(8, false) * 1e15);
    s.check("the homodyne thresholds 24, 96, 384, 1536, 24576 photons (eq. ch33_n_det_min, at 300 K)", worst, 1e-6);
    const double b0 = ph::bits_at_detected_energy(a.detected);
    std::printf("ch. 33's E_det,0 = 0.25 fJ carries %.0f photons: %.2f effective bits in homodyne detection\n", a.detected / po::photon_energy(1.55e-6), b0);
    s.require("the table's detected energy supports fewer than 8 bits", b0 < 7);
    const auto w = ph::advantage_window(a);
    std::printf("sub-photon-per-MAC at 8 bits needs N > 24,576; the window at 0.10 dB ends at N = %.0f\n", w.second);
  }

  // --- Passive compression before the converters ---
  {
    const ph::PreAdcFrame f;
    const auto dig = ph::digital_cnn_frame(f), pas = ph::passive_frame(f);
    const auto mf = ph::digital_matched_frame(f, true), mf0 = ph::digital_matched_frame(f, false);
    const double ratio = dig.total() / pas.total();
    std::printf("EC5 frame: digital %.4f µJ (ADC %.4f, CNN %.4f + fetches %.4f), passive %.6f µJ; ratio %.4f, compression identity %.4f\n", dig.total() * 1e6,
                dig.at(pc::Boundary::conversion) * 1e6, dig.at(pc::Boundary::core) * 1e6, dig.at(pc::Boundary::memory_io) * 1e6, pas.total() * 1e6, ratio,
                ph::compression_identity(f));
    s.check("EC5's pre-ADC ratio 78.1327 and ch. 34's compression identity", std::fabs(ratio - 78.1327) + std::fabs(ph::compression_identity(f) - ratio), 1e-4);
    std::printf("  digital dominant: %s (%.1f%%); passive dominant: %s (%.3f%% TIA bias); core shares %.3f and %.2e; declared shares %.0f%%, %.0f%%\n",
                std::string(pc::name(dig.dominant())).c_str(), 100 * dig.at(dig.dominant()) / dig.total(), std::string(pc::name(pas.dominant())).c_str(),
                100 * f.tia_frame / pas.total(), dig.core_share(), pas.core_share(), 100 * dig.declared_share(), 100 * pas.declared_share());
    const double r_mf = mf.total() / pas.total(), r_mf0 = mf0.total() / pas.total();
    std::printf("  against the matched filter on the same samples: %.4f µJ with template fetches (ratio %.3f), %.4f µJ without (ratio %.3f)\n", mf.total() * 1e6,
                r_mf, mf0.total() * 1e6, r_mf0);
    s.require("against the matched filter the ratio falls to a few (2–4), the ADC's 3.28 µJ against the TIAs' 1.2 µJ", r_mf > 2 && r_mf < 4 && r_mf0 > 2 && r_mf0 < r_mf);
    // ch. 34's passive criterion, ρ > E_TIA/e, against the frame's own energies.
    const double rho = f.samples / f.detectors, e_mf = mf.total() / f.samples, e_cnn = dig.total() / f.samples;
    std::printf("  ρ = %.0f; matched filter, e = %.1f pJ a sample: ch. 34 asks ρ > %.0f, the frame's energies ρ > %.0f; CNN, e = %.0f pJ: ρ > %.0f (stated) or %.0f\n", rho,
                e_mf * 1e12, ph::stated_compression_threshold(f, e_mf), ph::frame_compression_threshold(f, e_mf), e_cnn * 1e12,
                ph::stated_compression_threshold(f, e_cnn), ph::frame_compression_threshold(f, e_cnn));
    s.require("ch. 34's criterion ρ > E_TIA/e calls the matched-filter case a loss though the frame's ratio is above one; ρ > E_TIA/(K e) agrees with it",
              rho < ph::stated_compression_threshold(f, e_mf) && r_mf > 1 && rho > ph::frame_compression_threshold(f, e_mf));
    // The scaling claim: 256 × 256 × 32 samples with the CNN's energy per sample and eight detectors.
    ph::PreAdcFrame big = f;
    big.samples = 256.0 * 256 * 32, big.cnn_macs *= 32, big.fetches *= 32;
    std::printf("  at 256 × 256 × 32: against the CNN scaled with the samples %.0f, against the matched filter %.1f, the ADC alone %.1f\n",
                ph::digital_cnn_frame(big).total() / ph::passive_frame(big).total(), ph::digital_matched_frame(big, true).total() / ph::passive_frame(big).total(),
                big.samples * big.adc_full / ph::passive_frame(big).total());
    s.require("the passive account names the boundaries it does not model", !pas.missing().empty() && !ph::active_account(a, 64).missing().empty());
  }

  return s.done();
}
