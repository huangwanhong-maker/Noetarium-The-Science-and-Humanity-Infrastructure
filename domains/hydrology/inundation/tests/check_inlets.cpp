#include <hydrology/inundation/exchange.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <random>

using namespace hydrology::inundation;
using calx::verification::Suite;

namespace {
using Pool = std::vector<Amount>;
using Road = std::vector<State>;

void inflow(Suite& s) {
  sheet::Basin basin({1, 1, 2, 1}, {{0}});
  auto run = [&](double k, double weir, double cap) {
    Drainage d(basin, {{-1, 10}}, {{0, 0, .1, k, cap, weir}});
    Pool p(1);
    Road r{{.3, .75, -.2, 1.2}};
    auto f = d.route(r, p, 2.);
    s.check("storage balance", p[0].water + 2 * r[0].h - .6, 2e-15);
    s.check("tracer balance", p[0].tracer + 2 * r[0].tracer - 2.4, 2e-15);
    s.check("drainage leaves horizontal velocity unchanged", r[0].qx / r[0].h - 2.5, 2e-15);
    s.check("removed tracer enters store once", p[0].tracer - f.at_inlet[0].in.tracer, 1e-15);
    s.require("rim retains pond", r[0].h >= .1 - 1e-15 && f.at_inlet[0].out.water == 0);
    return p[0].water;
  };
  double v = run(.012, unlimited, unlimited);
  s.check("backward Euler orifice discharge", v - 2 * .012 * std::sqrt(2 * 9.81 * (.2 - v / 2)), 2e-15);
  v = run(.4, .6, unlimited);
  s.check("weir limited by remaining water", v - 2 * .6 * std::pow(.2 - v / 2, 1.5), 2e-15);
  s.check("rating cap", run(.3, unlimited, .002) - .004, 1e-15);
  s.check("clogged inlet", run(0., unlimited, unlimited), 0);
}

void reverse(Suite& s) {
  sheet::Basin basin({1, 1, 1, 1}, {{0}});
  for (double dt : {.015, 30.}) {
    Pool p{{1., 3.}};
    Road w(1);
    Drainage d(basin, {{-.3, 1}}, {{0, 0, .15, .1}});
    auto f = d.route(w, p, dt);
    double q = .1 * std::sqrt(2 * 9.81 * (p[0].water - .3 - std::max(.15, w[0].h)));
    s.check("reverse head, free and submerged", q - w[0].h / dt, 2e-13);
    s.require("reverse jet reaches the expected side of the lip", dt < 1 ? w[0].h < .15 : w[0].h > .15);
    s.check("reverse volume", p[0].water + w[0].h - 1, 1e-15);
    s.check("return concentration", w[0].tracer / w[0].h - 3., 2e-15);
    s.check("reverse ledger", f.at_inlet[0].out.tracer - w[0].tracer, 1e-15);
    s.check("vertical supply introduces no horizontal discharge", std::hypot(w[0].qx, w[0].qy), 0);
  }
  Drainage closed(basin, {{0, 1}}, {{0, 0, 0, .1, unlimited, unlimited, true}});
  Pool p{{1., 3.}};
  Road w(1);
  closed.route(w, p, 1);
  s.check("check valve", w[0].h, 0);
}

void shared(Suite& s) {
  sheet::Basin basin({1, 3, 1, 1}, {{0}, {0}, {0}});
  std::vector<Inlet> links{{0, 0, 0, .04}, {1, 0, 0, .04}, {2, 0, 0, .04}};
  auto evaluate = [&](std::vector<Inlet> inlets) {
    Drainage d(basin, {{0, 2}}, inlets);
    Road x{{1., 0, 0, 4.}, {}, {}};
    Pool p{{.8, .8}};
    auto f = d.route(x, p, 1.25);
    s.check("symmetric surcharge", x[1].h - x[2].h, 2e-15);
    s.check("common store water", p[0].water + x[0].h + x[1].h + x[2].h - 1.8, 2e-15);
    s.check("common store tracer", p[0].tracer + x[0].tracer + x[1].tracer + x[2].tracer - 4.8, 4e-15);
    double mixture = (.8 + 4 * (1 - x[0].h)) / (.8 + 1 - x[0].h);
    s.check("pool mixes after receiving street tracer", p[0].tracer / p[0].water - mixture, 2e-15);
    s.check("return uses one mixed source", x[2].tracer / x[2].h - mixture, 2e-15);
    for (std::size_t i = 0; i < inlets.size(); ++i) {
      auto j = inlets[i].cell;
      double delta = x[j].h - p[0].water / 2;
      double q = .04 * std::copysign(std::sqrt(2 * 9.81 * std::abs(delta)), delta);
      s.check("signed common-head residual", f.at_inlet[i].in.water - f.at_inlet[i].out.water - 1.25 * q, 4e-15);
    }
    return x;
  };
  Road x = evaluate(links);
  std::reverse(links.begin(), links.end());
  Road y = evaluate(links);
  for (std::size_t i = 0; i < x.size(); ++i)
    s.check("inlet permutation", x[i].tracer - y[i].tracer, 2e-15);
  Drainage equal(basin, {{0, .3}}, links);
  Pool p{{.33, .4}};
  Road r(3);
  equal.route(r, p, 1e8);
  s.check("stiff limit shares finite water", r[0].h - .1, 1e-12);
  s.check("stiff limit retains pool", p[0].water - .03, 1e-12);
}

void release(Suite& s) {
  sheet::Basin b({1, 1, 1, 1}, {{0}});
  Road w(1);
  Drainage d(b, {{0, 2, .1, 3, .4}, {-5, 2, .05, 2, unlimited}, {0, 2, .1, 0, .5}, {0, 2, 0, 0, unlimited}}, {});
  Pool p(4, Amount{2., 6.});
  auto f = d.route(w, p, 2.5);
  s.check("capacity then exponential descent", p[0].water - (.2 + 1.2 * std::exp(-1. / 3)), 1e-15);
  s.check("linear reservoir with dead pool", p[1].water - (.1 + 1.9 * std::exp(-1.25)), 1e-15);
  s.check("capacity-only pump", p[2].water - .75, 1e-15);
  s.check("instantaneous outlet", p[3].water, 0);
  for (std::size_t j = 0; j < p.size(); ++j) {
    s.check("storage plus discharge", f.outlet[j].water + p[j].water - 2, 2e-15);
    s.check("mixed mass discharged", f.outlet[j].tracer - 3 * f.outlet[j].water, 2e-15);
  }
}

void bad(Suite& s) {
  sheet::Basin b({1, 2, 1, 1}, {{.1}, {.1, 0, false}});
  auto rejects = [&](const char* name, auto build) {
    bool caught = false;
    try {
      build();
    } catch (const std::invalid_argument&) {
      caught = true;
    }
    s.require(name, caught);
  };
  rejects("zero storage area", [&] { Drainage d(b, {{0, 0}}, {}); });
  rejects("repeated surface connection", [&] { Drainage d(b, {{0, 1}}, {{0, 0, .2, 1}, {0, 0, .3, .1}}); });
  rejects("rim below bed", [&] { Drainage d(b, {{0, 1}}, {{0, 0, 0, 1}}); });
  rejects("masked grate", [&] { Drainage d(b, {{0, 1}}, {{1, 0, .2, 1}}); });
  rejects("missing store", [&] { Drainage d(b, {}, {{0, 0, .2, 1}}); });
  rejects("negative cap", [&] { Drainage d(b, {{0, 1}}, {{0, 0, .2, 1, -.1}}); });
  rejects("negative weir factor", [&] { Drainage d(b, {{0, 1}}, {{0, 0, .2, 1, 2, -.1}}); });
  rejects("rim below store floor", [&] { Drainage d(b, {{.25, 1}}, {{0, 0, .2, 1}}); });
  Drainage d(b, {{0, 1}}, {{0, 0, .2, 1}});
  Road w(2);
  Pool p(1);
  rejects("wrong shape", [&] { d.route({}, p, 1); });
  rejects("zero time", [&] { d.route(w, p, 0); });
  p[0].tracer = 1;
  rejects("dry storage tracer", [&] { d.route(w, p, 1); });
}
} // namespace
int main() {
  Suite s;
  inflow(s);
  reverse(s);
  shared(s);
  release(s);
  bad(s);
  return s.done();
}
