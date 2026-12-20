// mutation_match_harness.cpp — fuzz determinístico do matcher/unificador.
// Executado por tools/mutation_match.py. Invariantes de SOUNDNESS validadas
// por comparador AC INDEPENDENTE (nunca por unify/equivalent de produção —
// ver docs/EXPRESSION_MATCHER_TEST_SUITE.md §3.2). Contadores POR PROPRIEDADE.
// Gerações incluem funções customizadas (f/g, identidade própria) e Lambda.
#include "internal/pattern_match.hpp"

#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/core/constants.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/core/format.hpp>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

// PRNG local por caso (seed derivada de base+índice; seed 0 remapeada).
std::uint64_t mix64(std::uint64_t x) {
  x += 0x9e3779b97f4a7c15ULL;
  x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
  x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
  return x ^ (x >> 31);
}
struct Rng {
  std::uint64_t state;
  explicit Rng(std::uint64_t seed) : state(mix64(seed == 0 ? 1 : seed)) {}
  std::uint64_t next() {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
  }
  int pick(int n) { return static_cast<int>(next() % static_cast<std::uint64_t>(n)); }
  bool coin(double p) { return static_cast<double>(next() % 1000) / 1000.0 < p; }
};

// --- comparador AC INDEPENDENTE (não usa unify/match/equivalent/simplify) ---
// Chave estrutural total: tag + payload + filhos (Add/Mul achatados e
// ordenados por chave; demais operadores em ordem). Duplicatas preservadas.
std::string struct_key(const Expression& expr) {
  switch (expr.type()) {
    case NodeType::Rational: {
      const Rational r = expr.rational_value();
      return "num(" + r.numerator().to_decimal() + "/" + r.denominator().to_decimal() + ")";
    }
    case NodeType::Symbol: return "sym(" + std::string(expr.symbol_identity().text()) + ")";
    case NodeType::Constant: return "const(" + std::string(expr.symbol_identity().text()) + ")";
    case NodeType::Add:
    case NodeType::Mul: {
      std::vector<std::string> kids;
      std::vector<Expression> worklist{expr};
      while (!worklist.empty()) {
        const Expression cur = worklist.back();
        worklist.pop_back();
        if (cur.type() == expr.type() && !cur.args().empty()) {
          const std::vector<Expression> args = cur.args();
          worklist.insert(worklist.end(), args.begin(), args.end());
        } else {
          kids.push_back(struct_key(cur));
        }
      }
      std::sort(kids.begin(), kids.end());
      std::string out = expr.type() == NodeType::Add ? "add(" : "mul(";
      for (std::size_t i = 0; i < kids.size(); ++i) {
        if (i) out += ",";
        out += kids[i];
      }
      return out + ")";
    }
    case NodeType::Pow:
      return "pow(" + struct_key(expr.args()[0]) + "," + struct_key(expr.args()[1]) + ")";
    case NodeType::Fn:
      if (is_custom_function(expr))
        return "custom(" + std::string(custom_function_name(expr).text()) + "," +
               [&] {
                 std::string s;
                 for (const Expression& a : expr.args()) s += struct_key(a) + ",";
                 return s;
               }() + ")";
      return "fn(" + std::string(fn_kind_name(expr.fn_kind())) + "," +
             [&] {
               std::string s;
               for (const Expression& a : expr.args()) s += struct_key(a) + ",";
               return s;
             }() + ")";
    case NodeType::Lambda: {
      std::string out = "lambda(";
      for (const Expression& a : expr.args()) out += struct_key(a) + ",";
      return out + ")";
    }
    default:
      return "other(" + std::to_string(static_cast<int>(expr.type())) + "," +
             [&] {
               std::string s;
               for (const Expression& a : expr.args()) s += struct_key(a) + ",";
               return s;
             }() + ")";
  }
}
bool ac_equal_independent(const Expression& a, const Expression& b) {
  return struct_key(a) == struct_key(b);
}

// --- geradores (fuel respeitado; Lambda consome profundidade) ---
Expression gen_expr(Rng& rng, int depth);
Expression gen_leaf(Rng& rng) {
  switch (rng.pick(8)) {
    case 0: return number(rng.pick(7) - 3);
    case 1: return rational(rng.pick(4) + 1, rng.pick(3) + 1);
    case 2: return symbol(rng.pick(4) == 0 ? "x" : rng.pick(2) == 0 ? "y" : "k");
    case 3: return pi();
    case 4: return euler();
    case 5: return imaginary_unit();
    case 6: return number(rng.pick(3) + 1);
    default: return rational(1, 2);
  }
}
Expression gen_expr(Rng& rng, int depth) {
  if (depth <= 0 || rng.coin(0.35)) return gen_leaf(rng);
  switch (rng.pick(7)) {
    case 0: {
      const int n = 2 + rng.pick(3);
      std::vector<Expression> kids;
      for (int i = 0; i < n; ++i) kids.push_back(gen_expr(rng, depth - 1));
      return make_add(kids);
    }
    case 1: {
      const int n = 2 + rng.pick(3);
      std::vector<Expression> kids;
      for (int i = 0; i < n; ++i) kids.push_back(gen_expr(rng, depth - 1));
      return make_mul(kids);
    }
    case 2: {
      const Expression base = gen_expr(rng, depth - 1);
      const long long e = static_cast<long long>(rng.pick(5)) - 2;
      return make_pow(base, number(e));
    }
    case 3: {
      const FnKind kinds[] = {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::Exp,
                              FnKind::Log, FnKind::ArcSin};
      const Expression arg = gen_expr(rng, depth - 1);
      return make_fn(kinds[rng.pick(6)], {arg});
    }
    case 4: {  // função customizada: identidade própria (f ≠ g)
      const Expression arg = gen_expr(rng, depth - 1);
      return custom_function(Identifier(rng.pick(2) == 0 ? "f" : "g"), {arg});
    }
    case 5: {  // Lambda consome profundidade (corpo gerado com depth-1)
      const Expression body = gen_expr(rng, depth - 1);
      return lambda({symbol("t").symbol_identity()}, body);
    }
    default: {
      const Expression base = gen_expr(rng, depth - 1);
      const long long num = static_cast<long long>(rng.pick(3)) + 1;
      return make_pow(base, rational(num, 2));
    }
  }
}

TermPattern gen_pattern(Rng& rng, int depth);
TermPattern gen_pattern_leaf(Rng& rng) {
  switch (rng.pick(5)) {
    case 0: return TermPattern::var(rng.pick(3) == 0 ? "u" : rng.pick(2) == 0 ? "v" : "w");
    case 1: return TermPattern::rational(Rational{rng.pick(5) - 2});
    case 2: return TermPattern::symbol(rng.pick(3) == 0 ? "x" : rng.pick(2) == 0 ? "y" : "k");
    case 3: return TermPattern::constant(rng.pick(2) == 0 ? "pi" : "i");
    default: return TermPattern::rational(Rational{2});
  }
}
TermPattern gen_pattern(Rng& rng, int depth) {
  if (depth <= 0 || rng.coin(0.35)) return gen_pattern_leaf(rng);
  switch (rng.pick(7)) {
    case 0: {
      const int n = 2 + rng.pick(2);
      std::vector<TermPattern> kids;
      for (int i = 0; i < n; ++i) kids.push_back(gen_pattern(rng, depth - 1));
      return TermPattern::add(kids);
    }
    case 1: {
      const int n = 2 + rng.pick(2);
      std::vector<TermPattern> kids;
      for (int i = 0; i < n; ++i) kids.push_back(gen_pattern(rng, depth - 1));
      return TermPattern::mul(kids);
    }
    case 2: {
      const TermPattern base = gen_pattern(rng, depth - 1);
      const long long e = static_cast<long long>(rng.pick(4)) - 1;
      return TermPattern::pow(base, TermPattern::rational(Rational{e}));
    }
    case 3: {
      const FnKind kinds[] = {FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::Exp, FnKind::Log};
      const TermPattern arg = gen_pattern(rng, depth - 1);
      return TermPattern::fn(kinds[rng.pick(5)], {arg});
    }
    case 4: {  // função customizada no padrão: deve casar por identidade de nome
      const TermPattern arg = gen_pattern(rng, depth - 1);
      return TermPattern::custom(rng.pick(2) == 0 ? "f" : "g", {arg});
    }
    case 5:
      return TermPattern::fn_var(rng.pick(2) == 0 ? "F" : "G", {gen_pattern(rng, depth - 1)});
    default: return TermPattern::var("u");
  }
}

struct Counters {
  long long planned = 0, attempted = 0, passed = 0, failed = 0;
  void check(bool ok, const char* prop) {
    ++attempted;
    if (ok) ++passed;
    else { ++failed; std::cerr << "FALHOU [" << prop << "]\n"; }
  }
};

Expression sq(FnKind kind, const Expression& arg) {
  return make_pow(make_fn(kind, {arg}), number(2));
}

TermPattern pythagorean() {
  return TermPattern::add({
      TermPattern::pow(TermPattern::fn(FnKind::Sin, {TermPattern::var("u")}),
                       TermPattern::rational(Rational{2})),
      TermPattern::pow(TermPattern::fn(FnKind::Cos, {TermPattern::var("u")}),
                       TermPattern::rational(Rational{2}))});
}

bool unify2(const Expression& a, const Expression& b) {
  Unifier u;
  return unify_expressions(a, b, u);
}

// NEGATIVOS fixos: pares que NUNCA podem unificar/casar.
void test_negatives(Counters& c) {
  c.check(!unify2(sin(symbol("x")), cos(symbol("x"))), "neg.sin_cos");
  c.check(!unify2(symbol("x"), symbol("y")), "neg.symbols");
  c.check(!unify2(number(1), number(2)), "neg.nums");
  c.check(!unify2(pi(), euler()), "neg.pi_e");
  c.check(!unify2(make_pow(symbol("x"), number(2)), make_pow(symbol("x"), number(3))), "neg.pow");
  c.check(!unify2(custom_function(Identifier("f"), {symbol("x")}),
                  custom_function(Identifier("g"), {symbol("x")})), "neg.custom_identity");
  c.check(!unify2(custom_function(Identifier("f"), {symbol("x")}),
                  custom_function(Identifier("f"), {symbol("y")})), "neg.custom_arg");
  c.check(!unify2(make_add({sq(FnKind::Sin, symbol("k")), sq(FnKind::Cos, symbol("j"))}),
                  make_add({sq(FnKind::Sin, symbol("k")), sq(FnKind::Cos, symbol("k"))})),
          "neg.arg_consistency");
  c.check(!unify2(lambda({symbol("t").symbol_identity()}, symbol("t")),
                  lambda({symbol("t").symbol_identity()}, make_add({symbol("t"), number(1)}))),
          "neg.lambda_body");
  c.check(!unify2(rational(1, 2), make_mul({number(1), make_pow(number(2), number(-1))})),
          "neg.rational_vs_product");
  PatternBindings b;
  c.check(!match_pattern(TermPattern::add({TermPattern::var("u"), TermPattern::var("u")}),
                         make_add({symbol("x"), symbol("y")}), b), "neg.var_repeated");
  PatternBindings b2;
  c.check(!match_pattern(TermPattern::add({TermPattern::var("a"), TermPattern::var("b"),
                                           TermPattern::var("c"), TermPattern::var("d"),
                                           TermPattern::var("e")}),
                         make_add({symbol("x"), symbol("y"), symbol("z"), symbol("k"),
                                   number(1)}),
                         b2),
          "neg.pattern_arity_cap");
  // Consistência de Var entre funções distintas: g(u)+f(u) vs g(4)+f(b).
  PatternBindings b3;
  c.check(!match_pattern(TermPattern::add(
               {TermPattern::custom("g", {TermPattern::var("u")}),
                TermPattern::custom("f", {TermPattern::var("u")})}),
           make_add({custom_function(Identifier("g"), {number(4)}),
                     custom_function(Identifier("f"), {symbol("b")})}),
           b3),
          "neg.var_across_functions");
}

void test_fixed_positives(Counters& c) {
  PatternBindings b;
  c.check(match_pattern(TermPattern::var("u"), symbol("x"), b) &&
              expr_equal(*b.find("u"), symbol("x")),
          "pos.var_binds");
  PatternBindings b2;
  c.check(match_pattern(TermPattern::add({TermPattern::var("u"), TermPattern::var("v")}),
                        make_add({symbol("x"), symbol("y")}), b2), "pos.ac_two_vars");
  PatternBindings b3;
  c.check(match_pattern(pythagorean(),
                        make_add({sq(FnKind::Cos, number(2)), sq(FnKind::Sin, number(2))}), b3),
          "pos.pythagorean_commuted");
  Unifier u;
  c.check(unify_expressions(make_add({symbol("x"), make_add({symbol("y"), symbol("z")})}),
                            make_add({symbol("z"), make_add({symbol("x"), symbol("y")})}), u),
          "pos.associativity");
  Unifier u2;
  c.check(unify_canonical(make_add({symbol("x"), symbol("y")}),
                          make_mul({number(-1), make_mul({number(-1),
                                                         make_add({symbol("x"), symbol("y")})})}),
                          u2),
          "pos.canonical_double_negation");
}

}  // namespace

int main(int argc, char** argv) {
  const std::uint64_t seed_base = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1337;
  const long long cases = argc > 2 ? std::strtoll(argv[2], nullptr, 10) : 2000;
  if (cases <= 0) { std::cerr << "cases deve ser > 0\n"; return 2; }
  Counters c;
  test_negatives(c);
  test_fixed_positives(c);
  for (long long iter = 0; iter < cases; ++iter) {
    Rng rng(mix64(seed_base ^ mix64(static_cast<std::uint64_t>(iter))));
    const Expression a = gen_expr(rng, 3);
    const Expression b = gen_expr(rng, 3);
    const TermPattern pat = gen_pattern(rng, 3);

    { Unifier u; c.check(unify_expressions(a, a, u), "identity"); }

    {
      Unifier u_ab, u_ba;
      const bool ab = unify_expressions(a, b, u_ab);
      const bool ba = unify_expressions(b, a, u_ba);
      c.check(ab == ba, "symmetry");
      if (ab) {
        const auto ia = instantiate_term(lift(a), u_ab);
        const auto ib = instantiate_term(lift(b), u_ab);
        c.check(ia.has_value() && ib.has_value() && ac_equal_independent(*ia, *ib),
                "soundness_ac_independent");
      }
    }

    {
      Unifier u;
      if (unify_canonical(a, b, u))
        c.check(ac_equal_independent(expand(simplify(a)), expand(simplify(b))),
                "canonical_soundness");
    }

    {
      Unifier u;
      c.check(!unify(pattern_to_term(TermPattern::var("u")),
                     pattern_to_term(TermPattern::add(
                         {TermPattern::var("u"), TermPattern::rational(Rational{1})})),
                     u),
              "occurs_check");
    }

    {
      PatternBindings bindings;
      if (match_pattern(pat, a, bindings)) {
        const auto inst = instantiate(pat, bindings);
        c.check(inst.has_value(), "instantiate_bindings");
        if (inst) {
          PatternBindings b2;
          c.check(match_pattern(pat, *inst, b2), "instantiated_rematches");
        }
      }
    }

    {
      // Lambda é tratado como folha opaca pelos oráculos (spec §5.4): uma
      // re-associação DENTRO do corpo é sólida mas não provável por eles.
      bool has_lambda = false;
      std::vector<Expression> stack{a};
      while (!stack.empty()) {
        const Expression cur = stack.back();
        stack.pop_back();
        if (cur.type() == NodeType::Lambda) has_lambda = true;
        for (const Expression& kid : cur.args()) stack.push_back(kid);
      }
      if (auto rw_opt = rewrite_first(pat, pat, a); rw_opt && !has_lambda) {
        const auto& rw = *rw_opt;
        Unifier u;
        const bool ok = unify_expressions(rw, a, u) || equivalent(rw, a) ||
                        expr_equal(expand(rw), expand(a));
        if (!ok)
          std::cerr << "  caso iter=" << iter << " a=" << format(a) << " rw=" << format(rw)
                    << "\n";
        c.check(ok, "rewrite_identity_ac");
      }
    }

    {
      if (auto rw = rewrite_first(pythagorean(), TermPattern::rational(Rational{1}), a))
        c.check(ac_equal_independent(expand(*rw), expand(a)), "rewrite_pythagorean_ac");
    }
  }
  std::cout << "mutation_match: " << c.passed << " PASS, " << c.failed << " FAIL (seed="
            << (argc > 1 ? argv[1] : "1337") << ", casos=" << cases << ")\n";
  return c.failed == 0 ? 0 : 1;
}
