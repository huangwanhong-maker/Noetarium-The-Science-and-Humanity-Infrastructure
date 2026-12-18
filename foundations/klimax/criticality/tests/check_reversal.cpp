#include <klimax/criticality/hidden.hpp>
#include <calx/verification/check.hpp>
#include <array>
#include <iomanip>
#include <iostream>
#include <string>
using namespace klimax::criticality::reversal;
using Record = std::vector<std::optional<std::size_t>>;

static Hidden clock_model(long double error) {
  Hidden h{Law(6, 1.L / 6), Rows(6, Law(6)), Rows(6, Law(2))};
  const int label[] = {0, 0, 1, 0, 1, 1};
  for (int i = 0; i < 6; ++i) {
    h.transition[i][i] = .15L;
    h.transition[i][(i + 5) % 6] = .1L;
    h.transition[i][(i + 1) % 6] = .75L;
    h.detector[i][label[i]] = 1 - error;
    h.detector[i][1 - label[i]] = error;
  }
  return h;
}

static int reference() {
  std::cout << std::setprecision(18);
  for (long double error : {0.L, .12L, .5L})
    for (std::size_t lag : {1, 2, 4})
      for (std::size_t width = 1; width <= 8; ++width) {
        auto model = predict(Alphabet(2, width), clock_model(error), lag);
        auto& m = model.measured;
        std::cout << "ring " << error << ' ' << lag << ' ' << width << ' ' << model.hidden_full << ' '
                  << model.hidden_sampled << ' ' << m.relative_entropy << ' ' << m.triangular;
        for (auto p : model.words)
          std::cout << ' ' << p;
        std::cout << "\n";
      }
  return 0;
}

static int rain() {
  std::cout << std::setprecision(17);
  std::vector<Record> batches(17);
  for (auto& batch : batches) {
    std::size_t n;
    if (!(std::cin >> n) || n > 9000 || n < 200) return 2;
    batch.resize(n);
    for (auto& value : batch) {
      unsigned int mass;
      if (!(std::cin >> mass) || mass > 1000000) return 3;
      value = mass == 0 ? 0 : mass < 10 ? 1 : 2;
    }
  }
  std::vector<Contrast> contrasts;
  for (auto length : {2, 4, 6})
    for (auto lag : {1, 3, 12}) {
      Alphabet a(3, length);
      std::vector<Counts> tables;
      Counts total(a.size());
      for (const auto& batch : batches) {
        auto table = a.count(batch, lag);
        for (std::size_t i = 0; i < total.size(); ++i)
          total[i] += table[i];
        tables.push_back(std::move(table));
      }
      contrasts.emplace_back(a, tables);
      auto m = measure(a, total);
      std::cout << "case " << length << ' ' << lag << ' ' << m.total << ' ' << m.relative_entropy << ' '
                << m.jensen_shannon << ' ' << m.variation << ' ' << m.unmatched << ' ' << m.dominant << ' '
                << total[m.dominant] << ' ' << total[a.reverse(m.dominant)] << '\n';
    }
  auto tested = test(contrasts);
  for (std::size_t i = 0; i < contrasts.size(); ++i)
    std::cout << "test " << tested.observed[i] << ' ' << tested.mean[i] << ' ' << tested.p[i] << ' '
              << tested.adjusted_p[i] << '\n';
  std::cout << "family " << tested.orientations << ' ' << tested.omnibus_p << '\n';
  return 0;
}

int main(int argc, char** argv) {
  if (argc == 2 && std::string(argv[1]) == "--reference") return reference();
  if (argc == 2 && std::string(argv[1]) == "--rain") return rain();
  calx::verification::Suite s;
  auto reject = [&](std::string name, auto f) {
    try {
      f();
      s.require(name, false);
    } catch (const std::logic_error&) {
      s.require(name, true);
    }
  };
  Alphabet a(3, 4, {2, 1, 0});
  for (std::size_t w = 0; w < a.size(); ++w) {
    auto v = a.decode(w);
    auto rev = a.decode(a.reverse(w));
    std::reverse(rev.begin(), rev.end());
    for (auto& c : rev)
      c = 2 - c;
    s.require("code and reversal", v == rev && a.encode(v) == w && a.reverse(a.reverse(w)) == w);
  }
  const Record observations{0, 1, 1, 0, std::nullopt, 1, 0, 1, 1, 1};
  Alphabet pairs(2, 2);
  s.require("missing breaks words", pairs.count(observations) == Counts{0, 2, 2, 3});
  s.require("intermediate missing", pairs.count(observations, 2) == Counts{0, 2, 1, 2});
  s.require("very large lag", pairs.count(observations, std::size_t(-1)) == Counts(4));
  auto m = measure(pairs, Counts{4, 3, 1, 2});
  s.check("pair KL", m.relative_entropy - .2 * std::log(3), 1e-14);
  s.check("pair JS", m.jensen_shannon - (.3 * std::log(1.5) - .1 * std::log(2)), 1e-14);
  s.check("pair TV", m.variation - .2, 1e-14);
  s.check("pair triangular", m.triangular - .1, 1e-14);
  s.require("match", m.total == 10 && m.unmatched == 0 && m.dominant == 1);
  m = measure(pairs, Counts{0, 0, 5, 0});
  s.require("missing inverse",
            m.unmatched == 1 && std::isinf(m.relative_entropy) && m.triangular == 1 && m.variation == 1);
  s.check("separated JS", m.jensen_shannon - std::log(2), 1e-15);
  auto near = measure(pairs, Law{0, 1 + 1e-9L, 1 - 1e-9L, 0});
  s.check("small residual JS", near.jensen_shannon / 5.e-19 - 1, 5.e-7);
  s.check("small residual KL", near.relative_entropy / 2.e-18 - 1, 5.e-7);

  std::vector<Counts> same(6, Counts{5, 4, 3, 0});
  auto balanced = same;
  for (int i : {0, 1, 2})
    std::swap(balanced[i][1], balanced[i][2]);
  auto symmetric = std::vector<Counts>(6, Counts{0, 3, 3, 0});
  auto masks = std::array{Contrast(pairs, same), Contrast(pairs, balanced), Contrast(pairs, symmetric)};
  auto exact = test(masks);
  s.require("aligned", exact.orientations == 32 && exact.p[0] == 1.L / 32 && exact.adjusted_p[0] == 2.L / 32);
  s.require("opposed", exact.p[1] == 1 && exact.adjusted_p[1] == 1);
  s.require("zero null", exact.mean[2] == 0 && exact.p[2] == 1 && exact.adjusted_p[2] == 1);
  s.require("omnibus", exact.omnibus_p == 2.L / 32);
  s.check("mean under flips", double(exact.mean[0] * 6 - exact.observed[0]), 1e-14);
  std::vector<Counts> uneven{{3, 20, 5, 10}, {2, 5, 12, 15}, {180, 5, 1, 1}, {1, 0, 5, 8}, {9, 8, 2, 5}};
  Contrast contrast(pairs, uneven);
  long double mean = 0;
  for (std::uint32_t code = 0; code < 32; ++code) {
    Counts counts(4);
    for (int b = 0; b < 5; ++b)
      for (int i = 0; i < 4; ++i)
        counts[i] += uneven[b][(code >> b) & 1 ? pairs.reverse(i) : i];
    s.check("reflected block score", double(contrast.statistic(code)) - measure(pairs, counts).triangular, 1e-14);
    mean += measure(pairs, counts).triangular / 32;
  }
  s.check("expected randomization statistic", double(mean - contrast.expected()), 1e-14);

  auto h = clock_model(0);
  double previous = 0;
  for (std::size_t k = 1; k <= 10; ++k) {
    Alphabet alphabet(2, k);
    auto known = predict(alphabet, h), noisy = predict(alphabet, clock_model(.12L)),
         masked = predict(alphabet, clock_model(.5L));
    const auto kl = known.measured.relative_entropy;
    s.check("probability", double(known.measured.total - 1), 2e-14);
    s.check("ring production", known.hidden_full - (k - 1) * .65 * std::log(7.5), 3e-14);
    s.require("marginal lower bound", kl >= previous - 1e-14 && kl <= known.hidden_sampled + 1e-14);
    s.require("noisy sensor lower bound", noisy.measured.relative_entropy <= kl + 1e-14);
    s.check("independent sensor", masked.measured.relative_entropy, 1.e-22);
    if (k <= 3) s.check("short binary words hide current", kl, 1e-22);
    if (k >= 6) s.require("long words carry arrow", kl > 1e-3);
    previous = kl;
  }
  auto perfect = h;
  perfect.detector = Rows(6, Law(6));
  for (int i = 0; i < 6; i++)
    perfect.detector[i][i] = 1;
  for (int lag : {1, 2, 3, 10, 1000}) {
    auto known = predict(Alphabet(6, 3), perfect, lag);
    s.check("direct readout", known.measured.relative_entropy - known.hidden_sampled, 5e-14);
    s.require("unseen transitions", known.hidden_sampled <= known.hidden_full + 1e-12);
  }
  // A deterministic clockwise cycle is reversed by exchanging left and right.
  Hidden cycle{{.25, .25, .25, .25},
               {{0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}, {1, 0, 0, 0}},
               {{0, 1, 0}, {0, 0, 1}, {0, 1, 0}, {1, 0, 0}},
               {0, 3, 2, 1}};
  s.check("odd readout and odd states", predict(a, cycle).hidden_full, 0.);
  auto even = cycle;
  even.parity.clear();
  s.require("directed even cycle", std::isinf(predict(Alphabet(3, 4), even).hidden_full));
  Hidden velocity{{.75, .25}, {{.75, .25}, {.75, .25}}, {{1, 0}, {0, 1}}, {1, 0}};
  auto odd = predict(Alphabet(2, 6, {1, 0}), velocity, 2);
  s.check("biased velocity", odd.hidden_one - .5 * std::log(3.), 1e-14);
  s.check("sampled includes endpoints", odd.hidden_sampled - 6 * odd.hidden_one, 1e-14);
  s.check("full includes endpoints", odd.hidden_full - 11 * odd.hidden_one, 1e-14);
  s.check("reversal of every sign", odd.measured.relative_entropy - odd.hidden_sampled, 1e-14);
  reject("impossible alphabets", [] { Alphabet(1, 2); });
  reject("too many words", [] { Alphabet(2, 21); });
  reject("too many symbols", [] { Alphabet(std::size_t(-1), 1); });
  reject("invalid reversal", [] { Alphabet(3, 3, {1, 2, 0}); });
  reject("missing reversal", [] { Alphabet(3, 3, {0, 3, 2}); });
  reject("bad observation", [&] { pairs.count(Record{2}); });
  reject("zero lag", [&] { pairs.count(observations, 0); });
  reject("no weights", [&] { measure(a, Counts(a.size())); });
  reject("negative weight", [&] { measure(pairs, Law{0, 1, -1, 2}); });
  reject("empty family", [] { test({}); });
  reject("empty block", [&] { Contrast(pairs, std::vector<Counts>(2, Counts(4))); });
  reject("unaligned blocks", [&] { test(std::array{masks.front(), contrast}); });
  reject("too many blocks", [&] { Contrast(pairs, std::vector<Counts>(22, Counts(4, 1))); });
  reject("detector parity", [&] { predict(a, even); });
  reject("sampling stride", [&] { predict(pairs, h, 0); });
  h.stationary[0] += .01;
  h.stationary[1] -= .01;
  reject("nonstationarity", [&] { predict(pairs, h); });
  h = clock_model(0);
  h.transition[0][0] = 1.;
  reject("invalid kernel", [&] { predict(pairs, h); });
  h = clock_model(0);
  h.detector[3][1] = std::nan("");
  reject("invalid detector", [&] { predict(pairs, h); });
  return s.done();
}
