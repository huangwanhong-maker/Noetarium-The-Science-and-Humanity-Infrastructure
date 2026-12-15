// Checks of the grey surface of a star (atmospheres.hpp), with a transit across it (astronomy::transits).
//
// - The Sun's grey surface temperature from its nominal effective temperature, 5772 K (IAU 2015 B3).
// - The grey limb's total() against 2π∫ I μ dμ by quadrature, and a small planet's depth at the centre of the
//   disc against k² π/total().
// - A transit of a planet of k = 0.01, 0.1 and 0.3 across a grey star: the quadratic law fitted to the grey limb
//   (physis's grey_quadratic_limb_law) reproduces its light curve within 1, 20 and 60 parts per million, and
//   Eddington's linear law (u = 3/5) is at least five times further from it.

#include <algorithm>
#include <cmath>
#include <numbers>

#include <astronomy/stars/atmospheres.hpp>
#include <astronomy/transits/light.hpp>
#include <calx/quadrature/gauss_kronrod.hpp>
#include <calx/verification/check.hpp>

namespace as = astronomy::stars;
namespace at = astronomy::transits;

int main() {
  calx::verification::Suite s;
  const as::GreyLimb grey;

  {  // The Sun.
    const double t0 = as::grey_surface_temperature(as::nominal_solar_effective_temperature);
    s.check("atmospheres: the grey Sun's surface is (√3/4)^{1/4} × 5772 K (relative)", t0 / (5772 * std::pow(std::numbers::sqrt3 / 4, 0.25)) - 1, 1e-13);
    s.check("atmospheres: which is 4682.2 K", t0 - 4682.22, 0.01);
  }

  {  // The limb as transits take it.
    const auto f = [&](double mu) { return grey(mu) * 2 * std::numbers::pi * mu; };
    const double total = calx::quadrature::integrate(f, 0, 0.1, 1e-15, 1e-12).value + calx::quadrature::integrate(f, 0.1, 1, 1e-15, 1e-12).value;
    s.check("atmospheres: total() = 4π/(√3 H(1)) is 2π∫ I μ dμ (relative)", grey.total() / total - 1, 1e-12);
    const double k = 0.01;
    s.check("atmospheres: a small planet at the centre takes k² π/total() of the light (relative)", at::light_lost(0, k, grey) / (k * k * std::numbers::pi / grey.total()) - 1, 1e-4);
  }

  {  // A transit across a grey star, and the laws that stand in for its limb.
    const auto fit = physis::radiation::grey_quadratic_limb_law();
    const at::QuadraticLimb quadratic{fit.u1, fit.u2}, eddington{0.6, 0};
    s.require("atmospheres: the fitted quadratic law is physical", quadratic.physical());
    for (auto [k, limit] : {std::pair{0.01, 1e-6}, std::pair{0.1, 2e-5}, std::pair{0.3, 6e-5}}) {
      double to_fit = 0, to_eddington = 0;
      for (int i = 0; i <= 120; ++i) {
        const double z = i * (1 + k) / 110.0, lost = at::light_lost(z, k, grey);
        to_fit = std::max(to_fit, std::fabs(lost - at::light_lost(z, k, quadratic)));
        to_eddington = std::max(to_eddington, std::fabs(lost - at::light_lost(z, k, eddington)));
      }
      s.check("atmospheres: k = " + std::to_string(k).substr(0, 4) + ", the fitted quadratic law's light curve against the grey star's", to_fit, limit);
      s.require("atmospheres: k = " + std::to_string(k).substr(0, 4) + ", Eddington's law at least five times further", to_eddington > 5 * to_fit);
    }
  }

  return s.done();
}
