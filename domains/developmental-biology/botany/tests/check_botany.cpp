#include <developmental_biology/botany/architecture.hpp>
#include <developmental_biology/botany/packing.hpp>
#include <developmental_biology/botany/primordia.hpp>
#include <calx/verification/check.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace developmental_biology::botany;
using namespace physis::geometry::operators;
using calx::verification::Suite;
using physis::geometry::norm;
constexpr double pi = std::numbers::pi;

template<class F> bool rejected(F f) {
  try { f(); }
  catch (const std::logic_error&) { return true; }
  return false;
}

void substitutions(Suite& s) {
  const LSystem fib("A", {{'A', "AB"}, {'B', "A"}, {'X', "XXXX"}});
  s.require("basis excludes unreachable growth", fib.alphabet() == "AB" && fib.incidence().rows == 2);
  s.require("simultaneous substitution", fib.word(0) == "A" && fib.word(4) == "ABAABABA");
  const auto counts = fib.census(100);
  s.require("Fibonacci population beyond unsigned 64 bits",
            counts.count('A') == Integer("573147844013817084101") &&
            counts.count('B') == Integer("354224848179261915075") &&
            counts.count('Q') == 0 && counts.total == Integer("927372692193078999176"));
  s.require("exact tail with an offset beyond 64 bits",
            fib.slice(100, counts.total - 40, 50) == "AABABAABAABABAABAABABAABABAABAABABAABABA");
  s.require("empty and past-end visits", fib.slice(100, counts.total, 1).empty() &&
                                            fib.slice(100, 17, 0).empty());
  s.require("deep traversal skips unrequested output", fib.slice(50'000, 0, 8) == "ABAABABA");
  const auto f = fib.growth_series();
  s.require("Fibonacci series (1+z)/(1-z-z^2)", f.numerator == std::vector<Integer>{1, 1} &&
            f.denominator == std::vector<Integer>{1, -1, -1});
  s.require("individual symbol series", fib.growth_series('B').numerator == std::vector<Integer>{0, 1});

  const LSystem erasable("AAB", {{'A', "AB"}, {'B', "AC"}, {'C', "ABD"}, {'D', ""}});
  // SymPy integer matrix power and 1^T adj(I - z M) (2,1,0,0)^T.
  const auto e = erasable.census(150);
  const auto g = erasable.growth_series();
  s.require("independent four-symbol incidence power with erasure",
            e.count('A') == Integer("2140871539058939821587428954174242704574119936") &&
            e.count('B') == Integer("1427247692705959881058285969449495136382746624") &&
            e.count('C') == Integer("713623846352979940529142984724747568191373312") &&
            e.count('D') == Integer("356811923176489970264571492362373784095686656"));
  s.require("transient polynomial terms remain in rational series",
            g.numerator == std::vector<Integer>{3, 3, 1, 1} &&
            g.denominator == std::vector<Integer>{1, -1, -2, 0, 0});
  std::string word = "AAB";
  bool consistent = true;
  for (int n = 0; n <= 10; ++n) {
    consistent &= erasable.word(n) == word && erasable.census(n).total == word.size();
    for (std::size_t start = 0; start <= word.size(); start += 23)
      consistent &= erasable.slice(n, start, 19) == word.substr(start, 19);
    std::string next;
    for (char c : word) next += c == 'A' ? "AB" : c == 'B' ? "AC" : c == 'C' ? "ABD" : "";
    word = std::move(next);
  }
  s.require("stream, slice and census against literal parallel generations", consistent);
  const LSystem erased("X", {{'X', "YY"}, {'Y', ""}});
  s.require("extinct production vanishes", erased.word(2, 0).empty() && erased.census(1000).total == 0);
  const LSystem cycle("A", {{'A', "B"}, {'B', "A"}});
  s.require("periodic population at the largest generation",
            cycle.census(std::numeric_limits<std::uint64_t>::max()).count('B') == 1);

  s.require("duplicate rule rejected", rejected([] { LSystem("X", {{'X', "AB"}, {'X', "X"}}); }));
  s.require("reserved predecessor", rejected([] { LSystem("[A]", {{'[', ""}}); }));
  s.require("prefix imbalance", rejected([] { LSystem("A", {{'A', "A]["}}); }));
  s.require("unclosed axiom", rejected([] { LSystem("X["); }));
  s.require("byte alphabet restricted", rejected([] { LSystem(std::string(1, '\xff')); }));
  s.require("negative offset", rejected([&] { fib.slice(5, -1, 3); }));
  s.require("word budget", rejected([&] { fib.word(4, 7); }) && fib.word(4, 8).size() == 8);
  s.require("census bit budget", rejected([&] { fib.census(100, 64); }));
  s.require("traversal allocation bounded",
            rejected([&] { fib.slice(std::numeric_limits<std::size_t>::max(), 0, 1); }));
}

void branching(Suite& s) {
  Turtle t;
  t.step_factor = .5;
  t.radius_factor = .5;
  t.radius = .125;
  t.yaw = pi / 2;
  const auto example = develop(LSystem("F[+>!FL][\\+FL][&F]F"), 0, t);
  const auto& a = example.nodes;
  s.require("branches restore attachment, scale and depth", a.size() == 6 && a[2].parent == 1 &&
            a[3].parent == 1 && a[4].parent == 1 && a[5].parent == 1 &&
            a[2].bracket_depth == 1 && a[2].radius == .0625 && a[5].radius == .125 &&
            a[5].bracket_depth == 0 && example.organs.size() == 2 && example.organs[0].node == 2);
  s.check("branch yaw", norm(a[2].position - Vec3{1., .5, 0.}), 3e-16);
  s.check("local roll followed by yaw", norm(a[3].position - Vec3{1., 0., 1.}), 5e-16);
  s.check("pitch sign", norm(a[4].position - Vec3{1. + std::sqrt(.75), 0., -.5}), 5e-16);
  s.check("turtle direction restored", norm(a[5].position - Vec3{2., 0., 0.}), 0.);
  t.yaw = .31;
  t.pitch = .19;
  t.roll = .95;
  const auto rotations = develop(LSystem("+&\\L-^/F"), 0, t);
  s.check("SciPy intrinsic ZYX rotation of organ left axis",
          norm(rotations.organs[0].frame.apply({0, 1, 0}) -
               Vec3{-.031149249628417475, .6008196706902473, .7987774706132172}), 8e-16);
  s.check("SciPy composition of six turtle turns",
          norm(rotations.nodes[1].position -
               Vec3{.9505438297623653, -.03980044127978785, -.3080297916998128}), 8e-16);

  // One new internode and two buds per expanded bud. Orders count drawn
  // tips, independently of residual X symbols and the attached L markers.
  const LSystem tree("X", {{'X', "FL[+>!X][->!X]"}});
  const auto plant = develop(tree, 9, t);
  const auto stats = statistics(plant);
  s.require("binary architecture counts", plant.nodes.size() == 512 && plant.organs.size() == 511 &&
            stats.tips == 256 && stats.junctions == 255 && stats.order == 9 &&
            tree.census(9).count('X') == 512);
  s.check("constant length added at each level", stats.total_length - 9, 2e-14);
  s.check("geometric series of cylinder volumes",
          stats.cylinder_volume - pi / 64 * (1 - std::pow(.25, 9)) / .75, 4e-16);
  s.check("path length to a tip", stats.longest_path - (2. - 1. / 256), 2e-15);
  const auto pipes = pipe_radii(plant, .05);
  std::vector<double> balance(pipes.size());
  double error = 0;
  for (std::size_t i = 1; i < pipes.size(); ++i) balance[plant.nodes[i].parent] += pipes[i] * pipes[i];
  for (std::size_t i = 0; i < pipes.size(); ++i)
    if (stats.children[i]) error = std::max(error, std::abs(pipes[i] * pipes[i] - balance[i]));
  s.check("pipe area balance at every parent", error, 3e-16);
  s.check("general pipe exponent", pipe_radii(plant, .05, 4)[0] - .2, 2e-16);
  const auto unequal = statistics(develop(LSystem("F[F[F][F]][F][F]"), 0));
  s.require("single highest order survives a multifurcation",
            unequal.order == 2 && unequal.tips == 4 && unequal.junctions == 2);
  s.require("trunkless bud", statistics(develop(tree, 0)).tips == 0);
  auto bad = example;
  bad.nodes[1].parent = 4;
  s.require("noncausal branch structure", rejected([&] { statistics(bad); }));
  s.require("pipe exponent", rejected([&] { pipe_radii(plant, .05, 0); }));
  t.max_stack = 4;
  s.require("explicit stack budget", rejected([&] { develop(tree, 9, t); }));
  t.origin = {1e100, 0, 0};
  s.require("lost step at large offset", rejected([&] { develop(tree, 1, t); }));
  t.radius_factor = std::numeric_limits<double>::infinity();
  s.require("invalid scale at generation zero", rejected([&] { develop(tree, 0, t); }));
}

void surfaces(Suite& s) {
  const auto disk = Receptacle::disk(3.);
  const auto shallow = Receptacle::paraboloid(3., 1e-12);
  s.check("disk area", disk.area() - 9 * pi, 8e-15);
  s.check("annular midpoint", norm(disk.sample(.25, .7).position) - 1.5, 4e-16);
  s.check("flat paraboloid limit", shallow.sample(.25, 0).position[0] - 1.5, 4e-16);
  const auto bowl = Receptacle::paraboloid(3., 1.75);
  s.check("SciPy quadrature of paraboloid area", bowl.area() - 36.39511231479695, 2e-14);
  // Invert an independent adaptive surface-area quadrature with a scalar root solve.
  const std::array<Vec3, 3> reference{{{.001, .10760973776104457, 1.7477483613992497},
                                      {.5, 2.226172869772212, .7863633465897523},
                                      {.9875, 2.9842277217613735, .018352620352679316}}};
  double inverse_error = 0., normal_error = 0.;
  for (const auto& [t, rho, z] : reference) {
    const auto p = bowl.sample(t, .57);
    inverse_error = std::max(inverse_error, norm(p.position - Vec3{rho * std::cos(.57), rho * std::sin(.57), z}));
    const Vec3 tangent{std::cos(.57), std::sin(.57), -3.5 * rho / 9};
    normal_error = std::max({normal_error, std::abs(norm(p.normal) - 1),
                             std::abs(physis::geometry::dot(p.normal, tangent))});
  }
  s.check("independent area quantiles", inverse_error, 6e-15);
  s.check("unit meridian normals", normal_error, 3e-15);
  const auto globe = Receptacle::cap(2., pi);
  s.check("full spherical area", globe.area() - 16 * pi, 1e-14);
  s.check("south pole", norm(globe.sample(1., .73).position - Vec3{0, 0, -2}), 0.);
  s.check("vanishing cap area avoids cosine cancellation",
          Receptacle::cap(1., 1e-12).area() / 1e-24 - pi, 2e-15);
  const auto sites = globe.spiral(127);
  double sphere_error = 0.;
  for (std::size_t i = 0; i < sites.size(); ++i) {
    const auto& p = sites[i];
    sphere_error = std::max({sphere_error, std::abs(norm(p.position) - 2.),
                             std::abs(p.position[2] - 2 * (1 - (2. * i + 1.) / sites.size())),
                             norm(p.position - 2. * p.normal)});
  }
  s.check("equal-area sphere bands and normals", sphere_error, 1e-15);
  s.require("invalid opening", rejected([] { Receptacle::cap(1., 4.); }));
  s.require("no negative height", rejected([] { Receptacle::paraboloid(1., -.1); }));
  s.require("nonpositive disk radius", rejected([] { Receptacle::disk(0.); }));
  s.require("invalid fraction", rejected([&] { bowl.sample(-.1, 0.); }));
  s.require("finite divergence", rejected([&] { globe.spiral(1, std::numeric_limits<double>::infinity()); }));
}

void divergence(Suite& s) {
  const auto sphere = Receptacle::cap(3., pi);
  auto xyz = positions(sphere.spiral(377, -golden_angle, 1.4));
  const auto rot = Rotation::about(Vec3{2., -1., 3.}, -.93);
  const Vec3 origin{3., -.5, -1.};
  for (auto& x : xyz) x = origin + rot.apply(x);
  const auto axis = rot.apply({0., 0., 1.});
  const auto fit = fit_divergence(xyz, axis, origin);
  s.check("divergence on a displaced, rotated sphere", fit.divergence + golden_angle, 1e-15);
  s.check("exact spiral regression residual", fit.rms_residual, 4e-14);
  s.check("reversing axis reverses chirality", fit_divergence(xyz, -axis, origin).divergence - golden_angle, 1e-15);

  // A noisy angular progression crosses the +pi/-pi branch cut.
  xyz.clear();
  for (int i = 0; i <= 20; ++i) {
    const auto angle = i * 3.12 + .12 * std::sin(.87 * i) - .08 * std::cos(.93 * i);
    xyz.push_back({(i + 1) * std::cos(angle), (i + 1) * std::sin(angle), .5 * i});
  }
  const auto noisy = fit_divergence(xyz);
  s.check("NumPy detrended unwrap and polyfit", noisy.divergence - 3.1174048618947703, 3e-15);
  s.check("NumPy circular mean", noisy.circular_mean - 3.114154964125851, 4e-15);
  s.check("mean resultant length", noisy.concentration - .9941236078347689, 3e-15);
  s.check("NumPy angular residual", noisy.rms_residual - .12405847567416238, 4e-15);
  const std::array<Vec3, 3> irregular{{{1, 0, 0}, {1, 0, 0}, {-1, 0, 0}}};
  s.require("incoherent consecutive increments", rejected([&] { fit_divergence(irregular); }));
  xyz[2] = {0, 0, 1};
  s.require("axis site has no phase", rejected([&] { fit_divergence(xyz); }));
}

void packing(Suite& s) {
  const auto disk = Receptacle::disk(1.);
  const auto cap = Receptacle::cap(2.75, 1.15);
  const auto flat = spacing(positions(disk.spiral(610)));
  s.check("SciPy k-d tree planar minimum", flat.minimum - .06259709947010099, 3e-14);
  s.check("SciPy k-d tree planar mean", flat.mean - .06841505847656192, 3e-14);
  s.check("nearest-neighbor spread", flat.standard_deviation - .0008630686079052669, 3e-14);
  s.require("empirical planar index gaps", flat.lag_histogram ==
            std::map<std::size_t, std::size_t>{{3, 3}, {5, 4}, {8, 12}, {13, 29}, {21, 77}, {34, 204}, {55, 281}});
  const auto arc = spacing(positions(cap.spiral(610)), Sphere{2.75});
  s.check("SciPy k-d tree and chord-to-arc conversion", arc.mean - .20624524926174165, 5e-14);
  s.check("spherical minimum", arc.minimum - .18726451340093062, 5e-14);
  s.require("cap geometry changes the most common lag",
            arc.lag_histogram.at(34) == 279 && arc.lag_histogram.at(55) == 197);
  const std::array<Vec3, 2> opposite{{{3, 0, 0}, {-1, 0, 0}}};
  s.check("translated antipodes", spacing(opposite, Sphere{2., {1., 0., 0.}}).mean - 2 * pi, 1e-15);
  s.require("reject wrong sphere", rejected([&] { spacing(opposite, Sphere{2.}); }));
  const std::array<Vec3, 3> colliding{{{1, 0, 0}, {1, 0, 0}, {0, 0, 0}}};
  s.require("collisions and ties", spacing(colliding).minimum == 0. && spacing(colliding).nearest[2] == 0);
  const auto pair = optimize_divergence(disk, 2, 1e-10);
  s.check("two sites attain opposite meridians", pair.minimum_separation - .5 * (1 + std::sqrt(3.)), 2e-10);
  const auto optimum = optimize_divergence(cap, 37, 1e-10);
  // Independent grid over [0, pi], followed by Brent refinement at the
  // highest grid maxima of the SciPy pdist minimum.
  s.check("cap optimum versus direct distance search", optimum.minimum_separation - .7643403872580087, 2e-10);
  s.check("cap optimum angle", optimum.divergence - 2.4044591141714733, 2e-10);
  s.require("better than golden at this finite count",
            optimum.minimum_separation > spacing(positions(cap.spiral(37))).minimum &&
            optimum.upper_estimate - optimum.minimum_separation <= 1e-10);
  const auto bowl = Receptacle::paraboloid(3., 1.75);
  const auto other = optimize_divergence(bowl, 24, 1e-10);
  s.check("paraboloid optimal gap", other.minimum_separation - 1.089547914028697, 3e-10);
  s.check("paraboloid optimal angle", other.divergence - 2.411245435397031, 3e-10);
  s.require("optimizer count bounds", rejected([&] { optimize_divergence(disk, 1); }) &&
                                        rejected([&] { optimize_divergence(disk, 1025); }));
  s.require("optimizer tolerance bound", rejected([&] { optimize_divergence(disk, 3, 1e-30); }));
}

void rim_bridge(Suite& s) {
  const auto rim = fibonacci_rim(6);
  std::vector<std::size_t> labels;
  std::string gaps;
  for (const auto p : rim) {
    labels.push_back(p.label);
    gaps += p.long_gap ? 'L' : 'S';
  }
  s.require("sixth circular insertion stage",
            labels == std::vector<std::size_t>{1, 4, 7, 2, 5, 8, 3, 6} && gaps == "LLSLLSLS");
  s.require("exact finite-stage ratio", rim_counts(6).turns(2, 1).str() == "5/13");
  double embedding_error = 0., closure_error = 0., golden_error = 0.;
  bool theorem = true;
  for (std::size_t stage = 4; stage <= 18; ++stage) {
    const auto points = fibonacci_rim(stage);
    const auto n = points.size();
    const auto counts = rim_counts(stage);
    theorem &= counts.perimeter_long + counts.perimeter_short == n;
    // Count letters between successive labels along the positive rim,
    // independently of their arc lengths and including the wrap-around.
    std::vector<std::size_t> index(n), prefix(2 * n + 1);
    for (std::size_t i = 0; i < 2 * n; ++i) {
      const auto& point = points[i % n];
      index.at(point.label - 1) = i % n;
      prefix[i + 1] = prefix[i] + std::size_t(point.long_gap);
    }
    const auto angles = rim_angles(stage, 1.5);
    const auto phi = rim_angles(stage);
    const auto delta = counts.turns(3, 2).to_double() * 2 * pi;
    for (std::size_t i = 0; i < n; ++i) {
      const auto j = (i + 1) % n;
      const auto a = index[i], b = index[j] + (index[j] < a ? n : 0);
      const auto longs = prefix[b] - prefix[a];
      const int correction = j ? 0 : (stage % 2 == 0 ? -1 : 1);
      theorem &= longs == counts.step_long + correction && (b - a) - longs == counts.step_short - correction;
      const auto residual = std::remainder(angles[j] - angles[i] - delta, 2 * pi);
      if (j) {
        embedding_error = std::max(embedding_error, std::abs(residual));
        golden_error = std::max(golden_error, std::abs(std::remainder(phi[j] - phi[i] - golden_angle, 2 * pi)));
      } else {
        const auto perimeter = (counts.perimeter_long * 3 + counts.perimeter_short * 2).to_double();
        closure_error = std::max(closure_error, std::abs(residual - correction * 2 * pi / perimeter));
      }
    }
  }
  s.require("Fibonacci subword theorem including alternating closing pair", theorem);
  s.check("circular growth versus exact incidence prediction", embedding_error, 3e-15);
  s.check("parity correction at closure", closure_error, 3e-15);
  s.check("golden length ratio gives the golden angle at finite stages", golden_error, 4e-15);
  const auto large = rim_counts(2048);
  s.require("perimeter beyond floating-point range", large.perimeter_long.bit_length() > 1024);
  s.check("convergence at ordinary rational length ratio",
          large.turns(7, 5).to_double() * 2 * pi - golden_angle, 2e-15);
  s.require("invalid ratio", rejected([&] { large.turns(1, 2); }));
  s.require("bounded explicit rim", rejected([] { fibonacci_rim(1000, 100); }));
  s.require("no early-stage divergence", rejected([] { rim_counts(3); }));
}
} // namespace

int main() {
  Suite s;
  substitutions(s);
  branching(s);
  surfaces(s);
  divergence(s);
  packing(s);
  rim_bridge(s);
  return s.done();
}
