#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

#include <astronomy/cosmology/distance_likelihood.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace astronomy::cosmology;
using calx::verification::Suite;
using calx::linalg::Matrix;
using Kind = BaoLikelihood::Kind;
using Point = BaoLikelihood::Point;

#ifdef COSMOLOGY_FIXTURES
const std::filesystem::path fixtures = COSMOLOGY_FIXTURES;
#else
const auto fixtures = std::filesystem::path(__FILE__).parent_path() / "fixtures";
#endif

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void geometry(Suite& s) {
  const auto milne = LateUniverse{0, 1}.distances(1.);
  s.check("Milne transverse distance", milne.across - .75, 2e-14);
  const auto dust = LateUniverse{1}.distances(3.);
  s.check("Einstein-de Sitter radial distance", dust.along - .125, 2e-15);
  s.check("Einstein-de Sitter mean distance", dust.mean - std::cbrt(.375), 2e-14);
  std::ifstream f(fixtures / "late-universe.txt");
  LateUniverse m;
  double z, dm, dh, dv, worst = 0;
  int n = 0;
  while (f >> m.matter >> m.curvature >> m.w0 >> m.wa >> z >> dm >> dh >> dv) {
    const auto d = m.distances(z);
    worst = std::max({worst, std::abs(d.across/dm-1), std::abs(d.along/dh-1), std::abs(d.mean/dv-1)});
    ++n;
  }
  s.require("Astropy reference rows", n == 12);
  s.check("Astropy w0waCDM fractional distance discrepancy", worst, 5e-12);
  s.require("nonpositive redshift", rejects([] { LateUniverse{}.distances(0.); }));
  s.require("negative dark energy", rejects([] { LateUniverse{.9,.4}.distances(1.); }));
  s.require("negative fitted ruler", rejects([] { hubble_scaled_ruler(-2.); }));
  const auto boundary = matter_interval([](LateUniverse x) { return 100 * std::pow(x.matter - .05, 2); });
  s.require("closed interval, minimum and lower level at boundary",
            boundary.lower_clipped && !boundary.upper_clipped && boundary.best.boundary);
  s.check("upper profile level", boundary.upper - .05 - std::sqrt(.0125), 2e-9);
}

struct MockData {
  LateUniverse shape;
  std::vector<Point> bao;
  std::vector<Candle> sn;
  Matrix cb{12}, cs{10};
  explicit MockData(LateUniverse s) : shape(s) {
    for (double z : {.25, .45, .65, .85, 1.35, 2.18}) {
      const auto d = shape.distances(z);
      bao.push_back({z, 30*d.across, Kind::across});
      bao.push_back({z, 30*d.along, Kind::along});
    }
    for (double z : {.03,.08,.15,.23,.3,.42,.56,.77,1.05,1.45}) {
      const double hel = z + .001;
      sn.push_back({z, hel, 24 + 5 * std::log10((1 + hel) * shape.distances(z).across)});
    }
    // Rank-one coherent errors include both cross-bin and DM-DH correlations.
    for (std::size_t i = 0; i < cb.n; ++i) for (std::size_t j = 0; j < cb.n; ++j)
      cb(i,j) = (i == j ? .09 : 0) + (i%2 == j%2 ? .01 : -.01);
    for (std::size_t i = 0; i < cs.n; ++i) for (std::size_t j = 0; j < cs.n; ++j)
      cs(i,j) = (i == j ? .0036 : 0) + .0004;
  }
};

void injections(Suite& s) {
  const MockData mock({.31, -.06, -.85, -.65});
  const BaoLikelihood b(mock.bao, mock.cb);
  const CandleLikelihood c(mock.sn, mock.cs);
  s.check("injected ruler", b.profile(mock.shape).coefficients[0] - 30, 1e-12);
  s.check("Hubble-scaled ruler", hubble_scaled_ruler(30.) - 99.93081933333333, 1e-12, "Mpc");
  s.check("SN heliocentric factor", c.profile(mock.shape).coefficients[0] - 24, 1e-12);
  auto joint = [&](LateUniverse m) { return b.profile(m).chi_squared + c.profile(m).chi_squared; };
  const ExpansionRange box{{.1, -.3, -2, -4}, {.6, .3, 0, 2}};
  const auto fit = fit_expansion(joint, box);
  s.require("injected interior solution", !fit.boundary);
  s.check("injected curved CPL shape", std::max({std::abs(fit.model.matter-.31), std::abs(fit.model.curvature+.06),
                std::abs(fit.model.w0+.85), std::abs(fit.model.wa+.65)}), 1e-5);
  auto observations = mock.bao;
  observations[2].value *= 1.12;
  observations[3].value *= 1.12;
  const BaoLikelihood shifted(observations, mock.cb);
  s.check("AP statistic invariant to redshift-local rescaling on the model line",
          shifted.profile(mock.shape, true).chi_squared, 1e-21);
  s.require("one common amplitude detects mismatch", shifted.profile(mock.shape).chi_squared > 25);
  auto candles = mock.sn;
  for (auto& sn : candles) sn.magnitude += .05 * 5 * std::log10(1 + sn.z);
  const CandleLikelihood drifted(candles, mock.cs);
  const auto drift = drifted.profile(mock.shape, true);
  s.check("floating drift", drift.coefficients[1] - .05, 2e-13);
  s.require("drift removes one degree of freedom", drift.residual_dof == candles.size() - 2);

  CalibrationMode mode{{}, -.02, .03};
  Matrix enlarged = mock.cs;
  for (auto& sn : candles) {
    const double x = sn.z > .25 ? 1. : 0.;
    mode.magnitude.push_back(x);
    sn.magnitude -= x * mode.mean;
  }
  for (std::size_t i = 0; i < enlarged.n; ++i) for (std::size_t j = 0; j < enlarged.n; ++j)
    enlarged(i,j) += mode.sigma * mode.sigma * mode.magnitude[i] * mode.magnitude[j];
  const auto prior = drifted.calibrated(mock.shape, std::array{mode});
  const auto updated = CandleLikelihood(candles, enlarged).profile(mock.shape);
  s.check("constrained calibration vs covariance update", prior.chi_squared - updated.chi_squared, 1e-10);
  s.check("intercept variance after calibration", prior.covariance(0,0) - updated.covariance(0,0), 1e-14);
  s.require("degenerate calibration columns rejected", rejects([&] {
    c.calibrated(mock.shape, std::array{CalibrationMode{std::vector<double>(c.size(), 1.)}});
  }));
  auto malformed = mock.cs;
  malformed(0,1) += .0001;
  s.require("asymmetric covariance rejected", rejects([&] { CandleLikelihood m(candles, malformed); }));
  malformed = mock.cs;
  malformed(0,0) = std::numeric_limits<double>::infinity();
  s.require("nonfinite covariance rejected", rejects([&] { CandleLikelihood m(candles, malformed); }));
  s.require("short residual rejected", rejects([&] { CorrelatedErrors(mock.cs).whiten({1.}); }));
}

void coverage(Suite& s) {
  const MockData source({.3});
  constexpr int trials = 640;
  double joint68 = 0, drift68 = 0, disagreement95 = 0, mean_split = 0;
  for (int run = 0; run < trials; ++run) {
    calx::random::Stream rng(83114, run, 0, 0);
    auto bao = source.bao;
    auto sn = source.sn;
    const double b_common = .1 * rng.normal(), c_common = .02 * rng.normal();
    for (std::size_t i = 0; i < bao.size(); ++i)
      bao[i].value += .3 * rng.normal() + (i%2 ? -b_common : b_common);
    for (auto& row : sn) row.magnitude += .06 * rng.normal() + c_common;
    const BaoLikelihood b(bao, source.cb);
    const CandleLikelihood c(sn, source.cs);
    const auto result = compare_distances(b, c);
    const auto fixed = b.profile(source.shape);
    joint68 += fixed.chi_squared + c.profile(source.shape).chi_squared - result.common.chi_squared <= 1;
    disagreement95 += result.delta_chi_squared <= 3.84145882;
    const auto drift = c.profile(source.shape, true);
    drift68 += std::abs(drift.coefficients[1]) <= std::sqrt(drift.covariance(1,1));
    mean_split += fixed.chi_squared - b.profile(source.shape,true).chi_squared;
  }
  s.check("joint matter profile coverage minus nominal 68.27%", joint68/trials - .6827, .06);
  s.check("SN conditional drift coverage minus nominal 68.27%", drift68/trials - .6827, .06);
  s.check("cross-probe null acceptance minus nominal 95%", disagreement95/trials - .95, .032);
  s.check("mean redshift split penalty minus five extra amplitudes", mean_split/trials - 5, .45);
}

#ifdef SCIENCE_DATA
void observations(Suite& s) {
  const std::filesystem::path root = SCIENCE_DATA;
  const auto gal = root/"desi-dr2-bao", sn = root/"pantheon-plus";
  const auto mean = gal/"mean.txt", cb = gal/"covariance.txt";
  const auto table = sn/"pantheon-plus.dat", cs = sn/"pantheon-plus-stat-sys.cov";
  const bool has_b = exists(mean) && exists(cb), has_c = exists(table) && exists(cs);
  if (has_b) {
    const auto b = BaoLikelihood::read(mean.string(), cb.string());
    s.require("13 DESI DR2 distances at seven redshifts", b.size()==13 && b.redshifts().size()==7);
    const auto interval = matter_interval([&](LateUniverse m) { return b.profile(m).chi_squared; });
    s.check("DESI DR2 LCDM matter profile vs SciPy", interval.best.model.matter - .29746182, 1e-6);
    s.check("DESI DR2 LCDM matter half width vs published uncertainty", (interval.upper-interval.lower)/2-.0086, .0003);
    s.check("DESI DR2 profile vs published h rd", hubble_scaled_ruler(b.profile(interval.best.model).coefficients[0])-101.54, .06, "Mpc");
    const auto ap = fit_expansion([&](LateUniverse m) { return b.profile(m,true).chi_squared; });
    s.check("AP-only LCDM matter profile vs SciPy", ap.model.matter-.30003976, 1e-6);
  } else std::puts("skipped DESI DR2 BAO, missing cached inputs");
  if (!has_c) std::puts("skipped Pantheon+, missing cached inputs");
  if (!has_c) return;
  const auto c = CandleLikelihood::pantheon_plus(table.string(), cs.string());
  s.require("Pantheon+ after Hubble-flow cut", c.size()==1590);
  if (!has_b) {
    const auto best = fit_expansion([&](LateUniverse m) { return c.profile(m).chi_squared; });
    s.check("Pantheon+ LCDM matter profile vs SciPy", best.model.matter - .33157578, 1e-6);
    return;
  }
  const auto b = BaoLikelihood::read(mean.string(), cb.string());
  std::ifstream f(fixtures / "distance-profiles.txt");
  LateUniverse m;
  double worst = 0;
  int n = 0;
  while (f >> m.matter >> m.curvature >> m.w0 >> m.wa) {
    auto compare = [&](double x) {
      double reference = 0;
      if (!(f >> reference)) throw std::runtime_error("incomplete likelihood reference");
      worst = std::max(worst, std::abs(x-reference));
    };
    for (const auto& fit : {b.profile(m), b.profile(m,true), c.profile(m), c.profile(m,true)}) {
      compare(fit.chi_squared);
      for (double x : fit.coefficients) compare(x);
    }
    ++n;
  }
  s.require("real-data profile reference count", n == 3);
  s.check("Astropy and SciPy profiles, all coefficients and chi squares", worst, 1e-8);
  const auto result = compare_distances(b, c);
  s.check("Pantheon+ LCDM matter profile vs SciPy", result.candle.model.matter - .33157578, 1e-6);
  s.check("joint LCDM matter vs SciPy", result.common.model.matter-.30421421, 1e-6);
  s.check("common vs separate matter profiles", result.delta_chi_squared-2.94900362, 2e-7);
  const auto objective = [&](LateUniverse x) { return b.profile(x).chi_squared + c.profile(x).chi_squared; };
  const auto curved = fit_expansion(objective, {{.1,-.3,-1,0}, {.6,.3,-1,0}});
  s.check("curved LCDM vs SciPy", curved.model.curvature-.04840018, 1e-5);
  const ExpansionRange cpl{{.1,0,-2,-4},{.6,0,0,2}};
  const auto evolving = fit_expansion(objective, cpl);
  s.check("flat CPL matter vs SciPy", evolving.model.matter-.30518053, 1e-5);
  s.check("flat CPL w0 vs SciPy", evolving.model.w0+.89056046, 1e-5);
  s.check("flat CPL wa vs SciPy", evolving.model.wa+.21477333, 2e-5);
  s.check("flat CPL chi square vs SciPy", evolving.chi_squared-1411.2804937055, 1e-7);
  const auto with_drift = fit_expansion([&](LateUniverse x) {
    return b.profile(x).chi_squared + c.profile(x,true).chi_squared;
  }, cpl, {.31,0,-.8,-.6});
  s.check("CPL with floating SN drift vs SciPy", with_drift.chi_squared-1411.0836977684, 1e-7);
}
#endif
}  // namespace

int main() {
  Suite s;
  geometry(s);
  injections(s);
  coverage(s);
#ifdef SCIENCE_DATA
  observations(s);
#endif
  return s.done();
}
