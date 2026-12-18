// Dense numeric rows supplied by tests/reference.py, donors then treated.
#include <economics/synthetic/augmented.hpp>
#include <economics/synthetic/envelope.hpp>
#include <economics/synthetic/inference.hpp>
#include <economics/synthetic/sensitivity.hpp>

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <stdexcept>

int main() {
  using namespace economics::synthetic;
  Panel p{Rows(38, Series(31)), Rows(1, Series(31)), 19};
  for (auto rows : {&p.controls, &p.treated})
    for (auto& unit : *rows)
      for (double& x : unit)
        if (!(std::cin >> x)) throw std::invalid_argument("expected the complete 39 by 31 state panel");
  const auto r = fit(p);
  const auto sc = tune(p, Series{.01, .1, 1, 10, 100, 1000, 10000}, 8);
  const auto sham = backtest(p, 4);
  const auto loo = omit_donors(p);
  const auto placebo = assignments(p);
  const auto bounds = bound_trend(r.effect.gap, p.pre, Restriction::slope, 1);
  for (double tol : {0., .5}) {
    const auto range = donor_envelope(p, r.unit.weights, tol, r.time.weights);
    std::cout << std::setprecision(15) << (tol == 0 ? "exact_envelope " : "relaxed_envelope ") << range.lower << " "
              << range.upper << '\n';
  }
  std::cout << std::setprecision(15) << "did_sdid " << did(p).estimate << ' ' << r.effect.estimate << '\n'
            << "effective " << r.unit.effective_size << ' ' << r.time.effective_size << '\n'
            << "balance_gaps " << r.unit.gap << ' ' << r.time.gap << '\n'
            << "noise " << noise_level(p) << '\n'
            << "sham " << sham.effect.estimate << '\n'
            << "donor_range " << *std::min_element(loo.begin(), loo.end()) << ' '
            << *std::max_element(loo.begin(), loo.end()) << '\n'
            << "donor_placebos " << placebo.mean << ' ' << placebo.sd << '\n'
            << "anchor_ridge " << sc.model.original.estimate << ' ' << sc.model.corrected.estimate << '\n'
            << "selected_penalty " << sc.model.ridge << '\n'
            << "negative_mass " << sc.model.negative_mass << '\n'
            << "cv_rms";
  for (double value : sc.rms)
    std::cout << ' ' << value;
  std::cout << "\ntrend_lower_upper_breakdown " << bounds.lower << ' ' << bounds.upper << ' ' << bounds.breakdown << '\n';
}
