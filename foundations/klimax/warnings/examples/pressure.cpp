// Replay Rijke tube records summarized into disjoint 50 ms intervals.
// Raw samples, timestamps and archive identities are checked in pressure.py.
#include <klimax/warnings/episodes.hpp>
#include <klimax/warnings/evidence.hpp>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <string>

namespace {
using namespace klimax::warnings;
constexpr size_t warmup = 5;
struct Run {
  std::string kind;
  size_t id;
  Row pressure, relative;
  Times events;
};
Run read() {
  Run r;
  size_t n = 0;
  if (!(std::cin >> r.kind >> r.id >> n) || (r.kind != "fixed" && r.kind != "ramp") || n <= warmup || n > 100000)
    throw std::invalid_argument("invalid run header");
  r.pressure.resize(n);
  for (Real& v : r.pressure)
    if (!(std::cin >> v) || !std::isfinite(v) || v <= 0) throw std::invalid_argument("invalid amplitude");
  for (size_t i = 0; i + 1 < n; ++i)
    if (r.pressure[i] > 100 && r.pressure[i + 1] > 100) {
      r.events.push_back(i); // retrospective start, not confirmation time
      break;
    }
  const Real base = std::accumulate(r.pressure.begin(), r.pressure.begin() + warmup, Real(0)) / warmup;
  for (auto v : r.pressure)
    r.relative.push_back(std::log(v / base));
  return r;
}
void report(const Run& run, const std::string& policy, const Times& issues) {
  // Build the whole stream before applying the evaluation mask.
  // At t=event the last block available ends at onset and contains
  // only the preceding pressure samples.
  const size_t through = run.events.empty() ? run.pressure.size() : run.events.front();
  Times selected;
  for (auto t : issues)
    if (t <= through) selected.push_back(t);
  for (auto lead : {Lead{2, 40}, Lead{10, 40}, Lead{2, 200}}) {
    const auto score = audit(selected, run.events, 0, through, lead);
    std::cout << "case " << run.kind << ' ' << run.id << ' ' << policy << ' ' << lead.minimum << ' ' << lead.maximum << ' '
              << through << ' ' << run.events.size() << ' ' << selected.size() << ' '
              << (selected.empty() ? 0 : selected.front()) << ' ' << (score.hits.empty() ? 0 : score.hits.front().lead())
              << ' ' << score.false_alerts.size() << ' ' << score.redundant.size() << ' ' << score.censored.size() << ' '
              << score.missed.size() << '\n';
  }
}

void replay(const Run& run, Real cutoff, bool verbose) {
  const std::vector<Prior> experts{
      {{0, 0}, {.04L, .04L}, 2, .005L, 1}, {{0, 0}, {.04L, .04L}, 2, .005L, .95L}, {{0, 0}, {.04L, .04L}, 2, .005L, .80L}};
  Monitor monitor(.01L, .05L, experts, {}, .01L);
  Gate level({cutoff, cutoff / 2, 2, 10}), adaptive({monitor.evidence().threshold(), 0, 1, 10});
  Times alarms, change;
  for (size_t i = 1; i < run.relative.size(); ++i) {
    const auto result = monitor.observe(Row{1, std::log(run.pressure[i - 1])}, std::log(run.pressure[i]));
    if (i >= warmup && level.push(run.relative[i])) alarms.push_back(i + 1);
    if (adaptive.push(result.log_e)) change.push_back(i + 1);
    if (verbose)
      std::cout << "path " << run.kind << ' ' << run.id << ' ' << i + 1 << ' ' << run.pressure[i] << ' ' << run.relative[i]
                << ' ' << result.predictive << ' ' << result.cumulative << ' ' << result.log_e << ' ' << result.peak
                << '\n';
  }
  report(run, "level", alarms);
  report(run, "change", change);
}
int run(bool verbose) {
  std::vector<Run> runs;
  Row maxima;
  for (size_t i = 0; i < 23; ++i) {
    auto& r = runs.emplace_back(read());
    if (r.kind == "fixed") {
      if (!r.events.empty()) throw std::invalid_argument("event in a control");
      maxima.push_back(*std::max_element(r.relative.begin() + warmup, r.relative.end()));
    }
  }
  std::cin >> std::ws;
  if (!std::cin.eof() || maxima.size() != 10) throw std::invalid_argument("unexpected record count");
  std::cout << std::setprecision(17);
  size_t j = 0;
  for (const auto& r : runs) {
    auto cal = maxima;
    if (r.kind == "fixed") cal.erase(cal.begin() + j++);
    auto threshold = calibrate(cal, .1L);
    std::cout << "cutoff " << r.kind << ' ' << r.id << ' ' << threshold.threshold.value() << ' ' << threshold.bound
              << '\n';
    replay(r, threshold.threshold.value(), verbose);
  }
  return 0;
}
} // namespace
int main(int argc, char** argv) {
  try {
    if (argc > 2 || (argc == 2 && std::string(argv[1]) != "--detail"))
      throw std::invalid_argument("use --detail for prefix scores");
    return run(argc == 2);
  } catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
