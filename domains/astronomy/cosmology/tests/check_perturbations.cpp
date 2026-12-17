// Checks of the waves (perturbations.hpp).
//
// - Beyond the horizon, for unit curvature ℛ: in the age of light ψ = 10/(15 + 4R), φ = (1 + 2R/5)ψ, R the neutrinos'
//   share (MB95 98); without neutrinos, from light to matter, φ = (2/3)[16√(1+y) + 9y³ + 2y² − 8y − 16]/10y³, y =
//   a/a_eq (Kodama and Sasaki 1984, Int. J. Mod. Phys. A 1, 265; Dodelson 2003, eq. 7.32), which ends at 3/5;
// - the line of sight, eq. (1), against the multipoles themselves, carried to ℓ = 90;
// - matter's growth against the growth equation solved apart (physis), for five dark energies, one of which crosses
//   w = −1;
// - the sound: the light's contrast less its drift at last scattering follows cos(k r_s) in its zeros;
// - the answer does not depend on the tolerance, nor on where the implicit method hands over.

#include <cmath>
#include <utility>
#include <vector>

#include <astronomy/cosmology/perturbations.hpp>
#include <calx/special_functions/bessel.hpp>
#include <calx/verification/check.hpp>
#include <physis/gravitation/growth.hpp>

namespace ac = astronomy::cosmology;

namespace {
std::shared_ptr<const ac::Medium> medium(const ac::Contents& c) { return std::make_shared<const ac::Medium>(std::make_shared<const ac::Recombination>(c)); }
double off(double a, double b) { return std::fabs(a / b - 1); }
}  // namespace

int main() {
  calx::verification::Suite s;
  const auto ours = medium(ac::planck_2018_best_fit());
  const ac::Waves waves(ours);
  {
    // matter weighs 3 × 10⁻⁴ of the light here; the potentials rest on quantities of order (kη)² = 4 × 10⁻⁹
    const double a = 1e-7, k = 1e-3, share = (ours->neutrinos + ours->heavy) / (ours->neutrinos + ours->heavy + ours->light);
    const auto w = ac::Waves(ours, {1e-12, 30}).follow(k, {ours->at(std::log(a)).eta}).front();
    s.check("in the age of light, beyond the horizon: ψ = 10/(15 + 4R) (relative)", off(w.psi, 10 / (15 + 4 * share)), 1e-3);
    s.check("and φ = (1 + 2R/5)ψ (relative)", off(w.phi / w.psi, 1 + 0.4 * share), 1e-3);
  }
  {
    ac::Contents c = ac::planck_2018_best_fit();
    c.neutrinos = 0; c.massive = 0;
    const auto m = medium(c);
    const double eq = m->light / (m->baryons + m->cold);
    // while light scatters it has no shear; the last is long after, when its shear has died with it
    std::vector<double> as{1e-5, 3e-5, 1e-4, 2e-4, 3e-4, 0.15}, t;
    for (double a : as) t.push_back(m->at(std::log(a)).eta);
    const auto w = ac::Waves(m, {1e-10, 30}).follow(1e-4, t);
    double worst = 0;
    for (std::size_t i = 0; i + 1 < as.size(); i++) {
      const double y = as[i] / eq, exact = 2.0 / 3 * (16 * std::sqrt(1 + y) + 9 * y * y * y + 2 * y * y - 8 * y - 16) / (10 * y * y * y);
      worst = std::max(worst, off(w[i].phi, exact));
    }
    s.check("from light to matter φ falls as the exact solution (relative)", worst, 1e-3);
    s.check("to 3/5 of the curvature, at z = 5.7 (relative)", off(w.back().phi, 0.6), 2e-3);
  }
  {
    // a hierarchy long enough to hold what is seen today
    const ac::WavesOf<90, 60, 60, 30, 6> whole(ours, {1e-8, 30});
    double worst = 0;
    for (double k : {3e-4, 3e-3}) {
      const double begin = ours->at(std::log(1 / 2101.0)).eta, end = ours->today() * (1 - 1e-9);
      const int n = 9000;
      std::vector<double> t(n + 1);
      for (int i = 0; i <= n; i++) t[i] = begin + (end - begin) * std::pow(static_cast<double>(i) / n, 1.5);
      decltype(whole)::State last{};
      const auto w = whole.follow(k, t, &last);
      for (int l : {2, 5, 9, 20}) {
        double seen = 0, size = 0;
        for (int i = 0; i <= n; i++) {
          const double x = k * (ours->today() - t[i]), h = 0.5 * (t[std::min(i + 1, n)] - t[std::max(i - 1, 0)]);
          if (x < 1e-6) continue;
          const auto j = calx::special_functions::spherical_bessel(static_cast<std::size_t>(l) + 1, x);
          const double d = l / x * j[l] - j[l + 1], dd = -2 * d / x - (1 - l * (l + 1) / (x * x)) * j[l];
          seen += h * (w[i].monopole * j[l] + w[i].doppler * d + w[i].quadrupole * (3 * dd + j[l]));
        }
        for (int q : {2, 5, 9, 20}) size = std::max(size, std::fabs(decltype(whole)::light(last, q) / 4));
        worst = std::max(worst, std::fabs(seen - decltype(whole)::light(last, l) / 4) / size);
      }
    }
    s.check("the line of sight gives the multipoles of the whole hierarchy (over the greatest)", worst, 2e-4);
  }
  {
    double worst = 0, near = 0;
    for (const auto& [w0, wa] : {std::pair{-1.0, 0.0}, {-0.7, 0.0}, {-1.08, -1.47}, {-0.8, 0.5}, {-1.3, 0.6}}) {
      ac::Contents c = ac::planck_2018();
      c.massive = 0; c.neutrinos = 3.044; c.w0 = w0; c.wa = wa;
      const auto m = medium(c);
      const physis::gravitation::Growth g(ac::universe(c), ac::matter_density_parameter(c) / (c.h * c.h));
      const ac::Waves w(m);
      std::vector<double> as{0.25, 0.5, 2.0 / 3, 1}, t;
      for (double a : as) t.push_back(m->at(std::log(a)).eta);
      for (double k : {0.01, 0.1, 1.0}) {
        const auto f = w.follow(k, t);
        for (std::size_t i = 0; i < 3; i++) (k < 0.05 ? near : worst) = std::max(k < 0.05 ? near : worst, off(f[i].gathering / f[3].gathering, g.factor(as[i])));
      }
    }
    s.check("matter grows as the growth equation says, whatever the dark energy (relative, k ≥ 0.1/Mpc)", worst, 3e-5);
    s.check("and at k = 0.01/Mpc, where the dark energy begins to gather (relative)", near, 4e-4);
  }
  {
    // the zeros of the light's oscillation about its drift, δ/4 + ψ + Rψ, with the sound horizon then
    const auto& r = ours->recombination();
    const double z = r.last_scattering(), rs = r.sound_horizon(z), eta = ours->at(-std::log1p(z)).eta;
    const double load = 3 * ours->baryons / (4 * ours->light * (1 + z));
    const auto swing = [&](double k) { const auto w = waves.follow(k, {eta}).front(); return 0.25 * w.light + (1 + load) * w.psi; };
    double before = swing(0.02), where = 0;
    std::vector<double> zeros;
    for (double k = 0.0215; k < 0.16; k += 0.0015) {
      const double now = swing(k);
      if (before * now < 0) { where = k - 0.0015 * now / (now - before); zeros.push_back(where); }
      before = now;
    }
    double worst = 0;
    for (std::size_t i = 2; i + 2 < zeros.size(); i++) worst = std::max(worst, off((zeros[i + 2] - zeros[i]) * rs / 2, std::numbers::pi));
    s.check("sound: two zeros of the light's contrast at last scattering are 2π/r_s apart in k (relative)", zeros.size() < 5 ? 1.0 : worst, 0.06);
  }
  {
    const std::vector<double> t{ours->at(std::log(1 / 1200.0)).eta, ours->at(std::log(1 / 1090.0)).eta, ours->at(std::log(1 / 1000.0)).eta, ours->today() * (1 - 1e-9)};
    const ac::Waves fine(ours, {1e-9, 30}), late(ours, {1e-6, 100});
    double a = 0, b = 0;
    for (double k : {0.002, 0.05, 0.2}) {
      const auto x = waves.follow(k, t), y = fine.follow(k, t), z = late.follow(k, t);
      double m = 0, p = 0;
      for (std::size_t i = 0; i < 3; i++) { m = std::max(m, std::fabs(y[i].monopole)); p = std::max(p, std::fabs(y[i].polarisation)); }
      for (std::size_t i = 0; i < 3; i++) {
        a = std::max({a, std::fabs(x[i].monopole - y[i].monopole) / m, std::fabs(x[i].polarisation - y[i].polarisation) / p});
        b = std::max({b, std::fabs(x[i].monopole - z[i].monopole) / m, std::fabs(x[i].polarisation - z[i].polarisation) / p});
      }
      a = std::max(a, off(x[3].matter, y[3].matter));
      b = std::max(b, off(x[3].matter, z[3].matter));
    }
    s.check("the sources do not depend on the tolerance (over the greatest)", a, 1e-4);
    s.check("nor on where the implicit method hands over (over the greatest)", b, 1e-4);
  }
  return s.done();
}
