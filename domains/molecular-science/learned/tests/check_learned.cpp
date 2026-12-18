#include <molecular_science/learned/potential.hpp>
#include <calx/verification/check.hpp>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>

namespace ml = molecular_science::learned;
using namespace molecular_science::geometry;
using calx::verification::Suite;

namespace {
struct Data { std::vector<ml::Frame> train, test, stretch; };

Data water() {
  Data data;
  std::ifstream in(std::string(MOLECULAR_SCIENCE_FIXTURES) + "/water.txt");
  std::string split;
  std::getline(in, split);
  double a, b, degrees, energy;
  while (in >> split >> a >> b >> degrees >> energy) {
    const double theta = degrees * std::numbers::pi / 180;
    ml::Frame f{{8,1,1}, {{},{a,0,0},{b*std::cos(theta),b*std::sin(theta),0}}, energy, Positions(3)};
    for (auto& force : f.forces)
      if (!(in >> force.x >> force.y)) throw std::runtime_error("invalid force label");
    if (split == "train") data.train.push_back(f);
    else if (split == "test") data.test.push_back(f);
    else if (split == "stretch") data.stretch.push_back(f);
    else throw std::runtime_error("unknown water label");
  }
  return data;
}

ml::Basis water_basis() {
  ml::Basis b{.24, {1,8}, {}, {}};
  for (double r : {.05,.065,.08,.095,.11,.125,.14}) b.pairs.push_back({1,8,r,.020});
  for (double r : {.11,.14,.17,.20}) b.pairs.push_back({1,1,r,.03});
  for (double r : {.07,.095,.12})
    for (int l = 0; l <= 4; ++l) b.angles.push_back({8,1,1,r,.05,l});
  return b;
}

struct Errors { double energy, force; };

Errors errors(const ml::Potential& model, const std::vector<ml::Frame>& labels) {
  double energy = 0, force = 0, components = 0;
  for (const auto& f : labels) {
    const auto pred = model(f.species, f.positions);
    energy += std::pow(pred.energy - *f.energy, 2);
    for (std::size_t i = 0; i < f.forces.size(); ++i) {
      force += norm2(pred.forces[i] - f.forces[i]);
      components += 3;
    }
  }
  return {std::sqrt(energy / static_cast<double>(labels.size())), std::sqrt(force / components)};
}

void symmetries(Suite& s, const ml::Potential& model, const ml::Frame& f) {
  auto pot = model.bind(f.species);
  const auto a = pot(f.positions);
  const auto rotate = [](Vec3 r) { return Vec3{r.z, .6*r.x - .8*r.y, .8*r.x + .6*r.y}; };
  Positions x = f.positions;
  for (auto& y : x) y = rotate(y) + Vec3{2, -3, .5};
  const auto b = pot(x);
  double worst = 0;
  Vec3 total{}, torque{};
  for (std::size_t i = 0; i < x.size(); ++i) {
    worst = std::max(worst, norm(b.forces[i] - rotate(a.forces[i])));
    total += b.forces[i];
    torque += cross(x[i], b.forces[i]);
  }
  s.check("rigid motion preserves energy", a.energy - b.energy, 2e-9);
  s.check("forces rotate with molecule", worst, 2e-8);
  s.check("zero total force", norm(total), 1e-8);
  s.check("zero total torque", norm(torque), 5e-8);
  std::swap(x[1], x[2]);
  const auto permuted = pot(x);
  s.check("exchange of identical atoms", permuted.energy - b.energy, 1e-10);
  s.check("exchange also permutes force", norm(permuted.forces[2] - b.forces[1]), 1e-8);
  std::swap(x[0], x[2]);
  const auto sorted = model.bind({1,1,8})(x);
  s.check("reindex all species and positions together", sorted.energy - b.energy, 1e-10);
  x = f.positions;
  x[2].z = .012;
  const auto c = pot(x);
  const double h = 1e-6;
  double max_error = 0;
  for (std::size_t i = 0; i < x.size(); ++i)
    for (std::size_t j = 0; j < 3; ++j) {
      auto left = x, right = x;
      left[i][j] -= h;
      right[i][j] += h;
      const double numerical = (pot(left).energy - pot(right).energy) / (2*h);
      max_error = std::max(max_error, std::abs(numerical - c.forces[i][j]));
    }
  s.check("analytic force vs central gradient", max_error, 3e-5, "kJ/mol/nm");
  auto scale = [&](double factor) {
    auto y = x;
    for (auto& v : y) v *= factor;
    return pot(y).energy;
  };
  s.check("virial vs uniform dilation", c.virial - (scale(1-h) - scale(1+h)) / (2*h), 3e-5, "kJ/mol");
}

bool rejects(auto f) {
  try { f(); } catch (const std::logic_error&) { return true; }
  return false;
}

void cases(Suite& s) {
  const ml::Basis pair{.5, {1}, {{1,1,.2,.06}}, {}};
  const ml::Potential fixed(pair, {2, 8});
  const auto dimer = fixed.bind({1,1});
  const auto at = [&](double r) { return dimer(Positions{{},{r,0,0}}); };
  s.check("independent Gaussian centre", at(.2).energy - 4 - 4*(1+std::cos(.4*std::numbers::pi)), 1e-14);
  s.check("known cutoff derivative at centre", at(.2).forces[1].x - 8*std::numbers::pi*std::sin(.4*std::numbers::pi), 1e-13);
  s.check("extensive distant limit", at(.6).energy - 4, 0);
  s.check("cutoff force is continuous", norm(at(.5-1e-8).forces[1]), 1e-9);
  ml::Frame f{{1,1}, {{},{.2,0,0}}, {}, at(.2).forces};
  const ml::FitOptions o{1,1,1e-12};
  s.check("force-only training recovers pair coefficient", ml::fit(pair, {&f,1}, o).weights()[1] - 8, 1e-10);
  f.forces.clear();
  f.energy = at(.2).energy;
  s.check("energy-only training fits its target", ml::fit(pair, {&f,1}, o)(f.species, f.positions).energy - *f.energy, 1e-10);
  const ml::Committee identical({fixed, fixed});
  s.check("identical models have no disagreement", identical(f.species, f.positions).energy_sd, 0);
  const ml::Committee known({fixed, ml::Potential(pair, {3, 8})});
  s.check("sample disagreement with two known predictions", known(f.species, f.positions).energy_sd - std::sqrt(2.), 1e-13);
  s.require("unknown species rejected", rejects([&] { fixed.bind({1,8})(f.positions); }));
  s.require("singular distance rejected", rejects([&] { at(0); }));
  s.require("empty labels rejected", rejects([&] { ml::fit(pair, {}); }));
  f.energy = std::numeric_limits<double>::quiet_NaN();
  s.require("invalid label rejected", rejects([&] { ml::fit(pair, {&f,1}); }));
  s.require("mismatched coefficients rejected", rejects([&] { ml::Potential(pair,{1}); }));
  s.require("invalid width rejected", rejects([&] { auto b = pair; b.pairs[0].width = 0; b.validate(); }));
}
}  // namespace

int main() {
  Suite s;
  cases(s);
  const auto data = water();
  if (!s.require("PySCF train/test/stretch split", data.train.size() == 64 && data.test.size() == 24 &&
                 data.stretch.size() == 10)) return s.done();
  const auto basis = water_basis();
  const ml::FitOptions options{1, 150, 1e-10};
  const auto model = ml::fit(basis, data.train, options);
  const auto held = errors(model, data.test), stretched = errors(model, data.stretch);
  auto radial = basis;
  radial.angles.clear();
  const auto pair = errors(ml::fit(radial, data.train, options), data.test);
  s.check("held-out RHF water energy RMSE", held.energy, .10, "kJ/mol");
  s.check("held-out RHF water force component RMSE", held.force, 12, "kJ/mol/nm");
  s.require("angular features improve both held-out errors", held.energy < pair.energy && held.force < pair.force);
  s.require("stretched configurations expose extrapolation", stretched.energy > 10 * held.energy && stretched.force > 10 * held.force);
  const auto committee = ml::bootstrap(basis, data.train, options, 8, 7852);
  const auto disagreement = [&](const auto& frames) {
    double sum = 0;
    for (const auto& f : frames) sum += committee(f.species,f.positions).energy_sd;
    return sum / static_cast<double>(frames.size());
  };
  const double near = disagreement(data.test), far = disagreement(data.stretch);
  s.require("bootstrap spread rises for this stretched set", near > 0 && far > 5*near);
  std::printf("pair-only RMSE %.9g %.9g, stretched RMSE %.9g %.9g, mean energy spreads %.9g %.9g\n",
              pair.energy, pair.force, stretched.energy, stretched.force, near, far);
  symmetries(s, model, data.test.front());
  return s.done();
}
