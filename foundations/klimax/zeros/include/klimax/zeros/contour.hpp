// Winding for entire finite sums, with a Taylor bound on each image arc.
// Arithmetic is floating point. The analytic bounds are not interval arithmetic.
#pragma once

#include "transform.hpp"

#include <array>
#include <numbers>

namespace klimax::zeros {

struct Box {
  long double left, right, bottom, top;
};

struct Options {
  long double location = 1e-10L;    // requested maximum disk radius
  long double floor = 1e-13L;       // numerical guard in normalized partition units
  long double minimum_fraction = 0; // overlap check at every evaluation
  std::size_t max_evaluations = 100000;
  std::size_t max_depth = 56;
};

struct Winding {
  std::size_t zeros; // includes multiplicity
  std::size_t segments;
  std::size_t evaluations;
  long double turns;
  long double minimum_fraction;
};

struct Root {
  Complex z;
  long double radius;
  Evaluation at;
  Winding boundary;
  std::size_t evaluations; // including boundary count and any subdivisions
  long double minimum_fraction;
};

namespace detail {
inline void validate(Options opts) {
  if (!(opts.location > 0 && std::isfinite(opts.location) &&
        opts.floor >= 32 * std::numeric_limits<long double>::epsilon() && opts.floor < 1 && opts.minimum_fraction >= 0 &&
        opts.minimum_fraction <= 1 && opts.max_evaluations && opts.max_depth > 0 && opts.max_depth <= 128))
    throw std::invalid_argument("zeros: invalid tolerance, overlap or resource limit");
}

inline void validate(Box b) {
  if (!(b.left < b.right && b.bottom < b.top && std::isfinite(b.right - b.left) && std::isfinite(b.top - b.bottom)))
    throw std::invalid_argument("zeros: require a finite positive-area box");
}
inline long double clearance(Complex z, Box b) {
  return std::min({z.real() - b.left, b.right - z.real(), z.imag() - b.bottom, b.top - z.imag()});
}

struct Sample {
  Complex z;
  Evaluation at;
};

struct BoundaryError : std::domain_error {
  using std::domain_error::domain_error;
};

inline long double remainder(const Evaluation& a, long double r) {
  // |exp(x w) - 1 - x w| <= |x w|^2 exp(|x w|) / 2.
  if (a.radius * r > 40) return std::numeric_limits<long double>::infinity();
  return .5L * (a.second_moment * r) * r * std::exp(a.radius * r);
}

class Search {
  const Transform& f_;
  Options opt_;
  std::size_t evaluations_ = 0;
  long double fraction_ = 1;

  Sample evaluate(Complex z) {
    if (evaluations_ >= opt_.max_evaluations) throw std::runtime_error("zeros: exhausted evaluation budget");
    ++evaluations_;
    auto v = f_(z);
    if (v.effective_fraction < opt_.minimum_fraction) throw std::domain_error("zeros: insufficient histogram overlap");
    fraction_ = std::min(fraction_, v.effective_fraction);
    return {z, v};
  }

  Sample edge_sample(Complex z) {
    auto s = evaluate(z);
    if (std::abs(s.at.value) <= opt_.floor) throw BoundaryError("zeros: near-zero partition function on contour");
    return s;
  }

  void edge(Sample a, Sample b, std::size_t depth, Sum& phase, std::size_t& segments) {
    auto mid = edge_sample({std::midpoint(a.z.real(), b.z.real()), std::midpoint(a.z.imag(), b.z.imag())});
    auto r = std::max(std::abs(a.z - mid.z), std::abs(b.z - mid.z));
    auto span = r * std::abs(mid.at.derivative) + remainder(mid.at, r);
    if (span + opt_.floor < .8L * std::abs(mid.at.value)) {
      // The image arc lies inside a disk avoiding zero. Normalizing
      // each endpoint by a positive scalar preserves its phase.
      phase.add(std::arg(std::conj(a.at.value) * b.at.value));
      ++segments;
      return;
    }
    if (depth >= opt_.max_depth || mid.z == a.z || mid.z == b.z)
      throw BoundaryError("zeros: unresolved contour, move it away from roots");
    edge(a, mid, depth + 1, phase, segments);
    edge(mid, b, depth + 1, phase, segments);
  }

  // The parent has exactly one root. Count one child and infer the
  // other by additivity. Move a cut if a zero lies on its boundary.
  Box subdivide(Box box) {
    const bool horizontal = (box.top - box.bottom) > (box.right - box.left);
    const auto lo = horizontal ? box.bottom : box.left, hi = horizontal ? box.top : box.right;
    for (long double t : {.5L, .41L, .61L, .28L, .74L}) {
      const auto split = std::lerp(lo, hi, t);
      if (split == lo || split == hi) continue;
      Box a = box, b = box;
      if (horizontal) {
        a.top = split;
        b.bottom = split;
      } else {
        a.right = split;
        b.left = split;
      }
      try {
        auto n = count(a).zeros;
        if (n > 1) throw std::runtime_error("zeros: inconsistent sub-box count");
        return n == 1 ? a : b;
      } catch (const BoundaryError&) {
      }
    }
    throw std::runtime_error("zeros: unable to separate root by subdivision");
  }

public:
  Search(const Transform& f, Options opt) : f_(f), opt_(opt) { validate(opt); }

  Winding count(Box b) {
    validate(b);
    const auto start = evaluations_;
    std::array<Sample, 4> corners{edge_sample({b.left, b.bottom}), edge_sample({b.right, b.bottom}),
                                  edge_sample({b.right, b.top}), edge_sample({b.left, b.top})};
    Sum phase;
    std::size_t segments = 0;
    for (std::size_t i = 0; i < 4; ++i)
      edge(corners[i], corners[(i + 1) % 4], 0, phase, segments);
    auto turns = phase.total() / (2 * std::numbers::pi_v<long double>);
    auto n = std::round(turns);
    if (n < 0 || n > segments || std::abs(turns - n) > 1e-7L)
      throw std::runtime_error("zeros: non-integral or inconsistent winding");
    return {static_cast<std::size_t>(n), segments, evaluations_ - start, turns, fraction_};
  }

  Root isolate(Box box) {
    auto boundary = count(box);
    if (boundary.zeros != 1) throw std::domain_error("zeros: require exactly one simple zero in box");
    const auto original = box;
    for (std::size_t depth = 0;; ++depth) {
      auto point = evaluate({std::midpoint(box.left, box.right), std::midpoint(box.bottom, box.top)});
      for (int step = 0; step < 16; ++step) {
        auto [z, v] = point;
        const auto r = std::min(opt_.location, .5L * clearance(z, original));
        const auto residual = std::abs(v.value), slope = std::abs(v.derivative);
        // Rouche comparison on a circle about z with the linear term.
        // Smaller radii also allow a coarse user tolerance on a large domain.
        auto candidate = r;
        while (slope * candidate > residual + opt_.floor) {
          if (residual + remainder(v, candidate) + opt_.floor < slope * candidate)
            return {z, candidate, v, boundary, evaluations_, fraction_};
          candidate *= .5L;
        }
        if (slope == 0) break;
        auto next = z - v.value / v.derivative;
        if (!(std::isfinite(next.real()) && std::isfinite(next.imag()) && clearance(next, box) > 0) || next == z) break;
        auto update = evaluate(next);
        if (std::abs(update.at.value) >= residual) break;
        point = update;
      }
      if (depth == opt_.max_depth) throw std::runtime_error("zeros: root is too flat or tolerance unattainable");
      box = subdivide(box);
    }
  }
};
} // namespace detail

inline Winding winding(const Transform& f, Box box, Options opt = {}) { return detail::Search(f, opt).count(box); }
inline Root isolate(const Transform& f, Box box, Options opt = {}) { return detail::Search(f, opt).isolate(box); }
} // namespace klimax::zeros
