#include <molecular_science/spectra/vibronic.hpp>
#include <molecular_science/response/linear.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <vector>

namespace {
using namespace molecular_science::spectra;
namespace geo = molecular_science::geometry;
using calx::linalg::Matrix;
using calx::verification::Suite;

template<class Exception = std::logic_error, class F> bool rejected(F f) {
  try { f(); }
  catch (const Exception&) { return true; }
  return false;
}

Matrix rotate(double theta) {
  Matrix j(2);
  j(0, 0) = j(1, 1) = std::cos(theta);
  j(1, 0) = std::sin(theta);
  j(0, 1) = -j(1, 0);
  return j;
}

double strength(const VibronicSpectrum& band) {
  double total = 0.;
  for (const auto& line : band.lines) total += line.oscillator_strength;
  return total;
}

void elementary(Suite& s) {
  constexpr double huang_rhys = 1.4, nu = 860.;
  const double shift = std::sqrt(2 * huang_rhys) / oscillator_scale(nu);
  const FranckCondon displaced({{nu}, {nu}, Matrix::identity(1), {shift}});
  const auto lines = displaced.absorption(17000., {{1., 0., 0.}}, {0, 25});
  s.check("relaxation = S times frequency", displaced.relaxation_cm() - huang_rhys * nu, 1e-12);
  s.check("zero-quantum log amplitude", displaced.log_vacuum_overlap() + .5 * huang_rhys, 1e-15);
  double p = std::exp(-huang_rhys), error = 0.;
  for (std::size_t j = 0; j < lines.final.size(); ++j) {
    const auto& l = lines.at(0, j);
    error = std::max(error, std::abs(l.franck_condon - p));
    p *= huang_rhys / (j + 1.);
  }
  s.check("entire Poisson progression", error, 1.5e-15);
  s.check("Franck-Condon closure", lines.captured_probability - 1., 3e-15);
  const auto short_band = displaced.absorption(17000., {{1., 0., 0.}}, {0, 0});
  s.check("incomplete progression is unnormalized", short_band.captured_probability - std::exp(-huang_rhys), 1e-15);

  const FranckCondon squeezed({{400.}, {1200.}, Matrix::identity(1), {0.}});
  const auto even = squeezed.absorption(20000., {{0., 1., 0.}}, {0, 50});
  s.check("frequency change vacuum factor", even.at(0, 0).franck_condon - std::sqrt(3.) / 2, 4e-16);
  s.check("unequal-frequency overtone", even.at(0, 2).franck_condon - std::sqrt(3.) / 16, 4e-16);
  double odd = 0.;
  for (std::size_t j = 1; j < even.final.size(); j += 2) odd += even.at(0, j).franck_condon;
  s.check("squeezed vacuum parity", odd, 0.);
  s.check("electronic origin includes change of zero point", squeezed.origin_from_vertical_cm(20000.) - 20400., 0.);
  const FranckCondon unchanged({{500.}, {500.}, Matrix::identity(1), {0.}});
  const TransitionDipole linear{{}, {{0., 1., 0.}}};
  const auto ht = unchanged.absorption(20000., linear, {0, 3});
  s.check("Condon-forbidden origin", ht.at(0, 0).oscillator_strength, 0.);
  s.check("linear dipole opens the fundamental", ht.at(0, 1).transition[1] - 1 / std::numbers::sqrt2, 6e-16);
  s.check("dipole sum in vacuum", ht.captured_dipole_square - .5, 4e-16);
  const auto hot = unchanged.absorption(200., linear, {18, 19, 300.});
  s.check("thermal dipole closure", hot.captured_dipole_square - hot.exact_dipole_square, 3e-15);
  s.check("odd hot-band dipole", hot.at(3, 2).transition[1] - std::sqrt(1.5), 2e-15);
  s.require("nonpositive energy kept out of absorption", hot.at(3, 2).wavenumber_cm < 0 &&
            hot.at(3, 2).oscillator_strength == 0 && hot.at(2, 3).oscillator_strength > 0);
  const auto warm = unchanged.absorption(20000., {{0., 1., 0.}}, {1, 5, 1000.});
  const auto ratio = std::exp(-1.4387768775039338 * .5);
  s.check("exact Boltzmann mass within an initial cutoff", warm.initial_population - (1 - ratio * ratio), 4e-16);
  s.check("final completeness limited by initial truncation", warm.captured_probability - warm.initial_population, 8e-16);
}

void overtones(Suite& s) {
  // Equal-frequency displacement with Huang-Rhys factor 20. Independent
  // associated Laguerre values computed in mpmath with 80 decimal digits.
  const double shift = std::sqrt(40.) / oscillator_scale(850.);
  const auto forward = FranckCondon({{850.}, {850.}, Matrix::identity(1), {shift}})
      .absorption(20000., {{1., 0., 0.}}, {128, 256, 300.});
  const auto reverse = FranckCondon({{850.}, {850.}, Matrix::identity(1), {-shift}})
      .absorption(20000., {{1., 0., 0.}}, {256, 128, 300.});
  s.check("high-overtone negative amplitude", forward.at(128, 181).overlap + .011708001652406317, 3e-14);
  s.check("high-overtone positive amplitude", forward.at(127, 174).overlap - .05807709071009201, 3e-14);
  s.check("high-overtone diagonal", forward.at(128, 128).overlap - .06656379699172667, 3e-14);
  s.check("hot band lowering transition", forward.at(103, 96).overlap - .017641455055120735, 3e-14);
  s.check("signed reciprocity at odd occupation difference",
          forward.at(128, 181).overlap - reverse.at(181, 128).overlap, 3e-15);
  s.check("reversing displacement changes odd sign",
          forward.at(103, 96).overlap + reverse.at(103, 96).overlap, 3e-15);
  auto flip = Matrix::identity(1);
  flip(0, 0) = -1.;
  const auto reflected = FranckCondon({{850.}, {850.}, flip, {shift}})
      .absorption(20000., {{1., 0., 0.}}, {128, 181});
  s.check("reflected initial coordinate changes odd initial sign",
          reflected.at(127, 174).overlap + forward.at(127, 174).overlap, 3e-15);
  s.check("large-displacement thermal closure", forward.captured_probability - 1., 2e-14);
}

void unequal_overtones(Suite& s) {
  // Independent 90-decimal recurrence with frequency ratio a^2 = nu_f/1000
  // and d = sqrt(40)*a. A one-ulp change used to flip the sign of F(110,73).
  const double shift = std::sqrt(40.) / oscillator_scale(1000.);
  const auto near = std::nextafter(1000., 1001.);
  const auto close = FranckCondon({{1000.}, {near}, Matrix::identity(1), {shift}})
      .absorption(200000., {{1., 0., 0.}}, {110, 110, 300.});
  s.check("one-ulp unequal-frequency overtone", close.at(110, 73).overlap - .07927643159579250, 2e-13);

  const FranckCondon model({{1000.}, {850.}, Matrix::identity(1), {shift}});
  const auto band = model.absorption(200000., {{}, {{1., 0., 0.}}}, {256, 256, 300.});
  s.check("unequal-frequency negative amplitude", band.at(110, 72).overlap + .02032716299632704, 2e-13);
  s.check("unequal-frequency high progression", band.at(181, 128).overlap - .06258568097125076, 2e-13);
  s.check("unequal-frequency exchanged occupations", band.at(128, 181).overlap - .04526126496151666, 2e-13);
  s.check("unequal-frequency maximum degree", band.at(256, 256).overlap + .05509943859186130, 2e-13);
  const double coordinate = (std::sqrt(110.) * band.at(109, 72).overlap +
                             std::sqrt(111.) * band.at(111, 72).overlap) / std::numbers::sqrt2;
  s.check("high-overtone dipole via oscillator ladder", band.at(110, 72).transition[0] - coordinate, 2e-12);
  const auto reverse = FranckCondon({{850.}, {1000.}, Matrix::identity(1), {-shift}})
      .absorption(200000., {{1., 0., 0.}}, {128, 181});
  s.check("unequal-frequency reciprocity", reverse.at(128, 181).overlap - band.at(181, 128).overlap, 2e-13);
  auto reflection = Matrix::identity(1);
  reflection(0, 0) = -1.;
  const auto reflected = FranckCondon({{1000.}, {850.}, reflection, {shift}})
      .absorption(200000., {{1., 0., 0.}}, {55, 107});
  s.check("unequal-frequency reflected coordinate", reflected.at(55, 107).overlap + .13168634098467733, 2e-13);
}

Duschinsky coupled() { return {{540., 1220.}, {750., 980.}, rotate(.47), {.018, -.013}}; }

void quadrature(Suite& s) {
  const auto model = coupled();
  const FranckCondon fc(model);
  const TransitionDipole dipole{{.3, -.12, .6}, {{.18, .03, .1}, {-.05, .2, .24}}};
  const auto band = fc.absorption(16850., dipole, {4, 8, 410.});
  s.require("all states through total quanta", band.initial.size() == 15 && band.final.size() == 45 &&
            band.lines.size() == 675 && band.initial[12].quanta == std::vector<unsigned>{2, 2} &&
            band.final[13].quanta == std::vector<unsigned>{1, 3});
  s.check("physical mass and frequency units", fc.relaxation_cm() - 510.98169939024217, 6e-13);
  // Direct quadrature of oscillator eigenfunctions on a 96 x 96 Gauss-Hermite
  // grid in the initial coordinates. No generating-function recurrence used.
  struct Reference { std::size_t i, j; double overlap; Dipole transition; };
  constexpr Reference reference[]{
    {0, 0, .7003400894888112, {.165961628950272, -.01817077196582681, .4898024210473368}},
    {0, 2, -.4243103848995335, {-.08193382911989495, .10452374430536138, -.17020137561867818}},
    {1, 4, -.12169284141563518, {.02384529860946628, .0446985792666224, -.013732492605637825}},
    {2, 3, -.1198318409814888, {-.04054194118057826, .041474173845864444, -.03864136503179327}},
    {9, 7, -.09441500815722746, {-.022171887257754055, -.03348918440772011, -.11215624812657676}},
    {12, 13, .1351802101147709, {.09965625119501884, -.010224163814795021, .10899041001249549}},
    {14, 23, .09554322672745434, {.040233580794348786, -.04703227451031985, .015559808983897106}}};
  double f_error = 0., mu_error = 0.;
  for (const auto& test : reference) {
    const auto& line = band.at(test.i, test.j);
    f_error = std::max(f_error, std::abs(line.overlap - test.overlap));
    for (std::size_t axis = 0; axis < 3; ++axis)
      mu_error = std::max(mu_error, std::abs(line.transition[axis] - test.transition[axis]));
  }
  s.check("direct quadrature of signed two-mode overlaps", f_error, 4e-15);
  s.check("direct quadrature of three dipole components", mu_error, 4e-15);
  s.check("thermal mass by explicit sums", band.initial_population - .9999166376558236, 3e-15);
  s.check("thermal Franck-Condon sum", band.captured_probability - .999853547180847, 3e-15);
  s.check("thermal non-Condon sum", band.captured_dipole_square - .5449817517633854, 3e-15);
  s.check("total absorption versus direct integration", strength(band) - .02900362558472403, 3e-14);
  s.check("hot combination intensity", band.at(14, 23).oscillator_strength - 6.412366705520376e-12, 6e-24);
  const auto wider = fc.absorption(16850., dipole, {15, 35, 410.});
  s.check("finite-temperature overlap convergence", 1 - wider.captured_probability, 3e-10);
  s.check("thermal dipole completeness after refinement",
          wider.exact_dipole_square - wider.captured_dipole_square, 5e-10);

  const auto reverse = rotate(-.47);
  std::vector<double> shift(2);
  for (int i = 0; i < 2; ++i)
    for (int j = 0; j < 2; ++j) shift[i] -= reverse(i, j) * model.shift[j];
  const FranckCondon inverse({model.final_cm, model.initial_cm, reverse, shift});
  const auto back = inverse.absorption(16850., {{1., 0., 0.}}, {8, 4});
  double transpose_error = 0.;
  for (std::size_t i = 0; i < band.initial.size(); ++i)
    for (std::size_t j = 0; j < band.final.size(); ++j)
      transpose_error = std::max(transpose_error, std::abs(band.at(i, j).overlap - back.at(j, i).overlap));
  s.check("interchanging surfaces transposes the overlap table", transpose_error, 1e-14);
  auto reflected = model;
  reflected.shift[0] *= -1;
  for (int j = 0; j < 2; ++j) reflected.rotation(0, j) *= -1;
  const auto reflection = FranckCondon(reflected).absorption(16850., dipole, {4, 8, 410.});
  s.check("mode sign leaves oscillator strengths unchanged", strength(band) - strength(reflection), 2e-15);
  s.check("odd occupation changes sign", reflection.at(1, 4).overlap + band.at(1, 4).overlap, 2e-15);
}

void water_reference(Suite& s) {
  // Wang et al. Phys Rev X 10, 021060 (2020), Table II and Eqs. A2-A3.
  // The tabulated numerical angle reproduces their Table III in radians.
  const auto u = rotate(-.16598);
  constexpr double electron_da = 9.1093837139e-31 / 1.66053906892e-27;
  const auto factor = geo::bohr_nm * std::sqrt(electron_da);
  std::vector<double> shift(2);
  for (int i = 0; i < 2; ++i) shift[i] = -factor * (5.05 * u(i, 0) + 49.47 * u(i, 1));
  const Duschinsky model{{3830.91, 1649.27}, {2619.09, 1602.85}, u, shift};
  s.check("published water stretch displacement",
          oscillator_scale(2619.09) * shift[0] / std::numbers::sqrt2 + 1.0162, 3e-4);
  s.check("published water bend displacement",
          oscillator_scale(1602.85) * shift[1] / std::numbers::sqrt2 + 2.8977, 3e-4);
  // Only Franck-Condon factors are compared. The origin and dipole are arbitrary.
  const auto band = FranckCondon(model).absorption(1., {{1., 0., 0.}}, {0, 48});
  const auto factor_at = [&](unsigned a, unsigned b) {
    return band.transition(std::array{0u, 0u}, std::array{a, b}).franck_condon;
  };
  s.check("water 0-0 versus ezSpectrum", factor_at(0, 0) - 7.92e-5, 1e-7);
  s.check("water eight bending quanta versus ezSpectrum", factor_at(0, 8) - .0419, 5e-5);
  s.check("water stretch-bend combination versus ezSpectrum", factor_at(1, 8) - .0592, 6e-5);
  s.check("water high progression tail versus ezSpectrum", factor_at(1, 15) - .00442, 1e-5);
  s.check("water two-mode closure", band.captured_probability - 1., 2e-12);
  s.require("occupation outside the selected basis", rejected([&] { factor_at(2, 47); }));
}

struct Springs {
  geo::Positions minimum;
  double scale;
  geo::Evaluation operator()(const geo::Positions& points) const {
    geo::Evaluation e{0., geo::Positions(points.size())};
    for (std::size_t i = 0; i < points.size(); ++i)
      for (std::size_t j = 0; j < i; ++j) {
        const auto v = points[j] - points[i];
        const double k = scale * (j ? 58000. : 350000.);
        const double d = norm(v) - norm(minimum[j] - minimum[i]);
        e.energy += .5 * k * d * d;
        const auto f = k * d * geo::unit(v);
        e.forces[i] += f;
        e.forces[j] -= f;
      }
    return e;
  }
};

void aligned_modes(Suite& s) {
  const geo::Positions x{{0, 0, 0}, {.097, 0., 0.}, {-.025, .093, 0.}};
  geo::Positions y{{0, 0, 0}, {.104, 0., 0.}, {-.020, .095, 0.}};
  const std::array<double, 3> m{16., 1., 1.};
  const auto vx = geo::vibrations(Springs{x, 1.}, x, m, 1.e-6);
  auto vy = geo::vibrations(Springs{y, .87}, y, m, 1.e-6);
  const auto fit = duschinsky(x, vx, y, vy, m);
  s.require("three internal modes, nontrivial subspace correction",
            fit.transform.size() == 3 && fit.smallest_cosine < .9999 && fit.smallest_cosine > .999);
  s.check("all structural displacement is vibrational", fit.residual_displacement, 3e-15);
  double projected = 0.;
  for (double q : fit.transform.shift) projected += q * q;
  s.check("mass-weighted displacement norm", projected - 18 * fit.rmsd_nm * fit.rmsd_nm, 2e-17);
  s.require("subspace tolerance enforced", rejected([&] { duschinsky(x, vx, y, vy, m, .9999); }));
  const auto permute = [](geo::Vec3 p) { return geo::Vec3{p.z, p.x, p.y}; };
  for (auto& p : y) p = permute(p) + geo::Vec3{.24, -.71, .15};
  for (auto& mode : vy.modes)
    for (auto& p : mode.displacement) p = permute(p);
  const auto rotated = duschinsky(x, vx, y, vy, m);
  double discrepancy = 0.;
  for (int i = 0; i < 3; ++i) {
    discrepancy = std::max(discrepancy, std::abs(fit.transform.shift[i] - rotated.transform.shift[i]));
    for (int j = 0; j < 3; ++j)
      discrepancy = std::max(discrepancy, std::abs(fit.transform.rotation(i, j) - rotated.transform.rotation(i, j)));
  }
  s.check("change of Cartesian frame", discrepancy, 5e-14);
  const auto band = FranckCondon(rotated.transform).absorption(20000., {{.5, .2, 0.}}, {1, 8, 298.15});
  s.check("triatomic spring band capture", band.captured_probability - band.initial_population, 2e-11);
  auto bad = vy;
  bad.modes[0].displacement[0].x += .01;
  s.require("reject unprojected rigid motion", rejected([&] { duschinsky(x, vx, y, bad, m); }));
  bad = vy;
  bad.modes[0] = bad.modes[1];
  s.require("reject repeated mode vector", rejected([&] { duschinsky(x, vx, y, bad, m); }));
  bad = vy;
  bad.modes.pop_back();
  s.require("unmatched mode spaces", rejected([&] { duschinsky(x, vx, y, bad, m); }));
  const double l = 1. / std::numbers::sqrt2;
  const auto diatomic = duschinsky(geo::Positions{{-.05, 0., 0.}, {.05, 0., 0.}},
      geo::Vibrations{{{800., {{-l, 0., 0.}, {l, 0., 0.}}}}},
      geo::Positions{{0., 0., -.06}, {0., 0., .06}},
      geo::Vibrations{{{750., {{0., 0., -l}, {0., 0., l}}}}}, std::array{1., 1.});
  s.check("diatomic reduced-mass projection", diatomic.transform.shift[0] + .02 * l, 2e-16);
  s.check("diatomic axial orientation", diatomic.transform.rotation(0, 0) - 1., 1e-15);
}

void response_and_profile(Suite& s) {
  namespace el = molecular_science::electronic;
  namespace resp = molecular_science::response;
  const auto mol = el::sto3g({{1, {}}, {1, {1.4, 0., 0.}}});
  const auto root = resp::Kernel(mol, el::rhf(mol)).solve().roots.front();
  const FranckCondon fc({{4400.}, {4400.}, Matrix::identity(1), {.012}});
  const auto band = fc.from_root(root, {0, 30});
  s.check("TDHF oscillator strength recovered by displaced oscillator sum",
          band.total_oscillator_strength() - root.oscillator_strength, 5e-15);
  s.check("vertical to 0-0 conversion",
          band.at(0, 0).wavenumber_cm + fc.relaxation_cm() - root.energy * 219474.63136314112, 2e-7);
  std::vector<double> axis;
  const double step = 50.;
  for (int i = -80; i < 30 * 88 + 80; ++i) axis.push_back(band.at(0, 0).wavenumber_cm + i * step);
  double integrated = 0.;
  for (auto y : band.gaussian(axis, 250.)) integrated += step * y;
  s.check("normalized Gaussian broadening", integrated - root.oscillator_strength, 2e-14);
  s.require("positive width", rejected([&] { band.gaussian(axis, 0.); }));
  s.require("state index bounds", rejected([&] { band.at(1, 0); }));
}

void invalid(Suite& s) {
  const FranckCondon fc(coupled());
  auto bad = coupled();
  bad.rotation(0, 1) = 5.;
  s.require("nonorthogonal transform", rejected([&] { FranckCondon f(bad); }));
  bad = coupled();
  bad.final_cm[0] = -1.;
  s.require("imaginary frequency", rejected([&] { FranckCondon f(bad); }));
  bad = coupled();
  bad.rotation.a.clear();
  s.require("invalid matrix storage", rejected([&] { FranckCondon f(bad); }));
  bad = coupled();
  bad.shift[0] = std::numeric_limits<double>::infinity();
  s.require("nonfinite displacement", rejected([&] { FranckCondon f(bad); }));
  s.require("positive 0-0 energy", rejected([&] { fc.absorption(0., {{}}); }));
  s.require("nonnegative temperature", rejected([&] { fc.absorption(400., {{}}, {0, 1, -1.}); }));
  s.require("all derivative components", rejected([&] { fc.absorption(400., {{}, {{1., 0., 0.}}}); }));
  s.require("preflight product count", rejected([&] { fc.absorption(400., {{}}, {2, 2, 0., 35}); }));
  s.require("preflight state space", rejected([&] { fc.absorption(400., {{}}, {0, 257}); }));
}
} // namespace

int main() {
  Suite s;
  elementary(s);
  overtones(s);
  unequal_overtones(s);
  quadrature(s);
  water_reference(s);
  aligned_modes(s);
  response_and_profile(s);
  invalid(s);
  return s.done();
}
