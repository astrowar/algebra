// engine_patterns_test.cpp — padrões do tutorial Wolfram "Patterns"
// (reference.wolfram.com/language/tutorial/Patterns.html), medidos no oráculo
// wolframscript 12.3 (tmp/patterns_oracle.wl): named `x:pattern`, literais,
// Except, `__`/`___` tipados e com binding, `..`/`...` (Repeated com limites),
// Longest/Shortest e fábrica `headed` (f[x_, y_]).
//
// Contrastes honestos vs Wolfram (ver docs/patterns_wolfram_replica.md):
//   * binding de sequência é um nó List (WL liga Sequence[...] e o splice
//     em templates é sintaxe de regra, não de binding);
//   * Verbatim sem análogo: padrões aqui são valores tipados, não expressões
//     que podem conter blanks — literal() é o análogo de expressão concreta;
//   * casamento estrutural puro: sem Flat/Orderless (Plus/Times não são
//     achatados nem reordenados pelo motor de engine/patterns).
#include "harness.hpp"

#include <symmath/engine/definitions.hpp>
#include <symmath/engine/patterns.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Identifier X(const char* name = "x") { return Identifier{name}; }
Expression A() { return symbol("a"); }
Expression B() { return symbol("b"); }
Expression C() { return symbol("c"); }
Expression D() { return symbol("d"); }
Expression F(const std::vector<Expression>& args) { return custom_function(Identifier{"f"}, args); }
Expression H(const Expression& arg) { return custom_function(Identifier{"h"}, {arg}); }

bool bound_eq(const MatchResult& result, const char* name, const Expression& expected) {
  return result.has(Identifier{name}) && is_equal(result.bound(Identifier{name}), expected);
}

void test_headed_and_literal() {
  const Pattern f_two = headed(X("f"), {variable(X()), variable(X("y"))});
  const MatchResult ok = match_with_bindings(F({A(), B()}), f_two);
  check(ok.matched() && bound_eq(ok, "x", A()) && bound_eq(ok, "y", B()),
        "headed(f,{x_,y_}) casa f[a,b] com bindings (oráculo: f[a,b] estrutura)");
  check(!match(F({A()}), f_two), "headed exige aridade exata (f[a] não casa f[x_,y_])");
  check(!match(custom_function(Identifier{"g"}, {A(), B()}), f_two), "headed exige a cabeça f (g[a,b] não casa)");

  const Pattern lit_a = literal(A());
  check(match(A(), lit_a) && !match(B(), lit_a), "literal(a) casa só a");
  const Pattern ab = alternative({literal(A()), literal(B())});
  check(match(A(), ab) && match(B(), ab) && !match(C(), ab),
        "alternativa de literais (a|b) — oráculo: {a,b,c} /. (a|b)->p = {p,p,c}");
  check(pattern_equal(lit_a, literal(A())) && !pattern_equal(lit_a, literal(B())),
        "pattern_equal distingue literais");
}

void test_named() {
  // {f[h[4], h[4]], f[h[4], h[5]]} /. f[x : h[_], x_] -> r[x]  =>  {r[h[4]], f[h[4], h[5]]}
  const Pattern pat = headed(X("f"), {named(X(), headed(X("h"), {any()})), variable(X())});
  const MatchResult ok = match_with_bindings(F({H(number(4)), H(number(4))}), pat);
  check(ok.matched() && bound_eq(ok, "x", H(number(4))), "named x:h[_] liga o todo h[4]");
  check(!match(F({H(number(4)), H(number(5))}), pat),
        "named repetido exige igualdade (h[4] != h[5])");

  // f[a^b] /. f[x : _^n_] -> p[x, n]  =>  p[a^b, b]
  const Pattern pow_pat = of_type(identity_of(AlgebraicNodeType::Pow));
  Pattern pow_parts = pow_pat;
  pow_parts.parts = {any(), variable(X("n"))};
  const MatchResult pow_ok =
      match_with_bindings(F({make_pow(A(), B())}), headed(X("f"), {named(X(), pow_parts)}));
  check(pow_ok.matched() && bound_eq(pow_ok, "x", make_pow(A(), B())) && bound_eq(pow_ok, "n", B()),
        "named sobre _^n_ liga x=a^b e n=b");
}

void test_except() {
  // Cases[{1,0,2,0,3}, Except[0]] => {1,2,3}
  const Pattern not_zero = except(literal(number(0)));
  check(match(number(1), not_zero) && !match(number(0), not_zero), "Except[0]");
  // REVIEW(contract)[confirmed]: comment and name say Except[_Integer]/not_rational, but code uses NumericNodeType::Rational; expected comment and pattern type to agree (numbers here are Rational nodes).
  // Cases[{a,b,0,1,2,x,y}, Except[_Integer]] => {a,b,x,y}
  const Pattern not_rational = except(of_type(identity_of(NumericNodeType::Rational)));
  check(match(A(), not_rational) && !match(number(4), not_rational), "Except[_Rational]");
  // Cases[..., Except[0, _Integer]] => {1,2}
  const Pattern nonzero_rational = except(literal(number(0)), of_type(identity_of(NumericNodeType::Rational)));
  check(match(number(1), nonzero_rational) && !match(number(0), nonzero_rational) &&
            !match(A(), nonzero_rational),
        "Except[0, _Rational] restringe e exclui");
  check(!pattern_equal(not_zero, not_rational), "pattern_equal distingue Except");
}

void test_sequences() {
  // MatchQ[f[a], f[x__]] True; MatchQ[f[], f[x__]] False
  const Pattern dbl = headed(X("f"), {sequence_one_or_more(any(), X())});
  check(match(F({A()}), dbl), "__ casa 1 elemento");
  check(!match(F({}), dbl), "__ NÃO casa 0 elementos");
  const MatchResult three = match_with_bindings(F({A(), B(), C()}), dbl);
  check(three.matched() && bound_eq(three, "x", list({A(), B(), C()})),
        "x__ liga List{a,b,c} (análogo tipado de Sequence)");

  // MatchQ[f[1,2], f[__Integer]] True; f[1,a] False
  const Pattern typed = headed(X("f"), {sequence_one_or_more(of_type(identity_of(NumericNodeType::Rational)))});
  check(match(F({number(1), number(2)}), typed) && !match(F({number(1), A()}), typed),
        "__h tipado exige TODOS os elementos do tipo");

  // MatchQ[f[], f[x___]] True
  const Pattern tpl = headed(X("f"), {sequence_zero_or_more(any(), X())});
  const MatchResult empty = match_with_bindings(F({}), tpl);
  check(empty.matched() && bound_eq(empty, "x", list({})), "x___ casa 0 elementos (List vazio)");
  check(match(F({A(), B()}), tpl), "___ casa vários elementos");

  // Curinga legado sequence_any continua guloso: f[___, x_] em f[a,b,c] => x=c
  const MatchResult legacy =
      match_with_bindings(F({A(), B(), C()}), headed(X("f"), {sequence_any(), variable(X())}));
  check(legacy.matched() && bound_eq(legacy, "x", C()), "sequence_any legado preservado (x=c)");
}

void test_repeated() {
  // Cases[{f[a], f[a,b,a], f[a,a,a]}, f[a..]] => {f[a], f[a,a,a]}
  const Pattern a_plus = headed(X("f"), {repeated(literal(A()), 1, -1)});
  check(match(F({A()}), a_plus) && match(F({A(), A(), A()}), a_plus) &&
            !match(F({A(), B(), A()}), a_plus) && !match(F({}), a_plus),
        "a.. : 1+ repetições de a");
  // a... admite 0
  check(match(F({}), headed(X("f"), {repeated(literal(A()), 0, -1)})), "a... admite 0");
  // Repeated[a, {2,3}]: {f[a,a], f[a,a,a]}; Repeated[a,{2}]: só f[a,a]
  const Pattern two_three = headed(X("f"), {repeated(literal(A()), 2, 3)});
  check(match(F({A(), A()}), two_three) && match(F({A(), A(), A()}), two_three) &&
            !match(F({A()}), two_three) && !match(F({A(), A(), A(), A()}), two_three),
        "Repeated[a,{2,3}]");
  check(match(F({A(), A()}), headed(X("f"), {repeated(literal(A()), 2, 2)})) &&
            !match(F({A(), A(), A()}), headed(X("f"), {repeated(literal(A()), 2, 2)})),
        "Repeated[a,{2}] exato");
  // f[(a|b)..] — oráculo: {f[a], f[a,b,a]}
  const Pattern alt_rep = headed(X("f"), {repeated(alternative({literal(A()), literal(B())}), 1, -1)});
  check(match(F({A(), B(), A()}), alt_rep) && !match(F({A(), C()}), alt_rep),
        "(a|b).. repete a alternativa");
  check(!pattern_equal(a_plus, two_three), "pattern_equal distingue Repeated por limites");
}

void test_longest_shortest() {
  // ReplaceList[f[a,b,c,d], f[Longest[x__], y__]] primeiro: g[{a,b,c},{d}]
  const Pattern longest_first =
      headed(X("f"), {sequence_one_or_more(any(), X(), /*longest=*/true),
                      sequence_one_or_more(any(), X("y"))});
  const MatchResult lg = match_with_bindings(F({A(), B(), C(), D()}), longest_first);
  check(lg.matched() && bound_eq(lg, "x", list({A(), B(), C()})) && bound_eq(lg, "y", list({D()})),
        "Longest[x__] toma o máximo (x={a,b,c}, y={d})");

  // Shortest: primeiro match dá x=a (WL ReplaceList ordena curto-primeiro)
  const Pattern shortest_first =
      headed(X("f"), {sequence_one_or_more(any(), X(), /*longest=*/false),
                      sequence_one_or_more(any(), X("y"))});
  const MatchResult sh = match_with_bindings(F({A(), B(), C(), D()}), shortest_first);
  check(sh.matched() && bound_eq(sh, "x", list({A()})) && bound_eq(sh, "y", list({B(), C(), D()})),
        "Shortest[x__] toma o mínimo (x={a})");
}

void test_replace_all_named() {
  // {f[a,a], f[a,b]} /. f[x_, x_] -> p[x]  =>  {p[a], f[a,b]}
  const RewriteRule rule{1,
                         headed(X("f"), {variable(X()), variable(X())}),
                         [](const MatchResult& m) {
                           return custom_function(Identifier{"p"}, {*m.bound(X())});
                         }};
  const Expression input = list({F({A(), A()}), F({A(), B()})});
  const Expression out = replace_all(input, {rule});
  check(expr_equal(out, list({custom_function(Identifier{"p"}, {A()}), F({A(), B()})})),
        "replace_all com f[x_,x_] -> p[x] só troca o par igual");
}

void test_satisfying_and_conditional() {
  // ?teste (Satisfying) e x_ /; teste (Conditional): predicado decide, nome liga.
  const NamedPredicate is_rational{Identifier{"is_rational"},
                                   [](const Expression& e) { return e.type() == identity_of(NumericNodeType::Rational); }};
  check(match(number(3), satisfying(is_rational)) && !match(A(), satisfying(is_rational)),
        "satisfying(?eh_racional) decide por predicado");
  const MatchResult bound =
      match_with_bindings(number(7), conditional(variable(X("n")), is_rational));
  check(bound.matched() && bound_eq(bound, "n", number(7)), "conditional liga quando o predicado passa");
  check(!match(A(), conditional(variable(X("n")), is_rational)),
        "conditional recusa quando o predicado falha");
}

// [L-FLAT] Casamento AC (Flat/Orderless) opt-in + ReplaceList (todos os matches).
void test_match_flat_e_replace_list() {
  // add(b, a) casa headed(add, {x_, y_}) por permutação via match_flat
  // (o casamento estrutural sozinho não casaria: ver fallback wired em
  // test_match_and_replace_list_flat_fallback).
  const Pattern add_xy = headed(X("add"), {variable(X()), variable(X("y"))});
  const auto flat = match_flat(make_add({B(), A()}), add_xy);
  check(flat.has_value() && bound_eq(*flat, "x", B()) && bound_eq(*flat, "y", A()),
        "L-FLAT: match_flat casa add(b,a) contra add{x_,y_} por permutação");
  // mul com argumento literal: backtracking respeita a ordem do literal.
  const Pattern mul_x2 = headed(X("mul"), {variable(X()), literal(number(2))});
  const auto flat_mul = match_flat(make_mul({number(2), A()}), mul_x2);
  check(flat_mul.has_value() && bound_eq(*flat_mul, "x", A()),
        "L-FLAT: match_flat casa mul(2,a) contra mul{x_,2} (literal no segundo)");
  // Prova de permutação real: make_add preserva a ordem dada; o literal b à
  // frente falha na ordem estrutural, mas o fallback achatado de match()
  // (L-FLAT wired) casa por multiconjunto.
  const Pattern add_b_x = headed(X("add"), {literal(B()), variable(X())});
  check(match(make_add({A(), B()}), add_b_x),
        "L-FLAT wired: match() usa o fallback achatado quando o estrutural falha (add(a,b) vs add{b,x_})");
  const auto flat_b = match_flat(make_add({A(), B()}), add_b_x);
  check(flat_b.has_value() && bound_eq(*flat_b, "x", A()),
        "L-FLAT: match_flat casa add(a,b) contra add{b,x_} (permutação com literal)");
  check(!match_flat(make_add({A()}), add_xy).has_value(), "L-FLAT: aridade exata (add com 1 argumento não casa)");
  check(!match_flat(make_add({A(), B()}), headed(X("mul"), {variable(X()), variable(X("y"))})).has_value(),
        "L-FLAT: cabeça add não casa padrão mul");
  // ReplaceList: todos os matches em pré-ordem (raiz e aninhado).
  const auto all = replace_list(F({A(), H(B())}), variable(X()));
  check(all.size() == 4 && bound_eq(all[0], "x", F({A(), H(B())})) &&
            bound_eq(all[1], "x", A()) && bound_eq(all[2], "x", H(B())) &&
            bound_eq(all[3], "x", B()),
        "L-FLAT: replace_list enumera matches em pré-ordem, incluindo aninhados");
  check(replace_list(make_add({A(), B()}), literal(D())).empty(),
        "L-FLAT: replace_list vazio quando nenhum nó casa");
}

// [L-FLAT wired] replace_all falls back to match_flat only after the structural
// match fails on a headed(add|mul) pattern. A permutation-only match is now
// replaced; structural matches and non-matching factors are unchanged, and a
// flat rule whose RHS canonicalizes back to the input stabilizes (no loop).
void test_replace_all_flat_fallback() {
  const RewriteRule mul_x2{2, headed(X("mul"), {variable(X()), literal(number(2))}),
                            [](const MatchResult& m) {
                              return custom_function(Identifier{"p"}, {*m.bound(X())});
                            }};
  // Flat-only: make_mul({2, a}) — structural order would bind x=2 then fail
  // the literal 2 against a; the multiset reading binds x=a.
  check(expr_equal(replace_all(make_mul({number(2), A()}), {mul_x2}),
                   custom_function(Identifier{"p"}, {A()})),
        "L-FLAT wired: replace_all usa match_flat quando o estrutural falha (mul(2,a) -> p[a])");
  // Structural path still wins first (mul(a,2) in canonical order).
  check(expr_equal(replace_all(make_mul({A(), number(2)}), {mul_x2}),
                   custom_function(Identifier{"p"}, {A()})),
        "L-FLAT wired: match estrutural de mul(a,2) preservado (p[a])");
  // No factor 2 present: neither reading matches, input untouched.
  check(expr_equal(replace_all(make_mul({A(), B()}), {mul_x2}), make_mul({A(), B()})),
        "L-FLAT wired: mul(a,b) sem fator 2 não é substituído pelo fallback achatado");
  // Nested occurrence is reached by the same traversal.
  check(expr_equal(replace_all(list({make_mul({number(2), A()}), B()}), {mul_x2}),
                   list({custom_function(Identifier{"p"}, {A()}), B()})),
        "L-FLAT wired: fallback achatado alcança ocorrência aninhada em List");
  // Add with the literal on the wrong structural side.
  const RewriteRule add_b_x{3, headed(X("add"), {literal(B()), variable(X())}),
                             [](const MatchResult& m) {
                               return custom_function(Identifier{"q"}, {*m.bound(X())});
                             }};
  check(expr_equal(replace_all(make_add({A(), B()}), {add_b_x}),
                   custom_function(Identifier{"q"}, {A()})),
        "L-FLAT wired: add(a,b) contra add{b,x_} casa por permutação (q[a])");
  // No oscillation: RHS canonicalizes back to the input mul(2,a) == mul(a,2).
  const RewriteRule identity_mul{4, headed(X("mul"), {variable(X()), literal(number(2))}),
                                  [](const MatchResult& m) {
                                    return make_mul({number(2), *m.bound(X())});
                                  }};
  check(expr_equal(replace_all(make_mul({number(2), A()}), {identity_mul}),
                   make_mul({number(2), A()})),
        "L-FLAT wired: regra achatada com RHS idêntico estabiliza sem oscilar");
}

// [L-FLAT wired] match() (via match_with_bindings) and replace_list fall
// back to match_flat only after a structural miss, exactly as replace_all
// does. Flat-only patterns bind by permutation; a structural hit returns
// the positional binding verbatim; neither mode matching yields no binding
// at all. simplify/full_simplify are not wired (residual).
void test_match_and_replace_list_flat_fallback() {
  const Pattern add_b_x = headed(X("add"), {literal(B()), variable(X())});
  // Flat-only via match: structural would require literal b first.
  check(match(make_add({A(), B()}), add_b_x),
        "L-FLAT wired: match() casa add(a,b) contra add{b,x_} só por permutação");
  const MatchResult flat_add = match_with_bindings(make_add({A(), B()}), add_b_x);
  check(flat_add.matched() && bound_eq(flat_add, "x", A()),
        "L-FLAT wired: match_with_bindings liga x=a pelo fallback achatado");
  // Migrado de match_q para match (D-07/A.2: match_q depreciada, duplicata
  // exata de match); a equivalencia match_q == match e pinada em
  // test_match_q_deprecated_alias_identical_to_match().
  check(match(make_add({A(), B()}), add_b_x),
        "L-FLAT wired: match() herda o fallback achatado via match_with_bindings");
  // Literal-only pattern against the permuted subject (b+a vs a+b).
  check(match(make_add({B(), A()}), headed(X("add"), {literal(A()), literal(B())})),
        "L-FLAT wired: match() casa add(b,a) contra add{a,b} só por permutação");
  // Mul with permuted factors: structural binds x=2 then literal 2 fails on a.
  const Pattern mul_x2 = headed(X("mul"), {variable(X()), literal(number(2))});
  const MatchResult flat_mul = match_with_bindings(make_mul({number(2), A()}), mul_x2);
  check(flat_mul.matched() && bound_eq(flat_mul, "x", A()),
        "L-FLAT wired: match_with_bindings liga x=a em mul(2,a) contra mul{x_,2} pelo fallback");
  // Structural hit wins: bindings are the positional ones, not a permuted
  // reading. add{x_,y_} vs add(b,a) could also bind x=a,y=b by permutation;
  // the returned binding is the structural x=b, y=a.
  const MatchResult positional = match_with_bindings(
      make_add({B(), A()}), headed(X("add"), {variable(X()), variable(X("y"))}));
  check(positional.matched() && bound_eq(positional, "x", B()) &&
            bound_eq(positional, "y", A()),
        "L-FLAT wired: casamento estrutural preserva bindings posicionais (x=b, y=a)");
  const MatchResult structural_literal =
      match_with_bindings(make_mul({A(), number(2)}), mul_x2);
  check(structural_literal.matched() && bound_eq(structural_literal, "x", A()),
        "L-FLAT wired: mul(a,2) liga x=a pela leitura estrutural (fallback não altera)");
  // A structural hit on a nested headed part is likewise untouched.
  const MatchResult nested_structural = match_with_bindings(
      make_add({make_add({A(), B()}), C()}),
      headed(X("add"),
             {headed(X("add"), {literal(A()), variable(X())}), variable(X("y"))}));
  check(nested_structural.matched() && bound_eq(nested_structural, "x", B()) &&
            bound_eq(nested_structural, "y", C()),
        "L-FLAT wired: casamento estrutural aninhado preserva x=b, y=c");
  // Neither mode: no spurious binding.
  check(!match(make_add({A(), B()}), headed(X("add"), {literal(B()), literal(D())})),
        "L-FLAT wired: match() recusa add(a,b) contra add{b,d} (nem estrutural nem achatado)");
  const MatchResult none = match_with_bindings(
      make_add({A(), B()}), headed(X("add"), {literal(B()), literal(D())}));
  check(!none.matched() && none.bindings().empty(),
        "L-FLAT wired: sem casamento em nenhum modo, match_with_bindings não liga nada");
  check(!match(make_mul({A(), B()}), mul_x2),
        "L-FLAT wired: match() recusa mul(a,b) contra mul{x_,2} (sem fator 2)");
  check(!match(make_add({A()}), headed(X("add"), {variable(X()), variable(X("y"))})),
        "L-FLAT wired: aridade exata vale também no fallback (add(a) não casa add{x_,y_})");
  // replace_list: flat-only hits, in pre-order, nested occurrences included.
  const auto flat_list = replace_list(list({make_add({A(), B()}), make_add({C(), D()})}), add_b_x);
  check(flat_list.size() == 1 && bound_eq(flat_list[0], "x", A()),
        "L-FLAT wired: replace_list casa add(a,b) só pelo fallback achatado (add(c,d) não casa)");
  const auto flat_nested = replace_list(F({make_add({A(), B()}), make_mul({number(2), A()})}), add_b_x);
  check(flat_nested.size() == 1 && bound_eq(flat_nested[0], "x", A()),
        "L-FLAT wired: replace_list alcança ocorrência achatada aninhada em f[...]");
  const auto flat_mul_list =
      replace_list(list({make_mul({number(2), A()}), make_mul({A(), B()})}), mul_x2);
  check(flat_mul_list.size() == 1 && bound_eq(flat_mul_list[0], "x", A()),
        "L-FLAT wired: replace_list casa mul(2,a) só pelo fallback achatado");
  // Structural hit in replace_list keeps positional bindings.
  const auto structural_list = replace_list(
      make_add({B(), A()}), headed(X("add"), {variable(X()), variable(X("y"))}));
  check(structural_list.size() == 1 && bound_eq(structural_list[0], "x", B()) &&
            bound_eq(structural_list[0], "y", A()),
        "L-FLAT wired: replace_list estrutural preserva bindings posicionais (x=b, y=a)");
  // Negative replace_list: neither mode at any node.
  check(replace_list(list({make_add({A(), B()}), make_mul({A(), B()})}),
                     headed(X("add"), {literal(D()), variable(X())})).empty(),
        "L-FLAT wired: replace_list vazio quando nenhum nó casa em nenhum modo");
  check(replace_list(make_add({A(), B()}), mul_x2).empty(),
        "L-FLAT wired: replace_list vazio (cabeça add contra padrão mul)");
}

// [L-MATCHER slice 1] match_flat is AC-atom over FLATTENED operands: both the
// subject (nested Add/Mul children) and the pattern (nested headed add/mul
// parts) are spliced recursively before the multiset backtracking, per
// docs/EXPRESSION_MATCHER_TEST_SUITE.md §3.3 (reference norm flattens both
// sides) and §5.2 A06. Fail-closed: arity is compared AFTER flattening, so a
// mismatch in either direction is nullopt, never a partial match.
void test_match_flat_nested_ac_atom() {
  // A06: nested subject Mul(a, Mul(b,c)) flattens to {a,b,c}.
  const Pattern mul_xyz = headed(X("mul"), {variable(X()), variable(X("y")), variable(X("z"))});
  const auto flat_nested_subject = match_flat(make_mul({A(), make_mul({B(), C()})}), mul_xyz);
  check(flat_nested_subject.has_value() && bound_eq(*flat_nested_subject, "x", A()) &&
            bound_eq(*flat_nested_subject, "y", B()) && bound_eq(*flat_nested_subject, "z", C()),
        "L-MATCHER: match_flat flattens nested Mul subject Mul(a,Mul(b,c)) vs mul{x_,y_,z_}");
  const auto flat_permuted_nested =
      match_flat(make_mul({make_mul({C(), B()}), A()}), mul_xyz);
  check(flat_permuted_nested.has_value() && bound_eq(*flat_permuted_nested, "x", C()) &&
            bound_eq(*flat_permuted_nested, "y", B()) && bound_eq(*flat_permuted_nested, "z", A()),
        "L-MATCHER: match_flat flattens and permutes nested Mul(Mul(c,b),a)");
  // Nested pattern: mul{Mul(x_,y_),z_} flattens to {x_,y_,z_}.
  const Pattern mul_nested_pattern =
      headed(X("mul"), {headed(X("mul"), {variable(X()), variable(X("y"))}), variable(X("z"))});
  const auto flat_nested_pattern = match_flat(make_mul({C(), B(), A()}), mul_nested_pattern);
  check(flat_nested_pattern.has_value() && bound_eq(*flat_nested_pattern, "x", C()) &&
            bound_eq(*flat_nested_pattern, "y", B()) && bound_eq(*flat_nested_pattern, "z", A()),
        "L-MATCHER: match_flat flattens nested pattern mul{Mul(x_,y_),z_}");
  // Nested pattern with a deep literal: add{Add(x_,b),y_} vs add{c, Add(b,a)} -> x=c, y=a.
  const Pattern add_nested_literal =
      headed(X("add"), {headed(X("add"), {variable(X()), literal(B())}), variable(X("y"))});
  const auto flat_deep_literal =
      match_flat(make_add({C(), make_add({B(), A()})}), add_nested_literal);
  check(flat_deep_literal.has_value() && bound_eq(*flat_deep_literal, "x", C()) &&
            bound_eq(*flat_deep_literal, "y", A()),
        "L-MATCHER: match_flat matches literal deep inside a nested Add pattern");
  // Repeated variable over flattened operands, with backtracking rollback:
  // add{x_,x_,b} vs add{b,a,a} only matches if the first x=b attempt is
  // rolled back and x is re-bound to a (P07).
  const Pattern add_xx_b = headed(X("add"), {variable(X()), variable(X()), literal(B())});
  const auto flat_repeated = match_flat(make_add({B(), A(), A()}), add_xx_b);
  check(flat_repeated.has_value() && bound_eq(*flat_repeated, "x", A()),
        "L-MATCHER: match_flat repeated x_ rolls back first binding (x=b -> x=a)");
  const auto flat_repeated_ok = match_flat(make_add({A(), A()}),
                                           headed(X("add"), {variable(X()), variable(X())}));
  check(flat_repeated_ok.has_value() && bound_eq(*flat_repeated_ok, "x", A()),
        "L-MATCHER: match_flat add{x_,x_} matches add(a,a)");
  check(!match_flat(make_add({A(), B()}),
                    headed(X("add"), {variable(X()), variable(X())})).has_value(),
        "L-MATCHER: match_flat add{x_,x_} rejects add(a,b) (repeated-variable consistency)");
  // Fail-closed after flattening: extra flattened operand or part is a mismatch.
  check(!match_flat(make_add({A(), B(), C()}),
                    headed(X("add"),
                           {headed(X("add"), {variable(X()), variable(X("y"))}), variable(X("z")),
                            variable(X("w"))}))
             .has_value(),
        "L-MATCHER: match_flat rejects pattern flattening to 4 parts vs 3 operands");
  check(!match_flat(make_add({make_add({A(), B()}), C()}),
                    headed(X("add"), {variable(X()), variable(X("y"))}))
             .has_value(),
        "L-MATCHER: match_flat rejects subject flattening to 3 operands vs 2 parts");
  check(!match_flat(make_add({make_add({A(), B()}), C()}),
                    headed(X("mul"), {variable(X()), variable(X("y")), variable(X("z"))}))
             .has_value(),
        "L-MATCHER: match_flat rejects add subject (even nested) against mul pattern");
  // Boundary: flattening splices only the SAME operator; a Mul inside an Add
  // stays one operand and its internal order stays positional.
  check(!match_flat(make_add({make_mul({A(), B()}), C()}),
                    headed(X("add"),
                           {headed(X("mul"), {literal(B()), variable(X())}), variable(X("y"))}))
             .has_value(),
        "L-MATCHER: match_flat does not splice Mul into Add (boundary, positional mul)");
  // replace_all flat fallback reaches a nested subject via the flattened match.
  const RewriteRule nested_mul{5, mul_xyz,
                               [](const MatchResult& m) {
                                 return custom_function(Identifier{"p"},
                                                        {*m.bound(X()), *m.bound(X("y")),
                                                         *m.bound(X("z"))});
                               }};
  check(expr_equal(replace_all(make_mul({A(), make_mul({B(), C()})}), {nested_mul}),
                   custom_function(Identifier{"p"}, {A(), B(), C()})),
        "L-MATCHER: replace_all flat fallback rewrites nested Mul(a,Mul(b,c))");
  const RewriteRule nested_add{6, add_nested_literal,
                               [](const MatchResult& m) {
                                 return custom_function(Identifier{"q"},
                                                        {*m.bound(X()), *m.bound(X("y"))});
                               }};
  check(expr_equal(replace_all(make_add({C(), make_add({B(), A()})}), {nested_add}),
                   custom_function(Identifier{"q"}, {C(), A()})),
        "L-MATCHER: replace_all flat fallback rewrites nested Add pattern with deep literal");
}

// [L-MATCHER Phase 1] Unified match_impl: Structural for match/replace_list,
// ACAtom for match_flat, internal Match/NoMatch/ResourceLimit status and a
// per-call node-visit budget. Pins below are observable through the public
// adapters (ResourceLimit surfaces as false/nullopt, never a hang).
void test_match_impl_unification_phase1() {
  // Repeated binding (structural): exact structural equality, not "any value".
  const Pattern xx = headed(X("f"), {variable(X()), variable(X())});
  const MatchResult same = match_with_bindings(F({A(), A()}), xx);
  check(same.matched() && bound_eq(same, "x", A()),
        "Phase1: f{x_,x_} casa f{a,a} com x=a");
  check(!match(F({A(), B()}), xx) && !match_with_bindings(F({A(), B()}), xx).matched(),
        "Phase1: f{x_,x_} rejeita f{a,b} (ligacao repetida desigual)");
  check(match(F({make_add({A(), B()}), make_add({A(), B()})}), xx) &&
            !match(F({make_add({A(), B()}), make_add({B(), A()})}), xx),
        "Phase1: f{x_,x_} exige igualdade estrutural exata em Add (a+b != b+a)");
  check(match(F({make_mul({A(), B()}), make_mul({A(), B()})}), xx) &&
            !match(F({make_mul({A(), B()}), make_mul({B(), A()})}), xx),
        "Phase1: f{x_,x_} exige igualdade estrutural exata em Mul (a*b != b*a)");
  // Repeated binding (flat): same exact equality over flattened operands.
  const auto flat_xxx_ok = match_flat(make_add({A(), A(), A()}),
                                       headed(X("add"), {variable(X()), variable(X()), variable(X())}));
  check(flat_xxx_ok.has_value() && bound_eq(*flat_xxx_ok, "x", A()),
        "Phase1: match_flat add{x_,x_,x_} casa add(a,a,a)");
  check(!match_flat(make_add({A(), A(), B()}),
                    headed(X("add"), {variable(X()), variable(X()), variable(X())}))
             .has_value(),
        "Phase1: match_flat add{x_,x_,x_} rejeita add(a,a,b)");
  // Flat nested case still matches through the unified impl.
  const auto flat_nested = match_flat(make_mul({make_mul({C(), B()}), A()}),
                                      headed(X("mul"), {variable(X()), variable(X("y")), variable(X("z"))}));
  check(flat_nested.has_value() && bound_eq(*flat_nested, "x", C()) && bound_eq(*flat_nested, "y", B()) &&
            bound_eq(*flat_nested, "z", A()),
        "Phase1: match_flat aninhado Mul(Mul(c,b),a) casa mul{x_,y_,z_}");
  // replace_list goes through the same structural match_impl (fresh budget/node).
  const auto found = replace_list(list({F({A(), A()}), F({A(), B()})}), xx);
  check(found.size() == 1 && bound_eq(found[0], "x", A()),
        "Phase1: replace_list usa match_impl estrutural (so f{a,a} casa f{x_,x_})");
  check(replace_list(F({A(), B()}), xx).empty(),
        "Phase1: replace_list vazio quando a ligacao repetida difere");
  // Budget: an unsatisfiable literal forces the AC search over 12! permutations
  // without a budget. match_impl must return ResourceLimit internally (nullopt
  // publicly) instead of looping; completing this check at all is the pin.
  const Pattern doomed = headed(X("add"), {variable(X("x0")), variable(X("x1")), variable(X("x2")),
                                            variable(X("x3")), variable(X("x4")), variable(X("x5")),
                                            variable(X("x6")), variable(X("x7")), variable(X("x8")),
                                            variable(X("x9")), variable(X("x10")), literal(symbol("zzz"))});
  const Expression twelve = make_add({symbol("s0"), symbol("s1"), symbol("s2"), symbol("s3"),
                                      symbol("s4"), symbol("s5"), symbol("s6"), symbol("s7"),
                                      symbol("s8"), symbol("s9"), symbol("s10"), symbol("s11")});
  // REVIEW(defect)[likely]: !has_value() is identical for ordinary NoMatch (literal zzz absent) and ResourceLimit; expected a distinguishing observable or a satisfiable-12 case proving the budget, not just termination.
  check(!match_flat(twelve, doomed).has_value(),
        "Phase1: orcamento esgotado em match_flat devolve ResourceLimit (nullopt, sem hang)");
  const auto small_ok = match_flat(make_add({symbol("s0"), symbol("s1")}),
                                   headed(X("add"), {variable(X("x0")), variable(X("x1"))}));
  check(small_ok.has_value(), "Phase1: match_flat pequeno ainda casa dentro do orcamento");
}

// [L-CORE-DEC] format(MatchResult): nome de ligação via text::escape_name —
// o mesmo esquema de dump_name/format(Expression). Grammar-safe verbatim
// (byte-idêntico); demais citado/escapado, nunca cru (antes, {x y->a} / {x"y->a}
// eram ambíguos com delimitadores `,`/`->`/`{}`).
void test_format_match_result_nomes_especiais() {
  const Pattern f_x = headed(X("f"), {variable(X())});
  check(format(match_with_bindings(F({A()}), f_x)) == "{x->a}",
        "L-CORE-DEC: format(MatchResult) com nome grammar-safe verbatim");
  check(format(match_with_bindings(A(), variable(Identifier{"x y"}))) == "{\"x y\"->a}",
        "L-CORE-DEC: format(MatchResult) cita nome com espaço");
  check(format(match_with_bindings(A(), variable(Identifier{"x\"y"}))) == "{\"x\\\"y\"->a}",
        "L-CORE-DEC: format(MatchResult) escapa aspa no nome de ligação");
  check(format(match_with_bindings(A(), variable(Identifier{"x\\y"}))) == "{\"x\\\\y\"->a}",
        "L-CORE-DEC: format(MatchResult) escapa barra invertida no nome de ligação");
  check(format(match_with_bindings(A(), variable(Identifier{"x,y"}))) == "{\"x,y\"->a}",
        "L-CORE-DEC: format(MatchResult) cita nome com vírgula (separador)");
  check(format(match_with_bindings(A(), variable(Identifier{"x->y"}))) == "{\"x->y\"->a}",
        "L-CORE-DEC: format(MatchResult) cita nome com '->' (delimitador)");
  check(format(match_with_bindings(A(),
                                   variable(Identifier{"C#1", Identifier::Origin::Generated}))) ==
            "{C#1->a}",
        "L-CORE-DEC: format(MatchResult) mantém sufixo gerado base#contador verbatim");
  // Valor ligado segue format(Expression) (dump_name): símbolo com espaço citado.
  check(format(match_with_bindings(symbol("a b"), variable(X()))) == "{x->\"a b\"}",
        "L-CORE-DEC: format(MatchResult) cita valor com espaço via format(Expression)");
  check(format(MatchResult::unmatched()) == "<no-match>",
        "L-CORE-DEC: format(MatchResult) sem casamento segue <no-match>");
}

// [D-07/A.2] match_q e duplicata exata de match (ambas delegam a
// match_with_bindings(...).matched()): depreciada em patterns.hpp com
// [[deprecated("use match(...) instead")]], mas a definicao segue viva.
// Este pin fixa que, durante a depreciacao, match_q continua identica a
// match em casamento estrutural, por predicado e pelo fallback achatado.
// As chamadas a match_q sao intencionais aqui: o pragma local apenas
// silencia -Wdeprecated-declarations neste TU de teste (sem -Werror no
// build principal, mas o rollout exige zero chamadores com warning).
void test_match_q_deprecated_alias_identical_to_match() {
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)  // match_q: deprecated (D-07)
#elif defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
  const Pattern f_xy = headed(X("f"), {variable(X()), variable(X("y"))});
  check(match_q(F({A(), B()}), f_xy) && match(F({A(), B()}), f_xy) &&
            match_q(F({A(), B()}), f_xy) == match(F({A(), B()}), f_xy),
        "D-07: match_q casa f{a,b} contra f{x_,y_} exatamente como match");
  check(!match_q(F({A()}), f_xy) && !match(F({A()}), f_xy) &&
            match_q(F({A()}), f_xy) == match(F({A()}), f_xy),
        "D-07: match_q rejeita aridade errada exatamente como match");
  check(!match_q(custom_function(Identifier{"g"}, {A(), B()}), f_xy) &&
            !match(custom_function(Identifier{"g"}, {A(), B()}), f_xy),
        "D-07: match_q rejeita outra cabeca exatamente como match");
  const NamedPredicate is_rational{Identifier{"is_rational"},
                                   [](const Expression& e) {
                                     return e.type() == identity_of(NumericNodeType::Rational);
                                   }};
  check(match_q(number(3), satisfying(is_rational)) &&
            match(number(3), satisfying(is_rational)) &&
            !match_q(A(), satisfying(is_rational)) && !match(A(), satisfying(is_rational)),
        "D-07: match_q decide predicado (satisfying) exatamente como match");
  check(match_q(number(7), conditional(variable(X("n")), is_rational)) &&
            match(number(7), conditional(variable(X("n")), is_rational)) &&
            !match_q(A(), conditional(variable(X("n")), is_rational)) &&
            !match(A(), conditional(variable(X("n")), is_rational)),
        "D-07: match_q decide predicado (conditional) exatamente como match");
  // Fallback achatado (AC-atom): so por permutacao, via match_with_bindings.
  const Pattern add_b_x = headed(X("add"), {literal(B()), variable(X())});
  check(match_q(make_add({A(), B()}), add_b_x) && match(make_add({A(), B()}), add_b_x),
        "D-07: match_q herda o fallback achatado de match (add(a,b) vs add{b,x_})");
  const Pattern add_b_d = headed(X("add"), {literal(B()), literal(D())});
  check(!match_q(make_add({A(), B()}), add_b_d) && !match(make_add({A(), B()}), add_b_d),
        "D-07: match_q recusa add(a,b) contra add{b,d} exatamente como match");
  check(!match_q(Expression{}, variable(X())) && !match(Expression{}, variable(X())),
        "D-07: match_q nao casa expressao nula, exatamente como match");
#if defined(_MSC_VER)
#pragma warning(pop)
#elif defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

// E-03: RHS nulo é recusa nomeada em `first_rewrite_attempt` (antes: salto
// silencioso em first_rewrite) e `bind` não marca `matched_` (a construção
// casada é só de `made_from`, inclusive com ligações vazias).
void test_first_rewrite_attempt_null_rhs_named() {
  RewriteRule null_rhs{11, variable(X()),
                       [](const MatchResult&) { return Expression{}; }};
  RewriteRule produces{12, variable(X()),
                       [](const MatchResult& m) {
                         return custom_function(Identifier{"p"}, {*m.bound(X())});
                       }};
  const FirstRewriteAttempt skipped = first_rewrite_attempt(A(), {null_rhs, produces});
  check(skipped.produced() && expr_equal(*skipped.value,
                                         custom_function(Identifier{"p"}, {A()})),
        "E-03: regra de RHS nulo é pulada e a próxima regra produz a forma");
  check(skipped.refused_null_rhs() && skipped.skipped_null_rhs == std::vector<RuleId>{11},
        "E-03: salto por RHS nulo é registrado por id (skipped_null_rhs={11})");
  const FirstRewriteAttempt only_null = first_rewrite_attempt(A(), {null_rhs});
  check(!only_null.produced() && !only_null.value.has_value() &&
            only_null.skipped_null_rhs == std::vector<RuleId>{11},
        "E-03: só RHS nulo => sem forma, mas com a recusa registrada (não é ausência silenciosa)");
  // replace_all preserva a semântica: pula o RHS nulo e usa a próxima regra.
  // Regra literal (não `x_`): o resultado `p` não recasa, logo estabiliza.
  RewriteRule null_literal{14, literal(A()),
                           [](const MatchResult&) { return Expression{}; }};
  // Contrátil: `a -> b` não recasa em `b`, logo estabiliza na segunda passada.
  RewriteRule produce_literal{15, literal(A()), [](const MatchResult&) { return B(); }};
  check(expr_equal(replace_all(A(), {null_literal, produce_literal}), B()),
        "E-03: replace_all ainda pula RHS nulo e aplica a regra seguinte");
  // RHS de regra que NÃO casa nem é avaliado (nenhuma recusa registrada).
  bool evaluated = false;
  RewriteRule non_matching{13, literal(B()),
                           [&evaluated](const MatchResult&) {
                             evaluated = true;
                             return Expression{};
                           }};
  const FirstRewriteAttempt miss = first_rewrite_attempt(A(), {non_matching});
  check(!evaluated && miss.skipped_null_rhs.empty() && !miss.refused_null_rhs(),
        "E-03: padrão sem casamento não avalia o RHS nem registra recusa");
  // `matched_` é construção, não efeito colateral de `bind`: casado com zero
  // ligações (Any) e sem ligações vazias via made_from continuam casados.
  check(MatchResult::made_from({}).matched() && MatchResult::made_from({}).bindings().empty(),
        "E-03: made_from({}) casa sem ligações (matched_ fixado na construção)");
  check(MatchResult::unmatched().matched() == false,
        "E-03: unmatched() continua não casado");
}

// pattern_equality: a presença do teste faz parte da identidade, mesmo com o
// mesmo id (pattern_equal ignora predicados).
void test_pattern_equality_test_presence() {
  const NamedPredicate with_test{Identifier{"p"},
                                 [](const Expression&) { return true; }};
  const NamedPredicate no_test{Identifier{"p"}, PatternTest{}};
  const Pattern bearing = conditional(variable(X()), with_test);
  const Pattern testless = conditional(variable(X()), no_test);
  check(pattern_equality(bearing, testless) == PatternEquality::Different &&
            pattern_equality(testless, bearing) == PatternEquality::Different,
        "pattern_equality: padrao com teste vs sem teste (mesmo id) => Different");
  check(pattern_equality(bearing, conditional(variable(X()), with_test)) ==
            PatternEquality::Equal &&
            pattern_equality(testless, conditional(variable(X()), no_test)) ==
                PatternEquality::Equal,
        "pattern_equality: mesma presenca de teste e mesmo id => Equal");
}

// Sequence com min_count negativo (ou max<min) e nome de ligacao: validacao
// antes do laco -- NoMatch, nunca contagem negativa/abort em f[a].
void test_sequence_invalid_counts() {
  const Pattern shortest_neg =
      headed(X("f"), {repeated(any(), -1, -1, X("x"), /*longest=*/false)});
  check(!match(F({A()}), shortest_neg),
        "Sequence min_count=-1 (shortest, com binding): NoMatch sem abort");
  const Pattern longest_neg =
      headed(X("f"), {repeated(any(), -1, -1, X("x"), /*longest=*/true)});
  check(!match(F({A()}), longest_neg),
        "Sequence min_count=-1 (longest, com binding): NoMatch sem abort");
  check(!match(F({A(), B()}), headed(X("f"), {repeated(any(), 2, 1)})),
        "Sequence max_count<min_count: NoMatch");
  check(match(F({A(), A()}), headed(X("f"), {repeated(literal(A()), 1, 2)})),
        "Sequence com limites validos continua casando");
}

// Except deve respeitar ligacoes ja acumuladas: x_ na excecao respeita x=a.
void test_except_respects_prior_bindings() {
  const Pattern pat = headed(X("f"), {variable(X()), except(variable(X()), variable(X("y")))});
  const MatchResult ok = match_with_bindings(F({A(), B()}), pat);
  check(ok.matched() && bound_eq(ok, "x", A()) && bound_eq(ok, "y", B()),
        "Except[x_, y_] apos x_ casa f[a,b] com y=b (excecao respeita x=a)");
  check(!match(F({A(), A()}), pat),
        "Except[x_, y_] rejeita f[a,a] (excecao casa b==x=a)");
  const Pattern single = headed(X("f"), {variable(X()), except(variable(X()))});
  check(match(F({A(), B()}), single) && !match(F({A(), A()}), single),
        "Except[x_] apos x_ casa f[a,b] e rejeita f[a,a]");
}

// replace_part enumera TODOS os nos (linear_index), inclusive filhos de
// Hold(All)/Inactive que rewrite_levels nao desce.
void test_replace_part_counts_all_nodes() {
  const Expression held = hold(HoldKind::All, {make_add({symbol("x"), number(1)})});
  // Hold: filho 0 e o literal de modo (HoldKind); a contagem inclui-o:
  // pos 3 = Add, pos 4 = x, pos 5 = 1.
  const auto r3 = replace_part(held, position(3), number(99));
  check(ok(r3) && expr_equal(value_of(r3), hold(HoldKind::All, {number(99)})),
        "replace_part Hold(All,{add(x,1)}) pos 3 troca o Add");
  const auto r4 = replace_part(held, position(4), number(99));
  check(ok(r4) && expr_equal(value_of(r4), hold(HoldKind::All, {make_add({number(99), number(1)})})),
        "replace_part Hold(All,{add(x,1)}) pos 4 troca x");
  const auto r5 = replace_part(held, position(5), number(99));
  check(ok(r5) && expr_equal(value_of(r5), hold(HoldKind::All, {make_add({symbol("x"), number(99)})})),
        "replace_part Hold(All,{add(x,1)}) pos 5 troca 1");
  const auto r1 = replace_part(held, position(1), number(99));
  check(ok(r1) && expr_equal(value_of(r1), number(99)), "replace_part Hold(All,...) pos 1 troca a raiz");
  const Expression inert = inactive(make_add({symbol("x"), number(1)}));
  const auto i2 = replace_part(inert, position(2), number(99));
  check(ok(i2) && expr_equal(value_of(i2), inactive(number(99))),
        "replace_part Inactive(add(x,1)) pos 2 troca o Add");
  const auto i3 = replace_part(inert, position(3), number(99));
  check(ok(i3) && expr_equal(value_of(i3), inactive(make_add({number(99), number(1)}))),
        "replace_part Inactive(add(x,1)) pos 3 troca x");
}

// D14: em falha, RewriteOutcome::expression ecoa o recebido, nao a forma
// intermediária (ex.: max_nodes=1 com x -> add(x,x) falha e ecoa x).
void test_definitions_failure_echoes_input() {
  const Identifier x{"x"};
  RewriteOptions tight;
  tight.max_nodes = 1;
  const RewriteTable growing = RewriteTable().with_rule(
      x, rule_immediate(1, variable(x), make_add({symbol("x"), symbol("x")})));
  const RewriteOutcome failed = rewrite(symbol("x"), growing, tight);
  check(failed.failed() && failed.failure == FailureKind::ResourceLimit &&
            expr_equal(failed.expression, symbol("x")),
        "D14: rewrite com max_nodes=1 falha e ecoa a entrada x (nao add(x,x))");
  const RewriteTable to_y = RewriteTable().with_rule(x, rule_immediate(2, variable(x), symbol("y")));
  const RewriteOutcome ok_out = rewrite(symbol("x"), to_y);
  check(!ok_out.failed() && ok_out.stabilized && expr_equal(ok_out.expression, symbol("y")),
        "controle: rewrite bem-sucedido publica a forma reescrita y");
}

int symmath_suite_engine_patterns() {
  test_definitions_failure_echoes_input();
  test_pattern_equality_test_presence();
  test_sequence_invalid_counts();
  test_except_respects_prior_bindings();
  test_replace_part_counts_all_nodes();
  test_headed_and_literal();
  test_named();
  test_except();
  test_sequences();
  test_repeated();
  test_longest_shortest();
  test_replace_all_named();
  test_satisfying_and_conditional();
  test_match_flat_e_replace_list();
  test_replace_all_flat_fallback();
  test_match_and_replace_list_flat_fallback();
  test_match_flat_nested_ac_atom();
  test_match_impl_unification_phase1();
  test_format_match_result_nomes_especiais();
  test_match_q_deprecated_alias_identical_to_match();
  test_first_rewrite_attempt_null_rhs_named();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("engine_patterns", "algebra", symmath_suite_engine_patterns)
}  // namespace
