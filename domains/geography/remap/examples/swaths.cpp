// Two Sentinel-5P orbits. Read verified, screened observations from swaths.py.
#include <geography/remap/mosaic.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace geography::swath;
  using geography::remap::covariance;
  std::size_t n;
  if (!(std::cin >> n) || n > 10000) return 2;
  std::vector<Polygon> pixels;
  Field a(n), b(n), value(n), variance(n);
  for (std::size_t i = 0; i < n; ++i) {
    int day;
    double sd;
    if (!(std::cin >> day >> value[i] >> sd) || (day != 1 && day != 2) || !(sd > 0)) return 2;
    variance[i] = sd * sd;
    (day == 1 ? a : b)[i] = 1;
    std::vector<Point> corners(4);
    for (auto& q : corners)
      if (!(std::cin >> q.longitude >> q.latitude)) return 2;
    pixels.emplace_back(std::move(corners));
  }
  Polygon region({{23.22, 37.48}, {24.22, 37.48}, {24.22, 38.48}, {23.22, 38.48}});
  Mosaic plan(region, pixels);
  auto x = combine(plan, value, a), y = combine(plan, value, b), both = combine(plan, value);
  auto pair = compare(plan, value, a, b);
  if (!pair.change) return 3;
  auto inverse_a = a, inverse_b = b;
  for (std::size_t i = 0; i < n; ++i) {
    inverse_a[i] /= variance[i];
    inverse_b[i] /= variance[i];
  }
  auto precision = compare(plan, value, inverse_a, inverse_b);
  std::cout << std::setprecision(17);
  auto print = [](const char* key, long double v) { std::cout << key << ' ' << v << '\n'; };
  const long double r = 6371.0088L;
  print("region_km2", r * r * plan.area());
  print("residual_km2", r * r * plan.residual());
  print("day1_km2", r * r * x.area);
  print("day2_km2", r * r * y.area);
  print("common_km2", r * r * pair.first.area);
  print("union_km2", r * r * both.area);
  print("summed_km2", r * r * both.sampled);
  print("day1", *x.mean);
  print("day2", *y.mean);
  print("common1", *pair.first.mean);
  print("common2", *pair.second.mean);
  print("difference", *pair.change);
  print("rms", *pair.rms);
  print("precision_difference", *precision.change);
  print("independent_sd", std::sqrt(covariance(pair.coefficients, pair.coefficients, variance)));
  for (auto& z : plan.zones()) {
    std::cout << "zone " << z.area;
    for (auto i : z.sources)
      std::cout << ' ' << i;
    std::cout << '\n';
  }
}
