// Forecast the combined footprint given an observed antecedent dry map.
// Preserve each historical temperature field as a coherent spatial draw.
#pragma once
#include "dependence.hpp"

namespace climate::footprints {

struct Kernel {
  double concentration = 10;          // maximum inverse bandwidth, zero means uniform
  std::size_t minimum_effective = 10; // guard against a single close analogue
};
struct Analogue {
  int year;
  double similarity, share, probability;
};
struct Outlook {
  Distribution law;
  std::vector<Analogue> members;
  double dry_share, concentration, effective;
};

class Archive {
  Network graph_;
  Reference reference_;
  Signals historical_;

  static Signals past(const Weather& x, const Reference& ref, int first, int last) {
    x.years(first, last);
    if (!ref.rule().lag || ref.last() >= first || first == last)
      throw std::invalid_argument("footprints: need antecedent precipitation and post-reference training years");
    // Keep earlier months for accumulation, but omit everything after
    // the last training year before constructing the historical fields.
    const auto observed = x.years(x.first(), last);
    const Weather clipped(x.first(), x.sites(), std::vector<Observation>(observed.begin(), observed.end()));
    const auto all = ref.classify(clipped);
    const auto use = all.years(first, last);
    return Signals(first, x.sites(), std::vector<Signal>(use.begin(), use.end()));
  }

public:
  Archive(const Network& g, const Reference& ref, const Weather& x, int first, int last)
      : graph_(g), reference_(ref), historical_(past(x, ref, first, last)) {
    if (g.size() != x.sites()) throw std::invalid_argument("footprints: incompatible spatial supports");
  }

  Outlook predict(const Weather& x, int year, unsigned month, Kernel kernel = {}) const {
    const auto n = std::size_t(historical_.last() - historical_.first() + 1);
    if (!kernel.minimum_effective || kernel.minimum_effective > n ||
        !(std::isfinite(kernel.concentration) && kernel.concentration >= 0))
      throw std::invalid_argument("footprints: invalid analogue kernel");
    const auto offset = reference_.rule().lag;
    // Even the last training temperature must be known at the end
    // of the precipitation window for this target.
    if (year <= historical_.last() || year > 9999 || !month || month > 12 ||
        12 * std::size_t(year - historical_.last() - 1) + month < offset)
      throw std::invalid_argument("footprints: training extends beyond information date");
    const auto deficit = reference_.antecedent(x, year, month);
    long double dry = 0;
    for (std::size_t i = 0; i < deficit.size(); ++i) {
      if (!std::isfinite(deficit[i])) throw std::domain_error("footprints: incomplete antecedent map");
      if (deficit[i] > 0) dry += graph_.weight(i);
    }
    std::vector<Analogue> members;
    double best = 0;
    for (int y = historical_.first(); y <= historical_.last(); ++y) {
      const auto field = historical_.month(y, month);
      long double joint = 0, overlap = 0, prior = 0;
      for (std::size_t i = 0; i < deficit.size(); ++i) {
        const auto& a = field[i];
        if (!std::isfinite(a.heat) || !std::isfinite(a.deficit))
          throw std::domain_error("footprints: incomplete historical fields");
        if (a.deficit > 0) prior += graph_.weight(i);
        if (deficit[i] > 0) {
          if (a.heat > 0) joint += graph_.weight(i);
          if (a.deficit > 0) overlap += graph_.weight(i);
        }
      }
      const double similarity = dry + prior > 0 ? double(2 * overlap / (dry + prior)) : 1.;
      members.push_back({y, similarity, double(joint / graph_.total()), 0.});
      best = std::max(best, similarity);
    }

    // The effective size is nonincreasing with concentration.
    auto reweight = [&](double beta) {
      long double sum = 0, squares = 0;
      for (auto& a : members) {
        a.probability = std::exp(beta * (a.similarity - best));
        sum += a.probability;
        squares += static_cast<long double>(a.probability) * a.probability;
      }
      for (auto& a : members)
        a.probability = double(a.probability / sum);
      return double(sum * sum / squares);
    };
    double beta = kernel.concentration;
    if (kernel.minimum_effective == n) beta = 0;
    if (reweight(beta) < kernel.minimum_effective) {
      double lo = 0, hi = beta;
      // Start with a scale local to the similarity range. This avoids
      // losing the root when the requested upper bound is very large.
      if (hi > 1) {
        hi = 1.;
        while (hi < beta && reweight(hi) >= kernel.minimum_effective)
          hi = std::min(beta, 2 * hi);
      }
      for (int step = 0; step < 64; ++step) {
        const auto mid = std::midpoint(lo, hi);
        if (reweight(mid) < kernel.minimum_effective)
          hi = mid;
        else
          lo = mid;
      }
      beta = lo;
    }
    const double effective = reweight(beta);
    std::vector<Atom> atoms;
    for (const auto& a : members)
      if (a.probability > 0) atoms.push_back({a.share, a.probability});
    return {Distribution(std::move(atoms)), std::move(members), double(dry / graph_.total()), beta, effective};
  }
};

} // namespace climate::footprints
