// Simulate stationary records with known lag covariance. Compare contiguous
// deletion to randomly mixed blocks constructed from the very same records.
#include <klimax/zeros/blocks.hpp>
#include <calx/random/stream.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <iomanip>
#include <iostream>
#include <string_view>

using namespace klimax::zeros;
using Record = std::vector<int>;
using Moments = std::array<long double, 3>; // xx, xy, yy
constexpr std::size_t blocks = 64, width = 256, length = blocks * width, runs = 256;
constexpr long double rho = 7.L / 8;
constexpr long double a = .2L, b = .3L, c = .5L;

static Record trajectory(std::uint32_t run) {
  calx::random::Stream stream(77331, run, 0, 0);
  Record chain(length);
  auto redraw = [&] {
    auto u = stream.below(10);
    return u < 2 ? 0 : u < 5 ? 1 : 2;
  };
  chain[0] = redraw();
  for (std::size_t i = 1; i < length; ++i)
    chain[i] = stream.below(8) == 0 ? redraw() : chain[i - 1];
  return chain;
}

static BlockZero analyze(const Record& chain, bool emit) {
  std::vector<Histogram> samples;
  for (std::size_t i = 0; i < blocks; ++i) {
    std::array<std::uint64_t, 3> freq{};
    for (std::size_t j = 0; j < width; ++j)
      ++freq[chain[i * width + j]];
    Histogram h{1, 0, {}};
    for (int k = 0; k < 3; ++k)
      if (freq[k]) h.bins.push_back({0, double(k - 1), freq[k]});
    samples.push_back(std::move(h));
    if (emit) std::cout << freq[0] << ' ' << freq[1] << ' ' << freq[2] << ' ';
  }
  auto fit = block_zero(samples, {Axis::field, 0}, {-.8L, -.15L, 1.7L, 2.4L}, {.location = 1e-12L});
  if (emit)
    std::cout << fit.full.z.real() << ' ' << fit.full.z.imag() << ' ' << fit.bias.real() << ' ' << fit.bias.imag() << ' '
              << fit.variance_real << ' ' << fit.covariance << ' ' << fit.variance_imag << '\n';
  return fit;
}

int main(int argc, char** argv) {
  const bool emit = argc == 2 && std::string_view(argv[1]) == "--sample";
  std::cout << std::setprecision(16);
  // A categorical sample with frequencies (a,b,c) has upper zero
  // (1/2) log(a/c) + i acos(-b/(2 sqrt(ac))). The following Jacobian
  // sandwich gives the independent-draw delta-method covariance.
  auto q = b / (2 * std::sqrt(a * c)), g = q / std::sqrt(1 - q * q);
  const Complex center{std::log(a / c) / 2, std::acos(-q)};
  Moments independent{(.25L / a + .25L / c) / length, g * (.25L / c - .25L / a) / length,
                      g * g * (.25L / a + 1 / b + .25L / c) / length};
  // Exact inflation of the covariance of empirical frequencies.
  long double factor = 1;
  for (std::size_t j = 1; j < length; ++j)
    factor += 2 * (1 - static_cast<long double>(j) / length) * std::pow(rho, j);
  Moments contiguous{}, mixed{}, empirical{};
  std::size_t unchanged = 0;
  for (std::size_t run = 0; run < runs; ++run) {
    auto chain = trajectory(run);
    auto fit = analyze(chain, emit);
    calx::random::Stream randomize(77331, run, 1, 0);
    for (std::size_t j = length; j > 1; --j)
      std::swap(chain[j - 1], chain[randomize.below(j)]);
    auto shuffled = analyze(chain, emit);
    auto diff = fit.full.z - center;
    if (fit.full.z == shuffled.full.z) ++unchanged;
    empirical[0] += diff.real() * diff.real() / runs;
    empirical[1] += diff.real() * diff.imag() / runs;
    empirical[2] += diff.imag() * diff.imag() / runs;
    for (auto [target, source] : {std::pair{&contiguous, &fit}, std::pair{&mixed, &shuffled}}) {
      (*target)[0] += source->variance_real / runs;
      (*target)[1] += source->covariance / runs;
      (*target)[2] += source->variance_imag / runs;
    }
  }
  if (emit) return 0;
  calx::verification::Suite s;
  s.require("all full roots unchanged by reblocking", unchanged == runs);
  s.check("finite-record correlation factor", factor - (15.L - 112.L / length), 1e-12);
  for (std::size_t k = 0; k < 3; ++k) {
    auto label = std::array{"xx", "xy", "yy"}[k];
    // Tolerances include finite-block and Monte Carlo error, which is
    // largest for the small cross term in the across-record covariance.
    auto target = independent[k] * factor;
    s.check(std::string("contiguous deletion / correlated delta ") + label, contiguous[k] / target - 1, k == 1 ? .18 : .1);
    s.check(std::string("random mixing / independent delta ") + label, mixed[k] / independent[k] - 1, k == 1 ? .22 : .08);
    s.check(std::string("empirical second moment / correlated delta ") + label, empirical[k] / target - 1,
            k == 1 ? .65 : .32);
  }
  return s.done();
}
