#include <geography/scan/scan.hpp>
#include <calx/verification/check.hpp>
#include "inventory.hpp"

#include <array>
#include <cmath>
#include <limits>
#include <numeric>
#include <set>
#include <stdexcept>
#include <vector>

namespace {
using namespace geography::scan;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

Windows family() {
  Windows w(4);
  for (Window x : std::vector<Window>{{0}, {1}, {0, 1}, {2, 3}, {2}})
    w.add(x);
  return w;
}

void geometry(Suite& s) {
  const std::array square{Point{0, 0}, Point{1, 0}, Point{0, 1}, Point{1, 1}};
  const auto discs = Windows::discs(square, std::array{2., 1., 0., 1.});
  s.require("exclude full discs and deduplicate radii", discs.members().size() == 8);
  s.require("radius includes all boundary ties", discs.members().contains({0, 1, 2}));
  s.require("no sorting artefact on the boundary", !discs.members().contains({0, 1}));
  const auto same = Windows::discs(std::array{Point{0, 0}, Point{0, 0}, Point{0, 9}}, std::array{0.});
  s.require("coincident sites stay together", same.members() == std::set<Window>{{0, 1}, {2}});

  morphe::combinatorics::WeightedAdjacency graph{{{1, 2}, {2, 5}}, {{2, 1}}, {{3, 0}}, {}};
  auto service = Windows::service_areas(graph, std::array{0., 1., 2., 3.});
  s.require("include zero cost arcs", service.members().contains({2, 3}) && !service.members().contains({2}));
  s.require("outward travel only", service.members().contains({3}) && service.members().contains({0, 1}) &&
                                       !service.members().contains({0, 1, 2}));
  s.require("one shortest path across several arcs", service.members().contains({1, 2, 3}));
  graph[0][0].to = 4;
  s.require("missing vertex", rejects([&] { Windows::service_areas(graph, std::array{1.}); }));
  graph[0][0] = {0, -1};
  s.require("negative travel time", rejects([&] { Windows::service_areas(graph, std::array{1.}); }));
  s.require("invalid radius", rejects([&] { Windows::discs(square, std::array{-1.}); }));
  s.require("missing coordinates",
            rejects([&] { Windows::discs(std::array{Point{NAN, 0}, Point{0, 0}}, std::array{1.}); }));
  auto w = family();
  w.add({1, 0});
  s.require("equivalent reports merged", w.members().size() == 5);
  for (const Window& a : std::vector<Window>{{}, {1, 1}, {4}, {0, 1, 2, 3}})
    s.require("invalid custom window rejected", rejects([&] { w.add(a); }));
}

void likelihood(Suite& s) {
  const auto w = family();
  const std::array data{Binary{{3, 2, 1, 2}, {3, 0, 0, 0}}};
  const auto result = bernoulli(w, data);
  s.require("binary maximum", result.strongest().sites == Window{0});
  s.check("null inside expectation", result.strongest().expected - 1.125, 0);
  s.require("no invented significance", !result.strongest().adjusted_p && result.null_maxima.empty());
  s.check("binary boundary table", result.strongest().log_ratio - 5.292505905263857, 3e-14);
  s.check("binary paired locations", result.windows[1].log_ratio - 1.9274475702175748, 3e-14);
  const auto other = bernoulli(w, std::array{Binary{{3, 2, 1, 2}, {0, 2, 1, 2}}}, {Direction::low});
  for (std::size_t i = 0; i < result.windows.size(); ++i)
    s.check("swap labels and direction", result.windows[i].log_ratio - other.windows[i].log_ratio, 1e-14);

  const std::array combined{data.front(), Binary{{2, 3, 2, 1}, {0, 3, 1, 0}}};
  const auto strat = bernoulli(w, combined);
  const auto neg = bernoulli(w, combined, {Direction::low});
  const auto both = bernoulli(w, combined, {Direction::either});
  const std::array high{5.292505905263857, 2.1980241747664166, 3.043165326788623, 0., 0.};
  const std::array low{1.7260924347106852, 0., 1.1336228219041846, .5121491723605547, 2.1980241747664166};
  for (std::size_t i = 0; i < high.size(); ++i) {
    s.check("stratified high vs scipy", strat.windows[i].log_ratio - high[i], 3e-14);
    s.check("stratified low vs scipy", neg.windows[i].log_ratio - low[i], 3e-14);
    s.check("two sided maximum per window", both.windows[i].log_ratio - std::max(high[i], low[i]), 3e-14);
  }
  s.require("two-sided polarity", both.windows.back().direction == Direction::low);
  const std::array events{Events{{2., 1., 4., 3.}, {2, 1, 0, 0}}};
  const auto count = poisson(w, events);
  s.require("Poisson maximum", count.strongest().sites == Window{0, 1} && count.strongest().observed == 3);
  s.check("Poisson likelihood vs scipy", count.windows[0].log_ratio - 1.532476871297972, 1e-14);
  s.check("Poisson maximum vs scipy", count.strongest().log_ratio - 3.6119184129778086, 1e-14);
  const auto scaled = poisson(w, std::array{Events{{2.e-23, 1.e-23, 4.e-23, 3.e-23}, {2, 1, 0, 0}}});
  for (std::size_t i = 0; i < count.windows.size(); ++i)
    s.check("exposure unit change", scaled.windows[i].log_ratio - count.windows[i].log_ratio, 1e-13);
  const auto near = poisson(w, std::array{Events{{1, 1, 1, 1}, {1000000001, 999999999, 1000000000, 1000000000}}});
  s.check("deviance near equality", near.strongest().log_ratio - 2.e-9 / 3, 1e-17);

  auto constant = bernoulli(w, std::array{Binary{{1, 1, 1, 1}, {0, 0, 0, 0}}, data.front()});
  s.check("uninformative stratum", constant.strongest().log_ratio - result.strongest().log_ratio, 0);
  const auto sparse = poisson(w, std::array{Events{{0., 1., 2., 0.}, {0, 1, 4, 0}}});
  s.require("windows without support excluded", sparse.excluded == 1 && sparse.windows.size() == 4);
}

void probabilities(Suite& s) {
  const auto w = family();
  const std::array data{Binary{{3, 2, 1, 2}, {3, 0, 0, 0}}};
  const auto b = bernoulli(w, data, {Direction::high, 25000, 71});
  const auto p = poisson(w, std::array{Events{{2., 1., 4., 3.}, {2, 1, 0, 0}}}, {Direction::high, 25000, 71});
  // reference.py enumerates 56 individual label sets and 64 ordered event allocations.
  s.check("null over full family vs exhaustive binary", *b.strongest().adjusted_p - 2. / 56, .005);
  s.check("null over full family vs exhaustive Poisson", *p.strongest().adjusted_p - .027, .005);
  const auto prefix = bernoulli(w, data, {Direction::high, 31, 71});
  s.require("reproducible prefix",
            std::equal(prefix.null_maxima.begin(), prefix.null_maxima.end(), b.null_maxima.begin()));
  for (const auto& r : b.windows) {
    std::size_t extreme = 0;
    for (double value : b.null_maxima)
      extreme += value + 1e-12 >= r.log_ratio;
    s.check("p including ties and observed assignment", *r.adjusted_p - (extreme + 1.) / 25001, 1e-14);
    s.require("minimum adjusted p at strongest window", *r.adjusted_p >= *b.strongest().adjusted_p);
  }
  Windows only(4);
  only.add({0});
  const auto single = bernoulli(only, data, {Direction::high, 25000, 71});
  s.require("search penalty", *single.strongest().adjusted_p < *b.strongest().adjusted_p);
  const auto perfect = bernoulli(w, std::array{Binary{{100, 100, 100, 100}, {100, 0, 0, 0}}}, {Direction::either, 31, 73});
  s.check("Monte Carlo lower bound", *perfect.strongest().adjusted_p - 1. / 32, 0);
  const auto equal = poisson(w, std::array{Events{{1, 1, 1, 1}, {1, 1, 1, 1}}}, {Direction::high, 31, 73});
  s.check("no clustering", *equal.strongest().adjusted_p - 1, 0);
}

void conservation(Suite& s) {
  const Binary units{{0, 5, 0, 2, 8}, {0, 3, 0, 0, 1}};
  const Events events{{.01, 0, 3, 1, 8}, {1, 0, 2, 7, 5}};
  const auto tb = detail::validate(units, 5), te = detail::validate(events, 5);
  bool fixed = true, bounded = true, zeros = true;
  double binary_first = 0, poisson_first = 0;
  constexpr std::uint32_t draws = 10000;
  for (std::uint32_t i = 0; i < draws; ++i) {
    const auto b = detail::draw(units, tb, {14, i, 0});
    const auto p = detail::draw(events, te, {14, i, 1});
    fixed &= detail::checked_sum(b) == 4 && detail::checked_sum(p) == 15;
    for (std::size_t j = 0; j < b.size(); ++j)
      bounded &= b[j] <= units.units[j];
    zeros &= p[1] == 0 && b[0] == 0 && b[2] == 0;
    binary_first += b[1];
    poisson_first += p[0];
  }
  s.require("both null samples condition on their own total", fixed);
  s.require("binary randomizations respect capacity", bounded);
  s.require("zero exposure stays empty", zeros);
  s.check("binary mean from exchangeable labels", binary_first / draws - 4. / 3, .03);
  s.check("event mean follows offset", poisson_first / draws - .15 / 12.01, .005);
  const auto w = family();
  const std::array all{Binary{{1, 1, 1, 1}, {1, 1, 1, 1}}, Binary{{0, 0, 0, 0}, {0, 0, 0, 0}},
                       Binary{{3, 2, 1, 2}, {3, 0, 0, 0}}};
  const auto out = bernoulli(w, all, {Direction::high, 999, 7});
  s.check("include deterministic marks in totals", out.strongest().expected - 2.125, 1e-14);
  s.require("deterministic layer cannot create a contrast",
            out.strongest().observed == 4 && *out.strongest().adjusted_p < .08);
}
void invalid(Suite& s) {
  auto w = family();
  for (const auto& bad : std::vector<Binary>{{{0, 1, 1, 1}, {1, 0, 0, 0}},
                                             {{1, -1, 1, 1}, {0, 0, 0, 1}},
                                             {{1, 1, 1, 1}, {0, 0, 0, 0}},
                                             {{1, 1, 1, 1}, {1, 1, 1, 1}},
                                             {{1, 1}, {0, 1}},
                                             {{1, 1, 1, 1}, {-1, 0, 1, 0}}})
    s.require("invalid binary data", rejects([&] { bernoulli(w, std::array{bad}); }));
  for (const auto& bad : std::vector<Events>{{{0, 1, 1, 1}, {1, 0, 0, 0}},
                                             {{1, -1, 1, 1}, {0, 0, 0, 1}},
                                             {{NAN, 1, 1, 1}, {0, 0, 0, 1}},
                                             {{1, 1, 1, 1}, {0, 0, 0, 0}},
                                             {{1, 1}, {0, 1}},
                                             {{1, 1, 1, 1}, {-1, 0, 1, 0}}})
    s.require("invalid count data", rejects([&] { poisson(w, std::array{bad}); }));
  s.require("empty strata", rejects([&] { poisson(w, {}); }));
  s.require("no candidate", rejects([&] { bernoulli(Windows(2), std::array{Binary{{1, 2}, {0, 1}}}); }));
}
} // namespace
int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--tree-grid") return tree_grid();
  if (argc != 1) return 2;
  Suite s;
  geometry(s);
  likelihood(s);
  probabilities(s);
  conservation(s);
  invalid(s);
  return s.done();
}
