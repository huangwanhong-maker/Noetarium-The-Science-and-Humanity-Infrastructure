#include <policy/discovery/discovery.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace {
using namespace policy::discovery;
using calx::verification::Suite;
template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}

void rectangle(Suite& s) {
  std::vector<Scenario> training;
  for (int x = 0; x < 10; ++x)
    for (int y = 0; y < 10; ++y)
      training.push_back({{double(x), double(y)}, x >= 6 && y <= 3});
  const auto result = discover(training);
  const auto& best = result.best();
  s.check("exhaustive optimum F1", *best.training.f_beta - 1, 0);
  s.check("exhaustive optimum mass", best.training.mass - .16, 1e-14);
  s.require("restricted axes", best.box.restricted() == 2);
  s.require("known lower and upper thresholds", best.box.axes[0].lower == 6 && best.box.axes[1].upper == 3);
  s.require("other sides stay open", std::isinf(best.box.axes[0].upper) && std::isinf(best.box.axes[1].lower));
  s.require("unseen value beyond training", best.box.contains(Factors{12, -1}));
  s.require("all failures recovered", best.training.matched == 16 && best.training.hits == 16);
  auto previous = 101u;
  bool correct = true;
  for (const auto& rule : result.path) {
    auto n = rule.training.matched;
    correct &= n < previous && rule.training.mass >= .05 && rule.training.hits > 0;
    const auto direct = evaluate(rule.box, training);
    correct &= direct.hits == rule.training.hits && direct.matched == n && direct.coverage == rule.training.coverage;
    previous = unsigned(n);
  }
  s.require("replay every path threshold", correct);

  const std::array held{Scenario{{5, 2}, true, 2}, Scenario{{6, 3}, true, 2}, Scenario{{7, 1}, false, 1},
                        Scenario{{7, 3}, true, 2}, Scenario{{9, 5}, false, 3}};
  const auto test = evaluate(best.box, held);
  s.require("held-out counts", test.matched == 3 && test.hits == 2);
  s.check("held-out weighted mass", test.mass - .5, 1e-15);
  s.check("held-out weighted coverage", *test.coverage - 2. / 3, 1e-15);
  s.check("held-out weighted density", *test.density - .8, 1e-15);
  s.check("held-out F1", *test.f_beta - 8. / 11, 1e-15);
  s.check("prefer precision", *evaluate(best.box, held, .5).f_beta - 10. / 13, 1e-15);
  s.check("prefer coverage", *evaluate(best.box, held, 2).f_beta - 20. / 29, 1e-15);
  const auto no_failure = evaluate(best.box, std::array{Scenario{{9, 1}, false}});
  s.require("no failures in holdout", !no_failure.coverage && !no_failure.f_beta && no_failure.density == 0);
  const auto no_match = evaluate(best.box, std::array{Scenario{{5, 5}, true}});
  s.require("no matches in holdout", no_match.coverage == 0 && no_match.f_beta == 0 && !no_match.density);

  const auto simple = discover(training, {.1, .05, 1, 1});
  s.require("one-factor rule", simple.best().box.restricted() == 1);
  s.check("one-factor precision", *simple.best().training.density - .4, 1e-14);
  s.require("support constraint binding", discover(training, {.1, .25}).best().training.mass >= .25);
  s.require("minimum mass of one", discover(training, {.1, 1}).path.size() == 1);
  s.require("cap search length", discover(training, {.1, .01, 1, 0, 2}).path.size() == 3);
  std::reverse(training.begin(), training.end());
  for (auto& row : training)
    row.weight = 17;
  const auto rescaled = discover(training);
  s.require("invariant to common weights and reordering", rescaled.best().training.mass == best.training.mass &&
                                                              rescaled.best().box.axes[0].lower == 6 &&
                                                              rescaled.best().box.axes[1].upper == 3);
}

void ties_and_pasting(Suite& s) {
  std::vector<Scenario> training;
  for (int x = 0; x < 12; ++x)
    training.push_back({{double(x)}, x >= 1 && x <= 5});
  const auto search = discover(training, {.25, .1});
  s.require("nonempty pasting phase", search.pastes.size() == 1);
  s.check("coarse peel score", *search.path[search.chosen_peel].training.f_beta - 8. / 9, 1e-15);
  s.require("paste restores lost boundary", search.best().box.axes[0].lower == 1 && search.best().box.axes[0].upper == 5);
  s.check("paste reaches brute force optimum", *search.best().training.f_beta - 1, 0);
  const std::array ties{Scenario{{1}, false}, Scenario{{1}, true}, Scenario{{1}, false}, Scenario{{2}, false},
                        Scenario{{2}, false}};
  const auto r = discover(ties);
  s.require("peel does not split a tied value", r.best().training.hits == 1 && r.best().training.matched == 3);
  s.require("minimum mass may equal an attainable fraction", discover(ties, {.1, .6}).path.size() == 2);
  s.require("cannot split a group to meet the bound", discover(ties, {.1, .61}).path.size() == 1);
  const std::array same{Scenario{{4, 9}, false, 3}, Scenario{{4, 9}, true, 7}};
  const auto none = discover(same);
  s.require("fixed inputs admit no cut", none.path.size() == 1 && none.best().box.restricted() == 0);
  s.check("constant-box weighted density", *none.best().training.density - .7, 1e-15);
  s.require("all failures retain full space",
            discover(std::array{Scenario{{0}, true}, Scenario{{1}, true}}).path.size() == 1);

  // Weighted designs reproduce literal replication, including each tied group.
  const std::array rows{Scenario{{0}, false, 2}, Scenario{{1}, false, 3}, Scenario{{2}, true, 4},
                        Scenario{{3}, false, 1}, Scenario{{4}, true, 2},  Scenario{{5}, false, 3}};
  std::vector<Scenario> repeated;
  for (auto row : rows)
    for (int r = 0; r < int(row.weight); ++r)
      repeated.push_back({row.factors, row.failure});
  const auto a = discover(rows, {.25, .1}), b = discover(repeated, {.25, .1});
  s.check("integer weights vs replication", *a.best().training.f_beta - *b.best().training.f_beta, 0);
  s.require("same fitted interval", a.best().box.axes[0].lower == b.best().box.axes[0].lower &&
                                        a.best().box.axes[0].upper == b.best().box.axes[0].upper);
}
void validation(Suite& s) {
  const std::array data{Scenario{{1}, true}, Scenario{{2}, false}};
  s.require("empty training", rejects([] { discover({}); }));
  s.require("zero failures", rejects([] { discover(std::array{Scenario{{1}, false}}); }));
  s.require("nonfinite factor", rejects([] { discover(std::array{Scenario{{NAN}, true}}); }));
  s.require("nonpositive weight", rejects([] { discover(std::array{Scenario{{1}, true, 0}}); }));
  s.require("mismatched dimensions", rejects([] { discover(std::array{Scenario{{1}, true}, Scenario{{2, 3}, false}}); }));
  s.require("incompatible rule", rejects([&] { evaluate(Box{{Interval{}, Interval{}}}, data); }));
  s.require("backwards interval", rejects([&] { evaluate(Box{{{3, 1}}}, data); }));
  s.require("invalid beta", rejects([&] { discover(data, {.1, .1, 0}); }));
  s.require("invalid mass", rejects([&] { discover(data, {.1, 1.1}); }));
  s.require("invalid peel", rejects([&] { discover(data, {1, .2}); }));
}
} // namespace

int main() {
  Suite s;
  rectangle(s);
  ties_and_pasting(s);
  validation(s);
  return s.done();
}
