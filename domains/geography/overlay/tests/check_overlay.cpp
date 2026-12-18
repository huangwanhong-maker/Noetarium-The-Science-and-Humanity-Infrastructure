#include <geography/overlay/overlay.hpp>
#include <calx/verification/check.hpp>

#include <array>
#include <limits>

namespace {
using namespace geography::overlay;
using calx::verification::Suite;

template <class F> bool rejects(F f) {
  try {
    f();
  } catch (const std::invalid_argument&) {
    return true;
  }
  return false;
}
template <class F> bool outside(F f) {
  try {
    f();
  } catch (const std::out_of_range&) {
    return true;
  }
  return false;
}

constexpr auto nan_value = std::numeric_limits<double>::quiet_NaN();
constexpr auto inf = std::numeric_limits<double>::infinity();

void geometry(Suite& s) {
  const Point rational{Exact(1, 5), Exact(2, 3)};
  s.require("explicit rationals are exact", rational.x * 5 == 1 && rational.y * 3 == 2);
  s.require("binary coordinate preserves finite input",
            Point{.1f, .1}.x != Point{.1f, .1}.y && Point{.1f, .1}.y == Exact(3602879701896397LL, 36028797018963968LL));
  constexpr double tiny = std::numeric_limits<double>::denorm_min();
  s.require("preserves a subnormal coordinate", Point{tiny, 0}.x.to_double() == tiny);
  const Exact x = 9007199254740993LL;
  const Polygon narrow({{x, 2}, {x + Exact(1, 10), 2}, {x, 3}});
  s.require("sliver beyond integer precision of binary64", narrow.area() == Exact(1, 20));

  const Ring outer{{0, 0}, {6, 0}, {6, 6}, {0, 6}, {0, 0}};
  const Ring hole{{1, 1}, {5, 1}, {5, 5}, {1, 5}};
  const Polygon donut(outer, {hole});
  s.require("open + explicitly closed, matching orientations", donut.area() == 20);
  s.require("inside shell", donut.locate({.5, .5}) == Location::inside);
  s.require("inside hole", donut.locate({3, 3}) == Location::outside);
  s.require("vertex on outer boundary", donut.locate({0, 6}) == Location::boundary);
  s.require("edge of hole", donut.locate({1, 4}) == Location::boundary);
  s.require("outside shell", donut.locate({9, 0}) == Location::outside);
  const Polygon island({{2, 2}, {2, 4}, {4, 4}, {4, 2}});
  const Region archipelago({donut, island});
  s.require("island enclosed by hole", archipelago.area() == 24);
  s.require("hole excludes island", intersection_area(donut, island) == 0);
  s.require("area is idempotent", intersection_area(archipelago, archipelago) == 24);
  const Polygon stripe({{-1, 3}, {7, 3}, {7, 4}, {-1, 4}});
  s.require("cut through a hole leaves two components", intersection_area(donut, stripe) == 2);
  s.require("multipart includes cut island", intersection_area(archipelago, Region({stripe})) == 4);
  Ring u{{0, 0}, {6, 0}, {6, 6}, {4, 6}, {4, 1}, {2, 1}, {2, 6}, {0, 6}};
  const Polygon base(u);
  bool invariant = true;
  for (int i = 0; i < 16; ++i) {
    if (i == 8) std::reverse(u.begin(), u.end());
    std::rotate(u.begin(), u.begin() + 1, u.end());
    const Polygon q(u);
    invariant = invariant && q.area() == 26 && intersection_area(q, stripe) == 4 && intersection_area(q, base) == 26 &&
                intersection_area(base, q) == 26;
  }
  s.require("fan cancellation across all start vertices and orientations", invariant);
  s.require("straight subdivision is allowed", Polygon({{0, 0}, {1, 0}, {2, 0}, {2, 3}, {0, 3}}).area() == 6);
  s.require("components may share an edge",
            Region({Polygon({{0, 0}, {2, 0}, {0, 2}}), Polygon({{2, 0}, {2, 2}, {0, 2}})}).area() == 4);
}

void grids(Suite& s) {
  const Grid g(3, 2, {0, 2}, {1, 0}, {0, -1});
  const Region triangle({Polygon({{0, 0}, {3, 0}, {0, 2}})});
  const auto cells = g.coverage(triangle);
  s.require("north up triangle has five hits", cells.size() == 5 && cells[0].cell == 0 && cells[2].cell == 3);
  s.require("fractional slivers", cells[0].fraction == Exact(2, 3) && cells[1].fraction == Exact(1, 12) &&
                                      cells[2].fraction == 1 && cells[3].fraction == Exact(11, 12) &&
                                      cells[4].fraction == Exact(1, 3));
  s.require("skip edge contact", g.coverage(Region({Polygon({{3, 0}, {5, 0}, {3, 2}})})).empty());
  const Exact distant = Exact::parse("10000000000000000000000000000");
  s.require("clip far outside before index conversion",
            g.coverage(Region({Polygon({{distant, 1}, {distant + 1, 3}, {distant, 3}})})).empty());
  const Grid skew(3, 2, {7, -9}, {-1, 2}, {2, 1});
  const Point p{Exact(1, 3), Exact(2, 5)};
  s.require("inverse affine transform", skew.pixel(skew.project(p)) == p && skew.cell_area() == 5);
  s.require("mirrored cell orientation", Polygon(skew.cell(3)).area() == 5);
  const Region both({Polygon(skew.cell(2)), Polygon(skew.cell(5))});
  const auto v = skew.coverage(both);
  s.require("integer boundaries in affine coordinates",
            v.size() == 2 && v[0].cell == 2 && v[1].cell == 5 && v[1].area == 5);

  const Region z({Polygon({{-1, 0}, {2, 0}, {2, 2}, {-1, 2}})});
  const double data[]{1, 3, 5, nan_value, 8, 0};
  const std::uint8_t mask[]{1, 1, 1, 0, 1, 1};
  const Statistics a = zonal(g, z, {data, mask});
  s.require("area support distinguishes missing footprint and missing values",
            a.selected_area == 6 && a.covered_area == 4 && a.valid_area == 3);
  s.require("valid range", a.minimum == 1 && a.maximum == 8);
  s.check("area mean", a.mean.value() - 4, 0);
  s.check("population variance", a.variance.value() - 26. / 3, 1e-14);

  const Grid target(1, 1, {0, 0}, {2, 0}, {0, 2});
  const auto b = Plan(g, target).intensive({data, mask})[0];
  s.require("valid-area normalization in remapping",
            b.mean == a.mean && b.variance == a.variance && b.valid_area == 3 && b.selected_area == 4);
  const std::uint8_t empty[6]{};
  const auto missing = Plan(g, target).intensive({data, empty})[0];
  s.require("all missing yields absent statistics", missing.valid_area == 0 && missing.covered_area == 4 &&
                                                        !missing.minimum && !missing.maximum && !missing.mean &&
                                                        !missing.variance);
  const Grid two(2, 1, {0, 0}, {1, 0}, {0, 2});
  const double large[]{1.e15, 1.e15 + 1};
  s.require("variance after large translation", Plan(two, target).intensive({large})[0].variance == .25);
  const double extreme[]{1.e300, -1.e300};
  bool overflow = false;
  try {
    Plan(two, target).intensive({extreme});
  } catch (const std::overflow_error&) {
    overflow = true;
  }
  s.require("unrepresentable moment reported", overflow);
}

void mapping(Suite& s) {
  const Grid coarse(2, 1, {0, 0}, {4, 0}, {0, 1});
  const Grid fine(3, 1, {1, 0}, {2, 0}, {0, 1});
  const Region limits({Polygon({{0, 0}, {6, 0}, {6, 1}, {0, 1}})});
  const double data[]{80, 40};
  const Plan p(coarse, fine, limits);
  const auto a = p.counts({data});
  s.require("conservative totals include lost support",
            a.valid_input == 120 && a.outside_zone == 20 && a.outside_target == 20 && a.mapped == 80);
  s.require("count remap by fraction of source",
            a.cells[0].count == 40 && a.cells[1].count == 30 && a.cells[2].count == 10);
  s.require("valid footprint is independent of mass",
            a.cells[1].valid_area == 2 && a.cells[2].covered_area == 1 && a.cells[2].selected_area == 1);
  const double rates[]{1, 4, 0};
  const auto b = p.counts({data}, rates);
  s.require("weight times area, normalization per donor",
            b.cells[0].count == 20 && b.cells[1].count == 60 && b.cells[2].count == 0);
  s.require("reweighting preserves exterior support",
            b.outside_zone == 20 && b.outside_target == 20 && b.unsupported == 0 && b.mapped == 80);
  const double none[]{1, 0, 0};
  const auto c = p.counts({data}, none);
  s.require("zero-weight support reported separately", c.unsupported == 20 && c.mapped == 60 && c.cells[0].count == 60);
  const std::uint8_t mask[]{0, 1};
  const auto d = p.counts({data, mask});
  s.require("masked donors excluded", d.valid_input == 40 && d.mapped == 20 && d.cells[1].count == 10 &&
                                          d.cells[1].covered_area == 2 && d.cells[1].valid_area == 1 &&
                                          d.cells[0].valid_area == 0);
  const auto mean = p.intensive({data});
  s.require("intensive field uses fractional footprint",
            mean[1].mean == 60 && mean[1].variance == 400 && mean[2].mean == 40);
  const auto identity = Plan(coarse, coarse).counts({data});
  s.require("identity preserves both counts",
            identity.cells[0].count == 80 && identity.cells[1].count == 40 && identity.mapped == 120);
  const auto partial = Plan(fine, coarse).intensive({rates});
  s.require("area-weighted intensive statistic",
            partial[0].mean == 2 && partial[0].valid_area == 3 && partial[0].selected_area == 4);

  const Grid distant(1, 1, {8, 0}, {1, 0}, {0, 1});
  const auto disjoint = Plan(coarse, distant).counts({data});
  s.require("disjoint target",
            disjoint.outside_target == 120 && disjoint.mapped == 0 && disjoint.cells[0].valid_area == 0);
}

void exposure(Suite& s) {
  const Grid src(1, 1, {0, 0}, {2, 0}, {0, 1});
  const Grid dst(2, 1, {0, 0}, {1, 0}, {0, 1});
  const Region west({Polygon({{0, 0}, {1, 0}, {1, 1}, {0, 1}})});
  const double pop[]{220}, depth[]{0, .5};
  const auto left = Plan(src, dst, west).exposure({pop}, {depth}, .5);
  s.require("disjoint zone and hazard within one population cell",
            left.known_population == 110 && left.exposed_population == 0 && left.placement_upper == 0);
  const Plan full(src, dst);
  const auto a = full.exposure({pop}, {depth}, .5);
  s.require("threshold is inclusive",
            a.exposed_population == 110 && a.assessed_population == 220 && a.population_weighted_mean == .25);
  s.require("partial hazard placement bounds", a.placement_lower == 0 && a.placement_upper == 220);
  const auto b = full.exposure({pop}, {depth}, 0);
  s.require("complete hazard placement bounds", b.placement_lower == 220 && b.placement_upper == 220);
  const std::uint8_t empty[]{0, 0};
  const auto c = full.exposure({pop}, {depth, empty}, 1);
  s.require("unobserved hazard is not safe", c.unknown_hazard_population == 220 && c.exposed_population == 0 &&
                                                 !c.population_weighted_mean && c.placement_upper == 220);
  const Grid west_tile(1, 1, {0, 0}, {1, 0}, {0, 1});
  const double h[]{1};
  const Region wide({Polygon({{-1, 0}, {2, 0}, {2, 1}, {-1, 1}})});
  const auto d = Plan(src, west_tile, wide).exposure({pop}, {h}, 1);
  s.require("hazard exterior reported as unknown", d.known_population == 220 && d.assessed_population == 110 &&
                                                       d.exposed_population == 110 && d.unknown_hazard_population == 110 &&
                                                       d.population_weighted_mean == 1);
  s.require("population exterior reported as area", d.requested_area == 3 && d.unknown_population_area == 1);
  const double zero[]{0};
  const auto nobody = full.exposure({zero}, {depth}, 0);
  s.require("zero is observed",
            nobody.known_population == 0 && nobody.unknown_population_area == 0 && !nobody.population_weighted_mean);
  const std::uint8_t absent[]{0};
  const auto masked = full.exposure({pop, absent}, {depth}, 0);
  s.require("population gaps unbounded",
            masked.unknown_population_area == 2 && masked.known_population == 0 && masked.placement_upper == 0);

  // Both grids have partial cover. Only one quarter of the source
  // area is common to the zone and the observed hazard footprint.
  const Grid offset(1, 1, {.5, 0}, {1, 0}, {0, 1});
  const auto joint = Plan(src, offset, west).exposure({pop}, {h}, 1);
  s.require("direct triple intersection", joint.exposed_population == 55 && joint.unknown_hazard_population == 55);
}

void transitions(Suite& s) {
  const Grid src(2, 1, {0, 0}, {2, 0}, {0, 1});
  const Grid dst(2, 1, {1, 0}, {2, 0}, {0, 1});
  const int before[]{1, -1}, after[]{0, 2};
  const auto union_table = Plan(src, dst).transitions(before, after);
  s.require("class table covers union of footprints",
            union_table.requested_area == 5 && union_table.common_footprint == 3);
  s.require("paired area excludes missing classes",
            union_table.paired_valid_area == 1 && union_table.area.at({1, 0}) == 1 && union_table.area.at({-1, 2}) == 1 &&
                union_table.area.at({-1, 0}) == 1);
  s.require("track exterior on either side", union_table.area.at({1, -2}) == 1 && union_table.area.at({-2, 2}) == 1);
  const Region district({Polygon({{.5, 0}, {6, 0}, {6, 1}, {.5, 1}})});
  const auto restricted = Plan(src, dst, district).transitions(before, after);
  s.require("zone beyond both footprints", restricted.requested_area == Exact(11, 2) &&
                                               restricted.area.at({-2, -2}) == 1 &&
                                               restricted.area.at({1, -2}) == Exact(1, 2));
  const auto reverse = Plan(dst, src, district).transitions(after, before);
  bool transpose = reverse.area.size() == restricted.area.size();
  for (const auto& [pair, a] : restricted.area)
    transpose = transpose && a == reverse.area.at({pair.second, pair.first});
  s.require("reversing dates transposes class table", transpose);
  // Same aligned example as ecology/accounts/README.md, in square metres.
  const Grid cells(4, 1, {0, 0}, {100, 0}, {0, 100});
  const int start[]{1, 1, 2, -1}, end[]{1, 2, 2, 1};
  const auto aligned = Plan(cells, cells).transitions(start, end);
  s.require("aligned account compatibility", aligned.area.at({1, 1}) == 10000 && aligned.area.at({1, 2}) == 10000 &&
                                                 aligned.area.at({-1, 1}) == 10000 && aligned.paired_valid_area == 30000);
  s.require("class layer length", rejects([&] { Plan(src, dst).transitions(start, end); }));
  const int invalid[]{-2, 1};
  s.require("class code reserved for exterior", rejects([&] { Plan(src, dst).transitions(invalid, after); }));
}

void properties(Suite& s) {
  // Exact equalities over families of mirrored, transposed and oblique grids.
  bool symmetry = true, conservation = true, constant_field = true, monotonic = true, partition = true;
  const Grid source(3, 2, {-1, 3}, {2, .5}, {0, -2});
  const Region zone({Polygon({{-1, 0}, {5, -1}, {4, 3}, {2, 2}, {0, 4}})});
  const double p[]{13, 17, .1, 35, 40, 0}, f[]{4, 4, 4, 4, 4, 4};
  const double w[]{1, 2, 3, 0, 0, 1, 0, 0, 2};
  for (int t = -3; t <= 3; ++t) {
    const Grid target(3, 3, {t, 1}, {t, 1}, {-1, t});
    const Plan forward(source, target, zone), backward(target, source, zone);
    std::map<std::pair<std::size_t, std::size_t>, Exact> entries, transposed;
    std::vector<Exact> covered(source.size());
    for (const auto& e : forward.entries()) {
      entries[{e.source, e.target}] = e.area;
      covered[e.source] += e.area;
    }
    for (const auto& e : backward.entries())
      transposed[{e.target, e.source}] = e.area;
    symmetry = symmetry && transposed == entries;
    for (std::size_t i = 0; i < source.size(); ++i)
      partition = partition && covered[i] >= 0 && covered[i] <= forward.source_support(i);
    const auto m = forward.counts({p}, w);
    Exact total;
    for (const auto& c : m.cells)
      total += c.count;
    conservation =
        conservation && total == m.mapped && total + m.outside_zone + m.outside_target + m.unsupported == m.valid_input;
    for (const auto& a : forward.intensive({f}))
      constant_field = constant_field && (a.valid_area.is_zero() ? !a.mean : a.mean == 4 && a.variance == 0);
    const auto a = forward.exposure({p}, {w}, 1), b = forward.exposure({p}, {w}, 2);
    monotonic = monotonic && b.exposed_population <= a.exposed_population && a.placement_lower <= a.exposed_population &&
                a.placement_upper >= a.exposed_population + a.unknown_hazard_population &&
                a.known_population == a.assessed_population + a.unknown_hazard_population;
  }
  s.require("swap grid order transposes exact sparse matrix", symmetry);
  s.require("source intersections form a subpartition", partition);
  s.require("exact mass conservation under arbitrary weights", conservation);
  s.require("constant field invariant under remap", constant_field);
  s.require("exposure monotonicity and bounds", monotonic);

  const Grid coarse(1, 1, {0, 0}, {5, 0}, {0, 4});
  const auto expected = coarse.coverage(zone)[0].area;
  bool additive = true;
  for (int n : {2, 3, 5, 7}) {
    const Grid fine(n, n, {5, 0}, {0, Exact(4, n)}, {Exact(-5, n), 0});
    const Plan plan(coarse, fine, zone);
    Exact sum;
    for (const auto& e : plan.entries())
      sum += e.area;
    additive = additive && sum == expected;
  }
  s.require("noncommensurate refinement preserves exact area", additive);
}

void reference(Suite& s) {
  // overlay_reference.py, Shapely 2.1.2 / GEOS 3.13.1. Each cell
  // boundary is an independent polygon for the external calculation.
  const Grid source(4, 3, {0, 7}, {2, .25}, {.5, -2});
  const Grid target(3, 4, {1, 0}, {2, .5}, {-.25, 2});
  const Region zone({Polygon({{0, 1}, {7, 1}, {7, 4}, {4, 3}, {5, 7}, {1, 8}}, {{{2, 2}, {2, 3}, {3, 3}, {3, 2}}}),
                     Polygon({{6, 5}, {8, 5}, {8, 8}, {6, 8}})});
  const double pop[]{15, 34, 12, 50, nan_value, 21, 36, 40, 80, 30, 37, 88};
  const double hazard[]{4, 2, 3, 1, 2, nan_value, 9, 7, 2, 1, 2, 6};
  const std::uint8_t m[]{1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1};
  const std::uint8_t h[]{1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1};
  struct Entry {
    std::size_t i, j;
    double a;
  };
  const Entry expected[]{
      {0, 6, 1.973974354213325},   {0, 7, 0.03569711538461542},  {0, 9, 1.14032853040206},
      {1, 6, 0.01516544117647053}, {1, 7, 2.759410350678734},    {1, 8, 0.01586538461538456},
      {1, 9, 0.08399321266968313}, {1, 10, 1.158898944193062},   {2, 7, 0.06066176470588214},
      {2, 8, 1.221817868741789},   {2, 10, 0.03134092346616049}, {2, 11, 0.04891336574952555},
      {3, 8, 0.1364889705882355},  {3, 11, 0.05786199095022626}, {4, 3, 2.083031674208144},
      {4, 4, 0.3434389140271492},  {4, 6, 1.590919374742904},    {4, 7, 0.1007918552036199},
      {5, 4, 2.110531309297913},   {5, 7, 1.16843891402715},     {5, 8, 0.03100961538461533},
      {6, 5, 0.3209134615384615},  {6, 8, 0.1534119106699753},   {8, 0, 1.538737273755656},
      {8, 1, 0.5715568438914027},  {8, 3, 0.8843396493212671},   {8, 4, 0.1303662330316742},
      {9, 1, 2.293947963800905},   {9, 2, 0.7391402714932123},   {9, 4, 0.7478510436432639},
      {9, 5, 0.08816742081447965}, {10, 2, 2.751244343891404},   {10, 5, 0.4852941176470589},
  };
  const double counts[]{29.842177430412722, 27.767996709173183, 30.053393665158374, 17.15082956259427,
                        18.7117545326274,   7.794858083093378,  7.303088560775727,  28.998925339366522,
                        6.836294966892691,  4.83895689376973,   9.643310347674678,  .843650893698332};
  const Plan plan(source, target, zone);
  bool cells = std::size(expected) == plan.entries().size();
  double max_area = 0, max_count = 0;
  for (std::size_t k = 0; k < std::size(expected) && cells; ++k) {
    const auto& actual = plan.entries()[k];
    const auto& e = expected[k];
    cells = cells && actual.source == e.i && actual.target == e.j;
    max_area = std::max(max_area, std::abs(actual.area.to_double() - e.a));
  }
  s.require("GEOS sparse matrix support", cells);
  s.check("GEOS 33 area coefficients max error", max_area, 2e-14);
  const auto estimates = plan.counts({pop, m});
  for (std::size_t i = 0; i < std::size(counts); ++i)
    max_count = std::max(max_count, std::abs(estimates.cells[i].count.to_double() - counts[i]));
  s.check("GEOS 12 mapped counts max error", max_count, 2e-13);
  const auto a = plan.exposure({pop, m}, {hazard, h}, 3);
  s.require("GEOS requested area", a.requested_area == 38);
  s.check("GEOS unknown population area", a.unknown_population_area.to_double() - 10.198958333333334, 1e-13);
  s.check("GEOS known population", a.known_population.to_double() - 246.62859362859362, 1e-12);
  s.check("GEOS assessed population", a.assessed_population.to_double() - 181.99037890214362, 1e-12);
  s.check("GEOS exposed population", a.exposed_population.to_double() - 97.04123588941168, 1e-12);
  s.check("GEOS weighted hazard", a.population_weighted_mean.value() - 3.468422747833117, 1e-14);
  const int opening[]{0, 0, 1, 1, -1, 1, 0, 0, 1, 1, 0, 0};
  const int closing[]{0, 1, 1, 1, 0, -1, 1, 0, 0, 0, 1, 0};
  const double matrix[][4]{{2.13349358974359, 0, 1.5699571064609015, 2.377325818947024},
                           {0, 0, 0.4442307692307693, 3.6739510489510483},
                           {1.6266826923076922, 0.8062075791855202, 4.188706504420451, 5.899283083474261},
                           {3.4189903846153844, 0.08816742081447965, 7.252678349875931, 4.520325651972947}};
  auto table = plan.transitions(opening, closing);
  Exact sum;
  double max_error = 0;
  for (int i = 0; i < 4; ++i)
    for (int j = 0; j < 4; ++j) {
      const auto v = table.area[{i - 2, j - 2}];
      max_error = std::max(max_error, std::abs(v.to_double() - matrix[i][j]));
      sum += v;
    }
  s.require("joint transition table sums to district area", sum == 38);
  s.check("GEOS dissolved class areas max error", max_error, 2e-14);
}

void invalid(Suite& s) {
  s.require("nonfinite coordinate", rejects([] { Point p{inf, 1}; }));
  s.require("empty ring", rejects([] { Polygon p({}); }));
  s.require("empty region", rejects([] { Region p({}); }));
  s.require("duplicate vertex", rejects([] { Polygon p({{0, 0}, {1, 0}, {1, 0}, {0, 1}}); }));
  s.require("flat ring", rejects([] { Polygon p({{0, 0}, {1, 0}, {2, 0}}); }));
  s.require("adjacent reversing edges", rejects([] { Polygon p({{0, 0}, {4, 0}, {3, 0}, {3, 2}, {0, 2}}); }));
  s.require("bow tie", rejects([] { Polygon p({{0, 0}, {3, 3}, {0, 2}, {2, 0}}); }));
  s.require("touching nonadjacent edge", rejects([] { Polygon p({{0, 0}, {4, 0}, {4, 2}, {2, 0}, {0, 2}}); }));
  const Ring hull{{0, 0}, {9, 0}, {9, 9}, {0, 9}}, h{{1, 1}, {5, 1}, {5, 5}, {1, 5}};
  s.require("hole outside", rejects([&] { Polygon p(hull, {{{-1, 2}, {-2, 2}, {-2, 0}}}); }));
  s.require("hole crosses shell", rejects([&] { Polygon p(hull, {{{1, 2}, {12, 2}, {1, 1}}}); }));
  s.require("hole touches shell", rejects([&] { Polygon p(hull, {{{1, 2}, {0, 2}, {1, 1}}}); }));
  s.require("holes overlap", rejects([&] { Polygon p(hull, {h, {{4, 1}, {6, 2}, {1, 4}}}); }));
  s.require("nested holes", rejects([&] { Polygon p(hull, {h, {{2, 2}, {2, 3}, {3, 2}}}); }));
  s.require("overlapping parts", rejects([&] { Region r({Polygon(hull), Polygon(h)}); }));
  s.require("zero grid dimension", rejects([] { Grid g(1, 0, {0, 0}, {0, 1}, {1, 0}); }));
  s.require("grid size overflow",
            rejects([] { Grid g(std::numeric_limits<std::size_t>::max(), 2, {0, 0}, {0, 1}, {1, 0}); }));
  s.require("singular geometry", rejects([] { Grid g(1, 1, {0, 0}, {1, 2}, {2, 4}); }));
  const Grid a(1, 1, {0, 0}, {0, 1}, {1, 0}, "A"), b(1, 1, {0, 0}, {0, 1}, {1, 0});
  s.require("different frames", rejects([&] { Plan p(a, b); }));
  s.require("missing region frame", rejects([&] { a.coverage(Region({Polygon(hull)})); }));
  s.require("different region frames",
            rejects([&] { intersection_area(Region({Polygon(h)}), Region({Polygon(h)}, "A")); }));
  const Plan plan(b, b);
  s.require("cell index", outside([&] { b.cell(1); }));
  s.require("source index", outside([&] { plan.source_support(1); }));
  s.require("target index", outside([&] { plan.target_support(1); }));
  const double bad[]{nan_value}, negative[]{-1}, valid[]{1}, extra[]{1, 2};
  const std::uint8_t flag[]{2}, long_mask[]{0, 0};
  s.require("unmasked NaN", rejects([&] { plan.intensive({bad}); }));
  s.require("nonbinary mask", rejects([&] { plan.intensive({valid, flag}); }));
  s.require("wrong mask length", rejects([&] { plan.intensive({valid, long_mask}); }));
  s.require("wrong source length", rejects([&] { plan.counts({extra}); }));
  s.require("negative population", rejects([&] { plan.counts({negative}); }));
  s.require("invalid suitability", rejects([&] { plan.counts({valid}, negative); }));
  s.require("nonfinite suitability", rejects([&] { plan.counts({valid}, bad); }));
  s.require("wrong suitability length", rejects([&] { plan.counts({valid}, extra); }));
  s.require("wrong hazard length", rejects([&] { plan.exposure({valid}, {extra}, 1); }));
  s.require("invalid threshold", rejects([&] { plan.exposure({valid}, {valid}, inf); }));
}
} // namespace

int main() {
  Suite s;
  geometry(s);
  grids(s);
  mapping(s);
  exposure(s);
  transitions(s);
  properties(s);
  reference(s);
  invalid(s);
  return s.done();
}
