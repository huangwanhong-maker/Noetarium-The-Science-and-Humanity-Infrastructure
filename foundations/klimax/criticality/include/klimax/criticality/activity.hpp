// Finite continuous-time contact process on a ring. A state is a bit mask.
// Dihedral orbits are strongly lumpable. Keep the zero orbit for indexing
// but propagate the killed operator on all other orbits.
#pragma once
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <numeric>
#include <span>
#include <stdexcept>
#include <vector>

namespace klimax::criticality::activity {

using Mask = std::uint32_t;
using Law = std::vector<double>;

struct Edge {
  std::size_t to;
  unsigned loss, contact; // rate = loss + lambda * contact / 2
  double rate(double lambda) const { return loss + .5 * lambda * contact; }
};

struct Orbit {
  Mask representative;
  unsigned multiplicity, occupied, contacts;
  std::vector<Edge> edges;
  double exit_rate(double lambda) const { return occupied + .5 * lambda * contacts; }
};

class Ring {
  unsigned length_;
  std::vector<std::size_t> index_;
  std::vector<Orbit> orbits_;

public:
  explicit Ring(unsigned length) : length_(length) {
    if (length < 3 || length > 20) throw std::invalid_argument("expected a ring with 3 to 20 sites");
    const Mask limit = Mask(1) << length;
    const auto unset = std::numeric_limits<std::size_t>::max();
    index_.assign(limit, unset);
    for (Mask word = 0; word < limit; ++word)
      if (index_[word] == unset) {
        const auto label = orbits_.size();
        Orbit orbit{word, 0, unsigned(std::popcount(word)), 0, {}};
        Mask reflected = 0;
        for (unsigned k = 0; k < length; ++k)
          reflected |= ((word >> k) & 1) << (length - 1 - k);
        for (auto image : {word, reflected})
          for (unsigned k = 0; k < length; ++k) {
            const Mask rotated = ((image << k) | (image >> (length - k))) & (limit - 1);
            if (index_[rotated] == unset) {
              index_[rotated] = label;
              ++orbit.multiplicity;
            }
          }
        orbits_.push_back(orbit);
      }
    for (auto& o : orbits_) {
      const auto word = o.representative;
      for (unsigned k = 0; k < length; ++k) {
        const unsigned loss = (word >> k) & 1;
        const unsigned contact =
            loss ? 0 : ((word >> ((k + length - 1) % length)) & 1) + ((word >> ((k + 1) % length)) & 1);
        if (!loss && !contact) continue;
        o.contacts += contact;
        const auto destination = index_[word ^ (Mask(1) << k)];
        auto edge = std::find_if(o.edges.begin(), o.edges.end(), [&](Edge e) { return e.to == destination; });
        if (edge == o.edges.end())
          o.edges.push_back({destination, loss, contact});
        else {
          edge->loss += loss;
          edge->contact += contact;
        }
      }
    }
  }
  unsigned length() const { return length_; }
  std::size_t size() const { return orbits_.size(); }
  const Orbit& operator[](std::size_t i) const { return orbits_.at(i); }
  std::size_t index(Mask word) const { return index_.at(word); }
  Law start(Mask word) const {
    if (!word) throw std::invalid_argument("initial state must be active");
    Law p(size());
    p[index(word)] = 1;
    return p;
  }
};

namespace detail {
inline void check(double lambda) {
  if (!(lambda >= 0 && std::isfinite(lambda))) throw std::invalid_argument("invalid activation rate");
}
inline void law(const Ring& ring, std::span<const double> p) {
  if (p.size() != ring.size() || p[0] != 0) throw std::invalid_argument("expected a conditional orbit law");
  long double sum = 0;
  for (auto v : p) {
    if (!(v >= 0 && std::isfinite(v))) throw std::invalid_argument("invalid orbit mass");
    sum += v;
  }
  if (std::abs(sum - 1) > 1e-10) throw std::invalid_argument("orbit masses must sum to one");
}

inline double normalize(Law& p) {
  const double total = double(std::accumulate(p.begin(), p.end(), 0.L));
  if (!(total > 0 && std::isfinite(total))) throw std::runtime_error("unresolved active mass");
  for (auto& v : p)
    v /= total;
  return total;
}

inline void incoming(const Ring& ring, double lambda, std::span<const double> p, Law& next) {
  std::fill(next.begin(), next.end(), 0.);
  for (std::size_t i = 1; i < ring.size(); ++i)
    for (auto e : ring[i].edges)
      if (e.to) next[e.to] += p[i] * e.rate(lambda);
}
} // namespace detail

struct Observables {
  Law counts; // conditional mass for each number of active sites
  double density;
  double scaled_variance; // variance of count divided by length
  double moment_ratio;    // second count moment / squared first
  double hazard;          // instantaneous extinction rate
};

inline Observables observe(const Ring& ring, std::span<const double> p) {
  detail::law(ring, p);
  Law counts(ring.length() + 1);
  for (std::size_t i = 1; i < ring.size(); ++i)
    counts[ring[i].occupied] += p[i];
  long double m = 0, m2 = 0, variance = 0;
  for (std::size_t k = 1; k < counts.size(); ++k) {
    m += k * counts[k];
    m2 += k * k * counts[k];
  }
  for (std::size_t k = 1; k < counts.size(); ++k)
    variance += (k - m) * (k - m) * counts[k];
  const double hazard = counts[1];
  return {std::move(counts), double(m / ring.length()), double(variance / ring.length()), double(m2 / (m * m)), hazard};
}

struct Options {
  double tolerance = 1e-12;
  std::size_t max_iterations = 50000;
};
struct Quasistationary {
  Law probabilities;
  Observables observables;
  double lifetime;
  double residual; // L1 norm of q Q + hazard q
  std::size_t iterations;
};

inline Quasistationary conditioned(const Ring& ring, double lambda, Options options = {}) {
  detail::check(lambda);
  if (!(options.tolerance > 0 && options.tolerance < 1 && options.max_iterations > 0))
    throw std::invalid_argument("invalid conditional iteration settings");
  const auto n = ring.size(), single = ring.index(1);
  Law p(n), incoming(n);
  if (lambda == 0) {
    p[single] = 1;
    auto obs = observe(ring, p);
    return {std::move(p), std::move(obs), 1., 0., 0};
  }
  // Initial mass proportional to orbit size (uniform over active words).
  for (std::size_t i = 1; i < n; ++i)
    p[i] = ring[i].multiplicity;
  detail::normalize(p);
  for (std::size_t iteration = 0; iteration < options.max_iterations; ++iteration) {
    detail::incoming(ring, lambda, p, incoming);
    const auto hazard = p[single];
    long double residual = 0;
    double local = 0;
    for (std::size_t i = 1; i < n; ++i) {
      const auto denom = ring[i].exit_rate(lambda) - hazard;
      if (!(denom > 0 && std::isfinite(denom))) throw std::runtime_error("unresolved conditional diagonal");
      const double error = std::abs(incoming[i] - denom * p[i]);
      residual += error;
      if (i == single) local = error / std::max(hazard, std::numeric_limits<double>::min());
      incoming[i] /= denom;
    }
    if (residual <= options.tolerance && local <= 10 * options.tolerance) {
      auto obs = observe(ring, p);
      const auto lifetime = 1. / hazard;
      if (!std::isfinite(lifetime)) throw std::runtime_error("unresolved extinction rate");
      return {std::move(p), std::move(obs), lifetime, double(residual), iteration};
    }
    // Damping breaks the parity alternation of the embedded jump chain.
    for (std::size_t i = 1; i < n; ++i)
      p[i] = .25 * p[i] + .75 * incoming[i];
    detail::normalize(p);
  }
  throw std::runtime_error("conditional iteration limit");
}

struct Interior {
  Law survival_weight; // positive right eigenvector h, normalized so q h = 1
  Law probabilities;   // long-run occupation along paths conditioned far into the future
  double residual;     // max relative-coordinate right eigenvector defect
  double density;
  double activation;

  // Off-diagonal rate of one edge in the process conditioned never to die.
  double rate(std::size_t from, Edge edge) const {
    if (!from) throw std::invalid_argument("zero state has no conditioned dynamics");
    return edge.rate(activation) * survival_weight.at(edge.to) / survival_weight.at(from);
  }
};

inline Interior interior(const Ring& ring, double lambda, const Quasistationary& solution) {
  detail::check(lambda);
  const auto& q = solution.probabilities;
  detail::law(ring, q);
  // Contact-process self-duality. The unnormalized h(S) is the chance that
  // a quasi-stationary configuration intersects S. Use the subset zeta
  // transform of the word probabilities to query the complement event.
  const Mask count = Mask(1) << ring.length();
  Law subset(count);
  for (Mask word = 1; word < count; ++word) {
    auto i = ring.index(word);
    subset[word] = q[i] / ring[i].multiplicity;
  }
  for (Mask bit = 1; bit < count; bit <<= 1)
    for (Mask word = 0; word < count; ++word)
      if (word & bit) subset[word] += subset[word ^ bit];
  Law h(ring.size()), occupation(ring.size());
  for (std::size_t i = 1; i < ring.size(); ++i) {
    h[i] = subset.back() - subset[(count - 1) ^ ring[i].representative];
    if (!(h[i] > 0)) throw std::runtime_error("unresolved survival weight");
    occupation[i] = q[i] * h[i];
  }
  const double scale = detail::normalize(occupation);
  for (auto& v : h)
    v /= scale;
  const auto hazard = q[ring.index(1)];
  double residual = 0;
  for (std::size_t i = 1; i < ring.size(); ++i) {
    long double incoming = 0;
    for (auto e : ring[i].edges)
      incoming += e.rate(lambda) * h[e.to];
    residual = std::max(residual, double(std::abs(incoming / h[i] - ring[i].exit_rate(lambda) + hazard)));
  }
  if (!(residual <= 1e-8)) throw std::runtime_error("survival weights disagree with generator");
  const auto density = observe(ring, occupation).density;
  return {std::move(h), std::move(occupation), residual, density, lambda};
}

struct Evolution {
  Law conditional;
  double log_survival;
  double extinction_probability;
  double omitted_bound; // sum of upper limits on absolute omitted Poisson mass
  std::size_t steps;
};

// Uniformize the full generator including the absorbing state inside each
// chunk. Restart on survivors to maintain resolution even at long times.
inline Evolution advance(const Ring& ring, double lambda, Law p, double time, std::size_t max_chunks = 100000) {
  detail::check(lambda);
  detail::law(ring, p);
  if (!(time >= 0 && std::isfinite(time))) throw std::invalid_argument("invalid time");
  if (time == 0) return {std::move(p), 0, 0, 0, 0};
  double clock = 0;
  for (std::size_t i = 1; i < ring.size(); ++i)
    clock = std::max(clock, ring[i].exit_rate(lambda));
  const auto chunks = std::max(1., std::ceil(clock * time / 16));
  if (!(chunks <= max_chunks && chunks < double(std::numeric_limits<std::size_t>::max())))
    throw std::length_error("activity evolution exceeds uniformization budget");
  const auto mu = time * clock / chunks;
  long double log_survival = 0, omitted = 0;
  std::size_t steps = 0;
  Law v(ring.size()), next(ring.size()), out(ring.size());
  for (std::size_t chunk = 0; chunk < std::size_t(chunks); ++chunk) {
    v = p;
    double weight = std::exp(-mu);
    for (std::size_t i = 0; i < ring.size(); ++i)
      out[i] = weight * v[i];
    for (unsigned k = 1;; ++k) {
      std::fill(next.begin(), next.end(), 0.);
      next[0] = v[0];
      for (std::size_t i = 1; i < ring.size(); ++i) {
        const auto& o = ring[i];
        const auto mass = v[i] / clock;
        next[i] += mass * (clock - o.exit_rate(lambda));
        for (auto e : o.edges)
          next[e.to] += mass * e.rate(lambda);
      }
      v.swap(next);
      weight *= mu / k;
      for (std::size_t i = 0; i < ring.size(); ++i)
        out[i] += weight * v[i];
      ++steps;
      if (k + 1 > mu) {
        const auto bound = weight * mu / (k + 1) / (1 - mu / (k + 2));
        if (bound < 1e-20) {
          omitted += bound;
          break;
        }
      }
    }
    const double dead = out[0];
    out[0] = 0.;
    const double alive = detail::normalize(out);
    log_survival += -std::log1p(dead / alive);
    p.swap(out);
  }
  return {std::move(p), double(log_survival), double(-std::expm1(log_survival)), double(omitted), steps};
}

struct Crossing {
  double lambda, ratio;
  double density_exponent;   // beta / nu_perp
  double dynamical_exponent; // z
  double inverse_nu;
  double width;
};

// Adjacent-size crossing of E[n^2]/E[n]^2 at fixed ring geometry.
// Central differences estimate the two slopes at the same lambda.
inline Crossing crossing(const Ring& small, const Ring& large, double left, double right, double rate_step = 1e-4,
                         double tolerance = 1e-7) {
  detail::check(left);
  detail::check(right);
  if (!(small.length() < large.length() && left < right && rate_step > 0 && rate_step < left && tolerance > 0 &&
        tolerance < right - left))
    throw std::invalid_argument("invalid crossing bracket");
  auto ratio = [](const Ring& r, double rate) { return conditioned(r, rate).observables.moment_ratio; };
  auto difference = [&](double rate) { return ratio(small, rate) - ratio(large, rate); };
  const auto a = difference(left), b = difference(right);
  if (a == 0)
    right = left;
  else if (b == 0)
    left = right;
  else if (std::signbit(a) == std::signbit(b))
    throw std::invalid_argument("moment ratio crossing not bracketed");
  while (right - left > tolerance) {
    double mid = std::midpoint(left, right);
    if (mid == left || mid == right) throw std::runtime_error("crossing precision exhausted");
    auto diff = difference(mid);
    if (!diff) {
      left = right = mid;
      break;
    }
    if (std::signbit(diff) == std::signbit(a))
      left = mid;
    else
      right = mid;
  }
  const auto root = std::midpoint(left, right);
  const auto s = conditioned(small, root), l = conditioned(large, root);
  auto slope = [&](const Ring& r) { return (ratio(r, root + rate_step) - ratio(r, root - rate_step)) / (2 * rate_step); };
  const double slope_ratio = slope(large) / slope(small);
  if (!(slope_ratio > 0 && std::isfinite(slope_ratio))) throw std::runtime_error("incompatible slopes");
  const double divisor = std::log(double(large.length()) / small.length());
  return {root,
          .5 * (s.observables.moment_ratio + l.observables.moment_ratio),
          std::log(s.observables.density / l.observables.density) / divisor,
          (std::log(l.lifetime) - std::log(s.lifetime)) / divisor,
          std::log(slope_ratio) / divisor,
          right - left};
}

} // namespace klimax::criticality::activity
