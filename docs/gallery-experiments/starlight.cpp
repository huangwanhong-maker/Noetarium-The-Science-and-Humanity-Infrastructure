// Plates 28 and 29. Mixed modes of a red giant and an ambiguous astrometric arc.
#include <astronomy/astrometry/orbit_determination.hpp>
#include <astronomy/stars/asteroseismology.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <numbers>
#include <stdexcept>

namespace {
auto csv(const char* path, const char* labels) {
  std::ofstream out(path);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(16) << labels << '\n';
  return out;
}

void check(bool test, const char* message) {
  if (!test) throw std::runtime_error(message);
}

void mixed() {
  using namespace astronomy::stars::asteroseismology;
  constexpr double micro = 1e-6, nano = 1e-9;
  // Same synthetic red giant as in stars/asteroseismology.md. Both proposed
  // rotation profiles have the same core rate and the same unperturbed modes.
  constexpr DipolePattern giant{{98*micro, 9.8*micro, .012}, 79.32, .165, .976};
  constexpr Rotation uniform{120*nano, 120*nano}, differential{120*nano, 20*nano};
  const auto modes = mixed_modes(giant, 79*micro, 124*micro);
  check(modes.size() == 62, "incomplete red giant spectrum");
  auto peaks = csv("mixed.csv", "frequency_uhz,zeta,uniform_nhz,differential_nhz");
  auto gaps = csv("gaps.csv", "midpoint_uhz,ordinary_s,stretched_s");
  for (std::size_t i = 0; i < modes.size(); ++i) {
    const auto& m = modes[i];
    const double a = splitting(m.zeta, uniform), b = splitting(m.zeta, differential);
    check(a > .5*uniform.core_hz && b < .5*differential.core_hz, "invalid two-zone splittings");
    peaks << m.frequency_hz/micro << ',' << m.zeta << ',' << a/nano << ',' << b/nano << '\n';
    if (!i) continue;
    const auto& previous = modes[i-1];
    const double gap = 1/previous.frequency_hz - 1/m.frequency_hz;
    const double stretched = previous.stretched_period_s - m.stretched_period_s;
    check(gap > 0 && gap < stretched && std::abs(stretched - giant.period_spacing_s) < 1e-9,
          "incorrect mixed-mode spacing");
    gaps << .5*(previous.frequency_hz + m.frequency_hz)/micro << ',' << gap << ',' << stretched << '\n';
  }
  auto pressure = csv("pressure.csv", "order,frequency_uhz");
  for (int n = -2; n <= 2; ++n) {
    const auto comb = giant.acoustic;
    const double frequency = comb.reference_hz + comb.separation_hz*(n + .5*comb.curvature*n*n);
    pressure << n << ',' << frequency/micro << '\n';
  }
}

void orbits() {
  using namespace astronomy::astrometry;
  using physis::mechanics::Vec3;
  using physis::mechanics::norm;
  using namespace physis::geometry::operators;
  // Three synthetic directions from astrometry/orbit_determination.md.
  constexpr KeplerModel sun{.000295912208285591, 173.14463267424}; // au, days
  constexpr double t = 15.695759034103222, degrees = 180/std::numbers::pi;
  const std::array<OrbitObservation, 3> arc{{
    {-t, {.9968017063026194, .07991469396917265, 0.},
         {-1.277720589198901, -.5809880082252895}, 1e-6, 1.4e-6, .3},
    {0., {.9393727128473789, .3428978074554513, 0.},
         {-1.147679510645657, -.4135268650430733}, 1e-6, 1.4e-6, .3},
    { t, {.8138784566625339, .5810351605373051, 0.},
         {-1.010958927519079, -.2690456078970426}, 1e-6, 1.4e-6, .3}
  }};
  auto candidates = determine_orbits(sun, arc).solutions;
  check(candidates.size() == 2, "expected two distinct orbits");
  std::sort(candidates.begin(), candidates.end(), [](const OrbitFit& a, const OrbitFit& b) {
    return a.residuals[1].range < b.residuals[1].range;
  });
  check(std::abs(candidates[0].residuals[1].range - .444422) < 1e-6 &&
        std::abs(candidates[1].residuals[1].range - 1.11927) < 1e-5, "unexpected day zero ranges");
  for (const auto& fit : candidates)
    check(fit.chi_squared < 1e-10, "orbit failed to reproduce input bearings");

  auto tracks = csv("branches.csv", "day,observed,branch,observer_x,observer_y,x,y,z,range_au,ra_deg,dec_deg,separation_deg");
  // Include each reception epoch exactly. The track of the body is drawn
  // at emission, so the two positions lie on the same ray at each observation.
  constexpr std::array times{-t, 0., t, 67.};
  for (int section = 0; section < 3; ++section) {
    for (int j = section ? 1 : 0; j <= 100; ++j) {
      const double day = std::lerp(times[section], times[section+1], j/100.);
      const double angle = .35 + std::sqrt(sun.gm)*day;
      const Vec3 observer{std::cos(angle), std::sin(angle), 0.};
      const bool observed = j == 0 || (j == 100 && section < 2);
      const auto near = project_orbit(sun, candidates[0].state, day, observer);
      const auto far = project_orbit(sun, candidates[1].state, day, observer);
      const double separation = 2*degrees*std::asin(.5*norm(near.sight - far.sight));
      if (observed) check(separation < 1e-8, "directions fail to coincide at an observation");
      if (day == 67.) check(separation > 5.3 && separation < 5.4, "unexpected day 67 divergence");
      for (int branch = 0; branch < 2; ++branch) {
        const auto& p = branch ? far : near;
        const Vec3 position = observer + p.range*p.sight;
        tracks << day << ',' << observed << ',' << branch << ',' << observer[0] << ',' << observer[1]
               << ',' << position[0] << ',' << position[1] << ',' << position[2] << ',' << p.range
               << ',' << degrees*p.sky.ra << ',' << degrees*p.sky.dec << ',' << separation << '\n';
      }
    }
  }
}
} // namespace

int main() {
  mixed();
  orbits();
}
