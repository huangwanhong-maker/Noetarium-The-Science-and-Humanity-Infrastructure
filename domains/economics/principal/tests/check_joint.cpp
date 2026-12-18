// Independent small transport LP. Include all selected/absent pairs
// directly, so no trimming formula or inferred overlap bounds enter here.
#include "common.hpp"
#include <calx/optimisation/linear_programming.hpp>
#include <calx/random/stream.hpp>

namespace {
using calx::linalg::Rectangular;
using calx::optimisation::LinearProgram;
using Vector = std::vector<double>;
struct Transport {
  LinearProgram p;
  Vector mean, probability;
  double control = 0;
  Transport(const std::vector<Stratum>& groups, Interval total) {
    // Two control outcomes, three offer outcomes, plus absence on
    // each side. Scale all probabilities by t=1/overall overlap.
    const auto n = 1 + 12 * groups.size();
    Vector active(n), scale(n);
    mean.resize(n);
    probability.resize(n);
    double w = 0;
    for (const auto& g : groups)
      w += g.weight;
    std::vector<Vector> eq, ub;
    for (std::size_t k = 0; k < groups.size(); ++k) {
      const auto& g = groups[k];
      const auto start = 1 + 12 * k;
      const double weight = g.weight / w;
      const double a = g.control[0].mass + g.control[1].mass;
      control += weight * a;
      const double b = g.offer[0].mass + g.offer[1].mass + g.offer[2].mass;
      Vector lost(n), added(n);
      lost[0] = -g.caps.lost;
      added[0] = -g.caps.added;
      for (int i = 0; i < 3; ++i) {
        Vector row(n);
        row[0] = -(i == 2 ? 1 - a : g.control[i].mass);
        for (int j = 0; j < 4; ++j) {
          const auto v = start + 4 * i + j;
          row[v] = 1;
          if (i < 2 && j < 3) {
            const auto d = g.offer[j].value - g.control[i].value;
            active[v] = weight;
            mean[v] = weight * d;
            probability[v] = weight * (d > 1);
          } else if (i < 2)
            lost[v] = 1;
          else if (j < 3)
            added[v] = 1;
        }
        eq.push_back(row);
        p.b_eq.push_back(0);
      }
      for (int j = 0; j < 4; ++j) {
        Vector col(n);
        col[0] = -(j == 3 ? 1 - b : g.offer[j].mass);
        for (int i = 0; i < 3; ++i)
          col[start + 4 * i + j] = 1;
        eq.push_back(col);
        p.b_eq.push_back(0);
      }
      ub.push_back(lost);
      p.b_ub.push_back(0);
      ub.push_back(added);
      p.b_ub.push_back(0);
    }
    eq.push_back(active);
    p.b_eq.push_back(1);
    scale[0] = total.lower;
    ub.push_back(scale);
    p.b_ub.push_back(1);
    scale[0] = -total.upper;
    ub.push_back(scale);
    p.b_ub.push_back(-1);
    p.a_eq = Rectangular::from_rows(eq);
    p.a_ub = Rectangular::from_rows(ub);
  }
  double solve(bool upper, const Vector& cost, bool tipping = false, double target = 0) const {
    auto lp = p;
    lp.c = cost;
    if (upper)
      for (double& v : lp.c)
        v = -v;
    if (tipping) {
      lp.b_ub.push_back(target);
      lp.a_ub.rows++;
      lp.a_ub.a.insert(lp.a_ub.a.end(), cost.begin(), cost.end());
      lp.c.assign(cost.size(), 0.);
      lp.c[0] = 1.;
    }
    const auto r = calx::optimisation::simplex(lp, {.tolerance = 1e-10});
    if (r.status != calx::optimisation::LpStatus::optimal) throw std::runtime_error("transport oracle failed");
    if (tipping) return control - 1. / r.value;
    return upper ? -r.value : r.value;
  }
};

void compare(Suite& s) {
  calx::random::Stream rng(543, 17, 21, 2);
  double em = 0, ep = 0, eb = 0, ew = 0;
  for (unsigned iter = 0; iter < 72; ++iter) {
    std::vector<Stratum> groups;
    for (int i = 0; i < 3; ++i) {
      const auto a = rng.uniform(.55, .9), b = rng.uniform(.55, .9);
      const auto x = rng.uniform(.1, .9), y = rng.uniform(.1, .45), z = rng.uniform(.1, .45);
      const auto draw = [&] { return static_cast<double>(rng.below(13)) - 5; };
      const double floor = std::min(a, b) - rng.uniform(0., .25);
      groups.push_back({{{draw(), a * x}, {draw(), a * (1 - x)}},
                        {{draw(), b * y}, {draw(), b * z}, {draw(), b * (1 - y - z)}},
                        rng.uniform(1., 5.),
                        {a - floor, b - floor}});
    }
    const auto share = Study(groups).common();
    const Interval total{std::lerp(share.lower, share.upper, .2), std::lerp(share.lower, share.upper, .8)};
    const Study study(groups, total);
    Transport oracle(groups, total);
    const auto m = mean(study), p = benefit(study, 1);
    for (bool upper : {false, true}) {
      const auto& value = upper ? m.upper : m.lower;
      const auto& prob = upper ? p.upper : p.lower;
      em = std::max(em, std::abs(value.value - oracle.solve(upper, oracle.mean)));
      ep = std::max(ep, std::abs(prob.value - oracle.solve(upper, oracle.probability)));
      ew = std::max(
          {ew, std::abs(selected(study, value) - value.fraction), std::abs(selected(study, prob) - prob.fraction)});
    }
    const auto target = std::lerp(m.lower.value, m.upper.value, .25);
    const auto tip = mean_at_most(study, target).value();
    eb = std::max(eb, std::abs(tip.lost - oracle.solve(false, oracle.mean, true, target)));
  }
  close(s, "weighted mean vs full couplings including absence", em, 0., 1e-8);
  close(s, "weighted gains vs full couplings including absence", ep, 0., 1e-8);
  close(s, "smallest loss across strata vs transport LP", eb, 0., 1e-8);
  close(s, "allocation witnesses recover population denominator", ew, 0.);
}
} // namespace
int main() {
  Suite s;
  compare(s);
  return s.done();
}
