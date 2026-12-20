// pattern_match_test.cpp — UNIFICAÇÃO de termos com metavariáveis (internal).
// Cobertura extensa: Var consistente, comutatividade (sin+cos == cos+sin),
// associatividade (add(x,add(y,z)) == add(z,add(x,y))), occurs-check, variáveis
// dos DOIS lados, canonicalização (x+y vs -(-x-y)), subconjunto em Add de 3+
// termos, templates, e o exemplo do dono: sqrt(1+cos^2(2k)+sin^2(2k))/2.
#include "harness.hpp"

#include "internal/pattern_match.hpp"

#include <symmath/algebra/simplify.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

TermPattern sin_sq(const std::string& u) {
  return TermPattern::pow(TermPattern::fn(FnKind::Sin, {TermPattern::var(u)}),
                          TermPattern::rational(Rational{2}));
}
TermPattern cos_sq(const std::string& u) {
  return TermPattern::pow(TermPattern::fn(FnKind::Cos, {TermPattern::var(u)}),
                          TermPattern::rational(Rational{2}));
}
TermPattern pythagorean() { return TermPattern::add({sin_sq("u"), cos_sq("u")}); }

Expression sq(FnKind kind, const Expression& arg) {
  return make_pow(make_fn(kind, {arg}), number(2));
}

void test_var_consistency() {
  PatternBindings b;
  check(match_pattern(TermPattern::var("u"), symbol("x"), b) && b.find("u") != nullptr &&
            expr_equal(*b.find("u"), symbol("x")),
        "Var liga qualquer subexpressão");
  PatternBindings b2;
  check(match_pattern(TermPattern::add({TermPattern::var("u"), TermPattern::var("u")}),
                      make_add({symbol("x"), symbol("x")}), b2),
        "Var repetida casa quando as subexpressões são iguais");
  PatternBindings b3;
  check(!match_pattern(TermPattern::add({TermPattern::var("u"), TermPattern::var("u")}),
                       make_add({symbol("x"), symbol("y")}), b3),
        "Var repetida NÃO casa subexpressões diferentes");
}

void test_commutativity() {
  // sin + cos == cos + sin (comutatividade de Add).
  Unifier u;
  check(unify_expressions(make_add({sin(symbol("x")), cos(symbol("x"))}),
                          make_add({cos(symbol("x")), sin(symbol("x"))}), u),
        "unify(sin(x)+cos(x), cos(x)+sin(x)) — comutatividade");
  PatternBindings b;
  check(match_pattern(pythagorean(),
                      make_add({sq(FnKind::Cos, symbol("k") * number(2)),
                                sq(FnKind::Sin, symbol("k") * number(2))}),
                      b),
        "sin²(u)+cos²(u) casa cos²(2k)+sin²(2k) (ordem trocada)");
  const Expression* bound = b.find("u");
  check(bound != nullptr && expr_equal(*bound, symbol("k") * number(2)), "u liga 2k");
}

void test_associativity() {
  // add(x, add(y,z)) == add(z, add(x,y)) (associatividade + comutatividade).
  Unifier u;
  check(unify_expressions(make_add({symbol("x"), make_add({symbol("y"), symbol("z")})}),
                          make_add({symbol("z"), make_add({symbol("x"), symbol("y")})}), u),
        "unify(add(x,add(y,z)), add(z,add(x,y))) — associatividade");
  Unifier u2;
  check(unify_expressions(make_mul({number(2), make_mul({symbol("x"), symbol("y")})}),
                          make_mul({symbol("y"), make_mul({number(2), symbol("x")})}), u2),
        "unify(mul(2,mul(x,y)), mul(y,mul(2,x))) — Mul associativo/comutativo");
  // Padrão contra forma aninhada: achatamento do matcher. A ligação é
  // POSICIONAL (AC): as três variáveis ligam a {x,y,z} como conjunto.
  PatternBindings b;
  check(match_pattern(TermPattern::add({TermPattern::var("a"), TermPattern::var("b"),
                                        TermPattern::var("c")}),
                      make_add({symbol("z"), make_add({symbol("x"), symbol("y")})}), b),
        "padrão add(a,b,c) casa add(z,add(x,y)) achatado");
  bool conjunto_ok = b.find("a") && b.find("b") && b.find("c");
  if (conjunto_ok) {
    std::vector<Expression> ligados{*b.find("a"), *b.find("b"), *b.find("c")};
    conjunto_ok = expr_equal(ligados[0], symbol("x")) || expr_equal(ligados[0], symbol("y")) ||
                  expr_equal(ligados[0], symbol("z"));
    std::sort(ligados.begin(), ligados.end(),
              [](const Expression& l, const Expression& r) { return structural_less(l, r); });
    conjunto_ok = conjunto_ok && expr_equal(ligados[0], symbol("x")) &&
                  expr_equal(ligados[1], symbol("y")) && expr_equal(ligados[2], symbol("z"));
  }
  check(conjunto_ok, "ligações cobrem {x,y,z} como conjunto");
}

void test_canonical_equality() {
  // x+y == -(-x-y): sintaticamente diferentes, canonicamente iguais (expand).
  Unifier u;
  check(!unify_expressions(make_add({symbol("x"), symbol("y")}),
                           make_mul({number(-1), make_mul({number(-1),
                                                            make_add({symbol("x"), symbol("y")})})}),
                           u),
        "unify sintético NÃO casa x+y com -(-x-y) (sem canonicalização)");
  Unifier u2;
  check(unify_canonical(make_add({symbol("x"), symbol("y")}),
                        make_mul({number(-1), make_mul({number(-1),
                                                        make_add({symbol("x"), symbol("y")})})}),
                        u2),
        "unify_canonical casa x+y com -(-x-y) (expand distribui o sinal)");
  Unifier u3;
  check(unify_canonical(make_mul({number(-1), make_add({symbol("x"), symbol("y")})}),
                        make_add({make_mul({number(-1), symbol("x")}),
                                  make_mul({number(-1), symbol("y")})}),
                        u3),
        "unify_canonical casa -(x+y) com -x-y");
}

void test_occurs_check_and_both_sides() {
  // occurs-check: u não liga a termo que contém a própria Var u (metavariável,
  // não o símbolo de domínio 'u').
  Unifier u;
  check(!unify(pattern_to_term(TermPattern::var("u")),
               pattern_to_term(TermPattern::add({TermPattern::var("u"),
                                                 TermPattern::rational(Rational{1})})),
               u),
        "occurs-check: u -> u+1 proibido");
  // Variáveis dos DOIS lados: unify(add(u,v), add(a,b)) casa (liga u<->a, v<->b
  // ou a cadeia equivalente) sem erro.
  Unifier u2;
  const Term left = pattern_to_term(
      TermPattern::add({TermPattern::var("u"), TermPattern::var("v")}));
  const Term right = pattern_to_term(
      TermPattern::add({TermPattern::var("a"), TermPattern::var("b")}));
  check(unify(left, right, u2), "unify de dois padrões com variáveis dos dois lados");
}

void test_rejects() {
  PatternBindings b;
  check(!match_pattern(pythagorean(),
                       make_add({sq(FnKind::Sin, symbol("k")), sq(FnKind::Cos, symbol("j"))}),
                       b),
        "sin²(k)+cos²(j) não casa (u inconsistente)");
  PatternBindings b2;
  check(!match_pattern(TermPattern::pow(TermPattern::var("x"), TermPattern::rational(Rational{2})),
                       make_pow(symbol("x"), number(3)), b2),
        "Pow(x,2) não casa x^3 (expoente exato)");
  PatternBindings b3;
  check(!match_pattern(TermPattern::fn(FnKind::Sin, {TermPattern::var("u")}), cos(symbol("x")),
                       b3),
        "Sin(u) não casa Cos(x)");
  PatternBindings b4;
  check(!match_pattern(pythagorean(), make_add({sq(FnKind::Sin, symbol("k"))}), b4),
        "padrão de 2 filhos não casa Add de 1 filho");
}

void test_subset_inside_larger_add() {
  // Conjunto: padrão de 2 filhos dentro de Add de 4 termos, ordem embaralhada.
  PatternBindings b;
  std::vector<bool> consumed;
  check(match_pattern(pythagorean(),
                      make_add({number(1), symbol("w"), sq(FnKind::Sin, symbol("k") * number(2)),
                                sq(FnKind::Cos, symbol("k") * number(2))}),
                      b, &consumed),
        "sin²+cos² acha-se dentro de Add de 4 termos");
  check(consumed.size() == 4 && consumed[2] && consumed[3] && !consumed[0] && !consumed[1],
        "consumed marca os dois filhos do par (achate preserva ordem)");
}

void test_rewrite_first_example() {
  // sqrt(1+cos^2(2k)+sin^2(2k))/2: o matcher acha o par dentro do Add de 3 termos.
  const Expression expr = make_mul({
      make_pow(make_add({number(1), sq(FnKind::Cos, symbol("k") * number(2)),
                         sq(FnKind::Sin, symbol("k") * number(2))}),
               rational(1, 2)),
      rational(1, 2)});
  const auto rewritten = rewrite_first(pythagorean(), TermPattern::rational(Rational{1}), expr);
  check(rewritten.has_value(), "rewrite_first acha sin²+cos² dentro do Add de 3 termos");
  check(rewritten.has_value() &&
            expr_equal(simplify(*rewritten),
                       make_mul({make_pow(number(2), rational(1, 2)), rational(1, 2)})),
        "sqrt(1+cos^2(2k)+sin^2(2k))/2 simplifica para sqrt(2)/2 via matcher");
}

void test_rewrite_template_and_nested() {
  // Troca de fatores: mul(a, b) -> mul(b, a) na primeira ocorrência.
  const auto rewritten = rewrite_first(
      TermPattern::mul({TermPattern::var("a"), TermPattern::var("b")}),
      TermPattern::mul({TermPattern::var("b"), TermPattern::var("a")}),
      make_mul({symbol("a"), symbol("b")}));
  check(rewritten.has_value() &&
            expr_equal(*rewritten, make_mul({symbol("b"), symbol("a")})),
        "template instancia ligações (troca de fatores)");
  // Reescreve dentro de argumento de Fn (bottom-up).
  const auto nested = rewrite_first(
      TermPattern::add({TermPattern::var("u"), TermPattern::rational(Rational{0})}),
      TermPattern::var("u"), sin(make_add({symbol("x"), number(0)})));
  check(nested.has_value() && expr_equal(*nested, sin(symbol("x"))),
        "rewrite_first desce em argumentos de Fn");
  check(!rewrite_first(TermPattern::mul({TermPattern::var("a"), TermPattern::var("a")}),
                       TermPattern::rational(Rational{0}),
                       make_mul({symbol("a"), symbol("b")}))
             .has_value(),
        "sem ocorrência devolve nullopt");
}

bool unify2(const Expression& a, const Expression& b) {
  Unifier u;
  return unify_expressions(a, b, u);
}

void test_negative_matches() {
  // Falsos positivos são o defeito grave: estes pares NUNCA podem casar.
  check(!unify2(sin(symbol("x")), cos(symbol("x"))), "neg: sin(x) vs cos(x)");
  check(!unify2(symbol("x"), symbol("y")), "neg: x vs y");
  check(!unify2(number(1), number(2)), "neg: 1 vs 2");
  check(!unify2(pi(), euler()), "neg: pi vs e");
  check(!unify2(make_pow(symbol("x"), number(2)), make_pow(symbol("x"), number(3))),
        "neg: x^2 vs x^3");
  check(!unify2(custom_function(Identifier("f"), {symbol("x")}),
                custom_function(Identifier("g"), {symbol("x")})),
        "neg: f(x) vs g(x) — identidade customizada difere");
  check(!unify2(custom_function(Identifier("f"), {symbol("x")}),
                custom_function(Identifier("f"), {symbol("y")})),
        "neg: f(x) vs f(y)");
  check(!unify2(make_add({sq(FnKind::Sin, symbol("k")), sq(FnKind::Cos, symbol("j"))}),
                make_add({sq(FnKind::Sin, symbol("k")), sq(FnKind::Cos, symbol("k"))})),
        "neg: sin²(k)+cos²(j) vs sin²(k)+cos²(k) — argumento inconsistente");
  check(!unify2(lambda({symbol("t").symbol_identity()}, symbol("t")),
                lambda({symbol("t").symbol_identity()},
                       make_add({symbol("t"), number(1)}))),
        "neg: lambda(t,t) vs lambda(t,t+1)");
  check(!unify2(rational(1, 2),
                make_mul({number(1), make_pow(number(2), number(-1))})),
        "neg: 1/2 vs 1*2^(-1) — sintático, sem canonicalização");
}

void test_ac_backtracking_requires_rollback() {
  // A13: Add(f(u), f(v), g(u)) contra Add(f(a), f(b), g(b)): a primeira
  // atribuição (u->a, v->b) falha em g(u) vs g(b); o backtracking só
  // encontra u->b, v->a se os bindings do ramo falho forem DESFEITOS.
  const TermPattern pat = TermPattern::add({
      TermPattern::custom("f", {TermPattern::var("u")}),
      TermPattern::custom("f", {TermPattern::var("v")}),
      TermPattern::custom("g", {TermPattern::var("u")})});
  const Expression expr = make_add({custom_function(Identifier("f"), {symbol("a")}),
                                    custom_function(Identifier("f"), {symbol("b")}),
                                    custom_function(Identifier("g"), {symbol("b")})});
  PatternBindings b;
  check(match_pattern(pat, expr, b) && expr_equal(*b.find("u"), symbol("b")) &&
            expr_equal(*b.find("v"), symbol("a")),
        "A13: backtracking com rollback encontra u->b, v->a");
  PatternBindings b2;
  check(!match_pattern(pat,
                       make_add({custom_function(Identifier("f"), {symbol("a")}),
                                 custom_function(Identifier("f"), {symbol("b")}),
                                 custom_function(Identifier("g"), {symbol("c")})}),
                       b2),
        "A14: Add(f(u),f(v),g(u)) não casa Add(f(a),f(b),g(c))");
}

void test_var_consistency_across_functions() {
  // g(u)+f(u) contra g(4)+f(b): u->4 na primeira ocorrência; a segunda
  // recusa b != 4 (consistência de binding — falso positivo clássico).
  const TermPattern pat = TermPattern::add({
      TermPattern::custom("g", {TermPattern::var("u")}),
      TermPattern::custom("f", {TermPattern::var("u")})});
  const Expression ok_expr = make_add({custom_function(Identifier("g"), {number(4)}),
                                       custom_function(Identifier("f"), {number(4)})});
  PatternBindings b;
  check(match_pattern(pat, ok_expr, b) && b.find("u") != nullptr &&
            expr_equal(*b.find("u"), number(4)),
        "g(u)+f(u) casa g(4)+f(4) com u->4");
  PatternBindings b2;
  check(!match_pattern(pat,
                       make_add({custom_function(Identifier("g"), {number(4)}),
                                 custom_function(Identifier("f"), {symbol("b")})}),
                       b2),
        "g(u)+f(u) NÃO casa g(4)+f(b) (u já ligado a 4)");
  Unifier u;
  check(!unify(lift(make_add({custom_function(Identifier("g"), {number(4)}),
                              custom_function(Identifier("f"), {symbol("b")})})),
               pattern_to_term(pat), u),
        "unify simétrico também recusa g(4)+f(b)");
}

void test_canonical_forces_dissimilar_forms() {
  // g(4x)+f(x) == g(x+3x)+f(cos(0)*x): só unifica após canonicalização
  // (coleta x+3x->4x e cos(0)->1). Unify sintático recusa.
  const Expression lhs = make_add({
      custom_function(Identifier("g"), {number(4) * symbol("x")}),
      custom_function(Identifier("f"), {symbol("x")})});
  const Expression rhs = make_add({
      custom_function(Identifier("g"),
                      {make_add({symbol("x"), number(3) * symbol("x")})}),
      custom_function(Identifier("f"), {make_mul({cos(number(0)), symbol("x")})})});
  Unifier u;
  check(!unify_expressions(lhs, rhs, u), "g(4x)+f(x) vs g(x+3x)+f(cos(0)*x): sintático recusa");
  Unifier u2;
  check(unify_canonical(lhs, rhs, u2),
        "g(4x)+f(x) unifica com g(x+3x)+f(cos(0)*x) após canonicalização");
}

void test_powers() {
  // Casamento positivo: base e expoente ligam independentemente.
  PatternBindings b1;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
                      make_pow(symbol("x"), number(2)), b1) &&
            expr_equal(*b1.find("u"), symbol("x")),
        "Pow(u,2) casa x^2 (u->x)");
  PatternBindings b2;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::var("v")),
                      make_pow(symbol("x"), number(3)), b2) &&
            expr_equal(*b2.find("u"), symbol("x")) &&
            expr_equal(*b2.find("v"), number(3)),
        "Pow(u,v) casa x^3 (u->x, v->3)");
  PatternBindings b3;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
                      make_pow(make_add({symbol("x"), symbol("y")}), number(2)), b3) &&
            expr_equal(*b3.find("u"), make_add({symbol("x"), symbol("y")})),
        "Pow(u,2) casa (x+y)^2");
  PatternBindings b4;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::var("u")),
                      make_pow(symbol("x"), symbol("x")), b4),
        "Pow(u,u) casa x^x (consistente)");
  PatternBindings b5;
  check(match_pattern(TermPattern::pow(TermPattern::rational(Rational{2}), TermPattern::var("u")),
                      make_pow(number(2), number(3)), b5) &&
            expr_equal(*b5.find("u"), number(3)),
        "Pow(2,u) casa 2^3 (u->3)");
  PatternBindings b6;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{-1})),
                      make_pow(symbol("x"), number(-1)), b6),
        "Pow(u,-1) casa x^(-1) (expoente negativo)");
  PatternBindings b7;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{1, 2})),
                      make_pow(symbol("x"), rational(1, 2)), b7),
        "Pow(u,1/2) casa x^(1/2) (expoente racional)");
  PatternBindings b8;
  check(match_pattern(TermPattern::pow(TermPattern::pow(TermPattern::var("u"),
                                                        TermPattern::rational(Rational{2})),
                                      TermPattern::rational(Rational{3})),
                      make_pow(make_pow(symbol("x"), number(2)), number(3)), b8),
        "torre Pow(Pow(u,2),3) casa (x^2)^3");
  // Negativos: expoente, base, consistência, Pow != Mul.
  PatternBindings n1;
  check(!match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::var("u")),
                       make_pow(number(2), number(3)), n1),
        "neg: Pow(u,u) não casa 2^3 (u seria 2 e 3)");
  PatternBindings n2;
  check(!match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{1, 2})),
                       make_pow(symbol("x"), rational(2, 3)), n2),
        "neg: Pow(u,1/2) não casa x^(2/3)");
  PatternBindings n3;
  check(!match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
                       make_mul({symbol("u"), symbol("u")}), n3),
        "neg: Pow(u,2) não casa u*u (Pow != Mul)");
  PatternBindings n4;
  check(!match_pattern(TermPattern::pow(TermPattern::pow(TermPattern::var("u"),
                                                        TermPattern::rational(Rational{2})),
                                      TermPattern::rational(Rational{3})),
                       make_pow(make_pow(symbol("x"), number(2)), number(2)), n4),
        "neg: torre (u^2)^3 não casa (x^2)^2 (expoente externo)");
  // Unificação dos dois lados.
  Unifier u1;
  check(unify(pattern_to_term(TermPattern::pow(TermPattern::var("u"),
                                               TermPattern::rational(Rational{2}))),
               lift(make_pow(symbol("x"), number(2))), u1),
        "unify(Pow(u,2), x^2)");
  Unifier u2;
  check(unify(pattern_to_term(TermPattern::pow(TermPattern::var("u"), TermPattern::var("v"))),
               lift(make_pow(symbol("x"), number(2))), u2),
        "unify(Pow(u,v), x^2) liga u->x, v->2");
  // Rewrite: x^2 -> x*x e x^1 -> x.
  const auto sq = rewrite_first(TermPattern::pow(TermPattern::var("u"),
                                                 TermPattern::rational(Rational{2})),
                                TermPattern::mul({TermPattern::var("u"), TermPattern::var("u")}),
                                make_pow(symbol("x"), number(2)));
  check(sq.has_value() && expr_equal(*sq, make_mul({symbol("x"), symbol("x")})),
        "rewrite Pow(u,2) -> Mul(u,u): x^2 vira x*x");
  const auto one = rewrite_first(TermPattern::pow(TermPattern::var("u"),
                                                  TermPattern::rational(Rational{1})),
                                 TermPattern::var("u"), make_pow(symbol("x"), number(1)));
  check(one.has_value() && expr_equal(*one, symbol("x")), "rewrite Pow(u,1) -> u");
  // Canônico: 1^u e x^0 valem 1 após simplify+expand.
  Unifier u3;
  check(unify_canonical(make_pow(number(1), symbol("u")), number(1), u3),
        "unify_canonical(1^u, 1)");
  Unifier u4;
  check(!unify_canonical(make_pow(symbol("x"), number(0)), number(1), u4),
        "unify_canonical(x^0, 1) recusa: x^0 indeterminado sem nonzero(x) (DEC-09)");
}

void test_deep_nesting() {
  // Termos de match no FUNDO da AST (profundidade 4-6), não só no topo.
  const TermPattern pyth = pythagorean();
  // exp(sin(2 * (sin^2(k) + cos^2(k)))): o par pirágórico está a 3 níveis.
  const Expression deep = make_fn(FnKind::Exp,
                                  {make_fn(FnKind::Sin,
                                           {number(2) * make_add({sq(FnKind::Sin, symbol("k")),
                                                                  sq(FnKind::Cos, symbol("k"))})})});
  const auto rw = rewrite_first(pyth, TermPattern::rational(Rational{1}), deep);
  check(rw.has_value() && equivalent(*rw, deep),
        "rewrite encontra sin²+cos² a 3 níveis de profundidade");
  // Torre Pow(Pow(Pow(...))) com padrão no fundo.
  const Expression tower = make_pow(make_pow(make_pow(sq(FnKind::Sin, symbol("k")), number(2)), number(3)), number(4));
  const auto rw2 = rewrite_first(
      TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
      TermPattern::mul({TermPattern::var("u"), TermPattern::var("u")}), tower);
  check(rw2.has_value() && equivalent(*rw2, tower),
        "rewrite Pow(u,2)->Mul(u,u) no fundo de torre Pow³");
  // Unify com estruturas profundas aninhadas (Mul dentro de Pow dentro de Fn).
  Unifier u;
  check(unify_expressions(
            make_fn(FnKind::Sin, {make_pow(make_mul({symbol("x"), symbol("y")}), number(2))}),
            make_fn(FnKind::Sin, {make_pow(make_mul({symbol("y"), symbol("x")}), number(2))}), u),
        "unify profundo: sin((x*y)^2) == sin((y*x)^2) (AC dentro de Pow/Fn)");
  // match_pattern com Var ligada a subexpressão profunda.
  PatternBindings b;
  check(match_pattern(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
                      make_pow(make_fn(FnKind::Exp, {make_add({symbol("x"), number(1)})}), number(2)), b) &&
            expr_equal(*b.find("u"), make_fn(FnKind::Exp, {make_add({symbol("x"), number(1)})})),
        "Var liga subexpressão profunda exp(x+1)");
  // Bottom-up: todos os filhos que casam são reescritos (traversal esquerda->direita).
  const auto first = rewrite_first(
      TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
      TermPattern::mul({TermPattern::var("u"), TermPattern::var("u")}),
      make_add({make_pow(symbol("a"), number(2)), make_pow(symbol("b"), number(2))}));
  check(first.has_value() &&
            expr_equal(*first, make_add({make_mul({symbol("a"), symbol("a")}),
                                         make_mul({symbol("b"), symbol("b")})})),
        "rewrite_first reescreve todos os filhos que casam (bottom-up)");
}

void test_fn_var() {
  // F(x)*g(x) contra Sin(x)*Cos(8)*Sqrt(x): com x COMPARTILHADO, só
  // [Sin(x), Sqrt(x)] casa — Cos(8) quebra a consistência de x.
  const Expression target = make_mul({sin(symbol("x")), cos(number(8)),
                                      exp(symbol("x"))});
  const TermPattern shared = TermPattern::mul({
      TermPattern::fn_var("F", {TermPattern::var("x")}),
      TermPattern::fn_var("g", {TermPattern::var("x")})});
  const auto shared_matches = match_all(shared, target);
  check(shared_matches.size() == 1, "F(x)*g(x) vs Sin(x)*Cos(8)*Sqrt(x): 1 match (x compartilhado)");
  // Com argumentos INDEPENDENTES (a, b): os 3 pares de filhos distintos.
  const TermPattern independent = TermPattern::mul({
      TermPattern::fn_var("F", {TermPattern::var("a")}),
      TermPattern::fn_var("g", {TermPattern::var("b")})});
  const auto independent_matches = match_all(independent, target);
  check(independent_matches.size() == 3,
        "F(a)*g(b) vs Sin(x)*Cos(8)*Sqrt(x): 3 matches (pares de filhos)");
  // FnVar liga Custom também; contra não-Fn recusa.
  PatternBindings b;
  check(match_pattern(TermPattern::fn_var("F", {TermPattern::var("u")}),
                      custom_function(Identifier("f"), {symbol("x")}), b) &&
            expr_equal(*b.find("u"), symbol("x")),
        "FnVar F casa função customizada f(x)");
  PatternBindings b2;
  check(!match_pattern(TermPattern::fn_var("F", {TermPattern::var("u")}), number(3), b2),
        "FnVar não casa literal");
  // FnVar inconsistente: mesma variável de função ligada a Sin e Cos.
  PatternBindings b3;
  check(!match_pattern(TermPattern::mul({TermPattern::fn_var("F", {TermPattern::var("a")}),
                                         TermPattern::fn_var("F", {TermPattern::var("b")})}),
                       make_mul({sin(symbol("x")), cos(symbol("y"))}), b3),
        "FnVar F repetida não liga Sin e Cos");
}

void test_match_all_multiple() {
  // sin²(2)+cos²(3)+cos²(1+1): sintático -> 0 matches (1+1 != 2); canônico ->
  // exatamente 1 (u=2 com cos²(1+1)); cos²(3) nunca casa.
  const Expression expr = make_add({sq(FnKind::Sin, number(2)), sq(FnKind::Cos, number(3)),
                                    sq(FnKind::Cos, make_add({number(1), number(1)}))});
  check(match_all(pythagorean(), expr).empty(),
        "match_all sintático: sin²(2)+cos²(3)+cos²(1+1) sem match (1+1 != 2)");
  const auto canonical = match_all(pythagorean(), expr, true);
  check(canonical.size() == 1 && canonical[0].bindings.find("u") != nullptr &&
            expr_equal(*canonical[0].bindings.find("u"), number(2)),
        "match_all canônico: exatamente 1 match, u=2 (cos²(1+1))");
  // Dois matches distintos: sin²(2)+cos²(2)+cos²(2) casa com o 1º ou o 2º cos².
  const Expression dup = make_add({sq(FnKind::Sin, number(2)), sq(FnKind::Cos, number(2)),
                                   sq(FnKind::Cos, number(2))});
  const auto two = match_all(pythagorean(), dup);
  check(two.size() == 2 &&
            expr_equal(*two[0].bindings.find("u"), number(2)) &&
            expr_equal(*two[1].bindings.find("u"), number(2)),
        "match_all enumera os 2 matches de sin²(2)+cos²(2)+cos²(2)");
  // Dois pares independentes: u=1 e u=2.
  const Expression pairs = make_add({sq(FnKind::Sin, number(1)), sq(FnKind::Cos, number(1)),
                                     sq(FnKind::Sin, number(2)), sq(FnKind::Cos, number(2))});
  const auto both = match_all(pythagorean(), pairs);
  check(both.size() == 2, "match_all enumera u=1 e u=2 em Add de 4 termos");
  // Raiz não-Add/Mul: no máximo 1 match.
  check(match_all(TermPattern::pow(TermPattern::var("u"), TermPattern::rational(Rational{2})),
                  make_pow(symbol("x"), number(2))).size() == 1,
        "match_all em Pow: exatamente 1 match");
}

int symmath_suite_pattern_match() {
  run(test_var_consistency);
  run(test_commutativity);
  run(test_associativity);
  run(test_canonical_equality);
  run(test_occurs_check_and_both_sides);
  run(test_rejects);
  run(test_subset_inside_larger_add);
  run(test_rewrite_first_example);
  run(test_rewrite_template_and_nested);
  run(test_negative_matches);
  run(test_ac_backtracking_requires_rollback);
  run(test_powers);
  run(test_deep_nesting);
  run(test_var_consistency_across_functions);
  run(test_canonical_forces_dissimilar_forms);
  run(test_fn_var);
  run(test_match_all_multiple);
  return report("MÓDULO PATTERN_MATCH OK");
}

SYM_MATH_REGISTER("pattern_match", "algebra", symmath_suite_pattern_match)
}  // namespace
