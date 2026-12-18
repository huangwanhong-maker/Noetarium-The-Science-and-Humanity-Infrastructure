#include <social_provision/overlap/deprivation.hpp>
#include <social_provision/overlap/information.hpp>
#include <social_provision/overlap/regret.hpp>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace social_provision::overlap;
const CountingRule rule({6, 3, 3, 2, 2, 2}, 6);
const auto h = rule.headcount();
const auto service = rule.release(56);
const auto shares = rule.allocation(56);
const std::vector<Values> actions = {rule.release(8), rule.release(16), rule.release(32)};
const auto gap = contrast(actions[0], actions[2]);

void row(std::string name, int id, const Values& values) {
  std::cout << name << " " << id;
  for (double x : values)
    std::cout << " " << x;
  std::cout << "\n";
}
void append(Values& v, const Bounds& b) { v.insert(v.end(), {b.lower.value, b.upper.value}); }

void withheld(const Laws& s, int id, const Values& rates) {
  auto p = independent(rates);
  Values result{mean(p, h)};
  auto b = bounds(s, h);
  append(result, b);
  append(result, bounds(s, rule.adjusted()));
  append(result, bounds(s, service));
  row("held", id, result);
  row("low", id, b.lower.mass);
  row("high", id, b.upper.mass);
}

void compare(const Laws& s, int id) {
  Values v;
  append(v, bounds(s, rule.adjusted()));
  append(v, conditional(s, rule.adjusted(), h));
  append(v, bounds(s, service));
  append(v, bounds(s, gap));
  for (unsigned i = 0; i < 3; ++i) {
    append(v, bounds(s, actions[i]));
    append(v, bounds(s, shares[i + 3]));
  }
  row("gains", id, v);
  Values fixed;
  for (unsigned i = 0; i < 3; ++i) {
    Values one(3);
    one[i] = 1;
    fixed.push_back(regret(s, actions, one).value);
  }
  auto plan = minimax(s, actions);
  fixed.insert(fixed.end(), {plan.lower, plan.worst.value});
  fixed.insert(fixed.end(), plan.probabilities.begin(), plan.probabilities.end());
  row("choice", id, fixed);
}

// Select two bivariate tabulations or one cross-tabulation with a
// composite indicator, subject to the same illustrative two-unit budget.
void survey(const Laws& s, int id, double error) {
  std::vector<Measurement> menu;
  for (unsigned i = 0; i < 6; ++i)
    for (unsigned j = 0; j < i; ++j)
      menu.push_back({s.event((1u << i) | (1u << j)), error});
  auto cross = menu;
  std::vector<unsigned> costs(menu.size(), 1);
  auto selected = design(s, gap, menu, costs, 2);
  auto describe = [](Values& v, const Survey& plan) {
    unsigned code = 0;
    for (auto key : plan.chosen)
      code |= 1u << key;
    v.insert(v.end(), {plan.unresolved.width, static_cast<double>(code)});
  };
  Values results;
  describe(results, selected);
  for (unsigned bit : {8u, 16u, 32u}) {
    Values score = h;
    for (Mask k = 0; k < s.size(); ++k)
      score[k] *= bool(k & bit) && !(k & 1);
    cross.push_back({score, error});
    costs.push_back(2);
  }
  describe(results, design(s, gap, cross, costs, 2));
  row(error ? "rounded" : "exact", id, results);
}
} // namespace

int main() {
  std::cout << std::setprecision(17);
  int mode, id;
  while (std::cin >> mode >> id) {
    Laws s(6);
    Values rates(6);
    for (unsigned j = 0; j < 6; ++j) {
      if (!(std::cin >> rates[j])) return 2;
      s.observe(s.event(1u << j), rates[j]);
    }
    if (!mode)
      withheld(s, id, rates);
    else {
      double reported;
      if (!(std::cin >> reported)) return 2;
      s.observe(h, reported);
      compare(s, id);
      if (mode == 2) {
        survey(s, id, 0.);
        survey(s, id, .005);
      }
    }
  }
  return std::cin.eof() ? 0 : 2;
}
