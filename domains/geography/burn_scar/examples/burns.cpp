// Two public 17 x 17 image stacks. The Python adapter supplies complete,
// contiguous composite calendars including explicit absent observations.
#include <geography/burn_scar/agreement.hpp>
#include <array>
#include <iomanip>
#include <iostream>

namespace {
using namespace geography::burn_scar;
constexpr double floor_index = .06;
constexpr std::array thresholds{2., 2.5, 3., 3.5, 4., 4.5, 5., 5.5, 6., 6.5, 7.};
constexpr int cells = 17 * 17;
struct Cell {
  int label;
  int clear = 0;
  std::vector<Contrast> previous, event;
  std::vector<Season> summers;
};
using Site = std::vector<Cell>;
Cell read(int year) {
  Cell out;
  std::cin >> out.label;
  std::vector<Frame> frames;
  for (int y = year - 8; y <= year + 5; ++y) {
    for (int first = 1; first <= 361; first += 8) {
      Terra r{};
      std::cin >> r.day;
      std::optional<Terra> pixel;
      if (r.day >= 0) {
        std::cin >> r.red >> r.nir >> r.swir2 >> r.qc >> r.state;
        pixel = r;
      }
      frames.push_back(mod09a1(y, first, pixel));
      out.clear += frames.back().clear.has_value();
    }
  }
  auto series = std::span<const Frame>(frames);
  Baseline base(series.first(7 * 46), 20, 4, .8);
  auto season = [&](int y, int first, int slots) {
    return compare(base, series.subspan(46 * (y - year + 8) + (first - 1) / 8, slots));
  };
  out.previous = season(year - 1, 121, 26);
  out.event = season(year, 121, 26);
  for (int i = 1; i <= 5; ++i)
    out.summers.push_back(summarize(season(year + i, 185, 10)));
  return out;
}
Site read_site(int year) {
  Site site;
  for (int i = 0; i < cells; ++i)
    site.push_back(read(year));
  return site;
}
std::vector<Footprint> labelled(const Site& site) {
  std::vector<Footprint> rows;
  for (const auto& x : site)
    if (x.label >= 0) rows.push_back({monitor(x.event, {5, 3, 3}, floor_index).timing.peak, x.label == 1});
  return rows;
}
unsigned bits(const Persistence& p) {
  unsigned result = 0;
  for (auto i : p.first_ends)
    result |= (1u << i);
  return result;
}
int index(std::optional<std::size_t> i) { return i ? int(*i) : -1; }
void write(const Site& site, int year, double threshold) {
  auto a = agreement(labelled(site), threshold);
  std::cout << "agreement " << year << ' ' << a.positive_area << ' ' << a.negative_area << ' ' << a.sensitivity.low << ' '
            << a.sensitivity.high << ' ' << a.specificity.low << ' ' << a.specificity.high << ' ' << a.auc.low << ' '
            << a.auc.high << '\n';
  for (int i = 0; i < cells; ++i) {
    const Cell& x = site[i];
    Rule rule{5, 3, threshold};
    auto previous = monitor(x.previous, rule, floor_index);
    auto evidence = monitor(x.event, rule, floor_index);
    auto wide = monitor(x.event, rule, floor_index, true);
    auto acquisition = [&](std::optional<std::size_t> j) { return j ? x.event[*j].frame.clear->day : -1; };
    std::cout << "cell " << year << ' ' << i << ' ' << x.clear << ' ' << evidence.usable;
    for (auto& p : {previous.timing, evidence.timing, wide.timing})
      std::cout << ' ' << p.peak.low << ' ' << p.peak.high << ' ' << index(p.certain_by) << ' ' << bits(p);
    std::cout << ' ' << acquisition(evidence.predecessor) << ' ' << acquisition(evidence.crossing);
    for (auto c : {Channel::nbr, Channel::ndvi}) {
      auto result = recovery(x.summers, c, 2, .06);
      std::cout << ' ' << index(result.certain_by) << ' ' << bits(result);
    }
    std::cout << '\n';
    for (auto& s : x.summers) {
      std::cout << "summer " << year << ' ' << i << ' ' << s.year << ' ' << s.usable;
      for (auto v : {s.nbr, s.ndvi})
        std::cout << ' ' << v.available.value_or(geography::remote_sensing::missing) << ' ' << v.full.low << ' '
                  << v.full.high;
      std::cout << '\n';
    }
  }
}
} // namespace

int main() {
  std::cin.exceptions(std::ios::failbit | std::ios::badbit);
  std::cout << std::setprecision(17);
  auto first = read_site(2011);
  auto cut = geography::burn_scar::select(labelled(first), thresholds);
  std::cout << "cut " << cut.threshold << ' ' << cut.balanced_accuracy << '\n';
  write(first, 2011, cut.threshold);
  // Freeze the threshold before reading California.
  write(read_site(2020), 2020, cut.threshold);
}
