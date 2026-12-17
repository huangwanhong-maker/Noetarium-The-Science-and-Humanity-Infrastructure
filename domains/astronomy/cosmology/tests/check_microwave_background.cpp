// Checks of the microwave background's spectra (microwave_background.hpp).
//
// - the spectra of Planck's best fit as the collaboration publishes them, lensed, made with CAMB (fixtures): TT, TE and EE
//   for ℓ = 30 to 1600, the lowest multipoles, B modes and the potential;
// - the peaks and troughs of the published curve, ℓ = 220, 537, 814 and 411, 674 (the maxima fitted to the measured points
//   by bells are at 220.6 ± 0.6, 538.1 ± 1.3, 809.8 ± 1.0: Planck 2018 I, Table 5);
// - at the greatest scales, ℓ(ℓ + 1)C_ℓ/2π = A_s/25 for matter alone seen flat (Sachs and Wolfe 1967), by the same sum;
// - the potential by Limber's approximation against the whole integral, where one takes over from the other;
// - lensing moves variance and makes none: Σ(2ℓ + 1)C_ℓ^{TT} before and after, for a sky whose spectrum ends at ℓ = 900 and
//   a potential that ends at 1000, so that none is moved out of reach; E turned into B keeps the sum of both; nothing
//   at all is bent without a potential;
// - finer grids change nothing.

#include <algorithm>
#include <cmath>
#include <fstream>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

#include <astronomy/cosmology/microwave_background.hpp>
#include <calx/verification/check.hpp>

namespace ac = astronomy::cosmology;
using std::numbers::pi;

namespace {
double off(double a, double b) { return std::fabs(a / b - 1); }
}  // namespace

int main() {
  calx::verification::Suite s;
  const ac::Contents best = ac::planck_2018_best_fit();
  const ac::Waves waves(std::make_shared<const ac::Medium>(std::make_shared<const ac::Recombination>(best)));
  ac::SpectraOptions o;
  o.last = 2200;
  const ac::Spectra bare = ac::primary_spectra(waves, o), seen = ac::lensed_spectra(bare, 1600);
  {
    std::ifstream in(COSMOLOGY_FIXTURES "/planck-2018-best-fit.txt");
    std::string line;
    double tt = 0, te = 0, ee = 0, low = 0, bb = 0, pp = 0, sharpest = 0;
    int n = 0;
    while (std::getline(in, line)) {
      if (line.empty() || line[0] == '#') continue;
      std::istringstream v(line);
      std::size_t l;
      double T, X, E, B, P;
      v >> l >> T >> X >> E >> B >> P;
      if (l > 1600) break;
      const double t = ac::microkelvin(seen.tt, l) / T - 1, x = (ac::microkelvin(seen.te, l) - X) / std::sqrt(T * E), e = ac::microkelvin(seen.ee, l) / E - 1;
      if (l < 30) { low = std::max({low, std::fabs(t), std::fabs(x), std::fabs(e)}); continue; }
      tt += t * t; te += x * x; ee += e * e; n++;
      sharpest = std::max({sharpest, std::fabs(t), std::fabs(x), std::fabs(e)});
      if (l <= 1000) { bb = std::max(bb, off(ac::microkelvin(seen.bb, l), B)); pp = std::max(pp, off(ac::lensing_power(seen.pp, l), P)); }
    }
    s.check("TT of Planck's best fit, ℓ = 30 to 1600 (relative, rms)", std::sqrt(tt / n), 6e-4);
    s.check("TE (over √(TT EE), rms)", std::sqrt(te / n), 6e-4);
    s.check("EE (relative, rms)", std::sqrt(ee / n), 1e-3);
    s.check("no multipole of these further off than", sharpest, 4e-3);
    s.check("the multipoles below 30, TT, TE and EE (the greatest)", low, 6e-3);
    s.check("the B modes that lensing makes, to ℓ = 1000 (relative)", bb, 0.03);
    s.check("the potential, to ℓ = 1000: the collaboration clumped matter by an older halo model (relative)", pp, 0.04);
  }
  {
    const auto turn = [&](std::size_t a, std::size_t b, double sign) {
      std::size_t w = a;
      for (std::size_t l = a; l <= b; l++) if (sign * ac::microkelvin(seen.tt, l) > sign * ac::microkelvin(seen.tt, w)) w = l;
      return static_cast<double>(w);
    };
    s.check("the peaks at ℓ = 220, 537 and 814 (the greatest difference)", std::max({std::fabs(turn(150, 300, 1) - 220), std::fabs(turn(450, 620, 1) - 537), std::fabs(turn(720, 900, 1) - 814)}), 1);
    s.check("the troughs at 411 and 674 (the greater)", std::max(std::fabs(turn(330, 480, -1) - 411), std::fabs(turn(600, 740, -1) - 674)), 1);
  }
  {
    // Sachs and Wolfe's plateau: Θ_ℓ = (ℛ/5) j_ℓ(kη₀), by the trapezium sums of the module
    const std::vector<int> ells{2, 10, 40};
    calx::scheduler::ThreadPool pool(2);
    const double far = 14000, reach = 4000 / far;
    const ac::detail::BesselTable table(ells, reach * far + 1, pool);
    const auto k = ac::detail::mapped_grid(0.01 / far, reach, [&](double q) { return 0.55 * pi / far * q / (q + 12 / far); });
    double worst = 0;
    for (std::size_t e = 0; e < ells.size(); e++) {
      double sum = 0;
      for (std::size_t i = 0; i < k.x.size(); i++) { double j, d; table.at(e, k.x[i] * far, j, d); sum += 4 * pi * k.w[i] / k.x[i] * j * j / 25; }
      const double l = ells[e];
      worst = std::max(worst, off(l * (l + 1) * sum / (2 * pi), 1.0 / 25));
    }
    s.check("Sachs and Wolfe's plateau, A_s/25, by the module's sums (relative)", worst, 2e-3);
  }
  {
    double before = 0, after = 0, crowd = 0;
    ac::Spectra cut = bare;
    for (std::size_t l = 901; l <= 2200; l++) { cut.tt[l] = cut.ee[l] = cut.te[l] = 0; if (l > 1000) cut.pp[l] = 0; }
    const ac::Spectra all = ac::lensed_spectra(cut, 2200);
    double e = 0;
    for (std::size_t l = 2; l <= 2200; l++) {
      const double w = 2 * static_cast<double>(l) + 1;
      before += w * cut.tt[l]; after += w * all.tt[l];
      e += w * cut.ee[l]; crowd += w * (all.ee[l] + all.bb[l] - cut.ee[l]);
    }
    s.check("bending light makes no variance in TT (relative)", off(after, before), 1e-6);
    s.check("nor in EE and BB together (relative)", std::fabs(crowd / e), 1e-6);
    ac::Spectra still = bare;
    std::fill(still.pp.begin(), still.pp.end(), 0.0);
    const ac::Spectra same = ac::lensed_spectra(still, 900);
    double worst = 0;
    for (std::size_t l = 2; l <= 900; l++) worst = std::max({worst, off(same.tt[l], bare.tt[l]), std::fabs(same.bb[l]) / bare.ee[l]});
    s.check("without a potential nothing is bent (relative)", worst, 1e-12);
  }
  {
    // the potential's two ways, at the multipoles where one hands over to the other
    calx::scheduler::ThreadPool pool(std::max(1u, std::thread::hardware_concurrency()));
    const ac::Medium& m = waves.medium();
    const double eta0 = m.today(), star = m.at(-std::log1p(m.recombination().last_scattering())).eta;
    std::vector<double> times;
    for (int i = 0; i <= 60; i++) times.push_back(star + (eta0 * (1 - 1e-9) - star) * (1 - std::pow(1 - i / 60.0, 1.5)));
    const auto f = ac::linear_fields(waves, ac::matter_wavenumbers(2e-6, 10), times, pool);
    const std::vector<int> around{30, 35, 40, 44, 45, 46, 50, 55, 60};
    const auto p = ac::lensing_potential(f, best, around, eta0, eta0 - star, pool);
    std::vector<double> x, y;
    for (std::size_t i = 0; i < around.size(); i++) if (around[i] <= 45) { x.push_back(std::log(around[i])); y.push_back(std::log(p[i])); }
    // the whole integral's curve carried three multipoles on
    const calx::approximation::Spline on(x, y);
    s.check("Limber's potential meets the whole integral (relative)", std::fabs(std::exp(on(std::log(45)) + on.derivative(std::log(45)) * std::log(46.0 / 45)) / p[5] - 1), 2e-3);
  }
  {
    ac::SpectraOptions fine;
    fine.last = 700; fine.potential = false;
    const auto a = ac::primary_spectra(waves, fine);
    fine.detail = 1.7;
    const auto b = ac::primary_spectra(waves, fine);
    double worst = 0;
    for (std::size_t l = 2; l <= 700; l++) worst = std::max({worst, off(a.tt[l], b.tt[l]), off(a.ee[l], b.ee[l])});
    s.check("grids finer by seven tenths change nothing (relative)", worst, 5e-4);
  }
  return s.done();
}
