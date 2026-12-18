#include <klimax/criticality/tails.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>
using namespace klimax::criticality::bursts;

static int rain() {
  std::size_t n, split;
  if (!(std::cin >> n >> split) || n > 500000 || !split || split >= n) return 2;
  Series record(n);
  for (auto& h : record) {
    Mass v;
    if (!(std::cin >> v)) return 3;
    h = v;
  }
  std::cout << std::setprecision(17);
  const auto data = std::span<const std::optional<Mass>>(record);
  for (Binning b : {Binning{1, 0, 1}, Binning{1, 0, 2}, Binning{3, 0, 1}, Binning{3, 1, 1}, Binning{6, 0, 1}}) {
    auto training = extract(data.first(split), b);
    auto validation = extract(data.subspan(split), b);
    const auto sizes = training.sizes(), held = validation.sizes();
    const Window range{2, 100};
    const auto fit = compare(sizes, range);
    const auto test = histogram(held, range);
    const auto profiles = collapse(training.events, 16, 2, 8, 10);
    calx::random::Stream stream(566, 0, 0, 0);
    const auto check = calibrate(sizes, range, 199, stream);
    std::cout << "run " << b.width << " " << b.offset << " " << b.minimum << " " << training.events.size() << " "
              << sizes.size() << " " << fit.sample.below << " " << fit.sample.included << " " << fit.sample.above << " "
              << test.included << " " << profiles.exponent << " " << profiles.shape_rms << " " << profiles.log_size_rms
              << " " << check.goodness_p << " " << check.taper_p << "\n";
    for (const auto& model : {fit.power, fit.exponential, fit.tapered})
      std::cout << "model " << model.exponent << " " << model.rate << " " << model.log_likelihood << " " << model.ks << " "
                << mean_log_mass(model, held) << "\n";
    for (auto& row : profiles.profiles) {
      std::cout << "profile " << row.duration << " " << row.events << " " << row.mean_size;
      for (auto y : row.shape)
        std::cout << " " << y;
      std::cout << "\n";
    }
    std::cout << "histogram";
    for (auto v : fit.sample.frequencies)
      std::cout << " " << v;
    std::cout << "\n";
  }
  return 0;
}

static std::vector<Mass> observed(std::initializer_list<int> weights) {
  std::vector<Mass> sizes;
  Mass k = 1;
  for (int w : weights)
    sizes.insert(sizes.end(), w, k++);
  return sizes;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--rain") return rain();
  calx::verification::Suite s;
  auto reject = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  auto gap = std::nullopt;
  auto seq = Series{2, 3, 0, 2, 2, 0, 1, gap, 3, 1, 0, 0, 2, 0, 1};
  auto c = extract(seq);
  s.require("gap splits runs", c.events.size() == 6);
  s.require("missing recorded", c.measured_bins == 14 && c.missing_bins == 1);
  s.require("left boundary", c.events.front().left_censored && !c.events.front().right_censored);
  s.require("right boundary", !c.events.back().left_censored && c.events.back().right_censored);
  s.require("gap edges", c.events[2].right_censored && c.events[3].left_censored);
  s.require("complete sizes", c.sizes() == std::vector<Mass>{4, 2});
  s.require("complete times", c.durations() == std::vector<Mass>{2, 1});
  s.require("starts", c.events[1].start == 3 && c.events[5].start == 14);
  auto blocks = extract(Series{1, 0, 0, 1, 3, 0, 1, 0, 0, 1}, {2, 1, 2});
  s.require("trim outside", blocks.unused_samples == 2 && blocks.measured_bins == 4);
  s.require("mass threshold", blocks.sizes() == std::vector<Mass>{4} && blocks.events[0].start == 3);
  s.require("partly missing bin", extract(seq, {3, 1, 1}).missing_bins == 1);
  s.require("dry sequence", extract(Series{0, 0, 0}).events.empty());
  s.require("too short", extract(Series{1}, {8, 4, 1}).unused_samples == 1);
  bool overflow = false;
  try {
    extract(Series{1, std::numeric_limits<Mass>::max()}, {2, 0, 1});
  } catch (const std::overflow_error&) {
    overflow = true;
  }
  s.require("bin overflow", overflow);

  std::vector<Event> events;
  for (std::size_t n : {2, 3, 7, 19})
    for (auto scale : {1, 3})
      events.push_back({0, false, false, std::vector<Mass>(n, n * scale)});
  events.push_back({0, true, false, {900, 1}});
  auto shapes = collapse(events, 13, 2, 19, 2);
  s.check("power exponent", shapes.exponent - 2., 1e-14);
  s.check("log prefactor", shapes.log_prefactor - std::log(2.), 1e-14);
  s.check("shape agreement", shapes.shape_rms, 1e-14);
  s.check("mean scaling", shapes.log_size_rms, 1e-14);
  for (auto v : shapes.mean_shape)
    s.check("uniform mean", v - 1., 1e-14);
  events = {{0, false, false, {1, 3}}, {0, false, false, {1, 3, 5}}};
  auto split = collapse(events, 3, 2, 3);
  s.check("resampling left", split.profiles[0].shape[0] - .5, 1e-15);
  s.check("resampling center", split.profiles[0].shape[1] - 1, 1e-15);
  s.check("resampling right", split.profiles[0].shape[2] - 1.5, 1e-15);
  for (auto& p : split.profiles)
    s.check("unit phase integral", std::accumulate(p.shape.begin(), p.shape.end(), 0.) - 3., 1e-15);

  const Window range{1, 5};
  auto inverse = observed({60, 30, 20, 15, 12});
  auto power = compare(inverse, range);
  auto exp = compare(observed({16, 8, 4, 2, 1}), range);
  auto both = compare(observed({960, 240, 80, 30, 12}), range);
  s.check("exact inverse", power.power.exponent - 1., 1e-12);
  s.check("exact KS", power.power.ks, 1e-12);
  s.check("profile boundary", power.tapered.rate, 1e-11);
  s.require("numerical gain at boundary is a tie", power.improvement == 0);
  s.require("positive gain for mixed model", both.improvement > 0);
  s.check("twice log likelihood gain", both.improvement - 2 * (both.tapered.log_likelihood - both.power.log_likelihood),
          0.);
  s.check("geometric rate", exp.exponential.rate - std::log(2.), 1e-12);
  s.check("geometric KS", exp.exponential.ks, 1e-12);
  s.check("no power", exp.tapered.exponent, 1e-10);
  s.check("both alpha", both.tapered.exponent - 1, 1e-9);
  s.check("both beta", both.tapered.rate - std::log(2.), 1e-9);
  s.check("both KS", both.tapered.ks, 1e-10);
  for (auto m : {power, exp, both}) {
    s.require("full likelihood",
              m.tapered.log_likelihood >= std::max(m.power.log_likelihood, m.exponential.log_likelihood) - 1e-10);
    for (auto fit : {m.power, m.exponential, m.tapered}) {
      auto p = fit.probabilities();
      s.check("normalization", std::accumulate(p.begin(), p.end(), 0.) - 1., 1e-14);
      s.require("outside", fit.log_mass(0) < -1e200 && fit.log_mass(6) < -1e200);
    }
  }
  inverse.push_back(99);
  inverse.push_back(0);
  const auto inside = compare(inverse, range);
  s.require("tail audit", inside.sample.above == 1 && inside.sample.below == 1 && inside.sample.included == 137);
  s.check("conditional likelihood", mean_log_mass(inside.power, inverse) * 137 - power.power.log_likelihood, 1e-11);
  const auto endpoint = compare(std::vector<Mass>(12, 1), range);
  s.require("parameter bounds",
            endpoint.tapered.at_upper_bound && endpoint.tapered.rate == 8 && endpoint.tapered.exponent == 8);
  s.check("increasing sample gives boundary zero", compare(observed({1, 2, 3, 4, 5}), range).power.exponent, 0.);
  calx::random::Stream one(123, 1, 2, 3), two(123, 1, 2, 3);
  const auto null = calibrate(inverse, range, 99, one);
  const auto repeated = calibrate(inverse, range, 99, two);
  s.require("perfect conditional fit", null.goodness_p == 1 && null.taper_p == 1);
  s.require("reproducible", null.taper_p == repeated.taper_p && null.goodness_p == repeated.goodness_p);
  auto against = calibrate(observed({512, 256, 128, 64, 32}), range, 99, one);
  s.require("detect taper", against.taper_p == .01 && against.goodness_p == .01);
  reject("zero threshold", [&] { extract(seq, {2, 0, 0}); });
  reject("offset", [&] { extract(seq, {2, 2, 1}); });
  reject("empty bins", [&] { extract(seq, {0, 0, 1}); });
  reject("few groups", [&] { collapse(events, 8, 2, 3, 2); });
  reject("bad support", [&] { compare(inverse, {0, 8}); });
  reject("underidentified", [&] { compare(inverse, {4, 5}); });
  reject("support budget", [&] { compare(inverse, {1, 1000001}); });
  reject("empty interval", [&] { compare(inverse, {7, 12}); });
  reject("no validation", [&] { mean_log_mass(power.power, {}); });
  reject("zero bootstrap", [&] { calibrate(inverse, range, 0, one); });
  return s.done();
}
