#include <astronomy/astrometry/space_motion.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <numbers>

using namespace astronomy::astrometry;
constexpr double pc = au_m * 648000 / std::numbers::pi;
constexpr double mas = au_m / (1000 * pc);
constexpr double year = 31557600;

int main() {
  calx::verification::Suite s;
  // Independent integrations with SciPy quad in x = r/L, in intervals
  // [0,.001,.01,.1,1,10,100], for k = 0,1,2 of x^(2+k) exp(-x-(q-b/x)^2/2).
  struct Example { double q, b, mean, variance; };
  for (const Example e : {Example{-2, 1, 3.7920158836920366, 3.116649342021878},
                          {4, 0.25, 1.8852799766489965, 3.1750301456921797},
                          {4.8, 0.01, 2.9741070186968726, 3.0031826197683635}}) {
    const double L = 1000 * pc / e.b;
    const auto d = distance_moments(e.q * mas, mas, L);
    s.check("distance posterior mean in scale lengths", d.mean / L - e.mean, 1e-10);
    s.check("distance variance in squared scale lengths", d.variance / (L*L) - e.variance, 1e-10);
  }
  const auto weak = distance_moments(0, 1e8 * mas, 1000 * pc);
  // Deliberately extreme b = 1e-12. The distant peak matters only for the
  // second moment. Independent integration on both sides of the minimum.
  const double long_scale = 1e15 * pc;
  const auto two = distance_moments(17.5 * mas, mas, long_scale);
  s.check("variance retains a remote secondary peak",
          two.variance / (long_scale * long_scale * 2.7384526731e-25) - 1, 2e-8);
  s.check("prior limit mean", weak.mean / (1000 * pc) - 3, 1e-10);
  s.check("prior limit variance", weak.variance / std::pow(1000 * pc, 2) - 3, 1e-10);
  const auto precise = distance_moments(10.01 * mas, 0.001 * mas, 1000 * pc, 0.01 * mas);
  s.check("narrow peak with supplied zero point", precise.mean / (100 * pc) - 1, 5e-8);
  s.check("high precision fractional distance error", std::sqrt(precise.variance) / precise.mean - 1e-4, 1e-10);

  // Gaia DR3 source 418551920284673408 in the local small catalogue. The
  // exponential prior here differs from the catalogue's geometric prior.
  const auto gaia = distance_moments(14.090976249252234 * mas, 14.090976249252234 * mas / 28.251026, 1350 * pc);
  s.check("Gaia parallax, against independent integration", gaia.mean / (1350 * pc) - 0.052898811664145624, 2e-12);

  Solution fit{{}, {mas / year, 2 * mas / year}, mas, {}, calx::linalg::Matrix(5), 0, 10};
  auto& C = fit.covariance;
  C(2,2) = C(3,3) = 2 * std::pow(mas / year, 2);
  C(4,4) = mas * mas;
  C(2,4) = C(4,2) = C(4,4) / year;
  // At RA = Dec = 0, the radial, east and north axes are x,y,z. Here
  // the conditional east velocity is exactly one au/year at every distance.
  const auto k = space_motion({0, 0}, fit, -123, 4, 1000 * pc);
  s.check("receding-positive convention", k.velocity[0] + 123, 1e-12);
  s.check("radial velocity variance", k.covariance(3,3) - 16, 1e-12);
  s.check("east velocity with correlated astrometry", k.velocity[1] * year / au_m - 1, 1e-14);
  s.check("mean north velocity", k.velocity[2] * year / au_m - 2 * 2.862746464333055, 1e-10);
  s.check("Schur complement in east variance", k.covariance(4,4) * std::pow(year / au_m, 2) -
          (2.7504051324525634 + std::pow(2.862746464333055, 2)), 1e-10);
  s.check("east velocity uncorrelated with distance", k.covariance(0,4) / (pc * 1000), 1e-10);
  s.check("north motion induces distance-velocity covariance", k.covariance(0,5) / (pc * 1000 * au_m / year) -
          2 * 2.7504051324525634, 1e-10);
  bool refused = false;
  C(2,4) = C(4,2) = 2 * C(4,4) / year;
  try { space_motion({0,0}, fit, 0, 1, pc); } catch (const std::invalid_argument&) { refused = true; }
  s.require("indefinite catalogue covariance refused", refused);
  refused = false;
  try { distance_moments(0, 0, pc); } catch (const std::invalid_argument&) { refused = true; }
  s.require("zero measurement error refused", refused);
  return s.done();
}
