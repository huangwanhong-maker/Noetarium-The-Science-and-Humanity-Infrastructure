#pragma once
// Disjoint areas for overlapping swaths and common-support comparisons.
#include <geography/remap/arcs.hpp>
#include <geography/remap/uncertainty.hpp>

#include <map>
#include <optional>

namespace geography::swath {
using Field = remap::Field;
using Indices = std::vector<std::size_t>;
struct Zone {
  Indices sources;
  long double area; // steradians over all faces with this exact membership
};

namespace detail {
// A cap smaller than a hemisphere contains all minor arcs between
// its vertices. Chord radii give a cheap Euclidean separation test.
struct Cap {
  Ray axis;
  long double radius;
  explicit Cap(const Ring& ring) : axis(center(ring)), radius(0) {
    for (auto x : ring) {
      if (dot(axis, x) <= tolerance) {
        radius = 2;
        return;
      }
      radius = std::max(radius, length(x - axis));
    }
    radius += 16 * tolerance;
  }
  bool disjoint(const Cap& other) const {
    auto d = axis - other.axis;
    auto bound = radius + other.radius;
    return dot(d, d) > bound * bound;
  }
};
struct Face {
  Ring ring;
  Indices sources;
  Cap extent{ring};
};
// Any open hemisphere is geodesically convex. A separating edge can
// rule out the entire study window before visiting its partition.
inline bool separates(const Polygon& p, const Polygon& q) {
  for (const auto& e : p.planes()) {
    if (std::none_of(q.rays().begin(), q.rays().end(), [&](Ray a) { return e.side(a) > 0; })) return true;
  }
  return false;
}
inline void cut(std::vector<Face>& pieces, std::size_t index, const Polygon& mask, std::size_t limit) {
  const auto before = pieces.size();
  const Cap extent(mask.rays());
  for (std::size_t i = 0; i < before; ++i) {
    if (pieces[i].extent.disjoint(extent)) continue;
    // A supporting plane separates the footprints in most cases.
    bool empty = false, full = true;
    for (auto& e : mask.planes()) {
      bool positive = false;
      for (auto a : pieces[i].ring) {
        long double t = e.side(a);
        positive |= t > 0;
        full &= t >= 0;
      }
      if (!positive) {
        empty = true;
        break;
      }
    }
    if (empty) continue;
    if (full) {
      pieces[i].sources.push_back(index);
      continue;
    }
    Ring core = pieces[i].ring;
    std::vector<Ring> outside;
    for (auto& e : mask.planes()) {
      auto halves = split(core, e);
      core = std::move(halves.inside);
      if (core.empty()) break;
      if (!halves.outside.empty()) outside.push_back(std::move(halves.outside));
    }
    if (core.empty() || area(core) == 0) continue;
    // Enforce a user-visible cap before growth. Later clauses see
    // only the remaining core, so all rejected pieces are disjoint.
    if (outside.size() > limit - pieces.size()) throw std::length_error("swath partition exceeds face limit");
    for (auto& part : outside) {
      Face face{std::move(part), pieces[i].sources};
      pieces.push_back(std::move(face));
    }
    pieces[i].extent = Cap(core);
    pieces[i].ring = std::move(core);
    pieces[i].sources.push_back(index);
  }
}
} // namespace detail

class Mosaic {
  long double area_, residual_;
  std::size_t inputs_, faces_;
  std::vector<Zone> zones_;

public:
  Mosaic(const Polygon& region, std::span<const Polygon> swath, std::size_t max_faces = 100000)
      : area_(region.solid_angle()), inputs_(swath.size()) {
    if (max_faces == 0) throw std::invalid_argument("zero swath face limit");
    std::vector<detail::Face> faces{{region.rays(), {}}};
    for (std::size_t i = 0; i < inputs_; ++i) {
      if (detail::separates(region, swath[i]) || detail::separates(swath[i], region)) continue;
      detail::cut(faces, i, swath[i], max_faces);
    }
    faces_ = faces.size();
    std::map<Indices, long double> grouped;
    for (auto& face : faces)
      grouped[face.sources] += detail::area(face.ring);
    long double total = 0;
    for (const auto& [sources, a] : grouped) {
      if (a > 0) zones_.push_back({sources, a});
      total += a;
    }
    residual_ = total - area_;
    if (!(std::abs(residual_) <= 1e-9L * area_)) throw std::runtime_error("failed spherical area balance");
  }
  [[nodiscard]] std::size_t size() const { return inputs_; }
  [[nodiscard]] std::size_t faces() const { return faces_; }
  [[nodiscard]] long double area() const { return area_; }
  [[nodiscard]] long double residual() const { return residual_; }
  const std::vector<Zone>& zones() const { return zones_; }
};

// A weight expresses local reliability where the footprint is present.
// A zero weight removes the footprint. A minimum applies to the number
// of active observations, not the sum of their weights.
struct Summary {
  long double area = 0, sampled = 0;
  std::vector<long double> multiplicity; // all areas, including uncovered and below minimum
  std::optional<double> mean;
  Field coefficients; // normalized weights on source measurements
};
struct Pair {
  Summary first, second; // means restricted to the intersection
  std::optional<double> change, rms;
  Field coefficients; // sensitivity of second minus first
};

namespace detail {
using Vector = std::vector<long double>;
using Input = std::span<const double>;
struct Estimate {
  std::size_t count = 0;
  long double mass = 0, value = 0;
};

class Mix {
  Input data_, weights_;
  Vector sum_;
  long double integral_ = 0;

public:
  Summary result;
  Mix(std::size_t n, Input values, Input weights) : data_(values), weights_(weights), sum_(n) {
    if (n != values.size() || (!weights.empty() && weights.size() != n)) throw std::invalid_argument("swath input size");
    for (std::size_t i = 0; i < n; ++i) {
      double w = weight(i);
      if (!(w >= 0 && std::isfinite(w)) || (w > 0 && !std::isfinite(values[i])))
        throw std::invalid_argument("invalid swath value or weight");
    }
    result.multiplicity.resize(n + 1);
    result.coefficients.resize(n);
  }
  double weight(std::size_t i) const { return weights_.empty() ? 1 : weights_[i]; }
  Estimate local(const Zone& z) {
    Estimate e;
    for (auto i : z.sources) {
      long double w = weight(i);
      if (w == 0) continue;
      e.mass += w;
      e.value += w * data_[i];
      ++e.count;
    }
    result.multiplicity[e.count] += z.area;
    if (e.count) e.value /= e.mass;
    return e;
  }
  void add(const Zone& z, Estimate e) {
    result.area += z.area;
    result.sampled += z.area * e.count;
    integral_ += z.area * e.value;
    for (auto i : z.sources)
      sum_[i] += z.area * weight(i) / e.mass;
  }
  Summary finish() {
    if (result.area > 0) {
      result.mean = remap::detail::finite(integral_ / result.area);
      for (std::size_t i = 0; i < sum_.size(); ++i)
        result.coefficients[i] = remap::detail::finite(sum_[i] / result.area);
    }
    return std::move(result);
  }
};
} // namespace detail

inline Summary combine(const Mosaic& mosaic, std::span<const double> values, std::span<const double> weights = {},
                       std::size_t minimum = 1) {
  if (!minimum) throw std::invalid_argument("swath mean needs positive depth");
  detail::Mix mix(mosaic.size(), values, weights);
  for (const auto& z : mosaic.zones()) {
    auto e = mix.local(z);
    if (e.count >= minimum) mix.add(z, e);
  }
  return mix.finish();
}

inline Pair compare(const Mosaic& mosaic, std::span<const double> values, std::span<const double> first,
                    std::span<const double> second, std::size_t minimum = 1) {
  if (!minimum) throw std::invalid_argument("swath comparison needs positive depth");
  detail::Mix a(mosaic.size(), values, first), b(mosaic.size(), values, second);
  long double squares = 0, change = 0;
  for (const auto& z : mosaic.zones()) {
    auto x = a.local(z), y = b.local(z);
    if (std::min(x.count, y.count) < minimum) continue;
    a.add(z, x);
    b.add(z, y);
    auto diff = y.value - x.value;
    squares += z.area * diff * diff;
    change += z.area * diff;
  }
  Pair contrast{a.finish(), b.finish(), {}, {}, Field(mosaic.size())};
  if (auto area = contrast.first.area; area > 0) {
    contrast.change = remap::detail::finite(change / area);
    contrast.rms = remap::detail::finite(std::sqrt(squares / area));
    for (std::size_t i = 0; i < mosaic.size(); ++i)
      contrast.coefficients[i] = contrast.second.coefficients[i] - contrast.first.coefficients[i];
  }
  return contrast;
}
} // namespace geography::swath
