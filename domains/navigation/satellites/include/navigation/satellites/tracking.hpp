// An orbit found from what stations on the ground measure (decision 0254 of the infrastructure).
//
// A station measures the range, its rate, the azimuth and the elevation of a satellite, instantaneous here: the light's travel and the air's delay are to be taken out first. The state at the epoch that best explains a whole record is found by least squares through
// the forces' own transition matrix (tyche's batch; Tapley, Schutz and Born 2004, Statistical Orbit Determination, ch. 4), with its covariance, which says how well the record places the orbit if the forces are right: what they leave out is not in it.
//
// Checks: tests/check_satellites.cpp.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <geodesy/figure/local.hpp>
#include <navigation/satellites/forces.hpp>
#include <tyche/assimilation/filters.hpp>

namespace navigation::satellites {

enum class Measure { range, range_rate, azimuth, elevation };
struct Observation { double time = 0; std::size_t station = 0; Measure kind = Measure::range; double value = 0, sigma = 1; };  // m, m/s, rad

// What a station at rest on the Earth measures of a state in the GCRS; the rotation is GCRS → ITRS.
template <class T>
inline T measured(Measure kind, const std::array<T, 6>& s, const geodesy::figure::Place& place, const Mat3& R) {
  using std::atan2;
  using std::sqrt;
  const double w = EARTH.rotation;
  std::array<T, 3> r, v;
  for (std::size_t i = 0; i < 3; i++) {
    r[i] = R[i][0] * s[0] + R[i][1] * s[1] + R[i][2] * s[2] - place.origin[i];
    v[i] = R[i][0] * s[3] + R[i][1] * s[4] + R[i][2] * s[5];
  }
  // In the turning frame.
  v[0] = v[0] + w * (r[1] + place.origin[1]), v[1] = v[1] - w * (r[0] + place.origin[0]);
  const T range = sqrt(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]);
  if (kind == Measure::range) return range;
  if (kind == Measure::range_rate) return (r[0] * v[0] + r[1] * v[1] + r[2] * v[2]) / range;
  std::array<T, 3> e;
  for (std::size_t i = 0; i < 3; i++) e[i] = place.to_enu[i][0] * r[0] + place.to_enu[i][1] * r[1] + place.to_enu[i][2] * r[2];
  if (kind == Measure::azimuth) return atan2(e[0], e[1]);
  return atan2(e[2], sqrt(e[0] * e[0] + e[1] * e[1]));
}

struct OrbitFit { State state{}; calx::linalg::Matrix covariance; std::vector<double> residuals; double chi2 = 0; std::size_t degrees = 0; bool converged = false; };  // residuals over their sigmas

// Observations in the order of time, at or after the epoch; the Earth's rotation in the forces.
inline OrbitFit fit_orbit(const Forces& forces, const State& guess, const std::vector<geodesy::figure::Place>& stations, const std::vector<Observation>& seen, const tyche::assimilation::Normal* prior = nullptr,
                          const physis::dynamics::FlowOptions& o = {1e-4, 1e-11}) {
  if (!forces.rotation) throw std::invalid_argument("navigation::satellites::fit_orbit: the forces need the Earth's rotation");
  if (!std::is_sorted(seen.begin(), seen.end(), [](const auto& a, const auto& b) { return a.time < b.time; })) throw std::invalid_argument("navigation::satellites::fit_orbit: observations in the order of time");
  using calx::differentiation::value;
  auto state_of = [](const std::vector<double>& x) { State s; std::copy(x.begin(), x.end(), s.begin()); return s; };
  auto difference = [](const Observation& z, double y) { const double d = z.value - y; return (z.kind == Measure::azimuth ? std::remainder(d, 2 * std::numbers::pi) : d) / z.sigma; };
  std::vector<double> times;
  for (const auto& z : seen) times.push_back(z.time);
  auto residuals = [&](const std::vector<double>& x) {
    std::vector<double> r(seen.size());
    physis::dynamics::flow_through<6>(forces, 0, state_of(x), times, [&](std::size_t k, double t, const State& s) {
      r[k] = difference(seen[k], measured<double>(seen[k].kind, s, stations.at(seen[k].station), forces.rotation->at(t).matrix()));
    }, o);
    return r;
  };
  auto jacobian = [&](const std::vector<double>& x) {
    calx::linalg::Rectangular J(seen.size(), 6);
    physis::dynamics::Transition<6> p;
    p.x = state_of(x);
    for (std::size_t k = 0; k < seen.size(); k++) {
      const auto& z = seen[k];
      if (z.time > p.t) {
        const auto q = physis::dynamics::transition<6>(forces, p.t, p.x, z.time, o);
        p.phi = physis::dynamics::multiply<6>(q.phi, p.phi), p.x = q.x, p.t = z.time;
      }
      const auto y = measured(z.kind, calx::differentiation::variables<6, 1>(p.x), stations.at(z.station), forces.rotation->at(z.time).matrix());
      for (std::size_t j = 0; j < 6; j++) {
        double d = 0;
        for (std::size_t i = 0; i < 6; i++) d += y.d[i] * p.phi[i][j];
        J(k, j) = -d / z.sigma;
      }
    }
    return J;
  };
  const auto b = tyche::assimilation::batch(residuals, jacobian, std::vector<double>(guess.begin(), guess.end()), {1e3, 1e3, 1e3, 1, 1, 1}, prior);
  OrbitFit f;
  f.state = state_of(b.state), f.covariance = b.covariance, f.residuals = residuals(b.state), f.chi2 = b.chi2, f.degrees = b.degrees, f.converged = b.converged;
  return f;
}

}  // namespace navigation::satellites
