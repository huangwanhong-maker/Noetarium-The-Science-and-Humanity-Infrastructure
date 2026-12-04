// Checks of linguistics/shift: the fixed points of Abrams and Strogatz's model in closed form, their stability for a > 1 and
// a < 1; the case a = 1 against the logistic curve it reduces to; and the fit recovering parameters from shares it made itself,
// marked not identified from three censuses.

#include <linguistics/shift/shift.hpp>

#include <calx/verification/check.hpp>

#include <cmath>
#include <string>

using namespace linguistics;
using namespace linguistics::shift;

int main() {
  calx::verification::Suite s;
  {
    Parameters p;
    p.a = 1.31; p.s = 0.4; p.c = 0.1;
    const auto f = fixed_points(p);
    const double r = std::pow(0.6 / 0.4, 1 / 0.31), xs = r / (1 + r);
    s.require("a = 1.31, s = 0.4: three fixed points", f.size() == 3);
    s.check("the interior one at r/(1 + r), r = (0.6/0.4)^(1/0.31)", f[1].x - xs, 1e-12);
    s.require("both ends stable, the interior unstable", f[0].stable && f[2].stable && !f[1].stable);
    s.require("from above the interior X wins, from below it is lost", share_at(p, xs + 0.02, 0, 400) > 0.99 && share_at(p, xs - 0.02, 0, 400) < 0.01);
    p.a = 0.5;
    const auto g = fixed_points(p);
    s.require("a = 0.5: the ends unstable, the interior stable (coexistence)", g.size() == 3 && !g[0].stable && !g[2].stable && g[1].stable);
    s.require("and the shares settle at it from either side", std::abs(share_at(p, 0.05, 0, 800) - g[1].x) < 1e-4 && std::abs(share_at(p, 0.95, 0, 800) - g[1].x) < 1e-4);
  }
  {
    Parameters p;
    p.a = 1; p.s = 0.6; p.c = 0.2;
    s.require("a = 1: no interior fixed point", fixed_points(p).size() == 2);
    const double x0 = 0.3, t = 25, k = p.c * (2 * p.s - 1);
    const double logistic = 1 / (1 + (1 - x0) / x0 * std::exp(-k * t));
    s.check("a = 1 is the logistic curve with rate c(2s − 1)", share_at(p, x0, 0, t, 0.1) - logistic, 1e-8);
  }
  {
    Parameters truth;
    truth.a = 1.31; truth.s = 0.42; truth.c = 0.08;
    const double x0 = 0.62;
    std::vector<Observation> obs;
    for (double t : {1950.0, 1960.0, 1970.0, 1980.0, 1990.0, 2000.0, 2010.0, 2020.0}) obs.push_back({t, share_at(truth, x0, 1950, t)});
    Parameters start;
    start.s = 0.5; start.c = 0.05;
    const auto f = fit(obs, true, start);
    s.require("eight censuses fitted with a fixed: s, c and the first share recovered", std::abs(f.parameters.s - 0.42) < 1e-3 && std::abs(f.parameters.c - 0.08) < 1e-3 &&
                                                                                           std::abs(f.x0 - x0) < 1e-3,
              "s " + std::to_string(f.parameters.s) + " c " + std::to_string(f.parameters.c) + " x0 " + std::to_string(f.x0));
    s.require("with a residual below 10⁻⁵ and marked identified", f.rmse < 1e-5 && f.identified);
    const std::vector<Observation> three(obs.begin() + 4, obs.begin() + 7);
    const auto g = fit(three, true, start);
    s.require("three censuses: three parameters fitted, marked not identified", g.fitted == 3 && !g.identified);
    s.require("fitting a as well asks for four parameters", fit(obs, false, start).fitted == 4);
    s.require("a path of the model never turns", !f.turns && !g.turns);
    const auto h = fit({{2011, 0.0529}, {2016, 0.0983}, {2021, 0.0757}}, true, start);
    s.require("shares that rise and fall are said to turn: no path passes through them, and the least squares leave a residual",
              h.turns && h.rmse > 1e-3, "rmse " + std::to_string(h.rmse));
  }
  {
    // a declared turnover is kept in the fit: shares drawn with mu = 0.2 toward x_in = 0.3 are fitted to the truth
    Parameters truth;
    truth.a = 1.31; truth.s = 0.42; truth.c = 0.08; truth.mu = 0.2; truth.x_in = 0.3;
    std::vector<Observation> obs;
    for (double t : {1950.0, 1960.0, 1970.0, 1980.0, 1990.0, 2000.0, 2010.0, 2020.0}) obs.push_back({t, share_at(truth, 0.62, 1950, t)});
    Parameters start;
    start.s = 0.5; start.c = 0.05; start.mu = 0.2; start.x_in = 0.3;
    const auto f = fit(obs, true, start);
    s.require("a declared turnover kept in every trial: s and c recovered, the turnover reported as declared",
              std::abs(f.parameters.s - 0.42) < 1e-3 && std::abs(f.parameters.c - 0.08) < 1e-3 && f.parameters.mu == 0.2 && f.parameters.x_in == 0.3 && f.rmse < 1e-5,
              "s " + std::to_string(f.parameters.s) + " rmse " + std::to_string(f.rmse));
    std::vector<Observation> reversed(obs.rbegin(), obs.rend());
    s.require("shares given out of the order of time are read in it: a path given backwards does not turn", !fit(reversed, true, start).turns);
  }
  {
    Parameters p;
    p.a = 1.31; p.s = 0.4; p.c = 0.1; p.mu = 0.02; p.x_in = 0.3;
    const auto f = fixed_points(p);
    bool all_zero = !f.empty();
    for (const auto& x : f) all_zero = all_zero && std::abs(rate(p, x.x)) < 1e-9;
    s.require("an open population: its fixed points found by bisection, each a zero of the rate", all_zero);
    s.require("the ends no longer fixed: arrivals keep both languages present", f.front().x > 0 && f.back().x < 1);
    const double settled = share_at(p, 0.05, 0, 2000);
    bool at_stable = false;
    for (const auto& x : f) at_stable = at_stable || (x.stable && std::abs(x.x - settled) < 1e-3);
    s.require("a share from 5% settles at a stable fixed point", at_stable, std::to_string(settled));
  }
  return s.done();
}
