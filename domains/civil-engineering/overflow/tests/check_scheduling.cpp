#include "common.hpp"
#include <random>

namespace {
void examples(Suite& s) {
  const Facility f{4, 10};
  const Event e{{1, 5, 100, 1}, {1, 1, 300, 0}, {1, 3, 1000, 1}};
  const auto pass = passive(f, e), ideal = ideal_capture(f, e);
  close(s, "passive ignores subsequent concentrations", pass.admitted.kg, 1.5);
  close(s, "highest feasible load", ideal.admitted.kg, 3.5);
  close(s, "reserve capacity by refusing early water", ideal.steps[0].admitted.m3, 2);
  close(s, "promote middle concentration", ideal.steps[1].admitted.m3, 1);
  close(s, "highest concentration", ideal.steps[2].admitted.m3, 3);
  close(s, "quality optimization can still maximize volume", ideal.admitted.m3, pass.admitted.m3);
  s.require("optimal schedule physically mixed", balanced(ideal, f));
  const auto ready = ideal_capture(f, e, 0);
  close(s, "terminal empty", ready.stored.m3, 0);
  close(s, "early throughput cannot be banked", ready.admitted.kg, 1.1);
  const auto active = optimize({4, 10, {2, .4}}, e, {1, 2, 3});
  close(s, "initial storage consumes entrance slots", active.run.steps[0].admitted.m3, 0);
  close(s, "arbitrary value", active.objective, 11);
  const auto cost = optimize(f, e, {-1, -1, 4});
  close(s, "reject uneconomic admissions", cost.run.admitted.m3, 3);
  // Avoid cancellation under millilitre-scale storage and flood volumes.
  const auto tiny = ideal_capture({1e-7, 1e6}, {{1000, 1e6, 50, 0}, {1000, 1e6, 1000, 0}}, 5e-8);
  close(s, "tiny storage amid large pulses", tiny.stored.m3, 5e-8, 1e-21);
  close(s, "tiny storage admits higher value", tiny.admitted.kg, 5e-8, 1e-21);
  const auto tiny_terminal = ideal_capture({1e9, 1e6}, {{1000, 1e6, 1000, 0}, {1, 0, 0, 0}}, 1e-8);
  close(s, "tight terminal allowance after large volume", tiny_terminal.stored.m3, 1e-8, 1e-22);
  const auto isolated = ideal_capture({0, 1}, {{100, 0, 0, 1}, {1, 1, 500, 0}});
  close(s, "idle treatment capacity expires", isolated.admitted.kg, 0);
  rejects(s, "missing value per block", [&] { optimize(f, e, {1}); });
  rejects(s, "invalid price", [&] { optimize(f, e, {1, 2, INFINITY}); });
  rejects(s, "negative deadline", [&] { ideal_capture(f, e, -1.); });
  rejects(s, "oversized terminal limit", [&] { ideal_capture(f, e, 5.); });
  rejects<std::domain_error>(s, "prior water cannot be rejected", [&] { ideal_capture({10, 10, {5, 0}}, e, 2.); });
}
void integral(Suite& s) {
  // Totally unimodular time-expanded network. For small integer data
  // enumerate every feasible integer history, including pump outages.
  std::mt19937 gen(1739);
  int feasible = 0, impossible = 0;
  bool optimal = true, physical = true, terminal = true, water = true;
  for (int trial = 0; trial < 1400; ++trial) {
    auto draw = [&](int n) { return int(gen() % n); };
    int cap = draw(7), prior = draw(cap + 1), terminal_max = draw(cap + 1), inlet = 1 + draw(5);
    Facility f{double(cap), double(inlet), {double(prior), .4 * prior}};
    Event event;
    std::vector<double> prices;
    for (int i = 0; i < 6; ++i) {
      event.push_back({1., double(draw(5)), double(draw(20)), double(draw(4))});
      prices.push_back(draw(9) - 2.);
    }
    int best = -100000, max_volume = 0;
    const auto visit = [&](const auto& self, std::size_t i, int stock, int score, int volume) -> void {
      if (i == event.size()) {
        if (stock <= terminal_max) best = std::max(best, score);
        max_volume = std::max(volume, max_volume);
        return;
      }
      for (int x = 0; x <= std::min(inlet, int(event[i].flow_m3_s)); ++x) {
        int next = std::max(0, stock + x - int(event[i].pump_m3_s));
        if (next <= cap) self(self, i + 1, next, score + x * int(prices[i]), volume + x);
      }
    };
    visit(visit, 0, prior, 0, 0);
    water &= passive(f, event).admitted.m3 == max_volume && ideal_capture(f, event).admitted.m3 == max_volume;
    try {
      const auto result = optimize(f, event, prices, terminal_max);
      ++feasible;
      optimal &= result.objective == best;
      physical &= balanced(result.run, f);
      terminal &= result.run.stored.m3 <= terminal_max;
    } catch (const std::domain_error&) {
      ++impossible;
      optimal &= best == -100000;
    }
  }
  s.require("integer optimum across 1400 histories", optimal);
  s.require("physical replay under arbitrary signed rewards", physical);
  s.require("terminal commitments", terminal);
  s.require("passive and ideal both achieve maximum total volume", water);
  s.require("feasible and infeasible cases represented",
            feasible + impossible == 1400 && feasible > 1200 && impossible > 0);
}
void sizes(Suite& s) {
  Event e{{1, 2, 100, 0}, {1, 1, 1000, 0}};
  const auto needed = size_storage(e, 2, .5, 1e-7);
  close(s, "all mass reachable", needed.maximum_fraction, 1.);
  close(s, "size ideal", needed.ideal->upper_m3, .6, 1e-7);
  close(s, "size passive", needed.passive->upper_m3, 2.4, 1e-7);
  s.require("size bracket", needed.passive->lower_m3 < 2.4 && needed.passive->upper_m3 >= 2.4 - 1e-12);
  const auto bypass = size_storage(e, .5, .5);
  close(s, "inlet ceiling", bypass.maximum_fraction, .55 / 1.2);
  s.require("no tank overcomes inlet", !bypass.passive && !bypass.ideal);
  const auto full = size_storage(e, 2, 1, .001);
  close(s, "all mass", full.ideal->upper_m3, 3., .001);
  const auto none = size_storage(e, 1, 0, .1, {3, 0});
  close(s, "initial volume floor", none.ideal->lower_m3, 3.);
  close(s, "zero goal requires no extra volume", none.passive->upper_m3, 3.);
  const auto dry = size_storage({{1, 1, 100, 2}}, 5, 1);
  close(s, "direct transfer suffices", dry.passive->upper_m3, 0.);
  rejects<std::domain_error>(s, "zero event load", [] { size_storage({{1, 0, 2, 0}}, 2, .5); });
  rejects(s, "impossible share", [&] { size_storage(e, 2, 1.01); });
  rejects(s, "zero tolerance", [&] { size_storage(e, 2, 1., 0); });
}
} // namespace
int main() {
  Suite s;
  examples(s);
  integral(s);
  sizes(s);
  return s.done();
}
