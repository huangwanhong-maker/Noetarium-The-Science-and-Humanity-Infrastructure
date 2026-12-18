#include "common.hpp"
#include <oceanography/reef_heat/reconcile.hpp>

namespace {
void lattice(Suite& s) {
  // Complete integer trajectories with gaps straddling the gate.
  std::array domain{Range{7, 12}, Range{8, 13}, Range{12, 15}, Range{1, 2}, Range{7, 14}};
  Rule rule{3, 10};
  for (int q = 0; q < 120; ++q) {
    std::vector<Report> rows;
    for (std::size_t j = 0; j < 3; ++j) {
      int value = (q / (j == 0 ? 1 : j == 1 ? 5 : 25)) % 5;
      rows.push_back({j + 3, {value, value + q % 2}});
    }
    std::vector<int> low(5, 100), high(5, -1);
    unsigned count = 0;
    auto check = [&](std::span<const int> x) {
      for (std::size_t j = 0; j < 5; ++j)
        if (!domain[j].contains(x[j])) return false;
      for (auto r : rows)
        if (!r.published.contains(direct(x.subspan(r.end - 3, 3), 0, 10))) return false;
      return true;
    };
    for (int a = 7; a <= 12; ++a)
      for (int b = 8; b <= 13; ++b)
        for (int c = 12; c <= 15; ++c)
          for (int d = 1; d <= 2; ++d)
            for (int e = 7; e <= 14; ++e) {
              std::array x{a, b, c, d, e};
              if (check(x)) {
                for (int i = 0; i < 5; ++i) {
                  low[i] = std::min(low[i], x[i]);
                  high[i] = std::max(high[i], x[i]);
                }
                ++count;
              }
            }
    auto p = reconcile(domain, 0, rows, rule);
    s.require("joint reports versus enumeration", count ? bool(p && check(*p)) : !p);
    bool agrees = true;
    for (std::size_t j = 0; j < domain.size(); ++j) {
      auto r = recover(domain, 0, rows, j, rule);
      agrees &= count ? bool(r && check(r->cold) && check(r->warm) && r->cold[j] == low[j] && r->warm[j] == high[j]) : !r;
    }
    s.require("coordinate envelopes and witnesses", agrees);
  }
}
} // namespace
int main() {
  Suite s;
  lattice(s);
  std::array temp{Range{2800, 3100}};
  std::array domain{Report{1, {1, 1}}};
  s.require("relaxation can require impossible heat", !reconcile(temp, 2900, domain, {1, 100}));
  rejects<std::runtime_error>(s, "stop before branch", [&] { reconcile(temp, 2900, domain, {1, 100}, 1); });
  rejects(s, "invalid budget", [&] { reconcile(temp, 2900, domain, {1, 100}, 0); });
  auto t = recover(temp, 2900, std::array{Report{1, {14, 14}}}, 0, {1, 100});
  s.require("rounding half-open upper", t && t->envelope.low == 3000 && t->envelope.high == 3001);
  auto cool = recover(temp, 2900, std::array{Report{1, {0, 0}}}, 0, {1, 100});
  s.require("cool temperatures indistinguishable", cool && cool->envelope.low == 2800 && cool->envelope.high == 2999);
  std::vector<Range> three(3, {2900, 3100});
  three[0] = {2900, 2900};
  three[2] = three[0];
  std::array conflict{Report{2, {0, 0}}, Report{3, {14, 14}}};
  s.require("locally possible, globally incompatible", !reconcile(three, 2900, conflict, {2}));
  rejects(s, "invalid recovery day", [&] { recover(temp, 2900, domain, 1, {1}); });
  rejects<std::length_error>(s, "uncertain day cap", [&] { reconcile(std::vector<Range>(513, {2800, 3100}), 2900, {}); });
  return s.done();
}
