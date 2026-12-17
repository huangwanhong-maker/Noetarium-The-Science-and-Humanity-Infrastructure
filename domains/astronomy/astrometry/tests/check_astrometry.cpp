#include <astronomy/astrometry/scans.hpp>
#include <calx/verification/check.hpp>

#include <limits>
#include <numbers>
#include <vector>

using namespace astronomy::astrometry;
using std::numbers::pi;
constexpr double year = 31557600, mas = pi / 648000000;

template<class F> bool refuses(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

int main() {
  calx::verification::Suite s;
  const Direction pole{0.41, pi / 2}, centre{2 * pi - 0.003, 0.8};
  s.check("TAN equator", project({0, 0}, {pi / 4, 0}).east - 1, 2e-15);
  s.check("TAN polar meridian", project(pole, {pole.ra, pi / 4}).north + 1, 2e-15);
  const Direction wrapped{0.01, 0.79};
  const auto sky = unproject(centre, project(centre, wrapped));
  s.check("RA wraps at the meridian", sky.ra - wrapped.ra, 2e-15);
  s.check("declination round trip", sky.dec - wrapped.dec, 2e-15);
  s.require("horizon refused", refuses([] { project({0, 0}, {pi / 2, 0}); }));
  s.require("far hemisphere refused", refuses([] { project({0, 0}, {pi, 0}); }));
  s.require("invalid declination refused", refuses([] { project({0, 1.7}, {0, 0}); }));

  // A reflected, sheared image crossing RA zero. One object is withheld.
  const auto truth = [&](Pixel p) {
    return unproject(centre, {0.006 - 5e-6 * p.x + 1e-7 * p.y, -0.004 + 8e-7 * p.x + 5e-6 * p.y});
  };
  std::vector<Match> refs;
  for (Pixel p : {Pixel{100, 400}, {70, 1000}, {1200, 20}, {880, 900}, {10, 30}})
    refs.push_back({p, truth(p), mas * (1 + p.x / 200)});
  const Plate plate = fit_plate(centre, refs);
  const Pixel target{277.4, 454.8};
  const auto found = plate.detector(truth(target));
  s.check("unseen object in pixels", std::hypot(found.x - target.x, found.y - target.y), 2e-9);
  const auto error = project(truth(target), plate.sky(target));
  s.check("unseen object on the sky", std::hypot(error.east, error.north), 2e-15);
  s.require("plate degrees of freedom and variances", plate.degrees_of_freedom == 4 && plate.covariance(0, 0) > 0);
  for (auto& r : refs) r.pixel.y = 4 * r.pixel.x + 3;
  s.require("collinear references refused", refuses([&] { fit_plate(centre, refs); }));

  const auto par = parallax_factors({pi / 2, pi / 4}, {au_m, au_m, -au_m});
  s.check("observer displaced in x", par.east - 1, 1e-15);
  s.check("observer displaced in y and z", par.north - std::sqrt(2.0), 1e-15);

  // Pair opposite parallax factors at each epoch. Their orthogonality to
  // position and proper motion gives an independent covariance calculation.
  std::vector<Scan> single;
  for (int t : {-1, 1})
    for (double angle : {0.0, pi / 2})
      for (int sign : {-1, 1}) {
        const double x = 2 + 5 * t - 0.3 * sign, y = -1 + 7 * t - 0.3 * sign;
        single.push_back({t * year, angle, {double(sign), double(sign)}, (angle == 0 ? y : x) * mas, 0.2 * mas});
      }
  const auto a = fit_scans(single);
  s.check("signed parallax", a.parallax / mas + 0.3, 1e-13);
  s.check("parallax variance", a.covariance(4, 4) / (mas * mas) - 0.04 / 8, 1e-15);
  s.check("position variance", a.covariance(0, 0) / (mas * mas) - 0.04 / 4, 1e-15);
  s.check("motion variance after rescaling", a.covariance(2, 2) * year * year / (mas * mas) - 0.04 / 4, 1e-15);
  s.check("proper motion north in mas/yr", a.proper_motion.north * year / mas - 7, 1e-12);
  s.require("single star model", a.degrees_of_freedom == 3 && !a.orbit);
  single[0].offset += 0.2 * mas;
  s.check("one displaced scan has residual chi squared 1 - leverage", fit_scans(single).chi_squared - 0.375, 1e-12);
  single[0].sigma = 0;
  s.require("zero uncertainty refused", refuses([&] { fit_scans(single); }));

  // Specify eccentric anomaly and compute time in the forward direction.
  // The observer's circular motion makes a one-year circular trial degenerate.
  const OrbitTrial orbit{1.71 * year, 0.42, 0.12 * year};
  std::vector<Scan> binary;
  for (int k = -60; k < 60; ++k) {
    const double E = k * 0.185, e = orbit.eccentricity;
    const double t = orbit.periastron_time + orbit.period * (E - e * std::sin(E)) / (2 * pi);
    const double phase = 2 * pi * t / year, angle = 0.97 * k;
    const double px = std::cos(phase), py = 0.6 * std::sin(phase);
    const double east = 3 + 11 * t / year + 4 * px - 1.5 * std::sqrt(1 - e * e) * std::sin(E);
    const double north = 2 - 5 * t / year + 4 * py + 3 * (std::cos(E) - e);
    binary.push_back({t, angle, {px, py}, mas * (east * std::sin(angle) + north * std::cos(angle)), mas * (0.08 + 0.01 * (k % 5))});
  }
  const OrbitTrial annual{year, 0, 0};
  const std::array trials{annual, OrbitTrial{1.9 * year, 0.42, orbit.periastron_time}, orbit, OrbitTrial{orbit.period, 0, 0}};
  const auto search = search_orbit(binary, trials);
  const auto& best = search.best;
  s.require("annual degeneracy reported", search.degenerate_trials == 1);
  s.require("correct period selected", search.trial.period == orbit.period && search.delta_chi_squared > 1000);
  s.check("profile residual", best.chi_squared, 1e-20);
  s.check("joint parallax", best.parallax / mas - 4, 1e-12);
  s.check("photocentre semimajor axis", best.orbit->semimajor_axis() / mas - 3, 1e-12);
  s.check("retrograde inclination", best.orbit->inclination() - 2 * pi / 3, 1e-12);
  s.check("conditional position", best.position.east / mas - 3, 1e-12);
  s.require("no identifiable trial", refuses([&] { search_orbit(binary, std::array{annual}); }));
  s.require("hyperbolic orbit refused", refuses([&] { fit_scans(binary, OrbitTrial{year, 1.1, 0}); }));
  for (auto& row : binary) row.angle = 0;
  s.require("unmeasured axis refused", refuses([&] { fit_scans(binary); }));
  binary.front().offset = std::numeric_limits<double>::quiet_NaN();
  s.require("non-finite observation refused", refuses([&] { fit_scans(binary); }));
  return s.done();
}
