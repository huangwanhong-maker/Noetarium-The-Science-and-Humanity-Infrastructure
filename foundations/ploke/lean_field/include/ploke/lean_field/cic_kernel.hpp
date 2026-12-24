// Core Dependent-Type / Calculus of Inductive Constructions (CIC) Kernel
// and Evolving Surface Macro Environment (ploke::lean_field, ADR 0219).
//
// Pure header-only ISO C++20; zero file, network, or stdout I/O; 100% deterministic.
//
// Provides:
//   - Genuine de Bruijn AST (Sort, Var, Pi, Lam, App, Const, Ind, Ctor, Rec)
//   - Exact capture-avoiding de Bruijn shift and substitution
//   - WHNF and full beta-delta-iota normalization with exact step counters and fuel
//   - Definitional equality (def_eq) with alpha/beta/delta/iota/eta conversion
//   - Bidirectional CIC type inference and checking with universe hierarchy (imax)
//   - Evolving surface macro environment G_t -> G_{t+1} coupled to kernel store X_t
//   - Soundness guard (admit_decl / admit_inductive) rejecting ill-typed candidates
//   - Deterministic Lean 4 source emitter (emit_lean4_env)

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ploke::lean_field {

// ============================================================================
// Core de Bruijn CIC Expression AST
// ============================================================================

enum class ExprKind : std::uint8_t {
  Sort = 0,
  Var = 1,
  Pi = 2,
  Lam = 3,
  App = 4,
  Const = 5,
  Ind = 6,
  Ctor = 7,
  Rec = 8,
};

struct Expr;
using ExprPtr = std::shared_ptr<const Expr>;

struct Expr {
  ExprKind kind = ExprKind::Sort;
  std::uint32_t level = 0;   // Sort u (0 = Prop, 1 = Type 0, ...), or Rec target universe u
  std::uint32_t index = 0;   // Var de Bruijn index, or Ctor constructor index
  std::string name;          // Binder name (Pi/Lam), Const name, or Ind name (Ind/Ctor/Rec)
  std::string ctor_name;     // Constructor name for Ctor
  ExprPtr a;                 // Domain (Pi/Lam) or Function (App)
  ExprPtr b;                 // Codomain/Body (Pi/Lam) or Argument (App)
};

inline ExprPtr mk_sort(std::uint32_t level) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Sort;
  e->level = level;
  return e;
}

inline ExprPtr mk_prop() { return mk_sort(0); }
inline ExprPtr mk_type(std::uint32_t u = 0) { return mk_sort(u + 1); }

inline ExprPtr mk_var(std::uint32_t index) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Var;
  e->index = index;
  return e;
}

inline ExprPtr mk_pi(std::string binder, ExprPtr dom, ExprPtr cod) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Pi;
  e->name = std::move(binder);
  e->a = std::move(dom);
  e->b = std::move(cod);
  return e;
}

inline ExprPtr mk_lam(std::string binder, ExprPtr dom, ExprPtr body) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Lam;
  e->name = std::move(binder);
  e->a = std::move(dom);
  e->b = std::move(body);
  return e;
}

inline ExprPtr mk_app(ExprPtr fn, ExprPtr arg) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::App;
  e->a = std::move(fn);
  e->b = std::move(arg);
  return e;
}

inline ExprPtr mk_apps(ExprPtr head, const std::vector<ExprPtr>& args) {
  ExprPtr cur = std::move(head);
  for (const auto& arg : args) {
    cur = mk_app(std::move(cur), arg);
  }
  return cur;
}

inline ExprPtr mk_const(std::string name) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Const;
  e->name = std::move(name);
  return e;
}

inline ExprPtr mk_ind(std::string ind_name) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Ind;
  e->name = std::move(ind_name);
  return e;
}

inline ExprPtr mk_ctor(std::string ind_name, std::string ctor_name, std::uint32_t ctor_index) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Ctor;
  e->name = std::move(ind_name);
  e->ctor_name = std::move(ctor_name);
  e->index = ctor_index;
  return e;
}

inline ExprPtr mk_rec(std::string ind_name, std::uint32_t target_level = 1) {
  auto e = std::make_shared<Expr>();
  e->kind = ExprKind::Rec;
  e->name = std::move(ind_name);
  e->level = target_level;
  return e;
}

// ============================================================================
// Exact Universe Arithmetic, Alpha-Invariant Structural Equality, & Utilities
// ============================================================================

inline constexpr std::uint32_t universe_imax(std::uint32_t u, std::uint32_t v) {
  return (v == 0U) ? 0U : (u > v ? u : v);
}

inline bool expr_equal(const ExprPtr& x, const ExprPtr& y) {
  if (x.get() == y.get()) return true;
  if (!x || !y) return false;
  if (x->kind != y->kind) return false;
  switch (x->kind) {
    case ExprKind::Sort:
      return x->level == y->level;
    case ExprKind::Var:
      return x->index == y->index;
    case ExprKind::Pi:
    case ExprKind::Lam:
    case ExprKind::App:
      return expr_equal(x->a, y->a) && expr_equal(x->b, y->b);
    case ExprKind::Const:
    case ExprKind::Ind:
      return x->name == y->name;
    case ExprKind::Ctor:
      return x->name == y->name && x->index == y->index;
    case ExprKind::Rec:
      return x->name == y->name && x->level == y->level;
  }
  return false;
}

inline std::size_t expr_size(const ExprPtr& e) {
  if (!e) return 0;
  switch (e->kind) {
    case ExprKind::Pi:
    case ExprKind::Lam:
    case ExprKind::App:
      return 1 + expr_size(e->a) + expr_size(e->b);
    default:
      return 1;
  }
}

inline std::size_t expr_depth(const ExprPtr& e) {
  if (!e) return 0;
  switch (e->kind) {
    case ExprKind::Pi:
    case ExprKind::Lam:
    case ExprKind::App:
      return 1 + std::max(expr_depth(e->a), expr_depth(e->b));
    default:
      return 1;
  }
}

inline bool expr_has_free_var(const ExprPtr& e, std::uint32_t var_idx) {
  if (!e) return false;
  switch (e->kind) {
    case ExprKind::Var:
      return e->index == var_idx;
    case ExprKind::Pi:
    case ExprKind::Lam:
      return expr_has_free_var(e->a, var_idx) || expr_has_free_var(e->b, var_idx + 1U);
    case ExprKind::App:
      return expr_has_free_var(e->a, var_idx) || expr_has_free_var(e->b, var_idx);
    default:
      return false;
  }
}

// ============================================================================
// Exact Capture-Avoiding de Bruijn Shift & Substitution
// ============================================================================

inline ExprPtr shift(const ExprPtr& e, std::int64_t delta, std::uint32_t cutoff = 0U) {
  if (!e || delta == 0) return e;
  switch (e->kind) {
    case ExprKind::Var: {
      if (e->index >= cutoff) {
        const std::int64_t shifted = static_cast<std::int64_t>(e->index) + delta;
        if (shifted < 0) return mk_var(0U);
        return mk_var(static_cast<std::uint32_t>(shifted));
      }
      return e;
    }
    case ExprKind::Pi:
      return mk_pi(e->name, shift(e->a, delta, cutoff), shift(e->b, delta, cutoff + 1U));
    case ExprKind::Lam:
      return mk_lam(e->name, shift(e->a, delta, cutoff), shift(e->b, delta, cutoff + 1U));
    case ExprKind::App:
      return mk_app(shift(e->a, delta, cutoff), shift(e->b, delta, cutoff));
    default:
      return e;
  }
}

inline ExprPtr mk_arrow(ExprPtr dom, ExprPtr cod) {
  return mk_pi("_", std::move(dom), shift(cod, 1, 0U));
}

// Substitute de Bruijn index `idx` inside `body` with `replacement`,
// simultaneously decrementing free variables > idx by 1 (standard beta-reduction).
inline ExprPtr subst(const ExprPtr& body, std::uint32_t idx, const ExprPtr& replacement) {
  if (!body) return body;
  switch (body->kind) {
    case ExprKind::Var:
      if (body->index == idx) return replacement;
      if (body->index > idx) return mk_var(body->index - 1U);
      return body;
    case ExprKind::Pi:
      return mk_pi(body->name, subst(body->a, idx, replacement),
                   subst(body->b, idx + 1U, shift(replacement, 1, 0U)));
    case ExprKind::Lam:
      return mk_lam(body->name, subst(body->a, idx, replacement),
                    subst(body->b, idx + 1U, shift(replacement, 1, 0U)));
    case ExprKind::App:
      return mk_app(subst(body->a, idx, replacement), subst(body->b, idx, replacement));
    default:
      return body;
  }
}

inline void collect_app_spine(const ExprPtr& e, ExprPtr& head, std::vector<ExprPtr>& args) {
  args.clear();
  ExprPtr cur = e;
  while (cur && cur->kind == ExprKind::App) {
    args.push_back(cur->b);
    cur = cur->a;
  }
  std::reverse(args.begin(), args.end());
  head = std::move(cur);
}

inline std::string expr_to_string(const ExprPtr& e, const std::vector<std::string>& names = {}) {
  if (!e) return "<null>";
  switch (e->kind) {
    case ExprKind::Sort:
      if (e->level == 0U) return "Prop";
      if (e->level == 1U) return "Type";
      return "Type " + std::to_string(e->level - 1U);
    case ExprKind::Var:
      if (e->index < names.size()) {
        return names[names.size() - 1U - e->index];
      }
      return "#" + std::to_string(e->index);
    case ExprKind::Pi: {
      const bool dep = expr_has_free_var(e->b, 0U);
      if (!dep) {
        std::string dom_s = expr_to_string(e->a, names);
        if (e->a && (e->a->kind == ExprKind::Pi || e->a->kind == ExprKind::Lam)) {
          dom_s = "(" + dom_s + ")";
        }
        auto next_names = names;
        next_names.push_back("_");
        return dom_s + " -> " + expr_to_string(e->b, next_names);
      }
      const std::string bname = e->name.empty() ? ("x" + std::to_string(names.size())) : e->name;
      auto next_names = names;
      next_names.push_back(bname);
      return "((" + bname + " : " + expr_to_string(e->a, names) + ") -> " +
             expr_to_string(e->b, next_names) + ")";
    }
    case ExprKind::Lam: {
      const std::string bname = e->name.empty() ? ("x" + std::to_string(names.size())) : e->name;
      auto next_names = names;
      next_names.push_back(bname);
      return "(fun (" + bname + " : " + expr_to_string(e->a, names) + ") => " +
             expr_to_string(e->b, next_names) + ")";
    }
    case ExprKind::App: {
      std::string fs = expr_to_string(e->a, names);
      std::string as = expr_to_string(e->b, names);
      if (e->a && (e->a->kind == ExprKind::Lam || e->a->kind == ExprKind::Pi)) {
        fs = "(" + fs + ")";
      }
      if (e->b && (e->b->kind == ExprKind::App || e->b->kind == ExprKind::Lam ||
                   e->b->kind == ExprKind::Pi)) {
        as = "(" + as + ")";
      }
      return fs + " " + as;
    }
    case ExprKind::Const:
      return e->name;
    case ExprKind::Ind:
      return e->name;
    case ExprKind::Ctor:
      return e->ctor_name.empty() ? (e->name + ".ctor" + std::to_string(e->index))
                                  : (e->name + "." + e->ctor_name);
    case ExprKind::Rec:
      return e->name + ".rec";
  }
  return "<unknown>";
}

// ============================================================================
// Environment Declarations, Inductive Types, & Evolving Surface Macros
// ============================================================================

struct ConstDecl {
  std::string name;
  ExprPtr type;
  ExprPtr value;  // nullptr for axioms
  bool is_axiom = false;
  bool is_theorem = false;
  bool reducible = true;
};

struct CtorDecl {
  std::string name;
  std::uint32_t ctor_index = 0U;
  ExprPtr type;
  std::uint32_t num_fields = 0U;
};

struct RecRule {
  std::uint32_t ctor_index = 0U;
  std::uint32_t num_fields = 0U;
  std::vector<std::uint32_t> rec_field_indices;
};

struct IndDecl {
  std::string name;
  ExprPtr type;
  std::uint32_t num_params = 0U;
  std::uint32_t num_indices = 0U;
  std::vector<CtorDecl> ctors;
  // Target-universe-indexed recursor types (e.g. level 0 for Prop, level 1 for Type 0).
  std::map<std::uint32_t, ExprPtr> rec_types;
  std::vector<RecRule> rec_rules;
};

struct MacroRule {
  std::string name;
  std::string pattern_head;
  std::size_t arity = 0U;
  std::uint64_t introduced_at_step = 0U;
  std::function<ExprPtr(const std::vector<ExprPtr>&)> expander;
  std::string lean4_syntax_decl;
};

struct SurfaceExpr {
  bool is_macro = false;
  std::string macro_head;
  std::vector<SurfaceExpr> args;
  ExprPtr core_expr;

  static SurfaceExpr from_core(ExprPtr e) {
    SurfaceExpr s;
    s.is_macro = false;
    s.core_expr = std::move(e);
    return s;
  }

  static SurfaceExpr from_macro(std::string head, std::vector<SurfaceExpr> children) {
    SurfaceExpr s;
    s.is_macro = true;
    s.macro_head = std::move(head);
    s.args = std::move(children);
    return s;
  }
};

struct RejectedCandidate {
  std::string name;
  std::string reason;
  std::uint64_t step = 0U;
};

// Coupled state S_t = (G_t, X_t):
//   G_t = macros (evolving surface grammar rules)
//   X_t = consts + inds (sound kernel-checked object store)
struct LeanEnv {
  std::uint64_t time_step = 0U;
  std::vector<std::string> decl_order;
  std::map<std::string, ConstDecl> consts;
  std::map<std::string, IndDecl> inds;
  std::vector<MacroRule> macros;
  std::vector<RejectedCandidate> rejected;
  std::uint64_t admitted_count = 0U;
  std::uint64_t rejected_count = 0U;
};

struct NormStats {
  std::uint64_t beta_steps = 0U;
  std::uint64_t delta_steps = 0U;
  std::uint64_t iota_steps = 0U;
  bool fuel_exhausted = false;

  std::uint64_t total_steps() const { return beta_steps + delta_steps + iota_steps; }
};

struct TypeCheckResult {
  bool ok = false;
  ExprPtr inferred_type;
  std::string message;
  NormStats stats;
};

using LocalCtx = std::vector<ExprPtr>;

// ============================================================================
// WHNF & Full beta-delta-iota Normalization
// ============================================================================

inline ExprPtr whnf(const LeanEnv& env, ExprPtr e, std::uint64_t& fuel, NormStats& stats) {
  while (e) {
    if (fuel == 0U) {
      stats.fuel_exhausted = true;
      return e;
    }

    if (e->kind == ExprKind::Const) {
      auto it = env.consts.find(e->name);
      if (it != env.consts.end() && it->second.reducible && it->second.value) {
        --fuel;
        ++stats.delta_steps;
        e = it->second.value;
        continue;
      }
      return e;
    }

    if (e->kind == ExprKind::App) {
      ExprPtr head;
      std::vector<ExprPtr> args;
      collect_app_spine(e, head, args);

      // Step 1: reduce head to WHNF.
      ExprPtr head_whnf = whnf(env, head, fuel, stats);
      if (!head_whnf || stats.fuel_exhausted) return e;

      // Beta reduction: (Lam x : A, body) arg0 arg1 ...
      if (head_whnf->kind == ExprKind::Lam && !args.empty()) {
        --fuel;
        ++stats.beta_steps;
        ExprPtr reduced = subst(head_whnf->b, 0U, args[0]);
        for (std::size_t i = 1U; i < args.size(); ++i) {
          reduced = mk_app(std::move(reduced), args[i]);
        }
        e = std::move(reduced);
        continue;
      }

      // Iota reduction: Rec(I) params... motive minors... indices... major [extra...]
      if (head_whnf->kind == ExprKind::Rec) {
        auto ind_it = env.inds.find(head_whnf->name);
        if (ind_it != env.inds.end()) {
          const IndDecl& ind = ind_it->second;
          const std::size_t n_params = ind.num_params;
          const std::size_t n_minors = ind.ctors.size();
          const std::size_t n_indices = ind.num_indices;
          const std::size_t major_idx = n_params + 1U + n_minors + n_indices;
          if (args.size() > major_idx) {
            ExprPtr major_whnf = whnf(env, args[major_idx], fuel, stats);
            if (stats.fuel_exhausted) return e;
            ExprPtr maj_head;
            std::vector<ExprPtr> maj_args;
            collect_app_spine(major_whnf, maj_head, maj_args);
            if (maj_head && maj_head->kind == ExprKind::Ctor && maj_head->name == ind.name) {
              const std::uint32_t c_idx = maj_head->index;
              const RecRule* matched_rule = nullptr;
              for (const auto& rule : ind.rec_rules) {
                if (rule.ctor_index == c_idx) {
                  matched_rule = &rule;
                  break;
                }
              }
              if (matched_rule && maj_args.size() >= n_params + matched_rule->num_fields &&
                  c_idx < n_minors) {
                --fuel;
                ++stats.iota_steps;
                ExprPtr res = args[n_params + 1U + c_idx];  // minor premise for constructor c_idx
                const std::size_t field_start = maj_args.size() - matched_rule->num_fields;
                for (std::uint32_t f = 0U; f < matched_rule->num_fields; ++f) {
                  res = mk_app(std::move(res), maj_args[field_start + f]);
                }
                // Feed recursive induction hypotheses for recursive fields.
                for (std::uint32_t r_field : matched_rule->rec_field_indices) {
                  if (r_field < matched_rule->num_fields) {
                    ExprPtr rec_call = head_whnf;
                    for (std::size_t p = 0U; p < n_params + 1U + n_minors; ++p) {
                      rec_call = mk_app(std::move(rec_call), args[p]);
                    }
                    rec_call = mk_app(std::move(rec_call), maj_args[field_start + r_field]);
                    res = mk_app(std::move(res), std::move(rec_call));
                  }
                }
                for (std::size_t extra = major_idx + 1U; extra < args.size(); ++extra) {
                  res = mk_app(std::move(res), args[extra]);
                }
                e = std::move(res);
                continue;
              }
            }
          }
        }
      }

      // If head reduced to something different (e.g. Const unfolded), rebuild spine.
      if (head_whnf.get() != head.get()) {
        return mk_apps(std::move(head_whnf), args);
      }
      return e;
    }

    return e;
  }
  return e;
}

inline ExprPtr normalize(const LeanEnv& env, ExprPtr e, std::uint64_t& fuel, NormStats& stats) {
  e = whnf(env, std::move(e), fuel, stats);
  if (!e || stats.fuel_exhausted) return e;
  switch (e->kind) {
    case ExprKind::Pi:
      return mk_pi(e->name, normalize(env, e->a, fuel, stats), normalize(env, e->b, fuel, stats));
    case ExprKind::Lam:
      return mk_lam(e->name, normalize(env, e->a, fuel, stats), normalize(env, e->b, fuel, stats));
    case ExprKind::App: {
      ExprPtr fn = normalize(env, e->a, fuel, stats);
      ExprPtr arg = normalize(env, e->b, fuel, stats);
      if (fn && fn->kind == ExprKind::Lam && fuel > 0U) {
        --fuel;
        ++stats.beta_steps;
        return normalize(env, subst(fn->b, 0U, arg), fuel, stats);
      }
      return mk_app(std::move(fn), std::move(arg));
    }
    default:
      return e;
  }
}

inline ExprPtr normalize(const LeanEnv& env, ExprPtr e, std::uint64_t fuel_limit = 10000U,
                         NormStats* out_stats = nullptr) {
  NormStats local_stats;
  std::uint64_t fuel = fuel_limit;
  ExprPtr res = normalize(env, std::move(e), fuel, local_stats);
  if (out_stats) *out_stats = local_stats;
  return res;
}

// ============================================================================
// Definitional Equality (alpha + beta + delta + iota + eta)
// ============================================================================

inline bool def_eq_impl(const LeanEnv& env, const ExprPtr& lhs, const ExprPtr& rhs,
                        std::uint64_t& fuel, NormStats& stats) {
  if (expr_equal(lhs, rhs)) return true;
  if (!lhs || !rhs) return false;
  if (fuel == 0U) {
    stats.fuel_exhausted = true;
    return false;
  }

  // Fast neutral-spine comparison before delta-unfolding if both sides have the same Const head.
  if (lhs->kind == ExprKind::App && rhs->kind == ExprKind::App) {
    ExprPtr lh, rh;
    std::vector<ExprPtr> la, ra;
    collect_app_spine(lhs, lh, la);
    collect_app_spine(rhs, rh, ra);
    if (expr_equal(lh, rh) && la.size() == ra.size() && lh && lh->kind == ExprKind::Const) {
      std::uint64_t saved_fuel = fuel;
      bool all_eq = true;
      for (std::size_t i = 0U; i < la.size(); ++i) {
        if (!def_eq_impl(env, la[i], ra[i], fuel, stats)) {
          all_eq = false;
          break;
        }
      }
      if (all_eq) return true;
      fuel = saved_fuel;
    }
  }

  ExprPtr w1 = whnf(env, lhs, fuel, stats);
  ExprPtr w2 = whnf(env, rhs, fuel, stats);
  if (stats.fuel_exhausted) return false;
  if (expr_equal(w1, w2)) return true;
  if (!w1 || !w2) return false;

  // Eta conversion: (fun x : A => body) == f  iff  body == (shift f 1) #0
  if (w1->kind == ExprKind::Lam && w2->kind != ExprKind::Lam) {
    return def_eq_impl(env, w1->b, mk_app(shift(w2, 1, 0U), mk_var(0U)), fuel, stats);
  }
  if (w2->kind == ExprKind::Lam && w1->kind != ExprKind::Lam) {
    return def_eq_impl(env, mk_app(shift(w1, 1, 0U), mk_var(0U)), w2->b, fuel, stats);
  }

  if (w1->kind != w2->kind) return false;

  switch (w1->kind) {
    case ExprKind::Sort:
      return w1->level == w2->level;
    case ExprKind::Var:
      return w1->index == w2->index;
    case ExprKind::Const:
    case ExprKind::Ind:
      return w1->name == w2->name;
    case ExprKind::Ctor:
      return w1->name == w2->name && w1->index == w2->index;
    case ExprKind::Rec:
      return w1->name == w2->name && w1->level == w2->level;
    case ExprKind::Pi:
    case ExprKind::Lam:
      return def_eq_impl(env, w1->a, w2->a, fuel, stats) &&
             def_eq_impl(env, w1->b, w2->b, fuel, stats);
    case ExprKind::App: {
      ExprPtr h1, h2;
      std::vector<ExprPtr> a1, a2;
      collect_app_spine(w1, h1, a1);
      collect_app_spine(w2, h2, a2);
      if (a1.size() != a2.size()) return false;
      if (!def_eq_impl(env, h1, h2, fuel, stats)) return false;
      for (std::size_t i = 0U; i < a1.size(); ++i) {
        if (!def_eq_impl(env, a1[i], a2[i], fuel, stats)) return false;
      }
      return true;
    }
  }
  return false;
}

inline bool def_eq(const LeanEnv& env, const ExprPtr& lhs, const ExprPtr& rhs,
                   std::uint64_t fuel_limit = 10000U, NormStats* out_stats = nullptr) {
  NormStats local_stats;
  std::uint64_t fuel = fuel_limit;
  const bool eq = def_eq_impl(env, lhs, rhs, fuel, local_stats);
  if (out_stats) *out_stats = local_stats;
  return eq;
}

// ============================================================================
// Bidirectional CIC Type Inference & Checking
// ============================================================================

inline TypeCheckResult infer_type_impl(const LeanEnv& env, LocalCtx& ctx, const ExprPtr& e,
                                       std::uint64_t& fuel, NormStats& stats) {
  TypeCheckResult res;
  if (!e) {
    res.message = "null expression";
    return res;
  }

  switch (e->kind) {
    case ExprKind::Sort:
      res.ok = true;
      res.inferred_type = mk_sort(e->level + 1U);
      res.stats = stats;
      return res;

    case ExprKind::Var: {
      if (e->index >= ctx.size()) {
        res.message = "unbound de Bruijn variable #" + std::to_string(e->index);
        return res;
      }
      const ExprPtr& ty = ctx[ctx.size() - 1U - e->index];
      res.ok = true;
      res.inferred_type = shift(ty, static_cast<std::int64_t>(e->index) + 1, 0U);
      res.stats = stats;
      return res;
    }

    case ExprKind::Pi: {
      TypeCheckResult dom_r = infer_type_impl(env, ctx, e->a, fuel, stats);
      if (!dom_r.ok) return dom_r;
      ExprPtr dom_sort = whnf(env, dom_r.inferred_type, fuel, stats);
      if (!dom_sort || dom_sort->kind != ExprKind::Sort) {
        res.message = "Pi domain is not a Sort (type)";
        return res;
      }
      ctx.push_back(e->a);
      TypeCheckResult cod_r = infer_type_impl(env, ctx, e->b, fuel, stats);
      ctx.pop_back();
      if (!cod_r.ok) return cod_r;
      ExprPtr cod_sort = whnf(env, cod_r.inferred_type, fuel, stats);
      if (!cod_sort || cod_sort->kind != ExprKind::Sort) {
        res.message = "Pi codomain is not a Sort (type)";
        return res;
      }
      res.ok = true;
      res.inferred_type = mk_sort(universe_imax(dom_sort->level, cod_sort->level));
      res.stats = stats;
      return res;
    }

    case ExprKind::Lam: {
      TypeCheckResult dom_r = infer_type_impl(env, ctx, e->a, fuel, stats);
      if (!dom_r.ok) return dom_r;
      ExprPtr dom_sort = whnf(env, dom_r.inferred_type, fuel, stats);
      if (!dom_sort || dom_sort->kind != ExprKind::Sort) {
        res.message = "Lambda domain annotation is not a Sort (type)";
        return res;
      }
      ctx.push_back(e->a);
      TypeCheckResult body_r = infer_type_impl(env, ctx, e->b, fuel, stats);
      ctx.pop_back();
      if (!body_r.ok) return body_r;
      ExprPtr pi_ty = mk_pi(e->name, e->a, body_r.inferred_type);
      // Verify the resulting Pi type itself is well-sorted.
      TypeCheckResult pi_check = infer_type_impl(env, ctx, pi_ty, fuel, stats);
      if (!pi_check.ok) {
        res.message = "Lambda inferred Pi type failed sort check: " + pi_check.message;
        return res;
      }
      res.ok = true;
      res.inferred_type = std::move(pi_ty);
      res.stats = stats;
      return res;
    }

    case ExprKind::App: {
      TypeCheckResult fn_r = infer_type_impl(env, ctx, e->a, fuel, stats);
      if (!fn_r.ok) return fn_r;
      ExprPtr fn_ty = whnf(env, fn_r.inferred_type, fuel, stats);
      if (!fn_ty || fn_ty->kind != ExprKind::Pi) {
        res.message = "Application head does not have a Pi type";
        return res;
      }
      TypeCheckResult arg_r = infer_type_impl(env, ctx, e->b, fuel, stats);
      if (!arg_r.ok) return arg_r;
      if (!def_eq_impl(env, arg_r.inferred_type, fn_ty->a, fuel, stats)) {
        res.message = "Application argument type mismatch: expected " + expr_to_string(fn_ty->a) +
                      ", got " + expr_to_string(arg_r.inferred_type);
        return res;
      }
      res.ok = true;
      res.inferred_type = subst(fn_ty->b, 0U, e->b);
      res.stats = stats;
      return res;
    }

    case ExprKind::Const: {
      auto it = env.consts.find(e->name);
      if (it == env.consts.end()) {
        res.message = "Unknown constant: " + e->name;
        return res;
      }
      res.ok = true;
      res.inferred_type = it->second.type;
      res.stats = stats;
      return res;
    }

    case ExprKind::Ind: {
      auto it = env.inds.find(e->name);
      if (it == env.inds.end()) {
        res.message = "Unknown inductive type: " + e->name;
        return res;
      }
      res.ok = true;
      res.inferred_type = it->second.type;
      res.stats = stats;
      return res;
    }

    case ExprKind::Ctor: {
      auto it = env.inds.find(e->name);
      if (it == env.inds.end()) {
        res.message = "Unknown inductive for constructor: " + e->name;
        return res;
      }
      for (const auto& ctor : it->second.ctors) {
        if (ctor.ctor_index == e->index) {
          res.ok = true;
          res.inferred_type = ctor.type;
          res.stats = stats;
          return res;
        }
      }
      res.message = "Unknown constructor index " + std::to_string(e->index) + " for " + e->name;
      return res;
    }

    case ExprKind::Rec: {
      auto it = env.inds.find(e->name);
      if (it == env.inds.end()) {
        res.message = "Unknown inductive for recursor: " + e->name;
        return res;
      }
      auto rt = it->second.rec_types.find(e->level);
      if (rt == it->second.rec_types.end()) {
        res.message = "Unknown recursor target universe " + std::to_string(e->level) + " for " +
                      e->name;
        return res;
      }
      res.ok = true;
      res.inferred_type = rt->second;
      res.stats = stats;
      return res;
    }
  }
  res.message = "Unhandled expression kind";
  return res;
}

inline TypeCheckResult infer_type(const LeanEnv& env, const ExprPtr& e, const LocalCtx& ctx = {},
                                  std::uint64_t fuel_limit = 10000U) {
  LocalCtx work_ctx = ctx;
  NormStats stats;
  std::uint64_t fuel = fuel_limit;
  TypeCheckResult r = infer_type_impl(env, work_ctx, e, fuel, stats);
  r.stats = stats;
  return r;
}

inline TypeCheckResult typecheck(const LeanEnv& env, const ExprPtr& term,
                                 const ExprPtr& expected_type, const LocalCtx& ctx = {},
                                 std::uint64_t fuel_limit = 10000U) {
  LocalCtx work_ctx = ctx;
  NormStats stats;
  std::uint64_t fuel = fuel_limit;
  TypeCheckResult ty_sort = infer_type_impl(env, work_ctx, expected_type, fuel, stats);
  if (!ty_sort.ok) {
    ty_sort.message = "Expected type is ill-formed: " + ty_sort.message;
    ty_sort.stats = stats;
    return ty_sort;
  }
  ExprPtr s_whnf = whnf(env, ty_sort.inferred_type, fuel, stats);
  if (!s_whnf || s_whnf->kind != ExprKind::Sort) {
    TypeCheckResult bad;
    bad.message = "Expected type does not live in a Sort";
    bad.stats = stats;
    return bad;
  }
  TypeCheckResult term_r = infer_type_impl(env, work_ctx, term, fuel, stats);
  if (!term_r.ok) {
    term_r.stats = stats;
    return term_r;
  }
  if (!def_eq_impl(env, term_r.inferred_type, expected_type, fuel, stats)) {
    TypeCheckResult bad;
    bad.ok = false;
    bad.inferred_type = term_r.inferred_type;
    bad.message = "Type mismatch: inferred " + expr_to_string(term_r.inferred_type) +
                  ", expected " + expr_to_string(expected_type);
    bad.stats = stats;
    return bad;
  }
  term_r.ok = true;
  term_r.stats = stats;
  return term_r;
}

// ============================================================================
// Coupled State Evolution S_t = (G_t, X_t) & Kernel Soundness Guard
// ============================================================================

inline TypeCheckResult admit_inductive(LeanEnv& env, IndDecl ind,
                                       std::uint64_t fuel_limit = 10000U) {
  const std::string ind_name = ind.name;
  TypeCheckResult ty_r = infer_type(env, ind.type, {}, fuel_limit);
  if (!ty_r.ok) {
    env.rejected.push_back({ind_name, "Inductive type ill-formed: " + ty_r.message, env.time_step});
    ++env.rejected_count;
    return ty_r;
  }
  NormStats st;
  std::uint64_t fuel = fuel_limit;
  ExprPtr sort_check = whnf(env, ty_r.inferred_type, fuel, st);
  if (!sort_check || sort_check->kind != ExprKind::Sort) {
    TypeCheckResult bad;
    bad.message = "Inductive type signature does not inhabit a Sort";
    env.rejected.push_back({ind_name, bad.message, env.time_step});
    ++env.rejected_count;
    return bad;
  }

  LeanEnv staged = env;
  staged.inds[ind_name] = ind;
  for (const auto& ctor : ind.ctors) {
    TypeCheckResult cr = infer_type(staged, ctor.type, {}, fuel_limit);
    if (!cr.ok) {
      env.rejected.push_back(
          {ind_name + "." + ctor.name, "Constructor ill-formed: " + cr.message, env.time_step});
      ++env.rejected_count;
      return cr;
    }
  }
  for (const auto& [u_lvl, rtype] : ind.rec_types) {
    TypeCheckResult rr = infer_type(staged, rtype, {}, fuel_limit);
    if (!rr.ok) {
      env.rejected.push_back({ind_name + ".rec." + std::to_string(u_lvl),
                              "Recursor ill-formed: " + rr.message, env.time_step});
      ++env.rejected_count;
      return rr;
    }
  }
  env.inds[ind_name] = std::move(ind);
  env.decl_order.push_back("ind:" + ind_name);
  ++env.time_step;
  ++env.admitted_count;
  TypeCheckResult ok_res;
  ok_res.ok = true;
  ok_res.inferred_type = ty_r.inferred_type;
  ok_res.message = "admitted inductive " + ind_name;
  return ok_res;
}

inline TypeCheckResult admit_decl(LeanEnv& env, ConstDecl decl,
                                  std::uint64_t fuel_limit = 10000U) {
  if (decl.name.empty()) {
    TypeCheckResult bad;
    bad.message = "Declaration name is empty";
    env.rejected.push_back({"<unnamed>", bad.message, env.time_step});
    ++env.rejected_count;
    return bad;
  }
  if (env.consts.count(decl.name) != 0U) {
    TypeCheckResult bad;
    bad.message = "Duplicate constant declaration: " + decl.name;
    env.rejected.push_back({decl.name, bad.message, env.time_step});
    ++env.rejected_count;
    return bad;
  }
  // Always verify declaration type is a valid Sort.
  TypeCheckResult ty_r = infer_type(env, decl.type, {}, fuel_limit);
  if (!ty_r.ok) {
    env.rejected.push_back({decl.name, "Invalid declaration type: " + ty_r.message, env.time_step});
    ++env.rejected_count;
    return ty_r;
  }
  NormStats st;
  std::uint64_t fuel = fuel_limit;
  ExprPtr sort_w = whnf(env, ty_r.inferred_type, fuel, st);
  if (!sort_w || sort_w->kind != ExprKind::Sort) {
    TypeCheckResult bad;
    bad.message = "Declaration type is not a Sort";
    env.rejected.push_back({decl.name, bad.message, env.time_step});
    ++env.rejected_count;
    return bad;
  }

  if (!decl.is_axiom) {
    if (!decl.value) {
      TypeCheckResult bad;
      bad.message = "Non-axiom declaration missing value term";
      env.rejected.push_back({decl.name, bad.message, env.time_step});
      ++env.rejected_count;
      return bad;
    }
    TypeCheckResult chk = typecheck(env, decl.value, decl.type, {}, fuel_limit);
    if (!chk.ok) {
      env.rejected.push_back({decl.name, chk.message, env.time_step});
      ++env.rejected_count;
      return chk;
    }
    const std::string nm = decl.name;
    env.consts[nm] = std::move(decl);
    env.decl_order.push_back("const:" + nm);
    ++env.time_step;
    ++env.admitted_count;
    chk.message = "admitted " + nm;
    return chk;
  }

  const std::string nm = decl.name;
  env.consts[nm] = std::move(decl);
  env.decl_order.push_back("const:" + nm);
  ++env.time_step;
  ++env.admitted_count;
  TypeCheckResult ok_res;
  ok_res.ok = true;
  ok_res.inferred_type = ty_r.inferred_type;
  ok_res.message = "admitted axiom " + nm;
  return ok_res;
}

inline void register_macro(LeanEnv& env, MacroRule rule) {
  rule.introduced_at_step = env.time_step;
  const std::string mname = rule.name;
  env.macros.push_back(std::move(rule));
  env.decl_order.push_back("macro:" + mname);
  ++env.time_step;
}

// Elaborate surface syntax under current evolving macro grammar G_t (latest matching rule wins).
inline std::optional<ExprPtr> elaborate(const LeanEnv& env, const SurfaceExpr& sexpr) {
  if (!sexpr.is_macro) return sexpr.core_expr;
  std::vector<ExprPtr> elab_args;
  elab_args.reserve(sexpr.args.size());
  for (const auto& a : sexpr.args) {
    auto ea = elaborate(env, a);
    if (!ea.has_value()) return std::nullopt;
    elab_args.push_back(std::move(*ea));
  }
  for (std::size_t i = env.macros.size(); i-- > 0U;) {
    const MacroRule& rule = env.macros[i];
    if (rule.pattern_head == sexpr.macro_head && rule.arity == elab_args.size() && rule.expander) {
      return rule.expander(elab_args);
    }
  }
  return std::nullopt;
}

// ============================================================================
// Standard Canonical CIC Prelude (Bool, Nat, Eq, Nat.add, Eq.symm, Eq.trans)
// ============================================================================

inline ExprPtr mk_nat_literal(std::uint32_t n) {
  ExprPtr cur = mk_ctor("Nat", "zero", 0U);
  ExprPtr succ = mk_ctor("Nat", "succ", 1U);
  for (std::uint32_t i = 0U; i < n; ++i) {
    cur = mk_app(succ, std::move(cur));
  }
  return cur;
}

inline std::optional<std::uint32_t> extract_nat_literal(const ExprPtr& e) {
  std::uint32_t count = 0U;
  ExprPtr cur = e;
  while (cur) {
    if (cur->kind == ExprKind::Ctor && cur->name == "Nat" && cur->index == 0U) {
      return count;
    }
    if (cur->kind == ExprKind::App && cur->a && cur->a->kind == ExprKind::Ctor &&
        cur->a->name == "Nat" && cur->a->index == 1U) {
      ++count;
      cur = cur->b;
      continue;
    }
    return std::nullopt;
  }
  return std::nullopt;
}

inline LeanEnv make_standard_prelude_env() {
  LeanEnv env;

  // 1. Inductive Bool : Type 0
  {
    IndDecl b;
    b.name = "Bool";
    b.type = mk_type(0U);
    b.num_params = 0U;
    b.num_indices = 0U;
    ExprPtr B = mk_ind("Bool");
    b.ctors.push_back({"false", 0U, B, 0U});
    b.ctors.push_back({"true", 1U, B, 0U});
    for (std::uint32_t u : {0U, 1U}) {
      // Bool.rec.{u} : (P : Bool -> Sort u) -> P false -> P true -> (x : Bool) -> P x
      ExprPtr rty = mk_pi(
          "P", mk_arrow(B, mk_sort(u)),
          mk_pi("hf", mk_app(mk_var(0U), mk_ctor("Bool", "false", 0U)),
                mk_pi("ht", mk_app(mk_var(1U), mk_ctor("Bool", "true", 1U)),
                      mk_pi("x", B, mk_app(mk_var(3U), mk_var(0U))))));
      b.rec_types[u] = std::move(rty);
    }
    b.rec_rules.push_back({0U, 0U, {}});
    b.rec_rules.push_back({1U, 0U, {}});
    admit_inductive(env, std::move(b));
  }

  // 2. Inductive Nat : Type 0
  {
    IndDecl nat;
    nat.name = "Nat";
    nat.type = mk_type(0U);
    nat.num_params = 0U;
    nat.num_indices = 0U;
    ExprPtr N = mk_ind("Nat");
    ExprPtr zero = mk_ctor("Nat", "zero", 0U);
    ExprPtr succ = mk_ctor("Nat", "succ", 1U);
    nat.ctors.push_back({"zero", 0U, N, 0U});
    nat.ctors.push_back({"succ", 1U, mk_arrow(N, N), 1U});
    for (std::uint32_t u : {0U, 1U}) {
      // Nat.rec.{u} : (P : Nat -> Sort u) -> P zero -> ((n : Nat) -> P n -> P (succ n)) -> (m : Nat) -> P m
      ExprPtr step_ty = mk_pi("n", N,
                              mk_pi("ih", mk_app(mk_var(2U), mk_var(0U)),
                                    mk_app(mk_var(3U), mk_app(succ, mk_var(1U)))));
      ExprPtr rty = mk_pi("P", mk_arrow(N, mk_sort(u)),
                          mk_pi("z", mk_app(mk_var(0U), zero),
                                mk_pi("s", std::move(step_ty),
                                      mk_pi("m", N, mk_app(mk_var(3U), mk_var(0U))))));
      nat.rec_types[u] = std::move(rty);
    }
    nat.rec_rules.push_back({0U, 0U, {}});
    nat.rec_rules.push_back({1U, 1U, {0U}});
    admit_inductive(env, std::move(nat));
  }

  // 3. Inductive Eq : (A : Type 0) -> A -> A -> Prop
  {
    IndDecl eq;
    eq.name = "Eq";
    eq.type = mk_pi("A", mk_type(0U),
                    mk_pi("a", mk_var(0U), mk_pi("b", mk_var(1U), mk_prop())));
    eq.num_params = 2U;
    eq.num_indices = 1U;
    ExprPtr EqInd = mk_ind("Eq");
    // Eq.refl : (A : Type 0) -> (a : A) -> Eq A a a
    ExprPtr refl_ty = mk_pi("A", mk_type(0U),
                            mk_pi("a", mk_var(0U),
                                  mk_apps(EqInd, {mk_var(1U), mk_var(0U), mk_var(0U)})));
    eq.ctors.push_back({"refl", 0U, std::move(refl_ty), 0U});
    for (std::uint32_t u : {0U, 1U}) {
      // Eq.rec.{u} : (A : Type 0) -> (a : A) -> (P : A -> Sort u) -> P a -> (b : A) -> Eq A a b -> P b
      ExprPtr rty = mk_pi(
          "A", mk_type(0U),
          mk_pi("a", mk_var(0U),
                mk_pi("P", mk_pi("x", mk_var(1U), mk_sort(u)),
                      mk_pi("h", mk_app(mk_var(0U), mk_var(1U)),
                            mk_pi("b", mk_var(3U),
                                  mk_pi("e",
                                        mk_apps(EqInd, {mk_var(4U), mk_var(3U), mk_var(0U)}),
                                        mk_app(mk_var(3U), mk_var(1U))))))));
      eq.rec_types[u] = std::move(rty);
    }
    eq.rec_rules.push_back({0U, 0U, {}});
    admit_inductive(env, std::move(eq));
  }

  // 4. Polymorphic identity: id : (A : Type 0) -> A -> A
  {
    ConstDecl id_d;
    id_d.name = "id";
    id_d.type = mk_pi("A", mk_type(0U), mk_pi("x", mk_var(0U), mk_var(1U)));
    id_d.value = mk_lam("A", mk_type(0U), mk_lam("x", mk_var(0U), mk_var(0U)));
    admit_decl(env, std::move(id_d));
  }

  // 5. Nat.add : Nat -> Nat -> Nat defined via Nat.rec.{1}
  {
    ExprPtr N = mk_ind("Nat");
    ExprPtr succ = mk_ctor("Nat", "succ", 1U);
    ExprPtr motive = mk_lam("_", N, N);
    ExprPtr step = mk_lam("_", N, mk_lam("ih", N, mk_app(succ, mk_var(0U))));
    // fun (x : Nat) (y : Nat) => Nat.rec (fun _ => Nat) y (fun _ ih => succ ih) x
    ConstDecl add_d;
    add_d.name = "Nat.add";
    add_d.type = mk_arrow(N, mk_arrow(N, N));
    add_d.value = mk_lam(
        "x", N,
        mk_lam("y", N,
               mk_apps(mk_rec("Nat", 1U), {motive, mk_var(0U), step, mk_var(1U)})));
    admit_decl(env, std::move(add_d));
  }

  // 6. Theorem Eq.symm : (A : Type 0) -> (a b : A) -> Eq A a b -> Eq A b a
  {
    ExprPtr EqInd = mk_ind("Eq");
    ExprPtr refl = mk_ctor("Eq", "refl", 0U);
    ConstDecl symm_d;
    symm_d.name = "Eq.symm";
    symm_d.is_theorem = true;
    symm_d.type = mk_pi(
        "A", mk_type(0U),
        mk_pi("a", mk_var(0U),
              mk_pi("b", mk_var(1U),
                    mk_pi("e", mk_apps(EqInd, {mk_var(2U), mk_var(1U), mk_var(0U)}),
                          mk_apps(EqInd, {mk_var(3U), mk_var(1U), mk_var(2U)})))));
    // Under A(3), a(2), b(1), e(0):
    ExprPtr motive =
        mk_lam("x", mk_var(3U), mk_apps(EqInd, {mk_var(4U), mk_var(0U), mk_var(3U)}));
    ExprPtr base = mk_apps(refl, {mk_var(3U), mk_var(2U)});
    symm_d.value = mk_lam(
        "A", mk_type(0U),
        mk_lam("a", mk_var(0U),
               mk_lam("b", mk_var(1U),
                      mk_lam("e", mk_apps(EqInd, {mk_var(2U), mk_var(1U), mk_var(0U)}),
                             mk_apps(mk_rec("Eq", 0U),
                                     {mk_var(3U), mk_var(2U), motive, base, mk_var(1U),
                                      mk_var(0U)})))));
    admit_decl(env, std::move(symm_d));
  }

  // 7. Theorem Eq.trans : (A : Type 0) -> (a b c : A) -> Eq A a b -> Eq A b c -> Eq A a c
  {
    ExprPtr EqInd = mk_ind("Eq");
    ConstDecl trans_d;
    trans_d.name = "Eq.trans";
    trans_d.is_theorem = true;
    trans_d.type = mk_pi(
        "A", mk_type(0U),
        mk_pi("a", mk_var(0U),
              mk_pi("b", mk_var(1U),
                    mk_pi("c", mk_var(2U),
                          mk_pi("e1", mk_apps(EqInd, {mk_var(3U), mk_var(2U), mk_var(1U)}),
                                mk_pi("e2",
                                      mk_apps(EqInd, {mk_var(4U), mk_var(2U), mk_var(1U)}),
                                      mk_apps(EqInd,
                                              {mk_var(5U), mk_var(4U), mk_var(2U)})))))));
    // Under A(5), a(4), b(3), c(2), e1(1), e2(0):
    ExprPtr motive =
        mk_lam("x", mk_var(5U), mk_apps(EqInd, {mk_var(6U), mk_var(5U), mk_var(0U)}));
    trans_d.value = mk_lam(
        "A", mk_type(0U),
        mk_lam("a", mk_var(0U),
               mk_lam("b", mk_var(1U),
                      mk_lam("c", mk_var(2U),
                             mk_lam("e1",
                                    mk_apps(EqInd, {mk_var(3U), mk_var(2U), mk_var(1U)}),
                                    mk_lam("e2",
                                           mk_apps(EqInd, {mk_var(4U), mk_var(2U), mk_var(1U)}),
                                           mk_apps(mk_rec("Eq", 0U),
                                                   {mk_var(5U), mk_var(3U), motive, mk_var(1U),
                                                    mk_var(2U), mk_var(0U)})))))));
    admit_decl(env, std::move(trans_d));
  }

  // 8. Surface macro: `add(x, y)` -> `Nat.add x y`
  {
    MacroRule m;
    m.name = "infix_add";
    m.pattern_head = "add";
    m.arity = 2U;
    m.expander = [](const std::vector<ExprPtr>& args) -> ExprPtr {
      return mk_apps(mk_const("Nat.add"), {args[0], args[1]});
    };
    m.lean4_syntax_decl = "macro x:term \" + \" y:term : term => `(Nat.add $x $y)";
    register_macro(env, std::move(m));
  }

  return env;
}

// ============================================================================
// Deterministic Lean 4 Source Emitter
// ============================================================================

inline std::string emit_lean4_env(const LeanEnv& env,
                                  const std::string& ns = "PlokeLeanField") {
  std::string out;
  out += "-- Auto-generated deterministic Lean 4 module by ploke::lean_field\n";
  out += "namespace " + ns + "\n\n";

  for (const std::string& tag : env.decl_order) {
    if (tag.rfind("ind:", 0U) == 0U) {
      const std::string name = tag.substr(4U);
      auto it = env.inds.find(name);
      if (it == env.inds.end()) continue;
      const IndDecl& ind = it->second;
      out += "inductive " + ind.name + " : " + expr_to_string(ind.type) + " where\n";
      for (const auto& ctor : ind.ctors) {
        out += "  | " + ctor.name + " : " + expr_to_string(ctor.type) + "\n";
      }
      out += "\n";
    } else if (tag.rfind("const:", 0U) == 0U) {
      const std::string name = tag.substr(6U);
      auto it = env.consts.find(name);
      if (it == env.consts.end()) continue;
      const ConstDecl& c = it->second;
      if (c.is_axiom) {
        out += "axiom " + c.name + " : " + expr_to_string(c.type) + "\n\n";
      } else {
        const std::string kw = c.is_theorem ? "theorem" : "def";
        out += kw + " " + c.name + " : " + expr_to_string(c.type) + " :=\n  " +
               expr_to_string(c.value) + "\n\n";
      }
    } else if (tag.rfind("macro:", 0U) == 0U) {
      const std::string name = tag.substr(6U);
      for (const auto& m : env.macros) {
        if (m.name == name) {
          if (!m.lean4_syntax_decl.empty()) {
            out += m.lean4_syntax_decl + "\n\n";
          } else {
            out += "-- macro " + m.name + " (head=" + m.pattern_head + ", arity=" +
                   std::to_string(m.arity) + ")\n\n";
          }
          break;
        }
      }
    }
  }

  out += "end " + ns + "\n";
  return out;
}

}  // namespace ploke::lean_field
