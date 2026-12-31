// Bases de Groebner — docs/GROEBNER_BASIS_IMPLEMENTATION.md secoes 10-11.
// Esperados sao os valores da especificacao (calculados no host com SymPy / a mao),
// comparados como CONJUNTOS apos expand() — nunca por aparencia da saida do motor.
// Comparacao GF(p): o motor devolve representantes canonicos em [0,p); os esperados
// abaixo ja estao escritos nessa forma (ex.: -1 em GF(5) e a constante 4).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/groebner.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression Z() { return symbol("z"); }

std::vector<std::string> canonical_forms(const std::vector<Expression>& polys) {
  std::vector<std::string> out;
  for (const Expression& p : polys) out.push_back(format(expand(p)));
  std::sort(out.begin(), out.end());
  return out;
}

void expect_basis(const GroebnerResult& result, const std::vector<Expression>& expected,
                  const std::string& desc) {
  check(result.ok(), desc + " (status ok, obtido: " + groebner_status_name(result.status) +
                         (result.reason != FailureDetail::None ? std::string(" ") + std::to_string(result.reason.code) : "") + ")");
  if (!result.ok()) return;
  check(canonical_forms(result.basis) == canonical_forms(expected), desc);
}

void expect_remainder(const GroebnerReductionResult& result, const Expression& expected,
                      const std::string& desc) {
  check(result.ok(), desc + " (status ok)");
  if (result.ok()) check(format(expand(result.remainder)) == format(expand(expected)), desc);
}

Expression v04_f1() { return pow(X(), 2) + pow(Y(), 2) - number(5); }
Expression v04_f2() { return X() * Y() - number(2); }
std::vector<Expression> v04_expected() {
  return {X() + rational(1, 2) * pow(Y(), 3) - rational(5, 2) * Y(),
          pow(Y(), 4) - number(5) * pow(Y(), 2) + number(4)};
}

void test_monomial_ops() {
  group("groebner_monomial_ops");
  check(monomial_lcm({2, 0, 1}, {1, 3, 0}) == std::vector<long long>({2, 3, 1}), "U01 lcm");
  check(monomial_divides({1, 0, 1}, {2, 3, 1}), "U02 divides verdadeiro");
  check(!monomial_divides({3, 0, 0}, {2, 3, 1}), "U03 divides falso");
  check(monomial_quotient({2, 3, 1}, {1, 0, 1}).value_or(std::vector<long long>{}) == std::vector<long long>({1, 3, 0}),
        "U04 quotient (2,3,1)/(1,0,1)=(1,3,0)");
  check(!monomial_quotient({2, 3, 1}, {3, 0, 0}).has_value(), "quotient sem divisibilidade e nullopt");
  check(monomials_coprime({2, 0}, {0, 3}), "U05 coprimos");
  check(!monomials_coprime({2, 1}, {0, 3}), "U06 nao coprimos");
  check(groebner_compare_exponents({2, 0, 0}, {1, 2, 0}, GroebnerOrder::Lex) > 0,
        "exemplo LEX a>b");
  check(groebner_compare_exponents({2, 0, 0}, {1, 2, 0}, GroebnerOrder::Grlex) < 0,
        "exemplo GRLEX b>a");
  check(groebner_compare_exponents({1, 0, 2}, {0, 2, 1}, GroebnerOrder::Lex) > 0, "U11 LEX +");
  check(groebner_compare_exponents({1, 0, 2}, {0, 2, 1}, GroebnerOrder::Grevlex) < 0,
        "U11 GREVLEX -");
  check(groebner_compare_exponents({0, 1, 0}, {0, 0, 1}, GroebnerOrder::Lex) > 0,
        "y > z (LEX)");
  check(groebner_compare_exponents({0, 1, 0}, {0, 0, 1}, GroebnerOrder::Grlex) > 0,
        "y > z (GRLEX)");
  check(groebner_compare_exponents({0, 1, 0}, {0, 0, 1}, GroebnerOrder::Grevlex) > 0,
        "y > z (GREVLEX)");
}

void test_orders_monic() {
  group("groebner_orders_monic");
  const GroebnerExpressionResult monic_q = groebner_monic(2 * X() - number(3), {X()});
  check(monic_q.ok() && format(expand(monic_q.expression)) == format(expand(X() - rational(3, 2))),
        "U07 monic em Q");
  const GroebnerExpressionResult monic_gf = groebner_monic(2 * X() - number(3), {X()}, groebner_gf(5));
  check(monic_gf.ok() && format(expand(monic_gf.expression)) == format(expand(X() + number(1))),
        "U08 monic em GF(5): 2x-3 = 2x+2 => x+1");
  const GroebnerReductionResult lm_lex = polynomial_reduce(pow(X(), 2) + pow(Y(), 3), {}, {X(), Y()});
  check(lm_lex.ok() && lm_lex.remainder == pow(X(), 2) + pow(Y(), 3),
        "U09/U10 reduce sem divisores devolve a entrada (lider LEX x^2)");
  const GroebnerReductionResult zero = polynomial_reduce(X() - X(), {}, {X()});
  check(zero.ok() && zero.remainder == number(0), "U18 termo menos termo normaliza para zero");
  const GroebnerReductionResult five = polynomial_reduce(number(5) * X(), {}, {X()}, GroebnerOrder::Lex,
                                                         groebner_gf(5));
  check(five.ok() && five.remainder == number(0), "U20 coeficiente 0 mod 5 remove o termo");
  const GroebnerResult huge = groebner({make_pow(X(), number(100001))}, {X()});
  check(!huge.ok() && huge.status == GroebnerStatus::Overflow, "U19 expoente excessivo => Overflow");
}

void test_reduction_and_s_polynomial() {
  group("groebner_reduction_s");
  expect_remainder(polynomial_reduce(pow(X(), 2) + X() * Y() + pow(Y(), 2), {X() * Y() - number(1)},
                                     {X(), Y()}),
                   pow(X(), 2) + pow(Y(), 2) + number(1),
                   "U12 termo lider nao divisivel nao interrompe a reducao");
  const GroebnerExpressionResult s1 = groebner_s_polynomial(v04_f1(), v04_f2(), {X(), Y()});
  check(s1.ok() && format(expand(s1.expression)) ==
                        format(expand(number(2) * X() + pow(Y(), 3) - number(5) * Y())),
        "U13 S(x^2+y^2-5, xy-2)");
  const GroebnerExpressionResult s2 =
      groebner_s_polynomial(2 * X() - number(1), 3 * X() + Y(), {X(), Y()});
  check(s2.ok() && format(expand(s2.expression)) ==
                        format(expand(rational(-1, 2) - rational(1, 3) * Y())),
        "U14 S(2x-1, 3x+y) = -1/2 - y/3");
  const GroebnerExpressionResult s3 =
      groebner_s_polynomial(pow(X(), 2) - number(1), pow(Y(), 2) - number(1), {X(), Y()});
  check(s3.ok(), "U15 S(x^2-1, y^2-1) calculado");
  if (s3.ok())
    expect_remainder(polynomial_reduce(s3.expression, {pow(X(), 2) - number(1), pow(Y(), 2) - number(1)},
                                       {X(), Y()}),
                     number(0), "U15 resto de S(x^2-1,y^2-1) e zero");
  expect_remainder(polynomial_reduce(number(0), {X() + Y()}, {X(), Y()}), number(0),
                   "U16 reduce(0,G)=0");
  expect_remainder(polynomial_reduce(X() + Y(), {}, {X(), Y()}), X() + Y(), "U16 reduce(f,[])=f");
  expect_remainder(polynomial_reduce(X() + Y(), {number(1)}, {X(), Y()}), number(0),
                   "U17 reduce(f,[1])=0");
}

void test_bases_qq() {
  group("groebner_bases_qq");
  expect_basis(groebner({}, {X(), Y()}), {}, "V00 entrada vazia");
  expect_basis(groebner({number(0), number(0)}, {X(), Y()}), {}, "V01 so zeros");
  expect_basis(groebner({number(0), number(7), X()}, {X(), Y()}), {number(1)}, "V02 constante => [1]");
  expect_basis(groebner({X() + Y() - number(3), 2 * X() - Y()}, {X(), Y()}),
               {X() - number(1), Y() - number(2)}, "V03 linear");
  expect_basis(groebner({v04_f1(), v04_f2()}, {X(), Y()}), v04_expected(), "V04 LEX");
  expect_basis(groebner({X() * Y() - number(1), Y()}, {X(), Y()}), {number(1)}, "V05 => [1]");
  expect_basis(groebner({pow(X(), 2), X() * Y()}, {X(), Y()}), {pow(X(), 2), X() * Y()}, "V06");
  expect_basis(groebner({pow(X(), 2) - Y(), pow(Y(), 2) - Z(), Z() - number(2)}, {X(), Y(), Z()}),
               {pow(X(), 2) - Y(), pow(Y(), 2) - number(2), Z() - number(2)}, "V07 triangular");
  expect_basis(groebner({2 * X() + 3 * Y() - number(1), 3 * Y() - number(2)}, {X(), Y()}),
               {X() + rational(1, 2), Y() - rational(2, 3)}, "V08 fracoes");
  expect_basis(groebner({pow(X(), 2) - number(1), pow(X(), 2) - 2 * X() + number(1)}, {X()}),
               {X() - number(1)}, "V09 univariado");
  expect_basis(groebner({X() * Y() - number(1), pow(Y(), 2) - number(1)}, {X(), Y()}),
               {X() - Y(), pow(Y(), 2) - number(1)}, "V10");
  expect_basis(groebner({v04_f1(), v04_f2()}, {Y(), X()}),
               {Y() + rational(1, 2) * pow(X(), 3) - rational(5, 2) * X(),
                pow(X(), 4) - number(5) * pow(X(), 2) + number(4)},
               "V11 ordem y>x");
  const std::vector<Expression> grlex_expected = {
      pow(Y(), 3) - number(5) * Y() + number(2) * X(), v04_f1(), v04_f2()};
  expect_basis(groebner({v04_f1(), v04_f2()}, {X(), Y()}, GroebnerOrder::Grlex), grlex_expected,
               "V12 GRLEX");
  expect_basis(groebner({v04_f1(), v04_f2()}, {X(), Y()}, GroebnerOrder::Grevlex), grlex_expected,
               "V13 GREVLEX");
  expect_basis(groebner({pow(X(), 2) + number(1)}, {X()}), {pow(X(), 2) + number(1)},
               "V14 x^2+1 (sem raiz real, base nao e [1])");
  expect_basis(groebner({pow(X(), 2) - number(1), X() - number(1), X() - number(1), number(0)},
                         {X()}),
               {X() - number(1)}, "V18 duplicatas e zeros");
}

void test_bases_gf() {
  group("groebner_bases_gf");
  expect_basis(groebner({pow(X(), 2) + pow(Y(), 2) - number(1), X() * Y()}, {X(), Y()},
                        GroebnerOrder::Lex, groebner_gf(2)),
               {pow(X(), 2) + pow(Y(), 2) + number(1), X() * Y(), pow(Y(), 3) + Y()}, "V15 GF(2)");
  expect_basis(groebner({2 * X() + Y() - number(1), 3 * Y() - number(2)}, {X(), Y()},
                        GroebnerOrder::Lex, groebner_gf(5)),
               {X() + number(4), Y() + number(1)}, "V16 GF(5)");
  expect_basis(groebner({pow(X(), 2) + pow(Y(), 2) - number(1), X() - Y()}, {X(), Y()},
                        GroebnerOrder::Lex, groebner_gf(2)),
               {number(1)}, "V17 GF(2) => [1]");
  const GroebnerResult bad6 = groebner({X()}, {X()}, GroebnerOrder::Lex, groebner_gf(6));
  check(!bad6.ok() && bad6.status == GroebnerStatus::InvalidInput, "GF(6) => InvalidInput");
  check(!groebner({}, {X()}, GroebnerOrder::Lex, groebner_gf(1)).ok(), "GF(1) invalido");
  check(!groebner({}, {X()}, GroebnerOrder::Lex, groebner_gf(4)).ok(), "GF(4) invalido (nao e primo)");
  check(groebner_is_prime(2) && groebner_is_prime(5) && !groebner_is_prime(9) && !groebner_is_prime(1),
        "predicado de primalidade");
}

void test_v19_v20() {
  group("groebner_v19_v20");
  expect_basis(groebner({X() + Y() + Z() - number(1),
                         pow(X(), 2) + pow(Y(), 2) + pow(Z(), 2) - number(4),
                         pow(X(), 3) + pow(Y(), 3) + pow(Z(), 3) - number(9)},
                        {X(), Y(), Z()}),
               {X() + Y() + Z() - number(1),
                pow(Y(), 2) + Y() * Z() - Y() + pow(Z(), 2) - Z() - rational(3, 2),
                pow(Z(), 3) - pow(Z(), 2) - rational(3, 2) * Z() - rational(7, 6)},
               "V19 sistema simetrico de tres variaveis");
  Expression y16 = pow(Y(), 16) - number(5) * pow(Y(), 11) + number(7) * pow(Y(), 8) +
                   number(4) * pow(Y(), 6) - number(31) * pow(Y(), 3) - number(8);
  Expression first = rational(1, 7892) *
                     (number(7892) * X() + number(698) * pow(Y(), 15) + number(99) * pow(Y(), 14) +
                      number(243) * pow(Y(), 13) - number(121) * pow(Y(), 12) -
                      number(297) * pow(Y(), 11) - number(4219) * pow(Y(), 10) -
                      number(132) * pow(Y(), 9) - number(324) * pow(Y(), 8) +
                      number(7678) * pow(Y(), 7) + number(1089) * pow(Y(), 6) +
                      number(5465) * pow(Y(), 5) - number(935) * pow(Y(), 4) -
                      number(2295) * pow(Y(), 3) - number(30141) * pow(Y(), 2) -
                      number(264) * Y() - number(648));
  expect_basis(groebner({pow(X(), 3) + pow(Y(), 5) + X() * Y() - number(3),
                         pow(X(), 3) + pow(Y(), 5) + pow(X(), 2) * pow(Y(), 2) - number(5)},
                        {X(), Y()}),
               {first, y16}, "V20 sistema de grau elevado (16 solucoes complexas)");
}

void test_elimination() {
  group("groebner_elimination");
  expect_basis(eliminate({v04_f1(), v04_f2()}, {X(), Y()}, {X()}),
               {pow(Y(), 4) - number(5) * pow(Y(), 2) + number(4)}, "E01 eliminar x");
  expect_basis(eliminate({X() - Y(), Y() - Z(), Z() - number(2)}, {X(), Y(), Z()}, {X(), Y()}),
               {Z() - number(2)}, "E02 eliminar x,y");
  expect_basis(eliminate({X() * Y() - number(1)}, {X(), Y()}, {X()}), {}, "E03 ideal de eliminacao zero");
  expect_basis(eliminate({X() * Y() - number(1), Y()}, {X(), Y()}, {X()}), {number(1)}, "E04 => [1]");
  const GroebnerResult base = groebner({v04_f1(), v04_f2()}, {X(), Y()});
  check(base.ok(), "E05/E06 base V04 calculada");
  if (base.ok()) {
    expect_remainder(polynomial_reduce(v04_f1(), base.basis, {X(), Y()}), number(0),
                     "E05 gerador 1 reduz a zero");
    expect_remainder(polynomial_reduce(v04_f2(), base.basis, {X(), Y()}), number(0),
                     "E06 gerador 2 reduz a zero");
    expect_remainder(polynomial_reduce(number(1), base.basis, {X(), Y()}), number(1),
                     "E07 reduce(1,G)=1");
  }
  expect_basis(eliminate({pow(X(), 2) + pow(Y(), 2) - number(1)}, {X(), Y()}, {X()}), {},
               "E08 eliminar x de x^2+y^2-1");
  // E09: (s^2+c^2)^2 com s=x, c=y reduz a 1 modulo s^2+c^2-1.
  expect_remainder(polynomial_reduce(make_pow(make_add({pow(X(), 2), pow(Y(), 2)}), number(2)),
                                     {pow(X(), 2) + pow(Y(), 2) - number(1)}, {X(), Y()}),
                   number(1), "E09 (s^2+c^2)^2 reduz a 1");
}

void test_invariance_and_verify() {
  group("groebner_invariance_verify");
  const GroebnerResult base = groebner({v04_f1(), v04_f2()}, {X(), Y()});
  check(base.ok() && is_groebner(base.basis, {X(), Y()}), "is_groebner da base calculada");
  check(is_groebner({}, {X(), Y()}), "base vazia e base de Groebner do ideal zero");
  check(!is_groebner({v04_f1(), v04_f2()}, {X(), Y()}), "geradores nao sao base (S nao reduz a zero)");
  check(ideal_contains(base.basis, v04_f1(), {X(), Y()}), "ideal_contains gerador");
  check(!ideal_contains(base.basis, pow(X(), 2) + number(1), {X(), Y()}),
        "ideal_contains recusa fora do ideal");
  expect_basis(groebner({number(3) * v04_f2(), v04_f1(), number(0)}, {X(), Y()}), v04_expected(),
               "invariancia: embaralhar, escalar e zeros");
  expect_basis(groebner({v04_f1() + (X() + Y()) * v04_f2(), v04_f2()}, {X(), Y()}), v04_expected(),
               "invariancia: fi + q*fj preserva o ideal");
  if (base.ok())
    expect_basis(groebner(base.basis, {X(), Y()}), v04_expected(), "reexecutar com G como entrada");
  GroebnerLimits no_product;
  no_product.product_criterion = false;
  expect_basis(groebner({v04_f1(), v04_f2()}, {X(), Y()}, GroebnerOrder::Lex, groebner_qq(),
                        no_product),
               v04_expected(), "criterio do produto desligado: mesma base");
  check(groebner_verify({v04_f1(), v04_f2()}, v04_expected(), {X(), Y()}).valid(),
        "verificacao positiva V04");
  check(groebner_verify({v04_f1(), v04_f2()}, {v04_f1(), v04_f2()}, {X(), Y()}).verdict ==
            GroebnerVerification::SPolynomialNonzero,
        "negativo: candidato F nao e base");
  check(groebner_verify({v04_f1(), v04_f2()}, {number(1)}, {X(), Y()}).verdict ==
            GroebnerVerification::BasisMismatch,
        "negativo: [1] rejeitado pela comparacao com a base recomputada");
  check(groebner_verify({X() - number(1)}, {2 * X() - number(2)}, {X()}).verdict ==
            GroebnerVerification::NotMonic,
        "negativo: ideal correto mas nao monico");
  check(groebner_verify({X() - number(1)}, {X() - number(1), pow(X(), 2) - number(1)}, {X()}).verdict ==
            GroebnerVerification::NotReduced,
        "negativo: base de Groebner mas nao reduzida");
  check(groebner_verify({X() - number(1), Y() - number(2)}, {X() - number(1)}, {X(), Y()}).verdict ==
            GroebnerVerification::GeneratorNotInIdeal,
        "negativo: perde a segunda restricao");
}

void test_limits_and_invalid() {
  group("groebner_limits_invalid");
  GroebnerLimits no_pairs;
  no_pairs.max_pairs_processed = 0;
  const GroebnerResult zero_pairs =
      groebner({v04_f1(), v04_f2()}, {X(), Y()}, GroebnerOrder::Lex, groebner_qq(), no_pairs);
  check(!zero_pairs.ok() && zero_pairs.status == GroebnerStatus::ResourceLimit &&
            zero_pairs.basis.empty(),
        "max_pairs_processed=0 em V04 => ResourceLimit sem base parcial");
  GroebnerLimits one_pair;
  one_pair.max_pairs_processed = 1;
  const GroebnerResult limited = groebner({v04_f1(), v04_f2()}, {X(), Y()}, GroebnerOrder::Lex,
                                          groebner_qq(), one_pair);
  check(!limited.ok() && limited.status == GroebnerStatus::ResourceLimit &&
            limited.basis.empty(),
        "max_pairs_processed=1 em V04 => ResourceLimit sem base parcial");
  GroebnerLimits no_steps;
  no_steps.max_reduction_steps = 0;
  check(polynomial_reduce(pow(X(), 2) + X() * Y() + pow(Y(), 2), {X() * Y() - number(1)}, {X(), Y()},
                          GroebnerOrder::Lex, groebner_qq(), no_steps).status ==
            GroebnerStatus::ResourceLimit,
        "max_reduction_steps=0 => ResourceLimit na reducao");
  check(groebner({make_pow(X(), number(-1))}, {X()}).status == GroebnerStatus::InvalidInput,
        "x^(-1) => InvalidInput");
  check(groebner({sin(X())}, {X()}).status == GroebnerStatus::InvalidInput,
        "sin(x) => InvalidInput");
  check(groebner({approximate(Numeric{0.5}) * X()}, {X()}).status == GroebnerStatus::InvalidInput,
        "coeficiente aproximado => InvalidInput");
  check(groebner({X() + Z()}, {X(), Y()}).status == GroebnerStatus::InvalidInput,
        "variavel nao declarada => InvalidInput");
  check(groebner({make_pow(X(), rational(1, 2))}, {X()}).status == GroebnerStatus::InvalidInput,
        "expoente fracionario => InvalidInput");
  check(groebner({cond_not_equal(X(), number(1))}, {X()}).status == GroebnerStatus::InvalidInput,
        "desigualdade nao e polinomio => InvalidInput");
  const GroebnerResult eq = groebner({cond_equal(X() + Y(), number(3)), cond_equal(2 * X() - Y(), number(0))},
                                     {X(), Y()});
  check(eq.ok() && eq.basis.size() == 2, "equacoes cond_equal sao aceitas como lhs-rhs");
  check(eliminate({X()}, {X(), Y()}, {Z()}).status == GroebnerStatus::InvalidInput,
        "eliminar variavel nao declarada => InvalidInput");
}

void test_smoke_stress() {
  group("groebner_smoke_stress");
  // S1 (smoke, variante deterministica): G triangular e base reduzida LEX conhecida;
  // F[i] += q*F[j] preserva o ideal a cada passo (reversivel), logo a base volta a ser G.
  const Expression t = symbol("t");
  const std::vector<Expression> triangular_vars{X(), Y(), t};
  const std::vector<Expression> g_tri{X() - (t + number(1)), Y() - (pow(t, 2) + number(2)),
                                      pow(t, 3) - number(1)};
  std::vector<Expression> f_tri = g_tri;
  f_tri[0] = expand(f_tri[0] + X() * f_tri[2]);
  f_tri[1] = expand(f_tri[1] + Y() * f_tri[0]);
  f_tri[2] = expand(f_tri[2] + (X() + Y()) * f_tri[1]);
  expect_basis(groebner({f_tri[2], f_tri[0], f_tri[1]}, triangular_vars), g_tri,
               "S1-smoke base triangular conhecida apos transformacoes");
  // S3 (smoke): gcd monico de (x-1)^4(x+2)^4 e (x-1)^4(x+3)^4 e (x-1)^4.
  expect_basis(groebner({expand(make_pow(X() - number(1), number(4)) * make_pow(X() + number(2), number(4))),
                         expand(make_pow(X() - number(1), number(4)) * make_pow(X() + number(3), number(4)))},
                       {X()}),
               {make_pow(X() - number(1), number(4))}, "S3-smoke gcd univariado k=4");
  // S4 (smoke): cyclic-3 em GREVLEX — sem base pinada a priori: certificacao estrutural.
  const std::vector<Expression> cyclic3{X() + Y() + Z(), X() * Y() + Y() * Z() + Z() * X(),
                                        X() * Y() * Z() - number(1)};
  const GroebnerResult cyclic = groebner(cyclic3, {X(), Y(), Z()}, GroebnerOrder::Grevlex);
  check(cyclic.ok() && is_groebner(cyclic.basis, {X(), Y(), Z()}, GroebnerOrder::Grevlex) &&
            groebner_verify(cyclic3, cyclic.basis, {X(), Y(), Z()}, GroebnerOrder::Grevlex).valid(),
        "S4-smoke cyclic-3 GREVLEX certificado");
  // S5 (smoke): Katsura n=2 — (1,0,0) satisfaz F, logo a base nao pode ser [1].
  const std::vector<Expression> katsura2{
      X() + 2 * Y() + 2 * Z() - number(1),
      pow(X(), 2) + 2 * pow(Y(), 2) + 2 * pow(Z(), 2) - X(),
      2 * X() * Y() + 2 * Y() * Z() - Y()};
  const GroebnerResult katsura = groebner(katsura2, {X(), Y(), Z()}, GroebnerOrder::Grevlex);
  check(katsura.ok() && !(katsura.basis.size() == 1 && format(expand(katsura.basis.front())) == "1") &&
            groebner_verify(katsura2, katsura.basis, {X(), Y(), Z()}, GroebnerOrder::Grevlex).valid(),
        "S5-smoke Katsura n=2 nao e [1] e verifica");
  // S6 (smoke): vars x[i,j] (pombo i, caixa j). Cada pombo ocupa exatamente uma caixa
  // (soma por linha = 1); cada caixa no maximo um pombo (produto por caixa = 0).
  // (2,1): a=1 e b=1 contradizem a*b=0 => [1]. Controle (2,2): existe bijecao => nao [1].
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c"), d = symbol("d");
  expect_basis(groebner({pow(a, 2) - a, pow(b, 2) - b, a - number(1), b - number(1), a * b}, {a, b},
                        GroebnerOrder::Grevlex),
               {number(1)}, "S6-smoke pigeonhole (2,1) => [1]");
  const GroebnerResult control = groebner({pow(a, 2) - a, pow(b, 2) - b, pow(c, 2) - c, pow(d, 2) - d,
                                          a + b - number(1), c + d - number(1), a * c, b * d},
                                         {a, b, c, d}, GroebnerOrder::Grevlex);
  check(control.ok() && !(control.basis.size() == 1 && format(expand(control.basis.front())) == "1"),
        "S6-controle pigeonhole (2,2) satisfativel: nao e [1]");
}

void test_groebner_solve_system() {
  group("groebner_solve_system");
  const auto verifies = [](const std::vector<Expression>& eqs,
                           const std::vector<Replacement>& solution) {
    for (const Expression& eq : eqs) {
      const Expression lhs = eq.args()[0] - eq.args()[1];
      if (format(simplify(substitute(lhs, solution))) != "0") return false;
    }
    return true;
  };
  const auto binding_formats = [](const GroebnerSolveResult& result) {
    std::vector<std::string> out;
    for (const auto& solution : result.solutions)
      for (const Replacement& binding : solution) out.push_back(format(binding.to));
    std::sort(out.begin(), out.end());
    return out;
  };
  // Sistema nao-linear com 2 solucoes (x*y==1, x+y==3): formas (3 ± sqrt(5))/2.
  const std::vector<Expression> xy3{cond_equal(X() * Y(), number(1)),
                                    cond_equal(X() + Y(), number(3))};
  const GroebnerSolveResult two = groebner_solve_system(xy3, {X(), Y()});
  check(two.ok() && two.failure == FailureKind::None && two.reason == FailureDetail::None &&
            !two.proven_empty && two.solutions.size() == 2,
        "solve_system: x*y==1, x+y==3 tem 2 solucoes, sem falha");
  check(two.solutions.size() == 2 &&
            std::all_of(two.solutions.begin(), two.solutions.end(),
                        [&](const std::vector<Replacement>& sol) {
                          return sol.size() == 2 &&
                                 sol[0].from.symbol_identity() == X().symbol_identity() &&
                                 sol[1].from.symbol_identity() == Y().symbol_identity() &&
                                 verifies(xy3, sol);
                        }),
        "solve_system: ligações na ordem [x,y] e zeram as equações originais");
  check(binding_formats(two) ==
            std::vector<std::string>{"add(3/2,mul(-1,mul(1/2,pow(5,1/2))))",
                                     "add(3/2,mul(1/2,pow(5,1/2)))",
                                     "mul(add(mul(-1,pow(5,1/2)),3),1/2)",
                                     "mul(add(pow(5,1/2),3),1/2)"},
        "solve_system: formas publicadas de (3 ± sqrt(5))/2");
  // Sistema sem solucao: base [1] => proven_empty, sem falha nem literal.
  const GroebnerSolveResult empty = groebner_solve_system(
      {cond_equal(X() * Y(), number(1)), cond_equal(Y(), number(0))}, {X(), Y()});
  check(empty.ok() && empty.proven_empty && empty.solutions.empty() && empty.reason == FailureDetail::None,
        "solve_system: x*y==1, y==0 => base [1], proven_empty");
  // Dimensao positiva (xy-1 sozinho): recusa nomeada, nao vazio provado.
  const GroebnerSolveResult positive = groebner_solve_system({cond_equal(X() * Y(), number(1))}, {X(), Y()});
  check(!positive.ok() && positive.failure == FailureKind::NotSupported &&
            positive.reason != FailureDetail::None &&
            positive.reason == FailureDetail::GroebnerNotZeroDimensional &&
            !positive.proven_empty && positive.solutions.empty(),
        "solve_system: xy==1 sozinho => groebner_not_zero_dimensional");
  // Caso dependente do simplify de limpeza: (1 ± i*sqrt(3))/2 em forma limpa
  // (sem simplify, solve_one publicava mul(-1, add(...)) aninhado).
  const std::vector<Expression> xy1{cond_equal(X() * Y(), number(1)),
                                    cond_equal(X() + Y(), number(1))};
  const GroebnerSolveResult complex_roots = groebner_solve_system(xy1, {X(), Y()});
  // (Nota: simplify nao prova (1-i*sqrt(3))/2 * (1+i*sqrt(3))/2 == 1, logo aqui a
  // verificacao e estrutural: ordem [x,y] + as duas formas conjugadas distintas.)
// REVIEW(contract)[LIKELY]: the complex-roots case only asserts two solutions, [x,y] order and distinct binding formats, unlike the real case which verifies the equations; expected equation verification or an explicit statement that the values are unproven here.
  check(complex_roots.ok() && complex_roots.solutions.size() == 2 &&
            std::all_of(complex_roots.solutions.begin(), complex_roots.solutions.end(),
                        [](const std::vector<Replacement>& sol) {
                          return sol.size() == 2 &&
                                 sol[0].from.symbol_identity() == X().symbol_identity() &&
                                 sol[1].from.symbol_identity() == Y().symbol_identity() &&
                                 format(sol[0].to) != format(sol[1].to);
                        }),
        "solve_system: x*y==1, x+y==1 tem 2 solucoes complexas conjugadas na ordem [x,y]");
  check(binding_formats(complex_roots) ==
            std::vector<std::string>{"mul(add(1,mul(-1,pow(3,1/2),I)),1/2)",
                                     "mul(add(1,mul(-1,pow(3,1/2),I)),1/2)",
                                     "mul(add(1,mul(1,pow(3,1/2),I)),1/2)",
                                     "mul(add(1,mul(1,pow(3,1/2),I)),1/2)"},
        "solve_system: simplify de limpeza => (1 ± i*sqrt(3))/2");
  // Limites parametrizados (defaults 4096/100000): teto zero força recusa nomeada.
  GroebnerSolveLimits no_pairs;
  no_pairs.max_pairs_processed = 0;
  const GroebnerSolveResult limited = groebner_solve_system(
      {cond_equal(pow(X(), 2) + pow(Y(), 2), number(5)), cond_equal(X() * Y(), number(2))},
      {X(), Y()}, no_pairs);
  check(!limited.ok() && limited.failure == FailureKind::ResourceLimit &&
            limited.reason != FailureDetail::None &&
            limited.reason == FailureDetail::GroebnerResourceLimit && !limited.proven_empty,
        "solve_system: max_pairs_processed=0 => groebner_resource_limit");
  GroebnerSolveLimits no_steps;
  no_steps.max_reduction_steps = 0;
  const GroebnerSolveResult no_steps_result = groebner_solve_system(
      {cond_equal(pow(X(), 2) + pow(Y(), 2), number(5)), cond_equal(X() * Y(), number(2))},
      {X(), Y()}, no_steps);
  check(!no_steps_result.ok() && no_steps_result.reason != FailureDetail::None &&
            no_steps_result.reason == FailureDetail::GroebnerResourceLimit,
        "solve_system: max_reduction_steps=0 => groebner_resource_limit");
  // Overflow preserva o literal; entrada invalida nao inventa literal.
  const GroebnerSolveResult overflow =
      groebner_solve_system({cond_equal(make_pow(X(), number(100001)), number(0))}, {X()});
  check(!overflow.ok() && overflow.reason != FailureDetail::None &&
            overflow.reason == FailureDetail::GroebnerOverflow,
        "solve_system: expoente excessivo => groebner_overflow");
  const GroebnerSolveResult bad_unknowns = groebner_solve_system({}, {});
  const GroebnerSolveResult bad_equation = groebner_solve_system({X()}, {X()});
  check(bad_unknowns.failure == FailureKind::InvalidArgument && bad_unknowns.reason == FailureDetail::None &&
            bad_equation.failure == FailureKind::InvalidArgument &&
            bad_equation.reason == FailureDetail::None,
        "solve_system: entrada invalida => InvalidArgument sem literal (recusa original preservada)");
}

int symmath_suite_algebra_groebner() {
  test_monomial_ops();
  test_orders_monic();
  test_reduction_and_s_polynomial();
  test_bases_qq();
  test_bases_gf();
  test_v19_v20();
  test_elimination();
  test_invariance_and_verify();
  test_limits_and_invalid();
  test_smoke_stress();
  test_groebner_solve_system();
  return symmath::testing::failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("algebra_groebner", "algebra", symmath_suite_algebra_groebner)
}  // namespace
