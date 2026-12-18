// Read a pair of interval volumes and a gauge scale per row. Emit
// radius, peak storage and both compatible delivery schedules.
#include <hydrology/delivery.hpp>
#include <iomanip>
#include <iostream>

int main() {
  using namespace hydrology::response;
  using namespace hydrology::response::delivery;
  std::size_t count, maximum;
  double capacity;
  std::cout << std::setprecision(17);
  while (std::cin >> count >> maximum >> capacity) {
    if (count == 0 || count > 50000) return 1;
    Vector x(count);
    Record y(count);
    for (std::size_t i = 0; i < count; ++i) {
      Reading q{};
      if (!(std::cin >> x[i] >> q.measured >> q.scale)) return 2;
      y[i] = q;
    }
    auto limits = Limits{0, maximum, capacity};
    auto fit = minimum_tolerance(x, y, limits);
    auto r = std::get_if<Tolerance>(&fit);
    if (!r || !r->below) return 3;
    const auto& a = r->solution.earliest;
    const auto& b = r->solution.latest;
    auto conflict = *r->below;
    std::cout << r->upper << ' ' << a.peak_storage << ' ' << a.max_lag << ' ' << a.stored.back() << ' ' << b.stored.back()
              << ' ' << conflict.first << ' ' << conflict.end << ' ' << static_cast<int>(conflict.cause);
    for (auto v : a.delivered)
      std::cout << ' ' << v;
    for (auto v : b.delivered)
      std::cout << ' ' << v;
    std::cout << '\n';
  }
}
