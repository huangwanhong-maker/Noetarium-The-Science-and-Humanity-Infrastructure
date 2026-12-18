// The companion new_york.py streams a 5x5 table of counts followed by
// its 5x5 table of 90% survey margins. Rows are county of residence.
#include <economics/commuting/attribution.hpp>

#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace economics::commuting;

void row(const std::string& label, const Vector& x) {
  std::cout << label;
  for (double a : x)
    std::cout << " " << a;
  std::cout << "\n";
}
void scenario(std::string name, const Table& workers, const Table& errors, double mobility, double stock) {
  const City b{Vector(5, 1), Vector(5, .25), Vector(5, .5), {{workers, 1., .3, 5., mobility}}};
  auto s = unchanged(b);
  // Illustrative utility penalty on inter-borough flows ending in Manhattan.
  constexpr std::size_t destination = 2;
  for (std::size_t i = 0; i < 5; ++i)
    if (i != destination) s.commute_hat[0](i, destination) = .96;
  s.stock_hat[destination] = stock;
  const Equilibrium city(b, s);
  const auto& y = city.outcome();
  const auto& w = y.groups[0].welfare;
  row(name + "_jobs", y.accounts.jobs);
  row(name + "_residents", y.accounts.residents);
  row(name + "_flow", y.groups[0].flow.a);
  row(name + "_wage", y.wage_hat);
  row(name + "_rent", y.rent_hat);
  row(name + "_housing", y.housing_hat);
  row(name + "_utility", y.groups[0].utility);
  row(name + "_welfare",
      {w.log_change, w.wage, w.commuting, w.rent, w.job_penalty, w.home_penalty, w.fixed_pairs.value()});
  if (y.residual > 1.e-10 || std::abs(w.identity_error()) > 1.e-12) throw std::runtime_error("equilibrium audit failed");
  Target t(b);
  t.jobs[destination] = 1.;
  const auto se = count_uncertainty(city, t, {errors});
  row(name + "_log_jobs", {value(city, t), se.minimum, se.independent, se.maximum});
  row(name + "_log_jobs_effects", se.effects[0].a);
  t.jobs[destination] = 0.;
  t.welfare[0] = 1.;
  const auto sw = count_uncertainty(city, t, {errors});
  row(name + "_welfare_sd", {sw.minimum, sw.independent, sw.maximum});
  const auto split = attribute(b, unchanged(b), s, t);
  if (!split.converged) throw std::runtime_error("attribution did not converge");
  const auto& routes = split.contributions.commute[0].a;
  row(name + "_welfare_sources",
      {std::accumulate(routes.begin(), routes.end(), 0.), split.contributions.stock[destination]});
}
} // namespace

int main() {
  Table workers(5, 5), errors(5, 5);
  for (auto* t : {&workers, &errors})
    for (double& a : t->a)
      if (!(std::cin >> a) || !(a > 0)) throw std::invalid_argument("expected positive counts and 90% margins");
  for (double& a : errors.a)
    a /= 1.645;
  std::cout << std::setprecision(16);
  scenario("fixed", workers, errors, 0., 1.);
  scenario("mobile", workers, errors, 1.5, 1.);
  scenario("housing", workers, errors, 1.5, 1.05);
}
