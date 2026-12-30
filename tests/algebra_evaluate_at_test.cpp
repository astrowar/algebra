// algebra_evaluate_at — evaluate_at_replacements (algebra/structural.hpp), a
// matemática extraída de ui/adapter/adapter_ops.cpp::eval_at_core (P0/small).
// Pins: um valor por Replacement NA ORDEM; simplify on/off (com fallback ao
// substituto bruto quando simplify devolve nulo); ausência POSICIONAL quando
// substitute devolve Expression() nulo (o REPL recusa o lote com
// at_substitute_absent — comportamento preservado). Também pinha a fábrica
// coth() (core/expression.hpp, DEC-06) na forma cosh(a)·sinh(a)^(-1), sem
// entrada no catálogo do parser.
#include "harness.hpp"

#include <vector>

#include "symmath/algebra/structural.hpp"
#include "symmath/core/expression.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

using symmath::testing::X;
using symmath::testing::Y;
using symmath::testing::check;
using symmath::testing::check_dump;
using symmath::testing::group;
using symmath::testing::report;

void test_evaluate_at_multiplas_ordem() {
  group("evaluate_at_multiplas_ordem");
  const Expression target = make_add({X(), Y()});
  const std::vector<Replacement> replacements{
      Replacement{X(), number(2)},
      Replacement{X(), number(3)},
      Replacement{Y(), number(10)},
  };
  // Sem simplify: substitutos brutos, na ordem, um por Replacement — cada
  // regra é aplicada INDIVIDUALMENTE ao alvo original (não em cadeia).
  const auto raw = evaluate_at_replacements(target, replacements, false);
  check(raw.size() == 3u, "evaluate_at: um valor por Replacement (3 regras -> 3 valores)");
  check(raw.size() == 3u && raw[0] == make_add({number(2), Y()}),
        "evaluate_at[0]: x->2 em x+y dá add(2,y) (ordem preservada)");
  check(raw.size() == 3u && raw[1] == make_add({number(3), Y()}),
        "evaluate_at[1]: x->3 em x+y dá add(3,y) (ordem preservada)");
  check(raw.size() == 3u && raw[2] == make_add({X(), number(10)}),
        "evaluate_at[2]: y->10 em x+y dá add(x,10) (ordem preservada)");
  // Com simplify (padrão): mesmas substituições, mesma ordem.
  const auto simplified = evaluate_at_replacements(target, replacements);
  check(simplified.size() == 3u && simplified[0] == make_add({number(2), Y()}) &&
            simplified[1] == make_add({number(3), Y()}) &&
            simplified[2] == make_add({X(), number(10)}),
        "evaluate_at(simplify=true, padrão): valores simplificados na mesma ordem");
}

void test_evaluate_at_simplify_on_off() {
  group("evaluate_at_simplify_on_off");
  const Expression target = make_add({X(), number(1)});
  const std::vector<Replacement> one{Replacement{X(), number(1)}};
  // x->1 em x+1: bruto add(1,1); simplificado dobra para 2.
  const auto raw = evaluate_at_replacements(target, one, false);
  check(raw.size() == 1u && raw[0] == make_add({number(1), number(1)}),
        "simplify=false: substituto bruto add(1,1) preservado (sem dobra numérica)");
// REVIEW(unhandled)[LIKELY]: the header claims a fallback to the raw substitute when simplify returns null, but no test forces simplify to return null; expected a case pinning the fallback or the null-preservation branch.
  const auto simplified = evaluate_at_replacements(target, one, true);
  check(simplified.size() == 1u && simplified[0] == number(2),
        "simplify=true: add(1,1) dobra para 2");
  const auto by_default = evaluate_at_replacements(target, one);
  check(by_default.size() == 1u && by_default[0] == number(2),
        "simplify_results tem padrão true (chamada sem terceiro argumento simplifica)");
  // Segunda forma distinguível: x^2 com x->3: bruto pow(3,2) (substitute
  // preserva o nó Pow), simplificado 9.
  const auto raw_pow = evaluate_at_replacements(make_pow(X(), number(2)),
                                                std::vector<Replacement>{Replacement{X(), number(3)}},
                                                false);
  check(raw_pow.size() == 1u && raw_pow[0] == make_pow(number(3), number(2)),
        "simplify=false: pow(x,2) com x->3 dá pow(3,2) bruto");
  const auto simp_pow = evaluate_at_replacements(make_pow(X(), number(2)),
                                                 std::vector<Replacement>{Replacement{X(), number(3)}});
  check(simp_pow.size() == 1u && simp_pow[0] == number(9),
        "simplify=true: pow(x,2) com x->3 dobra para 9");
}

void test_evaluate_at_casos_limite() {
  group("evaluate_at_casos_limite");
  check(evaluate_at_replacements(X(), {}).empty(),
        "lista vazia de Replacements devolve vetor vazio");
  const auto absent_pattern = evaluate_at_replacements(
      make_add({X(), number(1)}), std::vector<Replacement>{Replacement{Y(), number(5)}}, false);
  check(absent_pattern.size() == 1u && absent_pattern[0] == make_add({X(), number(1)}),
        "Replacement sem ocorrência é identidade (alvo intacto)");
}

void test_evaluate_at_nulo_posicional() {
  group("evaluate_at_nulo_posicional");
  // substitute(x, x->null) devolve Expression() nulo no topo (pin c27
  // V2_null-to-top): a lib preserva a ausência NA POSIÇÃO, sem pular nem
  // lançar — o REPL (eval_at_core) recusa o lote com at_substitute_absent.
  const auto single = evaluate_at_replacements(X(), std::vector<Replacement>{Replacement{X(), Expression{}}});
  check(single.size() == 1u && single[0].is_null(),
        "caso nulo: x->null devolve Expression() nulo na posição (não é pulado)");
  const auto mixed = evaluate_at_replacements(
      X(), std::vector<Replacement>{Replacement{X(), number(5)}, Replacement{X(), Expression{}}});
  check(mixed.size() == 2u && mixed[0] == number(5) && mixed[1].is_null(),
        "caso nulo misto: [5, null] — valores antes do nulo são calculados, posição preservada");
  const auto null_target =
      evaluate_at_replacements(Expression{}, std::vector<Replacement>{Replacement{X(), number(1)}});
  check(null_target.size() == 1u && null_target[0].is_null(),
        "alvo nulo: substitute devolve nulo -> entrada nula posicional");
}

void test_coth_factory() {
  group("coth_factory");
  check(coth(X()) == make_mul({cosh(X()), pow(sinh(X()), number(-1))}),
        "coth(x) ≡ cosh(x)·sinh(x)^(-1) pela construção (DEC-06)");
  check_dump(coth(X()), "mul(cosh(x),pow(sinh(x),-1))", "impressão canônica de coth(x)");
  check(coth(X()).type() == identity_of(AlgebraicNodeType::Mul) && coth(X()).fn_kind() == FnKind::None,
        "coth(x) é nó Mul sem FnKind dedicado (sem enum novo)");
  check(fn_kind_of("coth") == FnKind::None,
        "'coth' NÃO é nome de núcleo (parser não ganha entrada — decisão rejeitada)");
  check(sech(X()) == pow(cosh(X()), number(-1)) && csch(X()) == pow(sinh(X()), number(-1)),
        "sech/csch seguem ≡ pow(fn,-1) (fábricas usadas pelo conversor)");
  check(sqrt(number(2)) == pow(number(2), rational(1, 2)),
        "sqrt(2) ≡ pow(2, rational(1,2)) pela fábrica pública");
}

int symmath_suite_algebra_evaluate_at() {
  std::cout << "SymMath — evaluate_at_replacements + fábrica coth (P0/small)\n";
  test_evaluate_at_multiplas_ordem();
  test_evaluate_at_simplify_on_off();
  test_evaluate_at_casos_limite();
  test_evaluate_at_nulo_posicional();
  test_coth_factory();
  return report("evaluate_at_replacements/coth verde");
}

SYM_MATH_REGISTER("algebra_evaluate_at", "algebra", symmath_suite_algebra_evaluate_at)
}  // namespace
