// Input from lvk.py: aligned, detector-normalized cross-correlation
// spectra and per-bin uncertainties. Here only, zero sigma marks a veto.
#include <astronomy/stochastic_gw/limits.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <string>

namespace {
using namespace astronomy::stochastic_gw;

template <class T> T read() {
  T v;
  if (!(std::cin >> v)) throw std::invalid_argument("expected LVK input");
  return v;
}

void summary(const std::string& name, Data d) {
  for (double alpha : {0., 2. / 3., 3.}) {
    const Power shape{alpha};
    const auto s = filter(d, shape);
    std::cout << "stat " << name << " " << alpha << " " << s.amplitude() << " " << s.sigma() << " "
              << information_edge(d, shape, .99) << " " << information_edge(d, shape, .99 * .99) << "\n";
  }
}
void limits(const std::string& name, const std::vector<Hypothesis>& h) {
  for (auto type : {Prior::uniform, Prior::log_uniform}) {
    const auto v = credible(h, Range{1.e-13, 1.e-6, type});
    std::cout << "limit " << name << " " << (type == Prior::uniform ? "flat" : "log") << " " << v.upper << " "
              << v.log_bayes_factor << " " << v.panels << "\n";
  }
}
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cout << std::setprecision(17);
  const auto n = read<std::size_t>();
  std::array<Spectrum, 6> runs;
  Spectrum earlier, native, common;
  for (std::size_t i = 0; i < n; ++i) {
    const double hz = read<double>();
    std::array<Bin, 6> frame;
    for (auto& b : frame)
      b = Bin{hz, read<double>(), read<double>()};
    for (std::size_t j = 0; j < frame.size(); ++j) {
      const auto& b = frame[j];
      if (b.sigma == 0.) continue;
      b.validate();
      runs[j].push_back(b);
      if (j < 5) earlier.push_back(b);
      native.push_back(b);
      if (frame.back().sigma > 0.) common.push_back(b);
    }
  }
  for (std::size_t j = 0; j < runs.size(); ++j)
    summary("run" + std::to_string(j), runs[j]);
  summary("O1-O3", stack(std::move(earlier)).bins);
  summary("native", stack(std::move(native)).bins);
  const auto pooled = stack(std::move(common));
  const auto& d = pooled.bins;
  summary("shared", d);
  std::cout << "residual " << d.size() << " " << pooled.residual_dof << " " << pooled.residual_chi_square << "\n";

  // Sensitivity scenario: a single 8.1% gain shared across all runs.
  // The published value for O4a is used as a common illustrative scale.
  const auto model = [&](double alpha, double weight = 1.) {
    return Hypothesis{{{filter(d, Power{alpha}), .081}}, weight};
  };
  limits("0", {model(0.)});
  limits("2/3", {model(2. / 3.)});
  limits("3", {model(3.)});
  const auto rule = calx::quadrature::gauss_legendre(64);
  std::vector<Hypothesis> grid;
  for (std::size_t j = 0; j < rule.x.size(); ++j) {
    const auto x = rule.x[j];
    grid.push_back(model(7 * x, rule.w[j] * std::exp(-2 * x * x)));
  }
  limits("mixture", grid);
  const auto count = read<std::size_t>();
  for (std::size_t j = 0; j < count; ++j) {
    const auto alpha = read<double>();
    const auto r = credible(std::array{model(alpha)}, Range{1.e-13, 1.e-6, Prior::log_uniform});
    std::cout << "slope " << alpha << " " << r.upper << "\n";
  }

  const Sensitivity pi(d);
  for (double f : {20., 25., 35., 50., 100., 200., 500., 1000.}) {
    const auto t = pi.envelope(f, -20., 20.);
    std::cout << "sensitivity " << f << " " << t.omega << " " << t.slope << "\n";
  }
  std::array<Values, 2> shapes;
  for (auto b : d) {
    shapes[0].push_back(1.);
    shapes[1].push_back(Power{2. / 3.}(b.hz));
  }
  const auto mix = separate(d, shapes);
  std::cout << "joint " << mix.amplitude[0] << " " << mix.amplitude[1] << " " << std::sqrt(mix.covariance(0, 0)) << " "
            << std::sqrt(mix.covariance(1, 1)) << " " << mix.template_correlation(0, 1) << " " << mix.residual_chi_square
            << "\n";
}
