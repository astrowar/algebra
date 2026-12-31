// algebra_piecewise_expand — PiecewiseExpand (oraculo wolframscript 12.3):
//   2*Piecewise[{{x,x>0},{-x,x<=0}}] -> Piecewise[{{-2*x,x<=0}}, 2*x]
//   PiecewiseExpand[Piecewise[{{x^2,x>0},{0,True}}]^2] -> Piecewise[{{x^4,x>0}},0]
//   PiecewiseExpand[P1*P2] combina casos com And das condicoes.
// Recorte honesto (ver docs/expand_simplify_replica.md): condicoes preservadas,
// sem simplificacao de condicoes nem reordenacao de casos para `otherwise`.
#include "harness.hpp"

#include <symmath/algebra/expand.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression neg(const Expression& e) { return mul({number(-1), e}); }
Expression N(long long v) { return number(v); }

Expression abs_pw() {
  return piecewise({cond_greater(X(), N(0)), X(), cond_leq(X(), N(0)), neg(X())});
}

void test_distribute_mul_and_add() {
  const Expression expected_mul = piecewise(
      {cond_greater(X(), N(0)), mul({N(2), X()}), cond_leq(X(), N(0)), mul({N(-2), X()})});
  const Expression got_mul = piecewise_expand(mul({N(2), abs_pw()}));
  check(got_mul == expected_mul, "2*|x| piecewise: distribui sobre os casos (oraculo PW1)");
  // equivalent() nao desce em Piecewise (equivalence.cpp): o pin e estrutural.

  const Expression expected_add = piecewise(
      {cond_greater(X(), N(0)), add({X(), N(1)}), cond_leq(X(), N(0)), add({neg(X()), N(1)})});
  check(piecewise_expand(add({abs_pw(), N(1)})) == expected_add,
        "Piecewise + 1: distribui sobre os casos (oraculo PW2)");
}

void test_distribute_pow_and_default() {
  const Expression src = piecewise({cond_greater(X(), N(0)), pow(X(), 2)}, N(0));
  const Expression expected = piecewise({cond_greater(X(), N(0)), pow(X(), 4)}, N(0));
  check(piecewise_expand(pow(src, 2)) == expected,
        "Piecewise^2: expoente inteiro >=0 distribui (oraculo PW4)");

  const Expression with_default = piecewise({cond_greater(X(), N(0)), X()}, N(0));
  const Expression expected_default = piecewise({cond_greater(X(), N(0)), mul({N(3), X()})}, N(0));
  check(piecewise_expand(mul({N(3), with_default})) == expected_default,
        "otherwise distribui como caso (sem condicao)");
  check(piecewise_expand(add({with_default, N(1)})) ==
            piecewise({cond_greater(X(), N(0)), add({X(), N(1)})}, N(1)),
        "otherwise 0+1 dobra para 1 (filtro de zeros no Add)");

  // Expoente inteiro zero: distribui por caso, mas 0^0 permanece pow(0,0) (DEC-13,
  // recusado — o otherwise nao dobra para 1). Expoente inteiro negativo: sem distribuicao.
  check(piecewise_expand(pow(with_default, N(0))) ==
            piecewise({cond_greater(X(), N(0)), pow(X(), N(0))}, pow(N(0), N(0))),
        "expoente 0 distribui por caso: piecewise(pow(x,0), pow(0,0)) — otherwise recusado");
  check(piecewise_expand(pow(with_default, N(-1))) == pow(with_default, N(-1)),
        "expoente -1: sem distribuicao (Pow intacto; distribuicao exige expoente >= 0)");
  // Expoente nao inteiro literal: sem distribuicao, forma fiel.
  check(piecewise_expand(pow(with_default, rational(1, 2))) == pow(with_default, rational(1, 2)),
        "expoente fracionario (no Rational): sem distribuicao (identidade honesta)");
  check(piecewise_expand(pow(with_default, mul({N(1), make_pow(N(2), N(-1))}))) ==
            pow(with_default, mul({N(1), make_pow(N(2), N(-1))})),
        "expoente fracionario na forma do REPL (mul(1, 2^(-1))): sem distribuicao");
}

void test_sum_of_two_piecewise() {
  const Expression pw_y = piecewise({cond_greater(Y(), N(0)), Y(), cond_leq(Y(), N(0)), neg(Y())});
  const Expression got = piecewise_expand(add({abs_pw(), pw_y}));
  const Expression expected = piecewise({
      cond_and({cond_greater(X(), N(0)), cond_greater(Y(), N(0))}), add({X(), Y()}),
      cond_and({cond_greater(X(), N(0)), cond_leq(Y(), N(0))}), add({X(), neg(Y())}),
      cond_and({cond_leq(X(), N(0)), cond_greater(Y(), N(0))}), add({neg(X()), Y()}),
      cond_and({cond_leq(X(), N(0)), cond_leq(Y(), N(0))}), add({neg(X()), neg(Y())})});
  check(got == expected,
        "pw(x) + pw(y): distribui sobre AMBOS os Piecewise (produto cartesiano de casos)");
}

void test_product_of_two_piecewise() {
  const Expression other = piecewise({cond_greater(X(), N(0)), N(1), cond_leq(X(), N(0)), N(2)});
  const Expression got = piecewise_expand(mul({abs_pw(), other}));
  check(is_piecewise(got) && got.args().size() == 8u,
        "produto de dois Piecewise: 4 casos (produto cartesiano)");
// REVIEW(defect)[LIKELY]: got.args()[1] is accessed unconditionally after the size check only records a failure; expected a size guard/early return, otherwise a wrong-size result reads out of bounds.
  check(got.args()[1] == X(), "primeiro caso combinado vale x (x*1, coeficiente dobrado)");
  // Todos os casos: condicoes combinadas com cond_and e valores do produto.
  check(got.args()[0] == cond_and({cond_greater(X(), N(0)), cond_greater(X(), N(0))}),
        "caso combinado carrega cond_and das condicoes");
  check(got.args()[1] == X() && got.args()[3] == mul({N(2), X()}) &&
            got.args()[5] == neg(X()) && got.args()[7] == mul({N(-2), X()}),
        "valores do produto cartesiano: x, 2x, -x, -2x");
  check(got.args()[0] == cond_and({cond_greater(X(), N(0)), cond_greater(X(), N(0))}) &&
            got.args()[2] == cond_and({cond_greater(X(), N(0)), cond_leq(X(), N(0))}) &&
            got.args()[4] == cond_and({cond_leq(X(), N(0)), cond_greater(X(), N(0))}) &&
            got.args()[6] == cond_and({cond_leq(X(), N(0)), cond_leq(X(), N(0))}),
        "condicoes cruzadas: todos os quatro and(...) combinados, incluindo (x<=0, x>0)");
}

void test_recursion_inside_generic_nodes() {
  // Aritmetica DENTRO de um no generico (sin) tambem expande: a distribuicao
  // desce por filhos antes de remontar a cabeca.
  const Expression inner = piecewise({cond_greater(X(), N(0)), X()}, N(0));
  const Expression got = piecewise_expand(make_fn(FnKind::Sin, {add({inner, N(1)})}));
  const Expression expected =
      make_fn(FnKind::Sin, {piecewise({cond_greater(X(), N(0)), add({X(), N(1)})}, N(1))});
  check(got == expected, "piecewise_expand desce em Fn (sin) antes de remontar");
}

void test_identity_and_null() {
  check(piecewise_expand(add({X(), N(1)})) == add({X(), N(1)}),
        "sem Piecewise: identidade");
  check(piecewise_expand(Expression()).is_null(), "entrada nula devolve nula");
}

int symmath_suite_algebra_piecewise_expand() {
  test_distribute_mul_and_add();
  test_sum_of_two_piecewise();
  test_distribute_pow_and_default();
  test_product_of_two_piecewise();
  test_recursion_inside_generic_nodes();
  test_identity_and_null();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("algebra_piecewise_expand", "algebra", symmath_suite_algebra_piecewise_expand)
}  // namespace
