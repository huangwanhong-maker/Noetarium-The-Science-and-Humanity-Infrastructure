// Analytic modes, a separate dense NumPy reconstruction and a paired
// Zel'dovich acoustic mock. No survey data or Python runtime required.
#include <astronomy/large_scale_structure/reconstruction.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace {
namespace ls = astronomy::large_scale_structure;
namespace pa = physis::analysis;
using calx::verification::Suite;
using Box = ls::PeriodicReconstruction;
using Field = Box::Field;
using Point = Box::Point;
using Catalog = std::vector<ls::Tracer>;
using Convention = ls::ReconstructionConvention;
using Window = ls::MeshWindow;
using std::numbers::pi;

template<class F> bool rejects(F f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

template<class T> double error(const T& a, const T& b) {
  if (a.size() != b.size()) return std::numeric_limits<double>::infinity();
  double diff = 0;
  for (std::size_t i = 0; i < a.size(); ++i) diff = std::max(diff, std::abs(a[i] - b[i]));
  return diff;
}

void gridding(Suite& s) {
  const Box b({8, 80}, {1.6, .75, 7, {3, 4, 0}});
  const auto grid = b.uniform_reference(8);
  const Field zero(512);
  s.check("uniform cell-centre lattice", error(b.contrast(grid), zero), 0.);
  const auto empty = b.reconstruct(grid, grid);
  s.check("uniform box is fixed", error(empty.displaced[108].position, grid[108].position), 0.);
  s.check("uniform subtraction", error(empty.contrast, zero), 0.);
  Catalog p{{{-2.5, 80, 0}, 3}, {{10, 20, 30}, 1}};
  const auto d = b.contrast(p);
  s.check("CIC across last node", d[7*64] - (512*.75*.25 - 1), 0.);
  s.check("CIC wraps to first node", d[0] - (512*.75*.75 - 1), 0.);
  s.check("unit volume average", std::accumulate(d.begin(), d.end(), 0.), 0.);
  for (auto& t : p) t.weight *= 4e307;
  s.check("weight scale cancels", error(d, b.contrast(p)), 2e-13);
  const std::array velocities{Point{75, 100, 0}, Point{-80, 60, 7}};
  const auto observed = b.in_redshift_space(p, velocities, .5, 100);
  s.check("v_parallel/(aH) in comoving Mpc", error(observed[0].position, Point{79., 2., 0.}), 1e-14);
  s.check("transverse velocity does not shift positions", error(observed[1].position, p[1].position), 1e-14);
  s.require("velocity mapping preserves tracer weights", observed[1].weight == p[1].weight);
  const Field x(512, 6.), y(512, 8.);
  const Box::Displacement S{x, y, zero};
  const auto sym = b.apply(S, p, p), iso = b.apply(S, p, p, Convention::RecIso);
  s.check("galaxies shifted by -S - f S_parallel", error(sym.displaced[0].position, Point{67, 66, 0}), 1e-14);
  s.check("symmetric subtraction for identical inputs", error(sym.contrast, zero), 0.);
  s.check("isotropic randoms omit RSD", error(iso.shifted[0].position, Point{71.5, 72, 0}), 1e-14);
  s.check("changing convention leaves displaced galaxies fixed",
          error(sym.displaced[1].position, iso.displaced[1].position), 0.);
}

void modes(Suite& s) {
  const pa::PeriodicCube c{12, 160};
  const Box b(c, {1.7, .6, 10., {2, 2, -1}});
  const Point k{c.fundamental(), -2*c.fundamental(), 3*c.fundamental()};
  const double k2 = 14*c.fundamental()*c.fundamental();
  const double mu2 = 25./126.;
  const double response = .4*std::exp(-.5*100*k2)/(k2*(1.7 + .6*mu2));
  Field d(c.cells()), phase(c.cells()), checker(c.cells());
  for (std::size_t i = 0; i < d.size(); ++i) {
    const double phi = .31 + 2*pi*(double(i/144) - 2.*(i/12%12) + 3.*(i%12))/12;
    d[i] = 2 + .4*std::cos(phi); // an offset should have no effect
    phase[i] = std::sin(phi);
    checker[i] = (i/144 % 2 ? -1 : 1) * std::cos(2*pi*(i%12)/12);
  }
  const auto S = b.displacement(d), alias = b.displacement(checker);
  double diff = 0, high = 0;
  for (int j = 0; j < 3; ++j)
    for (std::size_t i = 0; i < d.size(); ++i) {
      diff = std::max(diff, std::abs(S[j][i] + response*k[j]*phase[i]));
      high = std::max(high, std::abs(alias[j][i]));
    }
  s.check("analytic oblique mode, Gaussian smoothing and Kaiser inverse", diff, 3e-13, "Mpc");
  s.check("drop mixed Nyquist faces for tilted line of sight", high, 2e-13, "Mpc");
  const Box reversed(c, {1.7, .6, 10., {-4, -4, 2}});
  s.check("sightline reflection and normalization", error(reversed.displacement(d)[1], S[1]), 1e-14);

  const Box axial(c);
  Field a(c.cells()), ref(c.cells()), kaiser(c.cells());
  const double bias = 1.2, f = .7;
  for (std::size_t p = 0; p < a.size(); ++p) {
    const double z = 2*pi*(p%12)/12;
    a[p] = 2*std::cos(z);
    ref[p] = 3*std::cos(z + pi/3);
    kaiser[p] = (bias+f)*std::cos(z) + bias*(std::cos(2*pi*(p/12%12)/12) + std::cos(2*pi*(p/144)/12));
  }
  const double k0 = c.fundamental();
  const std::array edges{0., k0, 1.01*k0};
  const auto bands = axial.power(a, ref, edges);
  s.require("skip empty bin and include its upper edge in next shell",
            bands.size() == 1 && bands[0].lower == k0 && bands[0].modes == 6);
  const auto& band = bands.at(0);
  s.check("cosine auto spectrum, volume and FFT normalization", band.signal[0]/c.volume() - 1./3, 2e-15);
  s.check("aligned quadrupole", band.signal[1]/band.signal[0] - 5, 1e-14);
  s.check("aligned hexadecapole", band.signal[2]/band.signal[0] - 9, 1e-14);
  s.check("real cross term includes phase", band.cross[0]/c.volume() - .25, 2e-15);
  s.check("normalized shell correlation", band.correlation().value() - .5, 3e-15);
  s.check("propagator denominator uses reference", band.propagator().value() - 1./3, 3e-15);
  const auto gain = axial.power(a, a, edges, Window::cic, Window::none).at(0);
  const double sinc = std::sin(pi/12)/(pi/12);
  s.check("CIC deconvolution on one field", gain.propagator().value()*sinc*sinc - 1, 2e-15);
  const auto K = axial.power(kaiser, kaiser, edges).at(0);
  const auto prediction = K.project({bias*bias + 2*bias*f/3 + f*f/5, 4*bias*f/3 + 4*f*f/7, 8*f*f/35});
  double window_error = 0;
  for (int i = 0; i < 3; ++i)
    window_error = std::max(window_error, std::abs(4*K.signal[i]/c.volume() - prediction[i]));
  s.check("finite directional window maps analytic Kaiser multipoles", window_error, 5e-14);
  const auto null = axial.power(a, Field(c.cells()), edges).at(0);
  s.require("no reference power has undefined ratios", !null.correlation() && !null.propagator());
  s.require("Nyquist sphere and larger radii excluded",
            axial.power(a, ref, std::array{c.last(), 2*c.last()}).empty());
}

// At a cell centre the CIC paint and read each contribute cos(pi/n).
// For small shifts the particles stay on their original two-node stencils.
// The product of weight and displacement adds a second harmonic only.
double radial_response(Suite& s, std::size_t n) {
  const double L = 400., bias = 1.6, f = .8, R = 20., epsilon = .001;
  const Box box({n, L}, {bias, f, R});
  const auto grid = box.uniform_reference(n);
  auto tracers = grid;
  for (auto& t : tracers) t.weight += epsilon*(bias+f)*std::cos(2*pi*t.position[2]/L);
  const auto S = box.displacement(box.contrast(tracers));
  const auto measure = [&](Convention method) {
    const auto rec = box.apply(S, tracers, grid, method);
    long double first = 0;
    for (std::size_t j = 0; j < rec.contrast.size(); ++j)
      first += rec.contrast[j]*std::cos(2*pi*(j%n)/n);
    return double(2*first/(epsilon*rec.contrast.size()));
  };
  const double angle = pi/n, paint = std::cos(angle);
  const double filter = std::exp(-.5*std::pow(2*pi*R/L, 2));
  const double iso = measure(Convention::RecIso);
  s.check("RecSym preserves linear Kaiser response", measure(Convention::RecSym) - (bias+f)*paint, 2e-11);
  s.check("RecIso removes smoothed infall with finite CIC response",
          iso - ((bias+f)*paint - f*filter*paint*paint*std::sin(angle)/angle), 2e-11);
  return std::abs(iso - (bias + f*(1-filter)));
}

void numpy_reference(Suite& s) {
  // tests/reconstruction_reference.py uses full FFTs and dense periodic tents.
  const Box b({10, 100}, {1.7, .72, 8.5, {2, -1, 2}});
  Catalog data;
  for (int j = 0; j < 173; ++j)
    data.push_back({{((13*j*j + 7)%521)/5., ((17*j + 3)%401)/4. - 5,
                      ((j*j + 31*j)%607)/6.}, .25 + (j%9)/4.});
  const auto grid = b.uniform_reference(10);
  const auto pre = b.contrast(data);
  const Field dc(1000, 3.);
  const auto null = b.power(dc, dc, std::array{0., .13}).at(0);
  s.require("constant non-radix-two field cannot mimic a correlated signal",
            null.signal[0] == 0. && !null.correlation() && !null.propagator());
  Box::Pool pool(2);
  const auto S = b.displacement(pre, &pool);
  s.check("NumPy full FFT displacement",
          error(Point{S[0][234], S[1][234], S[2][234]}, Point{-3.4549691034274086, -1.8324745591829583, -.6037658240820165}),
          2e-13);
  const auto sym = b.apply(S, data, grid);
  const auto iso = b.reconstruct(data, grid, Convention::RecIso);
  s.check("NumPy displaced tracer with periodic wrap",
          error(sym.displaced[0].position, Point{99.81008425634913, 96.78750315961842, 99.12082644657134}), 2e-13);
  s.check("NumPy shifted reference RecSym",
          error(sym.shifted[70].position, Point{5.53546322143832, 73.78292382386992, 5.689610015347839}), 2e-13);
  s.check("NumPy shifted reference RecIso",
          error(iso.shifted[70].position, Point{5.194326230768329, 73.95349231920491, 5.348473024677848}), 2e-13);
  const auto norm = [](const Field& x) { return std::sqrt(std::inner_product(x.begin(), x.end(), x.begin(), 0.)); };
  s.check("NumPy RecSym residual density norm", norm(sym.contrast) - 47.08353910752667, 2e-12);
  s.check("NumPy RecIso residual density norm", norm(iso.contrast) - 46.306671802290694, 2e-12);
  const std::array edges{0., .13, .19, .28};
  const auto pair = b.power(sym.contrast, pre, edges, Window::cic, Window::cic, &pool).at(1);
  const auto other = b.power(iso.contrast, pre, edges, Window::cic, Window::cic).at(1);
  s.require("NumPy full shell population", pair.modes == 90);
  s.check("NumPy mean k", pair.k - .16503450187270402, 1e-15);
  s.check("NumPy RecSym multipoles",
          error(pair.signal, ls::Multipoles{8856.39987227717, -1935.6351531081914, 3541.0438433533054}), 3e-9);
  s.check("NumPy RecIso multipoles",
          error(other.signal, ls::Multipoles{8437.569980483171, -2861.98626276317, 3330.954830435534}), 3e-9);
  s.check("NumPy input multipoles",
          error(pair.reference, ls::Multipoles{8694.247064973248, -2536.4444441003375, 2911.0360734433452}), 3e-9);
  s.check("NumPy pre/post RecSym cross multipoles",
          error(pair.cross, ls::Multipoles{8440.415577540278, -2656.8576864316865, 3128.1910807002764}), 3e-9);
  s.check("NumPy pre/post RecIso cross multipoles",
          error(other.cross, ls::Multipoles{8255.534633784884, -3049.1170232729805, 3069.4597079566292}), 3e-9);
}

// Share fixed-amplitude phases between a smooth spectrum and a spectrum
// with acoustic oscillations. Evolve each independently by x(q)=q+Psi(q).
void acoustic_pair(Suite& s) {
  const pa::PeriodicCube c{64, 512};
  const Box box(c, {1., 0., 14.});
  const auto uniform = box.uniform_reference(c.n);
  std::array<double, 8> edges{};
  for (std::size_t i = 0; i < edges.size(); ++i) edges[i] = (i+2.5)*c.fundamental();
  Box::Pool pool(1);
  const auto mock = [&](double amplitude) {
    const auto waves = pa::gaussian_waves(c, [&](double k) {
      if (k >= .15) return 0.;
      const double smooth = 2e5*std::exp(-std::pow(k/.13, 4))/std::pow(1 + std::pow(k/.026, 2), 1.45);
      return smooth*(1 + amplitude*std::sin(k*146.));
    }, 467, pool, true);
    const auto initial = pa::field_of(waves, c, pool);
    auto matter = uniform;
    const auto gradient = physis::gravitation::inverse_laplacian_slopes(waves, c, pool);
    for (std::size_t p = 0; p < matter.size(); ++p)
      for (int j = 0; j < 3; ++j)
        matter[p].position[j] -= .5*c.cell() + gradient[j][p]; // q at grid nodes
    const auto raw = box.contrast(matter);
    const auto reconstructed = box.reconstruct(matter, uniform).contrast;
    return std::pair{box.power(raw, initial, edges, Window::cic),
                     box.power(reconstructed, initial, edges, Window::cic)};
  };
  const auto [raw0, post0] = mock(0.);
  const auto [raw, post] = mock(.1);
  const auto n = edges.size() - 1;
  double before = 0, after = 0, r0 = 0, r1 = 0, g0 = 0, g1 = 0;
  for (std::size_t i = 0; i < n; ++i) {
    const double linear_ratio = raw.at(i).reference[0] / raw0.at(i).reference[0];
    before += std::pow(raw[i].signal[0] / raw0[i].signal[0] - linear_ratio, 2);
    after += std::pow(post.at(i).signal[0] / post0.at(i).signal[0] - linear_ratio, 2);
    r0 += raw[i].correlation().value()/n;
    r1 += post[i].correlation().value()/n;
    g0 += raw[i].propagator().value()/n;
    g1 += post[i].propagator().value()/n;
  }
  s.require("paired Zel'dovich displacements damp acoustic features", std::sqrt(before/n) > .02);
  s.check("recovered acoustic ratio RMS", std::sqrt(after/n), .004);
  s.require("mean correlation with initial field increases", r1 > .97 && r1 > r0 + .15);
  s.require("mean propagator moves toward unity", std::abs(g1 - 1) < .03 && g0 < .90);
}

void limits(Suite& s) {
  const auto inf = std::numeric_limits<double>::infinity();
  s.require("odd side rejected", rejects([] { Box b({7, 80}); }));
  s.require("overflowing volume rejected", rejects([] { Box b({8, 1e200}); }));
  s.require("cubic dimension overflow rejected before allocation",
            rejects([] { Box b({std::numeric_limits<std::size_t>::max() - 1, 80}); }));
  s.require("zero bias rejected", rejects([] { Box b({8, 80}, {0., 1., 1.}); }));
  s.require("negative smoothing rejected", rejects([] { Box b({8, 80}, {1., 1., -1.}); }));
  s.require("null line of sight rejected", rejects([] { Box b({8, 80}, {1., 1., 1., {}}); }));
  s.require("nonfinite growth rejected", rejects([&] { Box b({8, 80}, {1., inf}); }));
  Box b({8, 80});
  const auto grid = b.uniform_reference(8);
  s.require("invalid reference lattice rejected", rejects([&] { b.uniform_reference(0); }));
  s.require("negative weight rejected", rejects([&] { b.contrast(Catalog{{{}, -1.}}); }));
  s.require("empty reference rejected", rejects([&] { b.reconstruct(grid, {}); }));
  s.require("nonfinite coordinates rejected", rejects([&] { b.contrast(Catalog{{{0., inf, 0.}}}); }));
  s.require("unresolved periodic translation rejected", rejects([&] { b.contrast(Catalog{{{1e100, 1., 2.}}}); }));
  s.require("velocity length mismatch rejected", rejects([&] { b.in_redshift_space(grid, {}, 1., 70.); }));
  s.require("bad field dimensions rejected", rejects([&] { b.displacement(Field(511)); }));
  s.require("nonfinite field rejected", rejects([&] { b.displacement(Field(512, inf)); }));
  s.require("invalid displacement shape rejected", rejects([&] { b.apply({}, grid, grid); }));
  s.require("repeated shell edge rejected",
            rejects([&] { b.power(Field(512), Field(512), std::array{0., .1, .1}); }));
}
}  // namespace

int main() {
  Suite s;
  gridding(s);
  modes(s);
  const double coarse = radial_response(s, 8), fine = radial_response(s, 16);
  s.require("second-order convergence of continuum RecIso response", coarse/fine > 3.8 && coarse/fine < 4.5);
  numpy_reference(s);
  acoustic_pair(s);
  limits(s);
  return s.done();
}
