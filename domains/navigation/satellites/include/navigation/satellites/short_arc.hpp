// Systematic ranging for short optical tracks. The grid retains distinct distance and radial
// velocity hypotheses. Four transverse coordinates are fitted separately at each grid point.
// See satellites/short_arc.md for the interpretation of the profile weights.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <vector>
#include <calx/solvers/systems.hpp>
#include <physis/mechanics/two_body.hpp>

namespace navigation::satellites {

struct OpticalSample {
  double time;  // seconds, any common epoch
  physis::mechanics::Vec3 observer, sight;  // inertial position, measured direction
  double sigma;  // one tangent coordinate in radians
};

struct RangeCell {
  double range, rate;  // relative to the first observer at the first epoch
  double prior = 1;    // cell mass including any nonuniform grid volume
};

struct ArcHypothesis {
  RangeCell cell;
  physis::mechanics::Vec3 position, velocity;
  double deviance, weight;  // twice negative log likelihood up to a constant, normalised profile weight
};

struct OpticalArc {
  double epoch, last, gm, degrees_of_freedom;  // zero degrees selects Gaussian noise
  std::vector<ArcHypothesis> hypotheses;
  std::size_t rejected = 0;
  const ArcHypothesis& best() const {
    if (hypotheses.empty()) throw std::domain_error("empty optical arc");
    return *std::max_element(hypotheses.begin(), hypotheses.end(), [](const auto& a, const auto& b) { return a.weight < b.weight; });
  }
};

namespace ranging_detail {
using namespace physis::geometry::operators;
using physis::mechanics::Vec3;
using physis::mechanics::norm;
using physis::mechanics::dot;
using physis::mechanics::cross;

inline Vec3 unit(const Vec3& r) {
  const double d = norm(r);
  if (!(d > 0 && std::isfinite(d))) throw std::invalid_argument("undefined optical direction");
  return (1 / d) * r;
}

struct Tangent {
  Vec3 sight, p, q;
  explicit Tangent(const OpticalSample& sample) {
    if (!(std::isfinite(sample.time) && std::isfinite(norm(sample.observer)) &&
          std::isfinite(sample.sigma) && sample.sigma > 0))
      throw std::invalid_argument("invalid optical sample");
    sight = ranging_detail::unit(sample.sight);
    p = ranging_detail::unit(cross(std::abs(sight[2]) < 0.8 ? Vec3{0,0,1} : Vec3{1,0,0}, sight));
    q = cross(sight, p);
  }
  // Logarithmic map on the unit sphere. The residual norm is the great-circle error.
  std::array<double, 2> residual(const Vec3& r, double sigma, double nu) const {
    const double x = dot(r,p), y = dot(r,q), z = dot(r,sight), d = std::hypot(x,y);
    if (!std::isfinite(d) || !std::isfinite(z) || (d == 0 && z <= 0)) return {INFINITY, INFINITY};
    if (d == 0) return {};
    const double deviation = std::atan2(d,z) / sigma;
    const double scaled = nu == 0 ? deviation : std::sqrt((nu + 2) * std::log1p(deviation * deviation / nu));
    return {scaled * (x / d), scaled * (y / d)};
  }
};
}  // namespace ranging_detail

inline OpticalArc systematic_ranging(std::span<const OpticalSample> track, const physis::mechanics::Vec3& observer_velocity,
                                     double gm, std::span<const RangeCell> grid, double student_nu = 0) {
  using namespace physis::geometry::operators;
  namespace pm = physis::mechanics;
  if (!(gm > 0 && std::isfinite(gm) && std::isfinite(pm::norm(observer_velocity)) &&
        student_nu >= 0 && std::isfinite(student_nu)) || track.size() < 3 || grid.empty())
    throw std::invalid_argument("systematic_ranging needs a valid GM, noise model, grid and at least three samples");
  std::vector<ranging_detail::Tangent> basis;
  for (std::size_t k = 0; k < track.size(); ++k) {
    if (k && track[k].time <= track[k-1].time) throw std::invalid_argument("optical epochs must increase");
    basis.emplace_back(track[k]);
  }
  OpticalArc result{track.front().time, track.back().time, gm, student_nu, {}};
  const double span = result.last - result.epoch;
  const auto& base = basis.front();
  double best = -std::numeric_limits<double>::infinity();
  for (const auto& cell : grid) {
    if (!(cell.range > 0 && std::isfinite(cell.range) && std::isfinite(cell.rate) &&
          cell.prior >= 0 && std::isfinite(cell.prior))) throw std::invalid_argument("invalid ranging cell");
    if (cell.prior == 0) { ++result.rejected; continue; }
    auto state = [&](const std::vector<double>& u) {
      const auto r = ranging_detail::unit(base.sight + u[0] * base.p + u[1] * base.q);
      const auto transverse = u[2] * base.p + u[3] * base.q;
      const auto v = cell.rate * r + (cell.range / span) * (transverse - pm::dot(transverse,r) * r);
      return std::array{track.front().observer + cell.range * r, observer_velocity + v};
    };
    auto residuals = [&](const std::vector<double>& u) {
      std::vector<double> errors;
      const auto [r,v] = state(u);
      for (std::size_t k = 0; k < track.size(); ++k) {
        const auto& s = track[k];
        const auto y = pm::propagate(r,v,s.time - result.epoch,gm)[0] - s.observer;
        const auto z = basis[k].residual(y,s.sigma,student_nu);
        errors.insert(errors.end(), z.begin(), z.end());
      }
      return errors;
    };
    const std::vector<double> seed{0,0,pm::dot(basis.back().sight,base.p),pm::dot(basis.back().sight,base.q)};
    const auto fit = calx::solvers::levenberg_marquardt(residuals,seed);
    if (!fit.converged || !std::isfinite(fit.cost)) { ++result.rejected; continue; }
    const auto [r,v] = state(fit.x);
    const double logweight = std::log(cell.prior) - fit.cost;
    result.hypotheses.push_back({cell,r,v,2*fit.cost,logweight});
    best = std::max(best, logweight);
  }
  if (result.hypotheses.empty()) throw std::domain_error("no optical hypothesis converged");
  double sum = 0;
  for (auto& h : result.hypotheses) sum += h.weight = std::exp(h.weight - best);
  for (auto& h : result.hypotheses) h.weight /= sum;
  return result;
}

struct ArcValidation {
  double angular_rms;  // great-circle RMS in radians for highest-weight training hypothesis
  double log_score;    // log of joint predictive density on the tangent planes in rad^−2 per observation
  std::vector<double> hypothesis_rms;
};

// Evaluate a strictly later track without updating the fit. One latent orbit explains all future points.
inline ArcValidation score_followup(const OpticalArc& fit, std::span<const OpticalSample> later) {
  using namespace physis::geometry::operators;
  namespace pm = physis::mechanics;
  if (later.empty()) throw std::invalid_argument("no optical follow-up");
  const auto& chosen = fit.best();
  std::vector<ranging_detail::Tangent> basis;
  double previous = fit.last;
  for (const auto& s : later) {
    if (s.time <= previous) throw std::invalid_argument("follow-up must be after training and increasing");
    basis.emplace_back(s);
    previous = s.time;
  }
  ArcValidation score{};
  double peak = -std::numeric_limits<double>::infinity();
  std::vector<double> logs;
  for (const auto& h : fit.hypotheses) {
    double rms = 0, logp = std::log(h.weight);
    for (std::size_t k = 0; k < later.size(); ++k) {
      const auto& s = later[k];
      const auto r = pm::propagate(h.position,h.velocity,s.time - fit.epoch,fit.gm)[0] - s.observer;
      const auto z = basis[k].residual(r,s.sigma,fit.degrees_of_freedom);
      const double a = std::atan2(pm::norm(pm::cross(r,basis[k].sight)),pm::dot(r,basis[k].sight));
      rms += a*a;
      logp -= std::log(2 * std::numbers::pi) + 2 * std::log(s.sigma) + 0.5 * (z[0]*z[0] + z[1]*z[1]);
    }
    score.hypothesis_rms.push_back(std::sqrt(rms / later.size()));
    if (&h == &chosen) score.angular_rms = score.hypothesis_rms.back();
    logs.push_back(logp);
    peak = std::max(peak, logp);
  }
  double sum = 0;
  if (std::isfinite(peak)) for (double x : logs) sum += std::exp(x - peak);
  score.log_score = sum > 0 ? peak + std::log(sum) : peak;
  return score;
}

}  // namespace navigation::satellites
