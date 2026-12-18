// Consumes the sampling frame and paired USGS records prepared by
// check_nlcd.py. No location data or external files needed here.
#include <geography/map_audit/confidence.hpp>
#include <iomanip>
#include <iostream>

namespace {
using namespace geography::map_audit;
bool forest(std::size_t i) { return i == 40; }
bool loss(Transition x) { return forest(x.before) && !forest(x.after); }
bool gain(Transition x) { return !forest(x.before) && forest(x.after); }
bool changed(Transition x) { return x.before != x.after; }
double net(Transition, Transition r) { return double(forest(r.after)) - double(forest(r.before)); }

void line(const char* name, const Vector& values) {
  std::cout << name;
  for (double x : values)
    std::cout << ' ' << x;
  std::cout << '\n';
}
void one(const char* name, const Estimate& v) { line(name, {v.value, v.sampling, v.review, v.prediction, v.se()}); }
void range(const char* name, Range v) { line(name, {v.lower, v.upper}); }
void joint(const Joint& j) {
  line("cells", j.totals);
  line("design", j.sampling.a);
  line("audit", j.review.a);
  line("prediction", j.prediction.a);
}
void account(const Survey& d, Method method) {
  auto x = flow(d, forest, method);
  joint(x.areas);
  one("opening", x.opening);
  one("closing", x.closing);
  one("gain", x.gain);
  one("loss", x.loss);
  one("gross", x.gross);
  one("net", x.net);
}

template <class Event> void assess(const Survey& frame, Event event) {
  const auto a = accuracy(frame, event);
  joint(a.cells);
  one("mapped", a.mapped);
  one("reference", a.reference);
  one("bias", a.bias);
  one("overall", a.overall);
  one("user", a.user.result.value());
  one("producer", a.producer.result.value());

  const auto b = sensitivity_accuracy(frame, event);
  range("range", b.reference);
  range("overall_range", b.overall);
  range("user_range", b.user.defined.value());
  range("producer_range", b.producer.defined.value());
  auto occurrence = [&](Transition, Transition r) { return event(r); };
  for (auto type : {Evidence::primary, Evidence::admissible}) {
    range("interval", area_interval(frame, occurrence, type));
    const auto ci = accuracy_interval(frame, event, type);
    range("user_interval", ci.user.defined.value());
    range("producer_interval", ci.producer.defined.value());
  }
  for (auto v : diagnose(frame, occurrence))
    line("stratum", {double(v.population), double(v.sample), double(v.hits), v.area, v.variance});
}
} // namespace

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  std::cout << std::setprecision(17);
  std::vector<Stratum> strata(21);
  for (auto& h : strata) {
    if (!(std::cin >> h.population)) return 2;
    h.pixel_area = .0009; // 30 m by 30 m in square kilometres
  }
  auto reviewed = strata;
  for (std::size_t i = 0; i < 4629; ++i) {
    Transition m, p, a;
    std::size_t h;
    bool audit;
    if (!(std::cin >> h >> m.before >> m.after >> p.before >> p.after >> a.before >> a.after >> audit) || !h ||
        h > strata.size())
      return 2;
    // The model weights are illustrative. The primary calculation uses
    // only p. Sensitivity considers both intact interpretations.
    strata[h - 1].sample.push_back({i, m, {{p, .75}, {a, .25}}});
    Pixel item{i, m, {{m, 1}}};
    if (audit) item.audit = p;
    reviewed[h - 1].sample.push_back(item);
  }
  const Survey d(100, std::move(strata));
  const Survey audit(100, std::move(reviewed));
  auto agreement = estimate(d, 2, [](Transition m, Transition r, std::span<double> x) {
    x[0] = m.before == r.before;
    x[1] = m.after == r.after;
  });
  joint(agreement);
  account(d, Method::primary);
  range("possible_net", sensitivity(d, net));
  account(d, Method::model);
  account(audit, Method::audited);
  assess(d, changed);
  assess(d, loss);
  assess(d, gain);
  return 0;
}
