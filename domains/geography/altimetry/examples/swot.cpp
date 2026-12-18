// Read normalized matches from check_swot.py. The held-out gauge values
// never enter the model, the hypsometry or the stage constraints.
#include <geography/altimetry/coverage.hpp>
#include <geography/altimetry/storage.hpp>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace geography::altimetry;
constexpr std::int64_t start_2025 = 1735689600;
constexpr Noise model{.10, .05, 1.5, .04};

void reservoir(const Calibration& fit, std::span<const Pair> earlier, std::span<const Pair> later) {
  std::vector<Survey> survey;
  for (const auto& p : earlier) {
    const auto& x = p.lake;
    // Uniform weights, since the product SD omits several sources of
    // shoreline uncertainty and the area sample spans multiple tracks.
    survey.push_back({x.height, x.area, 1});
  }
  const Hypsometry curve(survey);
  std::cout << "curve " << curve.knots().size() << " " << curve.pools() << "\n";
  for (std::size_t k = 0; k < curve.knots().size(); ++k) {
    auto z = curve.knots()[k];
    std::cout << "knot " << k << " " << z.height << " " << z.area << " " << z.volume << "\n";
  }
  const auto& first = later.front().lake;
  const auto start = predict(fit, first);
  std::vector<Reading> bands;
  for (const auto& row : later) {
    const auto& x = row.lake;
    const auto level = predict(fit, x);
    bands.push_back({(x.time - first.time) / 86400., level.stage - .25, level.stage + .25});
    if (x.time == first.time) continue;
    const auto direct = two_point(first.height, x.height, first.area, x.area);
    const auto radial = two_point(first.height, x.height, first.area, x.area, Shape::linear_radius);
    const auto corrected = two_point(start.stage, level.stage, first.area, x.area);
    const auto sigma = direct.estimate.standard_error(std::array{first.height_sd, x.height_sd, first.area_sd, x.area_sd});
    const auto delta = difference_sd(fit, first, x);
    const auto& g = corrected.estimate.gradient;
    const auto adjusted_sd = std::hypot(g[1] * delta, g[2] * first.area_sd, g[3] * x.area_sd);
    std::cout << "storage " << x.time << " " << direct.ordered << " " << direct.estimate.volume << " "
              << radial.estimate.volume << " " << corrected.estimate.volume << " " << sigma << " " << adjusted_sd << " "
              << curve.contains(x.height);
    if (curve.contains(first.height) && curve.contains(x.height)) {
      auto z = curve.change(first.height, x.height);
      std::cout << " " << z.estimate.volume << " " << z.lower << " " << z.upper;
    }
    std::cout << "\n";
  }
  for (int scenario : {0, 1}) {
    if (scenario)
      for (auto& r : bands) {
        r.low -= .25;
        r.high += .25;
      }
    const auto required = minimum_rate(bands);
    const auto path = Envelope(bands, .15);
    const auto bounds = path.summarize(682);
    std::cout << "coverage " << scenario << " " << required.rate << " " << bounds.duration << " " << bounds.max_gap << " "
              << bounds.average.low << " " << bounds.average.high << " " << bounds.days_at_or_below.low << " "
              << bounds.days_at_or_below.high << "\n";
    for (int t = 0; t <= static_cast<int>(bounds.duration); ++t) {
      auto v = path.at(t);
      std::cout << "day " << scenario << " " << t << " " << v.low << " " << v.high << "\n";
    }
  }
}

void validate_site(const std::string& site, const std::vector<Match>& rows, std::vector<LakeScores>& lakes) {
  const bool calamus = site == "BOR287";
  const auto audit = screen(rows, {calamus ? 43200 : 3600});
  std::cout << "screen " << site;
  for (auto s : audit.status)
    std::cout << " " << static_cast<int>(s);
  std::cout << "\n";
  std::vector<Pair> earlier, later;
  for (auto p : audit.selected) {
    if (p.gauge_time < start_2025 && p.lake.time < start_2025) earlier.push_back(p);
    if (p.gauge_time >= start_2025 && p.lake.time >= start_2025) later.push_back(p);
  }
  if (earlier.size() < 8 || later.size() < 3) return;
  auto baseline = model;
  baseline.track_sd = 0;
  const auto shared = calibrate(earlier, baseline);
  const auto fit = calibrate(earlier, model);
  auto a = evaluate(shared, later), b = evaluate(fit, later);
  std::cout << "score " << site << " " << earlier.size() << " " << b.observations << " " << b.unseen << " " << fit.clipped
            << " " << a.rmse << " " << a.mae << " " << a.bias << " " << a.covered << " " << b.rmse << " " << b.mae << " "
            << b.bias << " " << b.covered << " " << shared.offset << " " << fit.offset << " " << fit.variance << "\n";
  for (auto p : later) {
    const auto& x = p.lake;
    auto value = predict(fit, x, static_cast<double>(std::abs(p.gauge_time - x.time)));
    std::cout << "height " << site << " " << x.time << " " << x.track << " " << value.stage << " " << value.sd << "\n";
  }
  if (calamus)
    reservoir(fit, earlier, later);
  else
    lakes.push_back({b.observations, a.rmse, b.rmse});
}
void run() {
  std::map<std::string, std::vector<Match>> sites;
  std::string name;
  while (std::cin >> name) {
    Match m{};
    auto& p = m.pair;
    auto& x = p.lake;
    auto& f = m.flags;
    if (!(std::cin >> x.time >> x.track >> x.height >> x.height_sd >> x.area >> x.area_sd >> p.gauge_time >> p.stage >>
          f.quality >> f.crossover >> f.ice >> f.partial))
      throw std::runtime_error("Invalid match");
    sites[name].push_back(m);
  }
  if (!sites.contains("BOR287")) throw std::runtime_error("Missing Calamus panel");
  std::vector<LakeScores> lakes;
  for (auto& [site, rows] : sites)
    validate_site(site, rows, lakes);
  for (auto w : {Weight::overpass, Weight::lake}) {
    const auto paired = compare(lakes, w);
    std::cout << "comparison " << static_cast<int>(w) << " " << paired.baseline << " " << paired.candidate << " "
              << paired.difference << " " << paired.jackknife_se << " " << paired.improved << "\n";
  }
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  try {
    run();
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
