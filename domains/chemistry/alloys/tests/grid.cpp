// Optional independent comparison input. Pipe this output to reference.py.
#include <chemistry/alloys/equilibrium.hpp>
#include <iomanip>
#include <iostream>

using namespace chemistry::alloys;
int main() {
  const Model phases{Solution{{900, 1, 17}, {-600, -2, 21}, {{9000}, {}, {-10000}, {}, {45000}}},
                     Compound{.58L, {-1500, 1, 19}},
                     Solution{{8100, 14, 19}, {6900, 10, 23}, {{4000, 2, -1}, {-1000, 3, .5L}}}};
  std::cout << std::setprecision(18);
  for (auto count : {1u, 3u})
    for (Real t : {315, 375, 425, 485, 530, 575, 645, 730}) {
      Section section(Model(phases.begin(), phases.begin() + count), t);
      for (Index j = 1; j < 17; ++j) {
        Real x = j / 17.L;
        auto e = equilibrium(section, x);
        auto& mix = e.extremes.at(0);
        auto& a = mix.portions.front();
        auto& b = mix.portions.back();
        std::cout << count << ' ' << t << ' ' << x << ' ' << mix.average.gibbs << ' ' << mix.average.enthalpy << ' '
                  << *e.slope << ' ' << a.contact.phase << ' ' << a.contact.x << ' ' << a.fraction << ' '
                  << b.contact.phase << ' ' << b.contact.x << ' ' << response(e).value().heat_capacity << '\n';
      }
    }
}
