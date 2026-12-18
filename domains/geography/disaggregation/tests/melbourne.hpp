// Optional aggregate validation. No held-out target counts enter this
// executable. The source counts in stage 0 are also withheld in the west.
#pragma once

#include <geography/disaggregation/disaggregation.hpp>
#include <iomanip>
#include <iostream>

namespace melbourne {
using namespace geography::disaggregation;

inline int run() {
  constexpr std::size_t classes = 5;
  std::size_t stage, n;
  if (!(std::cin >> stage >> n) || stage > 2 || n != 361) return 2;
  auto read = []() {
    Observation obs{Vector(5), 0};
    if (!(std::cin >> obs.total)) throw std::invalid_argument("missing count");
    for (auto& v : obs.exposure)
      if (!(std::cin >> v)) throw std::invalid_argument("missing exposure");
    return obs;
  };
  std::vector<Source> sources;
  std::vector<Record> train;
  std::vector<Part> parts;
  std::size_t targets = 0;
  for (std::size_t i = 0; i < n; ++i) {
    std::size_t region, k;
    if (!(std::cin >> region >> k) || region > 2 || k > 2000) return 2;
    auto parent = read();
    if (region == 2) {
      Source src{parent.exposure};
      if (stage == 0) {
        if (parent.total != -1 || k) return 2;
        parts.push_back({sources.size(), targets++, src.exposure});
      } else {
        src.control = parent.total;
        train.push_back({parent});
        for (std::size_t j = 0; j < k; ++j) {
          auto child = read();
          if (child.total != -1) return 2;
          parts.push_back({sources.size(), targets++, std::move(child.exposure)});
        }
      }
      sources.push_back(std::move(src));
    } else {
      if (k && (stage != 2 || region != 1)) return 2;
      Record record{parent};
      for (std::size_t j = 0; j < k; ++j)
        record.children.push_back(read());
      train.push_back(std::move(record));
    }
  }
  if (sources.size() != 61 || targets != (stage == 0 ? 61 : 1967)) return 2;
  const Plan plan(std::move(sources), targets, std::move(parts));
  Prior prior{std::vector<LogNormal>(classes, {2.5, .7}), {.02, 1.5}};
  prior.rates.back() = {1, 2};
  if (stage == 2) prior.within = LogNormal{.02, 1.5};
  const Calibration model(std::move(train), prior);
  tyche::bayes::McmcOptions options;
  options.seed = 9713 + stage;
  options.chains = 4;
  options.init_spread = 1.8;
  options.warmup = 2400;
  options.draws = 12000;
  auto chains = model.sample(options);
  auto posterior = model.states(chains, 24);
  const auto result = plan.predict(posterior);
  const auto bands = plan.intervals(posterior, 1600, 12564 + stage);
  const auto& support = model.support();
  std::cout << std::setprecision(17);
  std::cout << "support " << support.records << ' ' << support.informative_splits << ' ' << support.source_rank << ' '
            << support.finest_rank << '\n';
  for (auto v : chains.acceptance)
    std::cout << "acceptance " << v << '\n';
  for (std::size_t j = 0; j < model.dimension(); ++j)
    std::cout << "parameter " << chains.mean[j] << ' ' << chains.sd[j] << ' ' << chains.rhat[j] << ' ' << chains.ess[j]
              << '\n';
  for (const auto& chain : chains.draws) {
    for (std::size_t i = 0; i < chain.size(); i += 24) {
      const auto& x = chain[i];
      std::cout << "state " << model.log_density(x);
      for (auto v : x)
        std::cout << ' ' << v;
      std::cout << '\n';
    }
  }
  for (std::size_t t = 0; t < targets; ++t)
    std::cout << "target " << result.mean[t] << ' ' << result.process[t] << ' ' << result.parameters[t] << ' '
              << bands.low[t] << ' ' << bands.high[t] << '\n';
  return 0;
}

} // namespace melbourne
