// study semantics: what a derivation says of a molecule's properties (README.md, §5).
//
//   study semantics --words <qm9.words> --table <qm9.tsv> [--foreign <words:part> --foreign-limit n] [--export <prefix>]
//
// 1. Additive readings. A property is read as a sum over the parts of a molecule, at rungs that know more and more of how it was
//    put together, each rung holding the ones before it:
//      formula       its atoms by element, hydrogens among them (the "dressed atom" of the literature);
//      bonds         its atoms by label and its bonds by the labels of their ends and their order: what it is made of, however read;
//      productions   the events of its word: at each face, the letter glued or the closing (the context-free grammar's rules);
//      parent        the same events, told the letter that opened the face;
//      span          and the distance between the ends of the face's edges.
//    Each is a ridge regression on counts (the weight of a part its contribution), fitted on the training part, its penalty chosen
//    on a tenth of that part, judged on the held-out part.
// 2. The same parts, put together otherwise. Molecules are grouped by what they are made of (the counts of the rung `bonds`).
//    Within a group no function of the parts can tell two molecules apart; the mean of a group's training members is the best such
//    function there. The share of a property's variance that lies within groups is what the parts leave open, and the error of the
//    rungs above on the held-out members of groups, beside the group mean's, is what the way of putting together tells.
// 3. Surprise and strain. A grammar learned from another corpus prices every molecule here in bits; the price per atom is set
//    beside what the molecule's atomisation energy lacks of the sum of its bonds.
//
// The regressions are solved by conjugate gradients on the normal equations with a diagonal preconditioner, written here for
// rows of counts (calx's conjugate gradients take an explicit matrix, which XᵀX is not worth forming).

#include "common.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>
#include <unordered_map>

using namespace study;
namespace ms = molecular_science;
namespace st = syntaxis::stacked;

namespace {

struct Sparse {
  std::vector<std::size_t> start{0};
  std::vector<std::uint32_t> column;
  std::vector<float> value;
  std::size_t columns = 0;
  std::size_t rows() const { return start.size() - 1; }
};

// The weights of a ridge regression of y on the rows of X listed, by conjugate gradients preconditioned by the diagonal, stopped when the residual has
// fallen by six orders of magnitude or after `most` steps; `steps` is given the number taken.
std::vector<double> ridge(const Sparse& X, const std::vector<std::size_t>& rows, const std::vector<double>& y, double lambda, int* steps = nullptr,
                          int most = 2000) {
  const std::size_t d = X.columns;
  std::vector<double> diagonal(d, lambda), b(d, 0), w(d, 0), r, z(d), p, q(d), fitted(rows.size());
  for (std::size_t i = 0; i < rows.size(); i++)
    for (std::size_t k = X.start[rows[i]]; k < X.start[rows[i] + 1]; k++) {
      diagonal[X.column[k]] += static_cast<double>(X.value[k]) * X.value[k];
      b[X.column[k]] += X.value[k] * y[i];
    }
  const auto apply = [&](const std::vector<double>& v, std::vector<double>& out) {
    for (std::size_t j = 0; j < d; j++) out[j] = lambda * v[j];
    for (std::size_t i = 0; i < rows.size(); i++) {
      double s = 0;
      for (std::size_t k = X.start[rows[i]]; k < X.start[rows[i] + 1]; k++) s += X.value[k] * v[X.column[k]];
      for (std::size_t k = X.start[rows[i]]; k < X.start[rows[i] + 1]; k++) out[X.column[k]] += X.value[k] * s;
    }
  };
  r = b;
  double rz = 0, b2 = 0;
  for (std::size_t j = 0; j < d; j++) z[j] = r[j] / diagonal[j], rz += r[j] * z[j], b2 += b[j] * b[j];
  p = z;
  int iteration = 0;
  for (; iteration < most && rz > 0; iteration++) {
    apply(p, q);
    double pq = 0;
    for (std::size_t j = 0; j < d; j++) pq += p[j] * q[j];
    const double a = rz / pq;
    double r2 = 0, next = 0;
    for (std::size_t j = 0; j < d; j++) w[j] += a * p[j], r[j] -= a * q[j], r2 += r[j] * r[j];
    if (r2 <= 1e-12 * b2) break;
    for (std::size_t j = 0; j < d; j++) z[j] = r[j] / diagonal[j], next += r[j] * z[j];
    const double beta = next / rz;
    rz = next;
    for (std::size_t j = 0; j < d; j++) p[j] = z[j] + beta * p[j];
  }
  if (steps) *steps = iteration;
  return w;
}
double predicted(const Sparse& X, std::size_t row, const std::vector<double>& w) {
  double s = 0;
  for (std::size_t k = X.start[row]; k < X.start[row + 1]; k++) s += X.value[k] * w[X.column[k]];
  return s;
}

std::vector<double> ranks(const std::vector<double>& x) {
  std::vector<std::size_t> order(x.size());
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return x[a] < x[b]; });
  std::vector<double> r(x.size());
  for (std::size_t i = 0; i < order.size();) {
    std::size_t j = i;
    while (j < order.size() && x[order[j]] == x[order[i]]) j++;
    for (std::size_t k = i; k < j; k++) r[order[k]] = 0.5 * static_cast<double>(i + j - 1);
    i = j;
  }
  return r;
}
double correlation(const std::vector<double>& x, const std::vector<double>& y) {
  double mx = 0, my = 0, sxy = 0, sxx = 0, syy = 0;
  for (std::size_t i = 0; i < x.size(); i++) mx += x[i], my += y[i];
  mx /= static_cast<double>(x.size()), my /= static_cast<double>(x.size());
  for (std::size_t i = 0; i < x.size(); i++) sxy += (x[i] - mx) * (y[i] - my), sxx += (x[i] - mx) * (x[i] - mx), syy += (y[i] - my) * (y[i] - my);
  return sxy / std::sqrt(sxx * syy);
}

struct Property {
  std::string name, unit, column;
  double scale;
};

}  // namespace

int semantics(int argc, char** argv) {
  std::map<std::string, std::string> o;
  for (int a = 2; a + 1 < argc; a += 2) o[argv[a]] = argv[a + 1];
  const std::vector<Property> properties = {{"atomisation energy at 0 K", "kJ/mol", "atomisation_kj_mol", 1.0},
                                            {"zero-point energy", "kJ/mol", "zpve_hartree", 2625.4996394799},
                                            {"heat capacity", "J/(mol K)", "cv_cal_mol_k", 4.184},
                                            {"polarisability", "bohr^3", "alpha_bohr3", 1.0},
                                            {"dipole moment", "D", "mu_debye", 1.0},
                                            {"HOMO", "eV", "homo_hartree", 27.211386245988},
                                            {"LUMO", "eV", "lumo_hartree", 27.211386245988},
                                            {"gap", "eV", "gap_hartree", 27.211386245988}};
  const std::vector<std::string> rung = {"formula", "bonds", "productions", "parent", "span"};
  const std::vector<unsigned> knows = {0, st::parent, st::parent | st::span};

  // The table of properties, by index; only molecules that passed the collection's consistency check.
  std::unordered_map<std::string, std::vector<double>> table;
  std::unordered_map<std::string, std::string> formula_of;
  {
    std::ifstream in(o["--table"]);
    std::string line;
    std::getline(in, line);
    const auto header = split(line);
    std::vector<std::size_t> at;
    std::size_t characterised = 0, formula = 0;
    for (const auto& p : properties)
      for (std::size_t i = 0; i < header.size(); i++)
        if (header[i] == p.column) at.push_back(i);
    for (std::size_t i = 0; i < header.size(); i++) {
      if (header[i] == "characterised") characterised = i;
      if (header[i] == "formula") formula = i;
    }
    while (std::getline(in, line)) {
      const auto c = split(line);
      if (c[characterised] != "1") continue;
      std::vector<double> v;
      for (std::size_t k = 0; k < at.size(); k++) v.push_back(std::stod(c[at[k]]) * properties[k].scale);
      table[c[0]] = v, formula_of[c[0]] = c[formula];
    }
  }

  // Every molecule's counts, block by block.
  const auto features = ms::syntax::features();
  struct Counted {
    std::vector<std::vector<std::string>> block;  // the parts, rung by rung (each rung's own; a model takes its rung and those before)
    std::string formula;
  };
  std::vector<std::unordered_map<std::string, std::uint32_t>> vocabulary(rung.size());
  std::vector<Sparse> X(rung.size());  // X[r]: the rungs up to r
  std::vector<std::string> id, formula;
  std::vector<char> held_out, validation;
  std::vector<std::uint64_t> made_of;  // the hash of the counts of the rung `bonds`
  std::vector<std::vector<std::uint64_t>> same(rung.size());  // for each rung, the hash of a molecule's counts up to that rung
  std::vector<std::vector<double>> y(properties.size());
  std::vector<double> atoms;
  std::vector<std::string> text;
  std::size_t formula_wrong = 0;
  stream<Counted>(
      source(o["--words"]), 0,
      [&](unsigned, const Entry& e) {
        Counted c;
        c.block.resize(rung.size());
        if (!table.count(e.id)) return c;
        const Word W = word(e.text);
        const auto m = ms::syntax::molecule(W);
        c.formula = ms::graphs::formula(m.molecule);
        c.block[0].push_back("1");
        for (const auto& a : m.molecule.atoms) {
          c.block[0].push_back(ms::graphs::symbols[static_cast<std::size_t>(a.element)]);
          for (int h = 0; h < a.hydrogens; h++) c.block[0].push_back("H");
        }
        const auto G = st::graph(W);
        for (const auto& v : G.vertex) c.block[1].push_back("a " + v);
        for (const auto& [u, v, l] : G.edges) c.block[1].push_back("b " + std::min(G.vertex[u], G.vertex[v]) + " " + l + " " + std::max(G.vertex[u], G.vertex[v]));
        for (const auto& ev : st::events(W, features))
          for (std::size_t k = 0; k < knows.size(); k++) c.block[2 + k].push_back(st::context_text(ev.context, knows[k]) + ">" + ev.outcome);
        return c;
      },
      [&](const Entry& e, Counted& c) {
        if (c.formula.empty()) return;
        formula_wrong += c.formula != formula_of[e.id];
        id.push_back(e.id), formula.push_back(c.formula), atoms.push_back(static_cast<double>(e.atoms)), text.push_back(e.text);
        held_out.push_back(e.part == "test"), validation.push_back(e.part != "test" && (e.key / 10) % 10 == 0);
        for (std::size_t p = 0; p < properties.size(); p++) y[p].push_back(table[e.id][p]);
        std::map<std::uint32_t, float> row;
        std::size_t offset = 0;
        for (std::size_t r = 0; r < rung.size(); r++) {
          std::map<std::uint32_t, float> own;
          for (const auto& part : c.block[r]) own[vocabulary[r].emplace(part, static_cast<std::uint32_t>(vocabulary[r].size())).first->second] += 1;
          if (r == 1) {
            std::string all;
            for (const auto& [k, v] : own) all += std::to_string(k) + ":" + std::to_string(static_cast<int>(v)) + ",";
            made_of.push_back(fnv(all));
          }
          // Columns of a rung are placed after a fixed room for the rungs before it, so that they keep their numbers as words come.
          for (const auto& [k, v] : own) row[static_cast<std::uint32_t>(offset + k)] = v;
          offset += std::size_t{1} << 22;
          for (const auto& [k, v] : row) X[r].column.push_back(k), X[r].value.push_back(v);
          {
            std::string all;
            for (const auto& [k, v] : row) all += std::to_string(k) + ":" + std::to_string(static_cast<int>(v)) + ",";
            same[r].push_back(fnv(all));
          }
          X[r].start.push_back(X[r].column.size());
        }
      });
  // Columns renumbered densely.
  for (std::size_t r = 0; r < rung.size(); r++) {
    std::unordered_map<std::uint32_t, std::uint32_t> dense;
    for (auto& c : X[r].column) c = dense.emplace(c, static_cast<std::uint32_t>(dense.size())).first->second;
    X[r].columns = dense.size();
  }
  const std::size_t n = id.size();
  std::vector<std::size_t> train, fit_part, validate, test;
  for (std::size_t i = 0; i < n; i++) {
    if (held_out[i]) test.push_back(i);
    else {
      train.push_back(i);
      (validation[i] ? validate : fit_part).push_back(i);
    }
  }
  std::cerr << n << " molecules, " << train.size() << " to learn from, " << test.size() << " held out; formulae that differ from the archive's: " << formula_wrong
            << "\n";

  // 1. The additive readings.
  const std::vector<double> penalties = {1e-2, 1, 100};
  struct Fit {
    double lambda = 0, mae = 0, rmse = 0, r2 = 0, mae_train = 0;
    int steps = 0;
    std::vector<double> prediction;  // of every molecule
  };
  std::vector<std::vector<Fit>> fit(properties.size(), std::vector<Fit>(rung.size()));
  std::vector<double> mean(properties.size()), sd(properties.size());
  for (std::size_t p = 0; p < properties.size(); p++) {
    double s = 0, s2 = 0;
    for (auto i : train) s += y[p][i], s2 += y[p][i] * y[p][i];
    mean[p] = s / static_cast<double>(train.size()), sd[p] = std::sqrt(s2 / static_cast<double>(train.size()) - mean[p] * mean[p]);
  }
  const bool only_classes = o.count("--only") && o["--only"] == "classes";
  if (only_classes) {
    std::cout << "{\"molecules\": " << n << ",\n \"classes\": ";
  }
  // Molecules with the very same counts at a rung: how many share theirs with another, and how far a property differs among them.
  const auto classes = [&]() {
    std::cout << "{";
    for (std::size_t r = 0; r < rung.size(); r++) {
      std::unordered_map<std::uint64_t, std::vector<std::size_t>> cls;
      for (std::size_t i = 0; i < n; i++) cls[same[r][i]].push_back(i);
      std::size_t several = 0, in_several = 0, largest = 0;
      for (const auto& [k, g] : cls) several += g.size() > 1, in_several += g.size() > 1 ? g.size() : 0, largest = std::max(largest, g.size());
      std::cout << (r ? ",\n  " : "\n  ") << quoted(rung[r]) << ": {\"classes\": " << cls.size() << ", \"of_several\": " << several
                << ", \"molecules_in_classes_of_several\": " << in_several << ", \"largest\": " << largest << ", \"properties\": {";
      for (std::size_t p = 0; p < properties.size(); p++) {
        double total = 0, within = 0, m = 0, largest_range = 0;
        std::size_t lowest = 0, highest = 0;  // the two molecules of the class that differs most
        for (std::size_t i = 0; i < n; i++) m += y[p][i];
        m /= static_cast<double>(n);
        for (std::size_t i = 0; i < n; i++) total += (y[p][i] - m) * (y[p][i] - m);
        std::vector<double> ranges;
        for (const auto& [k, g] : cls) {
          if (g.size() < 2) continue;
          double gm = 0, lo = 1e300, hi = -1e300;
          std::size_t at_lo = g[0], at_hi = g[0];
          for (auto i : g) {
            gm += y[p][i];
            if (y[p][i] < lo) lo = y[p][i], at_lo = i;
            if (y[p][i] > hi) hi = y[p][i], at_hi = i;
          }
          gm /= static_cast<double>(g.size());
          for (auto i : g) within += (y[p][i] - gm) * (y[p][i] - gm);
          ranges.push_back(hi - lo);
          if (hi - lo > largest_range) largest_range = hi - lo, lowest = at_lo, highest = at_hi;
        }
        std::sort(ranges.begin(), ranges.end());
        std::cout << (p ? ", " : "") << quoted(properties[p].name) << ": {\"share_of_variance_within\": " << num(within / total) << ", \"sd_within\": "
                  << num(in_several ? std::sqrt(within / static_cast<double>(in_several)) : 0) << ", \"median_range\": "
                  << num(ranges.empty() ? 0 : ranges[ranges.size() / 2]) << ", \"largest_range\": " << num(largest_range);
        if (!ranges.empty()) {
          const auto spelt = [&](std::size_t i) { return ms::graphs::smiles(ms::syntax::molecule(word(text[i])).molecule); };
          std::cout << ", \"lowest\": {\"id\": " << quoted(id[lowest]) << ", \"smiles\": " << quoted(spelt(lowest)) << ", \"value\": " << num(y[p][lowest])
                    << "}, \"highest\": {\"id\": " << quoted(id[highest]) << ", \"smiles\": " << quoted(spelt(highest)) << ", \"value\": "
                    << num(y[p][highest]) << "}";
        }
        std::cout << "}";
      }
      std::cout << "}}";
    }
    std::cout << "}";
  };
  if (only_classes) {
    classes();
    std::cout << "}\n";
    return 0;
  }
  parallel(properties.size() * rung.size(), [&](unsigned, std::size_t job) {
    const std::size_t p = job / rung.size(), r = job % rung.size();
    const auto target = [&](const std::vector<std::size_t>& rows) {
      std::vector<double> t;
      for (auto i : rows) t.push_back((y[p][i] - mean[p]) / sd[p]);
      return t;
    };
    Fit& f = fit[p][r];
    double best = 1e300;
    const auto t = target(fit_part);
    for (double lambda : penalties) {
      const auto w = ridge(X[r], fit_part, t, lambda);
      double error = 0;
      for (auto i : validate) error += std::abs(predicted(X[r], i, w) * sd[p] + mean[p] - y[p][i]);
      if (error < best) best = error, f.lambda = lambda;
    }
    const auto w = ridge(X[r], train, target(train), f.lambda, &f.steps);
    f.prediction.resize(n);
    for (std::size_t i = 0; i < n; i++) f.prediction[i] = predicted(X[r], i, w) * sd[p] + mean[p];
    double ss = 0, st2 = 0, m = 0;
    for (auto i : test) m += y[p][i];
    m /= static_cast<double>(test.size());
    for (auto i : test) {
      const double e = f.prediction[i] - y[p][i];
      f.mae += std::abs(e), ss += e * e, st2 += (y[p][i] - m) * (y[p][i] - m);
    }
    for (auto i : train) f.mae_train += std::abs(f.prediction[i] - y[p][i]);
    f.mae /= static_cast<double>(test.size()), f.rmse = std::sqrt(ss / static_cast<double>(test.size())), f.r2 = 1 - ss / st2;
    f.mae_train /= static_cast<double>(train.size());
  }, 1);
  std::cerr << "regressions done\n";

  // 2. Groups of molecules made of the same parts.
  std::unordered_map<std::uint64_t, std::vector<std::size_t>> group;
  for (std::size_t i = 0; i < n; i++) group[made_of[i]].push_back(i);
  std::size_t groups_of_several = 0, in_groups_of_several = 0, largest = 0;
  for (const auto& [k, g] : group) groups_of_several += g.size() > 1, in_groups_of_several += g.size() > 1 ? g.size() : 0, largest = std::max(largest, g.size());

  std::cout << "{\"molecules\": " << n << ", \"learned_from\": " << train.size() << ", \"held_out\": " << test.size() << ", \"formulae_unlike_the_archive\": "
            << formula_wrong << ",\n \"parts\": {";
  for (std::size_t r = 0; r < rung.size(); r++) std::cout << (r ? ", " : "") << quoted(rung[r]) << ": " << X[r].columns;
  std::cout << "},\n \"classes\": ";
  classes();
  std::cout << ",\n \"groups\": {\"groups\": " << group.size() << ", \"of_several\": " << groups_of_several << ", \"molecules_in_groups_of_several\": "
            << in_groups_of_several << ", \"largest\": " << largest << "},\n \"properties\": {";
  for (std::size_t p = 0; p < properties.size(); p++) {
    // The variance within groups, over all molecules.
    double total = 0, within = 0, m = 0;
    for (std::size_t i = 0; i < n; i++) m += y[p][i];
    m /= static_cast<double>(n);
    for (std::size_t i = 0; i < n; i++) total += (y[p][i] - m) * (y[p][i] - m);
    for (const auto& [k, g] : group) {
      double gm = 0;
      for (auto i : g) gm += y[p][i];
      gm /= static_cast<double>(g.size());
      for (auto i : g) within += (y[p][i] - gm) * (y[p][i] - gm);
    }
    // Held-out members of groups that have training members: the group's training mean against the rungs.
    std::vector<double> error(rung.size() + 1, 0);
    std::size_t judged = 0;
    for (auto i : test) {
      double gm = 0;
      std::size_t members = 0;
      for (auto j : group[made_of[i]])
        if (!held_out[j]) gm += y[p][j], members++;
      if (members < 2) continue;
      judged++;
      error[rung.size()] += std::abs(gm / static_cast<double>(members) - y[p][i]);
      for (std::size_t r = 0; r < rung.size(); r++) error[r] += std::abs(fit[p][r].prediction[i] - y[p][i]);
    }
    std::cout << (p ? ",\n  " : "\n  ") << quoted(properties[p].name) << ": {\"unit\": " << quoted(properties[p].unit) << ", \"sd\": " << num(sd[p])
              << ", \"share_of_variance_within_groups\": " << num(within / total) << ",\n   \"rungs\": {";
    for (std::size_t r = 0; r < rung.size(); r++)
      std::cout << (r ? ",\n     " : "\n     ") << quoted(rung[r]) << ": {\"penalty\": " << num(fit[p][r].lambda) << ", \"mae\": " << num(fit[p][r].mae)
                << ", \"rmse\": " << num(fit[p][r].rmse) << ", \"r2\": " << num(fit[p][r].r2) << ", \"mae_learned\": " << num(fit[p][r].mae_train) << ", \"steps\": " << fit[p][r].steps << "}";
    // Among held-out molecules that share their parts with another held-out molecule: how much of the differences between them, about the mean of
    // their group, a rung's differences tell.
    std::vector<double> left(rung.size(), 0);
    double differences = 0;
    std::size_t compared = 0, compared_groups = 0;
    for (const auto& [k, g] : group) {
      std::vector<std::size_t> members;
      for (auto i : g)
        if (held_out[i]) members.push_back(i);
      if (members.size() < 2) continue;
      compared += members.size(), compared_groups++;
      double gm = 0;
      for (auto i : members) gm += y[p][i];
      gm /= static_cast<double>(members.size());
      for (auto i : members) differences += (y[p][i] - gm) * (y[p][i] - gm);
      for (std::size_t r = 0; r < rung.size(); r++) {
        double pm = 0;
        for (auto i : members) pm += fit[p][r].prediction[i];
        pm /= static_cast<double>(members.size());
        for (auto i : members) {
          const double e = (y[p][i] - gm) - (fit[p][r].prediction[i] - pm);
          left[r] += e * e;
        }
      }
    }
    std::cout << "},\n   \"within_groups\": {\"held_out_judged\": " << judged << ", \"mae_of_group_mean\": " << num(error[rung.size()] / static_cast<double>(judged));
    for (std::size_t r = 0; r < rung.size(); r++) std::cout << ", " << quoted("mae_of_" + rung[r]) << ": " << num(error[r] / static_cast<double>(judged));
    std::cout << ",\n    \"held_out_compared\": " << compared << ", \"groups_compared\": " << compared_groups << ", \"sd_within\": "
              << num(std::sqrt(differences / static_cast<double>(compared)));
    for (std::size_t r = 0; r < rung.size(); r++) std::cout << ", " << quoted("told_by_" + rung[r]) << ": " << num(1 - left[r] / differences);
    std::cout << "}}";
  }
  std::cout << "}";

  // The isomers of the most common formula among the held-out molecules.
  {
    std::map<std::string, std::size_t> count;
    for (std::size_t i = 0; i < n; i++) count[formula[i]]++;
    std::string most;
    for (const auto& [f, c] : count)
      if (most.empty() || c > count[most]) most = f;
    std::cout << ",\n \"isomers\": {\"formula\": " << quoted(most) << ", \"molecules\": " << count[most] << ", \"properties\": {";
    for (std::size_t p = 0; p < properties.size(); p++) {
      std::vector<double> error(rung.size(), 0);
      double m = 0, spread = 0;
      std::size_t judged = 0;
      for (auto i : test)
        if (formula[i] == most) m += y[p][i], judged++;
      m /= static_cast<double>(judged);
      for (auto i : test)
        if (formula[i] == most) {
          spread += std::abs(y[p][i] - m);
          for (std::size_t r = 0; r < rung.size(); r++) error[r] += std::abs(fit[p][r].prediction[i] - y[p][i]);
        }
      std::cout << (p ? ",\n  " : "\n  ") << quoted(properties[p].name) << ": {\"held_out\": " << judged << ", \"mean_absolute_deviation\": "
                << num(spread / static_cast<double>(judged));
      for (std::size_t r = 0; r < rung.size(); r++) std::cout << ", " << quoted("mae_of_" + rung[r]) << ": " << num(error[r] / static_cast<double>(judged));
      std::cout << "}";
    }
    std::cout << "}}";
  }

  // 3. Surprise under another corpus's grammar, beside strain.
  if (o.count("--foreign")) {
    const auto ladder = std::vector<unsigned>{0, st::parent, st::parent | st::span, st::parent | st::span | st::room};
    st::Grammar foreign = st::grammar({ladder, true}, features), own = st::grammar({ladder, true}, features);
    stream<std::vector<st::Event>>(
        source(o["--foreign"]), o.count("--foreign-limit") ? std::stoul(o["--foreign-limit"]) : 0,
        [&](unsigned, const Entry& e) { return st::events(word(e.text), features); }, [&](const Entry&, std::vector<st::Event>& ev) { st::add(foreign, ev); });
    st::fit(foreign);
    for (auto i : train) st::add(own, st::events(word(text[i]), features));
    st::fit(own);
    std::vector<double> price(test.size()), own_price(test.size()), strain(test.size()), unseen(test.size());
    std::vector<st::Scratch> scratch(cores()), scratch_own(cores());
    parallel(test.size(), [&](unsigned t, std::size_t k) {
      const std::size_t i = test[k];
      const auto ev = st::events(word(text[i]), features);
      const auto b = st::bits(foreign, ev, &scratch[t]);
      price[k] = b.bits / atoms[i], unseen[k] = b.unruled > 0;
      own_price[k] = st::bits(own, ev, &scratch_own[t]).bits / atoms[i];
      strain[k] = (y[0][i] - fit[0][1].prediction[i]) / atoms[i];  // what the atomisation energy lacks of the sum of its bonds, per atom
    });
    std::cout << ",\n \"surprise_and_strain\": {\"grammar_from\": " << quoted(o["--foreign"]) << ", \"words\": " << foreign.words << ", \"held_out\": " << test.size()
              << ", \"with_a_production_unseen_there\": " << static_cast<std::size_t>(std::accumulate(unseen.begin(), unseen.end(), 0.0))
              << ",\n  \"pearson\": " << num(correlation(price, strain)) << ", \"spearman\": " << num(correlation(ranks(price), ranks(strain)))
              << ", \"pearson_own_grammar\": " << num(correlation(own_price, strain)) << ", \"spearman_own_grammar\": "
              << num(correlation(ranks(own_price), ranks(strain))) << ",\n  \"by_tenth_of_price\": [";
    std::vector<std::size_t> order(test.size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return price[a] < price[b]; });
    for (int tenth = 0; tenth < 10; tenth++) {
      double bits = 0, kj = 0;
      std::size_t from = order.size() * static_cast<std::size_t>(tenth) / 10, to = order.size() * static_cast<std::size_t>(tenth + 1) / 10;
      for (std::size_t k = from; k < to; k++) bits += price[order[k]], kj += strain[order[k]];
      std::cout << (tenth ? ", " : "") << "{\"bits_per_atom\": " << num(bits / static_cast<double>(to - from)) << ", \"strain_kj_mol_per_atom\": "
                << num(kj / static_cast<double>(to - from)) << "}";
    }
    std::cout << "]}";
    if (o.count("--export")) {
      std::ofstream out(o["--export"] + "-strain.tsv");
      out << "id\tbits_per_atom\tbits_per_atom_own\tstrain_kj_mol_per_atom\tunseen\n";
      for (std::size_t k = 0; k < test.size(); k++) out << id[test[k]] << '\t' << price[k] << '\t' << own_price[k] << '\t' << strain[k] << '\t' << unseen[k] << '\n';
    }
  }
  if (o.count("--export")) {
    std::ofstream out(o["--export"] + "-predictions.tsv");
    out << "id\theld_out\tformula\tgroup";
    for (const auto& p : properties) {
      out << '\t' << p.column;
      for (const auto& r : rung) out << '\t' << p.column << ":" << r;
    }
    out << '\n';
    char key[32];
    for (std::size_t i = 0; i < n; i++) {
      std::snprintf(key, sizeof key, "%016llx", static_cast<unsigned long long>(made_of[i]));
      out << id[i] << '\t' << int(held_out[i]) << '\t' << formula[i] << '\t' << key;
      for (std::size_t p = 0; p < properties.size(); p++) {
        out << '\t' << y[p][i];
        for (std::size_t r = 0; r < rung.size(); r++) out << '\t' << fit[p][r].prediction[i];
      }
      out << '\n';
    }
  }
  std::cout << "}\n";
  return 0;
}
