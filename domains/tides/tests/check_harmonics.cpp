#include "cases.hpp"

namespace {
void interval(Suite& s) {
  Model m{3, {{90}, {30, {{45, {.2, -.3}}}}}, 1};
  Window w{7, 6, {.8}, {{2, 1}, {.4, .3}}};
  const Vector b{3, .5, 1, -2, .8, .9};
  const auto x = design(m, w);
  s.check("negative sinc lobe", x[2] + 4 / (3 * std::numbers::pi), 1e-15);
  s.check("cosine and sine phase mixing", x[3] + 2 / (3 * std::numbers::pi), 1e-15);
  const auto truth = predict(m, b, w);
  const int N = 40000;
  double y = 0;
  for (int i = 0; i < N; ++i) {
    auto a = w;
    a.hour += a.duration * ((i + .5) / N - .5);
    a.duration = 0;
    y += predict(m, b, a) / N;
  }
  s.check("direct time average with constrained satellite", truth - y, 2e-9);
  w.duration = 4;
  s.require("integer period vanishes", design(m, w)[2] == 0 && design(m, w)[3] == 0);
  w.duration = 0;
  w.hour = 3;
  s.check("zero width", predict(m, b, w) - (3.4 + 0 + .8 * .57 + .9 * .24), 2e-15);
  w.modulation.clear();
  s.check("no modulation", design(m, w)[4] - 1.2, 1e-15);
  w.hour = 360003;
  s.check("integer turns", design(m, w)[4] - 1.2, 1e-15);
}
void currents(Suite& s) {
  auto circle = ellipse({1, 0}, {0, -1});
  s.require("clockwise circle", circle.minor == -1 && circle.major == 1 && !circle.inclination && !circle.lag);
  s.require("no current", !ellipse({}, {}).lag);
  for (auto a : std::array<Complex, 3>{{{1, 1}, {.2, -3}, {-1, 1}}})
    for (auto b : std::array<Complex, 3>{{{1, -1}, {2, .5}, {3, 3}}}) {
      auto e = ellipse(a, b);
      s.check("signed area", e.major * e.minor - std::imag(std::conj(a) * b), 5e-15);
      s.check("power", std::norm(a) + std::norm(b) - e.major * e.major - e.minor * e.minor, 1e-14);
      for (double t : {0., 1., 2., 3.}) {
        auto u = a * std::cos(t) + b * std::sin(t);
        s.check("rotary decomposition", std::abs(u - e.at(t)), 2e-15);
        if (e.lag) {
          auto theta = t - *e.lag;
          const auto v = std::polar(1., *e.inclination) * Complex{e.major * std::cos(theta), e.minor * std::sin(theta)};
          s.check("axes and inclination", std::abs(u - v), 4e-15);
        }
      }
    }
}
void recovery(Suite& s) {
  Model m{2400, {{28.984104}, {30}, {15.041069, {{14.958931, {.33, .04}}}}}, 1};
  Vector b{-.45, 1.75, .3, -.4, .04, .1, -.1, .21};
  std::vector<Reading> data;
  for (int i = 0; i < 2000; i += 5) {
    if (i % 13 < 3) continue;
    Window w{1500 + i + .2 * std::cos(i), .5, {(i - 1000) / 1e5}, {{1, .1}, {1., 0.}, std::polar(.95, .02 * i)}};
    data.push_back({w, predict(m, b, w), i % 3 == 0 ? .2 : 1.});
  }
  auto result = fit(m, data);
  for (std::size_t j = 0; j < b.size(); ++j)
    s.check("variable window and nodal factors", result.coefficients[j] - b[j], 1e-12);
  auto line = harmonic(result, 0).value();
  s.check("amplitude", line.amplitude - .5, 2e-14);
  s.check("lag", line.lag - std::atan2(-.4, .3), 2e-14);
  s.check("independent future", result.predict({5500, .2, {.015}}) - predict(m, b, {5500, .2, {.015}}), 1e-12);
  const auto pairs = separation(m, data);
  s.require("three pairs", pairs.size() == 3 && pairs[0].first == 0 && pairs[0].second == 1);
  s.require("separation", pairs[0].rayleigh > 5 && pairs[0].coherence < .2);
  for (auto& r : data)
    r.value = 0;
  s.require("zero amplitude undefined lag", !harmonic(fit(m, data), 0));
}
void alias(Suite& s) {
  Model m{0, {{30}, {390}}};
  std::vector<Reading> data;
  for (int i = 0; i < 60; ++i)
    data.push_back({{double(i)}, 1.});
  auto z = separation(m, data)[0];
  s.check("large separation", z.rayleigh - 59, 0);
  s.check("still aliased", z.coherence - 1, 1e-15);
  s.require("exact alias", rejects([&] { fit(m, data); }));
  m.lines = {{90}, {30}};
  for (auto& r : data)
    r.when.duration = 4;
  s.require("averaged out", rejects([&] { fit(m, data); }));
  s.require("no pair power", rejects([&] { separation(m, data); }));
  s.require("extra modulation", rejects([&] { design(m, {1, 0, {}, {{1, 0}}}); }));
  s.require("wrong background", rejects([&] { design(m, {1, 0, {.2}}); }));
  s.require("negative interval", rejects([&] { design(m, {1, -2}); }));
  s.require("invalid speed", rejects([] { design({0, {{-2}}}, {1}); }));
  s.require("nonfinite input", rejects([&] { design(m, {NAN}); }));
  s.require("short record", rejects([&] { fit(m, std::span(data).first(5)); }));
}
} // namespace
int main() {
  Suite s;
  interval(s);
  currents(s);
  recovery(s);
  alias(s);
  return s.done();
}
