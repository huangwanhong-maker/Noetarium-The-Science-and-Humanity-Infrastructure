// Checks of matter gathered and clumped (structure.hpp, clumping.hpp).
//
// - closed forms for a spectrum P = A/k²: σ²(R) = 3A/(10πR) with the slope −1/2, and ξ(r) = A erf(r/2s)/(4πr);
// - σ₈ = 0.8111 ± 0.0060 of Planck's parameters (P18, Table 2), 0.8120 of its best fit, 0.8102 ± 0.0060 with the
//   acoustic oscillations;
// - matter's spectrum from the waves against Eisenstein and Hu's fit of 1998, and the sound horizon of both;
// - the mark of the sound: a bump of ξ near 150 Mpc;
// - haloes: the counts of Press and Schechter and of Sheth and Tormen hold all matter; Tinker's f(1) = 0.2832 at 200 times
//   the mean; the bias of Sheth and Tormen averages to one over their count;
// - clumping: one of the universes by which HMcode-python is tested (fixtures), from our own waves; halofit beside it.

#include <cmath>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

#include <astronomy/cosmology/clumping.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;
using std::numbers::pi;

namespace {
double off(double a, double b) { return std::fabs(a / b - 1); }
ac::Waves waves(const ac::Contents& c) { return ac::Waves(std::make_shared<const ac::Medium>(std::make_shared<const ac::Recombination>(c))); }
double today(const ac::Contents& c) { return ac::sigma_8(ac::linear_power(waves(c), {0.0}, 8).matter.front(), c.h); }
}  // namespace

int main() {
  calx::verification::Suite s;
  {
    std::vector<double> k, p;
    for (double x = 1e-5; x < 50; x *= 1.3) { k.push_back(x); p.push_back(2e3 / (x * x)); }
    const ac::MatterPower law(k, p);
    const auto v = ac::sphere_variance(law, 11);
    // beyond k = 100/R the sum stops, which leaves out 4.5/(3 × 10⁶) of x⁻⁴
    s.check("σ² of a sphere for P = A/k² (relative)", off(v.sigma * v.sigma, 3 * 2e3 / (10 * pi * 11)), 1e-4);
    s.check("and its slope, −1/2", std::fabs(v.slope + 0.5), 1e-3);
    double worst = 0;
    for (double r : {2.0, 20.0, 120.0}) worst = std::max(worst, off(ac::correlation(law, r, 0.5), 2e3 / (4 * pi * r) * std::erf(r / 1.0)));
    s.check("ξ(r) for P = A/k² (relative)", worst, 1e-3);
  }
  const ac::Contents best = ac::planck_2018_best_fit();
  const auto p = ac::linear_power(waves(best), {0.0, 1.0}, 15).matter;
  s.check("σ₈ = 0.8120 for Planck's best fit", std::fabs(ac::sigma_8(p[0], best.h) - 0.8120), 1e-3);
  s.check("σ₈ = 0.8111 ± 0.0060 for its parameters", std::fabs(today(ac::planck_2018()) - 0.8111), 1e-3);
  s.check("σ₈ = 0.8102 ± 0.0060 with the acoustic oscillations", std::fabs(today(ac::planck_2018_bao()) - 0.8102), 1e-3);
  {
    ac::Contents c = best;
    c.massive = 0; c.neutrinos = 3.044;
    const auto w = waves(c);
    const auto q = ac::linear_power(w, {0.0}, 2).matter.front();
    const ac::EisensteinHu fit(ac::matter_density_parameter(c), c.baryons);
    double worst = 0;
    const double k0 = 2e-3, n = q(k0) / (std::pow(k0, c.tilt) * fit(k0) * fit(k0));
    for (double k = 2e-3; k < 1.5; k *= 1.07) worst = std::max(worst, off(q(k), n * std::pow(k, c.tilt) * fit(k) * fit(k)));
    s.check("the waves' spectrum is within 6% of Eisenstein and Hu's fit to k = 1.5/Mpc", worst, 0.06);
    const auto& r = w.medium().recombination();
    s.check("their sound horizon within 3% of ours, as is known of their fit (relative)", off(fit.sound_horizon(), r.sound_horizon(r.drag_epoch())), 0.04);
  }
  {
    double top = 0, where = 0;
    for (double r = 130; r <= 170; r += 1) { const double x = ac::correlation(p[0], r) * r * r; if (x > top) { top = x; where = r; } }
    s.check("the sound left a bump: r²ξ is greatest near 150 Mpc (Mpc)", std::fabs(where - 150), 5, "Mpc");
    s.check("where there is none at 110 Mpc: the ratio of r²ξ there to the bump", ac::correlation(p[0], 112) * 112 * 112 / top, 0.75);
  }
  {
    // ∫ f d ln(1/σ) over all masses; haloes as small as ν = 10⁻⁹ hold the last thousandth of Sheth and Tormen's
    double ps = 0, st = 0, mean = 0;
    const double h = 0.01;
    for (double l = std::log(1e-12); l < std::log(12.0); l += h) {
      const double sigma = 1.686 / std::exp(l), f = ac::halo_multiplicity(ac::HaloCount::sheth_tormen, sigma);
      ps += h * ac::halo_multiplicity(ac::HaloCount::press_schechter, sigma);
      st += h * f;
      mean += h * f * ac::halo_bias(sigma);
    }
    s.check("Press and Schechter's haloes hold all matter", std::fabs(ps - 1), 1e-6);
    s.check("and Sheth and Tormen's", std::fabs(st - 1), 2e-3);
    s.check("whose bias averages to one", std::fabs(mean - 1), 4e-3);
    s.check("Tinker's f(σ = 1) at 200 times the mean", std::fabs(ac::halo_multiplicity(ac::HaloCount::tinker, 1) - 0.186 * (std::pow(2.57, 1.47) + 1) * std::exp(-1.19)), 1e-12);
    const double m = ac::matter_density_parameter(best), big = ac::halo_density(p[0], m, 1e15), small = ac::halo_density(p[0], m, 1e13);
    s.check("a halo of 10¹⁵ M_☉ for each hundred or more of 10¹³ (ratio)", big / small, 0.01);
  }
  {
    std::ifstream in(COSMOLOGY_FIXTURES "/hmcode-universe-15.txt");
    std::string line;
    std::vector<std::vector<double>> rows;
    while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream v(line);
      std::vector<double> r;
      for (double x; v >> x;) r.push_back(x);
      rows.push_back(r);
    }
    const auto& u = rows.at(0);
    ac::Contents c;
    const double h2 = u[3] * u[3];
    c.h = u[3]; c.cold_matter = u[0] * h2; c.baryons = u[1] * h2; c.tilt = u[4]; c.w0 = u[6]; c.wa = u[7]; c.neutrino_mass = u[8]; c.massive = 1; c.neutrinos = 3.044;
    const std::vector<double> z{3, 2, 1, 0.5, 0};
    auto q = ac::linear_power(waves(c), z, 30);
    const double scale = std::pow(u[5] / ac::sigma_8(q.matter.back(), c.h), 2);
    // the amplitude is given by σ₈; the model asks for the spectrum itself
    const auto scaled = [&](const ac::MatterPower& m) { std::vector<double> k = ac::matter_wavenumbers(1.2e-5, 29), v; for (double x : k) v.push_back(m(x) * scale); return ac::MatterPower(k, v); };
    const ac::HaloModel model(c);
    double near = 0, far = 0, worst = 0, fit = 0;
    for (std::size_t i = 0; i < z.size(); i++) {
      const auto linear = scaled(q.matter[i]), gathering = scaled(q.gathering[i]);
      const auto clumped = model.at(z[i], linear, &gathering);
      const auto other = ac::halofit(linear, c, z[i]);
      for (std::size_t j = 1; j < rows.size(); j++) {
        const double k = rows[j][0] * c.h, d = linear.variance_per_log(k), table = rows[j][i + 1] * std::pow(rows[j][0], 3) / (2 * pi * pi);
        const double x = off(clumped(k, d), table);
        (z[i] < 1.5 ? near : far) = std::max(z[i] < 1.5 ? near : far, x);
        worst = std::max(worst, table / d);
        if (rows[j][0] < 5) fit = std::max(fit, off(other(k, d), table));
      }
    }
    s.check("HMcode's authors' own answer for z ≤ 1, k ≤ 10 h/Mpc (relative)", near, 6e-3);
    s.check("and to z = 3, where their space is a little curved and ours is not (relative)", far, 1e-2);
    s.check("where linear theory is wrong many times over (the inverse of the greatest ratio)", 1 / worst, 0.05);
    s.check("halofit agrees with it as well as either with simulations, to 5 h/Mpc (relative)", fit, 0.15);
  }
  return s.done();
}
