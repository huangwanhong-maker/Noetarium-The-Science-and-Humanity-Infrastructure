#include <astronomy/cosmology/expansion.hpp>
#include <calx/verification/check.hpp>
#include <calx/linalg/cholesky.hpp>
#include <calx/quadrature/gauss.hpp>

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace astronomy::cosmology::expansion;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void exact(Suite& s) {
  // Milne: M=A*sinh(log(1+z)), B=A/(1+z) and Omega_k=1.
  for (const double z : {.25, 1., 3.}) {
    const double t = 1 + z, A = 30.;
    Posterior p{{A * (t - 1 / t) / 2, A * (1 + 1 / (t * t)) / 2, -A / (t * t * t), A / t, -A / (t * t), A}, Matrix(6)};
    auto tests = consistency(p);
    const auto k = kinematics(z, p.mean);
    s.check("Milne curvature", k.curvature - 1, 5e-14);
    s.check("Milne drift", k.drift_over_h0, 1e-14);
    s.check("coasting", k.deceleration, 1e-14);
    s.require("curvature violates flat relation", tests.flat.mean > 0);
    s.check("homogeneous relation in Milne", tests.homogeneous.mean, 1e-10);
    s.check("no observational variance", tests.homogeneous.variance, 0);
    p.mean[2] += 1;
    s.check("local second-derivative inconsistency", consistency(p).homogeneous.mean - p.mean[0] * p.mean[3], 1e-10);
  }
  // Single independent uncertain B. Check E[B³] and Var[B³] in closed form.
  Posterior p{{0, 0, 0, 3, 0, 1}, Matrix(6)};
  p.covariance(3, 3) = 4;
  auto cubic = consistency(p).homogeneous;
  s.check("noncentral third moment", cubic.mean - 63, 1e-12);
  s.check("noncentral sixth moment", cubic.variance - (9 * 81 * 4 + 36 * 9 * 16 + 15 * 64), 1e-10);
  s.require("curvature singular at zero redshift", rejects([&] { kinematics(0, p.mean); }));
  s.require("reject malformed posterior", rejects([] { consistency(Posterior{{}, Matrix(0)}); }));
}

// Direct tensor quadrature in independent normal variables is exact for
// polynomials through degree seven in each coordinate at four points per axis.
void moments(Suite& s, const Posterior& p) {
  const auto rule = calx::quadrature::gauss_hermite(4);
  const auto factor = calx::linalg::cholesky(p.covariance);
  s.require("positive local covariance", factor.positive_definite);
  double w = 0, first = 0, second = 0;
  for (unsigned bits = 0; bits < 1024; ++bits) {
    auto v = p.mean;
    double weight = 1;
    for (int j = 0; j < 5; ++j) {
      const auto n = (bits >> (2 * j)) & 3;
      weight *= rule.w[n];
      for (int i = j; i < 5; ++i)
        v[i] += std::sqrt(2.) * rule.x[n] * factor.l(i, j);
    }
    const double r = v[3] * (v[3] * v[3] + v[0] * v[2] - v[1] * v[1]) - v[4] * v[0] * v[1];
    w += weight;
    first += weight * r;
    second += weight * r * r;
  }
  const auto result = consistency(p).homogeneous;
  s.check("cubic quadrature mean", result.mean - first / w, 2e-9);
  s.check("cubic quadrature variance", result.variance / (second / w - std::pow(first / w, 2)) - 1, 1e-12);
}

void process(Suite& s, Kernel kernel) {
  const Prior prior{2, 2, .65, kernel};
  const std::array data{Point{.4, 10., Kind::across}, Point{.4, 24., Kind::along}, Point{1.2, 26., Kind::across},
                        Point{1.2, 16., Kind::along}};
  Matrix noise(4);
  for (int i = 0; i < 4; ++i)
    noise(i, i) = .16;
  noise(0, 1) = noise(1, 0) = -.097;
  const Reconstruction model(data, noise, prior);
  const auto zero = model.local(0.);
  s.check("observer anchor", zero.mean[0], 0);
  s.check("observer variance", zero.covariance(0, 0), 0);
  const double z = .78, h = 1.e-5;
  const auto p = model.local(z), left = model.local(z - h), right = model.local(z + h);
  moments(s, p);
  for (int i : {0, 1, 3}) {
    s.check("posterior mean derivative", (right.mean[i] - left.mean[i]) / (2 * h) - p.mean[i + 1], 2e-7);
    s.check("posterior variance derivative",
            (right.covariance(i, i) - left.covariance(i, i)) / (2 * h) - 2 * p.covariance(i, i + 1), 2e-7);
  }
  s.require("joint errors couple fields", std::abs(p.covariance(0, 3)) > .0001);
  const auto flat = model.flat_residuals(std::array{.4, z, 1.2});
  s.check("joint flat mean", flat.mean[1] - consistency(p).flat.mean, 1e-12);
  s.check("joint flat variance", flat.covariance(1, 1) - consistency(p).flat.variance, 1e-12);
  s.require("joint redshift covariance",
            calx::linalg::cholesky(flat.covariance).positive_definite && std::abs(flat.covariance(0, 2)) > 1e-4);
  // Changing distance units rescales the cubic by the third power and
  // leaves curvature, normalized drift and deceleration unchanged.
  auto rescaled = data;
  for (auto& row : rescaled)
    row.value *= 3;
  for (auto& v : noise.a)
    v *= 9;
  const auto p2 = Reconstruction(rescaled, noise, {6, 6, .65, kernel, .3, 90}).local(z);
  const auto k = kinematics(z, p.mean), k2 = kinematics(z, p2.mean);
  s.check("curvature scale invariance", k.curvature - k2.curvature, 1e-12);
  s.check("drift scale invariance", k.drift_over_h0 - k2.drift_over_h0, 1e-12);
  s.check("acceleration scale invariance", k.deceleration - k2.deceleration, 1e-12);
  s.check("cubic variance scaling", consistency(p2).homogeneous.variance / consistency(p).homogeneous.variance - 729,
          1e-9);
  s.require("reject negative z", rejects([&] { model.local(-.5); }));
  s.require("reject unsupported order", rejects([&] { model.predict(std::array{Query{1., Kind::along, 2}}); }));
  Matrix single(1);
  single(0,0) = .16;
  s.require("reject isotropic-only input",
            rejects([&] { Reconstruction(std::array{Point{1., 10., Kind::mean}}, single, prior); }));
  s.require("reject mismatched covariance", rejects([&] { Reconstruction(data, single, prior); }));
  s.require("reject invalid length", rejects([&] { Reconstruction(data, noise, Prior{1, 1, 0}); }));
  noise(0, 0) = -.01;
  s.require("reject unphysical error even with positive total", rejects([&] { Reconstruction(data, noise, prior); }));
}

#ifdef SCIENCE_DATA
void desi(Suite& s) {
  const char* cache = std::getenv("SCIENCE_CACHE");
  const auto base = std::filesystem::path(cache ? cache : SCIENCE_DATA) / "desi-dr2-bao";
  const auto table = base / "mean.txt", cov = base / "covariance.txt";
  if (!exists(table) || !exists(cov)) {
    std::puts("skipped DESI DR2 derivative checks, missing cached inputs");
    return;
  }
  const auto data = astronomy::cosmology::Oscillations::read(table.string(), cov.string());
  const auto reference = [&](Kernel kernel, std::array<double, 6> mean, std::array<double, 6> diag, double cross,
                             Moment flat, Moment cubic) {
    const Reconstruction model(data, {2, 2, .65, kernel});
    s.require("only linear anisotropic distances", model.size() == 12);
    const auto p = model.local(1.);
    for (std::size_t i = 0; i < 6; ++i) {
      s.check("DESI block Cholesky mean", p.mean[i] - mean[i], 3e-10);
      s.check("DESI block Cholesky marginal variance", p.covariance(i, i) - diag[i], 3e-10);
    }
    s.check("DESI anchor correlation", p.covariance(2, 5) - cross, 2e-11);
    const auto tests = consistency(p);
    s.check("DESI linear mean", tests.flat.mean - flat.mean, 2e-11);
    s.check("DESI linear variance", tests.flat.variance - flat.variance, 2e-11);
    s.check("DESI cubic mean", tests.homogeneous.mean - cubic.mean, 1e-7);
    s.check("DESI cubic variance", tests.homogeneous.variance / cubic.variance - 1, 1e-10);
  };
  reference(Kernel::gaussian,
            {22.65830311938209, 16.567396201427066, -6.063540655555603, 16.927480096813586, -8.837399024855879,
             28.91841454800752},
            {.022375050013332398, .3506574383549726, 9.012270520817124, .030851348834485655, .3990831298895247,
             1.3491609367154749},
            -.45785782539984216, {-.36008389538652, .39957968823752166}, {1192.4000718280504, 1366059.8692172226});
  reference(Kernel::matern52,
            {22.69340803909436, 16.81284076050147, -10.46657012872367, 17.024259471281034, -8.683829467761012,
             29.39320950396982},
            {.03783637788230898, 2.6246128293638984, 307.5773430143762, .04786151620153491, 2.619970953231237,
             2.1170086718897196},
            .1126402137888271, {-.211418710779565, 2.7102446435833296}, {-657.9928670051795, 47110980.29714919});
}
#endif
} // namespace
int main() {
  Suite s;
  exact(s);
  process(s, Kernel::gaussian);
  process(s, Kernel::matern52);
#ifdef SCIENCE_DATA
  desi(s);
#endif
  return s.done();
}
