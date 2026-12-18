#include <klimax/zeros/blocks.hpp>
#include <klimax/criticality/ising.hpp>
#include "expect.hpp"

#include <array>
#include <limits>
#include <numbers>

using namespace klimax::zeros;

int main() {
  calx::verification::Suite s;
  const Histogram data{8, .375, {{-4, 6, 2}, {2, -1, 4}, {-1, -6, 7}, {4, -1, 3}}};
  const auto beta = Complex(.52L, .13L), field = Complex(-.2L, .33L);
  for (auto axis : {Axis::field, Axis::beta}) {
    bool is_field = axis == Axis::field;
    std::string tag = is_field ? "field " : "temperature ";
    Complex b = is_field ? beta.real() : beta, h = is_field ? field : field.real();
    Probe probe{axis, is_field ? beta.real() : field.real()};
    Transform f(data, probe);
    auto z = is_field ? h : b;
    auto v = f(z);
    Complex total{}, derivative{};
    long double norm = 0, square = 0, second = 0, largest = 0;
    for (auto u : data.bins) {
      long double x = is_field ? u.order : -u.energy;
      auto w = std::exp(-(b - .375L) * static_cast<long double>(u.energy) + h * static_cast<long double>(u.order));
      total += w * static_cast<long double>(u.count);
      derivative += x * w * static_cast<long double>(u.count);
      norm += u.count * std::abs(w);
      square += u.count * std::norm(w);
      second += x * x * u.count * std::abs(w);
      largest = std::max(largest, std::abs(w));
    }
    s.check(tag + "direct partition sum", std::abs(v.value - total / norm), 1e-14);
    s.check(tag + "direct derivative", std::abs(v.derivative - derivative / norm), 1e-14);
    s.check(tag + "second derivative bound", v.second_moment - second / norm, 2e-14);
    s.check(tag + "Kish fraction", v.effective_fraction - norm * norm / (16 * square), 1e-14);
    s.check(tag + "single weight", v.largest_weight - largest / norm, 1e-14);
    s.check(tag + "conjugation", std::abs(f(std::conj(z)).value - std::conj(v.value)), 1e-16);
    auto shifted = data;
    for (auto& u : shifted.bins) {
      u.energy += 1e12;
      u.order -= 1e12;
    }
    std::reverse(shifted.bins.begin(), shifted.bins.end());
    auto q = Transform(shifted, probe)(z);
    s.check(tag + "origin shift and permutation", std::abs(v.value - q.value) + std::abs(v.derivative - q.derivative),
            1e-14);
    s.check(tag + "positive real axis", std::abs(f(z.real()).value - 1.L), 1e-14);
  }
  auto square = klimax::criticality::ising_torus(4, 4);
  for (double b : {0., .25, .42, 1.5, 1e6}) {
    auto thermal = klimax::criticality::reweight(square, b);
    auto v = Transform(square, {Axis::beta, 0})(b);
    s.check("real ensemble overlap at beta " + std::to_string(b), v.effective_fraction - thermal.effective_fraction,
            1e-14);
    s.check("real ensemble weight at beta " + std::to_string(b), v.largest_weight - thermal.largest_weight, 1e-14);
  }
  Probe probe{Axis::field, 0};
  Box box{-.7L, .7L, 1, 2.9L};
  // M in {-1,0,1}. With x=exp(H) the zero solves c x^2 + b x + a=0.
  std::array<Histogram, 4> blocks{{{2, 0, {{0, -1, 10}, {0, 0, 20}, {0, 1, 30}}},
                                   {2, 0, {{0, -1, 21}, {0, 0, 12}, {0, 1, 27}}},
                                   {2, 0, {{0, -1, 18}, {0, 0, 23}, {0, 1, 19}}},
                                   {2, 0, {{0, -1, 15}, {0, 0, 17}, {0, 1, 28}}}}};
  auto fit = block_zero(blocks, probe, box, {.location = 2e-12L});
  auto truth = [&](std::size_t skip) {
    long double a = 0, b = 0, c = 0;
    for (std::size_t i = 0; i < 4; ++i)
      if (i != skip) {
        a += blocks[i].bins[0].count;
        b += blocks[i].bins[1].count;
        c += blocks[i].bins[2].count;
      }
    return Complex(.5L * std::log(a / c), std::acos(-b / (2 * std::sqrt(a * c))));
  };
  s.check("full quadratic root", std::abs(fit.full.z - truth(4)), 2e-12);
  Complex mean{};
  for (std::size_t i = 0; i < 4; ++i) {
    mean += truth(i) / 4.L;
    s.check("delete block " + std::to_string(i), std::abs(fit.deleted.at(i).z - truth(i)), 2e-12);
  }
  s.check("complex jackknife bias", std::abs(fit.bias - 3.L * (mean - truth(4))), 1.2e-11);
  long double xx = 0, xy = 0, yy = 0;
  for (std::size_t i = 0; i < 4; ++i) {
    auto v = truth(i) - mean;
    xx += v.real() * v.real();
    xy += v.real() * v.imag();
    yy += v.imag() * v.imag();
  }
  s.check("variance of real root", fit.variance_real - .75L * xx, 1e-12);
  s.check("variance of imaginary root", fit.variance_imag - .75L * yy, 1e-12);
  s.check("cross covariance", fit.covariance - .75L * xy, 1e-12);
  s.require("nontrivial positive definite covariance",
            std::abs(fit.covariance) > 1e-5L && fit.variance_real * fit.variance_imag > fit.covariance * fit.covariance);

  const double nan = std::numeric_limits<double>::quiet_NaN();
  rejects<std::invalid_argument>(s, "zero sites", [&] { Transform({0, 0, {{0, 1}}}, probe); });
  rejects<std::invalid_argument>(s, "zero count", [&] { Transform({1, 0, {{0, 1, 0}}}, probe); });
  rejects<std::invalid_argument>(s, "nonfinite observable", [&] { Transform({1, 0, {{0, nan}}}, probe); });
  rejects<std::invalid_argument>(s, "nonfinite reference", [&] { Transform({1, nan, {{0, 1}}}, probe); });
  rejects<std::invalid_argument>(s, "missing observations", [&] { Transform({1, 0, {}}, probe); });
  rejects<std::invalid_argument>(s, "nonfinite fixed field", [&] { Transform(data, {Axis::beta, nan}); });
  rejects<std::invalid_argument>(s, "negative fixed beta", [&] { Transform(data, {Axis::field, -1}); });
  rejects<std::invalid_argument>(s, "nonfinite real tilt", [&] { Transform(data, probe).tilt(nan); });
  rejects<std::invalid_argument>(s, "nonfinite angle", [&] { Transform(data, probe)({0, nan}); });
  rejects<std::range_error>(s, "imprecise large phase", [&] { Transform(data, probe)({0, 1e6L}); });
  rejects<std::invalid_argument>(s, "single block", [&] { block_zero(std::span(blocks).first(1), probe, box); });
  rejects<std::invalid_argument>(s, "unequal block size", [&] {
    auto b = blocks;
    b[0].bins[0].count++;
    block_zero(b, probe, box);
  });
  rejects<std::invalid_argument>(s, "unequal ensemble", [&] {
    auto b = blocks;
    b[0].reference_beta = .1;
    block_zero(b, probe, box);
  });
  rejects<std::overflow_error>(s, "block count overflow", [&] {
    auto b = blocks;
    b[1].bins[0].count = UINT64_MAX;
    block_zero(b, probe, box);
  });
  rejects<std::domain_error>(s, "loss of zero on deletion", [&] {
    std::array<Histogram, 2> b{{{1, 0, {{0, -1}}}, {1, 0, {{0, 1}}}}};
    block_zero(b, probe, box);
  });
  const Histogram large{1, 0, {{0, -1, UINT64_MAX / 2}, {0, 1, UINT64_MAX / 2}}};
  auto huge = block_zero(std::array{large, large, large}, probe, box);
  s.check("pooled bin exceeding uint64", std::abs(huge.full.z - Complex(0, std::numbers::pi_v<long double> / 2)), 1e-10);
  rejects<std::invalid_argument>(s, "nonfinite block state", [&] {
    auto b = blocks;
    b[2].bins[0].energy = nan;
    block_zero(b, probe, box);
  });
  rejects<std::invalid_argument>(s, "zero count in valid block", [&] {
    auto b = blocks;
    b[3].bins.push_back({0, 1, 0});
    block_zero(b, probe, box);
  });
  return s.done();
}
