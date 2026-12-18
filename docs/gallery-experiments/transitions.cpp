// Independent synthetic experiments. Run in a writable scratch directory.
#include <klimax/criticality/ising.hpp>
#include <klimax/criticality/percolation.hpp>
#include <physis/quantum/heom.hpp>
#include <physis/quantum/records.hpp>
#include <ecology/foodweb/seasonal.hpp>
#include <calx/random/stream.hpp>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

static auto table(const std::string& name, const std::string& fields) {
  std::ofstream file(name + ".csv");
  file.exceptions(std::ios::badbit | std::ios::failbit);
  file << fields << "\n" << std::setprecision(14);
  return file;
}

static void equilibrium() {
  using namespace klimax::criticality;
  auto data = table("temperature", "L,beta,U,chi");
  auto roots = table("crossings", "L,beta,inverse_nu");
  auto prev = ising_torus(2, 2);
  for (int l = 3; l <= 7; ++l) {
    auto spectrum = ising_torus(l, l);
    for (int i = 0; i <= 180; ++i) {
      double beta = .31 + .00135 * i;
      auto r = reweight(spectrum, beta);
      data << l << "," << beta << "," << *r.binder << "," << r.absolute_susceptibility << "\n";
    }
    auto c = crossing(prev, spectrum, {.35, .51, double(l) / (l - 1)});
    roots << l << "," << c.small.beta << "," << *c.inverse_nu << "\n";
    prev = std::move(spectrum);
  }
}

static void winding() {
  using namespace klimax::criticality::percolation;
  auto data = table("winding", "L,p,zero,one,two,score,se");
  auto roots = table("thresholds", "L,p,se,slope");
  for (std::size_t side : {3, 6, 12, 24, 48}) {
    calx::random::Stream stream(12345678, 0, 0, std::uint32_t(side));
    Grid box{side, side, Boundary::torus};
    auto trials = simulate(box, 4096, stream);
    auto root = solve(box, trials);
    roots << side << "," << root.probability << "," << root.standard_error << "," << root.sectors.polynomial.slope << "\n";
    for (int i = 0; i <= 180; ++i) {
      double p = .50 + .001 * i;
      auto r = estimate(box, trials, p);
      data << side << "," << p << "," << r.zero << "," << r.one << "," << r.two << "," << r.polynomial.value << ","
           << r.standard_error << "\n";
    }
  }
}

static void bath() {
  using namespace physis::quantum;
  namespace h = physis::quantum::heom;
  auto data = table("echo", "t,depth,echo,reset,free,exact");
  const double rate = .6, strength = .28, pulse = 2.;
  const auto X = pauli_x();
  auto rho = .5 * (Operator::identity(2) + X);
  h::Bath mode(pauli_z());
  mode.decay(rate, strength);
  auto free_integral = [&](double t) { return t / rate + std::expm1(-rate * t) / (rate * rate); };
  auto contrast = [](auto& state) { return 2 * state.reduced()(0, 1).real(); };
  for (std::size_t depth : {1, 2, 4, 8, 16}) {
    h::Hierarchy model(Operator(2), {mode}, depth);
    auto memory = model.prepare(rho), reset = memory, control = memory;
    double worst = 0;
    for (int i = 0; i <= 300; ++i) {
      const auto t = i * .02;
      if (i == 100) {
        memory = model.intervene(memory, {X});
        reset = model.prepare(memory.reduced());
      }
      const auto s = std::min(t, pulse), v = t - s;
      const auto split = free_integral(s) + free_integral(v);
      const auto cross = std::expm1(-rate * s) * std::expm1(-rate * v) / (rate * rate);
      const auto exact = std::exp(-4 * strength * (split - cross));
      data << t << "," << depth << "," << contrast(memory) << "," << contrast(reset) << "," << contrast(control) << ","
           << exact << "\n";
      worst =
          std::max({worst, std::abs(contrast(memory) - exact), std::abs(contrast(reset) - std::exp(-4 * strength * split)),
                    std::abs(contrast(control) - std::exp(-4 * strength * free_integral(t)))});
      if (i < 300) {
        memory = model.advance(std::move(memory), .02, 8);
        reset = model.advance(std::move(reset), .02, 8);
        control = model.advance(std::move(control), .02, 8);
      }
    }
    std::cout << "depth " << depth << " max contrast error " << worst << "\n";
    if (depth == 16 && worst > 1e-7) throw std::runtime_error("echo convergence");
  }
}

static void detector() {
  using namespace physis::quantum;
  using namespace physis::quantum::records;
  const auto I = Operator::identity(2), X = pauli_x(), Y = pauli_y(), Z = pauli_z();
  const auto rho = .5 * (I + .23 * X - .41 * Y + .66 * Z);
  const auto loss = lowering();
  const std::vector<Operator> jumps{std::sqrt(.79) * loss, .4 * dagger(loss), .3 * Z};
  const std::array efficiency{.72, .15, .08};
  const std::array duration{.81, 1.3, .57, .77, .39};
  Schedule instrument;
  for (Index k = 0; k < duration.size(); ++k) {
    const auto h = k % 2 ? -.13 * X + .31 * Y + .07 * Z : .37 * X + .11 * Y - .23 * Z;
    const auto bins = count_bins(lindbladian(h, jumps), duration[k], 2, efficiency, .035);
    instrument.push_back(k == 0 || k == 2 || k == 3 ? feedback(bins, {I, Y, X}) : bins);
  }
  auto data = table("detector", "word,score,natural,tilted,recovered");
  const Scores scores(instrument.size(), {0, 1, 2});
  const auto fit = target_mean(instrument, rho, scores, 2.2671724576441026, -2., 1.);
  double total = 0, biased = 0;
  for (int i = 0; i < 243; ++i) {
    Outcomes word(5);
    int score = 0;
    for (int k = 0, j = i; k < 5; ++k, j /= 3) {
      word[k] = j % 3;
      score += j % 3;
    }
    const auto natural = filter(instrument, rho, word);
    const auto tilted = filter(fit.ensemble.steps, fit.ensemble.initial, word);
    const double corrected = tilted.log_probability + fit.field * score + fit.ensemble.log_partition;
    if (std::abs(corrected - natural.log_probability) > 1e-9) throw std::runtime_error("record likelihood");
    const auto p = std::exp(natural.log_probability), q = std::exp(tilted.log_probability);
    total += p;
    biased += q;
    data << i << "," << score << "," << p << "," << q << "," << std::exp(corrected) << "\n";
  }
  if (std::max(std::abs(total - 1), std::abs(biased - 1)) > 1e-11) throw std::runtime_error("detector normalization");
}

static void seasons() {
  using namespace ecology::foodweb;
  Matrix a(2), b(2);
  a.a = {-1, 4, 0, -1};
  b.a = {-1, 0, -4, -1};
  auto durations = table("duration", "duration,seasonal,averaged");
  auto path = table("seasonal", "t,x,y,mean");
  for (int k = 1; k <= 250; ++k) {
    const double dt = k * .012;
    auto model = seasonal({{a, dt}, {b, dt}});
    durations << dt << "," << model.multiplier << "," << std::exp(-2 * dt) << "\n";
  }
  const auto model = seasonal({{a, 1}, {b, 1}});
  const auto err = std::abs(model.multiplier - std::exp(-2) * (7 + std::sqrt(48.)));
  if (err > 1e-10) throw std::runtime_error("seasonal spectral radius");
  double x = 0, y = 1;
  auto step = seasonal({{a, .02}}).monodromy, next = seasonal({{b, .02}}).monodromy;
  for (int j = 0; j <= 400; ++j) {
    double t = .02 * j;
    path << t << "," << x << "," << y << "," << std::exp(-t) << "\n";
    const auto& m = (j / 50) % 2 ? next : step;
    const auto u = m(0, 0) * x + m(0, 1) * y;
    y = m(1, 0) * x + m(1, 1) * y;
    x = u;
  }
}

int main() {
  equilibrium();
  winding();
  bath();
  detector();
  seasons();
}
