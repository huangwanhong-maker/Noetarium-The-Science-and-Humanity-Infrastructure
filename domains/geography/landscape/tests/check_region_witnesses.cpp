#include <geography/landscape/witnesses.hpp>
#include <geography/disaggregation/plan.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <string_view>

namespace {
using namespace geography::landscape;
using calx::verification::Suite;

void completions(Suite& suite) {
  std::mt19937 rng(8701);
  for (auto adjacency : {Neighbours::sides, Neighbours::sides_and_corners}) {
    Frame fg{3, 3, 20, 20, adjacency}, bg = fg;
    bg.neighbours = adjacency == Neighbours::sides ? Neighbours::sides_and_corners : Neighbours::sides;
    bool distinct = true, nested = true, bounded = true, rank = true, sharp = true;
    std::size_t count = 0;
    for (int i = 0; i < 500; ++i) {
      Envelope intervals(9);
      std::vector<std::size_t> flexible;
      std::vector<double> weights(9);
      for (std::size_t j = 0; j < 9; ++j) {
        weights[j] = 1 + rng() % 100;
        if (i == 0)
          intervals[j] = j == 4 ? Range{0, 0} : Range{1, 1};
        else if (rng() % 3 == 0) {
          if (rng() % 2) intervals[j] = Range{0, 1};
          flexible.push_back(j);
        } else {
          double x = rng() % 2;
          intervals[j] = Range{x, x};
        }
      }
      auto result = locate(fg, intervals, .5, .5);
      rank &= result.rank() == image_persistence(fg, intervals).rank(.5);
      for (bool holes : {false, true}) {
        const auto& list = holes ? result.holes : result.patches;
        const auto mass = result.masses(weights, holes);
        if (list.empty()) continue;
        std::vector<double> smallest(list.size(), INFINITY), largest(list.size(), 0);
        for (unsigned mask = 0; mask < (1u << flexible.size()); ++mask) {
          Map full(9);
          auto code = [&](bool target) { return target != holes ? Cell::target : Cell::background; };
          for (std::size_t j = 0; j < 9; ++j)
            full[j] = code(intervals[j] && intervals[j]->lower >= .5);
          for (std::size_t k = 0; k < flexible.size(); ++k)
            full[flexible[k]] = code(mask & (1u << k));
          const auto map = analyse(holes ? bg : fg, full);
          std::set<std::size_t> labels;
          for (std::size_t k = 0; k < list.size(); ++k) {
            const auto& region = list[k];
            auto id = map.label[region.anchor].value();
            distinct &= labels.insert(id).second && (!holes || map.patches[id].edge.exterior_m == 0);
            for (auto j : region.core)
              nested &= map.label[j] == id;
            double total = 0;
            for (std::size_t j = 0; j < 9; ++j)
              if (map.label[j] == id) {
                nested &= std::binary_search(region.possible.begin(), region.possible.end(), j);
                total += weights[j];
              }
            bounded &= total >= mass[k].lower && total <= mass[k].upper;
            smallest[k] = std::min(smallest[k], total);
            largest[k] = std::max(largest[k], total);
            ++count;
          }
        }
        for (std::size_t k = 0; k < list.size(); ++k)
          sharp &= smallest[k] == mass[k].lower && largest[k] == mass[k].upper;
      }
    }
    suite.require("every reported class has a region", rank);
    suite.require("anchors stay distinct under all joint assignments", distinct);
    suite.require("the realized anchored component lies between core and outer region", nested);
    suite.require("nonnegative masses respect both bounds", bounded && count > 100);
    suite.require("all endpoint masses attained in the binary experiment", sharp);
  }
}

void population(Suite& suite) {
  namespace gd = geography::disaggregation;
  Envelope field{Range{1, 1}, Range{1, 1}, Range{0, 1}, Range{1, 1}, Range{0, 0}, Range{1, 1}};
  auto regions = locate({1, 6, 20, 20}, field, .7, .3);
  suite.require("two distinct anchors", regions.rank() == ImageRank{2, 0});
  const auto& first = regions.patches.at(0);
  suite.require("select the largest certain component",
                first.core == std::vector<std::size_t>{0, 1} && first.possible == std::vector<std::size_t>{0, 1, 2, 3});
  gd::Plan plan({{{20}, 100}}, 6, {{0, 0, {2}}, {0, 1, {4}}, {0, 2, {3}}, {0, 3, {1}}, {0, 4, {5}}, {0, 5, {5}}});
  gd::Ensemble model(gd::Parameters{{5}, .8});
  const auto map = plan.predict(model);
  auto mean = regions.masses(map.mean);
  suite.check("expected residents in the confirmed core", mean[0].lower - 30, 1e-12);
  suite.check("expected residents in the largest possible extension", mean[0].upper - 50, 1e-12);
  suite.check("unaffected second anchor", mean[1].upper - 25, 1e-12);
  std::vector<gd::Vector> weights(2, gd::Vector(6));
  for (auto j : first.core)
    weights[0][j] = 1;
  for (auto j : first.possible)
    weights[1][j] = 1;
  auto joint = plan.project(model, weights);
  suite.check("projection mean agrees", joint.mean[0] - mean[0].lower, 1e-12);
  suite.require("nested counts share uncertainty", joint.covariance(0, 1) > 0);
  calx::random::Stream rng(66, 0, 0, 1);
  bool ordered = true;
  for (int k = 0; k < 150; ++k) {
    auto sample = plan.draw(model, rng);
    auto masses = regions.masses(std::vector<double>(sample.target.begin(), sample.target.end()));
    ordered &= masses[0].lower <= masses[0].upper && masses[0].upper + masses[1].upper <= 100 &&
               masses[1].upper == masses[1].lower;
  }
  suite.require("each common draw respects support and the census total", ordered);
}

void invalid(Suite& suite) {
  auto reject = [&](auto task) {
    bool failed = false;
    try {
      task();
    } catch (const std::invalid_argument&) {
      failed = true;
    } catch (const std::overflow_error&) {
      failed = true;
    }
    suite.require("reject invalid bounds, site indices, dimensions or weights", failed);
  };
  Envelope full(2, Range{1, 1});
  Frame f{1, 2, 2, 3};
  auto result = locate(f, full, .5, .5);
  reject([&] { locate(f, full, .4, .5); });
  reject([&] { locate(f, full, INFINITY, .5); });
  reject([&] { result.masses(std::vector<double>{3}); });
  reject([&] { result.masses(std::vector<double>{2, -1}); });
  reject([&] { result.masses(std::vector<double>{2, NAN}); });
  reject([&] { result.masses(std::vector<double>(2, std::numeric_limits<double>::max())); });
  result.patches[0].core.push_back(2);
  reject([&] { result.masses(std::vector<double>{1, 1}); });
}

int scene() {
  Field field;
  for (int i = 0; i < 128 * 128; ++i) {
    int ok;
    double value;
    if (!(std::cin >> ok >> value)) return 2;
    field.push_back(ok ? std::optional{value} : std::nullopt);
  }
  for (auto degree : {4, 8}) {
    Frame frame{128, 128, 20, 20, degree == 4 ? Neighbours::sides : Neighbours::sides_and_corners};
    auto results = locate(frame, measurement_bounds(field, .03), .55, .45);
    for (bool holes : {false, true}) {
      const auto& list = holes ? results.holes : results.patches;
      auto areas = results.masses(std::vector<double>(field.size(), 400), holes);
      for (std::size_t j = 0; j < list.size(); ++j) {
        std::cout << degree << " " << holes << " " << list[j].anchor << " " << std::size_t(areas[j].lower) << " "
                  << std::size_t(areas[j].upper);
        for (auto k : list[j].core)
          std::cout << " " << k;
        std::cout << " |";
        for (auto k : list[j].possible)
          std::cout << " " << k;
        std::cout << "\n";
      }
    }
  }
  return 0;
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--scene") return scene();
  calx::verification::Suite suite;
  completions(suite);
  population(suite);
  invalid(suite);
  return suite.done();
}
