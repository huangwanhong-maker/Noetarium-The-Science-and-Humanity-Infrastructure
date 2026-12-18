// Object symmetry for corresponding planar landmarks with replicate digitizations.
#pragma once
#include <developmental_biology/growth/landmarks.hpp>
#include <cstddef>

namespace developmental_biology::growth {

class Reflection {
  std::vector<std::size_t> partner_;

public:
  explicit Reflection(std::vector<std::size_t> partner) : partner_(std::move(partner)) {
    if (partner_.size() < 3) throw std::invalid_argument("at least three labels required");
    for (std::size_t i = 0; i < partner_.size(); ++i)
      if (partner_[i] >= partner_.size() || partner_[partner_[i]] != i)
        throw std::invalid_argument("reflection must pair labels or fix them");
  }
  Landmarks apply(const Landmarks& values) const {
    if (values.size() != partner_.size()) throw std::invalid_argument("reflection label mismatch");
    Landmarks out(values.size());
    for (std::size_t i = 0; i < out.size(); ++i)
      out[i] = std::conj(values[partner_[i]]);
    return out;
  }
  Shape mirror(const Shape& sample) const { return Shape(apply(sample.unit())); }

  // A fixed shape realizing the lower bound d(x,Jx)/2 by the triangle inequality.
  Shape nearest(const Shape& sample) const { return geodesic(sample, mirror(sample), .5); }
  double distance_to_symmetry(const Shape& sample) const { return .5 * distance(sample, mirror(sample)); }
};

struct BilateralComponents {
  Landmarks symmetric, asymmetric;
};

// One common, reflection-invariant tangent space for all observations.
class BilateralFrame {
  Reflection reflection_;
  Shape center_;
  Complex phase_;

public:
  BilateralFrame(const Reflection& reflection, const Shape& reference) : reflection_(reflection), center_(reference) {
    if (reflection_.distance_to_symmetry(reference) > 1e-11)
      throw std::invalid_argument("bilateral reference must be symmetric");
    auto c = detail::inner(reference.unit(), reflection_.apply(reference.unit()));
    phase_ = std::conj(c) / std::abs(c);
  }
  const Shape& center() const { return center_; }
  BilateralComponents project(const Shape& observation) const {
    auto v = log_map(center_, observation);
    auto jv = detail::scale(phase_, reflection_.apply(v));
    auto s = v;
    detail::add(s, 1., jv);
    detail::add(v, -1., jv);
    return {detail::scale(.5, std::move(s)), detail::scale(.5, std::move(v))};
  }
};

struct BilateralVariation {
  // Both sums count the recorded observations once, without duplicating mirrors.
  double between = 0, within = 0;
  double measurement_variance = 0, individual_variance = 0;
};
struct BilateralAnalysis {
  std::size_t replicates = 0;
  std::vector<BilateralComponents> individuals;
  BilateralComponents mean;
  BilateralVariation symmetric, asymmetric;
  double directional = 0, total = 0;
};

inline BilateralAnalysis bilateral_variation(const BilateralFrame& frame, const std::vector<std::vector<Shape>>& data) {
  if (data.size() < 2 || data[0].size() < 2) throw std::invalid_argument("need multiple individuals and replicates");
  const auto k = frame.center().count(), r = data[0].size();
  const double n = data.size();
  BilateralAnalysis out;
  out.replicates = r;
  out.mean = {Landmarks(k), Landmarks(k)};
  auto add = [](BilateralComponents& dest, const BilateralComponents& v, double scale) {
    detail::add(dest.symmetric, scale, v.symmetric);
    detail::add(dest.asymmetric, scale, v.asymmetric);
  };
  auto square = [](const Landmarks& v) { return detail::inner(v, v).real(); };
  auto residual = [&](Landmarks a, const Landmarks& b) {
    detail::add(a, -1., b);
    return square(a);
  };
  for (const auto& row : data) {
    if (row.size() != r) throw std::invalid_argument("equal numbers of digitizations required");
    BilateralComponents mean{Landmarks(k), Landmarks(k)};
    std::vector<BilateralComponents> repeats;
    for (const auto& sample : row) {
      repeats.push_back(frame.project(sample));
      add(mean, repeats.back(), 1. / r);
    }
    for (const auto& v : repeats) {
      out.symmetric.within += residual(v.symmetric, mean.symmetric);
      out.asymmetric.within += residual(v.asymmetric, mean.asymmetric);
    }
    add(out.mean, mean, 1. / n);
    out.individuals.push_back(std::move(mean));
  }
  for (const auto& v : out.individuals) {
    out.symmetric.between += r * residual(v.symmetric, out.mean.symmetric);
    out.asymmetric.between += r * residual(v.asymmetric, out.mean.asymmetric);
  }
  out.directional = n * r * square(out.mean.asymmetric);
  out.total = out.directional;
  for (auto* side : {&out.symmetric, &out.asymmetric}) {
    side->measurement_variance = side->within / (n * (r - 1));
    // Negative estimates are retained to expose under-resolved variation.
    side->individual_variance = (side->between / (n - 1) - side->measurement_variance) / r;
    out.total += side->within + side->between;
  }
  return out;
}

struct SignTest {
  std::size_t extreme = 0, configurations = 0;
  double probability() const {
    if (!configurations) throw std::domain_error("empty sign distribution");
    return double(extreme) / configurations;
  }
};

// Under the null each independent individual's entire asymmetry vector may be
// reflected. Fix the last sign because the squared norm ignores global reversal.
inline SignTest directional_test(const BilateralAnalysis& study) {
  const auto n = study.individuals.size();
  if (n < 2 || n > 20) throw std::invalid_argument("exact reflection test needs 2 through 20 individuals");
  const auto k = study.individuals.front().asymmetric.size();
  if (k < 3) throw std::invalid_argument("invalid asymmetry vector");
  // Only cross terms with unlike signs change between assignments.
  // Precompute the real Gram matrix once, independent of landmark count
  // in the exponential part of the calculation.
  std::vector<long double> gram(n * n);
  long double size = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const auto& a = study.individuals[i].asymmetric;
    if (a.size() != k) throw std::invalid_argument("incompatible asymmetry vectors");
    size += detail::norm(a);
    for (std::size_t j = 0; j < i; ++j) {
      const auto& b = study.individuals[j].asymmetric;
      for (std::size_t l = 0; l < k; ++l)
        gram[i * n + j] +=
            static_cast<long double>(a[l].real()) * b[l].real() + static_cast<long double>(a[l].imag()) * b[l].imag();
    }
  }
  const auto count = std::size_t{1} << (n - 1);
  SignTest result{0, count};
  auto roundoff = 128 * n * std::numeric_limits<double>::epsilon();
  auto tolerance = roundoff * (size + roundoff);
  for (std::size_t mask = 0; mask < count; ++mask) {
    long double loss = 0;
    // Sign of the last individual is fixed positive.
    for (std::size_t i = 1; i < n; ++i)
      for (std::size_t j = 0; j < i; ++j)
        if (((mask >> i) ^ (mask >> j)) & 1) loss += gram[i * n + j];
    if (4 * loss <= tolerance) ++result.extreme;
  }
  return result;
}
} // namespace developmental_biology::growth
