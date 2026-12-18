
#include <chemistry/electrochemistry/cell.hpp>
#include <chemistry/phases/flash.hpp>
#include <chemistry/solutions/aqueous.hpp>
#include <molecular_science/electronic/hartree_fock.hpp>
#include <molecular_science/mechanics/force_field.hpp>
#include <molecular_science/dynamics/analysis.hpp>
#include <molecular_science/sampling/free_energy.hpp>
#include <molecular_science/thermochemistry/examples.hpp>
#include <array>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <string_view>
#include <random>

namespace ms = molecular_science;
void bond() {
  using namespace ms::electronic;
  std::cout << "r,rhf,mp2,ci\n";
  for (int j = 14; j <= 160; ++j) {
    const double r = j * .05;
    auto h = sto3g({{1, {0, 0, 0}}, {1, {r, 0, 0}}});
    auto mf = rhf(h);
    std::cout << r * bohr_nm * 10 << ',' << mf.energy << ',' << mf.energy + mp2(h, mf) << ',' << two_electron_ci(h)
              << '\n';
  }
}
void fluid() {
  namespace md = ms::dynamics;
  namespace mm = ms::mechanics;
  using namespace ms::geometry;
  std::mt19937_64 rng(496);
  constexpr double L = 1.82, dt = .002;
  const Box cell{{L, L, L}};
  Positions x;
  for (int i = 0; i < 6; ++i)
    for (int j = 0; j < 6; ++j)
      for (int k = 0; k < 6; ++k)
        if ((i + j + k) % 2 == 0) x.push_back({i * L / 6, j * L / 6, k * L / 6});
  std::vector<double> masses(x.size(), 39.95);
  md::State state{x, md::maxwell(masses, 110, rng), masses};
  mm::Parameters p;
  p.particles.resize(x.size(), mm::Particle{0, .3405, .997});
  mm::Nonbonded o;
  o.box = cell;
  o.cutoff = .88;
  o.switch_distance = .75;
  o.skin = .1;
  mm::ForceField field(std::move(p), o);
  md::langevin(state, field, dt, 3500, {110, 4, true}, rng);
  md::RadialDistribution rdf(.9, 120);
  const auto t0 = state.time;
  std::cout << "series,t,kinetic,potential,change\n";
  double e0 = 0;
  md::verlet(state, field, {dt}, 6000, [&](auto i, const auto& s, auto e) {
    if (!i) e0 = e.total();
    if (i % 10 == 0) rdf.add(s.x, cell);
    if (i % 4 == 0)
      std::cout << "0," << s.time - t0 << ',' << e.kinetic / x.size() << ',' << e.potential / x.size() << ','
                << (e.total() - e0) / x.size() << '\n';
  });
  int i = 0;
  for (double y : rdf.values())
    std::cout << "1," << .9 * (i++ + .5) / 120 << ',' << y << ",0,0\n";
}
void umbrella() {
  using namespace ms::sampling;
  constexpr int k = 11, bins = 81;
  std::mt19937_64 rng(621);
  auto x = [](int i) { return (i - 40) * .035; };
  auto energy = [](double s) { return 5 * std::pow(s * s - 1, 2) + .75 * s; };
  auto bias = [](double s, int i) { return 25 * std::pow(s - (i - 5) * .25, 2); };
  std::vector<std::size_t> counts(k, 1200);
  std::vector<Values> reduced(k), hist(k, Values(bins));
  std::vector<int> samples;
  for (int i = 0; i < k; ++i) {
    Values p;
    for (int j = 0; j < bins; ++j)
      p.push_back(std::exp(-energy(x(j)) - bias(x(j), i)));
    std::discrete_distribution<int> distribution(p.begin(), p.end());
    for (std::size_t a = 0; a < counts[i]; ++a) {
      int j = distribution(rng);
      samples.push_back(j);
      hist[i][j]++;
      for (int l = 0; l < k; ++l)
        reduced[l].push_back(bias(x(j), l));
    }
  }
  auto result = mbar(reduced, counts);
  auto target = result.reweight(Values(samples.size(), 0));
  Values probability(bins);
  for (std::size_t a = 0; a < samples.size(); ++a)
    probability[samples[a]] += target.probability[a];
  std::cout << "window,x,count,exact,estimate\n";
  for (int i = 0; i < k; ++i)
    for (int j = 0; j < bins; ++j)
      std::cout << i << ',' << x(j) << ',' << hist[i][j] << ',' << energy(x(j)) << ',' << -std::log(probability[j])
                << '\n';
}
void cells() {
  using namespace chemistry::solutions;
  using namespace chemistry::electrochemistry;
  std::vector<double> v;
  for (int j = 0; j <= 4000; ++j)
    v.push_back(.4 - .0004 * std::min(j, 4000 - j));
  auto current = voltammetry({0, 1e-9, 1}, v, .004, .001, 1200);
  std::cout << "v,j,ratio,ideal,davies\n";
  for (int j = 0; j <= 4000; j += 4) {
    double amount = j * .0004;
    Mixture buffer{{{.1, 0, {4.76}}}, {{.1 * amount, 1}}};
    std::cout << v[j] << ',' << current[j] << ',' << amount << ',' << speciate(buffer).ph << ','
              << speciate(buffer, Model::davies).ph << '\n';
  }
}
void phases() {
  auto mixture = chemistry::phases::methane_ethane();
  std::cout << "p,fraction,liquid,vapor,T,conversion\n";
  for (int j = 0; j <= 200; ++j) {
    double p = .4 + j * .023, t = 500 + 10 * j;
    auto phase = mixture.flash(220, p * 1e6, std::array{.5, .5});
    auto gas = ms::thermochemistry::water_gas_shift(t);
    std::cout << p << ',' << phase.vapor_fraction << ',' << (phase.liquid.empty() ? NAN : phase.liquid[0]) << ','
              << (phase.vapor.empty() ? NAN : phase.vapor[0]) << ',' << t << ',' << gas.moles[2] << '\n';
  }
}
int main(int argc, char** argv) {
  if (argc != 2) return 2;
  std::cout << std::setprecision(13);
  const std::string_view name = argv[1];
  if (name == "bond")
    bond();
  else if (name == "fluid")
    fluid();
  else if (name == "umbrella")
    umbrella();
  else if (name == "cells")
    cells();
  else if (name == "phases")
    phases();
  else
    return 2;
}
