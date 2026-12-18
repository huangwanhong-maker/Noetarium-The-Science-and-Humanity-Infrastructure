#include <molecular_science/kinetics/driven.hpp>
#include <molecular_science/kinetics/uncertainty.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>

using namespace molecular_science::kinetics;

static int measured() {
  std::size_t n, samples, frames;
  if (!(std::cin >> n >> samples >> frames)) return 2;
  if (n < 3 || n > 128 || samples < 2 || samples > 16 || !frames || frames > 1000000) return 3;
  std::vector<Trace> trajectories(samples, Trace(frames));
  for (auto& trace : trajectories)
    for (auto& state : trace)
      if (!(std::cin >> state)) return 4;
  auto training = std::span<const Trace>(trajectories).first(samples - 1);
  auto test = std::span<const Trace>(trajectories).last(1);
  Basins sets{{0}, {n - 1}};
  std::cout << std::setprecision(17);
  for (std::size_t lag : {1, 2, 5, 10, 20, 50, 100, 200}) {
    auto c = counts(n, training, lag);
    auto estimate = fit(c, double(lag));
    const auto& model = estimate.model;
    auto result = reaction(model, sets);
    auto passage = first_passage(model, sets.target);
    auto held = validate(model, counts(n, test, 1000), 1000 / lag);
    auto modes = relaxation(model);
    auto dump = [&](const std::string& name, const Vector& values) {
      std::cout << lag << " " << name;
      for (auto x : values)
        std::cout << " " << x;
      std::cout << "\n";
    };
    dump("summary", {estimate.log_likelihood, modes[0].decay_time, passage.mean[0], result.rate, result.duration,
                     held.mean_total_variation, held.mean_log_probability.value()});
    dump("counts", c.a);
    dump("probability", model.transition().a);
    dump("population", model.population());
    dump("passage", passage.mean);
    dump("sd", passage.standard_deviation);
    dump("committor", result.forward);
    dump("density", result.density);
    dump("current", result.current.a);
    if (frames == 250000 && samples == 3) {
      std::vector<Matrix> blocks;
      for (const auto& path : training) {
        for (std::size_t k = 0; k < path.size(); k += 50000) {
          Trace window(path.begin() + k, path.begin() + k + 50000);
          blocks.push_back(counts(n, std::span<const Trace>(&window, 1), lag));
        }
      }
      auto sensitivity = jackknife(blocks, double(lag), [&](const Model& m) {
        return Vector{relaxation(m)[0].decay_time, first_passage(m, sets.target).mean[0], reaction(m, sets).duration};
      });
      dump("blocks", sensitivity.estimate);
      dump("error", sensitivity.standard_error);
      dump("covariance", sensitivity.covariance.a);
    }
  }
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--trajectory") return measured();
  calx::verification::Suite s;
  auto reject = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::invalid_argument&) {
      s.require(name, true);
    }
  };
  auto close = [&](std::string name, auto x, auto y, double tol = 1e-12) { s.check(name, double(x) - double(y), tol); };
  Matrix p(3);
  p.a = {.5, .5, 0, .25, .5, .25, 0, .5, .5};
  Model walk(p, 2.);
  const Basins sets{{0}, {2}};
  auto r = reaction(walk, sets);
  auto t = first_passage(walk, sets.target);
  close("first passage count", t.mean[0], 16.);
  close("conditional success time", *r.conditional_time[1], 4.);
  close("already at target", *r.conditional_time[2], 0.);
  s.require("impossible from source on current visit", !r.conditional_time[0]);
  close("reactive density", r.density[1], .125);
  close("conditional success", r.forward[1], .5);
  close("conditional past", r.backward[1], .5);
  close("flux", r.crossing_probability, .0625);
  close("holding traffic", r.traffic(1, 1), .0625);
  close("reactive rate", r.rate, 1. / 16.);
  close("transition path time", r.duration, 6.);
  close("no current on holding", r.current(1, 1), 0);
  close("equilibrium history", r.source_history, .5);
  auto paths = decompose(r.current, sets, 100);
  s.require("one route", paths.paths.size() == 1 && paths.paths[0].sites == Group{0, 1, 2});
  close("all recovered", paths.extracted, r.crossing_probability);
  close("no residual", calx::linalg::norm1(paths.residual), 0.);
  auto either = first_passage(walk, {0, 2});
  close("geometric waiting", either.mean[1], 4.);
  close("geometric variation", either.standard_deviation[1], 2 * std::sqrt(2.));
  close("target variation", either.standard_deviation[0], 0.);
  auto reverse = reaction(walk, {{2}, {0}});
  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      close("reverse reactive paths", reverse.traffic(j, i), r.traffic(i, j));

  // Directed ring. On sites 1,2 both committors equal one. The opposite
  // arc carries no successful source-to-target path in the forward drive.
  Matrix ring(6);
  for (std::size_t i = 0; i < 6; ++i)
    ring(i, (i + 1) % 6) = 1;
  Model directed(ring, .4);
  const Basins ends{{0}, {3}};
  auto d = reaction(directed, ends);
  for (std::size_t i = 0; i < 6; ++i) {
    close("directed committor", d.forward[i], i > 0 && i <= 3);
    close("adjoint committor", d.backward[i], i < 3);
    close("directed path", d.traffic(i, (i + 1) % 6), i < 3 ? 1. / 6 : 0.);
  }
  close("directed duration", d.duration, 1.2);
  close("directed rate", d.rate, 1 / 1.2);
  close("deterministic variance", first_passage(directed, {3}).standard_deviation[4], 0.);
  auto direct = reaction(directed, {{0, 1}, {2, 5}});
  close("adjacent basins", direct.duration, .4);
  close("last visit time", direct.source_history, 2. / 6);

  Matrix network(7);
  network(0, 1) = 4;
  network(1, 6) = 4;
  network(0, 2) = 2;
  network(2, 6) = 2;
  network(2, 3) = network(3, 4) = network(4, 2) = .75;
  auto major = decompose(network, {{0}, {6}}, 1);
  close("dominant only", major.extracted, 4);
  s.require("widest path", major.paths.front().sites == Group{0, 1, 6});
  auto all = decompose(network, {{0}, {6}}, 10);
  close("two channels", all.extracted, 6.);
  close("circulation retained", calx::linalg::norm1(all.residual), .75);

  Matrix tiny(2);
  tiny.a = {1 - 1e-13, 1e-13, .1, .9};
  auto rare = first_passage(Model(tiny, 1.), {1});
  close("rare waiting", rare.mean[0] / 1e13, 1.);
  close("rare standard deviation", rare.standard_deviation[0] / 1e13, std::sqrt(1 - 1e-13));
  auto zero = first_passage(walk, {0, 1, 2});
  s.require("everywhere absorbing", zero.mean == Vector(3) && zero.standard_deviation == Vector(3));
  reject("empty targets", [&] { first_passage(walk, {}); });
  reject("duplicate", [&] { first_passage(walk, {0, 0}); });
  reject("out of range", [&] { first_passage(walk, {3}); });
  reject("empty source", [&] { reaction(walk, {{}, {2}}); });
  reject("overlap", [&] { reaction(walk, {{1}, {1, 2}}); });
  reject("negative current", [&] {
    auto bad = network;
    bad(2, 3) = -1;
    decompose(bad, {{0}, {6}}, 10);
  });
  Matrix x(2), y(2), z(2);
  x.a = {3, 1, 2, 2};
  y.a = {2, 2, 2, 2};
  z.a = {1, 3, 2, 2};
  auto observable = [](const Model& m) { return Vector{m.transition()(0, 1), 1 - m.transition()(0, 1)}; };
  auto jack = jackknife(std::array{x, y, z}, .5, observable);
  close("full observable", jack.estimate[0], .5);
  close("leave one out", jack.deletions[0][0], .625);
  close("deletion mean", jack.deletion_mean[0], .5);
  close("equal error", jack.standard_error[0], std::sqrt(1. / 48.));
  close("negative covariance", jack.covariance(0, 1), -1. / 48.);
  reject("unbalanced blocks", [&] { jackknife(std::array{x, y, 2 * z}, .5, observable); });
  reject("not enough blocks", [&] { jackknife(std::array{x, y}, .5, observable); });
  reject("unobserved after deletion",
         [&] { jackknife(std::array{x, 4 * Matrix::identity(2), 4 * Matrix::identity(2)}, 1., observable); });
  reject("empty response", [&] { jackknife(std::array{x, y, z}, 1., [](const Model&) { return Vector{}; }); });
  return s.done();
}
