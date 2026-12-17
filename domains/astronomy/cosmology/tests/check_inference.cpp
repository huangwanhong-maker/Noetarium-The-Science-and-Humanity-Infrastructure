// Checks of what the records say of the universe: our fits to Pantheon+ and to DESI's second release against the papers' own, and our
// spectra against Planck's bins. They read the data cache and skip what is missing.

#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

#include <astronomy/cosmology/inference.hpp>
#include <astronomy/cosmology/microwave_background.hpp>
#include <calx/verification/check.hpp>
#include <tyche/bayes/mcmc.hpp>

namespace ac = astronomy::cosmology;

int main() {
  calx::verification::Suite s;
  const std::string cache = std::string(SCIENCE_DATA) + "/";
  const auto has = [&](const std::string& f) { const bool b = std::filesystem::exists(cache + f); if (!b) std::printf("skipped: %s is not in the data cache\n", f.c_str()); return b; };
  const ac::Ruler ruler;
  {
    ac::Contents c = ac::planck_2018();
    c.baryons *= 1.03; c.cold_matter *= 0.93;
    const ac::Recombination r(c);
    const auto m = ruler.at(c.baryons, c.cold_matter);
    const double z = r.last_scattering();
    s.check("the ruler laid out once against recombination itself, 3% and 7% away (relative)", std::max(std::fabs(m.horizon / r.sound_horizon(z) - 1), std::fabs(m.ruler / r.sound_horizon(r.drag_epoch()) - 1)), 1e-6);
    const ac::Distances d(c);
    double w = 0;
    for (double q : {0.01, 0.3, 1.1, 2.5}) w = std::max(w, std::fabs(d.across(q) / (d.space().transverse_distance(q) / ac::megaparsec) - 1));
    s.check("distances laid out once against their integrals (relative)", w, 1e-5);
  }
  {
    calx::linalg::Matrix c(3);
    c.a = {4, 2, 0.6, 2, 3, 0.4, 0.6, 0.4, 2};
    const ac::CorrelatedErrors e(c);
    const std::vector<double> r{1, -2, 0.5};
    calx::linalg::Matrix b(3);
    for (std::size_t i = 0; i < 3; i++) b(i, 0) = r[i];
    const auto x = calx::linalg::solve(c, b);
    s.check("χ² of correlated errors against a solution of the system", std::fabs(e.chi_squared(r) - (r[0] * x(0, 0) + r[1] * x(1, 0) + r[2] * x(2, 0))), 1e-13);
  }
  // a flat universe of the matter Ω_m
  const auto flat = [](double omega) { ac::Contents c = ac::planck_2018(); c.cold_matter = omega * c.h * c.h - c.baryons - ac::massive_neutrino_density_parameter(c); return c; };
  const bool candles = has("pantheon-plus/pantheon-plus.dat"), galaxies = has("desi-dr2-bao/mean.txt");
  ac::Supernovae sn;
  ac::Oscillations bao;
  const ac::AcousticAngle angle;
  if (candles) {
    sn = ac::Supernovae::pantheon_plus(cache + "pantheon-plus/pantheon-plus.dat", cache + "pantheon-plus/pantheon-plus-stat-sys.cov");
    s.check("1,590 light curves beyond z = 0.01 (Brout et al. 2022)", std::fabs(static_cast<double>(sn.size()) - 1590), 0);
    double best = 1e9, n = 0, m = 0, v = 0;
    for (double o = 0.25; o < 0.42; o += 0.005) best = std::min(best, sn.fit(ac::Distances(flat(o))).chi_squared);
    for (double o = 0.22; o < 0.46; o += 0.004) { const double p = std::exp(-0.5 * (sn.fit(ac::Distances(flat(o))).chi_squared - best)); n += p; m += p * o; v += p * o * o; }
    m /= n; v = std::sqrt(v / n - m * m);
    s.check("a flat universe of supernovae: Ω_m = 0.334 ± 0.018", std::fabs(m - 0.334), 0.004);
    s.check("its error", std::fabs(v - 0.018), 0.001);
    s.check("χ² = 1403 at best", std::fabs(best - 1403), 1);
    ac::Contents open = flat(0.3);
    open.curvature = 0.7; // no dark energy: Ω_m + Ω_k = 1
    s.check("a universe without dark energy is worse by more than 100 in χ² (inverted)", 100 / (sn.fit(ac::Distances(open)).chi_squared - best), 1);
  }
  if (galaxies) {
    bao = ac::Oscillations::read(cache + "desi-dr2-bao/mean.txt", cache + "desi-dr2-bao/covariance.txt");
    double n = 0, m = 0, v = 0, q = 0, w = 0, best = 1e9;
    for (double o = 0.26; o < 0.34; o += 0.002) for (double hr = 98; hr < 105; hr += 0.2) {
      const ac::Contents c = flat(o);
      const double x = bao.chi_squared(ac::Distances(c), hr / c.h), p = std::exp(5 - 0.5 * x);
      best = std::min(best, x); n += p; m += p * o; v += p * o * o; q += p * hr; w += p * hr * hr;
    }
    m /= n; q /= n;
    s.check("DESI alone: Ω_m = 0.2975 ± 0.0086", std::max(std::fabs(m - 0.2975), std::fabs(std::sqrt(v / n - m * m) - 0.0086)), 3e-4);
    s.check("and h r_d = 101.54 ± 0.73 Mpc (Mpc)", std::max(std::fabs(q - 101.54), std::fabs(std::sqrt(w / n - q * q) - 0.73)), 0.03, "Mpc");
    s.check("χ² = 10.3 for its thirteen distances", std::fabs(best - 10.3), 0.1);
  }
  if (galaxies) {
    // dark energy that changes, w = w₀ + w_a(1 − a), after DESI's Table V
    for (const bool all : {false, true}) {
      if (all && !candles) continue;
      tyche::bayes::Target t;
      t.dim = 5;
      t.log_density = [&](std::span<const double> x) {
        ac::Contents c = ac::planck_2018();
        c.h = 0.67 + 0.01 * x[0]; c.baryons = 0.02223 + 1.5e-4 * x[1]; c.cold_matter = 0.1199 + 1.2e-3 * x[2]; c.w0 = -0.8 + 0.06 * x[3]; c.wa = -0.7 + 0.25 * x[4];
        if (c.w0 + c.wa > 0 || c.w0 < -3 || c.w0 > 1 || c.wa < -3 || c.wa > 2 || c.h < 0.4 || c.h > 1) return -1e300;
        const ac::Distances d(c);
        const auto m = ruler.at(c.baryons, c.cold_matter);
        return -0.5 * (bao.chi_squared(d, m.ruler) + angle.chi_squared(d, c, m) + (all ? sn.fit(d).chi_squared : 0));
      };
      tyche::bayes::McmcOptions o;
      o.warmup = all ? 900 : 1500; o.draws = all ? 900 : 6000; o.init_spread = 0.5;
      const auto chains = tyche::bayes::metropolis(t, o);
      const double w0 = -0.8 + 0.06 * chains.mean[3], wa = -0.7 + 0.25 * chains.mean[4];
      if (!all) {
        s.check("DESI with the background's angle: H₀ = 63.7 ± 1.7 where dark energy may change (km/s/Mpc)", std::fabs(67 + chains.mean[0] - 63.7), 0.4);
        s.check("w₀ = −0.43 and w_a = −1.7 there (w₀'s distance)", std::fabs(w0 + 0.43), 0.06);
      } else {
        s.check("with the supernovae: w₀ = −0.838 ± 0.055, by the whole background's spectra", std::fabs(w0 + 0.838), 0.03);
        s.check("and w_a = −0.62 ± 0.2", std::fabs(wa + 0.62), 0.15);
        s.check("so −1 and 0, a constant, lies 2.8σ away: w₀ + 1 over its error, more than two (inverted)", 2 * 0.06 * chains.sd[3] / (w0 + 1), 1);
      }
    }
  }
  if (has("planck-2018-spectra/tt-binned.txt")) {
    const auto sky = ac::observed_spectra(ac::planck_2018_best_fit(), {.last = 2550});
    const auto in_bins = [](const std::vector<double>& c) { std::vector<double> d(c.size()); for (std::size_t l = 0; l < d.size(); l++) d[l] = ac::microkelvin(c, l); return d; };
    const auto test = [&](const char* file, const std::vector<double>& ours, const char* name, double least, double most) {
      const auto b = ac::BinnedSpectrum::read(cache + "planck-2018-spectra/" + file);
      const double chi = b.chi_squared(ours) / static_cast<double>(b.l.size());
      s.check(std::string("Planck's bins of ") + name + " about our spectrum: χ² a bin between " + std::to_string(least).substr(0, 4) + " and " + std::to_string(most).substr(0, 4), std::fabs(chi - 0.5 * (least + most)), 0.5 * (most - least));
      double w = 0;
      for (std::size_t i = 4; i < b.l.size(); i++) w = std::max(w, std::fabs(b.seen(ours, i) - b.best[i]) / b.error[i]);
      s.check(std::string("and the published best fit of ") + name + " against ours, from ℓ = 150 (of a bin's error; Planck's own curve binned so: 0.34, 0.38, 0.24)", w, 0.45);
    };
    test("tt-binned.txt", in_bins(sky.tt), "temperature", 0.6, 1.4);
    test("te-binned.txt", in_bins(sky.te), "temperature with polarisation", 0.6, 1.5);
    test("ee-binned.txt", in_bins(sky.ee), "polarisation", 0.6, 1.5);
  }
  return s.done();
}
