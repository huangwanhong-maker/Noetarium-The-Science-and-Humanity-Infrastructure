#include <astronomy/moving_groups/fit.hpp>
#include <calx/verification/check.hpp>

#include <string_view>

namespace {
using namespace astronomy::moving_groups;
using calx::verification::Suite;
using Rows = std::vector<Star>;
constexpr double pi = std::numbers::pi;
constexpr double bad = std::numeric_limits<double>::quiet_NaN();

template <class E = std::invalid_argument, class F> void rejects(Suite& s, std::string_view name, F f) {
  bool caught = false;
  try {
    f();
  } catch (const E&) {
    caught = true;
  }
  s.require(name, caught);
}

double dot3(Vector a, Vector b) { return std::inner_product(a.begin(), a.end(), b.begin(), 0.); }

void geometry_checks(Suite& s) {
  s.check("exact AU and Julian year conversion", au_per_year_kms - 4.740470463533349, 2e-15);
  const Parameters v{10, -15, 17};
  const double q = 12.5, k = q / au_per_year_kms;
  for (auto d : {Direction{0, 0}, Direction{1.3, .8}, Direction{-3, -pi / 2}, Direction{2 * pi, pi / 2}}) {
    const auto g = basis(d);
    s.check("tangent plane orthogonal",
            std::abs(dot3(g.sight, g.east)) + std::abs(dot3(g.sight, g.north)) + std::abs(dot3(g.east, g.north)), 2e-15);
    const auto p = project(d, q, {}, v);
    double error = 0;
    for (std::size_t i = 0; i < 3; ++i) {
      const double velocity = p.true_radial * g.sight[i] + (p.pmra * g.east[i] + p.pmdec * g.north[i]) / k;
      error = std::max(error, std::abs(velocity - v[i]));
    }
    s.check("proper motions reconstruct space motion", error, 1e-14);
  }
  const auto p = project({0, 0}, q, {}, {10, -15, 17, 0, .023, .3, .4, .5, -.8}, -.012);
  s.check("catalogue bias sign", p.parallax - q - .011, 2e-15);
  s.check("positive spin z moves RA east", p.pmra - (-15 * k + .5), 1e-14);
  s.check("positive spin y moves Dec south", p.pmdec - (17 * k - .4), 1e-14);
  s.check("spectroscopic zero point", p.measured_radial - 9.2, 1e-14);
  const double d = .27;
  const auto receding = project({d, 0}, q, {}, Parameters{30});
  s.check("perspective contraction across the sky", receding.pmra + 30 * k * std::sin(d), 1e-14);
  s.check("line-of-sight projection", receding.true_radial - 30 * std::cos(d), 1e-14);
}

void covariance(Suite& s) {
  const Star row{{.31, -.2}, 9.8, 2.4, -.7, {.4, .35, .58, .3, -.25, .48}, Radial{21, .8}, -.12};
  Model model{{{10, 1}}};
  model.dispersion = .24;
  const Parameters p{15., 5., -2.};
  const auto m = project(row.direction, 10, {}, p, row.known_offset);
  const double extra = std::pow(10 * model.dispersion / au_per_year_kms, 2);
  const double a = .16, b = .35 * .35 + extra, c = .58 * .58 + extra, f = .3 * .4 * .35, g = -.25 * .4 * .58,
               h = .48 * .35 * .58;
  const double det = a * b * c + 2 * f * g * h - a * h * h - b * g * g - c * f * f;
  const double x = row.parallax - m.parallax, y = row.pmra - m.pmra, z = row.pmdec - m.pmdec;
  const double q = ((b * c - h * h) * x * x + (a * c - g * g) * y * y + (a * b - f * f) * z * z +
                    2 * x * y * (g * h - c * f) + 2 * x * z * (f * h - b * g) + 2 * y * z * (f * g - a * h)) /
                   det;
  const double var = .8 * .8 + model.dispersion * model.dispersion;
  const double chi = q + std::pow(21 - m.measured_radial, 2) / var;
  const double expected = -.5 * (4 * std::log(2 * pi) + std::log(det * var) + chi);
  const auto fit = Likelihood(Rows{row}, model).evaluate(p);
  s.check("full covariance determinant and adjugate", fit.log_likelihood - expected, 1e-12);
  s.check("conditional stellar radial shrinkage",
          fit.stars[0].radial - (m.true_radial + .24 * .24 / var * (21 - m.true_radial)), 2e-14);
  s.check("radial shrinkage variance", std::pow(fit.stars[0].radial_sd, 2) - .64 * .24 * .24 / var, 2e-15);
  auto independent = row;
  independent.error = {.4, .35, .58};
  s.require("correlations affect the likelihood",
            std::abs(Likelihood(Rows{independent}, model).objective(p) - expected) > .1);
  auto corrected = row;
  corrected.parallax -= row.known_offset;
  corrected.known_offset = 0;
  s.check("source-specific correction equivariance", Likelihood(Rows{corrected}, model).objective(p) - expected, 1e-12);
}

void prior_checks(Suite& s) {
  // Negative measurements are ordinary observations. Both latent parallaxes remain positive.
  const Star row{{1.3, -.5}, -.8, 0, 0, {1, 2, 2}};
  Model model{{{1, 2}, {2, 5}}};
  model.dispersion = 0;
  const auto e = Likelihood(Rows{row}, model).evaluate({});
  const double u = 2 * std::exp(-.5 * 1.8 * 1.8), v = 5 * std::exp(-.5 * 2.8 * 2.8);
  const double a = u / (u + v), b = v / (u + v);
  const auto& post = e.stars[0];
  s.check("discrete positive parallax mean", post.parallax - (a + 2 * b), 1e-14);
  s.check("distance moment integrates inverse parallax", post.distance - (1000 * a + 500 * b), 5e-13);
  s.check("distance dispersion", post.distance_sd - 500 * std::sqrt(a * b), 5e-13);
  s.require("distance is not inverted mean", post.distance > 1000 / post.parallax);
  s.check("properly normalized prior", e.log_likelihood - (std::log((u + v) / 7 / 4) - 1.5 * std::log(2 * pi)), 1e-14);
  model.grid = {{2, 20}, {1, 4}, {1, 4}};
  s.check("splitting and rescaling a prior atom", Likelihood(Rows{row}, model).objective({}) - e.objective, 2e-14);
  // Independent truncated normal moments, with both endpoints many SD from the posterior.
  const Star precise{{.4, .1}, 10.4, 0, 0, {.3, .1, .1}};
  model.grid = gaussian_grid(3, 17, 10, .7, 300);
  const auto grid = Likelihood(Rows{precise}, model).evaluate({}).stars[0];
  const double var = 1 / (1 / .09 + 1 / .49);
  s.check("Gaussian posterior mean by refinement", grid.parallax - var * (10 / .49 + 10.4 / .09), 1e-14);
  s.check("Gaussian posterior SD by refinement", grid.parallax_sd - std::sqrt(var), 1e-14);
  model.grid = gaussian_grid(3, 17, 10, .7, 8);
  s.require("coarse depth grid loses precision",
            std::abs(Likelihood(Rows{precise}, model).evaluate({}).stars[0].parallax_sd - grid.parallax_sd) > .05);
}

void perspective(Suite& s) {
  const Vector centre{60, -24, 10};
  Parameters p{32, 11, 7}, alias = p;
  const double h = .04;
  alias[expansion] = h;
  for (std::size_t i = 0; i < 3; ++i)
    alias[i] += h * centre[i];
  Rows stars;
  for (int j = 1; j <= 15; ++j) {
    const Direction d{.12 * j, -.2 + j * .02};
    const auto a = project(d, 10 + j, centre, p), b = project(d, 10 + j, centre, alias);
    stars.push_back({d, 10. + j, a.pmra, a.pmdec, {.1, .05, .06}});
    s.check("isotropic growth cancels in both tangent axes", std::hypot(a.pmra - b.pmra, a.pmdec - b.pmdec), 1e-13);
    s.check("radial velocity breaks alias", b.true_radial - a.true_radial - 1000 * h / (10 + j), 4e-14);
  }
  Model model{gaussian_grid(8, 28, 17, 4, 120)};
  model.centre_pc = centre;
  model.fit_expansion = true;
  const Likelihood L(stars, model);
  s.check("integrated angular likelihood shares exact degeneracy", L.objective(p) - L.objective(alias), 2e-13);
  rejects<std::domain_error>(s, "required spectroscopy for expansion", [&] { fit(L); });
}

void invalid(Suite& s) {
  const Star a{{.1, .1}, 2, 1, 2, {.2, .2, .2}};
  Model m{{{2, 1}}};
  rejects(s, "bad declination", [] { basis({0, pi}); });
  rejects(s, "nonpositive latent parallax", [] { project({}, 0, {}, {}); });
  rejects(s, "no prior support", [&] { Likelihood bad(Rows{a}, {}); });
  rejects(s, "negative weight", [&] { Likelihood bad(Rows{a}, Model{{{2, -1}}}); });
  rejects(s, "no rows", [&] { Likelihood bad({}, m); });
  rejects(s, "negative grid edge", [] { gaussian_grid(-1, 2, 1, 1, 5); });
  rejects(s, "zero resolution", [] { gaussian_grid(.5, 2, 1, 1, 0); });
  rejects(s, "zero standard deviation", [&] {
    auto r = a;
    r.error.pmra = 0;
    Likelihood bad(Rows{r}, m);
  });
  rejects(s, "angular covariance with indefinite triple", [&] {
    auto r = a;
    r.error = {1, 1, 1, .8, .8, -.8};
    Likelihood bad(Rows{r}, m);
  });
  rejects(s, "non-finite measurement", [&] {
    auto r = a;
    r.pmdec = bad;
    Likelihood invalid(Rows{r}, m);
  });
  rejects(s, "zero error does not encode absent spectroscopy", [&] {
    auto r = a;
    r.radial = Radial{12, 0};
    Likelihood bad(Rows{r}, m);
  });
  rejects(s, "invalid mixture probability", [&] {
    auto x = m;
    x.radial_outlier_probability = 1;
    Likelihood bad(Rows{a}, x);
  });
  rejects(s, "reversed mixture widths", [&] {
    auto x = m;
    x.broad_probability = .1;
    x.broad_dispersion = .3;
    Likelihood bad(Rows{a}, x);
  });
  rejects(s, "nonfinite calibration prior", [&] {
    auto x = m;
    x.spin_sd = bad;
    Likelihood invalid(Rows{a}, x);
  });
  rejects(s, "nonzero frozen parameter", [&] { Likelihood(Rows{a}, m).evaluate({0, 0, 0, .2}); });
  rejects<std::domain_error>(s, "single direction lacks velocity rank", [&] { fit(Likelihood(Rows{a}, m)); });
}
} // namespace

int main() {
  Suite s;
  geometry_checks(s);
  covariance(s);
  prior_checks(s);
  perspective(s);
  invalid(s);
  return s.done();
}
