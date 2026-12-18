#include "common.hpp"

namespace {
void accounts(Suite& s) {
  const auto b = economy();
  const auto q = calibrate(b);
  s.check("gross destination expenditure", distance(q.spending.a, {100, 170, 90, 130}), 0);
  s.check("net producer receipts",
          distance(q.sales.a, {104.03846153846153, 147.27272727272728, 83.51851851851852, 147.61904761904762}), 1e-12);
  s.check("duties paid to importer", q.duty[0] - 20 * .08 / 1.08 - 50 * .05 / 1.05, 1e-13);
  s.check("labour cost shares", distance(q.labour_share.a, {.80, .55, .72, .60}), 1e-14);
  s.check("labour income", distance(q.value_added, {164.23076923076923, 148.7047619047619}), 1e-12);
  s.check("trade deficit at net prices", q.transfer[0] - 14.82637732637733, 1e-12);
  s.check("transfers add to zero", total(q.transfer), 1e-12);
  s.check("world income plus duties buys all consumption", total(q.budget) - total(q.value_added) - total(q.duty), 1e-12);
  s.check("shares exhaust each budget",
          std::abs(total(q.final_share.row(0)) - 1) + std::abs(total(q.final_share.row(1)) - 1), 1e-14);
  const auto neutral = unchanged(b);
  s.check("status quo productivity", distance(neutral.productivity_hat.a, {1, 1, 1, 1}), 0);
  s.check("status quo transport", distance(neutral.transport_hat[1].a, {1, 1, 1, 1}), 0);
  s.check("status quo duties", distance(neutral.tariff[0].a, b.tariff[0].a), 0);

  auto zeros = b;
  zeros.purchases[0](0, 1) = 0;
  const auto a = calibrate(zeros);
  s.check("absent route has no invented spending", a.spending(1, 0) - 65, 0);
  auto capital = pair_market();
  capital.inputs[0](0, 0) = .999;
  s.check("high intermediate use", calibrate(capital).budget[0] - .1, 1e-13);
}

void aggregation(Suite& s) {
  economics::InputOutputTable table{{"a", "b", "c", "d"}, Matrix(4), {60, 55, 55, 55}, {65, 60, 45, 55}};
  table.z.a = {15, 5, 10, 10, 5, 20, 15, 5, 10, 5, 15, 15, 5, 10, 15, 15};
  const auto final = Rectangular::from_rows({{45, 15}, {20, 35}, {25, 30}, {5, 50}});
  const auto pool = from_input_output(table, final, {4, 6});
  const auto& b = pool.benchmark;
  const auto q = calibrate(b);
  const auto L = economics::leontief(table);
  s.check("reproduces producer output", distance(q.sales.a, L.output), 1e-13);
  s.check("reproduces value added shares", distance(q.labour_share.a, L.value_added_coefficients), 1e-13);
  s.check("consumption by destination", distance(q.budget, {95, 130}), 1e-13);
  s.check("sector zero deliveries", distance(b.purchases[0].a, {65, 35, 40, 60}), 0);
  s.check("sector one deliveries", distance(b.purchases[1].a, {45, 55, 20, 80}), 0);
  s.check("cost shares by receiving sector", distance(b.inputs[0].a, {.25, .10, .10, .30}), 1e-14);
  s.check("final sourcing diagnostic", pool.final_distance(0, 0) - std::abs(45. / 70 - 65. / 105), 1e-14);
  s.check("production sourcing diagnostic", pool.intermediate_distance[0](0, 0) - std::abs(15. / 25 - 65. / 105), 1e-14);
  s.check("no shock preserves output", distance(simulate(b, unchanged(b)).sales.a, q.sales.a), 1e-12);
  auto bad = table;
  bad.value_added[3] += 1;
  s.require("unbalanced costs", rejects([&] { from_input_output(bad, final, {4, 6}); }));
  bad = table;
  bad.final_demand[0] += 1;
  bad.value_added[0] += 1;
  s.require("wrong final allocation", rejects([&] { from_input_output(bad, final, {4, 6}); }));
  bad = table;
  bad.z.a.clear();
  s.require("malformed source matrix", rejects([&] { from_input_output(bad, final, {4, 6}); }));
  s.require("wrong sector count", rejects([&] { from_input_output(table, final, {4}); }));
  auto missing = final;
  missing(0, 0) = nan_value;
  s.require("missing demand", rejects([&] { from_input_output(table, missing, {4, 6}); }));
  s.require("invalid tolerance", rejects([&] { from_input_output(table, final, {4, 6}, -1); }));
}

void invalid(Suite& s) {
  const auto problem = [](auto edit) {
    auto b = economy();
    edit(b);
    return rejects([&] { calibrate(b); });
  };
  s.require("empty benchmark", rejects([] { calibrate({}); }));
  s.require("negative input share", problem([](auto& b) { b.inputs[0](0, 1) = -.1; }));
  s.require("zero labour share", problem([](auto& b) { b.inputs[0](0, 1) = .75; }));
  s.require("zero output", problem([](auto& b) { b.purchases[0].a = {0, 0, 20, 30}; }));
  s.require("zero sector spending", problem([](auto& b) { b.purchases[0].a = {0, 50, 0, 100}; }));
  s.require("negative implied consumption", problem([](auto& b) { b.purchases[0].a = {1, 25, 2, 65}; }));
  s.require("domestic tariff", problem([](auto& b) { b.tariff[1](1, 1) = .1; }));
  s.require("subsidy excluded", problem([](auto& b) { b.tariff[1](0, 1) = -.1; }));
  s.require("negative shipment", problem([](auto& b) { b.purchases[1](0, 1) = -1; }));
  s.require("missing shipment", problem([](auto& b) { b.purchases[1](0, 1) = nan_value; }));
  s.require("positive elasticity", problem([](auto& b) { b.elasticity[0] = 0; }));
  s.require("finite elasticity", problem([](auto& b) { b.elasticity[0] = infinity; }));
  s.require("compact route storage", problem([](auto& b) { b.purchases[0].a.resize(2); }));
  s.require("one tariff per sector", problem([](auto& b) { b.tariff.pop_back(); }));
  s.require("input table dimensions", problem([](auto& b) { b.inputs[0] = Matrix(1); }));
}
} // namespace

int main() {
  Suite s;
  accounts(s);
  aggregation(s);
  invalid(s);
  return s.done();
}
