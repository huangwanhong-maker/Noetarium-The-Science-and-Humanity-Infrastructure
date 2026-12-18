#include "examples.hpp"
#include <klimax/fluctuations/inference.hpp>

namespace {
using namespace examples;
void known(Suite& s) {
  auto i = Matrix::identity(2);
  auto b = pair(.25, 0., 0., 4.);
  Comparison c(i, b);
  const auto f = c.under_reference(), g = c.under_alternative();
  s.check("geometric mean equal to one", g.divergence - 1.125, 1e-14);
  s.check("symmetry in this example", f.divergence - g.divergence, 1e-14);
  s.check("variance of the log ratio", f.variance - .5 * (9 + .75 * .75), 1.e-14);
  s.check("least favorable alternative amplitude", f.other_scale - 2.125, 1e-14);
  s.check("unexplained shape", f.minimum - std::log(2.125), 1e-14);
  s.check("smaller relative variance", c.contrasts()[0].ratio - .25, 1.e-14);
  s.check("larger relative variance", c.contrasts()[1].ratio - 4, 1.e-14);
  auto obs = c.evaluate(Vector{1, 4});
  s.check("energy in reference", obs.reference_sum - 17, 1.e-14);
  s.check("energy in alternative", obs.alternative_sum - 8, 1.e-14);
  s.check("likelihood ratio", obs.log_ratio - 4.5, 1.e-14);
  auto fit = c.profile(Vector{1, 4});
  s.check("reference MLE", fit.reference_scale - 8.5, 1.e-14);
  s.check("alternative MLE", fit.alternative_scale - 4., 1.e-14);
  s.check("scale profiled ratio", fit.log_ratio - std::log(17. / 8), 1.e-14);
  Comparison scalar_law(scalar(.5), scalar(2.));
  s.check("unequal law on one dimension", scalar_law.under_alternative().divergence - .5 * (3 - std::log(4.)), 1.e-14);
  s.check("one reading cannot identify scale and shape", scalar_law.profile(Vector{2}).log_ratio, 1.e-14);
  s.check("swapping the laws inverts the ratio", obs.log_ratio + Comparison(b, i).evaluate(Vector{1, 4}).log_ratio, 1e-14);
  const auto fine = Comparison(i, (1. + 1.e-9) * i).under_alternative();
  s.check("divergence at tiny relative changes", fine.divergence - 5.e-19, 1.e-24);
}

void nuisance(Suite& s) {
  auto a = pair(1, .4, .4, 1.5);
  auto b = pair(1, .7, .7, 2);
  Vector data{5, 7};
  Comparison c(a, b, {{1, 1}});
  s.require("one contrast", c.contrasts().size() == 1);
  s.check("analytic difference variance ratio", c.contrasts()[0].ratio - 1.6 / 1.7, 1.e-14);
  s.check("rescaling the mean column",
          c.evaluate(data).log_ratio - Comparison(a, b, {{-1.e-203, -1.e-203}}).evaluate(data).log_ratio, 1.e-14);
  s.check("shifting the mean", c.evaluate(data).log_ratio - c.evaluate(Vector{-20, -18}).log_ratio, 1.e-14);
  s.check("shape eliminated", c.under_reference().minimum, 1.e-28);
  s.require("removing a contrast cannot add KL",
            Comparison(a, b).under_reference().divergence >= c.under_reference().divergence);
  auto singular = pair(1, -1, -1, 1);
  s.check("known linear identity removed", Comparison(singular, 2. * singular, {{1, 1}}).contrasts()[0].ratio - 2.,
          1.e-14);
  auto i = Matrix::identity(2);
  s.check("change confined to unmeasured mean", Comparison(i, pair(2, 1, 1, 2), {{1, 1}}).under_alternative().divergence,
          1.e-28);
  s.check("no distinction at arbitrary amplitude", Comparison(a, 5. * a).under_reference().minimum, 1.e-28);
  s.check("profile ratio invariant to powers",
          Comparison(1.e-15 * a, 1.e-14 * b).profile(data).log_ratio - Comparison(a, b).profile(data).log_ratio, 1.e-13);
}

void invalid(Suite& s) {
  auto i = Matrix::identity(3);
  rejected(s, "saturated", [&] { Comparison(i, i, {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}); });
  rejected(s, "dependent templates", [&] { Comparison(i, i, {{1, 0, 2}, {2, 0, 4}}); });
  rejected(s, "null template", [&] { Comparison(i, i, {{0, 0, 0}}); });
  rejected(s, "truncated template", [&] { Comparison(i, i, {{1, 2}}); });
  rejected(s, "invalid covariance", [&] { Comparison(i, -1. * i); });
  rejected(s, "singular reference", [&] { Comparison(Matrix(3), i); });
  rejected(s, "singular alternative", [&] { Comparison(i, Matrix(3)); });
  rejected(s, "singular projected block", [&] { Comparison(pair(1, 1, 1, 1), Matrix::identity(2), {{1, 1}}); });
  rejected(s, "inconsistent size", [&] { Comparison(i, scalar(1.)); });
  rejected(s, "no observations", [&] { Comparison(Matrix{}, Matrix{}); });
  rejected(s, "nonfinite input", [&] { Comparison(i, i).evaluate(Vector{0, NAN, 1}); });
  rejected(s, "wrong length", [&] { Comparison(i, i).evaluate(Vector{0}); });
  rejected(s, "zero scale", [&] { Comparison(i, i).profile(Vector(3)); });
  rejected(s, "zero after projection", [&] { Comparison(i, i, {{1, 1, 1}}).profile(Vector(3, 7.)); });
}

Matrix kernel(double rate, const std::vector<Exposure>& exposures) {
  Dynamics d(Graph(2, {{0, 1}}), pair(.8, 1, -1.8, -1), Vector{.1, rate});
  Stationary law(d, {Matrix::identity(2), Matrix(2), {}});
  return exposure_covariance(law, exposures);
}

void sensors(Suite& s) {
  std::vector<Exposure> means, pairs;
  std::vector<Vector> offsets(2);
  for (double t : {0., 1., 3., 6., 10., 15.}) {
    means.push_back({{.5, 0, .5, 0}, t, t + .5, .01});
    pairs.push_back({{1, 0, 0, 0}, t, t + .5, .02});
    pairs.push_back({{0, 0, 1, 0}, t, t + .5, .02});
    for (std::size_t j = 0; j < 2; ++j)
      for (std::size_t k = 0; k < 2; ++k)
        offsets[j].push_back(j == k);
  }
  const auto a = kernel(.5, pairs), b = kernel(.95, pairs);
  Comparison blind(kernel(.5, means), kernel(.95, means)), full(a, b), unknown(a, b, offsets);
  s.check("spatial mean loses the entire signal", blind.under_alternative().divergence, 1.e-20);
  const auto x = unknown.under_alternative();
  s.require("two sensors recover some information despite offsets", x.divergence > .01);
  s.require("unmeasured offsets cost information", full.under_alternative().divergence > x.divergence);
  s.require("shape remains after scaling", x.minimum > 0 && x.minimum < x.divergence);
  for (const auto& u : unknown.contrasts()) {
    for (const auto& m : offsets)
      s.check("template annihilated", std::inner_product(m.begin(), m.end(), u.weights.begin(), 0.), 1e-12);
    for (const auto& v : unknown.contrasts()) {
      auto av = calx::linalg::multiply(a, v.weights), bv = calx::linalg::multiply(b, v.weights);
      s.check("reference white", std::inner_product(u.weights.begin(), u.weights.end(), av.begin(), 0.) - (&u == &v),
              1.e-11);
      s.check("alternative diagonal",
              std::inner_product(u.weights.begin(), u.weights.end(), bv.begin(), 0.) - (&u == &v ? u.ratio : 0.), 1.e-11);
    }
  }
}

void oracle() {
  auto a = exposure_covariance(field(), schedule());
  const auto n = a.n;
  auto b = .6 * a + .4 * Matrix::identity(n);
  Vector record(n), time(n);
  for (std::size_t i = 0; i < n; ++i) {
    record[i] = std::sin(.7 * i) + .1 * i;
    time[i] = schedule()[i].start;
    for (std::size_t j = 0; j < n; ++j)
      b(i, j) += .2 * std::cos(.6 * (i + 2.)) * std::cos(.6 * (j + 2.));
  }
  Comparison test(a, b, {Vector(n, 1), time});
  std::cout << std::setprecision(17);
  for (auto& h : test.contrasts()) {
    std::cout << "ratio " << h.ratio << "\n";
    std::cout << "vector";
    for (double x : h.weights)
      std::cout << " " << x;
    std::cout << "\n";
  }
  for (auto s : {test.under_reference(), test.under_alternative()})
    std::cout << "kl " << s.divergence << " " << s.variance << " " << s.other_scale << " " << s.minimum << "\n";
  auto d = test.evaluate(record);
  auto p = test.profile(record);
  std::cout << "fit " << d.reference_sum << " " << d.alternative_sum << " " << d.log_ratio << " " << p.reference_scale
            << " " << p.alternative_scale << " " << p.log_ratio << "\n";
}
} // namespace

int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--reference") {
    oracle();
    return 0;
  }
  calx::verification::Suite s;
  known(s);
  nuisance(s);
  invalid(s);
  sensors(s);
  return s.done();
}
