#include "common.hpp"
#include <ecology/foodweb/flows.hpp>
#include <random>

namespace {
Network loop() { return {matrix(2, {0, 8, 4, 0}), {6, 2}, {1, 3}, {1, 3}}; }
void recycling(Suite& s) {
  const auto w = loop();
  const auto f = throughflow(w);
  s.check("equal throughflows", error(f.through, {10, 10}), 0);
  s.check("transition fractions", error(f.transfer.a, {0, .8, .4, 0}), 1e-14);
  s.check("visit matrix", error((.68 * f.visits).a, {1, .8, .4, 1}), 1e-13);
  s.check("one round trip probability", error(f.return_probability, {.32, .32}), 1e-13);
  s.check("Finn index", f.cycling_index - .32, 1e-13);
  s.check("cycled amounts", error(f.cycled, {3.2, 3.2}), 1e-13);
  s.check("mean visits weighted by entry", f.average_visits - 2.5, 1e-13);
  s.check("mean visits by starting pool", error(f.mean_visits, {1.8 / .68, 1.4 / .68}), 1e-13);
  s.check("external source contributions", error((.68 * f.by_source).a, {6, 4.8, .8, 2}), 1e-13);
  s.check("fractions exported by exit", error((.68 * f.to_export).a, {.1, .24, .04, .3}), 1e-13);
  s.check("exits add to one", error(calx::linalg::multiply(f.to_export + f.to_dissipation, Vector{1, 1}), {1, 1}), 1e-13);
  const auto one = throughflow({matrix(1, {9}), {1}, {0}, {1}});
  s.check("self cycling", one.cycling_index - .9, 1e-14);
  s.check("ten expected visits", one.average_visits - 10, 1e-13);
  const auto chain = throughflow({matrix(3, {0, 3, 0, 0, 0, 3, 0, 0, 0}), {3, 0, 0}, {0, 0, 3}, {0, 0, 0}});
  s.check("chain has no returns", chain.cycling_index, 0);
  s.check("finite chain visits", chain.average_visits - 3, 1e-14);
}

void organization_indices(Suite& s) {
  const auto w = loop();
  const auto a = organization(w);
  const auto i = organization(w, Boundary::internal_only);
  s.check("boundary throughput", a.throughput - 28, 0);
  s.check("internal throughput", i.throughput - 12, 0);
  s.check("one-to-one internal destination", i.mutual_information - i.entropy, 1e-14);
  s.check("no internal overhead", i.overhead, 1e-14);
  s.check("capacity identity", a.capacity - a.ascendency - a.overhead, 1e-13);
  s.check("relative ascendency", *a.relative_ascendency - a.mutual_information / a.entropy, 1e-14);
  const auto single = organization({Matrix(1), {1}, {1}, {0}});
  s.check("distinct input and output edges", single.entropy - 1, 0);
  s.check("two disjoint edges level", single.ascendency - 2, 0);
  const auto independent = organization({matrix(2, {1, 2, 3, 6}), {0, 0}, {0, 0}, {0, 0}});
  s.check("independent destinations", independent.mutual_information, 1e-13);
  s.require("zero capacity ratio absent", !organization({matrix(1, {1}), {0}, {0}, {0}}).relative_ascendency);
  s.require("no internal flows", rejects([] { organization({Matrix(1), {1}, {1}, {0}}, Boundary::internal_only); }));
}

void reconciliation(Suite& s) {
  auto w = loop();
  w.input[0] += 1;
  w.exported[1] += .5;
  const auto a = audit(w);
  s.check("signed residuals", error(a.residual, {1, -.5}), 0);
  s.check("node-specific relative imbalance", a.largest_relative - 1. / 11, 1e-14);
  s.require("reject unclosed observations", rejects([&] { throughflow(w); }));
  s.require("refuse excess adjustment", rejects([&] { close_boundary(w, .09); }));
  const auto c = close_boundary(w, .1);
  s.check("addition to inputs", error(c.added_input, {0, .5}), 0);
  s.check("addition to exports", error(c.added_export, {1, 0}), 0);
  s.check("balanced after recording both corrections", audit(c.network).largest_relative, 0);
  s.check("untouched internal links", error(c.network.internal.a, w.internal.a), 0);
  s.require("inactive node", rejects([] { throughflow({Matrix(2), {1, 0}, {1, 0}, {0, 0}}); }));
  s.require("no external source", rejects([] { throughflow({matrix(1, {1}), {0}, {0}, {0}}); }));
  s.require("closed class amid open web", rejects([] { throughflow({matrix(2, {0, 0, 0, 1}), {1, 0}, {1, 0}, {0, 0}}); }));
  w.input.pop_back();
  s.require("wrong input size", rejects([&] { audit(w); }));
  w = loop();
  w.exported[0] = inf;
  s.require("nonfinite export", rejects([&] { audit(w); }));
  w = loop();
  w.dissipated[0] = -2;
  s.require("negative loss", rejects([&] { audit(w); }));
}

void identities(Suite& s) {
  std::mt19937 gen(73);
  double source = 0, exit = 0, average = 0;
  for (int run = 0; run < 80; ++run) {
    constexpr std::size_t n = 5;
    Network w{Matrix(n), Vector(n, 10), Vector(n, 1), Vector(n, 1)};
    for (double& v : w.internal.a)
      v = gen() % 8;
    const auto fixed = close_boundary(w, 1);
    const auto f = throughflow(fixed.network);
    const auto sums = calx::linalg::multiply(calx::linalg::transpose(f.by_source), Vector(n, 1));
    source = std::max(source, error(sums, f.through));
    exit = std::max(exit, error(calx::linalg::multiply(f.to_export + f.to_dissipation, Vector(n, 1)), Vector(n, 1)));
    const auto& v = fixed.network.input;
    average = std::max(average, std::abs(std::inner_product(v.begin(), v.end(), f.mean_visits.begin(), 0.) - f.total));
  }
  s.check("reconstruct all node throughflows", source, 1e-10);
  s.check("all exit probabilities", exit, 1e-11);
  s.check("input weighted visits reproduce total", average, 1e-10);
}
} // namespace

int main() {
  Suite s;
  recycling(s);
  organization_indices(s);
  reconciliation(s);
  identities(s);
  return s.done();
}
