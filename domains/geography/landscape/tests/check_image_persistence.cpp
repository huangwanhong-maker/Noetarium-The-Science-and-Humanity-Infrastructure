#include <geography/landscape/persistence.hpp>

#include <calx/verification/check.hpp>
#include <morphe/topology/cubical.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <random>
#include <string_view>

namespace {
using namespace geography::landscape;
namespace mt = morphe::topology;
using calx::verification::Suite;

constexpr auto four = Neighbours::sides, eight = Neighbours::sides_and_corners;
constexpr auto unknown = Missing::unconstrained;
constexpr auto absent = Missing::background;
constexpr auto filled = Missing::target;

// Instead of sweeping component labels, build the full cellular
// inclusion as a two-step filtration, then reduce the mod-2 boundary.
ImageRank direct(Frame frame, const Envelope& envelope, Missing policy, double high, double low) {
  std::vector<mt::CubicalFiltration::Stage> stages(envelope.size());
  for (std::size_t i = 0; i < envelope.size(); ++i) {
    const auto& r = envelope[i];
    if (r ? r->lower >= high : policy == filled)
      stages[i] = 0;
    else if (r ? r->upper >= low : policy != absent)
      stages[i] = 1;
  }
  auto kind = frame.neighbours == four ? mt::CubicalSamples::vertices : mt::CubicalSamples::top_cells;
  mt::CubicalFiltration nested({frame.rows, frame.columns}, kind, stages);
  ImageRank rank;
  auto diagram = nested.diagram();
  for (const auto& bar : diagram.intervals)
    if (bar.birth == 0 && bar.essential()) ++(bar.dimension == 0 ? rank.patches : rank.holes);
  return rank;
}

void small(Suite& suite) {
  Frame line{1, 3, 10, 20};
  Envelope ridge{Range{7, 8}, Range{2, 4}, Range{6, 8}};
  auto p = image_persistence(line, ridge);
  suite.require("activation waits for a certain foreground site", p.rank(8) == ImageRank{});
  suite.require("two independent patches at six", p.rank(6) == ImageRank{2, 0});
  suite.require("merge occurs at the possible bridge", p.rank(6, 4) == ImageRank{1, 0});
  suite.require("right-continuous tie convention in descending order",
                p.rank(6, std::nextafter(4., 5.)) == ImageRank{2, 0});
  suite.require("bridge and initial mark retained",
                p.patches.front().birth_site == 2 && p.patches.front().death_site == 1);
  suite.require("outside of a line has no bounded component", p.holes.empty());
  ridge[1] = Range{1, 7};
  suite.require("invisible merge before marking", image_persistence(line, ridge).patches.size() == 1);

  Frame square{3, 3, 20, 20};
  Envelope ring(9, Range{6, 9});
  ring[4] = Range{1, 3};
  for (auto adj : {four, eight}) {
    square.neighbours = adj;
    auto x = image_persistence(square, ring);
    suite.require("common ring alive on (3,6]",
                  x.rank(6, 3.01) == ImageRank{1, 1} && x.rank(3).holes == 0 && x.rank(7).holes == 0);
    suite.require("centre is the possible filling",
                  x.holes.size() == 1 && x.holes[0].death_site == 4 && x.holes[0].birth == 6 && x.holes[0].death == 3);
    ring[4].reset();
    auto y = image_persistence(square, ring, absent);
    suite.require("fixed background leaves an essential hole", y.rank(-1e6).holes == 1 && !y.holes.front().death);
    suite.require("a free centre cannot certify any hole", image_persistence(square, ring).holes.empty());
    ring[4] = Range{1, 3};
  }

  Frame box{2, 2, 5, 5};
  Envelope diag{Range{1, 1}, Range{0, 0}, Range{0, 0}, Range{1, 1}};
  suite.require("side adjacency", image_persistence(box, diag).rank(1).patches == 2);
  box.neighbours = eight;
  suite.require("corner adjacency", image_persistence(box, diag).rank(1).patches == 1);
  auto empty = Envelope(4);
  suite.require("no guaranteed class with no observation", image_persistence(box, empty).patches.empty());
  suite.require("permanent all-target patch", image_persistence(box, empty, filled).rank(1e8, -1e8) == ImageRank{1, 0});
  Frame cross{3, 3, 10, 10, four};
  Envelope diagonal_gap(9, Range{1, 1});
  diagonal_gap[0] = diagonal_gap[4] = Range{0, 0};
  suite.require("a diagonal leak connects to the exterior", image_persistence(cross, diagonal_gap).rank(.1).holes == 0);
  cross.neighbours = eight;
  suite.require("closed pixels seal the same leak", image_persistence(cross, diagonal_gap).rank(.1).holes == 1);

  // Both endpoint diagrams have a patch. Those two patches are spatially
  // unrelated, and both masks permit the entire frame to be empty.
  auto possible = image_persistence(line, Envelope{Range{0, 1}, Range{0, 0}, Range{0, 1}});
  suite.require("a possible patch need not be forced", possible.rank(.5).patches == 0);
}

void cross_check(Suite& suite) {
  std::mt19937 rng(541);
  for (auto adj : {four, eight}) {
    for (auto rule : {unknown, absent, filled}) {
      bool equal = true, endpoints = true, lower_bound = true;
      for (int iter = 0; iter < 100; ++iter) {
        Frame frame{1 + rng() % 5, 1 + rng() % 6, 20, 20, adj};
        Envelope support(frame.grid().size());
        Field sample(support.size());
        for (std::size_t j = 0; j < support.size(); ++j) {
          if (rng() % 6 == 0) {
            sample[j] = rule == filled ? 10. : rule == absent ? -10. : double(rng() % 6);
            continue;
          }
          double a = int(rng() % 4) - 1;
          double b = a + rng() % 3;
          support[j] = Range{a, b};
          sample[j] = (a + b) * .5;
        }
        const auto bars = image_persistence(frame, support, rule);
        const auto observed = image_persistence(frame, measurement_bounds(sample));
        for (auto list : {&bars.patches, &bars.holes})
          for (const auto& b : *list) {
            if (b.birth) endpoints &= b.birth_site && support.at(*b.birth_site)->lower == *b.birth;
            if (b.death) endpoints &= b.death_site && support.at(*b.death_site)->upper == *b.death;
            if (b.birth && b.death) endpoints &= *b.birth > *b.death;
          }
        for (int high = -2; high <= 5; ++high)
          for (int low = -2; low <= high; ++low) {
            auto estimate = bars.rank(high, low);
            equal &= estimate == direct(frame, support, rule, high, low);
            auto actual = observed.rank(high, low);
            lower_bound &= estimate.patches <= actual.patches && estimate.holes <= actual.holes;
          }
      }
      suite.require("all 3,600 inclusions agree with cubical boundary reduction", equal);
      suite.require("endpoints identify lower and upper sample events", endpoints);
      suite.require("image ranks bound a simultaneous completion", lower_bound);
    }
  }
}

void invalid(Suite& s) {
  auto rejected = [&](auto f) {
    bool threw = false;
    try {
      f();
    } catch (const std::invalid_argument&) {
      threw = true;
    }
    s.require("invalid grid, bounds, policy or query rejected", threw);
  };
  Frame one{1, 1, 20, 20};
  rejected([&] { image_persistence(one, Envelope{}); });
  rejected([&] { image_persistence(one, Envelope{Range{2, 1}}); });
  rejected([&] { image_persistence(one, Envelope{Range{NAN, 1}}); });
  rejected([&] { image_persistence(one, Envelope(1), Missing(8)); });
  rejected([&] { measurement_bounds({2}, -1); });
  rejected([&] { measurement_bounds({2}, INFINITY); });
  rejected([&] { measurement_bounds({NAN}, 1); });
  rejected([&] { measurement_bounds({std::numeric_limits<double>::max()}, std::numeric_limits<double>::max()); });
  rejected([&] { (void)ImagePersistence{}.rank(0, 1); });
  rejected([&] { (void)ImagePersistence{}.rank(NAN); });
  rejected([&] { (void)ThresholdBar{}.spans(2, INFINITY); });
}

int scene() {
  Field f;
  for (int i = 0; i < 128 * 128; ++i) {
    int ok;
    double value;
    if (!(std::cin >> ok >> value)) return 2;
    f.push_back(ok ? std::optional{value} : std::nullopt);
  }
  std::cout << std::setprecision(17);
  for (auto adj : {four, eight})
    for (auto missing : {absent, filled, unknown})
      for (double error : {0., .03}) {
        Frame frame{128, 128, 20, 20, adj};
        auto result = image_persistence(frame, measurement_bounds(f, error), missing);
        for (int high = 3; high <= 16; ++high)
          for (int low = 3; low <= high; ++low) {
            auto rank = result.rank(high / 20., low / 20.);
            std::cout << (adj == four ? 4 : 8) << " "
                      << (missing == absent   ? "bg"
                          : missing == filled ? "fg"
                                              : "free")
                      << " " << error << " " << high << " " << low << " " << rank.patches << " " << rank.holes << "\n";
          }
      }
  return 0;
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--scene") return scene();
  calx::verification::Suite suite;
  small(suite);
  cross_check(suite);
  invalid(suite);
  return suite.done();
}
