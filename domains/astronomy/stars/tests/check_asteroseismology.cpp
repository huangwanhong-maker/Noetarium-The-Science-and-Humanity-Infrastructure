#include <astronomy/stars/asteroseismology.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {

using namespace astronomy::stars::asteroseismology;
using calx::verification::Suite;
constexpr double micro = 1e-6;
constexpr DipolePattern giant{{98*micro,9.8*micro,.012},79.32,.165,.976};
constexpr double low = 79*micro, high = 124*micro;
constexpr SearchOptions search{55.,125.};

template<class F> bool rejects(F fn) {
  try { fn(); } catch (const std::exception&) { return true; }
  return false;
}

// Independent bounded determinant in microhertz, with neither phase
// unwrapping nor order labels. The reference grid resolves these fixtures.
struct Angles {
  long double p, g, slope;
};
Angles angles(long double f) {
  const auto slope = std::sqrt(1+.024L*(f-98)/9.8L);
  return {std::numbers::pi_v<long double>*(slope-1)/.012L,
          std::numbers::pi_v<long double>*(1e6L/f/79.32L-.976L),slope};
}
long double determinant(long double f) {
  const auto [p,g,slope] = angles(f);
  return std::sin(p)*std::cos(g)-.165L*std::cos(p)*std::sin(g);
}
double inertia(double f) {
  const auto [p,g,slope] = angles(f);
  const long double ratio = std::cos(g)/std::cos(p);
  return static_cast<double>(1/(1+1e-6L*f*f*79.32L*ratio*ratio/(.165L*9.8L*slope)));
}
std::vector<double> independent() {
  std::vector<double> roots;
  long double left = 79, a = determinant(left);
  for (int j = 1; j <= 30000; ++j) {
    const long double right = 79+45.L*j/30000, b = determinant(right);
    if (std::signbit(a) != std::signbit(b)) {
      long double l = left, r = right;
      for (int i = 0; i < 70; ++i) {
        const auto mid = (l+r)/2;
        if (std::signbit(determinant(mid)) == std::signbit(a)) l = mid;
        else r = mid;
      }
      roots.push_back(static_cast<double>((l+r)/2));
    }
    left = right;
    a = b;
  }
  return roots;
}

void spectrum(Suite& s, const std::vector<double>& reference) {
  const auto modes = mixed_modes(giant,low,high);
  const bool complete = modes.size() == reference.size() && modes.size() == 62;
  s.require("complete root count from the independent determinant",complete);
  if (!complete) return;
  double error = 0, trapping = 0, tau = 0, derivative = 0, sensitivity = 0;
  bool consecutive = true;
  for (std::size_t i = 0; i < modes.size(); ++i) {
    const auto& m = modes[i];
    error = std::max(error,std::abs(m.frequency_hz/micro-reference[i]));
    trapping = std::max(trapping,std::abs(m.zeta-inertia(reference[i])));
    if (i) {
      consecutive &= m.order == modes[i-1].order+1 && m.frequency_hz > modes[i-1].frequency_hz;
      tau = std::max(tau,std::abs(modes[i-1].stretched_period_s-m.stretched_period_s-giant.period_spacing_s));
    }
    const double h = 2e-11;
    const auto plus = phase(giant,m.frequency_hz+h), minus = phase(giant,m.frequency_hz-h);
    derivative = std::max(derivative,std::abs(m.local_spacing_hz*(plus.order-minus.order)/(2*h)-1));
    auto a = giant, b = giant;
    a.coupling += 1e-5;
    b.coupling -= 1e-5;
    sensitivity = std::max(sensitivity,std::abs((phase(a,m.frequency_hz).order-phase(b,m.frequency_hz).order)/
                           2e-5-phase(giant,m.frequency_hz).coupling_derivative));
  }
  s.require("frequency and integer ordering",consecutive);
  s.check("all independent roots in microhertz",error,1e-11);
  s.check("gravity inertia from the cosine ratio",trapping,1e-10);
  s.check("exact stretched period ladder in seconds",tau,1e-10);
  s.check("implicit frequency derivative",derivative,1e-7);
  s.check("coupling derivative",sensitivity,1e-8);
  const auto sub = mixed_modes(giant,modes[7].frequency_hz,modes[23].frequency_hz);
  s.require("closed window retains computed boundary roots",sub.size() == 17 &&
            sub.front().order == modes[7].order && sub.back().order == modes[23].order);
  s.require("empty window between modes",mixed_modes(giant,modes[5].frequency_hz+1e-9,
            modes[6].frequency_hz-1e-9).empty());
  auto shifted = giant;
  shifted.gravity_phase -= 3;
  const auto relabeled = mixed_modes(shifted,low,high);
  bool invariant = relabeled.size() == modes.size();
  for (std::size_t i = 0; i < modes.size() && invariant; ++i)
    invariant &= relabeled[i].order == modes[i].order-3 &&
                 std::abs(relabeled[i].frequency_hz-modes[i].frequency_hz) < 1e-17;
  s.require("integer phase shifts only relabel modes",invariant);
}

void limits(Suite& s) {
  DipolePattern p{{100*micro,10*micro},80.,1.,.2};
  const auto modes = mixed_modes(p,81*micro,118*micro);
  double error = 0;
  for (const auto& m : modes) {
    const auto a = p.acoustic.reference_hz+(m.order-p.gravity_phase)*p.acoustic.separation_hz;
    const auto b = p.acoustic.separation_hz/p.period_spacing_s;
    const auto exact = 2*b/(std::sqrt(a*a+4*b)-a);
    error = std::max(error,std::abs(m.frequency_hz/exact-1));
  }
  s.check("transparent cavities reduce to a quadratic",error,2e-14);

  const double pole = 105*micro;
  p.gravity_phase = 1/pole/p.period_spacing_s-118.5;
  p.coupling = .19;
  const auto coincident = mixed_modes(p,pole-1e-8,pole+1e-8);
  s.require("coincident tangent poles give one regular root",coincident.size() == 1);
  if (!coincident.empty()) {
    s.check("double pole frequency",coincident[0].frequency_hz/pole-1,1e-13);
    s.check("double pole inertia remains finite",coincident[0].zeta-
            1/(1+pole*pole*p.period_spacing_s*p.coupling/p.acoustic.separation_hz),1e-13);
  }

  // Weak coupling at a coincident uncoupled p and g resonance.
  p.gravity_phase = .5;
  p.coupling = 1e-6;
  const auto crossing = mixed_modes(p,99.98*micro,100.02*micro);
  s.require("both sides of a narrow avoided crossing",crossing.size() == 2);
  if (crossing.size() == 2) {
    const double gap = 2*p.acoustic.reference_hz*std::sqrt(p.coupling*p.acoustic.separation_hz*
                       p.period_spacing_s)/std::numbers::pi;
    s.check("square-root coupling gap",(crossing[1].frequency_hz-crossing[0].frequency_hz)/gap-1,1e-5);
    s.check("equal mixing at resonance",crossing[0].zeta-.5,2e-5);
  }

  const auto scales = astronomy::stars::SeismicScales{50000.,{{0.,1.,-.02},{1.,3.,.001},{3.,4.,.002}}};
  const auto adapted = from_scales(scales,100*micro,.15,.3,0.,1.,3.);
  s.check("acoustic radius in seconds",adapted.acoustic.separation_hz/micro-10,1e-13);
  s.check("selected buoyancy cavity in SI units",adapted.period_spacing_s-
          2*std::numbers::pi*std::numbers::pi/std::sqrt(.002),1e-12);
  s.require("convective region alone has no g cavity",
            rejects([&]{from_scales(scales,100*micro,.15,.3,0.,0.,1.);}));
}

void rotation(Suite& s) {
  constexpr Rotation rates{.36*micro,.04*micro};
  const auto modes = mixed_modes(giant,low,high);
  const auto& mode = modes[12];
  const auto pole = triplet(mode,rates,0.), equator = triplet(mode,rates,std::numbers::pi/2);
  s.check("pole-on central component",pole[1].relative_power-1,1e-15);
  s.check("equator-on side power",equator[0].relative_power-.5,1e-15);
  s.check("Ledoux factor at full gravity trapping",splitting(1,rates)-rates.core_hz/2,1e-20);
  s.check("acoustic envelope rotation",splitting(0,rates)-rates.envelope_hz,1e-20);
  std::vector<Splitting> observed;
  double power = 0;
  for (const auto& m : modes) {
    const auto line = triplet(m,rates,.61);
    power = std::max(power,std::abs(line[0].relative_power+line[1].relative_power+line[2].relative_power-1));
    observed.push_back({m.zeta,.5*(line[2].frequency_hz-line[0].frequency_hz),(.002+.006*m.zeta)*micro});
  }
  s.check("total triplet power",power,1e-15);
  const auto fit = fit_rotation(observed);
  s.check("two-zone core recovery",fit.rotation.core_hz/rates.core_hz-1,2e-12);
  s.check("two-zone envelope recovery",fit.rotation.envelope_hz/rates.envelope_hz-1,2e-11);
  s.require("core and envelope covariance",fit.covariance(0,1) < 0 &&
            fit.covariance(0,1) == fit.covariance(1,0) && fit.degrees_of_freedom == observed.size()-2);

  // Weighted straight line in zeta, independent centered-moment solution.
  long double w = 0, x = 0, y = 0;
  for (std::size_t i = 0; i < observed.size(); ++i) {
    auto& item = observed[i];
    item.splitting_hz += item.sigma_hz*std::cos(.6*i);
    const auto wi = 1.L/(item.sigma_hz*item.sigma_hz);
    w += wi;
    x += wi*item.zeta;
    y += wi*item.splitting_hz;
  }
  x /= w;
  y /= w;
  long double xx = 0, xy = 0;
  for (auto item : observed) {
    const auto wi = 1.L/(item.sigma_hz*item.sigma_hz);
    xx += wi*(item.zeta-x)*(item.zeta-x);
    xy += wi*(item.zeta-x)*(item.splitting_hz-y);
  }
  const auto noisy = fit_rotation(observed);
  s.check("weighted core rate",noisy.rotation.core_hz/(2*(y+(1-x)*xy/xx))-1,1e-12);
  s.check("weighted envelope rate",noisy.rotation.envelope_hz/(y-x*xy/xx)-1,1e-12);
  s.check("core variance",noisy.covariance(0,0)/(4*(1/w+(1-x)*(1-x)/xx))-1,1e-12);
  s.check("envelope variance",noisy.covariance(1,1)/(1/w+x*x/xx)-1,1e-12);
  s.check("rotation covariance",noisy.covariance(0,1)/(2*(1/w-x*(1-x)/xx))-1,1e-12);
  s.require("nonzero weighted residual",noisy.chi_square > 1);
  for (auto& datum : observed) datum.zeta = .93;
  s.require("an identical trapping fraction cannot separate two rates",rejects([&]{fit_rotation(observed);}));
  s.require("inclination domain",rejects([&]{triplet(mode,rates,-.1);}));
  s.require("unphysical triplet frequency",rejects([&]{triplet(mode,{1.,1.},.5);}));
}

std::vector<Centroid> observations(const std::vector<double>& roots, bool noise) {
  std::vector<Centroid> data;
  for (std::size_t i = 0; i < roots.size(); i += 3) {
    if ((i+1)%7 == 0) continue;
    const auto sigma = .002+.004*inertia(roots[i]);
    const auto offset = noise ? sigma*std::sin(2.65*(i+1)) : 0.;
    data.push_back({(roots[i]+offset)*micro,sigma*micro});
  }
  return data;
}

void inference(Suite& s, const std::vector<double>& roots) {
  const auto exact = observations(roots,false);
  s.require("eighteen centroids with missing modes and unknown orders",exact.size() == 18);
  const auto fit = infer_pattern(giant.acoustic,exact,search);
  const auto& best = fit.solutions.front();
  s.check("blind period spacing",best.model.period_spacing_s-giant.period_spacing_s,1e-8);
  s.check("blind coupling",best.model.coupling-giant.coupling,1e-8);
  s.check("phase close to cycle boundary",best.model.gravity_phase-giant.gravity_phase,1e-8);
  s.check("exact centroid residuals",best.chi_square,1e-11);
  s.require("resolved integer aliases",fit.solutions.size() >= 2 && fit.solutions[1].chi_square > 100 &&
            fit.solutions.size()+fit.failed == fit.attempted && !best.at_boundary);
  bool assignment = best.matched.size() == exact.size();
  for (std::size_t i = 0; i < best.matched.size() && assignment; ++i)
    assignment &= (!i || best.matched[i].order-best.matched[i-1].order >= 3) &&
                  std::abs(phase(best.model,best.matched[i].frequency_hz).order-best.matched[i].order) < 1e-10;
  s.require("order gaps survive phase wrapping",assignment);

  // Synthetic, independently reproduced by asteroseismology_reference.py.
  const auto measured = observations(roots,true);
  const auto noisy = infer_pattern(giant.acoustic,measured,search);
  const auto& winner = noisy.solutions.front();
  s.check("SciPy period estimate",winner.model.period_spacing_s-79.3175300008049,1e-7);
  s.check("SciPy coupling estimate",winner.model.coupling-.1652065143331,1e-7);
  s.check("SciPy phase estimate",winner.model.gravity_phase-.9793511273252,1e-7);
  s.check("SciPy frequency chi-square",winner.chi_square-8.78064514297252,1e-8);
  const double covariance[3][3] = {
    {8.2552943416e-5,1.9582763102e-6,-1.2682508130e-4},
    {1.9582763102e-6,1.3949049751e-5,-1.7893052077e-6},
    {-1.2682508130e-4,-1.7893052077e-6,1.9823615449e-4}
  };
  double error = 0, norm = 0;
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) error = std::max(error,std::abs(winner.covariance(i,j)/covariance[i][j]-1));
  for (const auto residual : winner.residual_sigma) norm += residual*residual;
  s.check("analytic covariance versus SciPy finite differences",error,3e-5);
  s.check("residual vector norm",norm-winner.chi_square,1e-12);
  s.require("three fitted parameters",winner.degrees_of_freedom == 15);
  auto bounded = search;
  bounded.minimum_coupling = .20;
  const auto clipped = infer_pattern(giant.acoustic,measured,bounded);
  s.require("coupling prior boundary is reported",clipped.solutions[0].at_boundary &&
            std::abs(clipped.solutions[0].model.coupling-.20) < 1e-12 && clipped.solutions[0].chi_square > 10);
}

void invalid(Suite& s, const std::vector<double>& roots) {
  auto p = giant;
  p.coupling = 0;
  s.require("decoupled case needs two independent combs",rejects([&]{mixed_modes(p,low,high);}));
  p.coupling = 1.01;
  s.require("overcoupled model",rejects([&]{mixed_modes(p,low,high);}));
  p = giant;
  p.acoustic.curvature = .4;
  s.require("curvature turning point",rejects([&]{mixed_modes(p,low,high);}));
  s.require("invalid frequency",rejects([&]{phase(giant,0);}));
  s.require("mode count guard",rejects([&]{mixed_modes(giant,low,high,2);}));
  auto data = observations(roots,false);
  auto bounds = search;
  bounds.period_samples = std::numeric_limits<std::size_t>::max();
  s.require("search grid budget",rejects([&]{infer_pattern(giant.acoustic,data,bounds);}));
  bounds = search;
  bounds.iteration_limit = 1;
  bounds.alias_limit = 1;
  s.require("fit must converge",rejects([&]{infer_pattern(giant.acoustic,data,bounds);}));
  data[1] = data[0];
  s.require("repeated centroid",rejects([&]{infer_pattern(giant.acoustic,data,search);}));
  data[0].sigma_hz = NAN;
  s.require("invalid error",rejects([&]{infer_pattern(giant.acoustic,data,search);}));
  const std::array<Splitting,2> singular{{{1.,.001,.01},{1.,.002,.01}}};
  s.require("zero envelope leverage",rejects([&]{fit_rotation(singular);}));
}

} // namespace

int main() {
  Suite s;
  const auto roots = independent();
  spectrum(s,roots);
  limits(s);
  rotation(s);
  inference(s,roots);
  invalid(s,roots);
  return s.done();
}
