#include <astronomy/interferometry/imaging.hpp>
#include <fstream>
#include <iomanip>

int main(int argc, char** argv) {
  using namespace astronomy::interferometry;
  if (argc != 2) return 2;
  std::ifstream data(std::string(argv[1]) + "/eht-m87/april11.csv");
  std::ofstream uv("m87.csv"), tri("triangle.csv");
  uv << std::setprecision(12) << "radius,jy,sigma\n";
  tri << std::setprecision(12) << "time,degrees,sigma\n";
  for (auto& [time, snap] : read_eht(data)) {
    for (auto& [key, d] : snap.baselines())
      uv << std::hypot(d.baseline.u, d.baseline.v) * 1e-9 << ',' << std::abs(d.visibility) << ',' << d.sigma << '\n';
    const auto good = [&](std::string i, std::string j) {
      if (!snap.has(i, j)) return false;
      auto d = snap.get(i, j);
      return std::abs(d.visibility) >= 7 * d.sigma;
    };
    if (good("AA", "AZ") && good("AZ", "LM") && good("AA", "LM")) {
      auto c = snap.triangle("AA", "AZ", "LM");
      tri << time << ',' << c.value * 180 / pi << ',' << c.sigma * 180 / pi << '\n';
    }
  }
  // Separate, synthetic, perfectly phase calibrated observation.
  Grid grid{61, 1e-5};
  const std::array<Component, 3> field{{{{-9e-5, 4e-5}, 1.}, {{12e-5, -5e-5}, .48}, {{-5e-5, -14e-5}, .22}}};
  std::vector<Datum> measurements;
  for (int j = 0; j < 6; ++j)
    for (int k = 0; k < 13; ++k) {
      double u = (j + 1) * 4500, angle = (.16 * k + .65 * j);
      UVW b{u * std::cos(angle), u * std::sin(angle), 0};
      measurements.push_back({b, predict(b, field), .01});
    }
  Synthesis im(grid, measurements);
  auto beam = im.beam(), dirty = im.dirty();
  auto fit = im.clean({.25, 1e-5, 500, true});
  if (!fit.converged) return 1;
  auto restored = im.restore(fit.components, 3.2 * grid.pitch);
  std::ofstream images("clean.csv");
  images << std::setprecision(12) << "psf,dirty,restored,residual\n";
  for (std::size_t i = 0; i < dirty.size(); ++i)
    images << beam[i] << ',' << dirty[i] << ',' << restored[i] << ',' << fit.residual[i] << '\n';
  return !(images && tri && uv);
}
