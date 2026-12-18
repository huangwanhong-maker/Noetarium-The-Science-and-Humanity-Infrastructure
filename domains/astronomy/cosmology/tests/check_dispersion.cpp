#include <astronomy/cosmology/dispersion.hpp>
#include <astronomy/cosmology/burst_population.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>

namespace {
using namespace astronomy::cosmology;
using namespace astronomy::cosmology::frb;
using calx::linalg::Matrix;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::logic_error&) {
    return true;
  }
  return false;
}

void integrals(Suite& s) {
  using namespace physis::gravitation;
  const Universe dust(hubble_rate(70), {matter(1.)});
  const auto constant = [](double) { return .22; };
  const auto obs = column(dust, 0, 3, constant);
  const double factor = .22 * dust.hubble_distance() / megaparsec;
  s.check("matter dominated DM", obs.dispersion / factor - 2, 2e-14);
  s.check("matter dominated optical depth", obs.optical_depth / (factor * thomson_cross_section * megaparsec) - 14. / 3,
          2e-14);
  s.check("empty path", column(dust, .4, .4, constant).dispersion, 0);
  const Universe flat(hubble_rate(68), {matter(.31), {.69, -1, 0}});
  const auto reference = column(flat, .125, 2.8, [](double z) { return .195 * (1 - .1 * z); });
  s.check("independent evolving-density DM", reference.dispersion - 2071.4739738833614, 2e-9);
  s.check("independent evolving-density optical depth", reference.optical_depth - .00995973040406676, 1e-14);
  s.require("reject reversed interval", rejects([&] { column(flat, 1, 0, constant); }));
  s.require("reject negative density", rejects([&] { column(flat, 0, 1, [](double) { return -1.; }); }));
}

void shells(Suite& s) {
  Recombination h(planck_2018());
  for (double z : {.1, 1., 4., 8., 12.}) {
    const auto result = column(h, 0, z);
    s.check("conformal opacity agreement", result.optical_depth - h.optical_depth(z), 1e-10);
    s.require("column-weighted redshift bounded",
              result.optical_depth > result.dispersion * thomson_cross_section * megaparsec &&
                  result.optical_depth < (1 + z) * result.dispersion * thomson_cross_section * megaparsec);
  }
  const std::array edges{.45, 1.1, 2.};
  const std::array truth{.64, .88, .78, 105.};
  std::vector<Sightline> data;
  for (const double z : {.04, .1, .4, .45, .71, 1.1, 1.4, 1.82, 2.}) {
    const double foreground = 26 + 17 * z, host = truth.back() / (1 + z);
    const auto dm = [&](double x) { return column(h, 0, std::min(x, z)).dispersion; };
    const double cosmic = truth[2] * dm(2.) + (truth[1] - truth[2]) * dm(1.1) + (truth[0] - truth[1]) * dm(.45);
    data.push_back({z, foreground + host + cosmic, foreground});
  }
  Matrix noise(data.size());
  for (std::size_t i = 0; i < data.size(); ++i)
    for (std::size_t j = 0; j < data.size(); ++j)
      noise(i, j) = 30 + (i == j ? 200 * (1 + i) : 0);
  const Tomography survey(h, edges, data);
  const auto fit = survey.fit(noise);
  s.require("residual degrees of freedom", fit.residual_dof == 5);
  s.check("GLS shell recovery", fit.chi_squared, 2e-16);
  for (std::size_t i = 0; i < truth.size(); ++i) {
    s.check("fraction or rest host", fit.coefficients[i] - truth[i], 1e-8);
  }
  // Verify the GLS covariance by pushing each unit perturbation through the estimator.
  Matrix jac(data.size());
  for (std::size_t j = 0; j < data.size(); ++j) {
    auto displaced = data;
    displaced[j].measured += 1;
    const auto q = Tomography(h, edges, displaced).fit(noise);
    for (std::size_t i = 0; i < truth.size(); ++i)
      jac(i, j) = q.coefficients[i] - fit.coefficients[i];
  }
  for (std::size_t i = 0; i < truth.size(); ++i)
    for (std::size_t j = 0; j < truth.size(); ++j) {
      double v = 0;
      for (std::size_t k = 0; k < data.size(); ++k)
        for (std::size_t l = 0; l < data.size(); ++l)
          v += jac(i, k) * noise(k, l) * jac(j, l);
      s.check("GLS covariance pushforward",
              (v - fit.covariance(i, j)) / std::sqrt(fit.covariance(i, i) * fit.covariance(j, j)), 2e-10);
    }
  const auto predicted = survey.predict(truth);
  for (std::size_t i = 0; i < data.size(); ++i)
    s.check("foreground convention", predicted[i] + data[i].foreground - data[i].measured, 1e-8);
  s.require("uncovered observations", rejects([&] { Tomography(h, std::array{.5, 1.}, data); }));
  s.require("disordered shells", rejects([&] { Tomography(h, std::array{.5, .5, 3.}, data); }));
  s.require("mismatched covariance", rejects([&] { survey.fit(Matrix(0)); }));
  s.require("invalid fraction", rejects([&] { column(h, 0, 1, 1.1); }));
  for (auto& row : data)
    row.redshift = .9;
  s.require("singular shell geometry", rejects([&] { Tomography(h, edges, data).fit(noise); }));
}

void scatter(Suite& s) {
  const auto reference = [&](BurstPopulation m, double dm, Selection cuts, double logp, double mean, double sigma,
                             double completeness) {
    const auto partition = m.partition(dm);
    s.check("direct convolution density", partition.log_density - logp, 2e-11);
    s.check("conditional cosmic column", partition.cosmic_mean - mean, 2e-8);
    s.check("conditional cosmic deviation", partition.cosmic_sigma - sigma, 2e-8);
    s.check("integrated selection", m.probability(cuts) - completeness, 2e-12);
    s.check("fixed-redshift likelihood", m.log_likelihood(dm, cuts) - logp + std::log(completeness), 2e-11);
    s.check("full support", m.probability({}) - 1, 4e-15);
    s.require("outside search", m.log_likelihood(1., cuts) == -std::numeric_limits<double>::infinity());
  };
  reference({.65, 640, .24, 130, .85}, 810, {550, 980}, -6.309335470835267, 695.4068264097175, 79.28792157254685,
            .7645980116035276);
  reference({.2, 180, .6, 260, .05}, 410, {380, 525}, -5.75525367876953, 192.03270470692124, 10.910180835944608,
            .3314212451636682);
  reference({1., 920, .08, 400, 1.3}, 1650, {1400, 2210}, -8.247318588073819, 933.8192686886866, 75.92860317797688,
            .178828105226016);
  reference({.2, 200, .02, 100, .2}, 2000, {2000, 2100}, -124.80795237205083, 200.6956777889159,
            4.021836870183642, 1.438685140141041e-53);
  const BurstPopulation m(.65, 640, .24, 130, .85);
  const Selection cuts{200, 1600};
  const auto prob =
      calx::quadrature::integrate([&](double dm) { return std::exp(m.log_likelihood(dm, cuts)); }, 200, 1600);
  s.check("normalized conditional density", prob.value - 1, 2e-10);
  const BurstPopulation same(1., 100 * std::exp(.125), .5, 200, .5);
  for (double dm : {1., 50., 200., 1200.})
    s.check("exchange symmetry", same.partition(dm).cosmic_mean / dm - .5, 1e-12);
  s.require("unresolved tail rejected", rejects([&] { m.partition(1e100); }));
  s.require("zero width", rejects([] { BurstPopulation(.1, 10, 0, 10, .5); }));
  s.require("bad selection", rejects([&] { m.probability({3, 3}); }));
  s.require("zero column", rejects([&] { m.partition(0); }));
}
} // namespace
int main() {
  Suite s;
  integrals(s);
  shells(s);
  scatter(s);
  return s.done();
}
