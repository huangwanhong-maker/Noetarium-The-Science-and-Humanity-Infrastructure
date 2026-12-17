// Check the indexed estimator against all pairs, and selection on the observed
// northern DESI DR1 LRG map support against independent HEALPix references.
#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <stdexcept>
#include <vector>

#include <astronomy/large_scale_structure/selection.hpp>
#include <calx/verification/check.hpp>
#include "fixtures.hpp"

namespace ls = astronomy::large_scale_structure;
using std::numbers::pi;

namespace {
template <class F> bool rejects(F f) {
  try { f(); } catch (const std::invalid_argument&) { return true; }
  return false;
}

ls::SurveyMask footprint() {
  auto in = reference_survey::fixture("desi-north-ranges.txt");
  std::vector<ls::MaskPixel> pixels;
  for (std::uint64_t lo, hi; in >> lo >> hi;) {
    if (hi <= lo || hi > 12 * 256 * 256) throw std::runtime_error("invalid range");
    for (auto i = lo; i < hi; ++i) pixels.push_back({i});
  }
  if (pixels.size() != 40443) throw std::runtime_error("incomplete DESI map");
  return {256, std::move(pixels)};
}

void check_geometry(calx::verification::Suite& s, const ls::SurveyMask& north) {
  s.check("DESI northern LRG positive r-depth area", north.solid_angle() * std::pow(180 / pi, 2) - 2121.4720558297013, 1e-9, "deg²");
  auto ref = reference_survey::fixture("healpy-pixels.txt");
  double ra, z;
  std::uint64_t id;
  int seen, correct = 0;
  while (ref >> ra >> z >> id >> seen) {
    const ls::SkyPosition sky{ra, std::asin(z)};
    if (north.pixel(sky) == id && north.completeness(sky) == seen) ++correct;
  }
  s.require("healpy NESTED pixels and depth mask including wrapped angles", correct == 128);
  calx::random::Stream rng(327699, 0, 0, 0);
  int outside = 0;
  for (int i = 0; i < 10000; ++i) if (north.completeness(north.draw(rng)) != 1) ++outside;
  s.check("no generated position outside observed mask", outside, 0);
  const ls::SurveyMask fractional(1, {{0, 1}, {6, .25}, {11, 0}});
  int half = 0;
  for (int i = 0; i < 20000; ++i) if (fractional.pixel(fractional.draw(rng)) == 6) ++half;
  s.check("fractional selection changes the random catalogue density", half / 20000. - .2, .015);
  std::vector<ls::MaskPixel> full;
  for (int i = 0; i < 12; ++i) full.push_back({static_cast<std::uint64_t>(i)});
  const ls::SurveyMask sphere(1, full);
  std::array<int, 24> bins{};
  for (int i = 0; i < 96000; ++i) {
    const auto p = sphere.draw(rng);
    const int j = static_cast<int>((1 + std::sin(p.dec)) * 2), k = static_cast<int>(p.ra * 3 / pi);
    bins.at(static_cast<std::size_t>(6 * j + k))++;
  }
  double chi = 0;
  for (auto count : bins) chi += std::pow(count - 4000., 2) / 4000;
  s.check("full-sky catalogues are uniform in longitude and sine of declination, χ² for 23 d.o.f.", chi, 60);
  s.require("reject non-dyadic nside", rejects([] { ls::SurveyMask bad(3, {{0}}); }));
  s.require("reject duplicate pixels", rejects([] { ls::SurveyMask bad(1, {{0}, {0}}); }));
  s.require("reject zero total coverage", rejects([] { ls::SurveyMask bad(1, {{0, 0}}); }));
}

void check_index(calx::verification::Suite& s) {
  calx::random::Stream rng(975, 1, 0, 0);
  std::vector<ls::Tracer> d, r;
  for (auto* cat : {&d, &r}) {
    for (int i = 0; i < 650; ++i)
      cat->push_back({{rng.uniform(-400,400), rng.uniform(-400,400), rng.uniform(20,700)}, rng.uniform(.1, 3.)});
    cat->push_back({{0, -100, 100}, 0});
    cat->push_back({{-100, 0, 100}, 1});
    cat->push_back({{-99, 0, 100}, 2});
  }
  const std::array edges{0., 10., 35., 55., 100.};
  std::uint64_t direct, indexed;
  const auto all = ls::landy_szalay(d, r, edges, 12, .002, ls::PairSearch::direct, &direct);
  const auto fast = ls::landy_szalay(d, r, edges, 12, .002, ls::PairSearch::cells, &indexed);
  double worst = 0;
  for (std::size_t i = 0; i < all.size(); ++i) for (std::size_t j = 0; j < 12; ++j) {
    const auto& a = all[i].cells[j];
    const auto& b = fast[i].cells[j];
    for (double delta : {a.dd - b.dd, a.dr - b.dr, a.rr - b.rr, a.rr_separation - b.rr_separation,
                         a.rr_legendre[1] - b.rr_legendre[1], a.rr_legendre[2] - b.rr_legendre[2]})
      worst = std::max(worst, std::abs(delta));
  }
  s.check("cell index and full counts agree including window and angular cut", worst, 1e-13);
  s.require("pruning skips at least 90 percent of exact distances", indexed < direct / 10);
}

void check_randoms(calx::verification::Suite& s, const ls::SurveyMask& north) {
  const astronomy::cosmology::Distances d(astronomy::cosmology::planck_2018());
  const std::array z{.4, .6, .7, 1.1};
  const std::array n{1., 0., 2.};
  calx::random::Stream rng(371, 1, 1, 1);
  const auto data = ls::random_catalogue(north, d, z, n, 50000, rng);
  const auto randoms = ls::random_catalogue(north, d, z, n, 100000, rng);
  double near = 0, gap = 0;
  const double lo = d.comoving(.6), hi = d.comoving(.7);
  for (const auto& p : data) {
    const double radius = std::hypot(p.position[0], p.position[1], p.position[2]);
    if (radius < lo) ++near;
    else if (radius < hi) ++gap;
  }
  s.check("dN/dz integrated across unequal bin widths", near / data.size() - .2, .01);
  s.check("zero-depth interval stays empty", gap, 0);
  const std::array edges{2., 12., 20.};
  std::uint64_t visited;
  const auto pairs = ls::landy_szalay(data, randoms, edges, 4, 0, ls::PairSearch::cells, &visited);
  s.check("150,000 objects, fraction of the 11,249,925,000 distances visited", visited / 11249925000., .001);
  for (const auto& shell : pairs) {
    const auto p = shell.project().value();
    s.check("matched masked catalogues give zero clustering within sampling error", p.measured[0], .1);
    s.check("sufficient randoms in every angular cell", p.coverage - 1, 0);
  }
  s.require("reject inverted selection bins", rejects([&] { ls::random_catalogue(north, d, std::array{1., .5}, std::array{1.}, 1, rng); }));
}

// In a cube of side L, for r < L the exact CDF of the separation of two
// independent uniform points is 4πx³/3 − 3πx⁴/2 + 8x⁵/5 − x⁶/6, x = r/L.
// Integrate ∏ᵢ(1−|Δxᵢ|/L) over the sphere. Increase volume at fixed density.
void check_volume(calx::verification::Suite& s) {
  for (int side : {200, 400}) {
    calx::random::Stream rng(941, side, 0, 0);
    std::vector<ls::Tracer> random;
    const int n = side == 200 ? 4000 : 32000;
    for (int i = 0; i < n; ++i) random.push_back({{rng.uniform() * side, rng.uniform() * side, 1000 + rng.uniform() * side}});
    const std::array edges{0., 15.};
    const auto pairs = ls::landy_szalay(std::span(random).first(2), random, edges, 1, 0, ls::PairSearch::cells);
    const double x = edges.back() / side;
    const double exact = x * x * x * (4 * pi / 3 + x * (-1.5 * pi + x * (1.6 - x / 6)));
    s.check("finite cube random-pair probability vs exact window", pairs[0].cells[0].rr / exact - 1, .035);
  }
}
}  // namespace

int main() {
  calx::verification::Suite s;
  const auto north = footprint();
  check_geometry(s, north);
  check_index(s);
  check_randoms(s, north);
  check_volume(s);
  return s.done();
}
