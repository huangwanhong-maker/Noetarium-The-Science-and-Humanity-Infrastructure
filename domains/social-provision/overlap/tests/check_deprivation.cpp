#include "common.hpp"

int main() {
  Suite s;
  CountingRule r({6, 3, 3, 2, 2, 2}, 6);
  auto h = r.headcount(), all = r.adjusted(), clears = r.release(56);
  auto a = r.adjusted(1), b = r.adjusted(6), c = r.adjusted(56);
  auto shares = r.allocation(56);
  // Clearing the sole monetary deficit accounts for the exit under every
  // permutation, even if all six services belong to the package.
  const auto full = r.allocation(63);
  Laws six(6);
  for (const auto& score : full)
    six.check(score);
  s.require("six-service allocation is an admissible score", full[0][1] == 1.);
  s.require("six-service upper endpoint", bounds(six, full[0]).upper.value == 1.);
  const CountingRule largest(std::vector<unsigned>(10, 1), 1);
  const auto ten = largest.allocation(1023);
  s.require("pivotal under every order at dimension cap", ten[9][512] == 1.);
  s.require("ten interchangeable services", ten[9][1023] == .1);
  for (Mask i = 0; i < 64; ++i) {
    unsigned e = std::popcount(i & 6u), k = std::popcount(i & 56u);
    bool expected = (i & 1u) || e == 2 || k == 3 || (e && k >= 2);
    s.require("one-third threshold", (h[i] == 1) == expected);
    near(s, "censored decomposition", all[i], a[i] + b[i] + c[i]);
    double sum = 0;
    for (unsigned j = 0; j < 6; ++j)
      sum += shares[j][i];
    near(s, "package telescopes", sum, clears[i]);
    bool free = expected && !(i & 1u) && e < 2;
    near(s, "dimensional release", clears[i], free ? 1. : 0.);
  }
  near(s, "electricity alone clears all infrastructure pattern", r.release(8)[56], 1.);
  near(s, "exchangeable infrastructure", shares[3][56], 1. / 3.);
  near(s, "education plus three services", r.release(8)[58], 0.);
  near(s, "two services now enough", r.release(24)[58], 1.);
  near(s, "other service not in package", r.allocation(24)[5][56], 0.);
  near(s, "substitution", r.allocation(24)[3][56], .5);
  CountingRule unequal({1, 2, 4, 8}, 7);
  Values mass{.02, .01, .15, .12, .11, .1, .03, .06, .07, .04, .04, .05, .05, .05, .03, .07};
  Laws u(4);
  s.require("test population", u.accepts(mass));
  for (Mask group = 1; group < 16; ++group) {
    auto expected = unequal.allocation(group);
    std::vector<unsigned> order;
    for (unsigned i = 0; i < 4; ++i)
      if (group & (1u << i)) order.push_back(i);
    Values v(4);
    double count = 0;
    do {
      Mask covered = 0;
      for (auto j : order) {
        v[j] += mean(mass, unequal.release(covered | (1u << j))) - mean(mass, unequal.release(covered));
        covered |= 1u << j;
      }
      ++count;
    } while (std::next_permutation(order.begin(), order.end()));
    for (unsigned j = 0; j < 4; ++j)
      near(s, "exact order average", mean(mass, expected[j]), v[j] / count);
  }
  CountingRule wide({~0u, ~0u}, static_cast<std::uint64_t>(~0u) + 1);
  s.require("weights sum in wide type", wide.counted(3) && !wide.counted(1));
  rejects(s, "zero weight", [] { CountingRule v({1, 0}, 1); });
  rejects(s, "zero cutoff", [] { CountingRule v({1}, 0); });
  rejects(s, "high cutoff", [] { CountingRule v({1}, 2); });
  rejects(s, "unknown service", [&] { r.release(64); });
  rejects(s, "unknown subset", [&] { r.adjusted(64); });
  rejects(s, "unknown coalition", [&] { r.allocation(64); });
  return s.done();
}
