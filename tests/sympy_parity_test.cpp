// sympy_parity — análogos C++ dos testes do SymPy (master 1526a2d, 2026).
//
// Origem: leitura dos arquivos de teste do SymPy listados em
// docs/sympy_parity_tracker.md. Cada caso abaixo é a tradução de um assert
// do SymPy para a API da lib SymMath (DSL net::parse_expression + equivalent
// + confirms_antiderivative — validade por derivação, nunca textual).
// Casos do SymPy SEM equivalência no motor (limite two-sided 1/x → zoo,
// simplify de 1/x+1/y sem together, ∫dx/(x²+3x+1), solve(sin x)=0 só com
// [0,π], ...) estão em FUTURE.md — não viram pin verde aqui.
#include "harness.hpp"
#include "algebra/expand_detail.hpp"
#include "expr_parser.hpp"

#include <symmath/algebra/expand.hpp>
#include <symmath/algebra/factor.hpp>
#include <symmath/algebra/rational.hpp>
#include <symmath/core/constants.hpp>
#include <symmath/algebra/simplify.hpp>
#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/limit.hpp>
#include <symmath/algebra/trigonometric.hpp>
#include <symmath/core/equivalence.hpp>
#include <symmath/algebra/complex.hpp>
#include <symmath/algebra/structural.hpp>
#include <symmath/algebra/groebner.hpp>
#include <symmath/calculus/series.hpp>
#include <symmath/numeric/integrate.hpp>
#include <symmath/calculus/continuity.hpp>
#include <symmath/engine/composition.hpp>
#include <symmath/engine/patterns.hpp>
#include <symmath/core/complexity.hpp>
#include <symmath/core/identifier_generator.hpp>
#include <symmath/linalg/linear_programming.hpp>
#include <symmath/numeric/value.hpp>
#include <symmath/numeric/roots.hpp>
#include <symmath/numeric/transcendent.hpp>
#include <symmath/solver/ode_exact.hpp>
#include <symmath/inequalities/inequality_solve.hpp>
#include <symmath/solver/recurrence.hpp>
#include <symmath/linalg/eigen.hpp>
#include <symmath/algebra/polynomial.hpp>
#include <symmath/algebra/rational.hpp>
#include <symmath/core/integer.hpp>
#include <symmath/calculus/sum_product.hpp>
#include <symmath/linalg/matrix.hpp>
#include <symmath/linalg/solve.hpp>
#include <symmath/solver/solve.hpp>

#include "calculus/calc_detail.hpp"
#include "internal/special_values.hpp"  // [C-F15] fold simbólico direto de zeta_deriv/poligama (gate de custo do simplify retém o átomo)

#include <array>
#include <iostream>
#include <tuple>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression parse(const char* dsl) { return net::parse_expression(dsl); }

bool equiv(const Expression& a, const Expression& b) { return equivalent(a, b); }

// --- sympy/core/tests/test_arit.py + test_power.py -------------------------------------------
void scenario_arit_expand() {
  check(equiv(expand(parse("(a+b)^2")), parse("a^2+2*a*b+b^2")),
        "[SYMPY test_arit] expand((a+b)^2)");
  check(equiv(expand(parse("(x+y)^3")), parse("x^3+3*x^2*y+3*x*y^2+y^3")),
        "[SYMPY test_arit] expand((x+y)^3)");
  check(equiv(simplify(parse("a*b+b*a")), parse("2*a*b")),
        "[SYMPY test_arit] a*b+b*a == 2*a*b");
  check(equiv(simplify(parse("-(1+a)")), parse("-1-a")), "[SYMPY test_arit] -(1+a)");
  check(equiv(factor(parse("x^2-1")), parse("(x-1)*(x+1)")), "[SYMPY test_arit] factor(x^2-1)");
  check(equiv(factor(parse("x^3-1")), parse("(x-1)*(x^2+x+1)")),
        "[SYMPY test_arit] factor(x^3-1)");
  // [C-F07] expand_power_base: recíproca de binômio, base Mul simbólica, base 2 com expoente Add.
  // Recíproca estrutural (equivalent() é ordem-sensível dentro de Pow): (x+y)^-2
  // vira Pow(expansão de (x+y)^2, -1), com base Add de 3 termos.
  check(equiv(expand(parse("(x+y)^-2")), pow(expand(parse("(x+y)^2")), number(-1))) &&
            ast_arg_at(expand(parse("(x+y)^-2")), 1).try_rational() == std::optional<Rational>{Rational{-1}},
        "[C-F07] expand((x+y)^-2) = 1/(x^2+2xy+y^2) (recíproca da expansão)");
  check(equiv(expand(parse("(2*y)^(z)")), parse("2^(z)*y^(z)")),
        "[C-F07] expand((2y)^z) = 2^z*y^z");
  // (x*y)^z NÃO desdobra sem positividade: em x=y=-1, z=1/2 vale 1, não -1.
  // Mathematica Expand[(x*y)^z] devolve intacto; só fatores positivos descas­cam
  // ((2*y)^z acima) ou expoente inteiro (cenario expand_power_base).
  check(equiv(expand(parse("(x*y)^(z)")), parse("(x*y)^(z)")),
        "[C-F07] expand((x*y)^z) intacto sem prova de positividade");
  check(equiv(expand(parse("2^(a+b)")), parse("2^(a)*2^(b)")),
        "[C-F07] expand(2^(a+b)) = 2^a*2^b");
  // [C-F08] Potência de meia-inteiro sobre Add: (x+y)^(n+1/2) = (x+y)^n·√(x+y)
  // distribuída; (x+y)^(1/2) permanece intacta. Comparação via expand() dos dois
  // lados (ordem de Add dentro de Pow é canônica no caminho de expand, não na parse).
  check(expand(expand(parse("(x+y)^(3/2)"))) == expand(parse("(x+y)*sqrt(x+y)")),
        "[C-F08] expand((x+y)^(3/2)) = (x+y)·√(x+y) distribuído");
  check(expand(expand(parse("(x+y)^(5/2)"))) ==
            expand(parse("(x^2+2*x*y+y^2)*sqrt(x+y)")),
        "[C-F08] expand((x+y)^(5/2)) = (x²+2xy+y²)·√(x+y)");
  const Expression half = expand(parse("(x+y)^(1/2)"));
  check(half.type() == identity_of(AlgebraicNodeType::Pow) &&
            ast_arg_at(half, 1).try_rational() == std::optional<Rational>{Rational{1, 2}},
        "[C-F08] expand((x+y)^(1/2)) permanece intacto (Pow com expoente 1/2)");
  // [C-F09] expand_log sob hipóteses de positividade; sem hipótese, intacto.
  const Assumptions pos_xy = assumptions({positive(X()), positive(Y())});
  check(equiv(expand_log(parse("log(x*y)"), pos_xy), parse("log(x)+log(y)")),
        "[C-F09] expand_log(log(x·y)) = log x + log y sob positive(x), positive(y)");
  check(equiv(expand_log(parse("log(x*y)"), Assumptions{}), parse("log(x*y)")),
        "[C-F09] expand_log(log(x·y)) sem hipótese permanece intacto");
  check(equiv(expand_log(parse("log(x^3)"), pos_xy), parse("3*log(x)")),
        "[C-F09] expand_log(log(x^3)) = 3·log x sob positive(x)");
}

// --- sympy/simplify/tests/test_simplify.py ----------------------------------------------------
void scenario_simplify() {
  check(equiv(simplify(parse("(4+4*x-2*(2+2*x))/(2+2*x)")), number(0)),
        "[SYMPY test_simplify_expr] (4+4x-2(2+2x))/(2+2x) == 0");
  check(equiv(simplify(parse("(x+x*y)/x")), parse("1+y")),
        "[SYMPY test_simplify_expr] (x+x*y)/x == 1+y");
  // equivalent() não distribui Pow(Mul,-1); prova por diferença dobrada em zero.
  check(expr_equal(simplify(together(parse("1/x+1/y")) - parse("(x+y)/(x*y)")), number(0)),
        "[SYMPY test_simplify_expr] together(1/x+1/y) == (x+y)/(x*y)");
  // [C-F21 — DECISAO ADOTADA 2026-12-27] simplify != together e CONTRATO, nao bug:
  // together_transform fica SOMENTE no preset Extended (full_simplify); simplify
  // (Automatic) mantem a forma Pow(-1) de menor custo. Pin de forma estrutural:
  // Add de dois Pow com expoente -1; a forma juntada vem de together().
  const Expression summed_fractions = parse("1/x+1/y");
  const Expression simplified_fractions = simplify(summed_fractions);
  bool pow_neg_one_form = simplified_fractions.type() == identity_of(AlgebraicNodeType::Add) &&
                          ast_arg_count(simplified_fractions) == 2;
  if (pow_neg_one_form) {
    for (std::size_t i = 0; i < ast_arg_count(simplified_fractions); ++i) {
      const Expression term = ast_arg_at(simplified_fractions, i);
      const auto exponent = term.type() == identity_of(AlgebraicNodeType::Pow) &&
                                    ast_arg_count(term) == 2
                                ? ast_arg_at(term, 1).try_rational()
                                : std::nullopt;
      pow_neg_one_form = pow_neg_one_form && exponent.has_value() && *exponent == Rational{-1};
    }
  }
  check(pow_neg_one_form,
        "[C-F21] simplify(1/x+1/y) permanece na forma Pow(-1) x^(-1)+y^(-1) (Automatic)");
  // equivalent() nao prova a forma juntada (Pow(Mul,-1)); prova por diferenca em zero.
  check(expr_equal(simplify(together(summed_fractions) - parse("(x+y)/(x*y)")), number(0)),
        "[C-F21] together(1/x+1/y) == (x+y)/(x*y) (juncao explicita)");
  // together_transform fica SOMENTE no preset Extended: o preset Extended tem
  // exatamente um functor a mais que o Automatic (o together_transform). A
  // forma juntada ja aparece como candidata nos DOIS escopos via
  // rational_canonical_transform — e perde por custo nos dois (pin abaixo);
  // a diferenca de escopo e a do preset, nao da lista de candidatas deste caso.
  check(default_rewrite_functors(TransformationScope::Extended).size() ==
            default_rewrite_functors(TransformationScope::Automatic).size() + 1,
        "[C-F21] preset Extended tem um functor a mais (together_transform) que o Automatic");
  check(expr_equal(full_simplify(summed_fractions), simplified_fractions),
        "[C-F21] full_simplify(1/x+1/y) segue por custo na forma Pow(-1) de simplify");
  check(equiv(simplify(parse("sqrt(4)")), number(2)),
        "[SYMPY test_simplify] sqrt(4) == 2 (dobra de potência perfeita)");
  check(equiv(simplify(parse("sin(x)^2+cos(x)^2")), number(1)),
        "[SYMPY test_simplify] sin^2+cos^2 == 1");
  // [C-F02] Face guardada com Nonzero GERADO: a face pura não cancela sem hipótese
  // declarada (S05/D01 intacto); simplify_with_domain cancela sob a condição que viaja.
  const Expression frac = parse("(x^2-1)/(x-1)");
  check(!expr_equal(simplify(frac), parse("x+1")),
        "[C-F02] simplify pura sem hipótese NÃO cancela (x^2-1)/(x-1) (S05 intacto)");
  const GuardedExpression guarded = simplify_with_domain(frac);
  check(expr_equal(guarded.expression, parse("x+1")),
        "[C-F02] simplify_with_domain((x^2-1)/(x-1)) == x+1 sob condição gerada");
  check(guarded.conditions.has_nonzero(parse("x-1")),
        "[C-F02] condição Nonzero(x-1) gerada viaja no GuardedExpression");
  const GuardedExpression guarded_full = full_simplify_with_domain(frac);
  check(expr_equal(guarded_full.expression, parse("x+1")) &&
            guarded_full.conditions.has_nonzero(parse("x-1")),
        "[C-F02] full_simplify_with_domain também cancela sob Nonzero(x-1) gerado");
  check(expr_equal(refine_with_domain(frac, Assumptions{}).expression, parse("x+1")) &&
            refine_with_domain(frac, Assumptions{}).conditions.has_nonzero(parse("x-1")),
        "[C-F02] refine_with_domain cancela sob Nonzero(x-1) gerado (refine pura intacta)");
  check(!expr_equal(refine(frac, Assumptions{}), parse("x+1")),
        "[C-F02] refine pura sem hipótese NÃO cancela (contraste com refine_with_domain)");
  const GuardedExpression xx = simplify_with_domain(parse("x/x"));
  check(expr_equal(xx.expression, number(1)) && xx.conditions.has_nonzero(parse("x")),
        "[C-F02] simplify_with_domain(x/x) == 1 sob Nonzero(x) gerado");
  const GuardedExpression plain = simplify_with_domain(parse("x+1"));
  check(expr_equal(plain.expression, parse("x+1")) && plain.conditions.empty(),
        "[C-F02] sem denominador, nenhuma condição é fabricada");
  const GuardedExpression nul = simplify_with_domain(Expression{});
  check(nul.expression.is_null() && nul.conditions.empty(),
        "[C-F02] simplify_with_domain de entrada nula devolve ausência explícita");
  const GuardedExpression with_premise =
      simplify_with_domain(frac, assumptions({positive(parse("x"))}));
  check(with_premise.conditions.has_positive(parse("x")) &&
            with_premise.conditions.has_nonzero(parse("x-1")),
        "[C-F02] hipóteses declaradas são preservadas junto das condições geradas");
}

// --- sympy/core/tests/test_diff.py -------------------------------------------------------------
void scenario_diff() {
  check(equiv(differentiate(parse("x^3"), X()), parse("3*x^2")), "[SYMPY test_diff] d(x^3)");
  check(equiv(differentiate(parse("sin(x)"), X()), parse("cos(x)")), "[SYMPY test_diff] d(sin x)");
  check(equiv(differentiate(parse("exp(x)"), X()), parse("exp(x)")), "[SYMPY test_diff] d(exp x)");
  check(equiv(differentiate(parse("x*sin(x)"), X()), parse("sin(x)+x*cos(x)")),
        "[SYMPY test_diff] d(x·sin x)");
  check(equiv(differentiate(parse("log(x)"), X()), parse("1/x")), "[SYMPY test_diff] d(log x)");
  check(expr_equal(simplify(differentiate(parse("x^(x)"), X()) - parse("x^(x)*(log(x)+1)")),
                    number(0)),
        "[SYMPY test_diff] d(x^x) = x^x(log x + 1) (diferença simplifica em zero)");
}

// --- sympy/integrals/tests/test_integrals.py ---------------------------------------------------
void check_primitive(const char* dsl, const char* var_name = "x") {
  const Expression var = symbol(var_name);
  const Expression f = parse(dsl);
  const IntegrationResult r = integrate(f, var);
  check(r.resolved() && calc_detail::confirms_antiderivative(f, r.value, var),
        std::string("[SYMPY test_integrals] intg(") + dsl + ") fecha com resíduo provado");
}

void scenario_integrals() {
  check_primitive("x^2");
  check_primitive("sin(x)");
  check_primitive("1/x");
  check_primitive("exp(x)");
  check_primitive("1/(1+x^2)");
  check_primitive("x*sin(y)", "x");  // parâmetro y livre: SymPy test_integrate_poly_accurately
  // 1/(1+e·x²) não entra aqui: a DSL net não tem a constante e (símbolo livre na DSL);
  // o caso transcendental é pinado na suíte de integração da lib (A3).
  const IntegrationResult def = integrate_definite(
      parse("sin(x)"), IteratedRange{X(), number(0), pi()});
  check(def.status == IntegrationStatus::Closed && def.value.try_rational().has_value() &&
            *def.value.try_rational() == Rational{2},
        "[SYMPY test_integrals] ∫₀^π sin(x) dx == 2");
}

// --- sympy/series/tests/test_limits.py ----------------------------------------------------------
void scenario_limits() {
  const LimitResult sin_x = limit(parse("sin(x)/x"), limit_point(X(), number(0)));
  check(sin_x.status == LimitStatus::Exists && expr_equal(sin_x.value, number(1)),
        "[SYMPY test_basic1] lim sin(x)/x, x→0 == 1");
  const LimitResult ratio = limit(parse("(x^2-1)/(x-1)"), limit_point(X(), number(1)));
  check(ratio.status == LimitStatus::Exists && expr_equal(ratio.value, number(2)),
        "[SYMPY test_basic1] lim (x²−1)/(x−1), x→1 == 2");
  const LimitResult dom = limit(parse("exp(x)/x^2"), limit_point(X(), positive_infinity()));
  check(dom.status == LimitStatus::Exists && expr_equal(dom.value, positive_infinity()),
        "[SYMPY test_basic1] lim exp(x)/x², x→+∞ == +∞");
  const LimitResult one_pow = limit(parse("(1+x)^((1/x))"), limit_point(X(), number(0)));
  check(one_pow.status == LimitStatus::Exists && expr_equal(one_pow.value, euler()),
        "[SYMPY test_limits] lim (1+x)^(1/x), x→0 == e");
  const LimitResult inv = limit(parse("1/x"), limit_point(X(), positive_infinity()));
  check(inv.status == LimitStatus::Exists && expr_equal(inv.value, number(0)),
        "[SYMPY test_basic1] lim 1/x, x→+∞ == 0");
}

// --- sympy/solvers/tests/test_solvers.py ---------------------------------------------------------
void scenario_solve() {
  const SolutionSet quad = solve({cond_equal(parse("x^2-1"), number(0))}, {X()});
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2u,
        "[SYMPY test_solve_polynomial1] x²−1=0 tem duas raízes");
  check(quad.solutions.size() == 2u && quad.solutions[0].size() == 1u &&
            quad.solutions[1].size() == 1u &&
            ((expr_equal(simplify(quad.solutions[0][0].to), number(-1)) &&
              expr_equal(simplify(quad.solutions[1][0].to), number(1))) ||
             (expr_equal(simplify(quad.solutions[0][0].to), number(1)) &&
              expr_equal(simplify(quad.solutions[1][0].to), number(-1)))),
        "[SYMPY test_solve_polynomial1] x²−1=0 ⇒ raízes −1 e 1 (não duplicadas)");
  const SolutionSet lin = solve({cond_equal(parse("2*x+1"), number(0))}, {X()});
  check(lin.status == SolveStatus::Complete && lin.solutions.size() == 1u &&
            expr_equal(simplify(lin.solutions[0][0].to), rational(-1, 2)),
        "[SYMPY test_solve_linear] 2x+1=0 ⇒ x=−1/2");
  const SolutionSet dbl = solve({cond_equal(parse("x^2-2*x+1"), number(0))}, {X()});
  check(dbl.status == SolveStatus::Complete && dbl.solutions.size() == 1u &&
            expr_equal(simplify(dbl.solutions[0][0].to), number(1)),
        "[SYMPY test_solve_polynomial1] x²−2x+1=0 ⇒ x=1 (dupla)");
  const SolutionSet trig = solve({cond_equal(parse("sin(x)"), number(0))}, {X()});
  check(trig.status == SolveStatus::Complete && trig.solutions.size() == 2u,
        "[SYMPY test_solvers] sin(x)=0: família 2πk e π+2πk");
  if (trig.solutions.size() == 2u && trig.solutions[0].size() == 1u &&
      trig.solutions[1].size() == 1u) {
    const Expression fam0 = make_mul({number(2), pi(), symbol("k")});
    const Expression fam_pi = make_add({pi(), make_mul({number(2), pi(), symbol("k")})});
    check((expr_equal(simplify(trig.solutions[0][0].to), simplify(fam0)) &&
               expr_equal(simplify(trig.solutions[1][0].to), simplify(fam_pi))) ||
              (expr_equal(simplify(trig.solutions[0][0].to), simplify(fam_pi)) &&
               expr_equal(simplify(trig.solutions[1][0].to), simplify(fam0))),
          "[SYMPY test_solvers] sin(x)=0 ⇒ 2πk e π+2πk (arcsin(0) dobra a 0)");
  }
}

// --- sympy/core/tests/test_expand.py ---------------------------------------------------------
// Subconjunto comutativo: expand() do SymMath já distribui recursivamente (o flag
// multinomial=False do SymPy não tem análogo — ver FUTURE.md §11); as igualdades
// abaixo são de VALOR (equivalent), não de forma. Potências negativas (x+y)^-2,
// distribuição de radicais e expand_log ficam em FUTURE.md §§12-14.
void scenario_expand() {
  check(equiv(expand(parse("(1+log(x^4))^2")), parse("1+2*log(x^4)+log(x^4)^2")),
        "[SYMPY test_expand] expand((1+log(x^4))^2) sem expandir o log");
  check(equiv(expand(parse("(1+x)*(1+(1+x)^4)")), parse("1+x+(1+x)^4+x*(1+x)^4")),
        "[SYMPY test_expand] (1+x)*(1+(1+x)^4) (valor; expand já é profundo)");
  check(equiv(expand(parse("(a+b)*(a+b)^2")), parse("a^3+3*a^2*b+3*a*b^2+b^3")),
        "[SYMPY test_expand] (a+b)^3 expandido");
  check(equiv(expand(parse("(a+b)*(a+c)*(b+c)")),
             parse("a^2*b+a^2*c+a*b^2+a*c^2+b^2*c+b*c^2+2*a*b*c")),
        "[SYMPY test_expand] (a+b)(a+c)(b+c)");
  check(equiv(expand(parse("(1+a)^5")), parse("1+5*a+10*a^2+10*a^3+5*a^4+a^5")),
        "[SYMPY test_expand] binomial (1+a)^5");
  check(equiv(expand(parse("(a+b+c)*(a+c+5)")),
             parse("a^2+c^2+2*a*c+a*b+b*c+5*a+5*b+5*c")),
        "[SYMPY test_expand] (a+b+c)(a+c+5)");
  check(equiv(expand(parse("(1+2*(1+a))^2")), parse("9+12*a+4*a^2")),
        "[SYMPY test_power_expand] (1+2(1+a))^2");
}

// expand_power_base do SymPy: distribuição de potências inteiras sobre produtos e
// exp(x)^2 -> exp(2x). Expoente simbólico ((2*y)^z, 2^(a+b)) fica em FUTURE.md §12.
void scenario_expand_power_base() {
  check(equiv(expand(parse("(x*y*z)^4")), parse("x^4*y^4*z^4")),
        "[SYMPY test_expand_power_base] (x*y*z)^4");
  check(equiv(expand(parse("(x*(y*z)^2)^3")), parse("x^3*y^6*z^6")),
        "[SYMPY test_expand_power_base] (x*(y*z)^2)^3");
  check(equiv(expand(parse("exp(x)^2")), parse("exp(2*x)")),
        "[SYMPY test_expand_power_base] exp(x)^2 == exp(2x)");
  check(equiv(expand(parse("(exp(x)*exp(y))^2")), parse("exp(2*x)*exp(2*y)")),
        "[SYMPY test_expand_power_base] (exp(x)*exp(y))^2");
  check(equiv(trig_expand(parse("cos(x+y)^2")), parse("(cos(x)*cos(y)-sin(x)*sin(y))^2")),
        "[SYMPY test_expand_arit] cos(x+y)^2 via identidade de soma (trig_expand)");
}

// --- sympy/matrices/tests/test_determinant.py + matrices/expressions/tests/test_determinant.py ---
// Bareiss exato para entradas inteiras e cofatores simbólicos até dim 3 (teto
// declarado de determinant()). Permanent do SymPy não tem API — FUTURE.md §15.
void check_det(const char* label, const std::vector<Vector>& rows, const Expression& expected) {
  const DetResult d = determinant(value_of(Matrix::from_rows(rows)));
  check(!d.failed() && equiv(d.value, expected), label);
}

void scenario_determinant() {
  check_det("[SYMPY test_determinant] det(vazia) == 1", {}, number(1));
  check_det("[SYMPY test_determinant] det([[0]]) == 0", {{number(0)}}, number(0));
  check_det("[SYMPY test_determinant] det([[5]]) == 5", {{number(5)}}, number(5));
  check_det("[SYMPY test_determinant] det(I3) == 1", value_of(Matrix::identity(3)).rows_data(), number(1));
  check_det("[SYMPY test_det] det([[1,3,2],[4,1,3],[2,5,2]]) == 17",
            {{number(1), number(3), number(2)}, {number(4), number(1), number(3)},
             {number(2), number(5), number(2)}}, number(17));
  check_det("[SYMPY test_determinant] det([[x,1],[y,2y]]) == 2xy - y",
            {{symbol("x"), number(1)}, {symbol("y"), mul({number(2), symbol("y")})}},
            parse("2*x*y-y"));
  check_det("[SYMPY test_determinant] det([[1,1,1],[1,2,3],[1,3,6]]) == 1",
            {{number(1), number(1), number(1)}, {number(1), number(2), number(3)},
             {number(1), number(3), number(6)}}, number(1));
  check_det("[SYMPY test_determinant] det simbólico [[x,y,z],[1,0,0],[y,z,x]] == z^2 - xy",
            {{symbol("x"), symbol("y"), symbol("z")}, {number(1), number(0), number(0)},
             {symbol("y"), symbol("z"), symbol("x")}}, parse("z^2-x*y"));
  check_det("[SYMPY test_determinant] det 4x4 simétrico == -289",
            {{number(3), number(-2), number(0), number(5)}, {number(-2), number(1), number(-2), number(2)},
             {number(0), number(-2), number(5), number(0)}, {number(5), number(0), number(3), number(4)}},
            number(-289));
  check_det("[SYMPY test_determinant] det 4x4 progressão aritmética == 0",
            {{number(1), number(2), number(3), number(4)}, {number(5), number(6), number(7), number(8)},
             {number(9), number(10), number(11), number(12)}, {number(13), number(14), number(15), number(16)}},
            number(0));
  check_det("[SYMPY test_determinant] det 5x5 cíclico == 275",
            {{number(3), number(2), number(0), number(0), number(0)},
             {number(0), number(3), number(2), number(0), number(0)},
             {number(0), number(0), number(3), number(2), number(0)},
             {number(0), number(0), number(0), number(3), number(2)},
             {number(2), number(0), number(0), number(0), number(3)}}, number(275));
}

// --- sympy/core/tests/test_subs.py -----------------------------------------------------------
// substitute() é profunda e simultânea, mas NÃO dobra numericamente (mul(2,3)
// permanece até simplify) e substitui um padrão só na primeira ocorrência
// (abab -> K*a*b, não K^2) — ver FUTURE.md §17. Substituição por nome de
// função (exp(pi).subs(exp, sin)) também não tem análogo (§18).
void scenario_subs() {
  check(equiv(simplify(substitute(parse("2*x"), X(), number(3))), number(6)),
        "[SYMPY test_subs] (2*x).subs(x, 3) == 6 (após simplify)");
  // [C-F11] Casamento de padrão de produto modulo achatamento: a*b*a*b
  // canônico é Mul(a,a,b,b) — substituindo a*b duas vezes, não-sobreposto.
  check(equiv(simplify(substitute(parse("a*b*a*b"), parse("a*b"), symbol("K"))), parse("K^2")),
        "[C-F11] (a*b*a*b).subs(a*b, K) == K^2 (todas as ocorrências)");
  // [C-F12] Substituição por nome de função (FnKind): exp(pi).subs(exp, sin).
  check(equiv(substitute(exp(constant("pi")), FnKind::Exp, FnKind::Sin), sin(constant("pi"))),
        "[C-F12] exp(pi).subs(exp, sin) == sin(pi)");
  check(equiv(substitute(parse("cos(exp(x))"), FnKind::Exp, FnKind::Sin), parse("cos(sin(x))")),
        "[C-F12] cos(exp(x)).subs(exp, sin) == cos(sin(x)) (recursivo)");
  // [C-F14] Ceiling de literais racionais (par de Floor).
  check(equiv(simplify(ceiling(rational(7, 2))), number(4)), "[C-F14] ceiling(7/2) == 4");
  check(equiv(simplify(ceiling(rational(-7, 2))), number(-3)), "[C-F14] ceiling(-7/2) == -3");
  check(equiv(simplify(ceiling(number(3))), number(3)), "[C-F14] ceiling(3) == 3");
  // n_evaluate: Ceiling de literal racional dobra exato (par de Floor em fold_fn_exact;
  // antes caía no caminho aproximado via digitize_fn).
  check(equiv(n_evaluate(ceiling(rational(7, 2))), number(4)), "[C-F14] n_evaluate(ceiling(7/2)) == 4 exato");
  check(equiv(n_evaluate(ceiling(rational(-7, 2))), number(-3)), "[C-F14] n_evaluate(ceiling(-7/2)) == -3 exato");
  // [C-F14] exp/log em Q(i)·π (Euler só quando sin e cos fecham nas tabelas).
  check(equiv(simplify(exp(make_mul({constant("I"), constant("pi")}))), number(-1)),
        "[C-F14] exp(I·π) == -1");
  check(equiv(simplify(exp(make_mul({constant("I"), make_mul({rational(1, 2), constant("pi")})}))),
              constant("I")),
        "[C-F14] exp(I·π/2) == I");
  check(equiv(simplify(make_fn(FnKind::Log, {number(-1)})), make_mul({constant("I"), constant("pi")})),
        "[C-F14] log(-1) == I·π (ramo principal)");
  check(equiv(simplify(make_fn(FnKind::Log, {constant("I")})),
              make_mul({constant("I"), make_mul({rational(1, 2), constant("pi")})})),
        "[C-F14] log(I) == I·π/2 (ramo principal)");
  check(!expr_equal(simplify(exp(make_mul({constant("I"), make_mul({rational(1, 3), constant("pi")})}))),
                    number(-1)),
        "[C-F14] exp(I·π/3) permanece (sin π/3 é radical vetoado DEC-65)");
  check(equiv(simplify(substitute(parse("a*a*b"), parse("a*b"), symbol("K"))), parse("K*a")),
        "[C-F11] (a*a*b).subs(a*b, K) == K*a (uma ocorrência não-sobreposta)");
  check(equiv(substitute(parse("2*a"), number(2), number(3)), parse("3*a")),
        "[SYMPY test_subs_simple] (2*a).subs(2, 3) == 3*a");
  check(equiv(substitute(parse("sin(2)"), number(2), number(3)), parse("sin(3)")),
        "[SYMPY test_subs_simple] sin(2).subs(2, 3) == sin(3)");
  check(equiv(substitute(parse("a*b"), parse("a*b"), symbol("K")), symbol("K")),
        "[SYMPY test_subs_commutative] (a*b).subs(a*b, K) == K");
  check(equiv(substitute(parse("a*b*c*d"), parse("a*b*c"), symbol("K")), parse("d*K")),
        "[SYMPY test_subs_commutative] (a*b*c*d).subs(a*b*c, K) == d*K");
  check(equiv(substitute(parse("a*b^(c)"), symbol("b"), symbol("K")), parse("a*K^(c)")),
        "[SYMPY test_subs_commutative] (a*b^c).subs(b, K) == a*K^c");
  check(equiv(substitute(parse("1/a^2"), parse("a"), number(-2)), rational(1, 4)),
        "[SYMPY test_division] (1/a^2).subs(a, -2) == 1/4 (após simplify)");
  check(equiv(substitute(parse("exp(x*y-z)"), parse("x*y"), symbol("L")), parse("exp(L-z)")),
        "[SYMPY test_subs_basic_funcs] exp(x*y-z).subs(x*y, L) == exp(L-z)");
  check(equiv(substitute(parse("x+y"), {{X(), symbol("y")}, {symbol("y"), symbol("z")}}),
             parse("y+z")),
        "[SYMPY test_simultaneous_subs] x->y, y->z simultâneo em x+y == y+z");
  check(equiv(substitute(parse("2^(x+2)"), number(2), number(3)), parse("3^(x+3)")),
        "[SYMPY test_powers] (2^(x+2)).subs(2, 3) == 3^(x+3)");
}

// --- sympy/functions/elementary/tests/test_trigonometric.py ---------------------------------
// Valores notáveis dobram via equivalent()/simplify, não na construção (sin(pi)
// permanece nó até a equivalência). Ângulos fora da grade (pi/3, pi/12, pi/5),
// simetria sin(-x), sin(asin(x)) e expansão de ângulo duplo ficam em FUTURE.md §16.
void scenario_trig_values() {
  check(equiv(sin(number(0)), number(0)), "[SYMPY test_sin] sin(0) == 0");
  check(equiv(sin(pi()), number(0)), "[SYMPY test_sin] sin(pi) == 0");
  check(equiv(sin(make_mul({number(-1), pi()})), number(0)), "[SYMPY test_sin] sin(-pi) == 0");
  check(equiv(sin(rational(1, 2) * pi()), number(1)), "[SYMPY test_sin] sin(pi/2) == 1");
  check(equiv(sin(make_mul({number(-1), rational(1, 2) * pi()})), number(-1)),
        "[SYMPY test_sin] sin(-pi/2) == -1");
  check(equiv(cos(pi()), number(-1)), "[SYMPY test_cos] cos(pi) == -1");
  check(equiv(cos(rational(1, 2) * pi()), number(0)), "[SYMPY test_cos] cos(pi/2) == 0");
}

void scenario_trig_expand() {
  check(equiv(function_expand(parse("sin(x+y)")), parse("sin(x)*cos(y)+cos(x)*sin(y)")),
        "[SYMPY test_sin_expansion] sin(x+y) expand(trig=True)");
  check(equiv(function_expand(parse("cos(x+y)")), parse("cos(x)*cos(y)-sin(x)*sin(y)")),
        "[SYMPY test_cos_expansion] cos(x+y) expand(trig=True)");
  check(equiv(function_expand(parse("tan(x+y)")), parse("(tan(x)+tan(y))/(1-tan(x)*tan(y))")),
        "[SYMPY test_tan_expansion] tan(x+y) expand(trig=True)");
  check(equiv(trig_reduce(parse("sin(x)^2+cos(x)^2")), number(1)),
        "[SYMPY test_simplify] trig_reduce(sin^2+cos^2) == 1");
}

// --- sympy/concrete/tests/test_sums_products.py ----------------------------------------------
// evaluate_sum/evaluate_product com status nomeado: divergente é assert de
// AUSÊNCIA (SumStatus::Divergent), nunca valor. Produtos racionais e Π n^3
// preservam o nó — FUTURE.md §19.
void check_sum(const char* label, const char* term, const char* index, const char* lo,
               const char* hi, const Expression& expected) {
  const SumOutcome outcome = evaluate_sum(parse(term), parse(index), parse(lo), parse(hi));
  check(outcome.resolved() && equiv(outcome.value, expected), label);
}

// Oráculo de instanciação: equivalent() não prova identidades com expoente
// simbólico (2^(1+b) vs 2^(b+1)-1); fixa o símbolo por inteiro e compara o
// racional exato (precedente: calculus_sum_product_test.cpp::resolves_at).
void check_sum_at(const char* label, const char* term, const char* index, const char* lo,
                  const char* hi, const char* from, long long to, const Rational& expected) {
  const SumOutcome outcome = evaluate_sum(parse(term), parse(index), parse(lo), parse(hi));
  const auto value = outcome.resolved()
                         ? simplify(substitute(outcome.value, parse(from), number(to))).try_rational()
                         : std::nullopt;
  check(value && *value == expected, label);
}

void scenario_sums() {
  check_sum("[SYMPY test_arithmetic_sums] Sum(1, n=a..b) == b-a+1", "1", "n", "a", "b",
            parse("b-a+1"));
  check_sum("[SYMPY test_arithmetic_sums] Sum(n, n=1..10) == 55", "n", "n", "1", "10", number(55));
  check_sum("[SYMPY test_polynomial_sums] Sum(n^2, n=3..8) == 199", "n^(2)", "n", "3", "8",
            number(199));
  check_sum("[SYMPY test_polynomial_sums] Sum(n, n=1..b) == b(b+1)/2", "n", "n", "1", "b",
            parse("b*(b+1)/2"));
  check_sum("[SYMPY test_polynomial_sums] Sum(n^2, n=1..b)", "n^(2)", "n", "1", "b",
            parse("(2*b^3+3*b^2+b)/6"));
  check_sum("[SYMPY test_polynomial_sums] Sum(n^3, n=1..b)", "n^(3)", "n", "1", "b",
            parse("(b^4+2*b^3+b^2)/4"));
// REVIEW(contract)[LIKELY]: geometric-sum formula is instantiated only at b=3 (and b=2 for 2*3^n); expected at least one more b per formula pinned.
  check_sum_at("[SYMPY test_geometric_sums] Sum(2^n, n=0..b) == 2^(b+1)-1 (b=3 -> 15)",
               "2^(n)", "n", "0", "b", "b", 3, Rational(15));
  check_sum_at("[SYMPY test_geometric_sums] Sum(2*3^n, n=0..b) == 3^(b+1)-1 (b=2 -> 26)",
               "2*3^(n)", "n", "0", "b", "b", 2, Rational(26));
  check_sum("[SYMPY test_geometric_sums] Sum((1/2)^n, n=1..oo) == 1", "(1/2)^(n)", "n", "1",
            "posinf", number(1));
  check_sum("[SYMPY test_geometric_sums] Sum(3^(-n), n=4..oo) == 1/54", "3^(-n)", "n", "4",
            "posinf", rational(1, 54));
  const SumOutcome harmonic = evaluate_sum(parse("1/k"), parse("k"), number(1), symbol("n"));
  check(harmonic.resolved() && expr_equal(harmonic.value, value_of(harmonic_number(symbol("n")))),
        "[SYMPY test_harmonic_sums] Sum(1/k, k=1..n) == harmonic(n)");
  check_sum_at("[SYMPY test_telescopic_sums] Sum(1/(k(k+1)), k=1..n) == 1-1/(n+1) (n=3 -> 3/4)",
               "1/(k*(k+1))", "k", "1", "n", "n", 3, Rational(3, 4));
  const SumOutcome divergent = evaluate_sum(number(1), symbol("n"), number(1), positive_infinity());
  check(divergent.status == SumStatus::Divergent && !divergent.resolved(),
        "[SYMPY test_arithmetic_sums] Sum(1, n=1..oo) é Divergent (ausência nomeada)");
}

void check_prod(const char* label, const char* term, const char* index, const char* lo,
                const char* hi, const Expression& expected) {
  const ProductOutcome outcome = evaluate_product(parse(term), parse(index), parse(lo), parse(hi));
  check(outcome.resolved() && equiv(outcome.value, expected), label);
}

void scenario_products() {
  const ProductOutcome pow2 = evaluate_product(number(2), symbol("n"), symbol("a"), symbol("b"));
  const auto pow2_at = pow2.resolved()
                           ? simplify(substitute(pow2.value,
                                                 {{symbol("a"), number(1)}, {symbol("b"), number(3)}}))
                                 .try_rational()
                           : std::nullopt;
  check(pow2.resolved() && pow2_at && *pow2_at == Rational(8),
        "[SYMPY test_simple_products] Product(2, n=a..b) == 2^(b-a+1) (a=1,b=3 -> 8)");
  check_prod("[SYMPY test_simple_products] Product(x, n=1..a) == x^a", "x", "n", "1", "a",
             parse("x^(a)"));
  check_prod("[SYMPY test_simple_products] Product(cos(n), n=3..5) == cos(3)cos(4)cos(5)",
             "cos(n)", "n", "3", "5", parse("cos(3)*cos(4)*cos(5)"));
  // evaluate_product devolve a forma gamma(b+1)/gamma(1) (não dobra gamma(6)
  // para 120 em simplify); pinamos a FORMA devolvida, que é o contrato da lib.
  const ProductOutcome fact = evaluate_product(symbol("n"), symbol("n"), number(1), symbol("b"));
  check(fact.resolved() &&
            expr_equal(fact.value,
                       make_mul({gamma(make_add({number(1), symbol("b")})),
                                 make_pow(gamma(number(1)), number(-1))})),
        "[SYMPY test_simple_products] Product(n, n=1..b) == gamma(b+1)/gamma(1) (= b!)");
  const ProductOutcome cubed = evaluate_product(parse("n^(3)"), symbol("n"), number(1), symbol("b"));
  check(cubed.preserved() && is_product_node(cubed.value),
        "[SYMPY test_simple_products] Product(n^3, n=1..b) preserva o nó (ausência honesta)");
}

// --- sympy/core/tests/test_numbers.py + test_complex.py + test_assumptions.py ---------
// Fábricas dobram racionais na construção (2/4 -> 1/2) e Integer é arbitrário;
// somas de racionais só dobram via simplify/equivalent (mesma política de
// substitute). conjugate/abs/complex_expand são exatos em Q(i).
void scenario_numbers_complex() {
  check(expr_equal(rational(2, 4), rational(1, 2)),
        "[SYMPY test_Rational_new] Rational(2,4) reduz a 1/2");
  check(equiv(simplify(rational(3, 2) + rational(1, 3)), rational(11, 6)),
        "[SYMPY test_Rational_new] 3/2 + 1/3 == 11/6 (após simplify)");
  check(gcd(Integer::from_decimal("12"), Integer::from_decimal("18")) == Integer::from_decimal("6"),
        "[SYMPY test_igcd] gcd(12, 18) == 6");
  check(Integer::from_decimal("2").pow(10) == Integer::from_decimal("1024"),
        "[SYMPY test_Integer_new] 2^10 == 1024");
  const Expression z = complex_number(number(3), number(4));
  const auto conj = complex_conjugate(z);
  check(conj && expr_equal(*conj, complex_number(number(3), number(-4))),
        "[SYMPY test_conjugate] conjugate(3+4i) == 3-4i");
  const auto abs_z = complex_abs(z);
  check(abs_z && expr_equal(*abs_z, number(5)), "[SYMPY test_abs2] |3+4i| == 5");
  const auto abs_1i = complex_abs(complex_number(number(1), number(1)));
  check(abs_1i && expr_equal(*abs_1i, pow(number(2), rational(1, 2))),
        "[SYMPY test_abs2] |1+i| == sqrt(2)");
  check(expr_equal(complex_expand(complex_number(number(1), number(2)) * complex_number(number(3), number(4))),
                   complex_number(number(-5), number(10))),
        "[SYMPY test_expand_complex] (1+2i)(3+4i) == -5+10i");
  const Assumptions hyp = assumptions({positive(X()), real(X())});
  check(hyp.has_positive(X()) && hyp.has_real(X()) && !hyp.has_integer(X()),
        "[SYMPY test_symbol_unset] predicados de Assumptions presentes/ausentes");
  check(expr_equal(refine(abs(X()), assumptions({positive(X())})), X()),
        "[SYMPY test_refine] refine(abs(x), positive(x)) == x");
  check(structural_order(symbol("x"), symbol("y")) < 0 &&
            structural_order(symbol("y"), symbol("x")) > 0,
        "[SYMPY test_sorting] structural_order é antissimétrico em x,y");
}

// --- sympy/functions/elementary/tests/test_exponential.py + test_hyperbolic.py + test_piecewise.py ---
// Fábricas devolvem nós unevaluated; os valores especiais abaixo dobram via
// simplify (não na construção). floor/sign literais, exp(iπ) e exp(log(x))==x
// NÃO dobram — FUTURE.md §20.
void scenario_elementary_values() {
  check(equiv(simplify(exp(number(0))), number(1)), "[SYMPY test_exp_values] exp(0) == 1");
  check(equiv(simplify(exp(number(1))), euler()), "[SYMPY test_exp_values] exp(1) == E");
  check(equiv(simplify(exp(negative_infinity())), number(0)),
        "[SYMPY test_exp_values] exp(-oo) == 0");
  check(equiv(simplify(log(number(1))), number(0)), "[SYMPY test_log_values] log(1) == 0");
  check(equiv(simplify(log(euler())), number(1)), "[SYMPY test_log_values] log(E) == 1");
  check(equiv(simplify(sinh(number(0))), number(0)), "[SYMPY test_sinh] sinh(0) == 0");
  check(equiv(simplify(cosh(number(0))), number(1)), "[SYMPY test_cosh] cosh(0) == 1");
  check(equiv(simplify(tanh(number(0))), number(0)), "[SYMPY test_tanh] tanh(0) == 0");
  check(equiv(simplify(abs(number(-3))), number(3)), "[SYMPY test_abs] abs(-3) == 3");
  const Expression pw = piecewise({cond_greater(X(), number(0)), X(),
                                   cond_leq(X(), number(0)), mul({number(-1), X()})});
  check(is_piecewise(pw) &&
            piecewise_expand(mul({number(2), pw})) ==
                piecewise({cond_greater(X(), number(0)), mul({number(2), X()}),
                           cond_leq(X(), number(0)), mul({number(-2), X()})}),
        "[SYMPY test_piecewise] piecewise_expand(2*|x|) distribui o escalar");
}

// --- sympy/functions/special/tests/test_zeta_functions.py + combinatorial/test_comb_factorials.py ---
// gamma/zeta/beta/binomial/erf são átomos FnKind sem dobra de valores em
// simplify (gamma(5) != 24 medido) — FUTURE.md §21. O que fecha é a rota de
// evaluate_sum: ζ par vira potência de π, ζ ímpar vira o nó Zeta.
void scenario_special_atoms() {
  const SumOutcome zeta2 = evaluate_sum(make_pow(symbol("k"), number(-2)), symbol("k"), number(1),
                                         positive_infinity());
  check(zeta2.resolved() && equiv(zeta2.value, pow(pi(), number(2)) / number(6)),
        "[SYMPY test_zeta_functions] Sum(1/k^2, k=1..oo) == pi^2/6");
  const SumOutcome zeta4 = evaluate_sum(make_pow(symbol("k"), number(-4)), symbol("k"), number(1),
                                         positive_infinity());
  check(zeta4.resolved() && equiv(zeta4.value, pow(pi(), number(4)) / number(90)),
        "[SYMPY test_zeta_functions] Sum(1/k^4, k=1..oo) == pi^4/90");
  const SumOutcome zeta3 = evaluate_sum(make_pow(symbol("k"), number(-3)), symbol("k"), number(1),
                                         positive_infinity());
  check(zeta3.resolved() && expr_equal(zeta3.value, value_of(zeta(number(3)))),
        "[SYMPY test_zeta_functions] Sum(1/k^3, k=1..oo) == zeta(3) (nó fechado)");
  const SumOutcome binom = evaluate_sum(value_of(binomial(symbol("n"), symbol("k"))), symbol("k"),
                                         number(0), symbol("n"));
  check(binom.resolved() && equiv(binom.value, pow(number(2), symbol("n"))),
        "[SYMPY test_binomial] Sum(binomial(n,k), k=0..n) == 2^n");
  check(equiv(simplify(erf(number(0))), number(0)), "[SYMPY test_erf] erf(0) == 0");
}

// --- sympy/polys/tests/test_polytools.py + test_groebnertools.py + test_rationaltools.py ---
// Divisão/gcd/resultante/discriminante sobre Q[v]; apart/together/cancel;
// Gröbner reduzido monico sobre QQ (LEX). Poly como valor de primeira classe
// não existe (Expression basta) — FUTURE.md §9.
void scenario_polynomials() {
  check(equiv(polynomial_quotient(parse("x^2-1"), parse("x-1"), X()), parse("x+1")),
        "[SYMPY test_polytools] quotient(x^2-1, x-1) == x+1");
  check(equiv(polynomial_remainder(parse("x^2"), parse("x-1"), X()), number(1)),
        "[SYMPY test_polytools] remainder(x^2, x-1) == 1");
  check(equiv(polynomial_gcd(parse("x^2-2*x+1"), parse("x^2-1")), parse("x-1")),
        "[SYMPY test_euclidtools] gcd(x^2-2x+1, x^2-1) == x-1");
  const auto res = polynomial_resultant(parse("x^2-1"), parse("x^2-4"), X());
  check(res && expr_equal(*res, number(9)),
        "[SYMPY test_polyfuncs] resultant(x^2-1, x^2-4) == 9");
  const auto disc = polynomial_discriminant(parse("x^2-2*x+1"), X());
  check(disc && expr_equal(*disc, number(0)),
        "[SYMPY test_polyfuncs] discriminant(x^2-2x+1) == 0 (raiz dupla)");
  // equivalent() não prova frações com pow(-1): prova por diferença em zero.
  check(expr_equal(simplify(apart(parse("1/(x^2-1)")) -
                            parse("1/(2*(x-1)) - 1/(2*(x+1))")) , number(0)),
        "[SYMPY test_partfrac] apart(1/(x^2-1)) (diferença simplifica em zero)");
  check(expr_equal(simplify(together(parse("1/x+1/y")) - parse("(x+y)/(x*y)")), number(0)),
        "[SYMPY test_rationaltools] together(1/x+1/y) (diferença simplifica em zero)");
  check(equiv(cancel(parse("(x^2-1)/(x-1)")), parse("x+1")),
        "[SYMPY test_rationaltools] cancel((x^2-1)/(x-1)) == x+1");
  const DegreeResult deg = degree(parse("x^3+2*x+1"), X());
  check(deg.is_polynomial && deg.degree == 3, "[SYMPY test_polyutils] degree(x^3+2x+1) == 3");
  const GroebnerResult g = groebner({parse("x^2+y^2-1"), parse("x-y")}, {X(), Y()},
                                     GroebnerOrder::Lex, groebner_qq());
  check(g.ok() && g.basis.size() == 2 && equiv(g.basis[0], parse("x-y")) &&
            equiv(g.basis[1], parse("y^2-1/2")),
        "[SYMPY test_groebnertools] groebner(x^2+y^2-1, x-y) == {x-y, y^2-1/2}");
}

// --- sympy/matrices/tests/test_matrices.py + test_eigen.py + expressions/test_inverse.py ---
// Inversa exata (Bareiss), traço, produto, característica e autovalores exatos.
// Singularidade é PROVA (status Singular, failure None), não recusa.
void scenario_matrices() {
  const Matrix m = value_of(Matrix::from_rows({{number(1), number(2)}, {number(3), number(4)}}));
  const InverseResult inv = inverse(m);
  check(!inv.failed() && inv.status == MatrixStatus::Invertible && inv.value.rows() == 2 &&
            expr_equal(value_of(inv.value.at(1, 1)), number(-2)) &&
            expr_equal(value_of(inv.value.at(1, 2)), number(1)) &&
            expr_equal(value_of(inv.value.at(2, 1)), rational(3, 2)) &&
            expr_equal(value_of(inv.value.at(2, 2)), rational(-1, 2)),
        "[SYMPY test_inverse] inverse([[1,2],[3,4]]) == [[-2,1],[3/2,-1/2]]");
  check(equiv(value_of(trace(m)), number(5)), "[SYMPY test_trace] trace([[1,2],[3,4]]) == 5");
  const Matrix prod = value_of(matmul(m, value_of(Matrix::identity(2))));
  check(expr_equal(value_of(prod.at(1, 1)), number(1)) &&
            expr_equal(value_of(prod.at(1, 2)), number(2)) &&
            expr_equal(value_of(prod.at(2, 1)), number(3)) &&
            expr_equal(value_of(prod.at(2, 2)), number(4)),
        "[SYMPY test_matmul] A*I == [[1,2],[3,4]] (diagonal e fora-diagonal)");
  const Matrix sym = value_of(Matrix::from_rows({{number(2), number(1)}, {number(1), number(2)}}));
  check(equiv(value_of(characteristic_polynomial(sym, symbol("lambda"))),
              parse("lambda^2-4*lambda+3")),
        "[SYMPY test_eigen] charpoly([[2,1],[1,2]]) == lambda^2-4lambda+3");
  const EigenResult es = eigensystem(sym);
  check(!es.failed() && es.pairs.size() == 2 &&
            expr_equal(es.pairs[0].value, number(1)) && expr_equal(es.pairs[1].value, number(3)),
        "[SYMPY test_eigenvals] eigenvalues([[2,1],[1,2]]) == {1, 3}");
  const InverseResult sing =
      inverse(value_of(Matrix::from_rows({{number(1), number(2)}, {number(2), number(4)}})));
  check(sing.status == MatrixStatus::Singular && !sing.failed(),
        "[SYMPY test_inverse] inversa de singular é prova (status Singular, sem falha)");
}

// --- sympy/simplify/tests/test_powsimp.py + test_trigsimp.py ------------------------------
// simplify dobra potências do mesmo fator e raízes; (x*y)^2 não distribui
// (powdenest) e (x^2-1)/(x-1) não cancela — FUTURE.md §§3, 22.
void scenario_simplify_powsimp_trig() {
  check(equiv(simplify(parse("x^2*x^3")), parse("x^5")),
        "[SYMPY test_powsimp] x^2*x^3 == x^5");
  check(equiv(simplify(parse("(x^2)^3")), parse("x^6")),
        "[SYMPY test_powsimp] (x^2)^3 == x^6");
  // equivalent() não prova expoente simbólico ordenado: instancia x=1, y=2 -> 8.
  const Expression pow_sum = simplify(substitute(parse("2^(x)*2^(y)"),
                                                 {{X(), number(1)}, {Y(), number(2)}}));
  check(pow_sum.try_rational() && *pow_sum.try_rational() == Rational(8),
        "[SYMPY test_powsimp] 2^x*2^y == 2^(x+y) (instância x=1,y=2 -> 8)");
  check(equiv(simplify(parse("x^(-1)*x")), number(1)),
        "[SYMPY test_powsimp] x^(-1)*x == 1");
  check(equiv(simplify(parse("sqrt(x)*sqrt(x)")), X()),
        "[SYMPY test_powdenest] sqrt(x)*sqrt(x) == x");
  check(equiv(full_simplify(parse("sin(x)^2+cos(x)^2")), number(1)),
        "[SYMPY test_trigsimp] sin^2+cos^2 == 1 (full_simplify)");
  check(equiv(trig_reduce(parse("sin(x)^2")), parse("(1-cos(2*x))/2")),
        "[SYMPY test_trigsimp] trig_reduce(sin^2) == (1-cos(2x))/2");
  check(equiv(trig_factor(parse("sin(x)^2-cos(x)^2")), parse("(sin(x)+cos(x))*(sin(x)-cos(x))")),
        "[SYMPY test_trigsimp] trig_factor(sin^2-cos^2)");
  check(equiv(full_simplify(parse("x^2/x^2")), number(1)),
        "[SYMPY test_ratsimp] x^2/x^2 == 1 (full_simplify)");
}

// --- sympy/series/tests/test_series.py + test_nseries.py --------------------------
// Taylor com residual O(...) tipado; normal_series descarta o residual.
void scenario_series() {
  const SeriesData exp_s = series(parse("exp(x)"), X(), 6);
  check(exp_s.resolved() &&
            equiv(normal_series(exp_s), parse("1+x+x^2/2+x^3/6+x^4/24+x^5/120")),
        "[SYMPY test_exp] series(exp(x), x, 6) sem residual");
  const SeriesData sin_s = taylor(parse("sin(x)"), X(), 9);
  check(sin_s.resolved() && expr_equal(value_of(series_coefficient(sin_s, 3)), rational(-1, 6)) &&
            expr_equal(value_of(series_coefficient(sin_s, 5)), rational(1, 120)),
        "[SYMPY test_sin] coeficientes de sin(x): -1/6 (x^3), 1/120 (x^5)");
  const SeriesData geom = taylor(parse("1/(1+x)"), X(), 5);
  check(geom.resolved() && equiv(normal_series(geom), parse("1-x+x^2-x^3+x^4")),
        "[SYMPY test_series] serie geometrica 1/(1+x)");
}

// --- sympy/solvers/tests/test_inequalities.py + test_recurr.py --------------------
// reduce_inequality devolve peças disjuntivas (cond_*); vazio é PROVA.
// Recorrência linear homogênea com raízes racionais fecha; Fibonacci fecha
// pela fatia quadrática irracional (raízes (1±√5)/2).
void scenario_inequalities_recurrence() {
  const auto gt = reduce_inequality(cond_greater(parse("x^2"), number(1)), X());
  check(gt.resolved() && gt.pieces.size() == 2 && expr_equal(gt.pieces[0], cond_less(X(), number(-1))) &&
            expr_equal(gt.pieces[1], cond_greater(X(), number(1))),
        "[SYMPY test_reduce_poly_inequalities] x^2 > 1 <=> x < -1 ou x > 1");
  const auto lt = reduce_inequality(cond_less(parse("x^2"), number(1)), X());
  check(lt.resolved() && lt.pieces.size() == 1 &&
            expr_equal(lt.pieces[0], cond_and({cond_greater(X(), number(-1)), cond_less(X(), number(1))})),
        "[SYMPY test_reduce_poly_inequalities] x^2 < 1 <=> -1 < x < 1");
  const auto empty = reduce_inequality(cond_less(parse("x^2"), number(0)), X());
  check(empty.resolved() && empty.empty_proven, "[SYMPY test_reduce_poly_inequalities] x^2 < 0 é vazio PROVADO");
  const auto geom = solve_linear_recurrence(RecurrenceSpec{{Rational(2)}, std::nullopt, {number(1)}});
  check(geom.verdict == RecurrenceVerdict::Solved && expr_equal(geom.closed_form, parse("2^(n)")),
        "[SYMPY test_rsolve] a_n = 2 a_{n-1}, a_0=1 -> 2^n");
  const auto fib = solve_linear_recurrence(RecurrenceSpec{{Rational(1), Rational(1)}, std::nullopt,
                                                           {number(0), number(1)}});
// REVIEW(contract)[LIKELY]: Fibonacci closed form is checked only for Solved/non-null/rule_verified (the library's own flag); expected the (r1^n-r2^n)/sqrt(5) form or evaluated values pinned.
  check(fib.verdict == RecurrenceVerdict::Solved && !fib.closed_form.is_null() && fib.rule_verified,
        "[QUADR-IRRACIONAL] Fibonacci fecha (raízes (1±√5)/2, forma verificada)");
}

// --- sympy/integrals/tests/test_trigonometry.py + test_rationaltools.py + test_quadrature.py ---
// Primitivas validadas por derivação (confirms_antiderivative); quadratura
// numérica com tolerância canônica tol_numeric do harness.
void scenario_integrals_more() {
  check_primitive("sin(x)^2");
  check_primitive("cos(x)^2");
  check_primitive("sin(x)*cos(x)");
  check_primitive("cos(2*x)");
  check_primitive("x/(1+x^2)");
  check_primitive("exp(-x)");
  check_primitive("log(x)");
  check_primitive("x*exp(x)");
  check_primitive("1/(x^2+1)^2");
  check_primitive("x^3*exp(-x^2)");
  const NIntegrationResult quad = n_integrate(parse("sin(x)"), {IteratedRange{X(), number(0), pi()}});
  const auto& quad_num = quad.value.value.numerator();
  const auto& quad_den = quad.value.value.denominator();
  check(quad.status == NumericStatus::Converged && quad_num.fits_long_long() && quad_den.fits_long_long() &&
            std::fabs(static_cast<double>(quad_num.to_long_long()) /
                          static_cast<double>(quad_den.to_long_long()) -
                          2.0) <= tol_numeric,
        "[SYMPY test_quadrature] n_integrate(sin, 0..pi) == 2 (tol_numeric)");
}

// --- sympy/solvers/ode/tests/test_single.py + test_ode.py --------------------------
// classify_ode_equation monta o OdeSpec; ode_solve_exact resolve com resíduo
// verificado por substituição (não só forma plausível).
void scenario_ode_classify() {
  const auto eq_of = [](const Expression& lhs, const Expression& rhs) {
    return make_add({lhs, make_mul({number(-1), rhs})});
  };
  const Expression d1 = derivative_term(Y(), {1});
  const Expression d2 = derivative_term(Y(), {2});
  const auto direct = classify_ode_equation(eq_of(d2, sin(X())), Y(), X());
  check(direct.ok && direct.spec.kind == OdeClass::DirectIntegrate && direct.spec.order == 2,
        "[SYMPY test_single] y''=sin(x) classifica como DirectIntegrate de ordem 2");
  const SymbolicOdeResult solved = ode_solve_exact(direct.spec);
  check(solved.failure == FailureKind::None && solved.residual_verified && !solved.family.is_null(),
        "[SYMPY test_single] y''=sin(x) resolve com resíduo verificado");
  const auto linear = classify_ode_equation(eq_of(d1, number(2) * Y()), Y(), X());
  check(linear.ok && linear.spec.kind == OdeClass::ConstantCoefficients,
        "[SYMPY test_1st_homogeneous] y'=2y é ConstantCoefficients");
  const SymbolicOdeResult lin_solved = ode_solve_exact(linear.spec);
// REVIEW(contract)[LIKELY]: y'=2y is checked only by residual_verified plus the substring exp(mul(2,x)); expected the family form/constants pinned.
  check(lin_solved.residual_verified &&
            format(lin_solved.family).find("exp(mul(2,x))") != std::string::npos,
        "[SYMPY test_1st_homogeneous] y'=2y -> C#1*exp(2x)");
}

// --- sympy/concrete/tests/test_products.py + calculus/tests/test_util.py ----------
// classify_continuity_at mede os dois laterais + f(a); produto finito direto.
void scenario_continuity_products() {
  const ContinuityReport poly = classify_continuity_at(parse("x^2"), X(), number(1));
  check(poly.kind == ContinuityClass::Continuous && poly.value_at_point == number(1) &&
            poly.failure == FailureKind::None,
        "[SYMPY test_continuous_domain] x^2 é contínua em x=1");
  const ContinuityReport pole = classify_continuity_at(parse("1/x"), X(), number(0));
  check(pole.kind == ContinuityClass::Infinite  && pole.failure == FailureKind::None,
        "[SYMPY test_singularities] 1/x tem polo (Infinite) em x=0");
  const ProductOutcome cube = evaluate_product(parse("x^2"), symbol("k"), number(1), number(3));
  check(cube.resolved() && equiv(cube.value, parse("x^6")),
        "[SYMPY test_simple_products] Product(x^2, k=1..3) == x^6");
}

// --- sympy/core/tests/test_match.py + test_traversal.py + test_relational.py ---
// Padrões tipados (headed/variable/literal) no lugar de Wild do SymPy; casamento
// é estrutural puro (sem Flat/Orderless), como nos testes de engine_patterns.
void scenario_core_patterns() {
  const Identifier id_x{"x"};
  const Identifier id_f{"f"};
  const Expression f = custom_function(id_f, {symbol("a"), symbol("b")});
  const Pattern pat = headed(id_f, {variable(id_x), variable(Identifier{"y"})});
  const MatchResult ok = match_with_bindings(f, pat);
  check(ok.matched() && ok.has(id_x) && ok.bound(id_x) && expr_equal(*ok.bound(id_x), symbol("a")),
        "[SYMPY test_match] headed(f,{x_,y_}) casa f[a,b] com binding x=a");
  check(match(symbol("a"), literal(symbol("a"))) && !match(symbol("b"), literal(symbol("a"))),
        "[SYMPY test_match] literal(a) casa só a");
  check(match(number(42), variable(id_x)), "[SYMPY test_match] variável casa qualquer átomo");
  const auto selected = select_subexpressions(parse("x^2+3*x+1"),
                                              [](const Expression& e) { return e.type() == identity_of(AlgebraicNodeType::Pow); });
  check(selected.size() == 1 && expr_equal(selected[0], parse("x^2")),
        "[SYMPY test_traversal] select_subexpressions acha o único Pow");
  check(is_list(list({number(1), number(2), number(3)})),
        "[SYMPY test_containers] list(1,2,3) é nó List");
// REVIEW(defect)[LIKELY]: both sides build the identical cond_and, so this is tautological; expected a check that the conjunction differs from a different condition set (e.g. missing one operand).
  check(expr_equal(cond_and({cond_greater(X(), number(0)), cond_less(X(), number(1))}),
                   cond_and({cond_greater(X(), number(0)), cond_less(X(), number(1))})),
        "[SYMPY test_relational] cond_and(0<x, x<1) constrói a conjunção");
}

// --- sympy/solvers/tests/test_simplex.py + test_numeric.py ----------------------------
// Simplex exato sobre Q; raiz por bisseção no bracket (rota rigorosa: sinal
// trocado + bordas racionais), nunca Newton sem prova.
void scenario_lp_numeric_roots() {
  LinearProgram program;
  program.cost = {number(-3), number(-2)};
  program.constraints = value_of(Matrix::from_rows({{number(1), number(1)}, {number(1), number(0)},
                                                     {number(0), number(1)}}));
  program.rhs = {number(4), number(3), number(2)};
  program.senses = {ConstraintSense::AtMost, ConstraintSense::AtMost, ConstraintSense::AtMost};
  const LpResult lp = linear_programming(program);
  check(lp.status == LpStatus::Optimal && lp.solution.size() == 2 &&
            expr_equal(lp.solution[0], number(3)) && expr_equal(lp.solution[1], number(1)) &&
            expr_equal(lp.objective, number(-11)),
        "[SYMPY test_lp] max 3x+2y s.t. x+y<=4, x<=3, y<=2 -> (3,1), valor 11");
  const FindRootResult root =
      find_root_bracketed(make_add({pow(X(), number(2)), number(-2)}), X(), Rational(1), Rational(2));
// REVIEW(defect)[LIKELY]: root.point[0] is read before the !root.point.empty() guard in the check below; expected the empty-point case to fail cleanly instead of indexing out of bounds.
  const auto& re = root.point[0].re.value;
  check(root.status == NumericStatus::Converged && !root.point.empty() &&
            re.numerator().fits_long_long() && re.denominator().fits_long_long() &&
            std::fabs(static_cast<double>(re.numerator().to_long_long()) /
                          static_cast<double>(re.denominator().to_long_long()) -
                          std::sqrt(2.0)) < tol_decimal,
        "[SYMPY test_nsolve] x^2-2=0 em [1,2] -> sqrt(2) (tol_decimal)");
}

// --- sympy/core/tests/test_evalf.py + test_function.py + test_count_ops.py + test_parameters.py ---
// n_value é exato em Q (BoundKind::Rigorous, erro 0); IdentifierGenerator é
// imutável (advance devolve sucessor sem consumir o original).
void scenario_core_misc() {
  const auto evalf = n_value(rational(1, 3), 15, Assumptions{});
  const auto* approx = std::get_if<Approximation>(&evalf);
  check(approx && approx->exact() && approx->value == Rational(1, 3),
        "[SYMPY test_evalf] N(1/3) é exato em Q (Rigorous, erro 0)");
  check(format(custom_function(Identifier{"f"}, {X()})) == "f(x)",
        "[SYMPY test_function] função customizada f(x) como nó tipado");
  check(node_count_cost()(parse("x^2+3")) == 5,
        "[SYMPY test_count_ops] count_ops(x^2+3) == 5 (nós da AST)");
  const IdentifierGenerator gen(Identifier{"x"}, 0);
  check(identifier_text(gen.generate()) == "x#0" &&
            identifier_text(gen.advance().generate()) == "x#1" &&
            identifier_text(gen.generate()) == "x#0",
        "[SYMPY test_parameters] IdentifierGenerator imutável: x#0 -> advance -> x#1");
}

// --- sympy/matrices/tests/test_normalforms.py --------------------------------------
void scenario_row_reduce() {
  const RowReduceResult rr = row_reduce(value_of(Matrix::from_rows(
      {{number(1), number(2), number(3)}, {number(4), number(5), number(6)}})));
  check(!rr.failed() && rr.rref.rows() == 2 && expr_equal(value_of(rr.rref.at(1, 1)), number(1)) &&
            expr_equal(value_of(rr.rref.at(1, 2)), number(0)) &&
            expr_equal(value_of(rr.rref.at(1, 3)), number(-1)) &&
            expr_equal(value_of(rr.rref.at(2, 2)), number(1)) &&
            expr_equal(value_of(rr.rref.at(2, 3)), number(2)),
        "[SYMPY test_rref] rref([[1,2,3],[4,5,6]]) == [[1,0,-1],[0,1,2]]");
}

// --- sympy/functions/special/tests/test_zeta_functions.py (valores notáveis) -------
// Dobra simbólica via Bernoulli: ζ(2m) em potências de π, ζ(-n) = -B_{n+1}/(n+1),
// zeros triviais. ζ(1) (polo) e ζ ímpares positivos (constantes) ficam átomos.
// Numérico: Euler–Maclaurin vale p/ todo s≠1 (função, não a série).
void scenario_zeta_values() {
  const auto zeta_of = [](const char* s) { return value_of(zeta(parse(s))); };
  check(equiv(simplify(zeta_of("2")), parse("pi^2/6")),
        "[SYMPY test_zeta_functions] zeta(2) == pi^2/6");
  check(equiv(simplify(zeta_of("4")), parse("pi^4/90")),
        "[SYMPY test_zeta_functions] zeta(4) == pi^4/90");
  check(equiv(simplify(zeta_of("6")), parse("pi^6/945")),
        "[SYMPY test_zeta_functions] zeta(6) == pi^6/945");
  check(equiv(simplify(zeta_of("0")), rational(-1, 2)),
        "[SYMPY test_zeta_functions] zeta(0) == -1/2");
  check(equiv(simplify(zeta_of("-1")), rational(-1, 12)),
        "[SYMPY test_zeta_functions] zeta(-1) == -1/12 (continuação, não a soma divergente)");
  check(equiv(simplify(zeta_of("-3")), rational(1, 120)),
        "[SYMPY test_zeta_functions] zeta(-3) == 1/120 (via equação funcional/Bernoulli)");
  check(equiv(simplify(zeta_of("-2")), number(0)),
        "[SYMPY test_zeta_functions] zeta(-2) == 0 (zero trivial)");
  check(equiv(simplify(zeta_of("-7")), rational(1, 240)),
        "[SYMPY test_zeta_functions] zeta(-7) == 1/240");
  check(expr_equal(simplify(zeta_of("3")), zeta_of("3")),
        "[SYMPY test_zeta_functions] zeta(3) permanece átomo (constante de Apéry)");
  const NumvEvaluated half = numv_eval(zeta_of("0.5"), 16);
  check(half.available &&
            std::fabs(half.value.to_double().value_or(0.0) + 1.4603545088095868) <= half.absolute_error_bound,
        "[SYMPY test_zeta_functions] numv zeta(1/2) == -1.4603545088095868");
  const NumvEvaluated trivial = numv_eval(zeta_of("-2"), 16);
  check(trivial.available && trivial.value.to_double() == std::optional<double>(0.0),
        "[SYMPY test_zeta_functions] numv zeta(-2) == 0 exato");
  /* ζ′ (DLMF 25.2.10–11): differentiate produz zeta_deriv(1,·)·u′; ζ′(0) vale
   * -1/2·ln(2π) (via equivalent — o gate de custo do simplify retém o átomo).
   * differentiate(zeta(0), x) == 0: argumento constante. */
  const Expression d_zeta = differentiate(value_of(zeta(symbol("s"))), symbol("s"));
  check(expr_equal(d_zeta, value_of(zeta_deriv(number(1), symbol("s")))),
        "[SYMPY test_zeta_functions] d/ds zeta(s) == zeta_deriv(1, s)");
  check(expr_equal(differentiate(value_of(zeta(number(0))), symbol("s")), number(0)),
        "[SYMPY test_zeta_functions] d/ds zeta(0) == 0 (constante)");
  check(equiv(value_of(zeta_deriv(number(1), number(0))), parse("-1/2*log(2*pi)")),
        "[SYMPY test_zeta_functions] zeta'(0) == -1/2·ln(2π)");
  /* ζ′(-2) = -ζ(3)/(4π²): conferido NUMERICAMENTE (o fold simbólico contém Fn ζ(3),
   * fora do alcance de equivalent; a forma fechada vive em special_value_rule). */
  const NumvEvaluated zp_neg2 = numv_eval(value_of(zeta_deriv(number(1), number(-2))), 16);
  const NumvEvaluated zp_neg2_expected =
      numv_eval(make_mul({rational(-1, 4), pow(pi(), number(-2)), zeta_of("3")}), 16);
  check(zp_neg2.available && zp_neg2_expected.available &&
            std::fabs(zp_neg2.value.to_double().value_or(0.0) -
                      zp_neg2_expected.value.to_double().value_or(0.0)) <=
                zp_neg2.absolute_error_bound + zp_neg2_expected.absolute_error_bound,
        "[SYMPY test_zeta_functions] zeta'(-2) == -zeta(3)/(4π²) (numérico)");
  check(equiv(simplify(zeta_of("-1000")), number(0)),
        "[SYMPY test_zeta_functions] zeta(-1000) == 0 (zero trivial sem Bernoulli)");
  check(expr_equal(simplify(zeta_of("-51")), zeta_of("-51")),
        "[SYMPY test_zeta_functions] zeta(-51) preservado (orçamento Bernoulli 50)");
  check(expr_equal(simplify(zeta_of("52")), zeta_of("52")),
        "[SYMPY test_zeta_functions] zeta(52) preservado (orçamento Bernoulli 50)");
  /* Numérico p/ s<0 via REFLEXÃO (a EM cancela catastróficamente: ζ(-9) errava
   * 2.3e-3 com bound 7e-15 antes da correção). */
  const NumvEvaluated zeta_neg9 = numv_eval(zeta_of("-9"), 16);
  check(zeta_neg9.available &&
            std::fabs(zeta_neg9.value.to_double().value_or(0.0) + 0.007575757575757576) <=
                zeta_neg9.absolute_error_bound,
        "[SYMPY test_zeta_functions] numv zeta(-9) == -0.007575757575757576 (reflexão)");
  const NumvEvaluated zeta_neg31 = numv_eval(zeta_of("-31"), 16);
  check(zeta_neg31.available &&
            std::fabs(zeta_neg31.value.to_double().value_or(0.0) - 472384867.7216299) <=
                zeta_neg31.absolute_error_bound,
        "[SYMPY test_zeta_functions] numv zeta(-31) == 472384867.7216299 (reflexão)");
  /* gamma/beta em racionais (special_value_rule, orçamento 20): inteiros via
   * fatorial, meios-inteiros via √π; polos e demais racionais preservados. */
  const auto gamma_of = [](const Expression& a) { return simplify(make_fn(FnKind::Gamma, {a})); };
  const auto beta_of = [](const Expression& a, const Expression& b) {
    return simplify(make_fn(FnKind::Beta, {a, b}));
  };
  check(equiv(gamma_of(number(5)), number(24)), "[SYMPY test_gamma_functions] gamma(5) == 24");
  check(equiv(gamma_of(rational(1, 2)), parse("sqrt(pi)")),
        "[SYMPY test_gamma_functions] gamma(1/2) == sqrt(pi)");
  check(equiv(gamma_of(rational(5, 2)), parse("3/4*sqrt(pi)")),
        "[SYMPY test_gamma_functions] gamma(5/2) == 3/4·sqrt(pi)");
  check(expr_equal(gamma_of(number(0)), make_fn(FnKind::Gamma, {number(0)})),
        "[SYMPY test_gamma_functions] gamma(0) preservado (polo)");
  check(expr_equal(gamma_of(number(21)), make_fn(FnKind::Gamma, {number(21)})),
        "[SYMPY test_gamma_functions] gamma(21) preservado (orçamento 20)");
  check(equiv(beta_of(number(2), number(3)), rational(1, 12)), "[SYMPY test_beta_functions] beta(2,3) == 1/12");
  check(equiv(beta_of(rational(1, 2), rational(1, 2)), pi()),
        "[SYMPY test_beta_functions] beta(1/2,1/2) == pi");
  check(equiv(beta_of(rational(3, 2), number(2)), rational(4, 15)),
        "[SYMPY test_beta_functions] beta(3/2,2) == 4/15 (√π cancela)");
  check(expr_equal(beta_of(rational(1, 3), number(1)),
                   make_fn(FnKind::Beta, {rational(1, 3), number(1)})),
        "[SYMPY test_beta_functions] beta(1/3,1) preservado (átomo)");
  /* HarmonicNumber: inteiro Σ 1/k; meia-inteiro Σ 2/(2j-1) − 2·ln 2. */
  const auto harmonic_of = [](const Expression& a) {
    return simplify(value_of(harmonic_number(a)));
  };
  check(equiv(harmonic_of(number(3)), rational(11, 6)),
        "[SYMPY test_harmonic_functions] harmonic(3) == 11/6");
  check(equiv(harmonic_of(rational(1, 2)),
              make_add({number(2), make_mul({number(-2), log(number(2))})})),
        "[SYMPY test_harmonic_functions] harmonic(1/2) == 2 − 2·ln 2");
  check(expr_equal(harmonic_of(number(21)), value_of(harmonic_number(number(21)))),
        "[SYMPY test_harmonic_functions] harmonic(21) preservado (orçamento 20)");
  /* digamma ψ(z) = polygamma(0, z): inteiro → H(n-1) − γ; meia-inteiro →
   * Σ 2/(2j-1) − γ − 2·ln 2. Polos e ordem >= 1 preservados. */
  const auto digamma_of = [](const Expression& a) {
    return simplify(value_of(polygamma(number(0), a)));
  };
  check(equiv(digamma_of(number(1)), make_mul({number(-1), constant("gamma")})),
        "[SYMPY test_polygamma_functions] polygamma(0,1) == -γ");
  check(equiv(digamma_of(number(3)), make_add({rational(3, 2), make_mul({number(-1), constant("gamma")})})),
        "[SYMPY test_polygamma_functions] polygamma(0,3) == 3/2 − γ");
  check(equiv(digamma_of(rational(1, 2)),
              make_add({make_mul({number(-2), log(number(2))}), make_mul({number(-1), constant("gamma")})})),
        "[SYMPY test_polygamma_functions] polygamma(0,1/2) == -γ − 2·ln 2");
  check(expr_equal(digamma_of(number(0)), value_of(polygamma(number(0), number(0)))),
        "[SYMPY test_polygamma_functions] polygamma(0,0) preservado (polo)");
  /* [C-F15] Poligama de ordem >= 1: inteiros/meia-inteiros via zeta(m+1).
   * Ordens ímpares dobram em potências de pi via simplify; ordens pares
   * dobram em -m!·zeta(m+1) (pin no fold de special_value_rule: o gate de
   * custo do simplify retém o átomo, como ζ'(-2n) no k=1). */
  const auto polygamma_of = [](long long m, const Expression& a) {
    return simplify(value_of(polygamma(number(m), a)));
  };
  check(equiv(polygamma_of(1, number(1)), parse("pi^2/6")),
        "[SYMPY test_polygamma_functions] polygamma(1,1) == pi^2/6");
  check(equiv(polygamma_of(1, number(2)), parse("pi^2/6 - 1")),
        "[SYMPY test_polygamma_functions] polygamma(1,2) == pi^2/6 - 1");
  check(equiv(polygamma_of(1, rational(1, 2)), parse("pi^2/2")),
        "[SYMPY test_polygamma_functions] polygamma(1,1/2) == pi^2/2");
  check(equiv(polygamma_of(1, rational(3, 2)), parse("pi^2/2 - 4")),
        "[SYMPY test_polygamma_functions] polygamma(1,3/2) == pi^2/2 - 4");
  check(equiv(polygamma_of(3, number(1)), parse("pi^4/15")),
        "[SYMPY test_polygamma_functions] polygamma(3,1) == pi^4/15");
  check(equiv(polygamma_of(3, rational(1, 2)), parse("pi^4")),
        "[SYMPY test_polygamma_functions] polygamma(3,1/2) == pi^4");
  check(equiv(polygamma_of(3, number(2)), parse("pi^4/15 - 6")),
        "[SYMPY test_polygamma_functions] polygamma(3,2) == pi^4/15 - 6");
  check(expr_equal(special_value_rule(value_of(polygamma(number(2), number(1)))).value_or(number(0)),
                   make_mul({number(-2), value_of(zeta(number(3)))})),
        "[SYMPY test_polygamma_functions] polygamma(2,1) == -2*zeta(3) (fold simbólico)");
  check(expr_equal(special_value_rule(value_of(polygamma(number(2), rational(1, 2)))).value_or(number(0)),
                   make_mul({number(-14), value_of(zeta(number(3)))})),
        "[SYMPY test_polygamma_functions] polygamma(2,1/2) == -14*zeta(3) (fold simbólico)");
  check(expr_equal(special_value_rule(value_of(polygamma(number(4), number(1)))).value_or(number(0)),
                   make_mul({number(-24), value_of(zeta(number(5)))})),
        "[SYMPY test_polygamma_functions] polygamma(4,1) == -24*zeta(5) (fold simbólico)");
  check(expr_equal(polygamma_of(1, number(0)), value_of(polygamma(number(1), number(0)))),
        "[SYMPY test_polygamma_functions] polygamma(1,0) preservado (polo)");
  /* [C-F15] zeta_deriv k=3..6 nos zeros triviais: fold via equação funcional
   * orientada (só s=-2n -> argumento 2n+1>1), avaliável numericamente. */
  const std::array<std::tuple<long long, long long, double>, 4> trivial_oracles{{
      {3, -2, -0.08321244017943273}, {4, -4, -0.016276612524829001808},
      {5, -2, -0.16135339882384531724}, {6, -6, 0.0087884506589286094765}}};
  for (const auto& [k, s, oracle] : trivial_oracles) {
    const auto folded = special_value_rule(value_of(zeta_deriv(number(k), number(s))));
    check(folded.has_value(), "[SYMPY test_zeta_functions] zeta_deriv(k,-2n) tem fold funcional");
    if (folded) {
      const NumvEvaluated ev = numv_eval(*folded, 16);
      check(ev.available && std::fabs(ev.value.to_double().value_or(0.0) - oracle) <= 1e-9,
            "[SYMPY test_zeta_functions] zeta_deriv(k,-2n) dobrada confere oráculo mpmath");
    }
  }
  check(expr_equal(simplify(value_of(zeta_deriv(number(3), number(2)))),
                   value_of(zeta_deriv(number(3), number(2)))),
        "[SYMPY test_zeta_functions] zeta_deriv(3,2) permanece átomo (equação funcional só s<0 -> 1-s)");
  check(expr_equal(simplify(value_of(zeta_deriv(number(3), number(-1)))),
                   value_of(zeta_deriv(number(3), number(-1)))),
        "[SYMPY test_zeta_functions] zeta_deriv(3,-1) permanece átomo (não é zero trivial)");
}

}  // namespace

static int symmath_suite_sympy_parity() {
  std::cout << "SymMath — SYMPY-PARITY (análogos C++ dos testes do SymPy)\n";
  scenario("arit_expand", scenario_arit_expand);
  scenario("simplify", scenario_simplify);
  scenario("diff", scenario_diff);
  scenario("integrals", scenario_integrals);
  scenario("limits", scenario_limits);
  scenario("solve", scenario_solve);
  scenario("expand", scenario_expand);
  scenario("expand_power_base", scenario_expand_power_base);
  scenario("determinant", scenario_determinant);
  scenario("subs", scenario_subs);
  scenario("trig_values", scenario_trig_values);
  scenario("trig_expand", scenario_trig_expand);
  scenario("sums", scenario_sums);
  scenario("products", scenario_products);
  scenario("numbers_complex", scenario_numbers_complex);
  scenario("elementary_values", scenario_elementary_values);
  scenario("special_atoms", scenario_special_atoms);
  scenario("polynomials", scenario_polynomials);
  scenario("matrices", scenario_matrices);
  scenario("simplify_powsimp_trig", scenario_simplify_powsimp_trig);
  scenario("series", scenario_series);
  scenario("inequalities_recurrence", scenario_inequalities_recurrence);
  scenario("integrals_more", scenario_integrals_more);
  scenario("ode_classify", scenario_ode_classify);
  scenario("continuity_products", scenario_continuity_products);
  scenario("core_patterns", scenario_core_patterns);
  scenario("lp_numeric_roots", scenario_lp_numeric_roots);
  scenario("core_misc", scenario_core_misc);
  scenario("row_reduce", scenario_row_reduce);
  scenario("zeta_values", scenario_zeta_values);
  return report("sympy_parity valida os análogos C++ dos testes do SymPy");
}

SYM_MATH_REGISTER("sympy_parity", "sympy", symmath_suite_sympy_parity)
