#include "examples.hpp"
#include <klimax/fluctuations/indicators.hpp>

namespace {
using namespace examples;

void forms(Suite& s) {
  const auto d = dispersion_form(Vector{1, 3, 0});
  s.check("weights normalized", quadratic(d, Vector{1, 5, -900}) - 3., 1.e-15);
  s.check("common offset removed", quadratic(d, Vector{.5, 4.5, 1}) - 3., 1.e-15);
  s.check("scale before normalization", calx::linalg::norm1(d - dispersion_form(Vector{5.e307, 1.5e308, 0})), 1.e-15);
  Graph complete(3, {{0, 1}, {1, 2}, {0, 2}});
  auto k = band_form(complete, 1, 3);
  s.check("two repeated eigenvalues span centered snapshots", calx::linalg::norm1(k - dispersion_form(Vector{1, 1, 1})),
          1e-15);
  s.check("mean squared", quadratic(band_form(complete, 0, 1), Vector{1, 3, -1}) - 1, 1e-14);
  s.check("full band energy", quadratic(band_form(complete, 0, 3), Vector{1, 3, -1}) - 11. / 3, 1e-14);
  Graph isolated(3, {});
  s.check("edgeless spectrum has one band",
          calx::linalg::norm1(band_form(isolated, 0, 3) - (1. / 3) * Matrix::identity(3)), 1e-15);
  const Vector record = {1, 3, 4, 2, -3, 5};
  auto two = dispersion_form(Vector{1, 1});
  s.check("pair energy per snapshot", quadratic(panel_form(two, 3), record) - 6., 1e-14);
  s.check("average lagged pairs", quadratic(panel_form(two, 3, 1), record) + 2.5, 1e-14);
  s.check("final lag has one pair", quadratic(panel_form(two, 3, 2), record) - 4., 1e-14);
  s.check("single site has no dispersion", quadratic(dispersion_form(Vector{3}), Vector{-1}), 0.);
}

void exact(Suite& s) {
  auto i = Matrix::identity(3);
  const std::array forms{i, -2. * i, dispersion_form(Vector{1, 1, 1})};
  auto v = indicators(forms, Vector{1, 2, -2}, .75 * i, .25 * i);
  auto r = v.terms[0];
  s.check("noncentrality", r.background - 9., 1.e-14);
  s.check("fluctuation contribution", r.process - 2.25, 1.e-14);
  s.check("error contribution", r.error - .75, 1.e-14);
  s.check("expected noncentral chi-square", r.expectation - 12., 1.e-14);
  s.check("noncentral chi-square variance", v.covariance(0, 0) - 42., 1.e-13);
  s.check("negative covariance from a negative form", v.covariance(1, 0) + 84., 1.e-13);
  s.check("third cumulant", r.third - 8 * (3 + 3 * 9), 1.e-13);
  s.check("fourth cumulant", r.fourth - 48 * (3 + 4 * 9), 1.e-13);
  s.check("odd powers keep the sign", v.terms[1].third + 8 * r.third, 1.e-12);
  s.check("even powers remove the sign", v.terms[1].fourth - 16 * r.fourth, 1.e-12);

  auto d = dispersion_form(Vector{1, 1});
  auto common = pair(1, 1, 1, 1);
  auto x = indicators(std::array{d}, Vector{3, -1}, common, .2 * common);
  s.check("common noise leaves site differences constant", x.terms[0].expectation - 4., 1.e-14);
  // A null eigenvalue of the covariance may be positive at order epsilon.
  // The linear term in the noncentral variance is first order in that error.
  s.check("zero variance for this singular law", x.covariance(0, 0), 64 * std::numeric_limits<double>::epsilon());
  auto small = indicators(std::array{d}, Vector{3, -1}, common, 1.e-9 * Matrix::identity(2));
  s.check("small independent variance preserved", small.covariance(0, 0) - 8.e-9, 1.e-14);
  x = indicators(std::array{d}, Vector{3, -1}, Matrix(2), Matrix(2));
  s.check("deterministic", x.covariance(0, 0), 0);
  auto e = indicators(std::array{d}, Vector{0, 0}, Matrix(2), Matrix::identity(2));
  s.check("noise correction for a population variance", e.terms[0].error - .5, 1.e-14);
  s.check("subtracting known bias leaves sampling variance", e.covariance(0, 0) - .5, 1.e-14);

  auto a = scalar(1.);
  std::array aq{panel_form(a, 3), panel_form(a, 3, 1)};
  Matrix t(3);
  t.a = {1, .5, .25, .5, 1, .5, .25, .5, 1};
  auto temporal = indicators(aq, Vector(3), t, Matrix(3));
  s.check("lagged indicator", temporal.terms[1].process - .5, 1.e-14);
  s.check("time correlation raises variance of the average", temporal.covariance(0, 0) - 2 * (3 + 1 + .125) / 9, 1.e-14);
  s.check("cross variance of lag and square", temporal.covariance(1, 0) - .75, 1.e-14);
}

void invalid(Suite& s) {
  const auto i = Matrix::identity(2);
  const Graph tri(3, {{0, 1}, {1, 2}, {0, 2}});
  rejected(s, "no weights", [] { dispersion_form(Vector{}); });
  rejected(s, "zero weights", [] { dispersion_form(Vector(2)); });
  rejected(s, "negative weight", [] { dispersion_form(Vector{1, -1}); });
  rejected(s, "infinite weight", [] { dispersion_form(Vector{INFINITY}); });
  rejected(s, "cut through repeated eigenvalues", [&] { band_form(tri, 1, 2); });
  rejected(s, "begin inside repeated eigenvalues", [&] { band_form(tri, 2, 3); });
  rejected(s, "invalid interval", [&] { band_form(tri, 2, 2); });
  rejected(s, "no sites in band", [&] { band_form(tri, 0, 4); });
  rejected(s, "no observation pairs", [&] { panel_form(i, 2, 2); });
  rejected(s, "overflow", [&] { panel_form(i, std::numeric_limits<std::size_t>::max()); });
  rejected(s, "dimension mismatch", [&] { quadratic(i, Vector{1}); });
  rejected(s, "nonsymmetric", [&] { quadratic(pair(0, 1, 0, 0), Vector(2)); });
  rejected(s, "nonfinite indicator", [&] { quadratic(scalar(NAN), Vector(1)); });
  rejected(s, "malformed data", [&] { quadratic(i, Vector{INFINITY, 0}); });
  rejected(s, "nonfinite result", [&] { quadratic(i, Vector{1.e300, 0}); });
  rejected(s, "no forms", [&] { indicators({}, Vector(2), i, i); });
  rejected(s, "malformed form", [&] { indicators(std::array{scalar(1)}, Vector(2), i, i); });
  rejected(s, "error alone must be PSD", [&] { indicators(std::array{i}, Vector(2), i, -1. * i); });
  rejected(s, "process alone must be PSD", [&] { indicators(std::array{i}, Vector(2), -1. * i, i); });
}

void oracle() {
  // Deliberately singular signal, signed lag forms, correlated errors.
  const Vector x{1, .1, -.5, .7, .4, -.2}, y{.4, .2, -.3, .1, .8, -.5}, z{1, 0, 0, .2, .3, 1};
  Matrix p(6), e(6);
  for (std::size_t i = 0; i < 6; ++i)
    for (std::size_t j = 0; j < 6; ++j) {
      p(i, j) = x[i] * x[j] + y[i] * y[j];
      e(i, j) = z[i] * z[j];
    }
  const auto a = dispersion_form(Vector{.6, .4});
  auto b = Matrix::identity(2);
  const auto r = indicators(std::array{panel_form(a, 3), panel_form(a, 3, 1), panel_form(b, 3, 2), panel_form(b, 3)},
                            Vector{1, -.3, .2, .6, .8, .1}, p, e);
  std::cout << std::setprecision(17);
  for (auto& c : r.terms)
    std::cout << c.background << " " << c.process << " " << c.error << " " << c.expectation << " " << c.third << " "
              << c.fourth << "\n";
  for (double c : r.covariance.a)
    std::cout << c << "\n";
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--reference") {
    oracle();
    return 0;
  }
  calx::verification::Suite s;
  forms(s);
  exact(s);
  invalid(s);
  return s.done();
}
