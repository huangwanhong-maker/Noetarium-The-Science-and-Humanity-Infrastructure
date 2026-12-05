// Neuron programs: a small language of fixed-point arithmetic in which a neuron engine's work is written, read by morphe's BNF
// reader, typed, interpreted bit-exactly, and priced by the operations it performs (the design's §6.2).
//
// A PROGRAM declares registers in four roles, each with a format sQm.n, uQm.n or bool:
//
//   state   kept by the neuron from step to step, read at the start and written at the end
//   param   given by the neuron's profile, read only
//   input   given by the core each step (the accumulated synaptic input), read only
//   local   values within one execution
//
// and then a sequence of assignments `x <- e [rounding, overflow];` to state registers, locals and the output `spike` (bool).
// Assignments are sequential: a name read after an assignment has the value assigned. Expressions are evaluated EXACTLY, on raw
// integers with a number of fraction bits fixed by the formats alone (a sum aligns its operands, a product adds their fraction
// bits, x >> k and x << k move the point without loss), and rounding happens only where the program says: at an assignment to
// a numeric register (by the modes written after it, floor and saturate when none are), and at `fit(e, format, rounding,
// overflow)`. So a program's arithmetic is a sequence of exact operations punctuated by declared roundings, which is what a
// datapath with wide internal wires and narrow registers does, and what morphe's exact rationals reproduce in the checks.
//
//   program lif_delta_q {
//     state v : s8.12, r : u4;
//     param alpha : u0.16, theta : s8.12, v_reset : s8.12, t_ref : u4;
//     input a : s16.12;
//     v <- r > 0 ? v_reset : v * alpha + a [nearest_even, saturate];
//     spike <- v >= theta;
//     v <- spike ? v_reset : v;
//     r <- spike ? t_ref : (r > 0 ? r - 1 : 0);
//   }
//
// Operators, loosest first: c ? a : b; ||; &&; comparisons (>= <= == != > <); + and −; *, >> k, << k; unary − and !. Functions:
// fit(e, format[, rounding, overflow]), min(a, b), max(a, b), rand(format) (a draw of the machine's generator, uniform over the
// format's raw values). Numbers are written in decimal and must be dyadic (0.375, not 0.1), so that every literal is exact.
// Rounding is floor, toward_zero, nearest_even or stochastic (by the machine's draws); overflow is wrap or saturate.
//
// TYPES are checked when the program is read: a name is declared once and read only where it has a value (a local after its
// first assignment), params and inputs are never assigned, booleans and numbers are not mixed, a condition is boolean.
//
// COST. A program has no loops and evaluates both arms of every choice, as a datapath does, so the operations one execution
// performs are fixed by its text: additions (with subtractions and negations), multiplications, shifts, comparisons, selections
// (min and max are a comparison and a selection), logic, roundings (each `fit`, and each numeric assignment whose expression's
// fraction bits are more than the register's or whose range, by interval analysis of its operands, could leave it) and draws. `cost` counts them once, when the program is
// read, and the core's ledger multiplies them by the number of executions.
//
// DRAWS. Stochastic rounding and rand() take 64 bits each from a source the caller gives (the machine's counter-based generator,
// keyed by neuron and step), in a fixed order: the order of evaluation, operands left to right before their operation. A program
// takes at most 64 draws per execution.

#pragma once

#include <computer_engineering/arithmetic/fixed.hpp>

#include <morphe/formal/bnf.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace computer_engineering::neuromorphic {

namespace ar = computer_engineering::arithmetic;

inline constexpr std::string_view program_grammar = R"BNF(
program     ::= _ "program" _sp name _ "{" _ ( _part _ )* "}" _ ;
_           ::= ( [ \t\n\r] | _c )* ;
_sp         ::= ( [ \t\n\r] | _c )+ ;
_c          ::= "#" [^\n]* ;
name        ::= [A-Za-z_] [A-Za-z0-9_]* ;
_part       ::= declaration | statement ;
declaration ::= role _sp register ( _ "," _ register )* _ ";" ;
role        ::= "state" | "param" | "input" | "local" ;
register    ::= name _ ":" _ type ;
type        ::= "bool" | format ;
format      ::= [su] [0-9]+ ( "." [0-9]+ )? ;
statement   ::= target _ "<-" _ _expr ( _ modes )? _ ";" ;
target      ::= name ;
modes       ::= "[" _ rounding _ "," _ overflow _ "]" ;
rounding    ::= "floor" | "toward_zero" | "nearest_even" | "stochastic" ;
overflow    ::= "wrap" | "saturate" ;
_expr       ::= select | _or ;
select      ::= _or _ "?" _ _expr _ ":" _ _expr ;
_or         ::= lor | _and ;
lor         ::= _or _ "||" _ _and ;
_and        ::= land | _cmp ;
land        ::= _and _ "&&" _ _cmp ;
_cmp        ::= compare | _sum ;
compare     ::= _sum _ cop _ _sum ;
cop         ::= ">=" | "<=" | "==" | "!=" | ">" | "<" ;
_sum        ::= add | sub | _term ;
add         ::= _sum _ "+" _ _term ;
sub         ::= _sum _ "-" _ _term ;
_term       ::= mul | shr | shl | _unary ;
mul         ::= _term _ "*" _ _unary ;
shr         ::= _term _ ">>" _ count ;
shl         ::= _term _ "<<" _ count ;
count       ::= [0-9]+ ;
_unary      ::= neg | lnot | _primary ;
neg         ::= "-" _ _unary ;
lnot        ::= "!" _ _unary ;
_primary    ::= number | ref | fit | minimum | maximum | rand | "(" _ _expr _ ")" ;
number      ::= [0-9]+ ( "." [0-9]+ )? ;
ref         ::= name ;
fit         ::= "fit" _ "(" _ _expr _ "," _ format ( _ "," _ rounding _ "," _ overflow )? _ ")" ;
minimum     ::= "min" _ "(" _ _expr _ "," _ _expr _ ")" ;
maximum     ::= "max" _ "(" _ _expr _ "," _ _expr _ ")" ;
rand        ::= "rand" _ "(" _ format _ ")" ;
)BNF";

enum class Role { state, param, input, local };

struct Register {
  std::string name;
  Role role = Role::state;
  bool boolean = false;
  ar::Format format;  // when not boolean
};

// The operations of one execution, by kind.
struct Cost {
  std::uint32_t add = 0, mul = 0, shift = 0, compare = 0, select = 0, logic = 0, round = 0, draw = 0;
  std::uint32_t total() const { return add + mul + shift + compare + select + logic + round + draw; }
  // The action names a core's ledger counts them under.
  static constexpr std::array<const char*, 8> actions{"np add", "np mul", "np shift", "np compare", "np select", "np logic", "np round", "np draw"};
  std::array<std::uint32_t, 8> counts() const { return {add, mul, shift, compare, select, logic, round, draw}; }
};

// A refusal when a program is read: its line and column, and why.
struct ProgramError : std::invalid_argument {
  using std::invalid_argument::invalid_argument;
};

class Program {
 public:
  enum class Op : std::uint8_t { number, ref, add, sub, neg, mul, shr, shl, compare, land, lor, lnot, select, fit, min, max, rand };
  enum class Cmp : std::uint8_t { ge, le, eq, ne, gt, lt };

  struct Node {
    Op op = Op::number;
    bool boolean = false;
    int frac = 0;          // fraction bits of the value (numbers)
    ar::Wide value = 0;    // a literal's raw value at frac
    ar::Wide lo = 0, hi = 0;  // the values it can take, raw at frac (interval analysis; clamped at ±2^124)
    int reg = -1;          // a ref's register
    int a = -1, b = -1, c = -1;
    int shift = 0;
    Cmp cmp = Cmp::ge;
    ar::Format format;     // fit, rand
    ar::Rounding rounding = ar::Rounding::floor;
    ar::Overflow overflow = ar::Overflow::saturate;
    bool toward_zero = false;
  };
  struct Statement {
    int target = -1;  // a register, or −1 for spike
    int expr = -1;
    ar::Rounding rounding = ar::Rounding::floor;
    bool toward_zero = false;
    ar::Overflow overflow = ar::Overflow::saturate;
    bool rounds = false;  // whether the assignment rescales or may overflow
    std::size_t line = 0;
  };

  const std::string& name() const { return name_; }
  const std::vector<Register>& registers() const { return registers_; }
  const std::vector<Statement>& statements() const { return statements_; }
  const std::vector<Node>& nodes() const { return nodes_; }
  const Cost& cost() const { return cost_; }
  const std::string& text() const { return text_; }

  // Registers of one role, in the order declared, as indices into registers().
  std::vector<int> of(Role r) const {
    std::vector<int> out;
    for (std::size_t i = 0; i < registers_.size(); i++)
      if (registers_[i].role == r) out.push_back(static_cast<int>(i));
    return out;
  }
  int find(std::string_view n) const {
    for (std::size_t i = 0; i < registers_.size(); i++)
      if (registers_[i].name == n) return static_cast<int>(i);
    return -1;
  }
  bool assigns_spike() const { return assigns_spike_; }

  static Program read(std::string_view text);

 private:
  friend class Reader;
  std::string name_, text_;
  std::vector<Register> registers_;
  std::vector<Statement> statements_;
  std::vector<Node> nodes_;
  Cost cost_;
  bool assigns_spike_ = false;
};

namespace detail_program {

inline const morphe::formal::Bnf& grammar() {
  static const morphe::formal::Bnf g = morphe::formal::compile_bnf(program_grammar);
  return g;
}

inline ar::Wide bit(int k) { return static_cast<ar::Wide>(1) << k; }

// A decimal number as a dyadic rational raw / 2^frac, or a refusal when it is not dyadic.
inline std::pair<ar::Wide, int> dyadic(const std::string& text) {
  const auto dot = text.find('.');
  const std::string whole = text.substr(0, dot), part = dot == std::string::npos ? "" : text.substr(dot + 1);
  if (whole.size() + part.size() > 30) throw std::invalid_argument("a number of at most 30 digits");
  ar::Wide num = 0;
  for (char ch : whole + part) num = num * 10 + (ch - '0');
  int k = static_cast<int>(part.size());  // num / 10^k = num / (2^k 5^k)
  ar::Wide five = 1;
  for (int i = 0; i < k; i++) five *= 5;
  if (num % five != 0) throw std::invalid_argument("the number " + text + " is not dyadic (a finite binary fraction), so no format holds it exactly");
  num /= five;
  int frac = k;
  while (frac > 0 && (num & 1) == 0) num >>= 1, frac--;
  return {num, frac};
}

inline ar::Rounding rounding_of(const std::string& t, bool& toward_zero) {
  toward_zero = t == "toward_zero";
  if (t == "floor" || t == "toward_zero") return ar::Rounding::floor;
  if (t == "nearest_even") return ar::Rounding::nearest_even;
  return ar::Rounding::stochastic;
}

}  // namespace detail_program

class Reader {
 public:
  explicit Reader(std::string_view text) : text_(text) {}

  Program run() {
    const auto parsed = detail_program::grammar().parse(text_);
    if (!parsed.accepted) throw ProgramError("computer_engineering::neuromorphic::Program: " + parsed.error);
    const auto& root = parsed.tree;
    p_.text_ = std::string(text_);
    p_.name_ = root.child("name")->text;
    for (const auto& part : root.children) {
      if (part.name == "declaration") declaration(part);
      if (part.name == "statement") statement(part);
    }
    if (p_.cost_.draw > 64) fail(root, "a program takes at most 64 draws in one execution");
    return std::move(p_);
  }

 private:
  using Node = Program::Node;
  using Op = Program::Op;

  [[noreturn]] void fail(const morphe::formal::ParseNode& at, const std::string& why) const {
    std::size_t line = 1, col = 1;
    for (std::size_t i = 0; i < at.begin && i < text_.size(); i++) {
      if (text_[i] == '\n') line++, col = 1;
      else col++;
    }
    throw ProgramError("computer_engineering::neuromorphic::Program \"" + p_.name_ + "\": line " + std::to_string(line) + ", column " + std::to_string(col) + ": " + why);
  }

  ar::Format format(const morphe::formal::ParseNode& n) const {
    try {
      return ar::Format::parse(n.text);
    } catch (const std::invalid_argument& e) {
      fail(n, e.what());
    }
  }

  void declaration(const morphe::formal::ParseNode& d) {
    const std::string role = d.child("role")->text;
    const Role r = role == "state" ? Role::state : role == "param" ? Role::param : role == "input" ? Role::input : Role::local;
    for (const auto* reg : d.all("register")) {
      Register x;
      x.name = reg->child("name")->text;
      x.role = r;
      if (x.name == "spike") fail(*reg, "\"spike\" is the program's output and is not declared");
      if (p_.find(x.name) >= 0) fail(*reg, "\"" + x.name + "\" is declared twice");
      const auto* t = reg->child("type");
      if (t->text == "bool") x.boolean = true;
      else x.format = format(*t->child("format"));
      p_.registers_.push_back(x);
      assigned_.push_back(r != Role::local);
    }
  }

  static constexpr ar::Wide cap = static_cast<ar::Wide>(1) << 124;
  static ar::Wide clamp(ar::Wide v) { return v > cap ? cap : v < -cap ? -cap : v; }
  static ar::Wide lift(ar::Wide v, int k) {  // v · 2^k, clamped
    for (int i = 0; i < k; i++) {
      v = clamp(v * 2);
      if (v == cap || v == -cap) break;
    }
    return v;
  }
  static ar::Wide times(ar::Wide a, ar::Wide b) {
    const double approx = static_cast<double>(a) * static_cast<double>(b);
    if (approx >= 0x1p124) return cap;
    if (approx <= -0x1p124) return -cap;
    return a * b;
  }
  // The range of a node: what its operands' ranges allow.
  void range(Node& x) {
    auto L = [&](int i) { return lift(at(i).lo, x.frac - at(i).frac); };
    auto H = [&](int i) { return lift(at(i).hi, x.frac - at(i).frac); };
    switch (x.op) {
      case Op::number: x.lo = x.hi = x.value; break;
      case Op::ref:
        if (x.boolean) x.lo = 0, x.hi = 1;
        else {
          const auto& f = p_.registers_[static_cast<std::size_t>(x.reg)].format;
          x.lo = f.min_raw(), x.hi = f.max_raw();
        }
        break;
      case Op::add: x.lo = clamp(L(x.a) + L(x.b)), x.hi = clamp(H(x.a) + H(x.b)); break;
      case Op::sub: x.lo = clamp(L(x.a) - H(x.b)), x.hi = clamp(H(x.a) - L(x.b)); break;
      case Op::neg: x.lo = -at(x.a).hi, x.hi = -at(x.a).lo; break;
      case Op::mul: {
        const ar::Wide c[4] = {times(at(x.a).lo, at(x.b).lo), times(at(x.a).lo, at(x.b).hi), times(at(x.a).hi, at(x.b).lo), times(at(x.a).hi, at(x.b).hi)};
        x.lo = std::min({c[0], c[1], c[2], c[3]}), x.hi = std::max({c[0], c[1], c[2], c[3]});
        break;
      }
      case Op::shr: x.lo = at(x.a).lo, x.hi = at(x.a).hi; break;
      case Op::shl: x.lo = lift(at(x.a).lo, x.shift), x.hi = lift(at(x.a).hi, x.shift); break;
      case Op::select:
        if (x.boolean) x.lo = 0, x.hi = 1;
        else x.lo = std::min(L(x.a), L(x.b)), x.hi = std::max(H(x.a), H(x.b));
        break;
      case Op::min: x.lo = std::min(L(x.a), L(x.b)), x.hi = std::min(H(x.a), H(x.b)); break;
      case Op::max: x.lo = std::max(L(x.a), L(x.b)), x.hi = std::max(H(x.a), H(x.b)); break;
      case Op::fit:
      case Op::rand: x.lo = x.format.min_raw(), x.hi = x.format.max_raw(); break;
      default: x.lo = 0, x.hi = 1; break;  // conditions
    }
  }

  int push(Node n) {
    range(n);
    p_.nodes_.push_back(n);
    return static_cast<int>(p_.nodes_.size()) - 1;
  }
  const Node& at(int i) const { return p_.nodes_[static_cast<std::size_t>(i)]; }

  int numeric(const morphe::formal::ParseNode& n) {
    const int i = expr(n);
    if (at(i).boolean) fail(n, "a number is wanted here, and \"" + n.text + "\" is a condition");
    return i;
  }
  int condition(const morphe::formal::ParseNode& n) {
    const int i = expr(n);
    if (!at(i).boolean) fail(n, "a condition is wanted here, and \"" + n.text + "\" is a number");
    return i;
  }
  void bound(const morphe::formal::ParseNode& n, int frac) const {
    if (frac > 100) fail(n, "an expression with more than 100 fraction bits");
  }

  int expr(const morphe::formal::ParseNode& n) {
    Node x;
    auto& cost = p_.cost_;
    const auto& kids = n.children;
    if (n.name == "number") {
      try {
        const auto [v, f] = detail_program::dyadic(n.text);
        x.op = Op::number, x.value = v, x.frac = f;
      } catch (const std::invalid_argument& e) {
        fail(n, e.what());
      }
      return push(x);
    }
    if (n.name == "ref") {
      const std::string name = n.text;
      if (name == "spike") {
        if (!spike_assigned_) fail(n, "\"spike\" is read before it is assigned");
        x.op = Op::ref, x.reg = -1, x.boolean = true;
        return push(x);
      }
      const int r = p_.find(name);
      if (r < 0) fail(n, "\"" + name + "\" is not declared");
      if (!assigned_[static_cast<std::size_t>(r)]) fail(n, "the local \"" + name + "\" is read before it is assigned");
      const auto& reg = p_.registers_[static_cast<std::size_t>(r)];
      x.op = Op::ref, x.reg = r, x.boolean = reg.boolean, x.frac = reg.boolean ? 0 : reg.format.fraction;
      return push(x);
    }
    if (n.name == "add" || n.name == "sub") {
      x.op = n.name == "add" ? Op::add : Op::sub;
      x.a = numeric(kids[0]), x.b = numeric(kids[1]);
      x.frac = std::max(at(x.a).frac, at(x.b).frac);
      cost.add++;
      return push(x);
    }
    if (n.name == "mul") {
      x.op = Op::mul, x.a = numeric(kids[0]), x.b = numeric(kids[1]);
      x.frac = at(x.a).frac + at(x.b).frac;
      bound(n, x.frac);
      cost.mul++;
      return push(x);
    }
    if (n.name == "shr" || n.name == "shl") {
      x.op = n.name == "shr" ? Op::shr : Op::shl;
      x.a = numeric(kids[0]);
      x.shift = std::stoi(n.child("count")->text);
      if (x.shift > 62) fail(n, "a shift of at most 62");
      x.frac = at(x.a).frac + (x.op == Op::shr ? x.shift : 0);
      bound(n, x.frac);
      cost.shift++;
      return push(x);
    }
    if (n.name == "neg") {
      x.op = Op::neg, x.a = numeric(kids[0]), x.frac = at(x.a).frac;
      cost.add++;
      return push(x);
    }
    if (n.name == "lnot") {
      x.op = Op::lnot, x.a = condition(kids[0]), x.boolean = true;
      cost.logic++;
      return push(x);
    }
    if (n.name == "land" || n.name == "lor") {
      x.op = n.name == "land" ? Op::land : Op::lor;
      x.a = condition(kids[0]), x.b = condition(kids[1]), x.boolean = true;
      cost.logic++;
      return push(x);
    }
    if (n.name == "compare") {
      x.op = Op::compare;
      x.a = numeric(kids[0]);
      const std::string c = kids[1].text;
      x.b = numeric(kids[2]);
      x.cmp = c == ">=" ? Program::Cmp::ge : c == "<=" ? Program::Cmp::le : c == "==" ? Program::Cmp::eq : c == "!=" ? Program::Cmp::ne : c == ">" ? Program::Cmp::gt : Program::Cmp::lt;
      x.boolean = true;
      x.frac = std::max(at(x.a).frac, at(x.b).frac);
      cost.compare++;
      return push(x);
    }
    if (n.name == "select") {
      x.op = Op::select;
      x.c = condition(kids[0]);
      x.a = expr(kids[1]), x.b = expr(kids[2]);
      if (at(x.a).boolean != at(x.b).boolean) fail(n, "the two arms of a choice are a number and a condition");
      x.boolean = at(x.a).boolean;
      x.frac = std::max(at(x.a).frac, at(x.b).frac);
      cost.select++;
      return push(x);
    }
    if (n.name == "minimum" || n.name == "maximum") {
      x.op = n.name == "minimum" ? Op::min : Op::max;
      x.a = numeric(kids[0]), x.b = numeric(kids[1]);
      x.frac = std::max(at(x.a).frac, at(x.b).frac);
      cost.compare++, cost.select++;
      return push(x);
    }
    if (n.name == "fit") {
      x.op = Op::fit;
      x.a = numeric(kids[0]);
      x.format = format(kids[1]);
      x.frac = x.format.fraction;
      if (const auto* r = n.child("rounding")) x.rounding = detail_program::rounding_of(r->text, x.toward_zero);
      if (const auto* o = n.child("overflow")) x.overflow = o->text == "wrap" ? ar::Overflow::wrap : ar::Overflow::saturate;
      if (x.rounding == ar::Rounding::stochastic && at(x.a).frac > x.frac) cost.draw++;
      cost.round++;
      return push(x);
    }
    if (n.name == "rand") {
      x.op = Op::rand;
      x.format = format(kids[0]);
      x.frac = x.format.fraction;
      cost.draw++;
      return push(x);
    }
    fail(n, "an expression of an unknown form (" + n.name + ")");
  }

  void statement(const morphe::formal::ParseNode& s) {
    Program::Statement st;
    const std::string target = s.child("target")->text;
    const auto& e = s.children[1];
    st.line = 1;
    for (std::size_t i = 0; i < s.begin && i < text_.size(); i++)
      if (text_[i] == '\n') st.line++;
    if (target == "spike") {
      st.target = -1;
      st.expr = condition(e);
      spike_assigned_ = true;
      p_.assigns_spike_ = true;
    } else {
      const int r = p_.find(target);
      if (r < 0) fail(s, "\"" + target + "\" is not declared");
      const auto& reg = p_.registers_[static_cast<std::size_t>(r)];
      if (reg.role == Role::param || reg.role == Role::input) fail(s, "\"" + target + "\" is a" + std::string(reg.role == Role::param ? " param" : "n input") + " and is never assigned");
      st.target = r;
      st.expr = reg.boolean ? condition(e) : numeric(e);
      if (!reg.boolean) {
        if (const auto* m = s.child("modes")) {
          st.rounding = detail_program::rounding_of(m->child("rounding")->text, st.toward_zero);
          st.overflow = m->child("overflow")->text == "wrap" ? ar::Overflow::wrap : ar::Overflow::saturate;
        }
        // Whether the assignment rounds or may overflow: when the expression has more fraction bits than the register, or when its
        // range (interval analysis, conservative) is not within the register's.
        const Node& x = at(st.expr);
        bool fits = x.frac <= reg.format.fraction;
        if (fits) {
          const ar::Wide lo = lift(x.lo, reg.format.fraction - x.frac), hi = lift(x.hi, reg.format.fraction - x.frac);
          fits = lo >= reg.format.min_raw() && hi <= reg.format.max_raw();
        }
        st.rounds = !fits;
        if (st.rounds) {
          p_.cost_.round++;
          if (st.rounding == ar::Rounding::stochastic && x.frac > reg.format.fraction) p_.cost_.draw++;
        }
      } else if (s.child("modes")) {
        fail(s, "a condition is assigned without rounding or overflow");
      }
      assigned_[static_cast<std::size_t>(r)] = true;
    }
    p_.statements_.push_back(st);
  }

  std::string_view text_;
  Program p_;
  std::vector<bool> assigned_;
  bool spike_assigned_ = false;
};

inline Program Program::read(std::string_view text) { return Reader(text).run(); }

// A source of the machine's draws: 64 bits each time it is asked.
struct Draws {
  virtual ~Draws() = default;
  virtual std::uint64_t next() = 0;
};

// One execution of a program on one neuron. `values` holds every register's raw value (state, params and inputs given; locals
// overwritten), in the program's order of registers; state registers end with their new values. Returns whether the neuron
// spiked. Overflows are counted in `flags`.
class Interpreter {
 public:
  explicit Interpreter(const Program& p) : p_(p) {}

  bool run(std::span<std::int64_t> values, Draws* draws, ar::Flags& flags) {
    if (values.size() != p_.registers().size()) throw std::invalid_argument("computer_engineering::neuromorphic::Interpreter: a value for every register");
    values_ = values;
    draws_ = draws;
    flags_ = &flags;
    spike_ = false;
    for (const auto& st : p_.statements()) {
      const ar::Wide v = eval(st.expr);
      if (st.target < 0) {
        spike_ = v != 0;
        continue;
      }
      const auto& reg = p_.registers()[static_cast<std::size_t>(st.target)];
      if (reg.boolean) {
        values[static_cast<std::size_t>(st.target)] = v != 0;
        continue;
      }
      const int f = p_.nodes()[static_cast<std::size_t>(st.expr)].frac;
      values[static_cast<std::size_t>(st.target)] = round_to(v, f, reg.format, st.rounding, st.toward_zero, st.overflow);
    }
    return spike_;
  }

 private:
  using Op = Program::Op;
  static constexpr ar::Wide limit = static_cast<ar::Wide>(1) << 120;

  std::uint64_t draw() {
    if (!draws_) throw std::logic_error("computer_engineering::neuromorphic::Interpreter: the program \"" + p_.name() + "\" draws, and no source of draws was given");
    return draws_->next();
  }

  std::int64_t round_to(ar::Wide v, int from, const ar::Format& to, ar::Rounding r, bool toward_zero, ar::Overflow o) {
    const int s = from - to.fraction;
    ar::Wide q;
    if (toward_zero && s > 0 && v < 0) q = -ar::shift_round(-v, s, ar::Rounding::floor);
    else q = ar::shift_round(v, s, r, r == ar::Rounding::stochastic && s > 0 ? draw() : 0);
    return ar::fit(q, to, o, *flags_);
  }

  static ar::Wide align(ar::Wide v, int from, int to) { return v * (static_cast<ar::Wide>(1) << (to - from)); }

  ar::Wide checked(ar::Wide v) const {
    if (v >= limit || v <= -limit) throw std::overflow_error("computer_engineering::neuromorphic::Interpreter: an intermediate of the program \"" + p_.name() + "\" passed 2^120");
    return v;
  }

  ar::Wide eval(int i) {
    const auto& n = p_.nodes()[static_cast<std::size_t>(i)];
    switch (n.op) {
      case Op::number: return n.value;
      case Op::ref: return n.reg < 0 ? static_cast<ar::Wide>(spike_) : static_cast<ar::Wide>(values_[static_cast<std::size_t>(n.reg)]);
      case Op::add:
      case Op::sub: {
        const auto& A = p_.nodes()[static_cast<std::size_t>(n.a)];
        const auto& B = p_.nodes()[static_cast<std::size_t>(n.b)];
        const ar::Wide a = align(eval(n.a), A.frac, n.frac), b = align(eval(n.b), B.frac, n.frac);
        return checked(n.op == Op::add ? a + b : a - b);
      }
      case Op::neg: return -eval(n.a);
      case Op::mul: {
        const ar::Wide a = eval(n.a), b = eval(n.b);
        const double approx = static_cast<double>(a) * static_cast<double>(b);
        if (approx >= 0x1p120 || approx <= -0x1p120) checked(limit);
        return a * b;
      }
      case Op::shr: return eval(n.a);
      case Op::shl: return checked(eval(n.a) * (static_cast<ar::Wide>(1) << n.shift));
      case Op::compare: {
        const auto& A = p_.nodes()[static_cast<std::size_t>(n.a)];
        const auto& B = p_.nodes()[static_cast<std::size_t>(n.b)];
        const ar::Wide a = align(eval(n.a), A.frac, n.frac), b = align(eval(n.b), B.frac, n.frac);
        switch (n.cmp) {
          case Program::Cmp::ge: return a >= b;
          case Program::Cmp::le: return a <= b;
          case Program::Cmp::eq: return a == b;
          case Program::Cmp::ne: return a != b;
          case Program::Cmp::gt: return a > b;
          case Program::Cmp::lt: return a < b;
        }
        return 0;
      }
      case Op::land: {
        const ar::Wide a = eval(n.a), b = eval(n.b);  // both evaluated, as in a datapath (draws stay in order)
        return a && b;
      }
      case Op::lor: {
        const ar::Wide a = eval(n.a), b = eval(n.b);
        return a || b;
      }
      case Op::lnot: return !eval(n.a);
      case Op::select: {
        const ar::Wide c = eval(n.c);
        const auto& A = p_.nodes()[static_cast<std::size_t>(n.a)];
        const auto& B = p_.nodes()[static_cast<std::size_t>(n.b)];
        const ar::Wide a = eval(n.a), b = eval(n.b);
        if (n.boolean) return c ? a : b;
        return c ? align(a, A.frac, n.frac) : align(b, B.frac, n.frac);
      }
      case Op::min:
      case Op::max: {
        const auto& A = p_.nodes()[static_cast<std::size_t>(n.a)];
        const auto& B = p_.nodes()[static_cast<std::size_t>(n.b)];
        const ar::Wide a = align(eval(n.a), A.frac, n.frac), b = align(eval(n.b), B.frac, n.frac);
        return n.op == Op::min ? std::min(a, b) : std::max(a, b);
      }
      case Op::fit: {
        const auto& A = p_.nodes()[static_cast<std::size_t>(n.a)];
        return round_to(eval(n.a), A.frac, n.format, n.rounding, n.toward_zero, n.overflow);
      }
      case Op::rand: {
        // A format holds 2^width raw values: the top width bits of the draw, uniform exactly.
        const std::uint64_t k = draw() >> (64 - n.format.width());
        return static_cast<ar::Wide>(n.format.min_raw()) + static_cast<ar::Wide>(k);
      }
    }
    return 0;
  }

  const Program& p_;
  std::span<std::int64_t> values_;
  Draws* draws_ = nullptr;
  ar::Flags* flags_ = nullptr;
  bool spike_ = false;
};

}  // namespace computer_engineering::neuromorphic
