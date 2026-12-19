#include <chemistry/powder/bounds.hpp>
#include <chemistry/powder/composition.hpp>
#include <calx/verification/check.hpp>

#include <bit>
#include <limits>
#include <random>

namespace {
using calx::verification::Suite;
using namespace chemistry::powder;
constexpr double nan_value = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try { f(); } catch (const E&) { caught = true; }
  s.require(name, caught);
}

void simple(Suite& s) {
  const Vector a{1, 1, 0, 0}, b{0, 0, 2, 1};
  const Window w{0, 4};
  auto f = fit({3, 5, -3, 1}, {a, b}, w, {1, 2, 1, 1});
  s.check("weighted nonnegative scale", f.amplitudes[0] - 3.4, 1e-13);
  s.check("negative unconstrained amplitude excluded", f.amplitudes[1], 0);
  s.check("weighted residual sum", f.loss - 10.8, 1e-12);
  s.check("sensitivity respects weights", f.influence(0, 0) - .8, 1e-13);
  s.require("inactive shift explicitly marked", f.status[1] == Shift::absent && f.status[0] == Shift::fixed);
  auto none = fit({-1,-1,-2,-1}, {a,b}, w);
  s.require("empty active subset", none.parameters == 0 && none.relative_residual == 1);
  const auto scaled = fit({3,5,6,3}, {{1e-18,1e-18,0,0}, {0,0,2e20,1e20}}, w);
  s.check("phase scaling invariance", scaled.amplitudes[0]/1e18 - 4, 1e-13);
  s.check("large template", scaled.amplitudes[1]*1e20 - 3, 1e-13);
  const Vector pulse{0, 0, 0, 1, 0, 0, 0};
  auto edge = fit({0,0,0,0,2,0,0}, {pulse}, {1,6,1,0});
  s.require("search boundary", edge.status[0] == Shift::bound && edge.shifts[0] == 1);
  auto center = fit(pulse, {pulse}, {1,6,1,0});
  s.require("nondifferentiable shift knot", center.status[0] == Shift::knot && center.shifts[0] == 0);
  auto partial = fit({0,0,2,3,0,0,0}, {pulse}, {1,6,1,0});
  s.check("fractional left shift", partial.shifts[0] + .4, 1e-14);
  s.check("shift conserves intensity", partial.amplitudes[0] - 5, 1e-14);
}

void matching(Suite& s) {
  const std::size_t n = 161;
  Vector edges;
  for (std::size_t i = 0; i <= n; ++i) edges.push_back(18 + .05*i);
  const auto a = integrate(edges, std::array{Line{20, 12}, Line{23.9, 4}}, {.03,.01,.05,.25});
  const auto b = integrate(edges, std::array{Line{20.1, 10}, Line{24, 7}}, {.01,0,.03,.15});
  const Window w{3,n-3,3,2};
  Vector data(n), sd(n);
  for (std::size_t i = w.begin; i < w.end; ++i) {
    const auto t = 2. * (i-w.begin) / (w.end-w.begin-1) - 1;
    data[i] = .2 * (.3 * a[i-3] + .7 * a[i-2]) + 1.7 * (.6 * b[i+2] + .4 * b[i+1]) + 5 - .2*t;
    sd[i] = .1 + .01*(i%7);
  }
  auto f = fit(data, {a,b}, w, sd);
  s.require("all continuous shift boxes and selected face", f.regions == 36 && f.parameters == 6 &&
            f.status[0] == Shift::interior && f.status[1] == Shift::interior);
  s.check("overlapping low-abundance phase", f.amplitudes[0] - .2, 5e-12);
  s.check("overlapping strong phase", f.amplitudes[1] - 1.7, 5e-12);
  s.check("positive shift", f.shifts[0] - 2.3, 1e-10);
  s.check("negative shift", f.shifts[1] + 1.6, 1e-10);
  s.check("joint intercept", f.background[0] - 5, 1e-12);
  s.check("signed drift", f.background[1] + .2, 1e-12);
  s.check("weighted residual", f.relative_residual, 1e-12);
  auto fixed = fit(data, {a,b}, {3,n-3,0,2}, sd);
  s.require("fixed pattern can bias composition", std::abs(fixed.amplitudes[0] - .2) > .1);
  for (std::size_t i : {4,32,44,119,125,150}) {
    auto l = data, r = data;
    l[i] -= 1e-5;
    r[i] += 1e-5;
    auto low = fit(l, {a,b}, w, sd), high = fit(r, {a,b}, w, sd);
    for (std::size_t j = 0; j < 2; ++j)
      s.check("profiled scale influences by central difference",
              (high.amplitudes[j]-low.amplitudes[j])/2e-5 - f.influence(j,i-w.begin), 5e-8);
  }
}

// Small cases can be solved independently by enumerating every face
// of every box, then solving unconstrained normal equations on each face.
double enumerate(const Vector& y, const std::vector<Vector>& ref, const Vector& sigma) {
  double best = std::numeric_limits<double>::infinity();
  for (int delta : {-1, 0})
    for (int other : {-1, 0})
      for (unsigned mask = 0; mask < 16; ++mask) {
        const auto terms = 2 + std::popcount(mask);
        Rectangular design(y.size()-2, terms);
        Vector target(y.size()-2);
        for (std::size_t j = 1; j+1 < y.size(); ++j) {
          const auto r = j-1;
          target[r] = y[j]/sigma[j];
          design(r,0) = 1/sigma[j];
          design(r,1) = static_cast<double>(j)/sigma[j];
          std::size_t col = 2;
          for (int k = 0; k < 4; ++k)
            if (mask & (1u << k)) {
              const int from = static_cast<int>(j) - (k/2 ? other : delta) - k%2;
              design(r,col++) = ref[k/2][from]/sigma[j];
            }
        }
        const Vector x = calx::linalg::multiply(inverse(gram(design)), multiply_transpose(design, target));
        if (std::any_of(x.begin()+2, x.end(), [](double a){return a < -1e-9;})) continue;
        auto predicted = multiply(design, x);
        double loss = 0;
        for (std::size_t i = 0; i < target.size(); ++i) loss += std::pow(target[i]-predicted[i], 2);
        best = std::min(best, loss);
      }
  return best;
}

void randomized(Suite& s) {
  std::mt19937 generator(41);
  std::uniform_real_distribution<double> draw(0, 1);
  for (int trial = 0; trial < 48; ++trial) {
    const std::size_t n = 18;
    Vector a(n), b(n), data(n), sigma(n);
    for (std::size_t i = 0; i < n; ++i) {
      a[i] = draw(generator);
      b[i] = .4*a[i] + draw(generator);
      data[i] = draw(generator) - .5;
      sigma[i] = .1 + draw(generator);
    }
    auto got = fit(data, {a,b}, {1,n-1,1,2}, sigma);
    s.check("all-face enumeration of a noisy signed baseline",
            got.loss - enumerate(data, {a,b}, sigma), 3e-10);
  }
}

void uncertainty(Suite& s) {
  const auto fractions_one = fractions({4,3,0}, {2,1,1}, {2,1,4});
  s.check("missing phase mass", fractions_one[2], 0);
  s.check("relative mass calibration", fractions_one[0] - 4./7, 1e-15);
  const std::vector<Vector> ref{{1,0,1,0},{0,1,0,1}};
  const auto sample = fit({3,2,1,2}, ref, {0,4});
  const auto calibrant = fit({1,.5,1,1.5}, ref, {0,4});
  const Vector sd(4,1);
  auto out = quantify(sample,calibrant,{1,1},sd,sd,2);
  // Mass derivatives are +/- 1/8 per sample amplitude, +/- 1/4 per
  // calibrant amplitude. Each amplitude averages two channels.
  s.check("point estimate", out.mass[0] - .5, 1e-15);
  s.check("independent variance", out.independent(0,0) - 5./64, 1e-14);
  s.check("closure-induced anticorrelation", out.independent(0,1) + 5./64, 1e-14);
  s.check("paired residual cancellation", out.paired_blocks(1,1), 1e-26);
  const auto backwards = fit({1,1.5,1,.5}, ref, {0,4});
  out = quantify(sample,backwards,{1,1},sd,sd,2);
  s.check("paired aligned residuals", out.paired_blocks(1,1) - 1./16, 1e-14);
  s.check("block covariance preserves closure", out.paired_blocks(0,1) + 1./16, 1e-14);
  rejects<std::domain_error>(s, "absent phase covariance",
     [&] { quantify(fit({1,-1,1,-1}, ref, {0,4}),sample,{1,1},sd,sd,2); });
  rejects(s, "negative SD", [&] { quantify(sample,calibrant,{1,1},sd,{1,-1,1,1},2); });
  rejects(s, "single block", [&] { quantify(sample,calibrant,{1,1},sd,sd,4); });
  rejects(s, "missing calibrant", [&] { fractions({1,2},{1,0},{1,1}); });
  rejects(s, "invalid standard weights", [&] { fractions({1,2},{1,2},{1,nan_value}); });
  rejects<std::domain_error>(s, "zero total", [&] { fractions({0},{2},{1}); });
}

void envelopes(Suite& s) {
  // A unit isolated line at a knot. One, and only one, neighbor can
  // carry extra mass. An unconstrained blur would use both neighbors.
  const Vector pulse{0, 0, 0, 1, 0, 0, 0};
  const Window w{1, 6, 1};
  auto r = amplitude_limits(pulse, {pulse}, w, .25);
  s.require("six distinct supports for one shift of radius one", r.faces == 6);
  s.check("constrained profile lower at knot", r.lower[0] - .5, 1e-14);
  s.check("union of adjacent supports upper", r.upper[0] - (1 + std::sqrt(.5)), 1e-14);
  auto narrow = amplitude_limits(pulse, {pulse}, w, 0);
  s.check("singleton at zero residual", narrow.lower[0] - 1, 1e-13);
  s.check("singleton upper", narrow.upper[0] - 1, 1e-13);
  auto wide = amplitude_limits(pulse, {pulse}, w, 1.01);
  s.check("allows disappearance", wide.lower[0], 0);
  s.require("nested feasible sets", wide.upper[0] > r.upper[0]);
  const std::vector<Vector> library{{1,0,0}, {0,1,0}};
  auto limits = amplitude_limits({1,-1,0},library,{0,3},1.21);
  s.check("one-sided absent phase", limits.lower[1], 0);
  s.check("absent phase upper despite zero local gradient", limits.upper[1] - .1, 1e-14);
  s.check("active phase residual allowance", limits.lower[0] - (1 - std::sqrt(.21)), 1e-14);
  s.check("active phase upper", limits.upper[0] - (1 + std::sqrt(.21)), 1e-14);
  // Remove the component along a fitted intercept from the first
  // weighted indicator. Squared norm of the remainder is 2/9.
  auto partial = amplitude_limits({4,1,1}, {{1,0,0}}, {0,3,0,1}, .25, {2,1,1});
  s.check("profiled background lower", partial.lower[0] - (3 - .5*std::sqrt(4.5)), 2e-14);
  s.check("profiled background upper", partial.upper[0] - (3 + .5*std::sqrt(4.5)), 2e-14);
  rejects<std::domain_error>(s, "infeasible allowance",
    [&]{ amplitude_limits({1,-1,0},library,{0,3},.99); });
  rejects(s, "invalid residual budget", [&] { amplitude_limits(pulse, {pulse}, w, nan_value); });
}

void invalid(Suite& s) {
  const Vector v{0,1,2,0,0,1};
  rejects(s, "no phases", [&] { fit(v, {}, {1,5}); });
  rejects(s, "bad span", [&] { fit(v, {v}, {3,2}); });
  rejects(s, "left shift support", [&] { fit(v, {v}, {0,5,1}); });
  rejects(s, "right shift support", [&] { fit(v, {v}, {1,6,1}); });
  rejects(s, "zero uncertainty", [&] { fit(v, {v}, {0,6}, v); });
  rejects(s, "incomplete template", [&] { fit(v, {{1}}, {0,6}); });
  rejects(s, "missing observation", [&] { fit({1,nan_value}, {{1,0}}, {0,2}); });
  rejects(s, "negative reference", [&] { fit(v, {{1,2,-1,0,0,1}}, {0,6}); });
  rejects<std::domain_error>(s, "confounded references", [&] { fit(v, {v,v}, {0,6}); });
  rejects<std::domain_error>(s, "constant indistinguishable from background", [&] { fit(v, {Vector(6,1)}, {0,6,0,1}); });
  rejects<std::domain_error>(s, "zero reference", [&] { fit(v, {Vector(6)}, {0,6}); });
  rejects<std::length_error>(s, "search budget", [&] {fit(Vector(128,1),std::vector<Vector>(6,Vector(128,1)),{5,123,5});});
}
} // namespace
int main() {
  Suite suite;
  simple(suite);
  matching(suite);
  randomized(suite);
  uncertainty(suite);
  envelopes(suite);
  invalid(suite);
  return suite.done();
}
