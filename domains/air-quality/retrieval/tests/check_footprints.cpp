#include "common.hpp"
#include <air_quality/retrieval/collocation.hpp>

#include <array>
#include <random>

namespace {
void screening(Suite& s) {
  const Screen filter{100, 200, .75, .5};
  const std::vector<Footprint> data = {{99, 10, 10, 1.}, {200, 20, 20, .99},        {100, 4, 2, .76},
                                       {199, 6, 6, .8},  {126, 5, 5, .75},          {126, 8, 0, 1.},
                                       {127, 6, 2, .8},  {128, 2, 1, std::nullopt}, {129, 8, 8, 1., false}};
  const auto kept = screen(data, filter);
  s.require("half-open times", kept.in_window == 7);
  s.require("intersects and covers half", kept.intersecting == 6 && kept.sufficient == 5);
  s.require("strict QA, then validity mask", kept.quality_pass == 3 && kept.indices == std::vector<std::size_t>{2, 3});
  s.check("overlap weights", difference(kept.weights, Values{.25, .75}), 1.e-15);
  s.check("retained among intersections", kept.retained_fraction().value() - 8. / 24, 1.e-15);
  s.check("inverse concentration of weights", kept.effective_count() - 1.6, 1.e-15);
  const auto none = screen(data, {200, 201, 1., 0.});
  s.require("screened out", none.indices.empty() && none.retained_fraction().value() == 0.);
  const auto outside = screen(data, {201, 202, .75, 0.});
  s.require("unobserved", !outside.retained_fraction() && refused([&] { outside.effective_count(); }));
  const std::array<Footprint, 2> repeated = {data[2], data[2]};
  s.check("sampled areas count repeats", screen(repeated, filter).available_area - 4., 0.);
  const auto bad = [&](Footprint f) { return refused([&] { screen(std::array{f}, filter); }); };
  s.require("too much support", bad({100, 4, 5, 1.}));
  s.require("invalid QA", bad({100, 4, 1, 76.}));
  s.require("missing geometry even outside window", bad({250, NAN, 1, .8}));
  s.require("empty time window", refused([&] { screen(data, {100, 100, .75}); }));
  s.require("unknown overlap rule", refused([&] { screen(data, {100, 200, .75, NAN}); }));
}
void averaging(Suite& s) {
  const Pair first{{{.1, 1.}, 2.}, {10., 2.}};
  const Pair second{{{1.1, .5}, 4.}, {2., 6.}};
  const std::array<Pair, 2> pairs{first, second};
  const auto r = aggregate(pairs, Values{1., 3.});
  s.check("weighted kernel", difference(r.mean_operator.row, Values{.85, .625}), 1.e-14);
  s.check("weighted profile", difference(r.mean_model, Values{4., 5.}), 1.e-14);
  s.check("weighted offset", r.mean_operator.offset - 3.5, 1.e-14);
  s.check("weighted prediction", r.mean_prediction - (.25 * 5 + .75 * 9.2), 1.e-14);
  s.check("different mean-pair prediction", r.prediction_of_mean - 10.025, 1.e-14);
  s.check("weighted population covariance", difference(r.covariance, Values{-1.5, -.375}), 1.e-14);
  std::mt19937 rng(1482);
  for (int trial = 0; trial < 30; ++trial) {
    std::vector<Pair> pairs;
    Values weights;
    const auto v = [&]() { return 2. - double(rng() % 201) / 50; };
    for (int i = 0; i < 15; ++i) {
      pairs.push_back({{{v(), v()}, v()}, {v(), v()}});
      weights.push_back(1. + std::abs(v()));
    }
    const auto avg = aggregate(pairs, weights);
    s.check("covariance closes paired predictions", avg.prediction_of_mean + sum(avg.covariance) - avg.mean_prediction,
            1.e-13);
  }
  s.require("empty sample rejected", refused([] { aggregate({}, {}); }));
  s.require("negative weighting", refused([&] { aggregate(pairs, Values{2., -1.}); }));
  s.require("invalid weights", refused([&] { aggregate(pairs, Values{0., 0.}); }));
  auto invalid = pairs;
  invalid[0].op.row.pop_back();
  s.require("malformed operator", refused([&] { aggregate(invalid, Values{1., 1.}); }));
  const Values w{.25, .75};
  const Errors local{{1., 2.}};
  const double independent = .25 * .25 + 1.5 * 1.5;
  s.check("independent errors", local.variance(w) - independent, 1.e-14);
  const Errors shared{{1., 2.}, {{3., 3.}, {-3., 1.}}};
  s.check("coherent and cancelling errors", shared.variance(w) - independent - 9., 1.e-14);
}

void time_resolution(Suite& s) {
  // Exact value 1 at t=0 for x(t) = 1 + (t/60)^2. Symmetric
  // interpolation over a half-width h gives error (h/60)^2.
  const Footprint f{0, 1., 1., 1.};
  const Grid grid({100000., 0.});
  for (int h = 60; h >= 1; h /= 2) {
    const std::array times{Snapshot{0, -h, grid}, Snapshot{0, h, grid}};
    const double x = 1. + h * h / 3600.;
    const std::vector<Values> field = {{x}, {x}};
    const auto y = collocate(f, grid, Column{{1.}}, Field{times, field}, std::array{Piece{0, 1, 1.}}, h);
    s.check("quadratic time error", y.prediction - 1. - h * h / 3600., 1.e-14);
  }
}

void collocation(Suite& s) {
  const Footprint f{0, 20, 2, .9};
  const Grid target({100000, 50000, 0});
  const Column op{{2., 1.}, 3.};
  const std::vector<Snapshot> snapshots = {
      {7, -10, Grid({100000, 25000, 0})}, {7, 30, Grid({100000, 75000, 0})}, {9, 0, Grid({90000, 50000, 0})}};
  const std::vector<Values> partial = {{6., 1.}, {1., 9.}, {5., 4.}};
  const Field field{snapshots, partial};
  const std::vector<Piece> pieces = {{0, 1, 13}, {0, 1, 2}, {2, 2, 5}};
  const Values bg{10., 2.};
  const auto m = collocate(f, target, op, field, pieces, 30, bg);
  s.check("remap on moving pressure levels before averaging", difference(m.partial, Values{4.75, 3.8125}), 1.e-13);
  s.check("weighted fill", difference(m.added, Values{.5, 0.}), 1.e-13);
  s.check("all source pressure represented", m.omitted, 0.);
  s.check("full footprint model", m.prediction - 16.3125, 1.e-13);
  s.check("fill and prior in offset", m.op.offset - 4., 1.e-13);
  s.check("model row composition", m.op(partial) - m.prediction, 1.e-13);
  s.require("disjoint pieces of one cell share a row", m.op.rows.size() == 3);
  s.check("pressure and time factors", difference(m.op.rows.at(0), Values{.9375, .5625}), 1.e-13);
  s.check("second time", difference(m.op.rows.at(1), Values{.375, .25}), 1.e-13);
  s.check("exact time", difference(m.op.rows.at(2), Values{.5, .25}), 1.e-13);
  const std::array<Piece, 1> other = {Piece{2, 2, 20}};
  const auto n = collocate(f, target, op, field, other, 0, bg);
  const std::array matches{m, n};
  const auto mean = combine(matches, Values{.5, .5});
  s.check("combined observation", mean(partial) - .5 * (m.prediction + n.prediction), 1.e-13);
  const std::vector<Errors> errors = {{{0., 0.}}, {{0., 0.}}, {{1., 2.}}};
  s.check("shared cell counted once", mean.variance(errors) - 2. * 1.25 * 1.25, 1.e-13);
  const auto change = combine(std::array{m, m}, Values{1., -1.});
  s.check("same source cancels", change.variance(errors), 0.);
  const std::vector<Values> mode = {{2., -1.}, {-.5, .1}, {1., 1.}};
  auto perturbed = partial;
  for (std::size_t i = 0; i < mode.size(); ++i)
    for (std::size_t j = 0; j < 2; ++j)
      perturbed[i][j] += mode[i][j];
  const auto p = collocate(f, target, op, Field{snapshots, perturbed}, pieces, 30, bg);
  s.check("shared perturbation", p.prediction - m.prediction - m.op.response(mode), 1.e-13);
  s.require("time tolerance", refused([&] { collocate(f, target, op, field, pieces, 29, bg); }));
  s.require("explicit vertical fill", refused([&] { collocate(f, target, op, field, pieces, 30); }));
  const auto invalid = [&](Piece p) { return refused([&] { collocate(f, target, op, field, std::array{p}, 30, bg); }); };
  s.require("unsupported area", invalid({2, 2, 2}));
  s.require("no extrapolation", invalid({1, 1, 20}));
  s.require("reversed times", invalid({1, 0, 20}));
  s.require("unknown source", invalid({0, 3, 20}));
  auto time = snapshots;
  time[1].cell = 8;
  s.require("mixed cell bracket", refused([&] { collocate(f, target, op, Field{time, partial}, pieces, 30, bg); }));
  time = snapshots;
  time[0].instant = std::numeric_limits<std::int64_t>::min();
  s.require("time range safe", refused([&] { collocate(f, target, op, Field{time, partial}, pieces, 30, bg); }));
  s.require("inconsistent source layers", refused([&] { m.op(std::array{Values{1.}}); }));
  s.require("missing source noise", refused([&] { mean.variance({}); }));
}
} // namespace
int main() {
  Suite s;
  screening(s);
  averaging(s);
  collocation(s);
  time_resolution(s);
  return s.done();
}
