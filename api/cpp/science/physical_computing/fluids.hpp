// The fluids family's experiments (substrates/fluids/; ADR 0223), after the photonics adapter.
//
//   fluids.wave-tank              Fernando and Sojakka's bucket: two motors' bits read by a thresholded camera, XOR
//                                 against the camera's own heights (the linear twin) and a delay line
//   fluids.convection-cell        Rayleigh–Bénard onset and Lorenz's truncation: the Nusselt number and chaos
//   fluids.rotating-tank          a rotating annulus as two-layer quasi-geostrophic flow: its baroclinic wave's number
//   fluids.faraday                Faraday's tongues by Floquet multipliers: the onset and its subharmonic response
//   fluids.walkers                Oza, Rosales and Bush's walking droplet: the onset of walking and its speed
//   fluids.capillary-maze         a perfect maze solved by the flow in its capillaries
//   fluids.foam                   a two-dimensional foam coarsening (Potts): von Neumann's law
//   fluids.bubble-logic           bubbles in channels as an AND–OR gate
//   fluids.phillips               Phillips's hydraulic machine: the multiplier and its time constant
//   fluids.coanda                 the Coandă flip-flop of ch. 18 as a gate: retention, the bottleneck, the cost
//   fluids.channel-reservoir      the shallow channel of ch. 19 as a reservoir, against its matched twin and a delay line
//   fluids.droplet-window         the droplet junction's resistance window of ch. 19, swept
//   fluids.thermohaline           the overturning's two boxes of ch. 20: a bit written and held, hysteresis, slowing
//   fluids.rossby-observer        the Rossby co-computer of ch. 21 against interpolation of its stations
//   fluids.pore-network           Darcy flow through a pore network (ch. 22): Matheron's mean, duality, percolation
//   fluids.capillary-memory       ink-bottle pores as a memory of the last extreme level (ch. 22)
//   fluids.solitons               KdV solitons as tokens of a time-slot gate (ch. 23)
//   fluids.programmable-tank      the manuscripts' programmable tank in its four regimes
//   fluids.compiled-router        a basin's depths compiled by adjoint descent to route two frequencies
//   fluids.sill-channel           the linear sill channel's no-go for XOR, and its nonlinear rescue
//   fluids.dujiangyan             Dujiangyan's passive division of the Min River and the theorem on its floor
//   fluids.sediment-memory        a crossbar of erodible tubes written by flow and read by flow
//   fluids.wax-pixel              a wax pixel melted by the Sun
//   fluids.electrowetting-valve   a valve opened by electrowetting
//   fluids.electropermanent-latch a valve latched by an electropermanent magnet
//   fluids.hydrogel               a hydrogel valve swelling by diffusion
//   fluids.electron-fluid         the hydrodynamic electron fluid of graphene as a viscous logic element
//   fluids.polariton-ring         a polariton superfluid's ring holding a vortex as a bit
//
// The adapter computes nothing of its own: the runs are the domain's, the readouts tyche's, the floors physis's.
// fluid.hpp, the fluids' shared properties, is a base and has no experiment of its own.
#pragma once

#include "experiment.hpp"

#include <physical_computing/computer/wallplug.hpp>
#include <physical_computing/fluids/bubble_logic.hpp>
#include <physical_computing/fluids/capillary.hpp>
#include <physical_computing/fluids/channel_reservoir.hpp>
#include <physical_computing/fluids/coanda.hpp>
#include <physical_computing/fluids/convection_cell.hpp>
#include <physical_computing/fluids/droplet_window.hpp>
#include <physical_computing/fluids/dujiangyan.hpp>
#include <physical_computing/fluids/eco_valves.hpp>
#include <physical_computing/fluids/electron_fluid.hpp>
#include <physical_computing/fluids/faraday.hpp>
#include <physical_computing/fluids/foam.hpp>
#include <physical_computing/fluids/geography_compiler.hpp>
#include <physical_computing/fluids/phillips.hpp>
#include <physical_computing/fluids/porous.hpp>
#include <physical_computing/fluids/programmable_tank.hpp>
#include <physical_computing/fluids/rossby_observer.hpp>
#include <physical_computing/fluids/rotating_tank.hpp>
#include <physical_computing/fluids/solitons.hpp>
#include <physical_computing/fluids/superfluid.hpp>
#include <physical_computing/fluids/tank.hpp>
#include <physical_computing/fluids/thermohaline.hpp>
#include <physical_computing/fluids/walkers.hpp>

#include <calx/random/stream.hpp>
#include <morphe/combinatorics/shortest_paths.hpp>
#include <physis/discretisation/kirchhoff.hpp>
#include <physis/dynamics/flows.hpp>
#include <physis/units/constants.hpp>
#include <tyche/learning/readout.hpp>

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <numbers>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <physical_computing/fluids/sediment_memory.hpp>

namespace science::physical_computing {

namespace fluids_detail {

// n fair bits from a keyed stream.
inline std::vector<int> bits(std::size_t n, std::uint64_t seed, std::uint64_t stream) {
  calx::random::Stream z(seed, stream, 0, 0);
  std::vector<int> b(n);
  for (auto& v : b) v = z.uniform() < 0.5 ? 1 : 0;
  return b;
}

// The share of rows in [from, to) whose prediction has the target's sign.
inline double sign_accuracy(const std::vector<double>& yhat, const std::vector<double>& y, std::size_t from, std::size_t to) {
  std::size_t right = 0;
  for (std::size_t t = from; t < to; t++) right += (yhat[t] > 0) == (y[t] > 0);
  return static_cast<double>(right) / static_cast<double>(to - from);
}

inline calx::linalg::Rectangular matrix(const std::vector<std::vector<double>>& rows) {
  calx::linalg::Rectangular X(rows.size(), rows.empty() ? 0 : rows[0].size());
  for (std::size_t r = 0; r < rows.size(); r++)
    for (std::size_t c = 0; c < X.cols; c++) X(r, c) = rows[r][c];
  return X;
}

inline std::string num(double x) { return Json::number_text(x); }

inline Series bars(std::string id, std::string title, std::string x_label, std::string y_label, std::vector<std::string> names, std::vector<std::vector<double>> ys) {
  Series b;
  b.id = std::move(id), b.title = std::move(title), b.kind = "bars";
  const std::size_t n = ys.empty() ? 0 : ys[0].size();
  for (std::size_t i = 0; i < n; i++) b.x.push_back(static_cast<double>(i));
  b.names = std::move(names), b.ys = std::move(ys), b.x_label = std::move(x_label), b.y_label = std::move(y_label);
  return b;
}

inline Field field(std::string id, std::string title, std::string unit, std::size_t rows, std::size_t cols, std::vector<double> values,
                   std::string palette = "sequential", std::string note = "") {
  Field f;
  f.id = std::move(id), f.title = std::move(title), f.unit = std::move(unit), f.rows = rows, f.cols = cols;
  f.values = std::move(values), f.palette = std::move(palette), f.note = std::move(note);
  return f;
}

}  // namespace fluids_detail

inline void add_fluids(Catalogue& c) {
  namespace fl = ::physical_computing::fluids;
  namespace tl = ::tyche::learning;
  using fluids_detail::num;

  // ---------------------------------------------------------------------------------------------------------- tank
  {
    Experiment e;
    e.id = "fluids.wave-tank";
    e.family = "fluids", e.substrate = "wave tank", e.title = "A bucket of water computes XOR";
    e.header = "substrates/fluids/include/physical_computing/fluids/tank.hpp";
    e.model = "the damped wave equation of a shallow surface, c = √(g h), on a grid (physis::continuum::Basin), driven by two motors and read by a camera thresholded into a binary image (Fernando and Sojakka 2003)";
    e.about = "Each motor vibrates for a symbol when its random bit is 1 and rests when it is 0. A linear readout of the "
              "camera's thresholded image at the symbol's end is trained on the XOR of the bits d symbols back, and the same "
              "readout is trained on the camera's heights (the tank's linear twin: the waves themselves are linear) and on a "
              "delay line of the inputs. Only the threshold is nonlinear.";
    e.sources = {"Fernando and Sojakka 2003, Pattern recognition in a bucket, ECAL 2003, LNCS 2801, 588–597"};
    e.task = "the XOR of two motors' bits, d symbols back";
    e.profile = "fluids.wave-tank";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"symbols", "symbols", "", 800, 400, 3000, true, false, "the first 100 wash out; two thirds of the rest train"},
        {"symbol_time", "symbol time", "s", 1.0, 0.2, 2.0, false, false, "how long each motor holds its bit"},
        {"frequency", "motor frequency", "Hz", 5, 1, 8, false, false, "a motor with a bit of 1 vibrates at it; one of 0 rests"},
        {"amplitude", "motor forcing", "m/s²", 0.01, 1e-4, 1.0, false, true, "the footprint's mean forcing at the crest"},
        {"damping", "damping γ", "1/s", 2.0, 0.05, 5.0, false, true, "the amplitude's decay rate; tank.hpp's default is 0.8"},
        {"depth", "water depth", "m", 0.005, 0.002, 0.02, false, true, "sets c = √(g h)"},
        {"threshold", "camera threshold", "m", 0.0, -1e-5, 1e-5, false, false, "a pixel is 1 where the mean height stands above it"},
        {"delay", "delay d", "symbols", 0, 0, 3, true, false, "XOR of the bits d symbols back"},
        {"ridge", "readout ridge", "", 1e-6, 1e-8, 100, false, true, "the readouts' penalty, the same for every readout"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      fl::WaveTankOptions o;
      o.damping = a("damping"), o.depth = a("depth"), o.threshold = a("threshold");
      const std::size_t n = a.count("symbols"), d = a.count("delay");
      const std::uint64_t seed = a.count("seed");
      const auto bA = fluids_detail::bits(n, seed, 1), bB = fluids_detail::bits(n, seed, 2);
      fl::WaveTank tank(o);
      tank.reset(seed);
      std::vector<std::vector<double>> image, height;
      std::vector<double> u(n), y(n, 0.0);
      const double h = tank.basin().step_size(), omega = 2 * std::numbers::pi * a("frequency");
      const auto steps = std::max<std::size_t>(1, static_cast<std::size_t>(std::llround(a("symbol_time") / h)));
      for (std::size_t t = 0; t < n; t++) {
        for (std::size_t k = 0; k < steps; k++) {
          const double drive = a("amplitude") * std::sin(omega * static_cast<double>(k) * h);  // each symbol from the same phase
          tank.apply(std::vector<double>{bA[t] * drive, bB[t] * drive}, h);
        }
        image.push_back(tank.binary_image()), height.push_back(tank.read());
        u[t] = bA[t] + 2.0 * bB[t];
        if (t >= d) y[t] = (bA[t - d] ^ bB[t - d]) ? 1.0 : -1.0;
      }
      const auto X = fluids_detail::matrix(image), Xt = fluids_detail::matrix(height);
      const tl::Split split{100, 100 + (n - 100) * 2 / 3};
      const double ridge = a("ridge");
      const auto cmp = tl::compare(X, Xt, u, y, split, 6, ridge);
      const auto yhat = tl::apply_readout(tl::fit_readout(X, y, split.washout, split.train_end, ridge), X);
      const auto that = tl::apply_readout(tl::fit_readout(Xt, y, split.washout, split.train_end, ridge), Xt);
      const double acc = fluids_detail::sign_accuracy(yhat, y, split.train_end, n), acc_t = fluids_detail::sign_accuracy(that, y, split.train_end, n);
      const std::size_t pixels = o.camera_x * o.camera_y;

      Result r;
      r.summary = "Read through the threshold the tank's XOR is " + num(acc) + " right on held-out symbols, through its heights alone " + num(acc_t) + ".";
      r.values = {value("accuracy", "XOR right, binary image", acc), value("accuracy_twin", "XOR right, camera heights (linear twin)", acc_t),
                  value("nrmse", "NRMSE of the binary image's readout", cmp.system), value("twin", "NRMSE of the heights' readout", cmp.linear_twin),
                  value("line", "NRMSE of a delay line of 6 taps", cmp.delay_line), value("speed", "wave speed √(g h)", tank.wave_speed(), "m/s"),
                  value("steps", "basin steps per symbol", static_cast<double>(steps))};
      std::vector<double> t, y1, y2;
      for (std::size_t k = split.train_end; k < std::min(n, split.train_end + 80); k++) t.push_back(static_cast<double>(k)), y1.push_back(y[k]), y2.push_back(yhat[k]);
      r.series.push_back(series("xor", "held-out XOR: the target and the binary image's readout", "symbol", "", t, "y", "", {"target", "readout"}, {y1, y2}));
      r.series.push_back(fluids_detail::bars("errors", "held-out error: binary image, heights, delay line", "binary image · heights · delay line", "NRMSE", {"NRMSE"},
                                             {{cmp.system, cmp.linear_twin, cmp.delay_line}}));
      r.fields.push_back(fluids_detail::field("image", "the camera's last image, thresholded", "", o.camera_y, o.camera_x, image.back()));
      r.claims.push_back(claim("fs2003.xor", "Water read through thresholded images and a linear readout computes XOR, beyond a linear readout of the waves themselves and a delay line",
                               "Fernando and Sojakka 2003", cmp.system_wins() && acc > 0.9,
                               "XOR right " + num(acc) + " (binary image) against " + num(acc_t) + " (heights); NRMSE " + num(cmp.system) + ", " + num(cmp.linear_twin) + ", " +
                                   num(cmp.delay_line) + " (delay line)"));
      r.claims.push_back(claim("fs2003.linear", "The waves alone are linear: a linear readout of the heights cannot compute XOR (no better than three in four)",
                               "Fernando and Sojakka 2003; tank.hpp", acc_t < 0.75, "the heights' readout is right on " + num(acc_t) + " of held-out symbols"));
      oh::Workload& w = r.workload;
      w.duration = a("symbol_time");
      w.samples_in = 2, w.bits_in = 2;                       // two motors' bits
      w.samples_out = static_cast<double>(pixels), w.bits_out = static_cast<double>(pixels);  // a binary image
      w.run_error = 1 - acc;
      w.memory_bits = 32.0 * static_cast<double>(pixels);    // the readout's weights read once a symbol
      // a digital machine emulating the tank: per basin step a five-point Laplacian and the update (about 12 flops) on
      // every cell, the camera's averages, and the readout's MACs on the image
      w.digital_operations = static_cast<double>(steps) * 12.0 * static_cast<double>(o.nx * o.ny) + static_cast<double>(o.nx * o.ny) + 2.0 * static_cast<double>(pixels);
      w.digital_memory_bits = 3 * 32.0 * static_cast<double>(o.nx * o.ny);
      w.source = "fluids.wave-tank, seed " + std::to_string(seed);
      r.limits = {"a linear wave equation: no breaking, no meniscus, no surface tension", "the motors' and camera's power are not in tank.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------ convection cell
  {
    Experiment e;
    e.id = "fluids.convection-cell";
    e.family = "fluids", e.substrate = "convection cell", e.title = "A heated layer carries heat and goes chaotic";
    e.header = "substrates/fluids/include/physical_computing/fluids/convection_cell.hpp";
    e.model = "Rayleigh–Bénard onset by shooting (physis::continuum::critical_rayleigh) and Lorenz's three-mode truncation (Saltzman 1962; Lorenz 1963) mapped from the cell's Rayleigh and Prandtl numbers";
    e.about = "A layer heated from below at r times its onset carries Nu times conduction's heat. Below the convecting states' "
              "Hopf point r_H the truncation settles to steady rolls with Nu = 1 + 2(r − 1)/r; above it, it is chaotic. "
              "The run gives the onset, the Nusselt number over time and against r, and the largest Lyapunov exponent above r_H.";
    e.sources = {"Chandrasekhar 1961, Hydrodynamic and Hydromagnetic Stability", "Saltzman 1962, J. Atmos. Sci. 19, 329", "Lorenz 1963, J. Atmos. Sci. 20, 130"};
    e.task = "the heat a convecting layer carries (a phenomenon simulated)";
    e.profile = "fluids.convection-cell";
    e.rule = "none";
    e.params = {
        {"heating", "heating r = ΔT/ΔT_c", "", 5, 0.2, 60, false, false, "the temperature difference in units of the onset's"},
        {"depth", "layer depth d", "m", 0.01, 0.002, 0.05, false, true, ""},
        {"fluid", "fluid (0 water, 1 silicone oil 20 cSt)", "", 0, 0, 1, true, false, "fluid.hpp's presets"},
        {"duration", "run", "s", 3000, 100, 20000, false, true, "of the cell's time"},
        {"chaos", "chaos test at r/r_H", "", 1.3, 1.05, 3, false, false, "where the largest Lyapunov exponent is estimated"},
        {"lyapunov_time", "Lyapunov averaging time", "", 300, 50, 1000, false, false, "in the truncation's units"},
        {"seed", "seed", "", 2, 0, 1000, true, false, "signs the first disturbance"},
    };
    e.run = [](const Args& a) {
      fl::ConvectionCellOptions o;
      o.depth = a("depth");
      if (a.count("fluid") == 1) o.fluid = fl::Fluid::silicone_oil_20cSt();
      fl::ConvectionCell cell(o);
      const double dTc = cell.critical_temperature_difference(), rH = cell.hopf_r(), rr = a("heating");
      const std::uint64_t seed = a.count("seed");
      cell.reset(seed);
      std::vector<double> t, X, Nu;
      const std::size_t chunks = 200;
      for (std::size_t k = 1; k <= chunks; k++) {
        cell.apply(std::vector<double>{rr * dTc}, a("duration") / chunks);
        const auto q = cell.read();
        t.push_back(cell.time()), X.push_back(q[0]), Nu.push_back(q[3]);
      }
      const auto p = cell.lorenz();
      const double nu_fixed = rr > 1 ? physis::continuum::lorenz_nusselt(p.r - 1, p.r) : 1.0;
      // Nu against r, each from the same disturbance
      std::vector<double> rs, nus, fixed;
      for (int k = 0; k < 24; k++) {
        const double rk = 0.5 + k * (0.95 * rH - 0.5) / 23;
        fl::ConvectionCell ck(o);
        ck.reset(seed);
        ck.apply(std::vector<double>{rk * dTc}, a("duration"));
        rs.push_back(rk), nus.push_back(ck.read()[3]);
        const auto pk = ck.lorenz();
        fixed.push_back(rk > 1 ? physis::continuum::lorenz_nusselt(pk.r - 1, pk.r) : 1.0);
      }
      // the largest Lyapunov exponent above r_H, as the check estimates it
      fl::ConvectionCell cc(o);
      cc.set_heating(a("chaos") * rH * dTc);
      const auto pc = cc.lorenz();
      physis::dynamics::LyapunovOptions lo;
      lo.step = 0.005, lo.transient = 20, lo.time = a("lyapunov_time"), lo.count = 1;
      const double lambda = physis::dynamics::lyapunov_spectrum(physis::dynamics::Lorenz{pc.sigma, pc.r, pc.b}, physis::dynamics::State{1, 1, pc.r}, lo).exponents[0];

      Result r;
      r.summary = "At r = " + num(rr) + " (r_H = " + num(rH) + ") the cell carries Nu = " + num(Nu.back()) + " times conduction's heat; at " + num(a("chaos")) +
                  " r_H its largest Lyapunov exponent is " + num(lambda) + ".";
      r.values = {value("ra_c", "onset Ra_c", cell.onset().rayleigh), value("dTc", "onset ΔT_c", dTc, "K"), value("prandtl", "Prandtl number", cell.prandtl()),
                  value("r_hopf", "Hopf point r_H", rH), value("nu", "Nusselt number at the end", Nu.back()), value("nu_fixed", "1 + 2(r − 1)/r", nu_fixed),
                  value("lambda", "largest Lyapunov exponent at the chaos test", lambda, "1/τ"), value("time_scale", "the truncation's time per second", p.time_scale, "1/s")};
      r.series.push_back(series("run", "the circulation X and the Nusselt number over the run", "time", "s", t, "", "", {"X", "Nu"}, {X, Nu}));
      r.series.push_back(series("nusselt", "Nu against r: the run's end and Lorenz's convecting state", "r", "", rs, "Nu", "", {"run", "1 + 2(r − 1)/r"}, {nus, fixed}));
      const std::string src = "Chandrasekhar 1961; Lorenz 1963";
      r.claims.push_back(claim("ch1961.onset", "Between rigid plates convection begins at Ra_c = 1707.76", "Chandrasekhar 1961",
                               std::fabs(cell.onset().rayleigh - 1707.76) < 0.05, "Ra_c = " + num(cell.onset().rayleigh)));
      if (rr < 1)
        r.claims.push_back(claim("lorenz.conduction", "Below the onset the rolls die away and the layer conducts", src, std::fabs(X.back()) < 1e-6 && std::fabs(Nu.back() - 1) < 1e-6,
                                 "|X| = " + num(std::fabs(X.back())) + ", Nu = " + num(Nu.back())));
      else if (rr < rH)
        r.claims.push_back(claim("lorenz.nusselt", "Between the onset and r_H the cell settles to steady rolls carrying Nu = 1 + 2(r − 1)/r", src,
                                 std::fabs(Nu.back() - nu_fixed) < 1e-6 * nu_fixed, "Nu = " + num(Nu.back()) + " against " + num(nu_fixed)));
      else
        r.claims.push_back(undecided("lorenz.nusselt", "Between the onset and r_H the cell settles to steady rolls carrying Nu = 1 + 2(r − 1)/r", src,
                                     "the run is above r_H = " + num(rH) + ", where the rolls do not settle; Nu at the end " + num(Nu.back())));
      r.claims.push_back(claim("lorenz.chaos", "Above r_H the truncation is chaotic: its largest Lyapunov exponent is positive", "Lorenz 1963", lambda > 0.05,
                               "λ₁ = " + num(lambda) + " at r = " + num(a("chaos") * rH) + " over " + num(a("lyapunov_time")) + " units"));
      oh::Workload& w = r.workload;
      w.duration = a("duration");
      w.samples_in = 1, w.bits_in = 16;    // the heating
      w.samples_out = 1, w.bits_out = 16;  // the Nusselt number, read by thermometry
      // a digital machine integrating the same truncation: RK4 at the cell's step, about 4 × 20 flops a step
      w.digital_operations = 80.0 * a("duration") * p.time_scale / o.step;
      w.digital_memory_bits = 3 * 64;
      w.source = "fluids.convection-cell, seed " + std::to_string(seed);
      r.limits = {"three modes and two-dimensional rolls: not the turbulent flow at large r", "the heaters' and chiller's power are not in convection_cell.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // -------------------------------------------------------------------------------------------------- rotating tank
  {
    Experiment e;
    e.id = "fluids.rotating-tank";
    e.family = "fluids", e.substrate = "rotating tank", e.title = "A rotating annulus chooses its wave";
    e.header = "substrates/fluids/include/physical_computing/fluids/rotating_tank.hpp";
    e.model = "two-layer quasi-geostrophic flow in a periodic channel (physis::continuum::TwoLayerQG; Phillips 1954), the annulus's rotation, contrast, depth and gap mapped to its parameters (Hide and Mason 1975)";
    e.about = "From small noise, a baroclinic wave grows in the annulus. Linear theory names the most unstable azimuthal "
              "wavenumber; the run is followed through its linear phase and its dominant wavenumber read from the upper "
              "layer's streamfunction. Without friction no mode grows above Θ₁ = 16/(π² + (L/R)²).";
    e.sources = {"Phillips 1954, Tellus 6, 273", "Hide and Mason 1975, Adv. Phys. 24, 47", "Fultz et al. 1959, Meteorol. Monogr. 4"};
    e.task = "the baroclinic wave of a rotating annulus (a phenomenon simulated)";
    e.profile = "fluids.rotating-tank";
    e.rule = "none";
    e.params = {
        {"rotation", "rotation Ω", "rad/s", 0.5, 0.2, 2.0, false, false, ""},
        {"contrast", "temperature contrast ΔT", "K", 2, 0.2, 10, false, true, ""},
        {"ekman", "Ekman friction (0 off, 1 on)", "", 1, 0, 1, true, false, ""},
        {"grid", "grid log₂ nx", "", 6, 5, 7, true, false, "nx = 2^grid azimuthally, nx/8 (at least 8) across; the check's is 7"},
        {"efolds", "run in e-folds of the fastest growth", "", 10, 4, 12, false, false, "the check reads the wave after 12"},
        {"seed", "seed", "", 21, 0, 1000, true, false, "the first noise"},
    };
    e.run = [](const Args& a) {
      fl::RotatingTankOptions o;
      o.rotation = a("rotation"), o.temperature_difference = a("contrast"), o.ekman_drag = a.count("ekman") == 1;
      o.nx = std::size_t(1) << a.count("grid"), o.ny = std::max<std::size_t>(8, o.nx / 8);
      const fl::RotatingTank tank(o);
      const auto [m, rate] = tank.most_unstable();
      std::vector<double> ms, growth;
      for (int k = 1; k <= 12; k++) ms.push_back(k), growth.push_back(tank.growth(k));
      const std::uint64_t seed = a.count("seed");
      auto model = tank.model();
      model.perturb(1e-9, seed);
      const double horizon = rate > 0 ? a("efolds") / rate : 600.0;
      std::vector<double> t, E;
      std::size_t steps = 0;
      while (model.time() < horizon) {
        model.step(), steps++;
        if (steps % 20 == 0) t.push_back(model.time()), E.push_back(model.energy());
      }
      const int dominant = fl::RotatingTank::dominant_wavenumber(model, 1);
      // the upper symmetric transition without friction, at 0.98 and 1.02 Θ₁
      auto at_theta = [&](double theta) {
        fl::RotatingTankOptions q = o;
        q.ekman_drag = false;
        q.temperature_difference = theta * q.rotation * q.rotation * q.gap * q.gap / (fl::standard_gravity * q.fluid.thermal_expansion * q.depth);
        return fl::RotatingTank(q);
      };
      const double T1 = tank.inviscid_critical_thermal_rossby(1);
      const double below = at_theta(0.98 * T1).growth(1), above = at_theta(1.02 * T1).most_unstable().second;

      Result r;
      r.summary = rate > 0 ? "The annulus's fastest wave has m = " + std::to_string(m) + "; after " + num(a("efolds")) + " e-folds the run's dominant wavenumber is " +
                                 std::to_string(dominant) + "."
                           : "At Θ = " + num(tank.thermal_rossby()) + " no wave grows: the flow stays symmetric.";
      r.values = {value("theta", "thermal Rossby number Θ", tank.thermal_rossby()), value("taylor", "Taylor number", tank.taylor()),
                  value("m", "most unstable wavenumber", m), value("rate", "its growth rate", rate, "1/s"),
                  value("dominant", "the run's dominant wavenumber", dominant), value("theta1", "Θ₁, the upper transition", T1),
                  value("time", "run", model.time(), "s")};
      r.series.push_back(fluids_detail::bars("growth", "linear growth rate by azimuthal wavenumber m = 1…12", "m − 1", "rate (1/s)", {"σ"}, {growth}));
      if (!t.empty()) {
        auto s = series("energy", "the flow's energy over the run", "time", "s", t, "energy", "", {"E"}, {E});
        s.log_y = true;
        r.series.push_back(s);
      }
      r.fields.push_back(fluids_detail::field("psi", "the upper layer's streamfunction at the end", "", o.ny, o.nx, model.streamfunction(1), "diverging"));
      if (rate > 0)
        r.claims.push_back(claim("hm1975.wave", "From small noise the annulus takes the most unstable azimuthal wavenumber of linear theory (within 1)",
                                 "Phillips 1954; Hide and Mason 1975", std::abs(dominant - m) <= 1,
                                 "dominant " + std::to_string(dominant) + ", most unstable " + std::to_string(m) + " (rate " + num(rate) + " 1/s)"));
      else
        r.claims.push_back(undecided("hm1975.wave", "From small noise the annulus takes the most unstable azimuthal wavenumber of linear theory (within 1)",
                                     "Phillips 1954; Hide and Mason 1975", "no mode grows at Θ = " + num(tank.thermal_rossby())));
      r.claims.push_back(claim("hm1975.upper", "Without friction m = 1 grows just below Θ₁ = 16/(π² + (L/R)²) and every mode is neutral just above it",
                               "Hide and Mason 1975; rotating_tank.hpp", below > 0 && above < 1e-12,
                               "growth at 0.98 Θ₁ " + num(below) + " 1/s; largest at 1.02 Θ₁ " + num(above) + " 1/s (Θ₁ = " + num(T1) + ")"));
      oh::Workload& w = r.workload;
      w.duration = model.time();
      w.samples_in = 2, w.bits_in = 32;    // the rotation and the contrast set
      w.samples_out = 1, w.bits_out = 8;   // the dominant wavenumber read by eye or camera
      // a digital machine running the same model: per step two layers' spectral transforms and Jacobians, about
      // 60 log₂(nx ny) flops per cell
      w.digital_operations = static_cast<double>(steps) * 60.0 * std::log2(static_cast<double>(o.nx * o.ny)) * static_cast<double>(o.nx * o.ny);
      w.digital_memory_bits = 8 * 64.0 * static_cast<double>(o.nx * o.ny);
      w.source = "fluids.rotating-tank, seed " + std::to_string(seed);
      r.limits = {"two layers and a periodic channel for the annulus", "the turntable's and the baths' power are not in rotating_tank.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // -------------------------------------------------------------------------------------------------------- Faraday
  {
    Experiment e;
    e.id = "fluids.faraday";
    e.family = "fluids", e.substrate = "Faraday waves", e.title = "A shaken layer's onset of waves";
    e.header = "substrates/fluids/include/physical_computing/fluids/faraday.hpp";
    e.model = "each surface mode a damped Mathieu oscillator, ω₀² = (g k + σ k³/ρ) tanh k h, forced at Ω; tongues by Floquet multipliers (physis::dynamics::parametric_oscillator); Benjamin and Ursell 1954";
    e.about = "The tongue of instability over the wavenumber is computed mode by mode, its least threshold found, and the "
              "response just above it tested for a subharmonic multiplier. At small damping the threshold at resonance "
              "is 4γω₀/(k tanh kh).";
    e.sources = {"Benjamin and Ursell 1954, Proc. R. Soc. A 225, 505"};
    e.task = "the onset of Faraday waves (a phenomenon simulated)";
    e.profile = "fluids.faraday";
    e.rule = "none";
    e.params = {
        {"frequency", "drive frequency", "Hz", 40, 10, 150, false, true, ""},
        {"depth", "layer depth", "m", 0.01, 0.001, 0.05, false, true, ""},
        {"fluid", "fluid (0 water, 1 silicone oil 20 cSt)", "", 0, 0, 1, true, false, "fluid.hpp's presets"},
        {"damping", "damping factor", "", 1, 0.5, 4, false, false, "times the viscous rate 2νk²"},
        {"drive", "drive A/A_c", "", 1.1, 0.5, 3, false, false, "the acceleration in units of the onset's"},
        {"steps", "steps per period", "", 1500, 300, 3000, true, false, "of the Floquet integration"},
        {"sweep_time", "time of the sweep", "s", 60, 5, 600, false, true, "declared: how long a shaker takes to find the onset"},
    };
    e.run = [](const Args& a) {
      fl::FaradayOptions o;
      o.drive_frequency = 2 * std::numbers::pi * a("frequency"), o.depth = a("depth"), o.damping_factor = a("damping"), o.steps_per_period = a.count("steps");
      if (a.count("fluid") == 1) o.fluid = fl::Fluid::silicone_oil_20cSt();
      const fl::FaradayLayer layer(o);
      const double kr = layer.resonant_wavenumber();
      const auto on = layer.onset();
      const double A = a("drive") * on.acceleration, small = layer.small_damping_threshold(kr), at_kr = layer.threshold(kr);
      const bool sub = layer.subharmonic(on.wavenumber, A);
      const double mu = layer.multiplier(on.wavenumber, A);
      std::vector<double> ks, th;
      for (int i = 0; i < 25; i++) {
        const double k = kr * (0.7 + 0.6 * i / 24.0);
        ks.push_back(k), th.push_back(layer.threshold(k));
      }

      Result r;
      r.summary = "Shaken at " + num(a("frequency")) + " Hz the layer's waves begin at " + num(on.acceleration) + " m/s² with a wavelength of " + num(on.wavelength * 1e3) +
                  " mm; at " + num(a("drive")) + " times that the response is " + (sub ? "subharmonic." : "not subharmonic.");
      r.values = {value("onset", "onset acceleration", on.acceleration, "m/s²"), value("wavelength", "onset wavelength", on.wavelength, "m"),
                  value("k_res", "resonant wavenumber", kr, "1/m"), value("threshold_res", "threshold at resonance", at_kr, "m/s²"),
                  value("small", "4γω₀/(k tanh kh)", small, "m/s²"), value("multiplier", "|largest multiplier| at the drive", mu)};
      r.series.push_back(series("tongue", "the first tongue: threshold acceleration against wavenumber", "k", "1/m", ks, "threshold", "m/s²", {"A_c(k)"}, {th}));
      r.claims.push_back(claim("bu1954.threshold", "At small damping the threshold at resonance is 4γω₀/(k tanh kh) (within 5%)", "Benjamin and Ursell 1954",
                               std::fabs(at_kr / small - 1) < 0.05, "threshold " + num(at_kr) + " m/s² against " + num(small)));
      if (a("drive") > 1.0001)
        r.claims.push_back(claim("bu1954.subharmonic", "Above onset the growing response is subharmonic, at half the drive's frequency", "Benjamin and Ursell 1954", sub,
                                 "largest multiplier " + num(mu) + " at " + num(a("drive")) + " A_c"));
      else
        r.claims.push_back(claim("bu1954.stable", "Below onset the flat surface is stable: every multiplier lies within the unit circle", "Benjamin and Ursell 1954", mu <= 1,
                                 "largest multiplier " + num(mu) + " at " + num(a("drive")) + " A_c"));
      oh::Workload& w = r.workload;
      w.duration = a("sweep_time");
      w.samples_in = 1, w.bits_in = 16;    // the shaker's amplitude
      w.samples_out = 1, w.bits_out = 16;  // the onset read
      // a digital machine: the bisection's Floquet integrations (25 tongue points and the onset's search, about 50
      // multipliers each, two solutions of a 2 × 2 system over a period at 4 × 10 flops a step)
      w.digital_operations = (25.0 + 20.0) * 50.0 * 2.0 * 40.0 * a("steps");
      w.digital_memory_bits = 64 * 8;
      w.source = "fluids.faraday, deterministic";
      r.limits = {"modes taken one by one, linear: no pattern selection, no quasipatterns", "the shaker's power is not in faraday.hpp: the profile declares it"};
      return r;
    };
    c.add(std::move(e));
  }

  // -------------------------------------------------------------------------------------------------------- walkers
  {
    Experiment e;
    e.id = "fluids.walkers";
    e.family = "fluids", e.substrate = "walking droplets", e.title = "A droplet walks on its own waves";
    e.header = "substrates/fluids/include/physical_computing/fluids/walkers.hpp";
    e.model = "the stroboscopic trajectory equation of Oza, Rosales and Bush (2013), κẍ + ẋ = β ∫ J₁(|x(t) − x(s)|) e^{−(t − s)} ds, its memory cut at a declared time";
    e.about = "A droplet bouncing on a vibrated bath is pushed by the waves its past bounces left. Below β = 2 it comes to rest; "
              "above, it walks at the steady speed u = √(2β − 1 − √(1 + 4β))/√2. The run follows one walker and sweeps β.";
    e.sources = {"Oza, Rosales and Bush 2013, J. Fluid Mech. 737, 552", "Couder and Fort 2006, Phys. Rev. Lett. 97, 154101", "Andersen et al. 2015, Phys. Rev. E 92, 013006"};
    e.task = "pilot-wave dynamics of a walker (a phenomenon simulated)";
    e.profile = "fluids.walkers";
    e.rule = "none";
    e.params = {
        {"beta", "β, the wave's force", "", 4, 0.5, 8, false, false, ""},
        {"kappa", "κ, the droplet's inertia", "", 1, 0.2, 3, false, false, ""},
        {"memory", "memory kept", "", 10, 5, 30, false, false, "in the model's time; the kernel decays as e^{−t}, so 10 leaves e^{−10}"},
        {"duration", "run", "", 60, 10, 120, false, false, "in the model's time"},
        {"sweep", "points of the sweep over β", "", 5, 0, 12, true, false, "each run for 25 units of time"},
        {"time_unit", "time unit", "s", 0.5, 0.01, 10, false, true, "declared: seconds per unit of the model's time"},
    };
    e.run = [](const Args& a) {
      fl::WalkerOptions o;
      o.beta = a("beta"), o.kappa = a("kappa"), o.memory = a("memory");
      fl::Walker wk(o);
      std::vector<double> t, sp;
      const std::size_t chunks = 120;
      for (std::size_t k = 1; k <= chunks; k++) wk.run(a("duration") / chunks), t.push_back(wk.time()), sp.push_back(wk.speed());
      const double u = fl::Walker::steady_speed(o.beta);
      std::vector<double> bs, ru, theory;
      const std::size_t sweep = a.count("sweep");
      for (std::size_t i = 0; i < sweep; i++) {
        fl::WalkerOptions q = o;
        q.beta = sweep > 1 ? 1.5 + 4.5 * static_cast<double>(i) / static_cast<double>(sweep - 1) : o.beta;
        fl::Walker x(q);
        x.run(25);
        bs.push_back(q.beta), ru.push_back(x.speed()), theory.push_back(fl::Walker::steady_speed(q.beta));
      }

      Result r;
      r.summary = o.beta > 2 ? "At β = " + num(o.beta) + " the droplet walks at " + num(wk.speed()) + " against the steady speed " + num(u) + "."
                             : "At β = " + num(o.beta) + " the droplet comes to rest (speed " + num(wk.speed()) + ").";
      r.values = {value("speed", "speed at the end", wk.speed()), value("steady", "steady speed u(β)", u), value("y", "drift off the line", wk.position()[1]),
                  value("x", "distance walked", wk.position()[0])};
      r.series.push_back(series("speed", "the walker's speed over the run", "time", "", t, "speed", "", {"|v|"}, {sp}));
      if (!bs.empty()) r.series.push_back(series("onset", "speed after 25 units against β, and u(β)", "β", "", bs, "speed", "", {"run", "u(β)"}, {ru, theory}));
      if (o.beta > 2)
        r.claims.push_back(claim("orb2013.speed", "Above β = 2 a walker settles at u = √(2β − 1 − √(1 + 4β))/√2 (within 1.5%)", "Oza, Rosales and Bush 2013",
                                 std::fabs(wk.speed() / u - 1) < 0.015, "speed " + num(wk.speed()) + " against " + num(u)));
      else
        r.claims.push_back(claim("orb2013.rest", "At or below β = 2 a walker comes to rest", "Oza, Rosales and Bush 2013", wk.speed() < 1e-3, "speed " + num(wk.speed())));
      oh::Workload& w = r.workload;
      w.duration = a("duration") * a("time_unit");
      w.samples_in = 1, w.bits_in = 16;   // the bath's forcing (β)
      w.samples_out = 2, w.bits_out = 32; // the walker's velocity, tracked by camera
      // a digital machine: the path integral over the memory at every step, about 20 flops per stored point
      const double steps = a("duration") / o.step, stored = a("memory") / o.step;
      w.digital_operations = 20.0 * steps * stored;
      w.digital_memory_bits = 2 * 64.0 * stored;
      w.source = "fluids.walkers, deterministic";
      r.limits = {"the stroboscopic model: the vertical bouncing averaged out", "its interference not taken as shown (Andersen et al. 2015)",
                  "the shaker's power is not in walkers.hpp: the profile declares it"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------ capillary maze
  {
    Experiment e;
    e.id = "fluids.capillary-maze";
    e.family = "fluids", e.substrate = "capillary network", e.title = "Flow solves a maze";
    e.header = "substrates/fluids/include/physical_computing/fluids/capillary.hpp";
    e.model = "Hagen–Poiseuille conductances πr⁴/(8μL) in a Kirchhoff network (physis::discretisation), a perfect maze by randomised depth-first search; Fuerstman et al. 2003";
    e.about = "A pressure across a perfect maze drives flow only along its solution: a dead end cannot conserve a non-zero "
              "flow. The flowing tubes are compared with the shortest path found by morphe's Dijkstra, and the flow with "
              "Δp g / (the path's length).";
    e.sources = {"Fuerstman et al. 2003, Langmuir 19, 4714", "Washburn 1921, Phys. Rev. 17, 273"};
    e.task = "the solution of a perfect maze";
    e.profile = "fluids.capillary-maze";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"width", "maze width", "cells", 12, 3, 60, true, false, ""},
        {"height", "maze height", "cells", 12, 3, 60, true, false, ""},
        {"pressure", "pressure across", "Pa", 100, 1, 10000, false, true, ""},
        {"radius", "tube radius", "m", 1e-4, 1e-5, 5e-4, false, true, ""},
        {"length", "tube length", "m", 2e-3, 5e-4, 1e-2, false, true, ""},
        {"seed", "seed", "", 7, 0, 1000, true, false, "the maze"},
    };
    e.run = [](const Args& a) {
      const std::size_t W = a.count("width"), H = a.count("height"), n = W * H;
      const std::uint64_t seed = a.count("seed");
      const auto maze = fl::CapillaryNetwork::maze(W, H, seed, a("radius"), a("length"));
      const double dp = a("pressure");
      const auto sol = maze.flow(0, n - 1, dp);
      auto flowing = maze.flowing(sol);
      morphe::combinatorics::WeightedAdjacency adj(n);
      for (std::size_t k = 0; k < maze.tubes().size(); k++) {
        const auto& tb = maze.tubes()[k];
        adj[tb.a].push_back({tb.b, tb.length}), adj[tb.b].push_back({tb.a, tb.length});
      }
      const auto sp = morphe::combinatorics::dijkstra(adj, 0);
      const auto path_v = sp.path_to(n - 1);
      std::vector<std::size_t> path;
      for (std::size_t i = 1; i < path_v.size(); i++)
        for (std::size_t k = 0; k < maze.tubes().size(); k++) {
          const auto& tb = maze.tubes()[k];
          if ((tb.a == path_v[i - 1] && tb.b == path_v[i]) || (tb.b == path_v[i - 1] && tb.a == path_v[i])) path.push_back(k);
        }
      std::sort(path.begin(), path.end()), std::sort(flowing.begin(), flowing.end());
      const double g = maze.conductances().edges[0].conductance;
      double q = 0;
      for (double f : sol.flow) q = std::max(q, std::fabs(f));
      const double q_expected = dp * g / static_cast<double>(path.size());
      const double volume = std::numbers::pi * a("radius") * a("radius") * a("length") * static_cast<double>(path.size());
      const double transit = volume / q;
      // the flowing tubes drawn on the cells: 1 where a cell lies on a flowing tube
      std::vector<double> lit(n, 0.0);
      for (auto k : flowing) lit[maze.tubes()[k].a] = 1, lit[maze.tubes()[k].b] = 1;

      Result r;
      r.summary = "Of the maze's " + std::to_string(maze.tubes().size()) + " tubes, " + std::to_string(flowing.size()) + " carry flow" +
                  (flowing == path ? ": exactly its solution." : ", which is not its solution.");
      r.values = {value("tubes", "tubes", static_cast<double>(maze.tubes().size())), value("flowing", "tubes that carry flow", static_cast<double>(flowing.size())),
                  value("path", "tubes on the shortest path", static_cast<double>(path.size())), value("flow", "flow through the path", q, "m³/s"),
                  value("power", "power dissipated", sol.dissipation, "W"), value("transit", "time to sweep the path once", transit, "s")};
      r.fields.push_back(fluids_detail::field("solution", "the cells the flow passes through", "", H, W, lit));
      r.claims.push_back(claim("f2003.maze", "In a perfect maze the tubes that carry flow are exactly its solution", "Fuerstman et al. 2003", flowing == path,
                               std::to_string(flowing.size()) + " flowing tubes, a shortest path of " + std::to_string(path.size())));
      r.claims.push_back(claim("f2003.flow", "The flow along the solution is Δp g/(its number of tubes) (relative 10⁻⁸)", "capillary.hpp; Hagen–Poiseuille",
                               std::fabs(q / q_expected - 1) < 1e-8, "flow " + num(q) + " m³/s against " + num(q_expected)));
      oh::Workload& w = r.workload;
      w.duration = transit;                         // a dye front sweeps the solution once
      w.core_energy = sol.dissipation * transit;    // the viscous loss while it does
      w.samples_in = 1, w.bits_in = 16;             // the pressure set
      w.samples_out = static_cast<double>(maze.tubes().size()), w.bits_out = static_cast<double>(maze.tubes().size());  // each tube read: dyed or not
      // a digital machine solving the same maze: a search visiting each cell and tube once, about 10 operations each
      w.digital_operations = 10.0 * static_cast<double>(n + maze.tubes().size());
      w.digital_memory_bits = 64.0 * static_cast<double>(n + 2 * maze.tubes().size());
      w.source = "fluids.capillary-maze, seed " + std::to_string(seed);
      r.limits = {"steady Stokes flow: no filling front, no wetting dynamics", "the maze is moulded for each problem; its fabrication is the profile's"};
      return r;
    };
    c.add(std::move(e));
  }

  // ----------------------------------------------------------------------------------------------------------- foam
  {
    Experiment e;
    e.id = "fluids.foam";
    e.family = "fluids", e.substrate = "foam", e.title = "A foam coarsens by von Neumann's law";
    e.header = "substrates/fluids/include/physical_computing/fluids/foam.hpp";
    e.model = "two-dimensional coarsening by a large-Q Potts model (physis::statistical_mechanics; Glazier, Anderson and Grest 1990) from a Voronoi start";
    e.about = "Cells of fewer than six sides shrink and of more grow, at a rate proportional to n − 6 (von Neumann 1952). The "
              "run measures each class's mean rate of change of area between two times and the mean area's growth.";
    e.sources = {"von Neumann 1952, in Metal Interfaces, ASM, 108–110", "Glazier, Anderson and Grest 1990, Philos. Mag. B 62, 615"};
    e.task = "the coarsening of a foam (a phenomenon simulated)";
    e.profile = "fluids.foam";
    e.rule = "none";
    e.params = {
        {"size", "lattice side", "sites", 96, 48, 160, true, false, ""},
        {"cells", "cells at the start", "", 300, 50, 800, true, false, ""},
        {"temperature", "Potts temperature", "", 0.3, 0.05, 1.0, false, false, ""},
        {"first", "sweeps before the measure", "", 30, 5, 200, true, false, ""},
        {"measure", "sweeps measured over", "", 60, 10, 200, true, false, ""},
        {"sweep_time", "time per sweep", "s", 60, 1, 3600, false, true, "declared: a real foam's time per Monte Carlo sweep"},
        {"seed", "seed", "", 4, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      fl::FoamOptions o;
      o.size = a.count("size"), o.cells = a.count("cells"), o.temperature = a("temperature"), o.seed = a.count("seed");
      fl::Foam foam(o);
      const double a0 = foam.mean_area();
      std::vector<double> sw{0}, area{a0};
      const std::size_t first = a.count("first"), measure = a.count("measure");
      for (std::size_t k = 0; k < first; k += 5) foam.coarsen(std::min<std::size_t>(5, first - k)), sw.push_back(static_cast<double>(foam.sweeps())), area.push_back(foam.mean_area());
      const auto before = foam.cells();
      for (std::size_t k = 0; k < measure; k += 5) foam.coarsen(std::min<std::size_t>(5, measure - k)), sw.push_back(static_cast<double>(foam.sweeps())), area.push_back(foam.mean_area());
      const auto after = foam.cells();
      const auto rates = fl::Foam::area_rates(before, after, static_cast<double>(measure));
      double few = 0, many = 0, sx = 0, sy = 0, sxx = 0, sxy = 0, sws = 0;
      std::size_t nf = 0, nm = 0;
      std::vector<double> ns, rs;
      for (const auto& [n, rc] : rates) {
        if (n <= 4) few += rc.first * rc.second, nf += rc.second;
        if (n >= 8) many += rc.first * rc.second, nm += rc.second;
        if (rc.second >= 10) {
          const double x = static_cast<double>(n), wt = static_cast<double>(rc.second);
          sws += wt, sx += wt * x, sy += wt * rc.first, sxx += wt * x * x, sxy += wt * x * rc.first;
          ns.push_back(x), rs.push_back(rc.first);
        }
      }
      const double slope = (sws * sxy - sx * sy) / (sws * sxx - sx * sx), zero = -((sy - slope * sx) / sws) / slope;
      std::vector<double> sides(o.size * o.size, 0.0);
      for (std::size_t i = 0; i < sides.size(); i++) {
        const auto it = after.find(foam.lattice().state(i));
        sides[i] = it == after.end() ? 0.0 : static_cast<double>(it->second.sides);
      }

      Result r;
      r.summary = "Over " + std::to_string(measure) + " sweeps the foam's rate of change of area rises with the number of sides and crosses zero at " + num(zero) + " sides.";
      r.values = {value("cells_start", "cells at the start", static_cast<double>(before.size())), value("cells_end", "cells at the end", static_cast<double>(after.size())),
                  value("zero", "sides where the rate crosses zero", zero), value("slope", "rate per side", slope, "sites²/sweep"),
                  value("few", "mean rate, n ≤ 4", nf ? few / nf : 0.0, "sites²/sweep"), value("many", "mean rate, n ≥ 8", nm ? many / nm : 0.0, "sites²/sweep"),
                  value("growth", "mean area, end over start", foam.mean_area() / a0)};
      r.series.push_back(fluids_detail::bars("rates", "mean dA/dt by number of sides (classes of 10 cells or more)", "classes in order of n", "dA/dt (sites²/sweep)", {"dA/dt"}, {rs}));
      r.series.push_back(series("area", "the mean cell area over the sweeps", "sweep", "", sw, "mean area", "sites²", {"⟨A⟩"}, {area}));
      r.fields.push_back(fluids_detail::field("sides", "each site coloured by its cell's number of sides", "sides", o.size, o.size, sides));
      r.claims.push_back(claim("vn1952.sign", "Cells of at most four sides shrink and of at least eight grow", "von Neumann 1952", nf > 0 && nm > 0 && few / nf < 0 && many / nm > 0,
                               "mean rates " + num(nf ? few / nf : 0.0) + " (n ≤ 4, " + std::to_string(nf) + " cells) and " + num(nm ? many / nm : 0.0) + " (n ≥ 8, " + std::to_string(nm) + " cells)"));
      r.claims.push_back(claim("vn1952.six", "The rate is proportional to n − 6: it rises with n and crosses zero at six sides (within one)", "von Neumann 1952",
                               slope > 0 && std::fabs(zero - 6) < 1, "slope " + num(slope) + ", zero at " + num(zero) + " sides"));
      oh::Workload& w = r.workload;
      const double total = static_cast<double>(first + measure);
      w.duration = total * a("sweep_time");
      w.samples_out = 2.0 * static_cast<double>(o.size * o.size), w.bits_out = 16.0 * static_cast<double>(o.size * o.size);  // two images of the foam
      // a digital machine running the same Potts model: per sweep each site's flip attempt, about 30 operations
      w.digital_operations = 30.0 * total * static_cast<double>(o.size * o.size);
      w.digital_memory_bits = 32.0 * static_cast<double>(o.size * o.size);
      w.source = "fluids.foam, seed " + std::to_string(o.seed);
      r.limits = {"a lattice model of a dry foam: no drainage, no film rupture", "the time per sweep is declared, not derived"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------------- bubble logic
  {
    Experiment e;
    e.id = "fluids.bubble-logic";
    e.family = "fluids", e.substrate = "bubble logic", e.title = "Bubbles in channels make an AND–OR gate";
    e.header = "substrates/fluids/include/physical_computing/fluids/bubble_logic.hpp";
    e.model = "channels as a Kirchhoff network, bubbles as added resistances that follow the stronger stream at a junction (provisional; Prakash and Gershenfeld 2007)";
    e.about = "A bubble entering at A or B reaches the junction J and follows the stronger stream, to OR; two bubbles together "
              "raise OR's resistance so that the second takes the AND outlet. The four input pairs are run, the bubbles "
              "counted at each outlet, and the power dissipated integrated over the run.";
    e.sources = {"Prakash and Gershenfeld 2007, Science 315, 832"};
    e.task = "AND and OR of two bits";
    e.profile = "fluids.bubble-logic";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"pressure", "inlet pressure", "Pa", 1000, 100, 10000, false, true, ""},
        {"bubble", "bubble resistance", "R", 0.8, 0.2, 3, false, false, "in units of a channel's resistance R = 10¹² Pa s/m³"},
        {"and_branch", "AND branch resistance", "R", 1.5, 1.05, 4, false, false, "the OR branch has R"},
        {"duration", "run", "s", 10, 1, 30, false, false, ""},
        {"dt", "time step", "s", 1e-3, 1e-4, 1e-2, false, true, ""},
    };
    e.run = [](const Args& a) {
      const double R = 1e12;
      const std::vector<fl::Channel> ch{{0, 2, R, 1e-3, 1e-8}, {1, 2, R, 1e-3, 1e-8}, {2, 3, 1.0 * R, 1e-3, 1e-8}, {2, 4, a("and_branch") * R, 1e-3, 1e-8}};
      const double p = a("pressure"), dt = a("dt");
      const auto steps = static_cast<std::size_t>(std::llround(a("duration") / dt));
      std::vector<double> and_out, or_out, energy;
      bool table = true, conserved = true;
      for (int k = 0; k < 4; k++) {
        const bool x = k & 1, y = k & 2;
        fl::BubbleCircuit g(5, ch, {{0, p}, {1, p}, {3, 0.0}, {4, 0.0}}, a("bubble") * R);
        if (x) g.inject(0, 0);
        if (y) g.inject(1, 1);
        double E = 0;
        for (std::size_t s = 0; s < steps; s++) E += g.flows().dissipation * dt, g.step(dt);
        and_out.push_back(static_cast<double>(g.exits(4))), or_out.push_back(static_cast<double>(g.exits(3))), energy.push_back(E);
        const std::size_t want_and = (x && y) ? 1 : 0, want_or = (x || y) ? 1 : 0;
        table = table && g.exits(4) == want_and && g.exits(3) == want_or;
        conserved = conserved && g.injected() == g.exited() + g.in_flight();
      }
      double mean_e = 0;
      for (double v : energy) mean_e += v / 4;

      Result r;
      r.summary = table ? "The four input pairs give AND and OR at the two outlets, every bubble accounted for." : "The circuit does not give AND and OR on every input pair.";
      r.values = {value("table", "truth table right (1) or not (0)", table ? 1.0 : 0.0), value("energy", "mean energy dissipated per evaluation", mean_e, "J"),
                  value("power", "mean power", mean_e / a("duration"), "W"), value("and11", "AND outlet at (1, 1)", and_out[3]), value("or11", "OR outlet at (1, 1)", or_out[3])};
      r.series.push_back(fluids_detail::bars("outlets", "bubbles at each outlet for (A, B) = (0,0), (1,0), (0,1), (1,1)", "input pair", "bubbles", {"AND", "OR"}, {and_out, or_out}));
      r.claims.push_back(claim("pg2007.gate", "One junction makes AND and OR of two bubble streams", "Prakash and Gershenfeld 2007", table,
                               "AND outlet " + num(and_out[0]) + num(and_out[1]) + num(and_out[2]) + num(and_out[3]) + ", OR outlet " + num(or_out[0]) + num(or_out[1]) + num(or_out[2]) + num(or_out[3])));
      r.claims.push_back(claim("pg2007.conserved", "Bubbles are conserved: every bubble injected leaves or is still in flight", "Prakash and Gershenfeld 2007; bubble_logic.hpp", conserved,
                               conserved ? "every run balances" : "a run loses or gains a bubble"));
      oh::Workload& w = r.workload;
      w.duration = a("duration");
      w.core_energy = mean_e;              // the carrier's viscous dissipation while the bubbles pass
      w.samples_in = 2, w.bits_in = 2;     // two bubbles or none
      w.samples_out = 2, w.bits_out = 2;   // two outlets counted
      w.erased_bits = 0.5;                 // (a, b) ↦ (a ∧ b, a ∨ b): 2 bits in, 1.5 bits out for fair inputs
      w.success = table ? 1.0 : 0.0;
      w.digital_operations = 2;            // an AND and an OR
      w.digital_memory_bits = 4;
      w.source = "fluids.bubble-logic, deterministic";
      r.limits = {"bubbles as points of fixed resistance: no break-up or coalescence", "the junction rule is a model, not a solved two-phase flow"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------------- Phillips
  {
    Experiment e;
    e.id = "fluids.phillips";
    e.family = "fluids", e.substrate = "Phillips's hydraulic machine", e.title = "Water computes the Keynesian multiplier";
    e.header = "substrates/fluids/include/physical_computing/fluids/phillips.hpp";
    e.model = "a tank, a linear valve and a return of the share c, conjugate to the income–expenditure model (Phillips 1950), integrated exactly";
    e.about = "Injections I flow into a tank whose valve lets out income Y = h/R; a share c returns as consumption. The level "
              "settles where Y = I/(1 − c), the multiplier, with time constant AR/(1 − c). The run steps the injections and "
              "reads the income.";
    e.sources = {"Phillips 1950, Economica 17, 283"};
    e.task = "the income an injection sustains (an analogue of a model)";
    e.profile = "fluids.phillips";
    e.rule = "none";
    e.params = {
        {"injection", "injections I", "m³/s", 1e-4, 1e-6, 1e-3, false, true, ""},
        {"propensity", "propensity to consume c", "", 0.75, 0, 0.95, false, false, ""},
        {"area", "tank area A", "m²", 0.05, 0.01, 0.5, false, true, ""},
        {"resistance", "valve resistance R", "s/m²", 2e3, 200, 2e4, false, true, ""},
        {"duration", "run in time constants", "", 5, 1, 20, false, false, ""},
    };
    e.run = [](const Args& a) {
      fl::PhillipsOptions o;
      o.area = a("area"), o.resistance = a("resistance"), o.propensity = a("propensity");
      fl::PhillipsMachine m(o);
      m.reset(0);
      const double tau = m.time_constant(), T = a("duration") * tau, I = a("injection");
      const std::size_t N = 200;
      std::vector<double> t{0}, Y{0}, C{0};
      double E = 0;
      const auto water = fl::Fluid::water();
      for (std::size_t k = 1; k <= N; k++) {
        const double h0 = m.level(), q0 = m.income();
        m.apply(std::vector<double>{I}, T / N);
        const auto q = m.read();
        E += 0.5 * (water.density * fl::standard_gravity * (h0 * q0 + q[2] * q[0])) * (T / N);  // ρ g h Q through the valve, trapezoid
        t.push_back(m.time()), Y.push_back(q[0]), C.push_back(q[1]);
      }
      const double Ys = m.steady_income(I), expected_end = Ys * (1 - std::exp(-T / tau));
      // the time to reach 1 − 1/e of the steady income, read from the run
      double t63 = -1;
      for (std::size_t k = 1; k < t.size(); k++)
        if (Y[k - 1] < (1 - std::exp(-1.0)) * Ys && Y[k] >= (1 - std::exp(-1.0)) * Ys) t63 = t[k - 1] + (t[k] - t[k - 1]) * ((1 - std::exp(-1.0)) * Ys - Y[k - 1]) / (Y[k] - Y[k - 1]);

      Result r;
      r.summary = "An injection of " + num(I) + " m³/s sustains an income of " + num(Y.back()) + " m³/s, " + num(Y.back() / I) + " times it, reached with a time constant of " + num(tau) + " s.";
      r.values = {value("income", "income at the end", Y.back(), "m³/s"), value("steady", "I/(1 − c)", Ys, "m³/s"), value("multiplier", "income / injections", Y.back() / I),
                  value("tau", "time constant AR/(1 − c)", tau, "s"), value("t63", "time to 1 − 1/e of the steady income", t63, "s"),
                  value("level", "level at the end", m.level(), "m"), value("energy", "energy lost through the valve", E, "J")};
      r.series.push_back(series("income", "income and consumption after the injections begin", "time", "s", t, "flow", "m³/s", {"income Y", "consumption cY"}, {Y, C}));
      r.claims.push_back(claim("p1950.multiplier", "The machine settles at the income I/(1 − c): the multiplier", "Phillips 1950",
                               std::fabs(Y.back() / expected_end - 1) < 1e-9, "income " + num(Y.back()) + " against " + num(expected_end) + " after " + num(a("duration")) + " time constants"));
      r.claims.push_back(claim("p1950.tau", "It approaches it with the time constant AR/(1 − c) (within 1%)", "Phillips 1950; phillips.hpp", t63 > 0 && std::fabs(t63 / tau - 1) < 0.01,
                               "1 − 1/e reached at " + num(t63) + " s against τ = " + num(tau) + " s"));
      oh::Workload& w = r.workload;
      w.duration = T;
      w.core_energy = E;                       // the water's potential energy lost through the valve; its pumping back is the drive
      w.samples_in = 1, w.bits_in = 16;        // the injection set
      w.samples_out = static_cast<double>(N), w.bits_out = 16.0 * static_cast<double>(N);  // the income read N times
      // a digital machine computing the same: the exact exponential update per sample, about 6 flops
      w.digital_operations = 6.0 * static_cast<double>(N);
      w.digital_memory_bits = 3 * 64;
      w.source = "fluids.phillips, deterministic";
      r.limits = {"the monetary sector, lags and cams left out", "a linear valve"};
      return r;
    };
    c.add(std::move(e));
  }
  // --------------------------------------------------------------------------------------------------------- Coandă
  {
    Experiment e;
    e.id = "fluids.coanda";
    e.family = "fluids", e.substrate = "Coandă flip-flop", e.title = "A jet's wall is a gate";
    e.header = "substrates/fluids/include/physical_computing/fluids/coanda.hpp";
    e.model = "the supercritical pitchfork normal form of a jet's deflection, dθ/dt = aθ − γθ³ + u + h + ξ, with ch. 18's EC2 coefficients (Re_c = 120, μ = 0.015, γ = 2.5, Re = 260); RK4, or Euler–Maruyama with noise";
    e.about = "A chamber biased toward one wall holds the jet there; inputs that together push past the threshold |h| + u_snap "
              "carry it to the other wall, and it returns when they stop. Each input at more than the threshold makes OR "
              "(and NOR at the other outlet); each below it with the pair above makes AND (and NAND). The four rows are "
              "run with noise over many trials; the chapter's retention time, bottleneck law and cost are tested beside.";
    e.sources = {"Huang 2026, Emerging Computing for Climate Changes, ch. 18 and its EC2 suite", "Kramers 1940, Physica 7, 284", "Strogatz 2015, Nonlinear Dynamics and Chaos, §4.3"};
    e.task = "OR/NOR or AND/NAND of two bits";
    e.profile = "fluids.coanda";
    e.rule = "success";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"reynolds", "Reynolds number", "", 260, 125, 400, false, false, "the jet bends above Re_c = 120"},
        {"level", "each input / threshold", "", 1.2, 0.3, 2.0, false, false, "above 1: OR; between 1/2 and 1: AND"},
        {"bias", "walls' bias h", "u_snap", -1.5, -3, -1.05, false, false, "toward the resting wall, in units of u_snap"},
        {"barrier_ratio", "barrier over noise ΔV/D", "", 40, 2, 100, false, true, "the noise's intensity D = ΔV/(this)"},
        {"trials", "trials of each row", "", 20, 1, 200, true, false, ""},
        {"hold", "inputs held", "", 30, 5, 100, false, false, "in the normal form's time, then released as long"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      using CF = fl::CoandaFlipFlop;
      CF::Parameters p;
      p.reynolds = a("reynolds");
      const CF unbiased(p);
      const double us = unbiased.snap_control(), dV = unbiased.barrier();
      p.noise = dV / a("barrier_ratio"), p.bias = a("bias") * us;
      CF g(p);
      const double th = g.threshold(), level = a("level");
      const std::size_t trials = a.count("trials");
      const std::uint64_t seed = a.count("seed");
      const bool is_or = level > 1, is_and = !is_or && 2 * level > 1;
      std::size_t right = 0, total = 0;
      std::vector<double> share(4, 0.0);
      for (int row = 0; row < 4; row++) {
        const int x = row & 1, y = (row >> 1) & 1;
        const bool want = is_or ? (x || y) : (x && y);
        for (std::size_t k = 0; k < trials; k++) {
          g.reset(seed * 100003 + k * 4 + static_cast<std::size_t>(row));
          g.set_angle(g.equilibria(0).front());
          g.run(level * th * (x + y), a("hold"));
          const bool under = g.wall() == 1;
          g.run(0, a("hold"));
          const bool back = g.wall() == -1;
          share[row] += under ? 1.0 / static_cast<double>(trials) : 0.0;
          right += (under == want && back) ? 1 : 0, total++;
        }
      }
      const double success = static_cast<double>(right) / static_cast<double>(total);
      // the chapter's retention time against the exact mean time to flip, in the unbiased chamber at the same noise
      CF::Parameters q = p;
      q.bias = 0;
      const CF latch(q);
      const double ws = latch.wall_angle(), exact = latch.mean_passage_time(ws, -ws);
      const double monograph_ret = std::numbers::pi / (std::sqrt(2.0) * latch.growth()) * std::exp(dV / q.noise);
      // the bottleneck law at the chapter's overdrive of 0.4 u_snap
      const double law = unbiased.bottleneck_time(0.4 * us), pulse = unbiased.pulse_time(-(1.4 * us), +1);
      // cost, the Landauer ratio at 298 K, and the wall plug of 20 gates on a blower of efficiency 0.1 against a 5 W loop
      const double E = unbiased.switching_energy(), ratio = unbiased.landauer_ratio(298);
      const double hour = 3600;
      auto plug = unbiased.wallplug(20, 0.10, hour, "the monograph's micro-blower efficiency 0.10 (ch. 18)");
      ::physical_computing::computer::WallPlugAccount loop;
      loop.add({"microcontroller, sensors, ADC and valve", ::physical_computing::computer::Boundary::core, 5.0 * hour, ::physical_computing::computer::Basis::declared,
                "the monograph's 5 W electromechanical loop (ch. 18)"});
      const double adv = ::physical_computing::computer::advantage(plug, loop, 0.04, 1.0).ratio;
      const std::string gate = is_or ? "OR/NOR" : (is_and ? "AND/NAND" : "nothing");

      Result r;
      r.summary = "With each input at " + num(level) + " of the threshold the biased chamber computes " + gate + " right in " + num(success) + " of " +
                  std::to_string(total) + " trials; the exact mean time to flip is " + num(exact / monograph_ret) + " times the chapter's retention time.";
      r.values = {value("success", "rows right and back at rest", success), value("u_snap", "fold control u_snap", us), value("barrier", "barrier ΔV", dV),
                  value("threshold", "gate threshold |h| + u_snap", th), value("flip", "exact mean time to flip", exact), value("tau_ret", "the chapter's τ_ret", monograph_ret),
                  value("energy", "a switch Q ΔP τ_sw", E, "J", "ch. 18's declared EC2 figures"), value("advantage", "wall-plug advantage over a 5 W loop", adv)};
      r.series.push_back(fluids_detail::bars("rows", "the share of trials ending under the far wall, for (x, y) = (0,0), (1,0), (0,1), (1,1)", "input pair", "share", {"switched"}, {share}));
      std::vector<double> rs, us_, dvs;
      for (int k = 0; k < 20; k++) {
        CF::Parameters z;
        z.reynolds = 125 + k * 14.0;
        const CF f(z);
        rs.push_back(z.reynolds), us_.push_back(f.snap_control()), dvs.push_back(f.barrier());
      }
      r.series.push_back(series("table", "the fold control and the barrier against the Reynolds number", "Re", "", rs, "", "", {"u_snap", "ΔV"}, {us_, dvs}));
      const std::string src = "Huang 2026, ch. 18";
      if (is_or || is_and)
        r.claims.push_back(claim("ch18.gate", "A biased chamber is a threshold gate: inputs past |h| + u_snap together switch it (" + gate + "), and it returns when they stop", src,
                                 success >= 0.99, "right and back at rest in " + num(success) + " of " + std::to_string(total) + " trials at ΔV/D = " + num(a("barrier_ratio"))));
      else
        r.claims.push_back(undecided("ch18.gate", "A biased chamber is a threshold gate: inputs past |h| + u_snap together switch it, and it returns when they stop", src,
                                     "each input at " + num(level) + " of the threshold: even the pair stays below it, so the chamber never switches"));
      r.claims.push_back(claim("ch18.retention", "A wall holds for τ_ret = π/(√2 a) e^{ΔV/D} on average (within 10%)", src, std::fabs(exact / monograph_ret - 1) < 0.1,
                               "the exact mean first-passage time is " + num(exact) + " against τ_ret = " + num(monograph_ret) + " (ratio " + num(exact / monograph_ret) + ")"));
      r.claims.push_back(claim("ch18.bottleneck", "At an overdrive of 0.4 u_snap the bottleneck law gives the least pulse that switches (within 10%)", src,
                               std::fabs(law / pulse - 1) < 0.1, "law " + num(law) + " against the exact pulse " + num(pulse) + " (ratio " + num(law / pulse) + ")"));
      r.claims.push_back(claim("ch18.landauer", "A switch costs 7.0e15 times Landauer's bound at 298 K (within 1%)", src, std::fabs(ratio / 7.0e15 - 1) < 0.01,
                               "Q ΔP τ_sw = " + num(E) + " J is " + num(ratio) + " times k_B T ln 2"));
      r.claims.push_back(claim("ch18.cmos", "A switch costs about 10⁷ times a CMOS inverter (within a factor of ten)", src, E / 1e-14 < 1e8 && E / 1e-15 > 1e6,
                               "against an inverter of 1–10 fJ (the check's figure) a switch costs " + num(E / 1e-14) + " to " + num(E / 1e-15) + " times as much"));
      r.claims.push_back(claim("ch18.wallplug", "Twenty gates on a blower of efficiency 0.1 draw a fiftieth of a 5 W electromechanical loop", src, std::fabs(adv / 50 - 1) < 1e-6,
                               "advantage " + num(adv) + " within the declared figures; the blower is " + num(1 - plug.core_share()) + " of the gates' total"));
      oh::Workload& w = r.workload;
      w.duration = p.switching_time;          // ch. 18's declared τ_sw: the gate's decision
      w.core_energy = E;                      // the supply jets' hydraulic work over τ_sw (ch. 18, EC2)
      w.samples_in = 2, w.bits_in = 2;
      w.samples_out = 1, w.bits_out = 1;      // the outlet the jet leaves by (its complement at the other)
      w.erased_bits = 2 - (-0.25 * std::log2(0.25) - 0.75 * std::log2(0.75));  // OR or AND of fair bits: 2 bits in, H(3/4) out
      w.success = success > 0 ? success : 0.5 / static_cast<double>(total);
      w.digital_operations = 1;               // one OR or AND
      w.digital_memory_bits = 3;
      w.source = "fluids.coanda, seed " + std::to_string(seed);
      r.limits = {"a normal form valid near Re_c; no geometry, acoustic delay or loading by the gates downstream", "the hydraulic figures and the blower's efficiency are ch. 18's declared ones"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---------------------------------------------------------------------------------------------- channel reservoir
  {
    Experiment e;
    e.id = "fluids.channel-reservoir";
    e.family = "fluids", e.substrate = "shallow channel reservoir", e.title = "A flume as a reservoir";
    e.header = "substrates/fluids/include/physical_computing/fluids/channel_reservoir.hpp";
    e.model = "the one-dimensional Saint-Venant equations with quadratic friction (physis::continuum::SaintVenant1D, HLL fluxes), driven by the upstream level and read by a gauge per cell; its linear twin's drag matched by Lorentz's equivalent linearisation";
    e.about = "The level imposed at one end of a 10 m flume drives waves read by 32 gauges, and a linear readout is fitted to "
              "a task: ch. 19's EC2 target, NARMA10, or the product u(k−1)u(k−3) that no linear readout can read. The same "
              "readout on the channel's linear twin (at the matched drag and at the best of a grid) and on a delay line says "
              "whether the channel computes.";
    e.sources = {"Huang 2026, ch. 19 and its EC2 suite", "Lorentz 1926, Verslag Staatscommissie Zuiderzee", "Jaeger 2002, GMD Report 152"};
    e.task = "EC2's target, NARMA10 or a product, one step ahead";
    e.profile = "fluids.channel-reservoir";
    e.rule = "none";
    e.params = {
        {"task", "task (0 EC2, 1 NARMA10, 2 product)", "", 0, 0, 2, true, false, "NARMA10 and the product run on the slow channel, a sample of 0.1 s"},
        {"samples", "samples", "", 3000, 800, 6000, true, false, "EC2 washes out a fifth and trains to two thirds; the others a twentieth and three quarters"},
        {"scale", "input scale", "", 1, 0.25, 2.5, false, false, "times the task's levels (EC2 about ±0.16 m, the others ±0.1 m)"},
        {"friction", "bed friction C_f", "", 0.45, 0.05, 2, false, true, "EC2's 0.45"},
        {"cells", "gauges", "", 32, 8, 64, true, false, ""},
        {"ridge", "readout ridge", "", 1e-5, 1e-10, 1e-2, false, true, "EC2's engine uses 1e−5"},
        {"taps", "delay line taps", "", 12, 2, 40, true, false, ""},
        {"seed", "seed", "", 11, 0, 1000, true, false, "the random inputs of NARMA10 and the product"},
    };
    e.run = [](const Args& a) {
      using CR = fl::ChannelReservoir;
      const std::size_t task = a.count("task"), n = a.count("samples");
      CR::Parameters p;
      p.friction = a("friction"), p.cells = a.count("cells");
      if (task != 0) p.sample = 0.1;
      const CR ch(p);
      const std::uint64_t seed = a.count("seed");
      std::vector<double> u(n), y(n, 0.0);
      tl::Split split;
      std::string task_name;
      auto ec2 = [](std::size_t m, double dt, double scale) {
        std::vector<double> v(m);
        for (std::size_t k = 0; k < m; k++) {
          const double t = static_cast<double>(k) * dt;
          v[k] = scale * (0.08 * std::sin(1.7 * t) + 0.05 * std::sin(3.9 * t + 0.7) + 0.03 * std::cos(0.65 * t));
        }
        return v;
      };
      auto ec2_target = [](const std::vector<double>& v) {
        std::vector<double> t(v.size(), 0.0);
        for (std::size_t k = 12; k < v.size(); k++) t[k] = 1.4 * v[k - 4] * v[k - 9] + 0.8 * v[k - 6] * v[k - 6] - 0.5 * v[k - 11] * v[k - 3] * v[k - 3] + 0.3 * v[k - 7];
        return t;
      };
      if (task == 0) {
        u = ec2(n, p.sample, a("scale")), y = ec2_target(u), split = {n / 5, 2 * n / 3}, task_name = "EC2's target";
      } else if (task == 1) {
        calx::random::Stream z(seed + 1, 0xC4A1, 2, 0);
        std::vector<double> u01(n);
        for (std::size_t k = 0; k < n; k++) u01[k] = z.uniform(0, 0.5), u[k] = a("scale") * 0.4 * (u01[k] - 0.25);
        y = tl::narma(u01, 10).y, split = {n / 20, 3 * n / 4}, task_name = "NARMA10";
      } else {
        calx::random::Stream z(seed, 0xC4A1, 1, 0);
        for (auto& v : u) v = a("scale") * z.uniform(-0.1, 0.1);
        for (std::size_t k = 3; k < n; k++) y[k] = u[k - 1] * u[k - 3];
        split = {n / 20, 3 * n / 4}, task_name = "the product u(k−1)u(k−3)";
      }
      const double ridge = a("ridge");
      const std::size_t taps = a.count("taps");
      const auto run = ch.run(u);
      const double r0 = ch.matched_damping(u);
      const auto cmp = tl::compare(run.eta, ch.run_linear(u, r0), u, y, split, taps, ridge);
      double best_twin = cmp.linear_twin, best_drag = r0;
      std::vector<double> drags, twin_errors;
      for (double f : {0.0, 0.125, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0}) {
        const double e_ = tl::readout_error(ch.run_linear(u, f * r0), y, split, ridge);
        drags.push_back(f), twin_errors.push_back(e_);
        if (e_ < best_twin) best_twin = e_, best_drag = f * r0;
      }
      // the memory capacity for an independent input, where Jaeger's bound applies
      std::vector<double> sym(n);
      {
        calx::random::Stream z(seed, 0xC4A1, 1, 0);
        for (auto& v : sym) v = a("scale") * z.uniform(-0.1, 0.1);
      }
      const tl::Split msplit{n / 20, 3 * n / 4};
      const auto mc = tl::memory_capacity(ch.run(sym).eta, sym, msplit, 40, ridge);
      // ch. 19's EC2 benchmark on its engine's own split: 420 samples, washout 60, train to 280
      const CR e2;
      const auto ue = ec2(420, e2.parameters().sample, 1.0), ye = ec2_target(ue);
      const auto ce = tl::compare(e2.run(ue).eta, e2.run_linear(ue, e2.matched_damping(ue)), ue, ye, {60, 280}, 12, 1e-5);
      const auto fit = tl::fit_readout(run.eta, y, split.washout, split.train_end, ridge);
      const auto yhat = tl::apply_readout(fit, run.eta);
      const bool wins = cmp.system < std::min(best_twin, cmp.delay_line);

      Result r;
      r.summary = "On " + task_name + " the channel's held-out NRMSE is " + num(cmp.system) + " against its twin's " + num(best_twin) + " (at its best drag) and the delay line's " +
                  num(cmp.delay_line) + (wins ? ": the channel computes beyond both." : ": a baseline does as well or better.");
      r.values = {value("nrmse", "NRMSE of the channel", cmp.system), value("twin", "NRMSE of the matched twin", cmp.linear_twin), value("twin_best", "NRMSE of the twin at its best drag", best_twin),
                  value("line", "NRMSE of the delay line", cmp.delay_line), value("drag", "matched linear drag", r0, "1/s"), value("best_drag", "the twin's best drag", best_drag, "1/s"),
                  value("memory", "memory capacity for an independent input (delays 1–40)", mc.total), value("ec2_engine", "the channel on EC2's engine split", ce.system)};
      std::vector<double> t, y1, y2;
      for (std::size_t k = split.train_end; k < std::min(n, split.train_end + 300); k++) t.push_back(static_cast<double>(k) * p.sample), y1.push_back(y[k]), y2.push_back(yhat[k]);
      r.series.push_back(series("fit", "held out: the target and the channel's readout", "time", "s", t, "y", "", {"target", "channel"}, {y1, y2}));
      r.series.push_back(fluids_detail::bars("errors", "held-out NRMSE: channel, matched twin, best twin, delay line", "channel · twin · best twin · delay line", "NRMSE", {"NRMSE"},
                                             {{cmp.system, cmp.linear_twin, best_twin, cmp.delay_line}}));
      auto sd = series("drag", "the twin's error against its drag, in units of the matched drag", "drag / matched", "", drags, "NRMSE", "", {"twin"}, {twin_errors});
      r.series.push_back(sd);
      r.fields.push_back(fluids_detail::field("eta", "the gauges over the last 200 samples (rows: samples)", "m", std::min<std::size_t>(200, n), p.cells,
                                              [&] { std::vector<double> v; for (std::size_t k = n - std::min<std::size_t>(200, n); k < n; k++) for (std::size_t i = 0; i < p.cells; i++) v.push_back(run.eta(k, i)); return v; }(),
                                              "diverging"));
      const std::string src = "Huang 2026, ch. 19";
      r.claims.push_back(claim("ch19.reservoir", "A shallow channel computes " + task_name + " beyond its linear twin and a delay line", src, wins,
                               "channel " + num(cmp.system) + ", twin " + num(cmp.linear_twin) + " (best " + num(best_twin) + "), delay line " + num(cmp.delay_line) + "; gain " +
                                   num(std::min(best_twin, cmp.delay_line) / cmp.system)));
      r.claims.push_back(claim("ch19.ec2", "On EC2's benchmark the channel's held-out NRMSE is 0.561514 and its twin's 0.598183 (within 5%)", "Huang 2026, ch. 19, EC2",
                               std::fabs(ce.system / 0.561514 - 1) < 0.05 && std::fabs(ce.linear_twin / 0.598183 - 1) < 0.05,
                               "on the engine's split (420 samples, washout 60, train to 280): channel " + num(ce.system) + ", matched twin " + num(ce.linear_twin) + ", delay line " +
                                   num(ce.delay_line) + " (the engine's delay line gave 0.638132)"));
      r.claims.push_back(claim("jaeger.bound", "For an independent input a linear readout of N signals has a memory capacity of at most N", "Jaeger 2002", mc.total <= static_cast<double>(p.cells) + 1e-9,
                               "memory capacity " + num(mc.total) + " for a uniform independent input, with " + std::to_string(p.cells) + " gauges"));
      oh::Workload& w = r.workload;
      w.duration = p.sample;
      w.samples_in = 1, w.bits_in = 16;                       // the level set by a sluice
      w.samples_out = static_cast<double>(p.cells), w.bits_out = 16.0 * static_cast<double>(p.cells);
      w.run_error = cmp.system;
      w.memory_bits = 32.0 * static_cast<double>(p.cells);    // the readout's weights read once a sample
      // a digital machine emulating the channel: the Saint-Venant steps a sample needs (at least one, at the CFL
      // number 0.45), each about 60 flops per cell (HLL flux, Heun's two stages, implicit friction), and the readout
      const double sv_steps = std::max(1.0, std::ceil(p.sample * ch.wave_speed() / (p.cfl * ch.dx())));
      w.digital_operations = sv_steps * 60.0 * static_cast<double>(p.cells) + 2.0 * static_cast<double>(p.cells);
      w.digital_memory_bits = 4 * 64.0 * static_cast<double>(p.cells);
      w.source = "fluids.channel-reservoir, seed " + std::to_string(seed);
      r.limits = {"one dimension, hydrostatic, a flat bed and a constant drag", "the flume's pump and gauges are not in channel_reservoir.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------- droplet window
  {
    Experiment e;
    e.id = "fluids.droplet-window";
    e.family = "fluids", e.substrate = "droplet junction", e.title = "The window that keeps a droplet gate deterministic";
    e.header = "substrates/fluids/include/physical_computing/fluids/droplet_window.hpp";
    e.model = "the flow asymmetry at a junction's cusp, |R_m,eff − R_b,eff|/(R_b,eff + R_m,eff), at the worst corner of the resistances' tolerances (an audit of a design; no flow is run)";
    e.about = "A lone droplet must take the bypass and a second the main branch, each by a flow asymmetry of at least η, with "
              "the resistances known to ±δ_R and the droplets' increment to ±δ_ΔR. The exact window of R_m is swept against "
              "the window ch. 19 states, and the design is judged at its worst corner.";
    e.sources = {"Huang 2026, ch. 19 and its EC2 suite", "Prakash and Gershenfeld 2007, Science 315, 832"};
    e.task = "an audit: whether a droplet AND/OR junction routes deterministically";
    e.profile = "fluids.droplet-window";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"main", "main branch R_m", "R_b", 1.4, 1.0, 2.5, false, false, "EC2's 1.4"},
        {"increment", "a droplet's ΔR", "R_b", 0.9, 0.1, 2.0, false, false, "EC2's 0.9"},
        {"tolerance", "tolerance δ_R", "R_b", 0.05, 0, 0.2, false, false, ""},
        {"increment_tolerance", "tolerance δ_ΔR", "R_b", 0.05, 0, 0.2, false, false, ""},
        {"margin", "least asymmetry η", "", 0.1, 0, 0.4, false, false, ""},
    };
    e.run = [](const Args& a) {
      fl::DropletJunction j;
      j.main = a("main"), j.increment = a("increment"), j.tolerance = a("tolerance"), j.increment_tolerance = a("increment_tolerance"), j.margin = a("margin");
      const auto [lo, hi] = j.window();
      const auto [mlo, mhi] = j.monograph_window();
      std::vector<double> rm, first, second, eta;
      for (int k = 0; k <= 60; k++) {
        fl::DropletJunction d = j;
        d.main = 1.0 + k * 1.5 / 60;
        rm.push_back(d.main), first.push_back(d.worst_first_margin()), second.push_back(d.worst_second_margin()), eta.push_back(j.margin);
      }
      auto at = [&](double m) { fl::DropletJunction d = j; d.main = m; return d; };
      const double inside_lo = mlo + 1e-9 * std::max(1.0, mhi - mlo), inside_hi = mhi - 1e-9 * std::max(1.0, mhi - mlo);
      const bool monograph_ok = mlo > mhi || (at(inside_lo).deterministic() && at(inside_hi).deterministic());
      fl::DropletJunction ec2;  // EC2's design, untoleranced
      const double s1 = fl::DropletJunction::bypass_share(1.0, 1.4), s2 = 1 - fl::DropletJunction::bypass_share(1.9, 1.4);

      Result r;
      r.summary = "The design R_m = " + num(j.main) + " is " + (j.deterministic() ? "deterministic" : "not deterministic") + " at its worst corner; the exact window is [" + num(lo) + ", " +
                  num(hi) + "] against ch. 19's [" + num(mlo) + ", " + num(mhi) + "].";
      r.values = {value("worst_first", "worst margin of the first choice", j.worst_first_margin()), value("worst_second", "worst margin of the second", j.worst_second_margin()),
                  value("lo", "exact window, lower", lo, "R_b"), value("hi", "exact window, upper", hi, "R_b"), value("mlo", "ch. 19's window, lower", mlo, "R_b"),
                  value("mhi", "ch. 19's window, upper", mhi, "R_b"), value("deterministic", "deterministic (1) or not (0)", j.deterministic() ? 1.0 : 0.0)};
      r.series.push_back(series("margins", "worst margins of the two choices against R_m, and η", "R_m", "R_b", rm, "margin", "", {"first", "second", "η"}, {first, second, eta}));
      r.claims.push_back(claim("ch19.ec2", "EC2's junction: the bypass carries 0.583333 before the first droplet and the main 0.575758 before the second, with margins 0.166667 and 0.151515",
                               "Huang 2026, ch. 19, EC2",
                               std::fabs(s1 - 0.583333) < 5e-7 && std::fabs(s2 - 0.575758) < 5e-7 && std::fabs(ec2.first_margin() - 0.166667) < 5e-7 && std::fabs(ec2.second_margin() - 0.151515) < 5e-7,
                               "shares " + num(s1) + ", " + num(s2) + "; margins " + num(ec2.first_margin()) + ", " + num(ec2.second_margin())));
      r.claims.push_back(claim("ch19.window", "Every R_m inside the window R_b(1 + η)/(1 − η) + 2δ_R ≤ R_m ≤ (R_b + ΔR − δ_ΔR)(1 − η)/(1 + η) − 2δ_R routes deterministically",
                               "Huang 2026, ch. 19, the theorem on the routing window", monograph_ok,
                               mlo > mhi ? "the window is empty at these tolerances"
                                         : "just inside its lower bound the worst first margin is " + num(at(inside_lo).worst_first_margin()) + " and just inside its upper bound the worst second " +
                                               num(at(inside_hi).worst_second_margin()) + ", against η = " + num(j.margin)));
      oh::Workload& w = r.workload;
      w.samples_in = 2, w.bits_in = 2;     // two droplets or one
      w.samples_out = 2, w.bits_out = 2;   // the branches they leave by
      w.digital_operations = 12;           // the two margins at the worst corner: a few additions and two divisions each
      w.digital_memory_bits = 6 * 32;
      w.source = "fluids.droplet-window, deterministic";
      r.limits = {"an audit of resistances: no flow is run, and the arrival window of the droplets is not treated", "η is a declared criterion of break-up, not a model of it"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------------- thermohaline
  {
    Experiment e;
    e.id = "fluids.thermohaline";
    e.family = "fluids", e.substrate = "thermohaline boxes", e.title = "The overturning holds a bit";
    e.header = "substrates/fluids/include/physical_computing/fluids/thermohaline.hpp";
    e.model = "the nondimensional two-box overturning, dy/dt = p − y(1 + μ²(1 − y)²) (Stommel 1961; Cessi 1994), with ch. 20's EC3 coupling μ² = 6.2; and the double-diffusive windows of a salt-stratified column";
    e.about = "Between its two folds the overturning has a thermal and a haline state. A pulse of forcing above the upper fold "
              "or below the lower one writes a state that the hold forcing keeps. The run writes and holds both, sweeps "
              "the forcing up and down to trace the hysteresis, and tests the chapter's folds and table of slowing down.";
    e.sources = {"Huang 2026, ch. 20 and its EC3 suite", "Stommel 1961, Tellus 13, 224", "Cessi 1994, J. Phys. Oceanogr. 24, 1911"};
    e.task = "a bit written and held by the overturning";
    e.profile = "fluids.thermohaline";
    e.rule = "none";
    e.params = {
        {"coupling", "coupling μ²", "", 6.2, 2, 12, false, false, "bistable above 3; EC3's 6.2"},
        {"hold", "hold forcing p", "", 1.1, 0.5, 1.6, false, false, "between the folds the state is kept"},
        {"write_high", "pulse to write haline", "", 1.5, 1.0, 2.5, false, false, "held for 30 units"},
        {"write_low", "pulse to write thermal", "", 0.8, 0.0, 1.2, false, false, "held for 30 units"},
        {"noise", "noise σ", "", 0, 0, 0.3, false, false, ""},
        {"rate", "sweep rate", "1/time", 1e-3, 1e-4, 0.05, false, true, "of the hysteresis sweeps"},
        {"time_unit", "time unit", "s", 3.156e7, 1e5, 3.156e10, false, true, "declared: seconds per unit of the boxes' time (a year by default; no source)"},
        {"seed", "seed", "", 1, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      using TB = fl::ThermohalineBoxes;
      TB::Parameters p;
      p.coupling = a("coupling"), p.noise = a("noise");
      TB box(p);
      const std::uint64_t seed = a.count("seed");
      const bool bistable = box.bistable();
      const double pp = bistable ? box.tipping_forcing() : std::nan(""), pm = bistable ? box.recovery_forcing() : std::nan("");
      auto write = [&](double pulse) {
        box.reset(seed);
        box.set_state(0);
        box.run(pulse, 30);
        box.run(a("hold"), 100);
        return box.state();
      };
      const double y_high = write(a("write_high")), y_low = write(a("write_low"));
      // the record of a write and hold, for the series
      box.reset(seed);
      box.set_state(0);
      std::vector<double> t, y;
      for (int k = 0; k < 130; k++) {
        box.run(k < 30 ? a("write_high") : a("hold"), 1.0);
        t.push_back(box.time()), y.push_back(box.state());
      }
      for (int k = 0; k < 130; k++) {
        box.run(k < 30 ? a("write_low") : a("hold"), 1.0);
        t.push_back(box.time()), y.push_back(box.state());
      }
      // hysteresis by slow sweeps (noise off)
      TB::Parameters q = p;
      q.noise = 0;
      TB sw(q);
      sw.set_state(sw.equilibria(0.4).front());
      const double up = sw.sweep(0.4, 1.8, a("rate"));
      sw.set_state(sw.equilibria(1.8).back());
      const double down = sw.sweep(1.8, 0.4, a("rate"));
      std::vector<double> ps, rates, asym;
      if (bistable)
        for (double f : {0.9, 0.95, 0.98, 0.99, 0.995, 0.999}) ps.push_back(f), rates.push_back(box.relaxation_rate(box.thermal_mode(f * pp))), asym.push_back(box.slowing_asymptote(f * pp));
      const fl::ThermohalineBoxes::DoubleDiffusion dd;
      const bool ec3 = std::fabs(p.coupling - 6.2) < 1e-12;
      const bool in_window = bistable && a("hold") > pm && a("hold") < pp;
      const bool held = in_window && y_high > box.recovery_state() && y_low < box.tipping_state();

      Result r;
      r.summary = bistable ? "Written by pulses of " + num(a("write_high")) + " and " + num(a("write_low")) + ", the boxes hold y = " + num(y_high) + " and " + num(y_low) + " at p = " +
                                 num(a("hold")) + "; the folds are at " + num(pp) + " and " + num(pm) + "."
                           : "At μ² = " + num(p.coupling) + " the boxes have one state: nothing is held.";
      r.values = {value("y_high", "state after the high pulse and hold", y_high), value("y_low", "state after the low pulse and hold", y_low),
                  value("p_plus", "upper fold p₊", pp), value("p_minus", "lower fold p₋", pm), value("width", "hysteresis width", bistable ? box.hysteresis_width() : 0.0),
                  value("up", "swept up: leaves the thermal state at", up), value("down", "swept down: leaves the haline state at", down),
                  value("overshoot", "the delay past a fold at the sweep's rate", bistable ? box.sweep_overshoot(a("rate")) : 0.0)};
      r.series.push_back(series("write", "a haline bit written and held, then a thermal one", "time", "", t, "y", "", {"y"}, {y}));
      if (bistable) r.series.push_back(series("slowing", "the relaxation rate approaching the upper fold, and its asymptote", "p/p₊", "", ps, "rate", "", {"exact", "asymptote"}, {rates, asym}));
      const std::string src = "Huang 2026, ch. 20, EC3";
      if (ec3 && bistable)
        r.claims.push_back(claim("ch20.folds", "The folds lie at p₊ = 1.296218 and p₋ = 0.955634, the loop 0.340585 wide", src,
                                 std::fabs(pp - 1.296218) < 1e-6 && std::fabs(pm - 0.955634) < 1e-6 && std::fabs(box.hysteresis_width() - 0.340585) < 1e-6,
                                 "p₊ " + num(pp) + ", p₋ " + num(pm) + ", width " + num(box.hysteresis_width())));
      else
        r.claims.push_back(undecided("ch20.folds", "The folds lie at p₊ = 1.296218 and p₋ = 0.955634, the loop 0.340585 wide", src, "these are EC3's values at μ² = 6.2; the run is at " + num(p.coupling)));
      if (in_window)
        r.claims.push_back(claim("ch20.memory", "Between its folds the overturning keeps the state a pulse wrote", "Huang 2026, ch. 20", held,
                                 "after the high pulse y = " + num(y_high) + " (haline above " + num(box.recovery_state()) + "); after the low pulse y = " + num(y_low) + " (thermal below " +
                                     num(box.tipping_state()) + ")"));
      else
        r.claims.push_back(undecided("ch20.memory", "Between its folds the overturning keeps the state a pulse wrote", "Huang 2026, ch. 20",
                                     bistable ? "the hold forcing " + num(a("hold")) + " lies outside the window (" + num(pm) + ", " + num(pp) + ")" : "the boxes are not bistable"));
      if (ec3 && bistable) {
        const double at99 = box.relaxation_rate(box.thermal_mode(0.99 * pp));
        r.claims.push_back(claim("ch20.slowing", "At 0.99 p₊ the thermal state relaxes at 0.515625 (the chapter's table, within 10⁻⁴)", src, std::fabs(at99 - 0.515625) < 1e-4,
                                 "the exact rate is " + num(at99)));
      } else {
        r.claims.push_back(undecided("ch20.slowing", "At 0.99 p₊ the thermal state relaxes at 0.515625 (the chapter's table, within 10⁻⁴)", src, "the table is EC3's at μ² = 6.2"));
      }
      r.claims.push_back(claim("ch20.diffusive", "The diffusive regime of seawater (Pr = 7, τ = 0.01) needs a density ratio of at most 1.1412", "Huang 2026, ch. 20",
                               std::fabs(1 / dd.diffusive_window_lower() - 1.1412) < 5e-5, "1/((Pr + τ)/(Pr + 1)) = " + num(1 / dd.diffusive_window_lower())));
      oh::Workload& w = r.workload;
      w.duration = 130 * a("time_unit");       // a pulse of 30 units and a hold of 100
      w.samples_in = 1, w.bits_in = 1;         // the bit written
      w.samples_out = 1, w.bits_out = 1;       // the state read
      w.memory_bits = 1;
      // a digital machine holding the same bit: one write and one read of a register; integrating the boxes instead
      // would take RK4 steps of about 40 flops for 130 units at the step 0.01
      w.digital_operations = 2;
      w.digital_memory_bits = 1;
      w.source = "fluids.thermohaline, seed " + std::to_string(seed);
      r.limits = {"two boxes: no geography, winds or eddies", "the time unit is declared; the ocean's own energy is not booked as the computation's"};
      return r;
    };
    c.add(std::move(e));
  }

  // ----------------------------------------------------------------------------------------------- Rossby observer
  {
    Experiment e;
    e.id = "fluids.rossby-observer";
    e.family = "fluids", e.substrate = "Rossby-wave co-computer", e.title = "A model nudged by stations against interpolation";
    e.header = "substrates/fluids/include/physical_computing/fluids/rossby_observer.hpp";
    e.model = "a line of barotropic Rossby waves (physis::continuum::BarotropicVorticity, EC3's truth by RK4) observed at regular stations; a model nudged toward them at gain G, against linear interpolation of the stations";
    e.about = "A model of the large-scale flow, started from a poor first guess and nudged toward sparse stations, is compared "
              "with interpolating the stations alone, over the second half of the run. The sweep over 4, 8, 16 and 32 stations "
              "tests the chapter's ratios and whether the observer's advantage grows with coverage.";
    e.sources = {"Huang 2026, ch. 21 and its EC3 suite"};
    e.task = "the flow between sparse stations";
    e.profile = "fluids.rossby-observer";
    e.rule = "none";
    e.params = {
        {"stations", "log₂ stations", "", 2, 1, 5, true, false, "2 to 32 stations on 64 points; EC3's 4 is 2"},
        {"gain", "nudging gain G", "1/time", 8, 0.5, 32, false, true, "EC3's 8"},
        {"beta_error", "model's β error", "", 0, 0, 0.3, false, false, "the model's β is the truth's times (1 + this)"},
        {"sensor_noise", "sensor noise", "q", 0, 0, 0.3, false, false, "added to each observation"},
        {"steps", "steps", "", 300, 200, 1200, true, false, "errors averaged over the second half; EC3's 300"},
        {"seed", "seed", "", 0, 0, 1000, true, false, "the sensors' noise"},
    };
    e.run = [](const Args& a) {
      using RO = fl::RossbyObserver;
      auto make = [&](std::size_t stations) {
        RO::Parameters p;
        p.gain = a("gain"), p.beta_error = a("beta_error"), p.sensor_noise = a("sensor_noise"), p.seed = a.count("seed");
        p.stride = 64 / stations;
        return RO(p);
      };
      const std::size_t stations = std::size_t(1) << a.count("stations"), steps = a.count("steps");
      const auto res = make(stations).run(steps, steps / 2, RO::ec3_truth(64), RO::ec3_first_guess(64));
      std::vector<double> ratios;
      for (std::size_t s : {4, 8, 16, 32}) ratios.push_back(make(s).run(steps, steps / 2, RO::ec3_truth(64), RO::ec3_first_guess(64)).ratio());
      const std::vector<double> mono{8.97, 21.26, 267.15, 67874.18};
      std::vector<double> t;
      for (std::size_t k = 0; k < res.observer_error.size(); k++) t.push_back(static_cast<double>(k));
      const bool ec3 = a("gain") == 8 && a("beta_error") == 0 && a("sensor_noise") == 0 && steps == 300;
      bool all_win = true, grows = true, near = true;
      std::string detail;
      for (std::size_t i = 0; i < 4; i++) {
        all_win = all_win && ratios[i] > 1;
        if (i > 0) grows = grows && ratios[i] > ratios[i - 1];
        near = near && std::fabs(ratios[i] / mono[i] - 1) < 0.2;
        detail += (i ? ", " : "") + num(ratios[i]) + " (" + num(mono[i]) + ")";
      }

      Result r;
      r.summary = "With " + std::to_string(stations) + " stations the nudged model's error is " + num(res.observer) + " of the truth against interpolation's " + num(res.interpolation) +
                  ", " + num(res.ratio()) + " times smaller.";
      r.values = {value("observer", "observer NRMSE", res.observer), value("interpolation", "interpolation NRMSE", res.interpolation), value("ratio", "interpolation / observer", res.ratio()),
                  value("r4", "ratio at 4 stations", ratios[0]), value("r8", "ratio at 8", ratios[1]), value("r16", "ratio at 16", ratios[2]), value("r32", "ratio at 32", ratios[3])};
      auto se = series("errors", "RMS error over the line at each step", "step", "", t, "error", "q", {"observer", "interpolation"}, {res.observer_error, res.interpolation_error});
      se.log_y = true;
      r.series.push_back(se);
      auto sb = fluids_detail::bars("ratios", "interpolation's error over the observer's at 4, 8, 16, 32 stations: the run and the chapter", "4 · 8 · 16 · 32 stations", "ratio", {"run", "ch. 21"}, {ratios, mono});
      sb.log_y = true;
      r.series.push_back(sb);
      const std::string src = "Huang 2026, ch. 21, EC3";
      r.claims.push_back(claim("ch21.wins", "The nudged model beats interpolation of the stations at every coverage", src, all_win, "ratios at 4, 8, 16, 32 stations " + detail));
      r.claims.push_back(claim("ch21.grows", "Its advantage grows with the number of stations", src, grows, "ratios at 4, 8, 16, 32 stations " + detail));
      if (ec3)
        r.claims.push_back(claim("ch21.ratios", "The ratios are 8.97, 21.26, 267.15 and 67874.18 at 4, 8, 16 and 32 stations (each within 20%)", src, near, "the run (the chapter): " + detail));
      else
        r.claims.push_back(undecided("ch21.ratios", "The ratios are 8.97, 21.26, 267.15 and 67874.18 at 4, 8, 16 and 32 stations (each within 20%)", src,
                                     "the chapter's settings are G = 8, no β error, no noise and 300 steps; the run (the chapter): " + detail));
      oh::Workload& w = r.workload;
      // the co-computer is digital: the model's steps on a processor (RK4 on 64 points, about 4 × 30 flops a point,
      // and the nudging), against the baseline's interpolation of the stations (about 4 flops a point a step)
      w.operations = static_cast<double>(steps) * (120.0 * 64 + 4.0 * static_cast<double>(stations));
      w.samples_in = static_cast<double>(stations * steps), w.bits_in = 16.0 * static_cast<double>(stations * steps);
      w.samples_out = 64.0 * static_cast<double>(steps), w.bits_out = 32.0 * 64 * static_cast<double>(steps);
      w.run_error = res.observer;
      w.memory_bits = 2 * 64.0 * 64;
      w.digital_operations = static_cast<double>(steps) * 4.0 * 64;
      w.digital_memory_bits = 64.0 * 64;
      w.source = "fluids.rossby-observer, seed " + std::to_string(a.count("seed"));
      r.limits = {"a line of linear Rossby waves: on a line the Jacobian vanishes", "the atmosphere is the truth and costs nothing here; the co-computer's model runs on a digital processor"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------------- pore network
  {
    Experiment e;
    e.id = "fluids.pore-network";
    e.family = "fluids", e.substrate = "pore network", e.title = "A porous medium computes its conductance";
    e.header = "substrates/fluids/include/physical_computing/fluids/porous.hpp";
    e.model = "throats on the self-dual square lattice with Hagen–Poiseuille conductances πr⁴/(8μℓ), lognormal radii and a fraction closed, solved by Kirchhoff's laws (physis): Darcy's law for the network";
    e.about = "A pressure across the medium drives Q = G Δp. On every finite self-dual lattice G(g)G(g*) = 1, so the mean of "
              "ln G over lognormal media is ln g₀ (Matheron's geometric mean), and of an open path and a closed dual path "
              "exactly one exists, so at p = 1/2 the medium crosses with probability 1/2. The run tests each over samples.";
    e.sources = {"Huang 2026, ch. 22", "Kesten 1980, Commun. Math. Phys. 74, 41", "Kirkpatrick 1973, Rev. Mod. Phys. 45, 574"};
    e.task = "the conductance of a porous medium";
    e.profile = "fluids.pore-network";
    e.rule = "none";
    e.params = {
        {"columns", "columns n", "", 16, 4, 40, true, false, "n columns and n + 1 rows of nodes"},
        {"spread", "spread of ln r", "", 0.5, 0, 1.5, false, false, "so ln g has 4 times it"},
        {"open", "open fraction p", "", 1, 0.3, 1, false, false, ""},
        {"radius", "median radius", "m", 10e-6, 1e-6, 1e-4, false, true, ""},
        {"pressure", "pressure across", "Pa", 1000, 1, 1e5, false, true, ""},
        {"samples", "media sampled", "", 200, 20, 400, true, false, "for Matheron's mean and percolation"},
        {"measure_time", "time of a measurement", "s", 10, 1, 1000, false, true, "declared: how long the flow is timed"},
        {"seed", "seed", "", 1, 0, 1000, true, false, "the first medium; the samples follow it"},
    };
    e.run = [](const Args& a) {
      using PN = fl::PoreNetwork;
      PN::Parameters p;
      p.columns = a.count("columns"), p.radius_spread = a("spread"), p.open_fraction = a("open"), p.median_radius = a("radius"), p.seed = a.count("seed");
      const PN net(p);
      const auto& L = net.lattice();
      const auto g = net.conductances();
      const double G = net.conductance(), g0 = net.geometric_conductance(), dp = a("pressure");
      std::vector<double> ones(g.size());
      for (std::size_t k = 0; k < g.size(); k++) ones[k] = g[k] / g0;
      const double dual = L.conductance(ones) * L.conductance(L.dual_conductances(ones));
      const auto [rows_parallel, columns_series] = L.rayleigh_bounds(ones);
      const std::size_t N = a.count("samples");
      std::vector<double> lnG;
      std::size_t crossings = 0;
      bool exclusive = true;
      for (std::size_t s = 0; s < N; s++) {
        PN::Parameters q = p;
        q.seed = p.seed + 1 + s;
        const PN m(q);
        if (p.open_fraction == 1) lnG.push_back(std::log(m.conductance() / g0));
        const bool cross = m.lattice().crosses(m.open()), dual_cross = m.lattice().crosses(m.lattice().dual_open(m.open()));
        exclusive = exclusive && (cross != dual_cross);
        crossings += cross ? 1 : 0;
      }
      double mean = 0, var = 0;
      for (double v : lnG) mean += v / static_cast<double>(std::max<std::size_t>(1, lnG.size()));
      for (double v : lnG) var += (v - mean) * (v - mean) / static_cast<double>(std::max<std::size_t>(2, lnG.size()) - 1);
      const double se = lnG.empty() ? 0.0 : std::sqrt(var / static_cast<double>(lnG.size()));
      const double crossing = static_cast<double>(crossings) / static_cast<double>(N);
      std::vector<double> hmap;
      for (std::size_t j = 1; j <= p.columns + 1; j++)
        for (std::size_t c = 0; c <= p.columns; c++) {
          const std::size_t b = L.horizontal(c, j);
          hmap.push_back(net.open()[b] ? std::log(g[b] / g0) : std::nan(""));
        }
      for (double& v : hmap)
        if (!std::isfinite(v)) v = -10;  // a closed throat drawn at e^{−10} of g₀

      Result r;
      r.summary = "The medium conducts G = " + num(G) + " m³/(s Pa), " + num(G / g0) + " of one median throat; over " + std::to_string(N) + " media the mean ln(G/g₀) is " + num(mean) +
                  " and the share that cross is " + num(crossing) + ".";
      r.values = {value("G", "conductance G", G, "m³/(s Pa)"), value("flow", "flow Q = G Δp", G * dp, "m³/s"), value("g0", "one median throat", g0, "m³/(s Pa)"),
                  value("duality", "G(g) G(g*)", dual), value("rows", "Rayleigh lower bound (rows in parallel)", rows_parallel, "g₀"),
                  value("columns_b", "Rayleigh upper bound (columns in series)", columns_series, "g₀"), value("mean_lnG", "mean ln(G/g₀) over the samples", mean),
                  value("crossing", "share of media that cross", crossing)};
      std::vector<double> hist(12, 0.0), mid;
      for (double v : lnG) {
        const int b = std::clamp(static_cast<int>(std::floor((v + 3) / 0.5)), 0, 11);
        hist[static_cast<std::size_t>(b)] += 1;
      }
      for (int b = 0; b < 12; b++) mid.push_back(-2.75 + 0.5 * b);
      if (!lnG.empty()) r.series.push_back(series("lnG", "how ln(G/g₀) falls over the media sampled", "ln(G/g₀)", "", mid, "media", "", {"count"}, {hist}));
      r.fields.push_back(fluids_detail::field("throats", "ln(g/g₀) of the horizontal throats (closed ones at −10)", "", p.columns + 1, p.columns + 1, hmap, "diverging"));
      r.claims.push_back(claim("dual.product", "On a self-dual lattice G(g) G(g*) = 1 for the dual conductances g* = 1/g", "porous.hpp; planar two-terminal duality", std::fabs(dual - 1) < 1e-9,
                               "G(g) G(g*) = " + num(dual)));
      r.claims.push_back(claim("rayleigh", "The medium's conductance lies between its rows in parallel and its columns in series", "porous.hpp; Rayleigh's monotonicity",
                               G / g0 >= rows_parallel * (1 - 1e-12) && G / g0 <= columns_series * (1 + 1e-12),
                               num(rows_parallel) + " ≤ " + num(G / g0) + " ≤ " + num(columns_series) + " (in units of g₀)"));
      if (p.open_fraction == 1)
        r.claims.push_back(claim("matheron", "Over lognormal media the mean of ln G is ln g₀ (within four standard errors)", "porous.hpp; Matheron's geometric mean", std::fabs(mean) < 4 * se,
                                 "mean ln(G/g₀) = " + num(mean) + ", standard error " + num(se)));
      else
        r.claims.push_back(undecided("matheron", "Over lognormal media the mean of ln G is ln g₀ (within four standard errors)", "porous.hpp; Matheron's geometric mean",
                                     "with throats closed (p = " + num(p.open_fraction) + ") the law of ln g is not symmetric"));
      r.claims.push_back(claim("kesten", "Of an open crossing and a closed dual crossing exactly one exists, in every medium", "Kesten 1980; porous.hpp", exclusive,
                               exclusive ? "exactly one in each of " + std::to_string(N) + " media" : "a medium with both or neither"));
      oh::Workload& w = r.workload;
      w.duration = a("measure_time");
      w.core_energy = G * dp * dp * a("measure_time");   // the viscous dissipation while the flow is timed
      w.samples_in = 1, w.bits_in = 16;                  // the pressure set
      w.samples_out = 1, w.bits_out = 16;                // the flow read
      // a digital machine computing the same conductance: conjugate gradients on the network, about n iterations of
      // 10 flops per bond
      w.digital_operations = 10.0 * static_cast<double>(L.bonds()) * static_cast<double>(p.columns);
      w.digital_memory_bits = 4 * 64.0 * static_cast<double>(L.bonds());
      w.source = "fluids.pore-network, seed " + std::to_string(p.seed);
      r.limits = {"quasi-static Stokes flow in two dimensions", "the pump and the flowmeter are not in porous.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // ----------------------------------------------------------------------------------------------- capillary memory
  {
    Experiment e;
    e.id = "fluids.capillary-memory";
    e.family = "fluids", e.substrate = "ink-bottle pores", e.title = "Pores remember the driest and wettest heads";
    e.header = "substrates/fluids/include/physical_computing/fluids/porous.hpp";
    e.model = "ink-bottle pores that fill at the body's Young–Laplace head and drain at the throat's, as a Preisach operator of the matric head's history (Mayergoyz 1991)";
    e.about = "The water held keeps the alternating extrema of the head's history that have not been wiped out. The run "
              "traces the main hysteresis loop, tests return-point memory and wiping out, runs a loop between two heads "
              "twice, and integrates its dissipation against the closed form; the chapter's theorem on capillary memory "
              "is tested at each step.";
    e.sources = {"Huang 2026, ch. 22", "Mayergoyz 1991, Mathematical Models of Hysteresis"};
    e.task = "a memory of the last extreme heads";
    e.profile = "fluids.capillary-memory";
    e.rule = "none";
    e.params = {
        {"pores", "pores", "", 2000, 200, 10000, true, false, ""},
        {"spread", "spread of ln r_t", "", 0.5, 0.1, 1.0, false, false, ""},
        {"lo", "loop's dry head ψ_lo", "m", -12, -40, -6, false, false, ""},
        {"hi", "loop's wet head ψ_hi", "m", -5, -5.5, -1, false, false, ""},
        {"step", "integration step", "m", 1e-2, 1e-3, 0.1, false, true, "for the loop's path integral"},
        {"cycle_time", "time of a loop", "s", 3600, 1, 1e5, false, true, "declared: a wetting and drying cycle"},
        {"seed", "seed", "", 0, 0, 1000, true, false, ""},
    };
    e.run = [](const Args& a) {
      using IB = fl::InkBottlePores;
      IB::Parameters p;
      p.pores = a.count("pores"), p.throat_spread = a("spread"), p.seed = a.count("seed");
      IB pores(p);
      auto& R = pores.relays();
      // the main loop
      std::vector<double> heads, wet, dry;
      for (double psi = -40; psi <= -1 + 1e-9; psi += 0.5) {
        pores.drain(), pores.apply(-1e3), pores.apply(psi);
        const double vw = pores.water();
        R.set_all(true), pores.apply(psi);
        heads.push_back(psi), wet.push_back(vw / pores.pore_volume()), dry.push_back(R.output() / pores.pore_volume());
      }
      bool above = true;
      for (std::size_t k = 0; k < heads.size(); k++) above = above && dry[k] >= wet[k];
      auto history = [&](std::initializer_list<double> h) {
        pores.drain(), pores.apply(-1e3);
        for (double x : h) pores.apply(x);
        return R.state();
      };
      const auto X = history({-3, -15, -6, -11});
      pores.apply(-8), pores.apply(-10), pores.apply(-8.5), pores.apply(-11);
      const bool return_point = R.state() == X;
      pores.apply(-4);
      const bool wiped = R.state() == history({-3, -15, -4});
      // the loop, twice from a drained state
      const double lo = a("lo"), hi = a("hi"), step = a("step");
      pores.drain(), pores.apply(-1e3), pores.apply(lo);
      const double v0 = pores.water();
      pores.apply(hi), pores.apply(lo);
      double first_gain = 0, switched = 0;
      std::size_t inside = 0;
      for (const auto& rl : R.relays()) {
        if (rl.down < lo && rl.up > lo && rl.up <= hi) first_gain += rl.weight;
        if (rl.down >= lo && rl.up <= hi) switched += rl.weight, inside++;
      }
      const double gained = pores.water() - v0;
      const auto before = R.state();
      double work = 0, psi = lo, v = pores.water();
      const int n = static_cast<int>(std::lround((hi - lo) / step));
      for (int dir : {1, -1})
        for (int k = 0; k < n; k++) {
          const double next = psi + dir * (hi - lo) / n;
          pores.apply(next);
          const double wv = pores.water();
          work += 0.5 * (psi + next) * (wv - v);
          psi = next, v = wv;
        }
      const bool closed = R.state() == before;
      const double closed_work = R.loop_work(lo, hi), heat = pores.loop_dissipation(lo, hi);
      const double kT = physis::units::si::boltzmann * 293.15, neck = IB::neck_barrier(2e-6, 1e-6, 0.072) / kT;

      Result r;
      r.summary = "A loop between " + num(lo) + " and " + num(hi) + " m switches " + std::to_string(inside) + " of " + std::to_string(p.pores) + " pores and dissipates " + num(heat) +
                  " J a cycle; the first loop from a drained state " + (gained > 0 ? "is not closed." : "is closed.");
      r.values = {value("inside", "pores switched by the loop", static_cast<double>(inside)), value("heat", "Haines heat a cycle", heat, "J"),
                  value("per_pore", "heat per pore switched", inside ? heat / static_cast<double>(inside) / (kT * std::log(2.0)) : 0.0, "k_B T ln 2"),
                  value("first_gain", "water the first loop gains", gained, "m³"), value("predicted_gain", "the pores with β < ψ_lo < α ≤ ψ_hi", first_gain, "m³"),
                  value("neck", "neck barrier of a 2 μm body behind a 1 μm throat", neck, "k_B T"), value("work", "∮ψ dV by the path", work, "m⁴")};
      r.series.push_back(series("loop", "the main loop: water held on wetting from dry and on drying from wet", "matric head", "m", heads, "saturation", "", {"wetting", "drying"}, {wet, dry}));
      const std::string src = "Huang 2026, ch. 22, the theorem on capillary memory";
      r.claims.push_back(claim("ch22.return", "Return-point memory: a sub-loop that returns to its start restores every pore", src, return_point,
                               return_point ? "the history −3, −15, −6, −11 m restored after a sub-loop inside (−11, −6) m" : "a pore differs after the sub-loop"));
      r.claims.push_back(claim("ch22.wiping", "Wiping out: a new extreme erases the extrema it passes", src, wiped, wiped ? "rising to −4 m leaves the state of the history −3, −15, −4 m" : "the states differ"));
      r.claims.push_back(claim("ch22.closed", "Every loop between two heads is closed: it returns the water to where it began", src, !(gained > 0),
                               "the first loop from a drained state gains " + num(gained) + " m³ (predicted " + num(first_gain) + "); the second is " + (closed ? "closed" : "not closed")));
      const double bound = step / 2 * 2 * switched;
      r.claims.push_back(claim("ch22.heat", "A steady loop dissipates ρ g Σ(α − β)V over the pores it switches", src,
                               closed && std::fabs(work - closed_work) <= bound + 1e-12 * std::fabs(closed_work),
                               "∮ψ dV = " + num(work) + " m⁴ against Σ(α − β)V = " + num(closed_work) + " (the step's bound " + num(bound) + ")"));
      r.claims.push_back(claim("ch22.neck", "The neck barrier holding a pore is far above the thermal scale, ≫ 10⁸ k_B T (taken as at least ten times)", "Huang 2026, ch. 22", neck >= 1e9,
                               "γπ(r_b² − r_t²) of a 2 μm body behind a 1 μm throat is " + num(neck) + " k_B T at 293.15 K"));
      oh::Workload& w = r.workload;
      w.duration = a("cycle_time");
      w.core_energy = heat;                 // the Haines jumps' heat over one loop
      w.samples_in = 2, w.bits_in = 32;     // the two heads written
      w.samples_out = 1, w.bits_out = 16;   // the water held, read
      w.memory_bits = std::log2(static_cast<double>(inside) + 1);  // the loop's state: how many of its pores are full
      // a digital machine keeping the same Preisach state: each relay tested at each head applied
      w.digital_operations = 4.0 * static_cast<double>(p.pores) * (2.0 * n);
      w.digital_memory_bits = static_cast<double>(p.pores);
      w.source = "fluids.capillary-memory, seed " + std::to_string(p.seed);
      r.limits = {"pores that do not interact: no invasion percolation, no trapped air", "the suction pump that sets the head is not in porous.hpp: the profile declares it"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------------- solitons
  {
    Experiment e;
    e.id = "fluids.solitons";
    e.family = "fluids", e.substrate = "solitons in a channel", e.title = "Solitons as tokens of a time-slot gate";
    e.header = "substrates/fluids/include/physical_computing/fluids/solitons.hpp";
    e.model = "the Korteweg–de Vries equation u_t + 6uu_x + u_xxx = 0 on a periodic interval by a split-step spectral integrator, its solitons −2κ² sech²(κ(x − 4κ²t)) mapped to a channel of depth H";
    e.about = "A fast soliton (the signal) overtakes a slower one (the control); both come out unchanged but shifted, the "
              "signal ahead by (1/κ_s) ln((κ_s + κ_c)/(κ_s − κ_c)). The run measures both shifts and tests the chapter's "
              "soliton mass and momentum against the field's integrals.";
    e.sources = {"Huang 2026, ch. 23", "Korteweg and de Vries 1895, Philos. Mag. 39, 422"};
    e.task = "a signal moved into an earlier time slot by a control";
    e.profile = "fluids.solitons";
    e.rule = "none";
    e.params = {
        {"ratio", "control / signal κ_c/κ_s", "", 0.6, 0.2, 0.9, false, false, ""},
        {"points", "log₂ grid points", "", 9, 9, 11, true, false, "on 120 units; the check's 1024 is 10"},
        {"duration", "time", "", 16, 10, 24, false, false, "in KdV units, from the check's starts −40 and −20"},
        {"step", "time step", "", 0.0025, 0.002, 0.01, false, true, "the check's 0.0025"},
        {"depth", "channel depth H", "m", 0.1, 0.02, 1, false, true, ""},
        {"amplitude", "signal amplitude", "m", 0.02, 0.002, 0.1, false, true, "in the channel"},
        {"width", "channel width", "m", 0.1, 0.02, 1, false, true, "declared: for the waves' energy"},
        {"flume", "flume length", "m", 10, 1, 100, false, true, "declared: the run's distance"},
    };
    e.run = [](const Args& a) {
      const double ks = 1.0, kc = a("ratio"), xm = -40, xn = -20, T = a("duration");
      fl::KdV::Parameters kp;
      kp.points = std::size_t(1) << a.count("points"), kp.step = a("step");
      fl::KdV m(kp);
      std::vector<double> u(kp.points, 0.0);
      for (std::size_t j = 0; j < u.size(); j++) u[j] = fl::kdv_soliton(m.x(j), ks, xm) + fl::kdv_soliton(m.x(j), kc, xn);
      m.set(u);
      const double I0 = m.integral(), Q0 = m.integral_square();
      const double cm0 = m.trough(xm), cn0 = m.trough(xn);
      std::vector<double> xs, f0, f1;
      for (std::size_t j = 0; j < kp.points; j += std::max<std::size_t>(1, kp.points / 512)) xs.push_back(m.x(j)), f0.push_back(u[j]);
      m.advance(T);
      const double fm = cm0 + fl::kdv_soliton_speed(ks) * T + fl::kdv_phase_shift(ks, kc), fn = cn0 + fl::kdv_soliton_speed(kc) * T + fl::kdv_phase_shift(kc, ks);
      const double cm1 = m.trough(fm), cn1 = m.trough(fn);
      const double sm = cm1 - cm0 - fl::kdv_soliton_speed(ks) * T, sn = cn1 - cn0 - fl::kdv_soliton_speed(kc) * T;
      const double pm = fl::kdv_phase_shift(ks, kc), pn = fl::kdv_phase_shift(kc, ks);
      const auto u1 = m.field();
      for (std::size_t j = 0; j < kp.points; j += std::max<std::size_t>(1, kp.points / 512)) f1.push_back(u1[j]);
      // the channel: the field's integrals against the chapter's mass and momentum, for the signal alone
      fl::ShallowChannel ch;
      ch.depth = a("depth");
      const double H = ch.depth, kappa_s = ch.kappa(a("amplitude")), kappa_c = a("ratio") * kappa_s;
      fl::KdV one(kp);
      std::vector<double> v(kp.points);
      for (std::size_t j = 0; j < v.size(); j++) v[j] = fl::kdv_soliton(one.x(j), ks, 0);
      one.set(v);
      const double volume_field = -2 * H * H * H / 3 * one.integral() * kappa_s / ks, square_field = 4 * std::pow(H, 6) / 9 * one.integral_square() * std::pow(kappa_s / ks, 3);
      const double mass = 4.0 / 3 * H * H * H * kappa_s, momentum = 16.0 / 9 * std::pow(H, 6) * std::pow(kappa_s, 3);
      const double advance_s = ch.arrival_advance(a("amplitude"), ch.amplitude(kappa_c));
      const auto water = fl::Fluid::water();
      const double wave_energy = water.density * fl::standard_gravity * (ch.square_integral(kappa_s) + ch.square_integral(kappa_c)) * a("width");

      Result r;
      r.summary = "After the collision the signal stands " + num(sm) + " ahead and the control " + num(-sn) + " behind, against " + num(pm) + " and " + num(-pn) +
                  "; in a " + num(H) + " m channel the signal arrives " + num(advance_s) + " s early.";
      r.values = {value("shift_signal", "the signal's shift", sm), value("shift_control", "the control's shift", sn), value("theory_signal", "(1/κ_s) ln((κ_s + κ_c)/(κ_s − κ_c))", pm),
                  value("theory_control", "−(1/κ_c) ln(…)", pn), value("advance", "the signal's arrival advance in the channel", advance_s, "s"),
                  value("widths", "advance in signal widths", sm * ks), value("invariant", "∫u kept (relative change)", m.integral() / I0 - 1),
                  value("energy", "the two waves' energy", wave_energy, "J")};
      r.series.push_back(series("field", "the field before and after the collision", "x", "", xs, "u", "", {"before", "after"}, {f0, f1}));
      std::vector<double> rhos, adv;
      for (int k = 1; k <= 18; k++) rhos.push_back(0.05 * k), adv.push_back(std::log((1 + 0.05 * k) / (1 - 0.05 * k)));
      r.series.push_back(series("gate", "the signal's advance in its own widths against κ_c/κ_s", "κ_c/κ_s", "", rhos, "advance", "widths", {"ln((1 + ρ)/(1 − ρ))"}, {adv}));
      const std::string src = "Huang 2026, ch. 23";
      r.claims.push_back(claim("ch23.shift", "The faster soliton is advanced by (1/κ_s) ln((κ_s + κ_c)/(κ_s − κ_c)) and the slower retarded by (1/κ_c) of the same (each within 10⁻³)", src,
                               std::fabs(sm / pm - 1) < 1e-3 && std::fabs(sn / pn - 1) < 1e-3, "shifts " + num(sm) + " and " + num(sn) + " against " + num(pm) + " and " + num(pn)));
      r.claims.push_back(claim("ch23.mass", "A soliton's mass is (4/3)H³κ, its volume ∫η dx", src, std::fabs(mass / volume_field - 1) < 1e-3,
                               "(4/3)H³κ = " + num(mass) + " m² against the field's ∫η dx = " + num(volume_field) + " (ratio " + num(mass / volume_field) + ")"));
      r.claims.push_back(claim("ch23.momentum", "A soliton's momentum is (16/9)H⁶κ³, its ∫η² dx", src, std::fabs(momentum / square_field - 1) < 1e-3,
                               "(16/9)H⁶κ³ = " + num(momentum) + " m³ against the field's ∫η² dx = " + num(square_field) + " (ratio " + num(momentum / square_field) + ")"));
      r.claims.push_back(claim("kdv.invariants", "The KdV keeps ∫u and ∫u² through the collision", "Korteweg and de Vries 1895; solitons.hpp",
                               std::fabs(m.integral() / I0 - 1) < 1e-9 && std::fabs(m.integral_square() / Q0 - 1) < 1e-5,
                               "relative changes " + num(m.integral() / I0 - 1) + " and " + num(m.integral_square() / Q0 - 1)));
      oh::Workload& w = r.workload;
      w.duration = a("flume") / ch.speed(kappa_s);   // the signal's run down the flume
      w.core_energy = wave_energy;                   // both waves are spent at the flume's end
      w.samples_in = 2, w.bits_in = 2;               // a signal and a control launched, or not
      w.samples_out = 1, w.bits_out = 1;             // the slot the signal arrives in
      // a digital machine computing the same: the two arrival times in closed form, a few dozen flops
      w.digital_operations = 40;
      w.digital_memory_bits = 8 * 64;
      w.source = "fluids.solitons, deterministic";
      r.limits = {"the KdV without drag, viscosity or forcing: in a real flume κ decays along the way", "a periodic interval; the wavemaker is not in solitons.hpp: the profile declares it"};
      return r;
    };
    c.add(std::move(e));
  }



  namespace pcc = ::physical_computing::computer;
  namespace sd = ::physical_computing::fluids;

  // ----------------------------------------------------------------------------------------------- programmable tank
  {
    Experiment e;
    e.id = "fluids.programmable-tank";
    e.family = "fluids", e.substrate = "programmable wave tank", e.title = "A tank programmed by its floor and by a field";
    e.header = "substrates/fluids/include/physical_computing/fluids/programmable_tank.hpp";
    e.model = "linear shallow water in flux form on a staggered grid, its friction raised by a coil over a patch, r = r₀ + m_b χ (1 + ρ c)², driven by two paddles and read by a camera of 8 × 6 pixels";
    e.about = "The manuscripts' (G, C) plane: a shallow tank programmed by its geography G (a shaped floor) and by an interactive "
              "field C (a coil whose friction follows the input). Random symbols ±1 drive the paddles and the coil, and a linear "
              "readout of the camera is trained on the product of the symbols one and three steps back (their XOR) in four regimes: "
              "flat or shaped floor, with or without the field. The nonlinear capacity sums 1 − NRMSE² over the 15 products of two "
              "delays from 1 to 6. The tank with both levers is compared with its linear twin (the field's friction frozen at its "
              "mean) and with a delay line.";
    e.sources = {"the author's manuscript \"Towards programmable fluid computation\", §4 and §6",
                 "Dambre, Verstraeten, Schrauwen and Massar 2012, Information processing capacity of dynamical systems, Scientific Reports 2, 514"};
    e.task = "the product of the symbols one and three steps back (their XOR)";
    e.profile = "fluids.programmable-tank";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"symbols", "symbols", "", 1500, 1000, 12000, true, false, "the first 200 wash out; training ends at 60% of them"},
        {"contrast", "floor contrast", "", 0.5, 0, 0.9, false, false, "the shaped floor's relief (smooth_bathymetry, seed 3, as the check); 0 leaves it flat"},
        {"bias_friction", "field's bias friction m_b", "1/s", 2.0, 0, 8, false, false, "the friction the coil's bias adds at the patch's centre; 0 switches the field off"},
        {"modulation", "field's modulation ρ", "", 1.0, 0, 1, false, false, "the coil's field of a unit input over its bias field"},
        {"camera_noise", "camera noise", "m", 0, 0, 1e-3, false, false, "standard deviation per pixel"},
        {"ridge", "readout ridge", "", 1e-10, 1e-12, 1e-2, false, true, "the same for every readout"},
        {"seed", "seed", "", 7, 0, 1000, true, false, "the symbols (and the camera's noise)"},
    };
    e.run = [](const Args& a) {
      const std::size_t T = a.count("symbols");
      const tl::Split sp{200, T * 3 / 5};
      const std::uint64_t seed = a.count("seed");
      const double ridge = a("ridge");
      std::vector<double> u(T), y(T, 0.0);
      {
        calx::random::Stream z(seed, 1, 0, 0);
        for (auto& v : u) v = z.uniform() < 0.5 ? -1.0 : 1.0;
      }
      for (std::size_t t = 3; t < T; t++) y[t] = u[t - 1] * u[t - 3];
      const bool shaped = a("contrast") > 0, field = a("bias_friction") > 0 && a("modulation") > 0;
      auto options = [&](bool floor, bool coil) {
        fl::ProgrammableTankOptions o;
        o.camera_noise = a("camera_noise");
        if (floor && shaped) o.bathymetry = fl::ProgrammableTank::smooth_bathymetry(o, 3, a("contrast"));
        if (coil) o.bias_friction = a("bias_friction"), o.modulation = a("modulation");
        return o;
      };
      struct Regime {
        double xor_right = 0, mc_lin = 0, mc_nl = 0;
        calx::linalg::Rectangular X;
      };
      auto study = [&](const fl::ProgrammableTankOptions& o) {
        fl::ProgrammableTank tank(o);
        tank.reset(seed);
        Regime g;
        g.X = tank.run_symbols(u);
        const auto yhat = tl::apply_readout(tl::fit_readout(g.X, y, sp.washout, sp.train_end, ridge), g.X);
        g.xor_right = fluids_detail::sign_accuracy(yhat, y, sp.train_end, T);
        g.mc_lin = tl::memory_capacity(g.X, u, sp, 20, ridge).total;
        // the nonlinear capacity (Dambre et al. 2012): 1 − NRMSE², clipped at 0, over the products u(t − k₁) u(t − k₂)
        for (std::size_t k1 = 1; k1 <= 6; k1++)
          for (std::size_t k2 = k1 + 1; k2 <= 6; k2++) {
            std::vector<double> z(T, 0.0);
            for (std::size_t t = k2; t < T; t++) z[t] = u[t - k1] * u[t - k2];
            const double err = tl::readout_error(g.X, z, sp, ridge);
            g.mc_nl += std::max(0.0, 1 - err * err);
          }
        return g;
      };
      auto twin_of = [&](const fl::ProgrammableTankOptions& o) {
        fl::ProgrammableTank twin(fl::ProgrammableTank::linear_twin(o));
        twin.reset(seed);
        return twin.run_symbols(u);
      };
      const Regime bucket = study(options(false, false)), floor = study(options(true, false)), coil = study(options(false, true)), both = study(options(true, true));
      const auto cmp_coil = tl::compare(coil.X, twin_of(options(false, true)), u, y, sp, 6, ridge);
      const auto cmp = tl::compare(both.X, twin_of(options(true, true)), u, y, sp, 6, ridge);
      const double n_test = static_cast<double>(T - sp.train_end), sigma = 0.5 / std::sqrt(n_test);
      const double bound = 37.697 / n_test;  // χ²₁₅ at 0.999 over the test rows: the estimator's reach when the true capacity is 0
      const double excess = both.mc_nl - floor.mc_nl - coil.mc_nl;
      fl::ProgrammableTank configured(options(true, true));
      const auto& o = configured.options();

      Result r;
      r.summary = "With floor and field the tank's held-out XOR is " + num(both.xor_right) + " right and its nonlinear capacity " + num(both.mc_nl) +
                  "; the flat tank without the field has " + num(bucket.mc_nl) + ", the shaped floor alone " + num(floor.mc_nl) + ", the field alone " + num(coil.mc_nl) + ".";
      r.values = {value("xor_bucket", "XOR right: flat, no field", bucket.xor_right), value("xor_floor", "XOR right: shaped, no field", floor.xor_right),
                  value("xor_field", "XOR right: flat, field", coil.xor_right), value("xor_both", "XOR right: shaped, field", both.xor_right),
                  value("mc_nl_floor", "nonlinear capacity: shaped, no field", floor.mc_nl), value("mc_nl_field", "nonlinear capacity: flat, field", coil.mc_nl),
                  value("mc_nl_both", "nonlinear capacity: shaped, field", both.mc_nl), value("mc_lin_both", "linear memory capacity (20 delays): shaped, field", both.mc_lin)};
      r.series.push_back(fluids_detail::bars("capacity", "nonlinear capacity (15 products) by regime", "flat · shaped · field · shaped and field", "MC_nl", {"MC_nl"},
                                             {{bucket.mc_nl, floor.mc_nl, coil.mc_nl, both.mc_nl}}));
      r.series.push_back(fluids_detail::bars("errors", "held-out error on the product: the tank, its linear twin, a delay line", "tank · twin · delay line", "NRMSE", {"NRMSE"},
                                             {{cmp.system, cmp.linear_twin, cmp.delay_line}}));
      r.fields.push_back(fluids_detail::field("floor", "the tank's floor (depth)", "m", o.ny, o.nx, configured.depth()));
      const std::string src = "the author's \"Towards programmable fluid computation\", §6";
      if (!shaped)
        r.claims.push_back(undecided("gc.geography", "Pure geography (a shaped floor, no field) gives the tank a nonlinear capacity (0.1021 in the manuscript's run)", src,
                                     "the floor is flat (contrast 0)"));
      else
        r.claims.push_back(claim("gc.geography", "Pure geography (a shaped floor, no field) gives the tank a nonlinear capacity (0.1021 in the manuscript's run)", src,
                                 floor.mc_nl > bound,
                                 "MC_nl " + num(floor.mc_nl) + " against the reach of the held-out estimator for a true capacity of zero, χ²₁₅(0.999)/n_test = " + num(bound) +
                                     "; XOR right " + num(floor.xor_right) + " (chance 0.5 ± " + num(sigma) + "): without the field the tank is linear"));
      if (!field)
        r.claims.push_back(undecided("gc.field", "The interactive field makes the tank compute the product of past symbols, beyond its linear twin and a delay line", src,
                                     "the field is off (m_b or ρ is 0)"));
      else
        r.claims.push_back(claim("gc.field", "The interactive field makes the tank compute the product of past symbols, beyond its linear twin and a delay line", src,
                                 cmp_coil.system_wins() && coil.xor_right > 0.5 + 5 * sigma,
                                 "flat floor with the field: XOR right " + num(coil.xor_right) + "; NRMSE " + num(cmp_coil.system) + " against its twin's " +
                                     num(cmp_coil.linear_twin) + " and a delay line's " + num(cmp_coil.delay_line)));
      if (!shaped || !field)
        r.claims.push_back(undecided("gc.superadditive", "Floor and field together are super-additive: MC_nl(both) > MC_nl(floor) + MC_nl(field) (the manuscript: 1.0258 against 0.1021 + 0.4909)", src,
                                     "a lever is off"));
      else
        r.claims.push_back(claim("gc.superadditive", "Floor and field together are super-additive: MC_nl(both) > MC_nl(floor) + MC_nl(field) (the manuscript: 1.0258 against 0.1021 + 0.4909)", src,
                                 excess > bound,
                                 "MC_nl(both) − MC_nl(floor) − MC_nl(field) = " + num(both.mc_nl) + " − " + num(floor.mc_nl) + " − " + num(coil.mc_nl) + " = " + num(excess) +
                                     " (the estimator's reach " + num(bound) + ")"));
      oh::Workload& w = r.workload;
      const double pixels = static_cast<double>(o.camera_x * o.camera_y);
      w.duration = o.symbol_duration;                  // one symbol, one reading
      w.samples_in = static_cast<double>(o.paddles.size() + 1), w.bits_in = 1;  // the paddles and the coil carry one symbol
      w.samples_out = pixels, w.bits_out = 8 * pixels;  // a camera of 8-bit pixels (the profile's)
      w.run_error = 1 - both.xor_right;
      w.memory_bits = 32 * pixels;                      // the readout's weights read once a symbol
      // a digital machine computing the same reservoir: per step about 10 flops on each face (gradient, friction, update)
      // and 4 on each cell, then the readout's MACs on the pixels
      w.digital_operations = static_cast<double>(configured.steps_per_symbol()) * (10.0 * static_cast<double>(configured.faces()) + 4.0 * static_cast<double>(o.nx * o.ny)) +
                             2 * pixels;
      w.digital_memory_bits = 3 * 32.0 * static_cast<double>(o.nx * o.ny);
      w.source = "fluids.programmable-tank, seed " + std::to_string(seed);
      r.limits = {"linear long waves: the coil's friction is the tank's only nonlinearity", "the coil's friction law and m_b are declared, not derived from a fluid's rheology",
                  "the paddles', coil's and camera's power are not in programmable_tank.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------------- compiled router
  {
    Experiment e;
    e.id = "fluids.compiled-router";
    e.family = "fluids", e.substrate = "wave tank with a compiled floor", e.title = "A floor compiled to send two tones to two ports";
    e.header = "substrates/fluids/include/physical_computing/fluids/geography_compiler.hpp";
    e.model = "damped long waves on a floor H(x) in a 0.64 m square tank (physis::continuum::HeterogeneousWave), the floor of a design region compiled by normalised gradient ascent with the discrete adjoint";
    e.about = "A source on the tank's midline plays a tone at f₁ or at f₂, and two ports mirror each other across the midline. "
              "From a flat floor, where symmetry makes both contrasts zero, the floor is compiled so that f₁ reaches port A and f₂ "
              "port B, J = ln(E_A(f₁)/E_B(f₁)) + ln(E_B(f₂)/E_A(f₂)). Then the response at B to an impulse at A is set beside the "
              "response at A to an impulse at B: a linear floor stays reciprocal.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §2 and §5", "the author's manuscript \"Towards programmable fluid computation\", §5"};
    e.task = "route a tone at f₁ to port A and one at f₂ to port B";
    e.profile = "fluids.compiled-router";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"iterations", "compilation steps", "", 20, 0, 80, true, false, "each a forward and an adjoint solve per tone; the substrate's suite takes 40"},
        {"rate", "step size", "", 0.25, 0.02, 1, false, true, "the largest component's move per step; halved when J falls"},
        {"f1", "first tone f₁", "Hz", 3.2, 2, 4.5, false, false, "the manuscript's 3.2 Hz"},
        {"f2", "second tone f₂", "Hz", 6.2, 4.5, 8, false, false, "the manuscript's 6.2 Hz"},
        {"damping", "damping μ", "1/s", 1.5, 0.3, 4, false, false, "declared in geography_compiler.hpp"},
        {"depth_min", "shallowest floor H_min", "m", 0.05, 0.03, 0.12, false, false, "raised from the manuscript's 0.02 m so the shortest wave stays resolved"},
    };
    e.run = [](const Args& a) {
      fl::DualFrequencyRouterOptions o;
      o.f1 = a("f1"), o.f2 = a("f2"), o.damping = a("damping"), o.depth_min = a("depth_min");
      const fl::DualFrequencyRouter router(o);
      std::vector<double> z(router.variables(), 0.0);
      const auto flat = router.evaluate(z, false);
      const auto history = router.compile(z, a.count("iterations"), a("rate"));
      const auto ev = router.evaluate(z, false);
      const std::size_t A = o.port_a_j * o.n + o.port_i, B = o.port_b_j * o.n + o.port_i;
      const auto ab = router.impulse_response(z, A, B), ba = router.impulse_response(z, B, A);
      double diff = 0, peak = 0;
      for (std::size_t k = 0; k < ab.size(); k++) diff = std::max(diff, std::abs(ab[k] - ba[k])), peak = std::max(peak, std::abs(ab[k]));
      const double asymmetry = peak > 0 ? diff / peak : 0.0;
      const bool manuscript_tones = std::abs(o.f1 - 3.2) < 1e-9 && std::abs(o.f2 - 6.2) < 1e-9;

      Result r;
      r.summary = "After " + std::to_string(history.size()) + " steps the floor sends f₁ to port A by " + num(ev.contrast1_db) + " dB and f₂ to port B by " +
                  num(ev.contrast2_db) + " dB; the impulse responses A → B and B → A differ by " + num(asymmetry) + " of their peak.";
      r.values = {value("contrast1", "f₁ at A over B", ev.contrast1_db, "dB"), value("contrast2", "f₂ at B over A", ev.contrast2_db, "dB"),
                  value("flat1", "f₁ contrast on the flat floor", flat.contrast1_db, "dB"), value("flat2", "f₂ contrast on the flat floor", flat.contrast2_db, "dB"),
                  value("J", "objective J", ev.J), value("asymmetry", "|G(B ← A) − G(A ← B)| / max |G|", asymmetry),
                  value("step", "time step", router.step_size(), "s")};
      std::vector<double> it, Js;
      for (std::size_t k = 0; k < history.size(); k++) it.push_back(static_cast<double>(k + 1)), Js.push_back(history[k]);
      if (!it.empty()) r.series.push_back(series("compile", "the objective during compilation", "step", "", it, "J", "", {"J"}, {Js}));
      std::vector<double> t(ab.size());
      for (std::size_t k = 0; k < t.size(); k++) t[k] = static_cast<double>(k) * router.step_size();
      r.series.push_back(series("reciprocity", "impulse responses through the compiled floor", "time", "s", t, "height", "m", {"at B from A", "at A from B"}, {ab, ba}));
      r.fields.push_back(fluids_detail::field("floor", "the compiled floor (depth)", "m", o.n, o.n, router.depth(z), "sequential",
                                              "the design region spans columns " + std::to_string(o.design_lo) + " to " + std::to_string(o.design_hi - 1)));
      const std::string src = "the author's \"Programming geography: fluid computing materials\", §5";
      r.claims.push_back(claim("pg.router", "A compiled floor routes 3.2 Hz to one port and 6.2 Hz to the other, by +9.97 dB and +12.54 dB", src,
                               ev.contrast1_db >= 9.97 && ev.contrast2_db >= 12.54,
                               "contrasts " + num(ev.contrast1_db) + " dB and " + num(ev.contrast2_db) + " dB after " + std::to_string(history.size()) + " steps" +
                                   (manuscript_tones ? "" : " (tones " + num(o.f1) + " and " + num(o.f2) + " Hz, not the manuscript's)")));
      r.claims.push_back(claim("pg.direction", "A compiled geography can isolate one direction from the other", src + ", as the substrate's README §7.5 reads it",
                               asymmetry > 1e-6,
                               "the responses at B from A and at A from B differ by " + num(asymmetry) + " of their peak: the floor is a linear, time-invariant medium, so reciprocal"));
      oh::Workload& w = r.workload;
      w.duration = o.duration;                 // one tone played and its ports' energies read
      w.samples_in = 1, w.bits_in = 1;          // which tone
      w.samples_out = 2, w.bits_out = 1;        // the two ports; the answer is which is louder
      // a digital tone sorter: a Goertzel filter for each tone over the late window, sampled at 8 points per period of
      // the higher tone, about 4 operations a sample each
      w.digital_operations = 2 * 4 * (o.duration - o.window_start) * 8 * std::max(o.f1, o.f2);
      w.digital_memory_bits = 2 * 2 * 32;
      w.source = "fluids.compiled-router, deterministic";
      r.limits = {"linear long waves with reflecting walls and a declared uniform damping", "the wave maker's and the gauges' power are not in geography_compiler.hpp: the profile declares them",
                  "the floor's fabrication (one floor per program) is the profile's embodied energy"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------------------ sill channel
  {
    Experiment e;
    e.id = "fluids.sill-channel";
    e.family = "fluids", e.substrate = "channel over a sill", e.title = "XOR in a channel: the linear no-go and a nonlinear sill";
    e.header = "substrates/fluids/include/physical_computing/fluids/geography_compiler.hpp";
    e.model = "linear long waves in flux form along a 1 m channel on the manuscript's floor (its suite PG1), with or without the Borda–Carnot loss of a sudden expansion at the sill";
    e.about = "Two wave-makers send pulses weighted by bits b₁ and b₂ toward a shallow sill, and five probes read the surface at "
              "three times. While the medium is linear the four responses obey y(1,1) + y(0,0) = y(1,0) + y(0,1), so no affine "
              "readout reaches the signed XOR (its error is at least 1). With the expansion loss on, noisy trials train a readout on "
              "half the trials and test it on the rest.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §2 and §5 (suite PG1)", "Chow 1959, Open-Channel Hydraulics, for the expansion loss (geography_compiler.hpp)"};
    e.task = "the XOR of two wave-makers' bits";
    e.profile = "fluids.sill-channel";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"amplitude", "maker acceleration A", "m/s²", 2, 0.1, 16, false, true, "at each maker's centre"},
        {"noise", "probe noise", "m", 1e-4, 1e-6, 1e-3, false, true, "standard deviation per reading"},
        {"step_sill", "sill as a block", "", 0, 0, 1, true, false, "0: PG1's smooth sill; 1: a block 0.030 m deep with a sudden expansion at each end"},
        {"friction", "friction r", "1/s", 0.35, 0.05, 2, false, false, "PG1's damping"},
        {"trials", "noisy trials", "", 200, 40, 2000, true, false, "a multiple of four; half train"},
        {"ridge", "readout ridge", "", 1e-12, 1e-14, 1e-4, false, true, ""},
        {"seed", "seed", "", 5, 0, 1000, true, false, "the probes' noise"},
    };
    e.run = [](const Args& a) {
      fl::SillChannelOptions o;
      o.step_sill = a.count("step_sill") == 1, o.friction = a("friction");
      fl::SillChannelOptions lo = o;
      lo.borda_carnot = false;
      const fl::SillChannel ch(o), lin(lo);
      const double A = a("amplitude"), sigma = a("noise");
      const std::uint64_t seed = a.count("seed");
      auto responses = [&](const fl::SillChannel& c) {
        return std::vector<std::vector<double>>{c.respond(0, 0, A), c.respond(1, 0, A), c.respond(0, 1, A), c.respond(1, 1, A)};
      };
      const auto yn = responses(ch), yl = responses(lin);
      const std::size_t F = yl[0].size();
      const std::vector<double> signs{-1, 1, 1, -1};
      // the no-go: the least-squares affine readout of the linear channel's four responses, features scaled to unit size
      double top = 0;
      for (double v : yl[3]) top = std::max(top, std::abs(v));
      calx::linalg::Rectangular X4(4, F);
      for (std::size_t k = 0; k < 4; k++)
        for (std::size_t f = 0; f < F; f++) X4(k, f) = yl[k][f] / top;
      const auto p4 = tl::apply_readout(tl::fit_readout(X4, signs, 0, 4, 1e-14), X4);
      double mse = 0;
      for (std::size_t k = 0; k < 4; k++) mse += (p4[k] - signs[k]) * (p4[k] - signs[k]) / 4;
      // noisy trials, a readout trained on the first half and tested on the second
      const std::size_t N = std::max<std::size_t>(8, 4 * (a.count("trials") / 4));
      auto held_out = [&](const std::vector<std::vector<double>>& y) {
        calx::random::Stream z(seed, 2, 0, 0);
        calx::linalg::Rectangular X(N, F);
        std::vector<double> target(N);
        for (std::size_t k = 0; k < N; k++) {
          target[k] = signs[k % 4];
          for (std::size_t f = 0; f < F; f++) X(k, f) = y[k % 4][f] + sigma * z.normal();
        }
        const auto p = tl::apply_readout(tl::fit_readout(X, target, 0, N / 2, a("ridge")), X);
        return fluids_detail::sign_accuracy(p, target, N / 2, N);
      };
      const double acc = held_out(yn), acc_lin = held_out(yl);
      const double defect = ch.superposition_defect(A), defect_lin = lin.superposition_defect(A);
      double height = 0;
      for (double v : yn[3]) height = std::max(height, std::abs(v));
      const double crest = *std::min_element(ch.depth().begin(), ch.depth().end());
      std::vector<double> amps, defects;
      for (double s : {0.125, 0.25, 0.5, 1.0, 2.0, 4.0}) amps.push_back(s * A), defects.push_back(ch.superposition_defect(s * A));

      Result r;
      r.summary = "The linear channel's best affine readout has an XOR error of " + num(mse) + "; with the expansion loss its superposition defect is " + num(defect) +
                  " and a readout of noisy trials is right on " + num(acc) + " of held-out trials.";
      r.values = {value("mse_linear", "linear channel: least-squares XOR error (signed targets)", mse), value("accuracy", "held-out XOR right, expansion loss on", acc),
                  value("accuracy_linear", "held-out XOR right, linear channel", acc_lin), value("defect", "superposition defect, expansion loss on", defect),
                  value("defect_linear", "superposition defect, linear channel", defect_lin), value("height", "largest height at the probes", height, "m"),
                  value("crest", "shallowest depth", crest, "m")};
      r.series.push_back(series("defect", "superposition defect against the drive", "maker acceleration", "m/s²", amps, "defect", "", {"defect"}, {defects}));
      r.series.back().log_x = true, r.series.back().log_y = true;
      r.series.push_back(fluids_detail::bars("accuracy", "held-out XOR right: linear channel, expansion loss", "linear · expansion loss", "right", {"right"}, {{acc_lin, acc}}));
      const std::string src = "the author's \"Programming geography: fluid computing materials\", §5";
      r.claims.push_back(claim("pg.nogo", "In a linear medium no affine readout computes XOR: its mean squared error on the signed targets is at least 1", src, std::abs(mse - 1) < 1e-6,
                               "least squares on the four responses gives " + num(mse) + "; y(1,1) + y(0,0) − y(1,0) − y(0,1) vanishes to " + num(defect_lin) + " of y(1,1)"));
      r.claims.push_back(claim("pg.rescue", "A nonlinearity at the sill rescues XOR (here the Borda–Carnot expansion loss stands for the manuscript's nonlinear fluxes and compliant sill)", src,
                               acc >= 0.9,
                               "held-out XOR right " + num(acc) + " (the linear channel " + num(acc_lin) + ") under probe noise " + num(sigma) + " m; the loss's superposition defect is " +
                                   num(defect) + " of the response at A = " + num(A) + " m/s²"));
      oh::Workload& w = r.workload;
      w.duration = *std::max_element(o.read_times.begin(), o.read_times.end());  // the pulses' run to the last reading
      w.samples_in = 2, w.bits_in = 2;
      w.samples_out = static_cast<double>(F), w.bits_out = 12 * static_cast<double>(F);  // probes read at 12 bits (the profile's)
      w.run_error = 1 - acc;
      w.memory_bits = 32 * static_cast<double>(F);  // the readout's weights
      w.digital_operations = 1;                      // a digital XOR of the two bits: one gate
      w.digital_memory_bits = 2;
      w.source = "fluids.sill-channel, seed " + std::to_string(seed);
      r.limits = {"linear long waves without Saint-Venant advection; the expansion loss is quasi-steady and none is taken on contraction",
                  "the manuscript's compliant sill N(η) = −β η³/(η₀² + η²) is not built: no mechanism is stated for it",
                  "the wave-makers' and probes' power are not in geography_compiler.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // -------------------------------------------------------------------------------------------------------- dujiangyan
  {
    Experiment e;
    e.id = "fluids.dujiangyan";
    e.family = "fluids", e.substrate = "passive hydraulic works", e.title = "Dujiangyan divides a flood, and a floor under failing control";
    e.header = "substrates/fluids/include/physical_computing/fluids/dujiangyan.hpp";
    e.model = "Manning's normal flow in rectangular channels, a broad-crested spillway and a critical choke, solved quasi-steadily each hour (declared, illustrative geometry, not the surveyed works)";
    e.about = "Floods with lognormal peaks pass the works hour by hour: the Fish Mouth divides the river by stage, the spillway "
              "returns the inner channel's excess, and the Bottle-Neck feeds the canal. Four architectures are compared by the "
              "canal's peak Froude number: the river uncontrolled, an active sluice that fails with probability p, the passive "
              "works, and the works with the sluice. Theorem 7.1 says the passive works are a floor under any failing control "
              "where the canal's Froude number rises with its discharge (depth below b/6).";
    e.sources = {"the author's manuscript \"Towards programmable fluid computation\", §7 and its Theorem 7.1",
                 "Chow 1959, Open-Channel Hydraulics, for Manning's formula; Henderson 1966, Open Channel Flow, for the broad-crested weir (dujiangyan.hpp)"};
    e.task = "divide a flood so that the canal stays below its peak Froude number";
    e.profile = "fluids.dujiangyan";
    e.rule = "none";
    e.baseline = "digital.fp32-45nm";
    e.params = {
        {"canal_width", "canal width b_c", "m", 100, 10, 200, false, true, "the theorem's hypothesis needs every flood shallower than b_c/6"},
        {"peak", "median flood peak", "m³/s", 2000, 200, 8000, false, true, "peaks lognormal about it"},
        {"spread", "spread of ln peak", "", 0.6, 0, 1.2, false, false, ""},
        {"sluice", "sluice capacity u_max", "m³/s", 300, 0, 1000, false, false, "what the controller diverts from the canal when online"},
        {"p_fail", "controller failure probability", "", 0.25, 0, 1, false, false, "each hour, for the active and co-designed means"},
        {"floods", "floods", "", 40, 5, 200, true, false, "each a gamma hydrograph of 72 hours peaking at hour 18"},
        {"seed", "seed", "", 41, 0, 1000, true, false, "peaks from stream (seed, 1), hourly draws from (seed + 1, 1), as the check"},
    };
    e.run = [](const Args& a) {
      fl::DujiangyanOptions o;
      o.canal_width = a("canal_width");
      const fl::Dujiangyan works(o);
      using Arch = fl::Dujiangyan::Architecture;
      const std::uint64_t seed = a.count("seed");
      calx::random::Stream peaks(seed, 1, 0, 0), draws(seed + 1, 1, 0, 0);
      const double ps[6] = {0, 0.1, 0.25, 0.5, 0.75, 1};
      const double u_max = a("sluice"), p_fail = a("p_fail"), limit = works.froude_limit();
      const std::size_t floods = a.count("floods");
      bool sandwich = true, monotone = true, blackout = true;
      std::size_t beyond = 0;
      double mean[4] = {0, 0, 0, 0};
      std::vector<double> hours, river, canal, outer, spilled;
      for (std::size_t k = 0; k < floods; k++) {
        const double peak = a("peak") * std::exp(a("spread") * peaks.normal());
        const auto Q = fl::Dujiangyan::hydrograph(150, peak, 18, 3, 72);
        bool within = true;
        for (double q : Q) within = within && q < limit;
        beyond += within ? 0 : 1;
        std::vector<double> u(Q.size());
        for (double& v : u) v = draws.uniform();
        const double un = works.peak_froude(Q, Arch::uncontrolled, u_max, 0, u), pas = works.peak_froude(Q, Arch::passive, u_max, 0, u);
        const double best = works.peak_froude(Q, Arch::codesigned, u_max, 0, u);
        double last = best;
        for (double p : ps) {
          const double co = works.peak_froude(Q, Arch::codesigned, u_max, p, u);
          sandwich = sandwich && best <= co && co <= pas;
          monotone = monotone && co >= last;
          last = co;
        }
        blackout = blackout && works.peak_froude(Q, Arch::codesigned, u_max, 1, u) == pas && works.peak_froude(Q, Arch::active, u_max, 1, u) == un;
        const double n = static_cast<double>(floods);
        mean[0] += un / n, mean[1] += works.peak_froude(Q, Arch::active, u_max, p_fail, u) / n, mean[2] += pas / n;
        mean[3] += works.peak_froude(Q, Arch::codesigned, u_max, p_fail, u) / n;
        if (k == 0)
          for (std::size_t t = 0; t < Q.size(); t++) {
            const auto d = works.divide(Q[t]);
            hours.push_back(static_cast<double>(t)), river.push_back(Q[t]), canal.push_back(d.canal), outer.push_back(d.outer), spilled.push_back(d.spilled);
          }
      }
      std::vector<double> flows, share;
      for (int k = 0; k <= 40; k++) {
        const double q = 10 * std::pow(10.0, 3.0 * k / 40.0);
        flows.push_back(q), share.push_back(works.divide(q).inner / q);
      }
      const double share_flood = works.divide(1e4).inner / 1e4;
      const double low = *std::max_element(share.begin(), share.end());
      const double deep = 2 * limit, fr_before = works.canal_froude(deep), fr_after = works.canal_froude(deep * 2 / 3);

      Result r;
      r.summary = "Over " + std::to_string(floods) + " floods the canal's mean peak Froude number is " + num(mean[0]) + " uncontrolled and " + num(mean[2]) +
                  " behind the passive works; " + std::to_string(beyond) + " floods run deeper than the theorem's hypothesis allows.";
      r.values = {value("fr_uncontrolled", "mean peak Froude: uncontrolled", mean[0]), value("fr_active", "mean peak Froude: active sluice at p_fail", mean[1]),
                  value("fr_passive", "mean peak Froude: passive works", mean[2]), value("fr_codesigned", "mean peak Froude: works and sluice at p_fail", mean[3]),
                  value("share_flood", "inner share at 10⁴ m³/s", share_flood), value("froude_limit", "discharge of the canal's greatest Froude number (depth b_c/6)", limit, "m³/s"),
                  value("beyond", "floods beyond the hypothesis", static_cast<double>(beyond))};
      r.series.push_back(fluids_detail::bars("froude", "mean peak Froude number by architecture", "uncontrolled · active · passive · works and sluice", "Fr", {"Fr"},
                                             {{mean[0], mean[1], mean[2], mean[3]}}));
      r.series.push_back(series("division", "the first flood through the works", "hour", "h", hours, "discharge", "m³/s", {"river", "canal", "outer river", "spilled"},
                                {river, canal, outer, spilled}));
      r.series.push_back(series("share", "the Fish Mouth's inner share", "river discharge", "m³/s", flows, "inner share", "", {"inner share"}, {share}));
      r.series.back().log_x = true;
      const std::string src = "the author's \"Towards programmable fluid computation\", §7";
      r.claims.push_back(claim("dj.fourtosix", "The Fish Mouth sends six tenths of the river inner at low water and four tenths at flood (the works' \"four to six\")", src,
                               low >= 0.6 && std::abs(share_flood - 0.4) < 0.02,
                               "the inner share falls from " + num(low) + " to " + num(share_flood) + " at 10⁴ m³/s; the declared widths b_i/b_o = 2/3 set the flood limit 0.4"));
      r.claims.push_back(claim("dj.theorem", "Theorem 7.1: the passive works are a floor under any failing control, Fr(works and sluice, p = 0) ≤ Fr(works and sluice, p) ≤ Fr(works), monotone in p, exact at p = 1",
                               src + ", Theorem 7.1", sandwich && monotone && blackout,
                               "sandwich " + std::string(sandwich ? "held" : "failed") + ", monotone " + std::string(monotone ? "held" : "failed") + ", blackout " +
                                   std::string(blackout ? "exact" : "not exact") + " on " + std::to_string(floods) + " floods at p = 0, 0.1, 0.25, 0.5, 0.75, 1; " +
                                   std::to_string(beyond) + " of them beyond the hypothesis"));
      r.claims.push_back(claim("dj.hypothesis", "The theorem's hypothesis, a canal whose Froude number rises with its discharge, holds for these floods", src + ", Theorem 7.1", beyond == 0,
                               std::to_string(beyond) + " floods pass " + num(limit) + " m³/s, beyond which the canal deepens past b_c/6; there, diverting a third of " + num(deep) +
                                   " m³/s takes the Froude number from " + num(fr_before) + " to " + num(fr_after)));
      oh::Workload& w = r.workload;
      w.duration = 72 * 3600.0;   // one flood, hourly
      w.core_energy = 0;          // no power: the river's own head moves the water (dujiangyan.hpp's describe() declares power 0)
      w.samples_in = 0, w.samples_out = 0;  // the river is its own input and the canal's water its output: nothing is converted
      // a digital machine computing the same division: per hour Brent's roots for the stage and the pool and Manning's
      // normal depth for the Froude number, about three roots of 40 evaluations of 20 flops
      w.digital_operations = 72 * 3 * 40 * 20.0;
      w.digital_memory_bits = 72 * 2 * 64.0;
      w.source = "fluids.dujiangyan, seed " + std::to_string(seed);
      r.limits = {"steady laws each hour: no storage in the pool, no routing, no backwater from the neck", "the geometry is declared and illustrative, not the surveyed works",
                  "no sediment: the works' vortex that throws sand over the spillway is not modelled",
                  "a digital machine computes the canal's flow, not the water: the comparison is with a computation of the division"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------------- sediment memory
  {
    Experiment e;
    e.id = "fluids.sediment-memory";
    e.family = "fluids", e.substrate = "flow network with mud walls", e.title = "A crossbar of mud tubes written by flow and read by flow";
    e.header = "substrates/fluids/include/physical_computing/fluids/sediment_memory.hpp";
    e.model = "Hagen–Poiseuille tubes on Kirchhoff's network (physis), mud walls eroded at Partheniades's excess-shear rate above τ_c, Runge–Kutta on the radii";
    e.about = "A 3 × 3 crossbar of mud tubes is written tube by tube, each held at its own flow until its wall shear falls to the "
              "critical stress, and then read: pressures at the inputs, outflows at the outputs, a matrix–vector product by "
              "Kirchhoff's law. A read whose shear stays below τ_c should leave the program exactly as it was. Then three mud tubes "
              "in parallel are written without addressing, from a source of fixed flow, and the share the widest takes is read.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §3",
                 "Partheniades 1965, Erosion and deposition of cohesive soils, J. Hydraulics Division ASCE 91 (sediment_memory.hpp)"};
    e.task = "a 3 × 3 matrix–vector product read from a written crossbar";
    e.profile = "fluids.sediment-memory";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"read_pressure", "read pressure", "Pa", 0.05, 0.005, 50, false, true, "at each input; the read's wall shear must stay below τ_c"},
        {"read_time", "read time", "s", 1.0, 0.1, 100, false, true, "how long a read is held"},
        {"write_scale", "write flows", "", 1.0, 0.5, 3, false, false, "multiplies the crossbar's write flows (1.5 to 12 times a fresh tube's threshold flow)"},
        {"write_steps", "write steps", "", 1500, 300, 6000, true, false, "Runge–Kutta steps of the addressed write"},
        {"critical_shear", "critical shear τ_c", "Pa", 0.1, 0.02, 1, false, true, "declared for a soft cohesive bed"},
        {"flow_multiple", "unaddressed write flow", "", 6, 2, 20, false, false, "the source's flow in units of a 1 mm tube's threshold flow"},
        {"spread", "spread of radii", "", 0.02, 0.002, 0.1, false, true, "the three parallel tubes start at r(1 − s), r, r(1 + s)"},
    };
    e.run = [](const Args& a) {
      sd::SedimentMemoryOptions o;
      o.critical_shear = a("critical_shear");
      const double pi = std::numbers::pi, mu = o.viscosity, tc = o.critical_shear, r0 = 0.8e-3, len = 0.1;
      std::vector<sd::SedimentTube> tubes;
      for (std::size_t i = 0; i < 3; i++)
        for (std::size_t j = 0; j < 3; j++) tubes.push_back({i, 3 + j, len, r0, sd::Wall::mud, 0.0});
      sd::SedimentMemory net(o, 6, tubes);
      const double base = pi * tc * r0 * r0 * r0 / (4 * mu);  // the flow at which a fresh tube sits at τ_c
      const double factor[9] = {1.5, 4, 9, 2, 6, 3, 12, 2.5, 5};
      std::vector<double> Q(9);
      for (std::size_t k = 0; k < 9; k++) Q[k] = a("write_scale") * factor[k] * base;
      const double h = 0.05 * std::max(r0, net.peak_radius(Q[0])) / (3 * net.erodibility() * tc);
      double write_energy = 0;  // the viscous dissipation Σ Q²/g over the write
      for (std::size_t n = 0; n < a.count("write_steps"); n++) {
        for (std::size_t k = 0; k < 9; k++) write_energy += Q[k] * Q[k] / net.conductance(net.tubes()[k]) * h;
        net.step_imposed(h, Q);
      }
      // the program read column by column, against the closed form π r*⁴/(8 μ ℓ), r* = max(r₀, (4 μ Q/(π τ_c))^{1/3})
      const double p = a("read_pressure");
      std::vector<double> G(9);
      double program_error = 0, read_shear = 0;
      for (std::size_t i = 0; i < 3; i++) {
        std::vector<double> pin(3, 0.0);
        pin[i] = p;
        const auto out = net.read({0, 1, 2}, pin, {3, 4, 5});
        for (std::size_t j = 0; j < 3; j++) {
          G[i * 3 + j] = out[j] / p;
          const double rs = std::max(r0, net.peak_radius(Q[i * 3 + j]));
          program_error = std::max(program_error, std::abs(G[i * 3 + j] / (pi * std::pow(rs, 4) / (8 * mu * len)) - 1));
        }
      }
      const sd::SedimentMemory::Fixed all = {{0, p}, {1, p}, {2, p}, {3, 0.0}, {4, 0.0}, {5, 0.0}};
      for (std::size_t i = 0; i < 3; i++) {
        sd::SedimentMemory::Fixed one = {{3, 0.0}, {4, 0.0}, {5, 0.0}};
        for (std::size_t k = 0; k < 3; k++) one.push_back({k, k == i ? p : 0.0});
        read_shear = std::max(read_shear, net.max_shear(one));
      }
      read_shear = std::max(read_shear, net.max_shear(all));
      const auto read_solution = net.flows(all);
      // reads held on a copy of the program: each column and then all inputs, for the read time each
      sd::SedimentMemory copy = net;
      for (std::size_t i = 0; i < 4; i++) {
        sd::SedimentMemory::Fixed f = {{3, 0.0}, {4, 0.0}, {5, 0.0}};
        for (std::size_t k = 0; k < 3; k++) f.push_back({k, (i == 3 || k == i) ? p : 0.0});
        for (int n = 0; n < 100; n++) copy.step(a("read_time") / 100, f);
      }
      bool unchanged = true;
      double moved = 0;
      for (std::size_t k = 0; k < 9; k++) {
        unchanged = unchanged && copy.tubes()[k].radius == net.tubes()[k].radius;
        moved = std::max(moved, std::abs(copy.tubes()[k].radius / net.tubes()[k].radius - 1));
      }
      // an unaddressed write: three mud tubes in parallel from a source of fixed flow
      const double s = a("spread");
      std::vector<sd::SedimentTube> par = {{0, 1, len, 1e-3 * (1 - s), sd::Wall::mud, 0.0}, {0, 1, len, 1e-3, sd::Wall::mud, 0.0}, {0, 1, len, 1e-3 * (1 + s), sd::Wall::mud, 0.0}};
      sd::SedimentMemory channel(o, 2, par);
      const double Qtot = a("flow_multiple") * pi * tc * 1e-9 / (4 * mu);
      const std::vector<double> inj{Qtot, -Qtot};
      const double hc = 0.05 * 1e-3 / (3 * channel.erodibility() * tc);
      std::vector<double> times, rad[3];
      for (int n = 0; n <= 4000; n++) {
        if (n % 40 == 0) {
          times.push_back(n * hc);
          for (std::size_t k = 0; k < 3; k++) rad[k].push_back(1e3 * channel.tubes()[k].radius);
        }
        if (n < 4000) channel.step(hc, {{1, 0.0}}, inj);
      }
      const auto qc = channel.flows({{1, 0.0}}, inj).flow;
      const double widest = std::max({std::abs(qc[0]), std::abs(qc[1]), std::abs(qc[2])}) / Qtot;

      Result r;
      r.summary = "The written crossbar reads back its conductances to " + num(program_error) + "; a read at " + num(p) + " Pa (wall shear " + num(read_shear) +
                  " Pa against τ_c " + num(tc) + " Pa) " + (unchanged ? "leaves the program as it was" : "moves the walls") + "; an unaddressed write gives the widest tube " +
                  num(widest) + " of the flow.";
      r.values = {value("program_error", "read against π r*⁴/(8 μ ℓ), largest relative error", program_error), value("read_shear", "largest wall shear of the reads", read_shear, "Pa"),
                  value("moved", "largest relative change of a radius after the reads", moved), value("write_energy", "viscous dissipation of the addressed write", write_energy, "J"),
                  value("read_energy", "dissipation of a read", read_solution.dissipation * a("read_time"), "J"), value("widest", "unaddressed write: the widest tube's share", widest)};
      r.series.push_back(series("channelisation", "radii during an unaddressed write", "time", "s", times, "radius", "mm", {"narrower", "middle", "wider"}, {rad[0], rad[2], rad[1]}));
      r.series.push_back(fluids_detail::bars("shares", "unaddressed write: each tube's share of the flow", "narrower · middle · wider", "share", {"share"},
                                             {{std::abs(qc[0]) / Qtot, std::abs(qc[1]) / Qtot, std::abs(qc[2]) / Qtot}}));
      r.fields.push_back(fluids_detail::field("program", "the crossbar's conductances read (inputs by rows)", "m³/(s Pa)", 3, 3, G));
      const std::string src = "the author's \"Programming geography: fluid computing materials\", §3";
      if (read_shear >= tc)
        r.claims.push_back(undecided("pg.nondestructive", "A read whose wall shear stays below the critical stress leaves the program exactly as it was", src,
                                     "the read's shear " + num(read_shear) + " Pa reaches τ_c = " + num(tc) + " Pa, outside the claim's hypothesis; the radii moved by up to " + num(moved)));
      else
        r.claims.push_back(claim("pg.nondestructive", "A read whose wall shear stays below the critical stress leaves the program exactly as it was", src, unchanged,
                                 "four reads of " + num(a("read_time")) + " s at " + num(p) + " Pa (shear up to " + num(read_shear) + " Pa) leave every radius " +
                                     (unchanged ? "bit for bit as it was" : "changed by up to " + num(moved))));
      r.claims.push_back(claim("pg.channel", "An unaddressed write channelises: the flow gathers into one tube", src + ", as the substrate's README §7.5 reads it", widest >= 0.9,
                               "the widest of three tubes carries " + num(widest) + " of the flow (taken as channelised at 0.9 or more); the others freeze below τ_c"));
      oh::Workload& w = r.workload;
      w.duration = a("read_time");                                     // one read
      w.core_energy = read_solution.dissipation * a("read_time");     // its viscous dissipation, Σ g Δp², over the read
      w.samples_in = 3, w.bits_in = 3 * 8;                             // three pressures set at 8 bits (the profile's)
      w.samples_out = 3, w.bits_out = 3 * 8;                           // three outflows read at 8 bits
      w.digital_operations = 18;                                       // a digital 3 × 3 matrix–vector product: 9 multiply–accumulates
      w.digital_memory_bits = 9 * 8;                                   // the matrix at 8 bits
      w.source = "fluids.sediment-memory, deterministic";
      r.limits = {"laminar Poiseuille flow; a mud wall erodes uniformly along its tube and never deposits", "the write's energy is a value, not in the account: a program is written once for many reads",
                  "the pumps that hold the read pressures and the flowmeters are not in sediment_memory.hpp: the profile declares them"};
      return r;
    };
    c.add(std::move(e));
  }

  // -------------------------------------------------------------------------------------------------------- wax pixel
  {
    Experiment e;
    e.id = "fluids.wax-pixel";
    e.family = "fluids", e.substrate = "phase-change wax pixel", e.title = "A wax pixel melted by the Sun";
    e.header = "substrates/fluids/include/physical_computing/fluids/eco_valves.hpp";
    e.model = "a beeswax slab with biochar melted from its upper face, the one-dimensional Stefan problem by the enthalpy method, under sunlight through a mask and losing heat by convection";
    e.about = "A layer of wax under a bistable mask is a latching pixel of bathymetry: sunlight through the mask melts it to a "
              "depth. The solver runs until the wanted depth has melted. Conservation alone bounds the time from below: melting "
              "Δh needs ρ L_eff Δh of absorbed heat, so τ ≥ ρ L_eff Δh/(α 𝒯 I) whatever the conduction.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §9 (its material M03)", "Carslaw and Jaeger 1959, Conduction of Heat in Solids, §11.2 (eco_valves.hpp)"};
    e.task = "write one pixel by melting it";
    e.profile = "fluids.wax-pixel";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"irradiance", "irradiance I", "W/m²", 900, 600, 1200, false, false, "the manuscript's upper figure is 900"},
        {"transmittance", "mask transmittance 𝒯", "", 0.85, 0.6, 1, false, false, "the manuscript's"},
        {"depth", "wax layer", "m", 2e-3, 1e-3, 4e-3, false, false, "insulated beneath"},
        {"target", "share to melt", "", 0.6, 0.05, 0.95, false, false, "1.2 mm of the 2 mm layer, as the check"},
        {"biochar", "biochar mass fraction", "", 0.08, 0, 0.3, false, false, "carries no latent heat"},
        {"cells", "cells", "", 80, 20, 100, true, false, "the explicit step falls as the square of the cell"},
        {"area", "pixel area", "m²", 1e-4, 1e-6, 1e-2, false, true, "for the energy of a write"},
    };
    e.run = [](const Args& a) {
      fl::PhaseChangeOptions o;
      o.irradiance = a("irradiance"), o.transmittance = a("transmittance"), o.depth = a("depth"), o.biochar = a("biochar"), o.cells = a.count("cells");
      fl::PhaseChangeSlab slab(o);
      slab.set_uniform(o.ambient);
      const double target = a("target") * o.depth, bound = slab.melt_time_bound(target), dt = slab.stable_step();
      // melting needs the absorbed flux to beat convection at the melting point; else the layer never melts
      const bool can_melt = slab.absorbed() > o.convection * (o.melting - o.ambient);
      const double limit = std::min(3e4, 12 * bound);
      const double e0 = slab.stored();
      double t = 0, entered = 0;
      std::vector<double> times, melted, surface;
      const auto every = std::max<std::size_t>(1, static_cast<std::size_t>(std::ceil(limit / dt / 400)));
      std::size_t n = 0;
      while (can_melt && slab.melt_depth() < target && t < limit) {
        if (n % every == 0) times.push_back(t), melted.push_back(1e3 * slab.melt_depth()), surface.push_back(slab.temperature(0));
        entered += slab.step_sunlit(dt), t += dt, n++;
      }
      times.push_back(t), melted.push_back(1e3 * slab.melt_depth()), surface.push_back(slab.temperature(0));
      const bool reached = slab.melt_depth() >= target;
      std::vector<double> profile(o.cells);
      for (std::size_t i = 0; i < o.cells; i++) profile[i] = slab.temperature(i);

      Result r;
      r.summary = reached ? "The sunlit wax melts " + num(1e3 * target) + " mm in " + num(t) + " s; conservation alone needs at least " + num(bound) + " s."
                          : "The sunlit wax does not melt " + num(1e3 * target) + " mm within " + num(t) + " s (conservation's least time " + num(bound) + " s).";
      r.values = {value("time", "time to melt", reached ? t : -1, "s", reached ? "" : "not reached: −1"), value("bound", "conservation's least time ρ L_eff Δh/(α𝒯I)", bound, "s"),
                  value("absorbed", "absorbed flux α𝒯I", slab.absorbed(), "W/m²"), value("entered", "heat entered", entered, "J/m²"),
                  value("stored", "stored enthalpy's change", slab.stored() - e0, "J/m²"), value("melted", "melted depth", slab.melt_depth(), "m")};
      r.series.push_back(series("melt", "the melt front under sunlight", "time", "s", times, "melted depth", "mm", {"melted depth"}, {melted}));
      r.series.push_back(series("surface", "the upper face's temperature", "time", "s", times, "temperature", "K", {"surface"}, {surface}));
      r.fields.push_back(fluids_detail::field("temperature", "temperature through the layer at the end (top row the sunlit face)", "K", o.cells, 1, profile, "sequential"));
      r.claims.push_back(claim("pg.wax18", "A wax pixel melts its 1.2 mm under sunlight in τ_sw = 18 s", "the author's \"Programming geography: fluid computing materials\", §9",
                               reached && t <= 18,
                               (reached ? "the solver melts " + num(1e3 * target) + " mm in " + num(t) + " s" : "the layer does not melt within " + num(t) + " s") +
                                   "; conservation alone needs " + num(bound) + " s at " + num(slab.absorbed()) + " W/m² absorbed"));
      oh::Workload& w = r.workload;
      w.duration = t;                                // the write
      w.core_energy = entered * a("area");           // the absorbed sunlight that entered the pixel (not drawn from a plug)
      w.samples_in = 1, w.bits_in = 1;                // the mask's state
      w.samples_out = 1, w.bits_out = 1;              // melted or not
      w.erased_bits = 1;                              // the pixel's former state is overwritten
      w.success = reached ? 1 : 0;
      w.digital_operations = 1;                       // a digital write of one bit
      w.digital_memory_bits = 1;
      w.source = "fluids.wax-pixel, deterministic";
      r.limits = {"one-dimensional melting with no convection in the melt; one conductivity and heat capacity for both phases",
                  "the core's energy is sunlight, free at the plug; the mask's write and hold are the profile's (the manuscript's PG5 figures)"};
      return r;
    };
    c.add(std::move(e));
  }

  // --------------------------------------------------------------------------------------------- electrowetting valve
  {
    Experiment e;
    e.id = "fluids.electrowetting-valve";
    e.family = "fluids", e.substrate = "capillary stop valve opened by electrowetting", e.title = "A valve opened by electrowetting";
    e.header = "substrates/fluids/include/physical_computing/fluids/eco_valves.hpp";
    e.model = "Young–Lippmann on a series dielectric stack (anodic alumina under a wax coat), cos θ(V) = cos θ₀ + c V²/(2γ), and Laplace's burst pressure of the meniscus";
    e.about = "A hydrophobic channel holds water back until the voltage on its walls brings cos θ to zero. Charging the electrode "
              "draws c A V² from the supply, so a switch costs 2γ A Δ(cos θ) for any stack: a higher permittivity lowers the "
              "voltage, not the energy. The valve is also set on the manuscript's wall-plug table (PG5) against edge CMOS.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §6 (suite PG5, Table 3) and §9 (its material M05)",
                 "Mugele and Baret 2005, Electrowetting: from basics to applications, J. Phys.: Condens. Matter 17, R705–R774 (eco_valves.hpp)"};
    e.task = "open a valve and hold it open";
    e.profile = "fluids.electrowetting-valve";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"contact_angle", "contact angle θ₀", "°", 110, 95, 130, false, false, "the manuscript's 105–112°"},
        {"oxide_permittivity", "oxide permittivity κ", "", 9, 2, 60, false, true, "anodic alumina, the manuscript's 9"},
        {"oxide_thickness", "oxide thickness", "m", 100e-9, 10e-9, 2e-6, false, true, ""},
        {"coat_thickness", "wax coat thickness", "m", 40e-9, 1e-9, 1e-6, false, true, "carnauba wax, κ = 2.5"},
        {"area", "electrode area", "m²", 1e-6, 1e-8, 1e-2, false, true, ""},
        {"leakage", "leakage current", "A", 1e-9, 1e-12, 1e-6, false, true, "the manuscript's \"nanoampere leakage\""},
        {"hold_time", "hold time", "s", 1, 1e-3, 86400, false, true, "how long the valve is held open in a run"},
    };
    e.run = [](const Args& a) {
      const double pi = fl::eco_constants::pi;
      fl::ElectrowettingOptions o;
      o.contact_angle = a("contact_angle") * pi / 180, o.oxide_permittivity = a("oxide_permittivity"), o.oxide_thickness = a("oxide_thickness");
      o.coat_thickness = a("coat_thickness"), o.area = a("area"), o.leakage = a("leakage");
      const fl::ElectrowettingValve v(o);
      const double V = v.opening_voltage(), E = v.switch_energy(V), P = v.hold_power(V);
      fl::ElectrowettingOptions hi = o;
      hi.oxide_permittivity *= 10;
      const fl::ElectrowettingValve vh(hi);
      const double Vh = vh.opening_voltage(), Eh = vh.switch_energy(Vh);
      const double per_area = E / o.area, area_for = 0.8e-3 / per_area;
      // the manuscript's PG5 row for this valve (write 0.0008 J, hold 0.00012 W, readout and housekeeping 0.002 W) and
      // edge CMOS (0.35 W, a flash write of 0.001 J) over a day; then the same with this model's write and hold
      const double day = 86400, aux = 0.0020;
      auto day_account = [&](double write, double hold) {
        pcc::WallPlugAccount s;
        s.add({"write the program", pcc::Boundary::memory_io, write, pcc::Basis::declared, "the manuscript's Table 3"});
        s.add({"hold the state", pcc::Boundary::drive, hold * day, pcc::Basis::declared, "the manuscript's Table 3"});
        s.add({"readout and housekeeping", pcc::Boundary::conversion, aux * day, pcc::Basis::declared, "the manuscript's Table 3"});
        return s;
      };
      pcc::WallPlugAccount cmos;
      cmos.add({"edge CMOS", pcc::Boundary::core, 0.35 * day, pcc::Basis::declared, "the manuscript's Table 3"});
      cmos.add({"flash reconfiguration", pcc::Boundary::memory_io, 0.001, pcc::Basis::declared, "the manuscript's Table 3"});
      const auto table = day_account(0.0008, 0.00012), model = day_account(E, P);
      const double ratio_table = pcc::advantage(table, cmos, 1, 1).ratio, ratio_model = pcc::advantage(model, cmos, 1, 1).ratio;
      const double aux_share = aux * day / model.total();
      std::vector<double> volts, burst;
      for (int k = 0; k <= 60; k++) volts.push_back(1.3 * V * k / 60), burst.push_back(v.burst_pressure(volts.back()));
      std::vector<double> kappas, rel_v, rel_e;
      for (double s : {0.25, 0.5, 1.0, 2.0, 4.0, 8.0}) {
        fl::ElectrowettingOptions q = o;
        q.oxide_permittivity *= s;
        const fl::ElectrowettingValve vq(q);
        kappas.push_back(q.oxide_permittivity), rel_v.push_back(vq.opening_voltage() / V), rel_e.push_back(vq.switch_energy(vq.opening_voltage()) / E);
      }

      Result r;
      r.summary = "The valve holds " + num(v.burst_pressure(0)) + " Pa at rest and opens at " + num(V) + " V for " + num(E) + " J a switch; ten times the oxide's permittivity opens it at " +
                  num(Vh) + " V for " + num(Eh) + " J.";
      r.values = {value("voltage", "opening voltage", V, "V"), value("burst", "burst pressure at 0 V", v.burst_pressure(0), "Pa"),
                  value("capacitance", "stack capacitance", v.capacitance(), "F/m²"), value("energy", "energy per switch", E, "J"),
                  value("per_area", "energy per switch per electrode area", per_area, "J/m²"), value("area_for", "electrode area for the manuscript's 0.8 mJ", area_for, "m²"),
                  value("hold", "hold power", P, "W"), value("ratio_model", "a day against edge CMOS, this model's write and hold", ratio_model)};
      r.series.push_back(series("burst", "the pressure the meniscus holds back", "voltage", "V", volts, "burst pressure", "Pa", {"burst pressure"}, {burst}));
      r.series.push_back(series("stack", "the oxide's permittivity: voltage and energy, relative to this stack", "oxide permittivity", "", kappas, "relative", "",
                                {"opening voltage", "energy per switch"}, {rel_v, rel_e}));
      r.series.back().log_x = true;
      const std::string src = "the author's \"Programming geography: fluid computing materials\"";
      r.claims.push_back(claim("pg.ewod.energy", "A switch of the electrowetting valve costs 0.8 mJ", src + ", §6, Table 3 (PG5)", E >= 0.4e-3 && E <= 1.6e-3,
                               "the model gives " + num(E) + " J on " + num(o.area) + " m² (taken as agreeing within a factor of two); 0.8 mJ needs " + num(area_for) + " m² of electrode"));
      r.claims.push_back(claim("pg.ewod.permittivity", "A high-permittivity dielectric makes the valve cheaper to switch", src + ", §9, as the substrate's README §7.5 reads it",
                               Eh < E * (1 - 1e-9),
                               "ten times the permittivity lowers the voltage from " + num(V) + " to " + num(Vh) + " V; the energy goes from " + num(E) + " to " + num(Eh) +
                                   " J, 2γ A Δ(cos θ) for any stack"));
      r.claims.push_back(claim("pg5.ewod", "Over a day the latching electrowetting valve uses 165.09 times less energy than edge CMOS", src + ", §6, Table 3 (PG5)",
                               std::abs(ratio_model / 165.09 - 1) < 0.1,
                               "the table's own figures give " + num(ratio_table) + "; this model's write and hold give " + num(ratio_model) + " (within 10% counts as agreeing): the declared " +
                                   "2 mW of readout and housekeeping is " + num(aux_share) + " of the valve's day, so the ratio rests on it, not on the valve"));
      oh::Workload& w = r.workload;
      w.duration = a("hold_time");                  // a switch and its hold
      w.core_energy = E + P * a("hold_time");       // the supply's charge of the electrode and the leakage while held
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 1;                     // a digital write of one bit
      w.digital_memory_bits = 1;
      w.source = "fluids.electrowetting-valve, deterministic";
      r.limits = {"no contact-angle saturation or hysteresis; no switching dynamics", "the driver's losses and the readout's housekeeping are the profile's"};
      return r;
    };
    c.add(std::move(e));
  }

  // ------------------------------------------------------------------------------------------- electropermanent latch
  {
    Experiment e;
    e.id = "fluids.electropermanent-latch";
    e.family = "fluids", e.substrate = "electropermanent latch", e.title = "A valve latched by an electropermanent magnet";
    e.header = "substrates/fluids/include/physical_computing/fluids/eco_valves.hpp";
    e.model = "a lumped magnetic circuit of an AlNiCo and a ferrite rod in parallel with a gap, linear recoil lines, also solved as a Kirchhoff network; the switching coil's Joule heat and the AlNiCo's hysteresis";
    e.about = "A switchable AlNiCo rod beside a fixed ferrite rod either adds its flux to the gap or circulates it through the "
              "ferrite: the latch holds either state with no power. A pulse drives the AlNiCo to a multiple of its coercivity; "
              "the coil's Joule heat, (NI)² ρ_Cu ℓ_turn τ/(f A_w), does not depend on the number of turns. The switch is set "
              "beside a solenoid holding the same flux and on the manuscript's PG5 table against edge CMOS.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §6 (suite PG5, Table 3) and §9 (its material M04)",
                 "Knaian 2010, Electropermanent Magnetic Connectors and Actuators, Master's thesis, MIT (eco_valves.hpp)"};
    e.task = "switch a latching valve";
    e.profile = "fluids.electropermanent-latch";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"pulse", "switching pulse", "s", 100e-6, 1e-6, 20e-3, false, true, "the manuscript's Table 3 assumes 15 ms; its §9 speaks of a microsecond pulse"},
        {"switching_multiple", "switching field H_sw/H_c", "", 3, 1.5, 6, false, false, ""},
        {"gap", "working gap", "m", 1e-3, 0.2e-3, 5e-3, false, true, ""},
        {"window", "coil window", "m²", 2e-5, 5e-6, 1e-4, false, true, ""},
        {"fill", "copper fill factor", "", 0.6, 0.3, 0.9, false, false, ""},
        {"turns", "turns", "", 100, 10, 3000, true, true, "the Joule heat does not depend on it"},
    };
    e.run = [](const Args& a) {
      fl::ElectropermanentOptions o;
      o.pulse = a("pulse"), o.switching_multiple = a("switching_multiple"), o.gap = a("gap"), o.window = a("window"), o.fill = a("fill");
      const fl::ElectropermanentLatch m(o);
      fl::ElectropermanentOptions slow = o;
      slow.pulse = 15e-3;
      const fl::ElectropermanentLatch m15(slow);
      const double on = m.gap_flux(true), off = m.gap_flux_network(false), on_net = m.gap_flux_network(true);
      const double H = m.alnico_field(true), Hc = m.options().alnico_coercivity;
      const double E = m.switch_energy(), E15 = m15.switch_energy(), Ej = m.joule_energy(a("turns")), Eh = m.hysteresis_energy(), Ps = m.solenoid_power();
      const auto vs_solenoid = pcc::crossover(fl::hold_line(E, 0.0), fl::hold_line(0.0, Ps));
      // the manuscript's PG5 row (write 0.12 J, readout and housekeeping 0.002 W) against edge CMOS (0.35 W, 0.001 J), and
      // the same with this model's switch at the table's 15 ms pulse
      const auto table = pcc::crossover(fl::hold_line(0.12, 0.002), fl::hold_line(0.001, 0.35));
      const auto model = pcc::crossover(fl::hold_line(E15, 0.002), fl::hold_line(0.001, 0.35));
      std::vector<double> pulses, energy;
      for (int k = 0; k <= 30; k++) {
        fl::ElectropermanentOptions q = o;
        q.pulse = 1e-6 * std::pow(2e4, k / 30.0);
        pulses.push_back(q.pulse), energy.push_back(fl::ElectropermanentLatch(q).switch_energy());
      }

      Result r;
      r.summary = "The latch's gap holds " + num(on / m.options().gap_area) + " T at no power; a " + num(o.pulse) + " s pulse costs " + num(E) + " J (Joule " + num(m.joule_energy(100)) +
                  ", hysteresis " + num(Eh) + "), " + num(E15) + " J at the manuscript's 15 ms.";
      r.values = {value("gap_field", "gap field, ON", on / m.options().gap_area, "T"), value("off_flux", "gap flux, OFF (Kirchhoff)", off, "Wb"),
                  value("working_field", "AlNiCo's working field, ON", H, "A/m"), value("joule_turns", "Joule heat at the chosen turns", Ej, "J"),
                  value("hysteresis", "hysteresis (square-loop estimate)", Eh, "J"), value("switch", "energy per switch", E, "J"),
                  value("switch_15ms", "energy per switch at 15 ms", E15, "J"), value("solenoid", "a solenoid holding the same flux", Ps, "W"),
                  value("crossover_solenoid", "holding time beyond which the latch beats the solenoid", vs_solenoid.threshold, "s")};
      r.series.push_back(series("pulse", "energy per switch against the pulse", "pulse", "s", pulses, "energy", "J", {"switch"}, {energy}));
      r.series.back().log_x = true, r.series.back().log_y = true;
      r.series.push_back(fluids_detail::bars("turns", "the coil's Joule heat at 10, 100, 1000 and 3000 turns", "10 · 100 · 1000 · 3000", "J", {"Joule heat"},
                                             {{m.joule_energy(10), m.joule_energy(100), m.joule_energy(1000), m.joule_energy(3000)}}));
      const std::string src = "the author's \"Programming geography: fluid computing materials\"";
      r.claims.push_back(claim("pg.ep.energy", "At its 15 ms pulse the electropermanent switch costs 0.12 J", src + ", §6, Table 3 (PG5)", E15 >= 0.06 && E15 <= 0.24,
                               "the model gives " + num(E15) + " J at 15 ms (taken as agreeing within a factor of two) and " + num(E) + " J at " + num(o.pulse) + " s"));
      r.claims.push_back(claim("pg5.ep", "It breaks even with edge CMOS after 0.342 s", src + ", §6, Table 3 (PG5)",
                               model.kind == pcc::CrossoverKind::beyond && std::abs(model.threshold / 0.342 - 1) < 0.1,
                               "the table's own figures give " + num(table.threshold) + " s; this model's 15 ms switch gives " + num(model.threshold) + " s (within 10% counts as agreeing)"));
      r.claims.push_back(claim("pg.ep.hold", "The latch holds either state with no power: its magnets keep it", src + ", §6 (zero-standby latching)",
                               std::abs(off) <= 1e-12 * std::abs(on) && std::abs(on_net / on - 1) < 1e-12 && std::abs(H) < Hc,
                               "OFF gap flux " + num(off) + " Wb against " + num(on) + " Wb ON; the AlNiCo's working field " + num(H) + " A/m against its coercivity " + num(Hc) + " A/m"));
      oh::Workload& w = r.workload;
      w.duration = o.pulse;            // the switch; holding draws nothing
      w.core_energy = E;               // the coil's Joule heat and the AlNiCo's hysteresis
      w.samples_in = 1, w.bits_in = 1;
      w.samples_out = 1, w.bits_out = 1;
      w.erased_bits = 1;
      w.digital_operations = 1;        // a digital write of one bit
      w.digital_memory_bits = 1;
      w.source = "fluids.electropermanent-latch, deterministic";
      r.limits = {"ideal iron; a linear recoil line above the AlNiCo's knee; no eddy currents or inductance in the pulse", "the hysteresis is a square-loop estimate (AlNiCo's loop is rounder)",
                  "the pulse driver's losses are the profile's"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---------------------------------------------------------------------------------------------------------- hydrogel
  {
    Experiment e;
    e.id = "fluids.hydrogel";
    e.family = "fluids", e.substrate = "ionic hydrogel membrane", e.title = "A hydrogel valve swelling by diffusion";
    e.header = "substrates/fluids/include/physical_computing/fluids/eco_valves.hpp";
    e.model = "the ideal Donnan osmotic pressure of a charged gel in salt, and the slowest poroelastic swelling mode of a slab, 4L²/(π²D)";
    e.about = "A gel with fixed charge swells as its bath's salt changes; its osmotic pressure is Donnan's, and a slab of half-"
              "thickness L swells with the slowest mode's time 4L²/(π² D), D its cooperative diffusivity. The manuscript's "
              "switching time for a millimetre membrane is set beside it.";
    e.sources = {"the author's manuscript \"Programming geography: fluid computing materials\", §9 (its material M06)",
                 "Tanaka and Fillmore 1979, Kinetics of swelling of gels, J. Chem. Phys. 70, 1214–1218 (eco_valves.hpp)"};
    e.task = "switch a membrane by swelling";
    e.profile = "fluids.hydrogel";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"thickness", "membrane thickness", "m", 1e-3, 5e-5, 5e-3, false, true, "the slab's half-thickness is half of it"},
        {"diffusivity", "cooperative diffusivity D", "m²/s", 1e-10, 1e-11, 1e-8, false, true, "the manuscript's range is 10⁻¹⁰ to 10⁻⁹"},
        {"fixed_charge", "fixed charge c_f", "mol/m³", 100, 1, 1000, false, true, ""},
        {"salt", "bath salt c_s", "mol/m³", 10, 0.1, 500, false, true, "monovalent"},
        {"temperature", "temperature", "K", 293.15, 273.15, 333.15, false, false, ""},
    };
    e.run = [](const Args& a) {
      const double L = a("thickness") / 2, D = a("diffusivity");
      const double tau = fl::swelling_time(L, D), Pi = fl::donnan_pressure(a("fixed_charge"), a("salt"), a("temperature"));
      const double needed = fl::swelling_time(L, 1.0) / 45;  // τ ∝ 1/D: the diffusivity for 45 s
      const double t_lo = fl::swelling_time(L, 1e-9), t_hi = fl::swelling_time(L, 1e-10);
      std::vector<double> Ds, taus, line, salts, pressures;
      for (int k = 0; k <= 30; k++) Ds.push_back(1e-11 * std::pow(1e3, k / 30.0)), taus.push_back(fl::swelling_time(L, Ds.back())), line.push_back(45);
      for (int k = 0; k <= 30; k++) salts.push_back(0.1 * std::pow(5e3, k / 30.0)), pressures.push_back(fl::donnan_pressure(a("fixed_charge"), salts.back(), a("temperature")));

      Result r;
      r.summary = "A membrane " + num(a("thickness")) + " m thick swells with a time of " + num(tau) + " s at D = " + num(D) + " m²/s; its Donnan pressure is " + num(Pi) + " Pa.";
      r.values = {value("tau", "slowest swelling time 4L²/(π²D)", tau, "s"), value("donnan", "Donnan osmotic pressure", Pi, "Pa"),
                  value("needed", "diffusivity for 45 s", needed, "m²/s"), value("tau_1e-9", "swelling time at D = 10⁻⁹ m²/s", t_lo, "s"),
                  value("tau_1e-10", "swelling time at D = 10⁻¹⁰ m²/s", t_hi, "s")};
      r.series.push_back(series("time", "the swelling time against the diffusivity", "diffusivity", "m²/s", Ds, "time", "s", {"4L²/(π²D)", "the manuscript's 45 s"}, {taus, line}));
      r.series.back().log_x = true, r.series.back().log_y = true;
      r.series.push_back(series("donnan", "Donnan's pressure against the bath's salt", "salt", "mol/m³", salts, "pressure", "Pa", {"Donnan"}, {pressures}));
      r.series.back().log_x = true, r.series.back().log_y = true;
      r.claims.push_back(claim("pg.gel45", "A millimetre membrane switches in 45 s", "the author's \"Programming geography: fluid computing materials\", §9", tau <= 45,
                               "4L²/(π²D) = " + num(tau) + " s at D = " + num(D) + " m²/s and L = " + num(L) + " m; over the manuscript's 10⁻¹⁰ to 10⁻⁹ m²/s it is " + num(t_hi) +
                                   " to " + num(t_lo) + " s, and 45 s needs D = " + num(needed) + " m²/s"));
      oh::Workload& w = r.workload;
      w.duration = tau;                   // a switch: the slowest mode's time
      w.samples_in = 1, w.bits_in = 1;    // the bath's salt, set high or low
      w.samples_out = 1, w.bits_out = 1;  // swollen or not
      w.digital_operations = 1;           // a digital write of one bit
      w.digital_memory_bits = 1;
      w.source = "fluids.hydrogel, deterministic";
      r.limits = {"Donnan's ideal limit; Flory–Rehner's mixing and elastic terms are not built", "the work of changing the bath is not modelled: the core's energy is missing",
                  "a gel follows its bath and has no memory of its own"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---------------------------------------------------------------------------------------------------- electron fluid
  {
    Experiment e;
    e.id = "fluids.electron-fluid";
    e.family = "fluids", e.substrate = "viscous electron fluid in graphene", e.title = "Graphene's electron fluid as a logic element";
    e.header = "substrates/fluids/include/physical_computing/fluids/electron_fluid.hpp";
    e.model = "the Stokes–Ohm (Brinkman) channel of the hydrodynamic electron fluid, ν = v_F ℓ_ee/4, τ = ℓ_mr/v_F, Hasimoto's slit for the viscous conductance and Sharvin's for the ballistic";
    e.about = "Between the electrons' collision length ℓ_ee and their momentum-relaxing length ℓ_mr, graphene's electrons flow "
              "as a viscous fluid. The channel's resistance, the slit's viscous and ballistic conductances, the time momentum "
              "takes to cross the channel and an operation's Joule heat (with its refrigeration at a declared fraction of Carnot) "
              "are set beside the figures of the manuscript's gate-array chip.";
    e.sources = {"the author's manuscript \"Towards programmable fluid computation\", §10.2 (the gate-array viscous graphene fluid chip)",
                 "Polini and Geim 2020, Viscous electron fluids, Physics Today 73(6), 28–34; Guo et al. 2017, PNAS 114, 3068–3073 (electron_fluid.hpp)"};
    e.task = "one operation of a viscous electron gate";
    e.profile = "fluids.electron-fluid";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"ee_length", "electron–electron length ℓ_ee", "m", 100e-9, 20e-9, 500e-9, false, true, "the manuscript's 50–150 nm"},
        {"mr_length", "momentum-relaxing length ℓ_mr", "m", 2e-6, 0.5e-6, 10e-6, false, true, "the manuscript's 2–5 µm and more"},
        {"width", "channel width", "m", 1e-6, 0.1e-6, 5e-6, false, true, "the channel is 1 µm long"},
        {"temperature", "temperature", "K", 150, 50, 300, false, false, "ℓ_ee is held as given here; the Gurzhi curve scales it as T⁻²"},
        {"signal", "signal across the channel", "V", 10e-3, 1e-3, 0.1, false, true, ""},
        {"period", "clock period", "s", 10e-12, 1e-12, 1e-9, false, true, "the manuscript's 100 GHz clock: 10 ps"},
        {"carnot", "refrigerator's fraction of Carnot", "", 0.2, 0.05, 0.5, false, false, "declared in the check (small cryocoolers near 150 K), written from memory"},
    };
    e.run = [](const Args& a) {
      fl::ElectronFluidOptions o;
      o.ee_length = a("ee_length"), o.mr_length = a("mr_length"), o.width = a("width"), o.temperature = a("temperature");
      const fl::ElectronFluid f(o);
      const double nu = f.viscosity(), wstar = f.superballistic_width(), tm = f.momentum_time();
      const double Eop = f.operation_energy(a("signal"), a("period"));
      const auto plug = f.account(a("signal"), a("period"), 300, a("carnot"));
      fl::ElectronFluidOptions o50 = o, o150 = o;
      o50.ee_length = 50e-9, o150.ee_length = 150e-9;
      const double nu50 = fl::ElectronFluid(o50).viscosity(), nu150 = fl::ElectronFluid(o150).viscosity();
      std::vector<double> temps, rho;
      for (int k = 0; k <= 25; k++) {
        fl::ElectronFluidOptions q = o;
        q.temperature = 50 + 10.0 * k;
        q.ee_length = o.ee_length * std::pow(o.temperature / q.temperature, 2);
        temps.push_back(q.temperature), rho.push_back(fl::ElectronFluid(q).resistivity());
      }
      std::vector<double> widths, gv, gb, gb2;
      for (int k = 0; k <= 30; k++) {
        const double ws = 10e-9 * std::pow(300.0, k / 30.0);
        widths.push_back(ws), gv.push_back(f.slit_conductance(ws)), gb.push_back(f.sharvin_conductance(ws)), gb2.push_back(f.sharvin_conductance(ws) / 2);
      }

      Result r;
      r.summary = "The channel's sheet resistance is " + num(f.resistivity()) + " Ω (Gurzhi length " + num(f.gurzhi_length()) + " m); an operation of " + num(a("signal")) + " V for " +
                  num(a("period")) + " s dissipates " + num(Eop) + " J, " + num(plug.total()) + " J with refrigeration.";
      r.values = {value("nu", "kinematic viscosity v_F ℓ_ee/4", nu, "m²/s"), value("gurzhi", "Gurzhi length √(ν τ)", f.gurzhi_length(), "m"),
                  value("resistivity", "sheet resistivity", f.resistivity(), "Ω"), value("drude", "Drude's resistivity", f.drude_resistivity(), "Ω"),
                  value("superballistic", "super-ballistic slit width", wstar, "m"), value("momentum_time", "momentum's crossing time W²/ν", tm, "s"),
                  value("operation", "Joule heat of an operation", Eop, "J"), value("wallplug", "with refrigeration to the room", plug.total(), "J"),
                  value("johnson", "Johnson's floor at SNR 10", f.johnson_floor(10), "J")};
      r.series.push_back(series("gurzhi", "the Gurzhi effect: resistivity against temperature (ℓ_ee ∝ T⁻²)", "temperature", "K", temps, "resistivity", "Ω", {"resistivity"}, {rho}));
      r.series.push_back(series("slit", "conductance of a slit", "slit width", "m", widths, "conductance", "S", {"viscous", "Sharvin (g = 4)", "Sharvin with 2e²/h"}, {gv, gb, gb2}));
      r.series.back().log_x = true, r.series.back().log_y = true;
      const std::string src = "the author's \"Towards programmable fluid computation\", §10.2";
      r.claims.push_back(claim("ef.viscosity", "The electron fluid's kinematic viscosity is 0.05–0.1 m²/s", src, nu >= 0.05 && nu <= 0.1,
                               "ν = v_F ℓ_ee/4 = " + num(nu) + " m²/s; over the manuscript's ℓ_ee of 50–150 nm it is " + num(nu50) + "–" + num(nu150) + " m²/s"));
      r.claims.push_back(claim("ef.superballistic", "Flow through a slit becomes super-ballistic beyond 81 nm", src, std::abs(wstar / 81e-9 - 1) < 0.1,
                               "the viscous conductance passes Sharvin's at " + num(wstar) + " m; the manuscript's 2e²/h omits graphene's valley degeneracy and halves it to " + num(wstar / 2) + " m"));
      r.claims.push_back(claim("ef.clock", "The chip runs on a 10 ps clock (100 GHz)", src, tm <= a("period"),
                               "momentum crosses the " + num(o.width) + " m channel in W²/ν = " + num(tm) + " s against a period of " + num(a("period")) + " s"));
      r.claims.push_back(claim("ef.energy", "An operation costs at most 1 fJ", src, Eop <= 1e-15,
                               "the channel's Joule heat is " + num(Eop) + " J; with refrigeration from " + num(o.temperature) + " K at " + num(a("carnot")) + " of Carnot, " + num(plug.total()) + " J"));
      oh::Workload& w = r.workload;
      w.duration = a("period");          // one clock period
      w.core_energy = Eop;               // the channel's Joule heat V²/R over it
      w.samples_in = 1, w.bits_in = 8;   // a voltage set at 8 bits (the profile's)
      w.samples_out = 1, w.bits_out = 8; // a current read at 8 bits
      w.digital_operations = 1;          // a digital gate's one operation
      w.digital_memory_bits = 16;
      w.source = "fluids.electron-fluid, deterministic";
      r.limits = {"linear response; no Hall viscosity or magnetic field; no-slip walls; one carrier type", "the slit's viscous conductance is Stokes's, not solved from the electron equation here",
                  "the profile's cold stage stands at 150 K, the default temperature"};
      return r;
    };
    c.add(std::move(e));
  }

  // ---------------------------------------------------------------------------------------------------- polariton ring
  {
    Experiment e;
    e.id = "fluids.polariton-ring";
    e.family = "fluids", e.substrate = "driven-dissipative polariton condensate", e.title = "A polariton ring holding its circulation";
    e.header = "substrates/fluids/include/physical_computing/fluids/superfluid.hpp";
    e.model = "the driven-dissipative Gross–Pitaevskii equation on a periodic square by Strang's split-step Fourier method, in units of ξ₀ = 1 µm and E₀ = 1.524 meV";
    e.about = "A ring of pump light, of radius R, feeds a polariton condensate seeded with its phase winding m times around the "
              "ring. The winding is read at sixteen times: a smooth evolution cannot change it while the condensate stands on the "
              "loop, so the circulation is a bit that holds. The pump must at least replace the polaritons the condensate "
              "radiates, E_ph γ N, which bounds an operation's energy from below.";
    e.sources = {"the author's manuscript \"Towards programmable fluid computation\", §10.3 (Architecture E)",
                 "Wouters and Carusotto 2007, Phys. Rev. Lett. 99, 140402; Bao, Jin and Markowich 2002, J. Comput. Phys. 175, 487–524 (superfluid.hpp)"};
    e.task = "hold a circulation as a bit";
    e.profile = "fluids.polariton-ring";
    e.rule = "none";
    e.baseline = "digital.int8-45nm";
    e.params = {
        {"radius", "ring radius R", "ξ₀", 6.2, 4, 10, false, false, "in a square of side 32 ξ₀"},
        {"pump", "pump P₀", "E₀/ħ", 3, 1.2, 6, false, false, "at the ring's centre line; a Gaussian of width 1.5 ξ₀"},
        {"loss", "loss γ", "E₀/ħ", 1, 0.5, 2, false, false, ""},
        {"winding", "seeded winding m", "", 1, 0, 3, true, false, ""},
        {"duration", "run", "ħ/E₀", 40, 10, 60, false, false, "read at sixteen equal times"},
        {"step", "time step", "ħ/E₀", 0.01, 0.0075, 0.02, false, false, ""},
        {"points", "log₂ grid points per side", "", 5, 5, 6, true, false, "32 or 64"},
        {"operation_time", "operation time", "s", 1.995e-12, 0.5e-12, 20e-12, false, true, "the manuscript's switching time is 1.995 ps"},
    };
    e.run = [](const Args& a) {
      fl::SuperfluidOptions o;
      o.n = std::size_t(1) << a.count("points"), o.side = 32, o.loss = a("loss"), o.saturation = 1, o.step = a("step");
      fl::Superfluid f(o);
      const double R = a("radius"), width = 1.5, P0 = a("pump");
      const auto m = static_cast<int>(a.count("winding"));
      for (std::size_t j = 0; j < o.n; j++)
        for (std::size_t i = 0; i < o.n; i++) {
          const double rr = std::hypot(f.x(i), f.x(j));
          f.pump()[j * o.n + i] = P0 * std::exp(-(rr - R) * (rr - R) / (width * width));
        }
      f.set([&](double x, double y) {
        const double rr = std::hypot(x, y);
        return 0.1 * std::pow(std::complex<double>(x / R, y / R), m) * std::exp(-(rr - R) * (rr - R) / 8);
      });
      const auto chunk = std::max<std::size_t>(1, static_cast<std::size_t>(std::lround(a("duration") / 16 / o.step)));
      std::vector<double> times, windings, norms;
      double worst = 0;
      for (int k = 0; k < 16; k++) {
        f.step(chunk);
        const double wnd = f.winding(R);
        times.push_back(f.time()), windings.push_back(wnd), norms.push_back(f.norm());
        worst = std::max(worst, std::abs(wnd - m));
      }
      double rho_max = 0;
      std::vector<double> density(f.field().size());
      for (std::size_t c = 0; c < density.size(); c++) density[c] = std::norm(f.field()[c]), rho_max = std::max(rho_max, density[c]);
      const fl::Superfluid::Scale scale;
      const double power = f.least_pump_power(scale), Eop = power * a("operation_time"), E1995 = power * 1.995e-12;
      const double balance = f.loss_rate() > 0 ? f.gain() / f.loss_rate() - 1 : 0.0;
      const bool alive = std::abs(f.at(R, 0)) > 1e-3;

      Result r;
      r.summary = "Seeded with winding " + std::to_string(m) + ", the ring's phase winds " + num(windings.back()) + " times at t = " + num(f.time()) + "; the pump must deliver at least " +
                  num(power) + " W, " + num(E1995) + " J per 1.995 ps operation.";
      r.values = {value("winding", "winding at the end", windings.back()), value("departure", "largest departure from the seeded winding", worst),
                  value("rho_max", "largest density", rho_max, "ξ₀⁻²"), value("polaritons", "polaritons", f.polaritons(scale)), value("pump_power", "least pump power E_ph γ N", power, "W"),
                  value("operation", "least energy of an operation", Eop, "J"), value("balance", "gain over loss − 1", balance)};
      r.series.push_back(series("winding", "the phase's winding around the ring", "time", "ħ/E₀", times, "winding", "", {"winding"}, {windings}));
      r.series.push_back(series("norm", "the condensate's norm ∫|ψ|²", "time", "ħ/E₀", times, "norm", "", {"norm"}, {norms}));
      r.fields.push_back(fluids_detail::field("density", "the condensate's density |ψ|²", "ξ₀⁻²", o.n, o.n, density));
      const std::string src = "the author's \"Towards programmable fluid computation\", §10.3";
      if (!alive)
        r.claims.push_back(undecided("pg.circulation", "Circulation around the ring is quantised: the phase winds a whole number of times, which smooth evolution keeps", src,
                                     "the condensate has not formed on the ring (|ψ| at R is " + num(std::abs(f.at(R, 0))) + "): the pump does not beat the loss"));
      else
        r.claims.push_back(claim("pg.circulation", "Circulation around the ring is quantised: the phase winds a whole number of times, which smooth evolution keeps", src, worst < 1e-6,
                                 "seeded with " + std::to_string(m) + ", the winding departs from it by at most " + num(worst) + " over sixteen readings"));
      r.claims.push_back(claim("pg.polariton.energy", "An operation of 1.995 ps costs 0.5 fJ", src, E1995 <= 5e-16,
                               "the pump alone must replace the radiated polaritons: at least " + num(E1995) + " J per 1.995 ps, before the pump's efficiency and cooling to 10 K"));
      oh::Workload& w = r.workload;
      w.duration = a("operation_time");     // one operation
      w.core_energy = Eop;                  // the least power that replaces the radiated polaritons, over it
      w.samples_in = 1, w.bits_in = 1;      // a pump pulse sets the circulation
      w.samples_out = 1, w.bits_out = 1;    // the winding read
      w.digital_operations = 1;             // a digital write of one bit
      w.digital_memory_bits = 1;
      w.source = "fluids.polariton-ring, deterministic";
      r.limits = {"mean field only, no noise; no exciton reservoir; no polarisation; periodic boundaries",
                  "the physical scale (g, lifetime, photon energy) is declared in superfluid.hpp, typical of GaAs microcavities, written from memory"};
      return r;
    };
    c.add(std::move(e));
  }

}

}  // namespace science::physical_computing
