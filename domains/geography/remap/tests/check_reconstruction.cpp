#include <geography/remap/reconstruction.hpp>
#include <calx/verification/check.hpp>

namespace {
using namespace geography::remap;
using calx::verification::Suite;
constexpr double pi = std::numbers::pi;

Field linear(const Grid& g, const Metric& metric) {
  Field data;
  for (std::size_t r = 0; r < g.rows(); ++r)
    for (std::size_t c = 0; c < g.columns(); ++c) {
      auto x = (g.longitude()[c] + g.longitude()[c + 1]) / 2;
      auto y = (metric.ordinate(g.latitude()[r]) + metric.ordinate(g.latitude()[r + 1])) / 2;
      data.push_back(double(5 + .04 * x - 3 * y));
    }
  return data;
}
void affine(Suite& s, const Ellipsoid& e) {
  Grid src({112, 145, 150, 179, 206}, {-90, -29, 16, 56, 90});
  Grid dst({112, 117, 142, 146, 161, 188, 206}, {-90, -61, -10, 2, 12, 69, 82, 90});
  Plan p(src, dst, e);
  Field x = linear(src, p.metric()), y = linear(dst, p.metric());
  auto flat = means(p, x), z = reconstruct(p, x, {}, Limiter::none), bounded = reconstruct(p, x);
  double high = 0, low = 0;
  for (std::size_t i = 0; i < y.size(); ++i) {
    high = std::max(high, std::abs(*z.cells[i].mean() - y[i]));
    low = std::max(low, std::abs(*flat.cells[i].mean() - y[i]));
  }
  s.check("affine exact in equal-area coordinates", high, 8e-15);
  s.require("constant reconstruction loses gradients", low > .1);
  s.check("unlimited conservation", z.transferred / z.input - 1, 1e-15);
  s.check("limited conservation", bounded.transferred / bounded.input - 1, 1e-15);
  auto identity = reconstruct(Plan(src, src, e), x);
  for (std::size_t i = 0; i < x.size(); ++i)
    s.check("native cell preserved", *identity.cells[i].mean() - x[i], 3e-15);
}
void bounded(Suite& s) {
  Grid a({0, 15, 60, 140, 300, 360}, {-90, -87, 30, 90});
  Field lon, lat;
  for (int i = -180; i <= 180; ++i)
    lon.push_back(i);
  for (int i = -90; i <= 90; ++i)
    lat.push_back(i);
  Plan p(a, Grid(lon, lat));
  Field x{0, 0, 1, NAN, 1, 1, .1, .9, 0, 0, .2, .3, .7, .8, 1};
  Field mask(x.size(), 1);
  mask[3] = 0;
  mask[4] = .2;
  mask[12] = .4;
  auto ordinary = reconstruct(p, x, mask, Limiter::none), z = reconstruct(p, x, mask), flat = means(p, x, mask);
  bool seen = false, ok = true, same = true, changed = false;
  for (std::size_t i = 0; i < z.cells.size(); ++i) {
    same &= z.cells[i].covered == flat.cells[i].covered;
    if (auto y = z.cells[i].mean()) {
      ok &= *y >= -1e-15 && *y <= 1 + 1e-15;
      seen |= *ordinary.cells[i].mean() < -.001 || *ordinary.cells[i].mean() > 1.001;
      changed |= std::abs(*y - *flat.cells[i].mean()) > .01;
    }
  }
  s.require("unlimited has overshoot", seen);
  s.require("limiter keeps support fixed", same);
  s.require("no new extrema in 64800 cells", ok);
  s.require("limiter retains some gradients", changed);
  s.check("masking preserves the integral", z.transferred / z.input - 1, 2e-15);
  s.check("masking preserves the observed area", z.transferred_area / z.observed_area - 1, 2e-15);
  Plan incomplete(Grid({10, 37, 70, 80}, {10, 20}), Grid({10, 15, 19, 22}, {10, 20}));
  auto clipped = reconstruct(incomplete, Field{0, NAN, 12}, Field{1, 0, 1}, Limiter::none);
  s.require("isolated source is constant", clipped.transferred == 0);
  auto seam = reconstruct(Plan(Grid({0, 180, 360}, {0, 5}), Grid({0, 20, 30}, {0, 5})), Field{4, 7}, {}, Limiter::none);
  s.check("two-column periodic gradient", *seam.cells[0].mean() - 4, 1e-15);
}
std::pair<double, double> errors(int n) {
  auto grid = [&](int k, double start) {
    Field x, y;
    for (int i = 0; i <= k; ++i) {
      x.push_back(start + 360. * i / k);
      y.push_back(std::asin(2. * i / k - 1) * 180 / pi);
    }
    return Grid(x, y);
  };
  Plan p(grid(n, 0), grid(2 * n, -180), Ellipsoid::sphere("unit", 1));
  auto smooth = [](int k, double start) {
    Field value;
    for (int j = 0; j < k; ++j) {
      double m = 2. * (j + .5) / k - 1;
      for (int i = 0; i < k; ++i) {
        double x = start + 2 * pi * (i + .5) / k;
        value.push_back(3 + std::sin(x) * std::sin(pi / k) * k / pi + m * m + 1. / (3 * k * k));
      }
    }
    return value;
  };
  auto x = smooth(n, 0), ref = smooth(2 * n, -pi);
  auto error = [&](const Transfer& t) {
    double e = 0;
    for (std::size_t i = 0; i < ref.size(); ++i)
      e += std::abs(*t.cells[i].mean() - ref[i]);
    return e / ref.size();
  };
  return {error(means(p, x)), error(reconstruct(p, x))};
}
} // namespace
int main() {
  Suite s;
  affine(s, Ellipsoid::wgs84());
  affine(s, Ellipsoid::sphere("unit", 1));
  bounded(s);
  auto [f1, h1] = errors(16);
  auto [f2, h2] = errors(32);
  auto [f3, h3] = errors(64);
  s.require("piecewise constant first order", f1 / f2 > 1.9 && f2 / f3 < 2.1);
  s.require("limited smooth convergence", h1 / h2 > 3.5 && h2 / h3 > 3.5);
  s.require("second order improves fine grid", h3 < .07 * f3);
  return s.done();
}
