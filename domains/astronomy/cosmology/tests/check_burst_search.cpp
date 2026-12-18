#include <astronomy/cosmology/burst_search.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using calx::verification::Suite;
using namespace astronomy::cosmology::frb;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}
void timing(Suite& s) {
  s.check("1 GHz delay per unit column", delay_ms(1, 1) - 4.148806424, 1e-9);
  s.check("reverse reference", delay_ms(432, .7, 1.3) + delay_ms(432, 1.3, .7), 1e-13);
  s.check("reference composition", delay_ms(120, .4, 1.5) + delay_ms(120, 1.5) - delay_ms(120, .4), 2e-12);
  std::vector<Arrival> data;
  for (double f : {.75, .88, 1.02, 1.3, 1.46})
    data.push_back({f, 12.4 + delay_ms(563.2, f), .3 * f});
  const auto fit = fit_arrivals(data);
  s.check("infinite-frequency intercept", fit.time_ms - 12.4, 3e-12);
  s.check("timing column", fit.dm - 563.2, 1e-12);
  s.check("residuals at truth", fit.chi_squared, 1e-20);
  s.require("timing dof", fit.residual_dof == 3);
  data[0].time_ms += 1;
  const auto a = fit_arrivals(data), b = fit_arrivals(data, 1.1);
  const double k = delay_ms(1, 1.1);
  s.check("reference changes only intercept", a.dm - b.dm, 3e-12);
  s.check("propagated intercept", a.time_ms + k * a.dm - b.time_ms, 1e-12);
  s.check("reference covariance", a.covariance + k * a.dm_variance - b.covariance, 2e-16);
  s.check("reference variance", a.time_variance + k * (2 * a.covariance + k * a.dm_variance) - b.time_variance, 2e-16);
  s.check("same chi square", a.chi_squared - b.chi_squared, 1e-10);
  s.require("reject a single band", rejects([&] { fit_arrivals(std::array{data[0], data[0]}); }));
  s.require("reject zero frequency", rejects([] { delay_ms(1, 0); }));
  data[1].sigma_ms = 0;
  s.require("zero timing uncertainty", rejects([&] { fit_arrivals(data); }));
}

constexpr double cadence = 2., dm = 49., amplitude = 5., onset = 14.5, width = 5.5;
constexpr std::size_t n = 176;
double exposure(double begin, double length, double i) {
  return std::max(0., std::min((i + 1) * cadence, begin + length) - std::max(i * cadence, begin)) / cadence;
}

void injection(Suite& s) {
  std::vector<RadioChannel> data;
  for (std::size_t j = 0; j < 8; ++j) {
    const double f = .9 + .1 * j;
    RadioChannel d{f, {}, {}};
    const double shift = dm * delay_constant * (1 / (f * f) - 1 / (1.6 * 1.6));
    for (std::size_t i = 0; i < n; ++i) {
      const bool masked = j == 2 || (i + 4 * j) % 13 == 0;
      d.weight.push_back(masked ? 0 : .35 + .1 * j + .03 * (i % 6));
      d.intensity.push_back(masked ? std::numeric_limits<double>::quiet_NaN()
                                   : 4700 + j * 100 + amplitude * exposure(onset + shift, width, i));
    }
    data.push_back(d);
  }
  auto inactive = data[2];
  inactive.ghz = 2.;
  data.push_back(inactive);
  const BurstSearch search(data, cadence, 7);
  s.check("top of band", search.reference_ghz() - 1.6, 1e-15);
  const auto results = search.scan(std::array{46., 47., 48., 49., 50., 51., 52., 500.}, std::array{2., 4., 5.5, 8.}, 4);
  s.require("no wrap at high dispersion", !results.back());
  const auto& best = results.at(3).value();
  s.check("recovered onset", best.start_ms - onset, 1e-12);
  s.check("recovered width", best.width_ms - width, 1e-12);
  s.check("profiled amplitude", best.amplitude - amplitude, 2e-12);
  s.require("masked band skipped", best.channels == 7);
  for (const auto& r : results)
    if (r && r->dm != dm) s.require("recovered grid DM", best.snr > r->snr);
  s.require("edge coverage", !search.evaluate(49, 300, width));
  s.require("constant pulse degenerate with baseline", !search.evaluate(0, 0, n * cadence));
  // Direct two-pass weighted regression over all bins, also probing
  // sub-bin templates and endpoints exactly on sample boundaries.
  const BurstSearch subset(data, cadence, 2);
  for (const double start : {0., .3, 14.5, 16.})
    for (const double w : {.25, 1.7, 4., 5.5, 20.}) {
      const auto q = subset.evaluate(dm, start, w);
      double top = 0, info = 0;
      for (const auto& c : data) {
        const double at = start + delay_ms(dm, c.ghz, subset.reference_ghz());
        double weight = 0, y = 0, m = 0;
        for (std::size_t i = 0; i < n; ++i)
          if (c.weight[i] > 0) {
            weight += c.weight[i];
            y += c.weight[i] * c.intensity[i];
            m += c.weight[i] * exposure(at, w, i);
          }
        if (weight == 0) continue;
        for (std::size_t i = 0; i < n; ++i)
          if (c.weight[i] > 0) {
            const double t = exposure(at, w, i) - m / weight;
            top += c.weight[i] * t * (c.intensity[i] - y / weight);
            info += c.weight[i] * t * t;
          }
      }
      s.check("direct regression S/N", q.value().snr - top / std::sqrt(info), 1e-10);
      s.check("direct amplitude uncertainty", q.value().amplitude_sigma - 1 / std::sqrt(info), 1e-10);
    }
  s.require("negative DM", rejects([&] { search.evaluate(-1, 2, 4); }));
  s.require("zero phases", rejects([&] { search.scan(std::array{dm}, std::array{width}, 0); }));
  std::array<RadioChannel, 2> decimal{};
  decimal[0].ghz = .9;
  decimal[1].ghz = 1.1;
  for (auto& c : decimal) {
    c.intensity.resize(100);
    c.weight.assign(100, 1.);
    c.intensity[42] = 10.;
    c.weight[43] = 0;
  }
  const BurstSearch fine(decimal, .1);
  s.require("round trip to masked sample", !fine.evaluate(0., 43 * .1, .1));
  s.require("round trip to final boundary", fine.evaluate(0., 96 * .1, .4).has_value());
  data[0].weight[0] = 1;
  s.require("unmasked NaN rejected", rejects([&] { BurstSearch invalid(data, cadence); }));
  data[0].weight.clear();
  data[0].intensity.pop_back();
  s.require("inconsistent series length", rejects([&] { BurstSearch invalid(data, cadence); }));
}
} // namespace
int main() {
  Suite s;
  timing(s);
  injection(s);
  return s.done();
}
