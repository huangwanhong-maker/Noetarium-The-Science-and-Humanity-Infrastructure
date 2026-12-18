// Computed examples for the observation and geometry gallery.
#include <klimax/fluctuations/exposure.hpp>
#include <klimax/fluctuations/inference.hpp>
#include "../../foundations/physis/geometry/tests/bending_common.hpp"
#include "../../domains/astronomy/transit_inference/tests/kepler.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string_view>

namespace {

std::ofstream table(const char* file, const char* header) {
  std::ofstream out(file);
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out << std::setprecision(17) << header << '\n';
  return out;
}

void fluctuation() {
  using namespace klimax::fluctuations;
  Matrix j(2);
  j.a = {.8, 1, -1.8, -1};
  auto model = [&](double d) {
    return Stationary(Dynamics(Graph(2, {{0, 1}}), j, Vector{.1, d}), {Matrix::identity(2), Matrix(2), {}});
  };
  std::vector<Exposure> windows;
  std::vector<Vector> offsets(2);
  for (double t : {0., 1., 3., 6., 10., 15.}) {
    windows.push_back({{1, 0, 0, 0}, t, t + .5, .02});
    windows.push_back({{0, 0, 1, 0}, t, t + .5, .02});
    offsets[0].insert(offsets[0].end(), {1., 0.});
    offsets[1].insert(offsets[1].end(), {0., 1.});
  }
  const auto reference = exposure_covariance(model(.5), windows);
  auto out = table("diffusion.csv", "d,mean,contrast,known,unknown");
  for (int i = 0; i <= 180; ++i) {
    double d = .5 + i * .5 / 180 * (1 - .002);
    auto law = model(d);
    auto m = spatial_moments(law, Vector{1, 0});
    auto cov = exposure_covariance(law, windows);
    auto k = Comparison(reference, cov).under_alternative();
    auto u = Comparison(reference, cov, offsets).under_alternative();
    out << d << ',' << m.mean_variance << ',' << m.dispersion << ',' << k.divergence << ',' << u.divergence << '\n';
  }
}

void bending() {
  auto result = table("refinement.csv", "n,uniform,alternating,dual");
  auto local = table("vertex.csv", "row,column,uniform,alternating,dual");
  for (std::size_t n : {6, 8, 10, 12, 16, 20, 24, 32, 40, 48, 56, 64}) {
    BendingSurface a(torus(n)), b(torus(n, true)), c(torus(n, true), DualArea::circumcentric);
    result << n << ',' << a.measures().willmore << ',' << b.measures().willmore << ',' << c.measures().willmore << '\n';
    if (n == 32)
      for (std::size_t i = 0; i < 2 * n * n; ++i)
        local << i / n << ',' << i % n << ',' << a.measures().twice_mean[i] << ',' << b.measures().twice_mean[i] << ','
              << c.measures().twice_mean[i] << '\n';
  }
}

void transit() {
  using namespace astronomy::transit_inference;
  std::size_t count;
  if (!(std::cin >> count) || count > 20000) throw std::runtime_error("expected Kepler rows");
  std::array<std::vector<Sample>, 2> samples;
  for (std::size_t i = 0; i < count; ++i) {
    Sample row;
    std::size_t q;
    if (!(std::cin >> q >> row.segment >> row.time >> row.width >> row.flux >> row.error) || q > 1)
      throw std::runtime_error("invalid Kepler sample");
    samples[q].push_back(row);
  }
  const Likelihood sc(samples[0], kepler::calibrate(samples[0]));
  const Likelihood lc(samples[1], kepler::calibrate(samples[1]));
  const std::array box{Bound{&Planet::epoch, 125.2236, 125.2436}, Bound{&Planet::period, 2.469, 2.472},
                       Bound{&Planet::ratio, .10, .16}, Bound{&Planet::impact, .70, .96}, Bound{&Planet::axis, 6., 10.}};
  Planet start{2.47061, 125.2336, .128, .84, 8., 0, 0, .66 * .66, .4 / 1.32, 0};
  auto model = fit(sc, start, box, {4});
  if (!model.converged || !model.covariance) throw std::runtime_error("Q0 fit unresolved");
  auto p = model.planet;
  Passage orbit(p, 16);
  auto curve = table("transit.csv", "minutes,instant,exposure");
  for (int i = -400; i <= 400; ++i) {
    auto t = p.epoch + i * .25 / 1440;
    curve << i * .25 << ',' << orbit.flux(t) << ',' << orbit.flux(t, samples[1].front().width) << '\n';
  }
  auto integrated = lc.assess(lc.signal(p, 16));
  std::vector<double> simple;
  for (auto& row : lc.samples())
    simple.push_back(orbit.flux(row.time));
  auto middle = lc.assess(simple);
  auto out = table("samples.csv", "minutes,corrected,mid_residual,avg_residual");
  for (std::size_t i = 0; i < lc.samples().size(); ++i) {
    auto row = lc.samples()[i];
    out << 1440 * std::remainder(row.time - p.epoch, p.period) << ',' << row.flux - integrated.trend[i] << ','
        << row.flux - middle.trend[i] - simple[i] << ',' << row.flux - integrated.trend[i] - integrated.transit[i] << '\n';
  }
  std::cout << "Q1 chi square " << middle.chi2 << " " << integrated.chi2 << " " << predictive(lc, model, 16).chi2 << "\n";
}
} // namespace
int main(int argc, char** argv) {
  if (argc == 2 && std::string_view(argv[1]) == "--kepler")
    transit();
  else if (argc == 1) {
    fluctuation();
    bending();
  } else
    return 2;
}
