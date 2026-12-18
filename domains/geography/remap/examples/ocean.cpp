// Read the checked tabulation of packed OISST values from ocean.py.
#include <geography/remap/reconstruction.hpp>
#include <geography/remap/uncertainty.hpp>

#include <iomanip>
#include <iostream>
#include <numeric>

namespace {
using namespace geography::remap;
Field edges(double start, double step, int last) {
  Field result;
  for (int i = 0; i <= last; ++i)
    result.push_back(start + step * i);
  return result;
}
void print(const char* key, double value) { std::cout << key << ' ' << value << '\n'; }
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cout << std::setprecision(17);
  const Grid native(edges(0, .25, 1440), edges(-90, .25, 720));
  const Grid coarse(edges(-179.9, 5, 72), edges(-90, 5, 36));
  const Plan p(native, coarse);
  Field x(native.size()), mask(x.size()), warm(x.size()), var(x.size());
  std::vector<Field> mode{Field(x.size())};
  long double sum = 0;
  int n = 0;
  for (std::size_t i = 0; i < x.size(); ++i) {
    int s, e;
    if (!(std::cin >> s >> e)) return 2;
    if (s == -999 && e == -999) continue;
    if (s < -300 || s > 4500 || e < 0 || e > 1000) return 2;
    x[i] = s / 100.;
    mask[i] = 1;
    warm[i] = s >= 2800;
    mode[0][i] = e / 100.;
    var[i] = mode[0][i] * mode[0][i];
    ++n;
    sum += x[i];
  }
  std::string excess;
  if (!n || std::cin >> excess) return 2;
  auto t = means(p, x, mask);
  auto linear = reconstruct(p, x, mask);
  auto fraction = means(p, warm, mask);
  print("pixels", n);
  print("plain_mean", double(sum / n));
  print("area_km2", t.observed_area / 1e6);
  print("mean_c", t.input / t.observed_area);
  print("mean_coarse", t.transferred / t.transferred_area);
  print("mean_linear", linear.transferred / linear.transferred_area);
  print("warm_km2", fraction.input / 1e6);
  double area = 0, area_linear = 0, missing = 0;
  for (std::size_t j = 0; j < coarse.size(); ++j) {
    const auto& y = t.cells[j];
    if (!y.mean()) {
      ++missing;
      continue;
    }
    if (*y.mean() >= 28) area += y.covered;
    if (*linear.cells[j].mean() >= 28) area_linear += y.covered;
  }
  print("warm_coarse", area / 1e6);
  print("warm_linear", area_linear / 1e6);
  print("empty_cells", missing);
  Plan pacific(native, Grid({-190, -170}, {-5, 5}));
  auto contrast = sensitivity(pacific, x, Field{1}, mask);
  print("pacific_mean", contrast.estimate);
  print("independent_sd", std::sqrt(covariance(contrast.value, contrast.value, var)));
  print("shared_sd", std::sqrt(covariance(contrast.value, contrast.value, Field(x.size()), mode)));
  for (std::size_t j = 0; j < coarse.size(); ++j) {
    const auto& y = t.cells[j];
    std::cout << "cell " << j << ' ' << y.area << ' ' << y.covered << ' ' << y.integral << ' ' << linear.cells[j].integral
              << ' ' << fraction.cells[j].integral << '\n';
  }
}
