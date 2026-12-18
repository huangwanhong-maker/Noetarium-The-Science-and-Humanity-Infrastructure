#include <social_provision/overlap/deprivation.hpp>
#include <social_provision/overlap/mobility.hpp>
#include <iomanip>
#include <iostream>
#include <string_view>

namespace {
using namespace social_provision::overlap;
const auto head = CountingRule({6, 3, 3, 2, 2, 2}, 6).headcount();
Laws cross_section() {
  Laws pop(6);
  for (unsigned i = 0; i <= 6; ++i) {
    double x;
    if (!(std::cin >> x) || !(x >= 0 && x <= 1)) throw std::invalid_argument("expected seven fractions");
    pop.observe(i == 6 ? head : pop.event(1u << i), x);
  }
  return pop;
}
void compare(int id, double share) {
  auto a = cross_section();
  auto b = cross_section();
  Mobility both(std::move(a), std::move(b), share, share);
  auto report = [&](std::string_view name, auto fn, double scale = 1) {
    auto r = both.bounds(both.score(fn));
    std::cout << name << " " << id << " " << scale * r.lower.value << " " << scale * r.upper.value << "\n";
  };
  report("exit", [](Mask i, Mask j) { return head[i] && !head[j]; });
  report("entry", [](Mask i, Mask j) { return !head[i] && head[j]; });
  report("water", [](Mask i, Mask j) { return (i & 32u) && !(j & 32u); });
  report("move", [](Mask i, Mask j) { return i != j; });
  report("edits", [](Mask i, Mask j) { return std::popcount(i ^ j) / 6.; }, 6);
}
} // namespace
int main(int argc, char** argv) try {
  const bool stable = argc == 2 && std::string_view(argv[1]) == "--stable";
  if (argc != 1 && !stable) throw std::invalid_argument("expected no argument or --stable");
  std::cout << std::setprecision(17);
  int id;
  while (std::cin >> id) {
    if (stable) {
      int count;
      if (!(std::cin >> count) || count < 2 || count > 32) throw std::invalid_argument("expected wave count");
      std::vector<social_provision::overlap::Laws> waves;
      while (count-- > 0)
        waves.push_back(cross_section());
      auto report = social_provision::overlap::common_profiles(waves);
      std::cout << "stable " << id << " " << report.fraction << "\n";
      continue;
    }
    double share;
    if (!(std::cin >> share)) throw std::invalid_argument("expected retained fraction");
    compare(id, share);
  }
  return std::cin.eof() ? 0 : 1;
} catch (const std::exception& e) {
  std::cerr << e.what() << "\n";
  return 1;
}
