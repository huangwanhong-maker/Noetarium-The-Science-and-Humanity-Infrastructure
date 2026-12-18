// Synthetic demonstration by default. examples/gaia.py supplies a pinned DR3 selection on stdin.
#include <astronomy/moving_groups/fit.hpp>

#include <charconv>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace astronomy::moving_groups;
constexpr double deg = std::numbers::pi / 180;
constexpr Direction centre{56.75 * deg, 24.12 * deg};

void synthetic() {
  const Vector origin{50, 0, 0};
  const Parameters velocity{25, 3, -4};
  const Parameters expanding{26, 3, -4, .02};
  const auto target = Direction{.1, .1};
  for (const auto& p : {velocity, expanding}) {
    const auto sky = project(target, 20, origin, p);
    std::cout << "pmra " << sky.pmra << "  pmdec " << sky.pmdec << "  radial " << sky.true_radial << '\n';
  }
  std::vector<Star> stars;
  for (int i = -6; i <= 6; ++i) {
    Direction d{i * .02, i * i * .003};
    const auto sky = project(d, 20, origin, expanding);
    stars.push_back({d, 20, sky.pmra, sky.pmdec, {.1, .1, .1}, Radial{sky.true_radial, .3}});
  }
  Model model{{{20, 1}}};
  model.fit_expansion = true;
  model.centre_pc = origin;
  auto result = fit(Likelihood(stars, model));
  if (!result.converged()) throw std::runtime_error("synthetic example did not converge");
  std::cout << "recovered centre vx " << result.value[vx] << "  expansion " << result.value[expansion] << '\n';
}

void archive(std::string_view mode, std::size_t cells) {
  if (mode != "sky" && mode != "fixed" && mode != "depth" && mode != "dispersion" && mode != "joint" &&
      mode != "expansion")
    throw std::invalid_argument("expected sky, fixed, depth, dispersion, joint or expansion");
  if (!cells || cells > 10000) throw std::invalid_argument("invalid grid for this example");
  Model model{gaussian_grid(5.9, 8.9, 7.4, mode == "depth" ? .6 : .3, cells)};
  model.dispersion = mode == "dispersion" ? .8 : .55;
  model.broad_probability = .05;
  model.broad_dispersion = 8;
  const auto r = basis(centre).sight;
  for (std::size_t j = 0; j < 3; ++j)
    model.centre_pc[j] = r[j] * (1000 / 7.4);
  const bool spectroscopy = mode == "joint" || mode == "expansion";
  model.fit_expansion = mode == "expansion";
  if (mode != "fixed") {
    model.parallax_offset_sd = .02;
    model.spin_sd = .02;
  }
  if (spectroscopy) {
    model.radial_offset_sd = .2;
    model.radial_outlier_probability = .10;
    model.radial_outlier_sd = 30;
  }
  std::vector<Star> stars;
  std::vector<std::uint64_t> ids;
  while (std::cin >> std::ws && !std::cin.eof()) {
    std::uint64_t id;
    double ra, dec, v, sd;
    Star s{};
    auto& e = s.error;
    if (!(std::cin >> id >> ra >> dec >> s.parallax >> s.pmra >> s.pmdec >> e.parallax >> e.pmra >> e.pmdec >>
          e.parallax_pmra_corr >> e.parallax_pmdec_corr >> e.pmra_pmdec_corr >> v >> sd) ||
        sd < 0 || !std::isfinite(sd) || !std::isfinite(v) || (!ids.empty() && id <= ids.back()))
      throw std::invalid_argument("bad measurement row or identifier order");
    s.direction = {ra * deg, dec * deg};
    // A zero error denotes absent spectroscopy in this text protocol only.
    if (spectroscopy && sd > 0) s.radial = Radial{v, sd};
    ids.push_back(id);
    stars.push_back(s);
  }
  const auto result = fit(Likelihood(stars, model));
  if (!result.converged()) throw std::runtime_error("no converged fit, decrement " + std::to_string(result.decrement));
  std::cout << "fit " << result.evaluation.log_likelihood << ' ' << result.evaluation.objective << ' ' << result.decrement
            << ' ' << result.iterations << ' ' << result.em_steps << '\n';
  std::cout << "parameters";
  for (double v : result.value)
    std::cout << ' ' << v;
  std::cout << "\ncovariance";
  for (const auto& row : result.covariance.value())
    for (double v : row)
      std::cout << ' ' << v;
  std::cout << '\n';
  for (std::size_t i = 0; i < ids.size(); ++i) {
    const auto& m = result.evaluation.stars[i];
    const auto block = member_covariance(result, i, i);
    std::cout << "star " << ids[i] << ' ' << m.parallax << ' ' << m.parallax_sd << ' ' << m.distance << ' '
              << m.distance_sd << ' ' << m.broad_probability << ' ' << m.radial_outlier_probability << ' ' << m.radial
              << ' ' << m.radial_sd << ' ' << m.parallax_distance << ' ' << m.parallax_radial << ' ' << m.distance_radial;
    for (std::size_t a = 0; a < 3; ++a)
      for (std::size_t b = a; b < 3; ++b)
        std::cout << ' ' << block[a][b];
    std::cout << '\n';
  }
}
} // namespace

int main(int argc, char** argv) try {
  std::cout << std::setprecision(17);
  if (argc == 1) {
    synthetic();
    return 0;
  }
  if (argc != 3) return 2;
  std::string_view raw = argv[2];
  std::size_t n;
  auto [end, error] = std::from_chars(raw.data(), raw.data() + raw.size(), n);
  if (error != std::errc{} || end != raw.data() + raw.size()) return 2;
  archive(argv[1], n);
  return 0;
} catch (const std::exception& error) {
  std::cerr << error.what() << '\n';
  return 1;
}
