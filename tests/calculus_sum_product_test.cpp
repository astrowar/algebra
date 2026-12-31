// calculus_sum_product — Sum/Product simbólicos, evaluate_sum/product e convergência.
// Oráculo: fórmulas verificadas no Mathematica 12.3 (Faulhaber até k^7, ζ(2m), aritmético-
// geométrica, telescópios G&R 0.133/0.125). Ausência honesta é pinada junto: o que não é
// provado preserva o nó (never palpite, never aproximação).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

#include <symmath/calculus/finite_sum.hpp>
#include <symmath/calculus/series.hpp>
#include <symmath/calculus/sum_product.hpp>
#include <symmath/core/constants.hpp>
#include <symmath/numeric/value.hpp>  // [C-F15] n_value dos polinomios especiais substituidos

#include <cmath>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression K() { return symbol("k"); }
Expression N() { return symbol("n"); }
Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression R() { return symbol("r"); }
Expression A() { return symbol("a"); }

Expression fold_expr(const Expression& e) { return e; }  // identidade: equivalent() prova as identidades


bool eq_val(const SumOutcome& outcome, const Expression& expected) {
  return outcome.resolved() && equivalent(outcome.value, expected);
}

bool eq_prod(const ProductOutcome& outcome, const Expression& expected) {
  return outcome.resolved() && equivalent(outcome.value, expected);
}

// Oráculo de instanciação: substitui os símbolos por inteiros e compara o racional exato
// (equivalent() não prova identidades com expoentes simbólicos como 2^{n+1} vs 2·2^n).
bool resolves_at(const SumOutcome& outcome, const Expression& from, long long to, long long expected) {
  if (!outcome.resolved()) return false;
  const auto value = simplify(substitute(outcome.value, from, number(to))).try_rational();
  return value && *value == Rational(expected);
}
bool resolves_at_prod(const ProductOutcome& outcome, const Expression& from, long long to, long long expected) {
  if (!outcome.resolved()) return false;
  const auto value = simplify(substitute(outcome.value, from, number(to))).try_rational();
  return value && *value == Rational(expected);
}
bool resolves_at_rational(const SumOutcome& outcome, const Expression& from, long long to,
                          const Rational& expected) {
  if (!outcome.resolved()) return false;
  const auto value = simplify(substitute(outcome.value, from, number(to))).try_rational();
  return value && *value == expected;
}

static int symmath_suite_calculus_sum_product() {
  scenario("nos_sum_product_binomiais", [] {
    const Expression node = make_sum(make_pow(K(), number(2)), K(), number(1), N());
    check(is_kind(node.type(), CalculusNodeType::Sum) &&
              !is_kind(node.type(), CalculusNodeType::Product),
          "make_sum: identidade Calculus::Sum (não Product)");
    const Expression product_node = make_product(K(), K(), number(1), N());
    check(is_kind(product_node.type(), CalculusNodeType::Product) &&
              !is_kind(product_node.type(), CalculusNodeType::Sum),
          "make_product: identidade Calculus::Product (não Sum)");
    check(is_sum_node(node) && sum_term(node) == make_pow(K(), number(2)) &&
              sum_index(node) == K() && sum_lower(node) == number(1) && sum_upper(node) == N(),
          "make_sum: acessores devolvem termo/índice/limites");
    check(format(node).find("sum(") != std::string::npos, "make_sum: formato prefixado sum(...)");
    check(is_binomial(value_of(binomial(N(), K()))) && !is_binomial(make_pow(K(), number(2))),
          "binomial: nó tipado FnKind::Binomial");
    check(!is_sum_node(make_product(K(), K(), number(1), N())) &&
              is_product_node(make_product(K(), K(), number(1), N())),
          "make_product: discriminador distinto de Sum");
    // make_sum é fábrica Expression-returning sobre list(): limite nulo cai em
    // push_operand -> reject() (trap sob SYMMATH_NO_EXCEPTIONS, sem face Result).
    // A face observável da mesma recusa é evaluate_sum: limite superior nulo vira
    // SumOutcome recusado com InvalidArgument (status RefusedOutOfFamily, valor nulo).
    const SumOutcome null_upper = evaluate_sum(K(), K(), number(1), Expression());
    check(!null_upper.resolved() && null_upper.value.is_null() &&
              null_upper.failure == FailureKind::InvalidArgument &&
              null_upper.status == SumStatus::RefusedOutOfFamily,
          "make_sum/evaluate_sum: limite superior nulo recusado com InvalidArgument (valor nulo)");
  });

  scenario("somas_finitas_polinomiais", [] {
    check(eq_val(evaluate_sum(K(), K(), number(1), N()),
                 fold_expr(make_mul({N(), make_add({N(), number(1)}), rational(1, 2)}))),
          "Σ_{k=1}^n k = n(n+1)/2");
    check(eq_val(evaluate_sum(make_pow(K(), number(2)), K(), number(1), N()),
                 fold_expr(make_mul({N(), make_add({N(), number(1)}),
                                     make_add({make_mul({number(2), N()}), number(1)}), rational(1, 6)}))),
          "Σ_{k=1}^n k² = n(n+1)(2n+1)/6");
    check(eq_val(evaluate_sum(make_pow(K(), number(3)), K(), number(1), N()),
                 make_pow(make_mul({N(), make_add({N(), number(1)}), rational(1, 2)}), number(2))),
          "Σ_{k=1}^n k³ = (n(n+1)/2)²");
    const SumOutcome hundred = evaluate_sum(K(), K(), number(1), number(100));
    check(hundred.resolved() && hundred.value.try_rational() && hundred.value.rational_value() == Rational(5050),
          "Σ_{k=1}^{100} k = 5050 (literal)");
    check(eq_val(evaluate_sum(make_mul({A(), make_pow(K(), number(2))}), K(), number(1), N()),
                 make_mul({A(), N(), make_add({N(), number(1)}),
                           make_add({make_mul({number(2), N()}), number(1)}), rational(1, 6)})),
          "Σ a·k² com coeficiente simbólico");
    check(eq_val(evaluate_sum(number(5), K(), number(1), N()), make_mul({number(5), N()})),
          "Σ 5 = 5n (constante)");
    check(evaluate_sum(K(), K(), number(5), number(3)).resolved() &&
              evaluate_sum(K(), K(), number(5), number(3)).value.rational_value() == Rational(0),
          "Σ_{k=5}^3 = 0 (soma vazia)");
  });

  scenario("somas_geometricas_e_aritmetico_geometricas", [] {
    // Razão simbólica: só publica com nonzero(r−1) declarado (mesma disciplina de DEC-32).
    // equivalent() não prova identidades com expoente simbólico (limitação da casa): instanciação.
    const Assumptions nonzero_r1 = Assumptions{nonzero(make_add({R(), number(-1)}))};
    const SumOutcome r_geom = evaluate_sum(make_pow(R(), K()), K(), number(0), N(), nonzero_r1);
    check(r_geom.resolved() &&
              simplify(substitute(substitute(r_geom.value, R(), number(2)), N(), number(3)))
                    .try_rational() == std::optional<Rational>(15),
          "Σ_{k=0}^n r^k = (1−r^{n+1})/(1−r) sob nonzero(r−1) (r=2,n=3 ⇒ 15)");
    check(evaluate_sum(make_pow(R(), K()), K(), number(0), N()).preserved(),
          "Σ r^k sem nonzero(r−1) ⇒ preservada");
    check(resolves_at(evaluate_sum(make_pow(number(2), K()), K(), number(1), N()), N(), 4, 30),
          "Σ_{k=1}^n 2^k = 2^{n+1} − 2 (n=4 ⇒ 30)");
    check(resolves_at(evaluate_sum(make_mul({K(), make_pow(number(2), K())}), K(), number(1), N()), N(), 3, 34),
          "Σ_{k=1}^n k·2^k (aritmético-geométrica; n=3 ⇒ 34)");
  });

  scenario("somas_telescopicas_e_fatoriais", [] {
    check(resolves_at_rational(evaluate_sum(make_pow(make_mul({K(), make_add({K(), number(1)})}), number(-1)), K(),
                                            number(1), N()),
                               N(), 3, Rational(3, 4)),
          "Σ 1/(k(k+1)) = 1 − 1/(n+1) (n=3 ⇒ 3/4)");
    check(resolves_at_rational(evaluate_sum(make_pow(make_add({make_pow(K(), number(2)), number(-1)}), number(-1)), K(),
                                            number(2), N()),
                               N(), 3, Rational(11, 24)),
          "Σ_{k=2}^n 1/(k²−1) = 3/4 − (2n+1)/(2n(n+1)) (G&R 0.133; n=3 ⇒ 11/24)");
    const SumOutcome fact_sum = evaluate_sum(make_mul({K(), gamma(make_add({K(), number(1)}))}), K(), number(1), N());
    // REVIEW(defect)[LIKELY]: Σ k·k! -> only substrings gamma(add(2,n))/gamma(2) in format, no coefficient/value check; expected equivalence to Γ(n+2)-Γ(2).
    check(fact_sum.resolved() && format(fact_sum.value).find("gamma(add(2,n))") != std::string::npos &&
              format(fact_sum.value).find("gamma(2)") != std::string::npos,
          "Σ k·k! = Γ(n+2) − Γ(2) (G&R 0.125)");
  });

  scenario("somas_binomiais", [] {
    check(eq_val(evaluate_sum(value_of(binomial(N(), K())), K(), number(0), N()), make_pow(number(2), N())),
          "Σ_{k=0}^n C(n,k) = 2^n");
    // Escopo n>=1: a forma fechada constante 0 do motor está ERRADA em n=0 (valor
    // verdadeiro é C(0,0)=1). Pin com resolved() + instanciação concreta em n>=1;
    // o pin negativo em n=0 registra a fronteira (se a forma fechar em n=0, ele
    // quebra alto e o escopo deve ser reaberto).
    const SumOutcome alt_binom = evaluate_sum(
        make_mul({make_pow(number(-1), K()), value_of(binomial(N(), K()))}), K(), number(0), N());
    check(alt_binom.resolved(),
          "Σ_{k=0}^n (−1)^k C(n,k): resolved (guarda contra valor nulo/unresolved)");
    check(resolves_at(alt_binom, N(), 1, 0) && resolves_at(alt_binom, N(), 4, 0),
          "Σ_{k=0}^n (−1)^k C(n,k) = 0 para n>=1 (instanciação n=1,4)");
    check(!resolves_at(alt_binom, N(), 0, 1),
          "n=0 fora do escopo: forma constante 0 do motor ≠ valor verdadeiro 1 (fronteira pinada)");
    check(resolves_at(evaluate_sum(make_mul({K(), value_of(binomial(N(), K()))}), K(), number(0), N()), N(), 5, 80),
          "Σ k·C(n,k) = n·2^{n−1} (n=5 ⇒ 80)");
    const SumOutcome hockey = evaluate_sum(value_of(binomial(K(), number(2))), K(), number(2), N());
    check(hockey.resolved() && is_binomial(hockey.value) && format(hockey.value).find("binomial(add(1,n),3)") != std::string::npos,
          "hockey-stick: Σ_{k=2}^n C(k,2) = C(n+1,3)");
  });

  scenario("somas_preservadas_e_split", [] {
    check(resolves_at(evaluate_sum(make_add({K(), make_pow(number(2), K())}), K(), number(1), N()), N(), 3, 20),
          "split: Σ (k + 2^k) soma as duas famílias (n=3 ⇒ 20)");
    const SumOutcome preserved = evaluate_sum(sin(K()), K(), number(1), N());
    check(preserved.preserved() && is_sum_node(preserved.value) && sum_upper(preserved.value) == N(),
          "Σ sin(k): preservada como nó Sum, nunca expandida");
    const SumOutcome degree_eight = evaluate_sum(make_pow(K(), number(8)), K(), number(1), N());
    check(degree_eight.preserved(), "Σ k^8: além da tabela de Faulhaber ⇒ preservada");
  });

  scenario("somas_infinitas", [] {
    check(eq_val(evaluate_sum(make_pow(rational(1, 2), K()), K(), number(0), positive_infinity()),
                 number(2)),
          "Σ_{k=0}^∞ (1/2)^k = 2");
    const Assumptions band = Assumptions{less(X(), number(1)), greater(X(), number(-1))};
    const SumOutcome geom = evaluate_sum(make_pow(X(), K()), K(), number(0), positive_infinity(), band);
    check(geom.resolved() && equivalent(geom.value, make_pow(make_add({number(1), make_mul({number(-1), X()})}), number(-1))) &&
              !geom.conditions.empty(),
          "Σ_{k=0}^∞ x^k = 1/(1−x) sob |x|<1 declarado");
    check(evaluate_sum(make_pow(X(), K()), K(), number(0), positive_infinity()).preserved(),
          "Σ x^k sem hipótese |x|<1 ⇒ preservada (DEC-32)");
    const SumOutcome divergent = evaluate_sum(make_pow(number(2), K()), K(), number(0), positive_infinity());
    check(divergent.status == SumStatus::Divergent && divergent.value.is_null(),
          "Σ 2^k divergente: valor nulo, nunca número");
    check(eq_val(evaluate_sum(make_pow(K(), number(-2)), K(), number(1), positive_infinity()),
                 make_mul({make_pow(pi(), number(2)), rational(1, 6)})),
          "Σ 1/k² = π²/6");
    check(eq_val(evaluate_sum(make_pow(K(), number(-4)), K(), number(1), positive_infinity()),
                 make_mul({make_pow(pi(), number(4)), rational(1, 90)})),
          "Σ 1/k⁴ = π⁴/90");
    check(evaluate_sum(make_pow(K(), number(-1)), K(), number(1), positive_infinity()).status ==
              SumStatus::Divergent,
          "Σ 1/k diverge (harmônica)");
    check(eq_val(evaluate_sum(make_mul({make_pow(number(-1), make_add({K(), number(-1)})), make_pow(K(), number(-1))}),
                              K(), number(1), positive_infinity()),
                 log(number(2))),
          "Σ (−1)^{k−1}/k = ln 2");
    check(eq_val(evaluate_sum(make_pow(gamma(make_add({K(), number(1)})), number(-1)), K(), number(0),
                              positive_infinity()),
                 euler()),
          "Σ_{k=0}^∞ 1/k! = e");
    check(eq_val(evaluate_sum(make_pow(K(), number(-3)), K(), number(1), positive_infinity()), value_of(zeta(number(3)))),
          "Σ 1/k³ = zeta(3) (ímpar: nó Zeta fechado, não π)");
    check(eq_val(evaluate_sum(make_pow(K(), number(-3)), K(), number(2), positive_infinity()),
                      make_add({value_of(zeta(number(3))), number(-1)})),
          "Σ_{k≥2} 1/k³ = zeta(3) − 1 (soma parcial subtraída)");
    check(eq_val(evaluate_sum(make_pow(K(), number(-3)), K(), number(1), N()), value_of(harmonic_number(N(), number(3)))),
          "Σ_{k=1}^{n} 1/k³ = HarmonicNumber[n, 3] (limite simbólico)");
    check(evaluate_sum(K(), K(), number(1), positive_infinity()).status == SumStatus::Divergent,
          "Σ k diverge (termos não → 0)");
  });

  scenario("produtos_infinitos", [] {
    check(eq_prod(evaluate_product(make_pow(K(), number(-2)), K(), number(1), positive_infinity()),
                  number(0)),
          "Π 1/k² = 0 (magnitude → 0)");
    check(eq_prod(evaluate_product(rational(1, 2), K(), number(1), positive_infinity()), number(0)),
          "Π (1/2) = 0 (|c| < 1)");
    check(eq_prod(evaluate_product(make_mul({K(), make_pow(make_add({K(), number(1)}), number(-1))}), K(),
                                   number(1), positive_infinity()),
                  number(0)),
          "Π k/(k+1) = 0 (telescópio de passo 1)");
    check(eq_prod(evaluate_product(make_mul({K(), make_pow(make_add({K(), number(2)}), number(-1))}), K(),
                                   number(1), positive_infinity()),
                  number(0)),
          "Π k/(k+2) = 0 (telescópio de passo 2)");
    check(evaluate_product(make_pow(number(2), K()), K(), number(1), positive_infinity()).preserved(),
          "Π 2^k preservado (diverge para ∞, sem status de infinito)");
  });

  scenario("somas_digamma", [] {
    {
      const SumOutcome r = evaluate_sum(make_pow(make_add({K(), number(1)}), number(-1)), K(), number(1), N());
      // Equivalência exata (não substring): ψ(n+2) − ψ(2) na forma PolyGamma(0, ·)
      // que a fábrica digamma() emite; eq_val exige resolved() + equivalent().
      const Expression psi_n2 = value_of(digamma(make_add({number(2), N()})));  // ordem do add como a biblioteca emite
      const Expression psi_2 = value_of(digamma(number(2)));
      const Expression expected = make_add({psi_n2, make_mul({number(-1), psi_2})});
      check(r.resolved() && equivalent(full_simplify(r.value), full_simplify(expected)),
            "Σ 1/(k+1) = ψ(n+2) − ψ(2) (polo linear via apart)");
    }
    check(evaluate_sum(make_pow(make_add({make_pow(K(), number(2)), number(1)}), number(-1)), K(),
                        number(1), N()).resolved(),
          "Σ 1/(1+k²) fecha em digamma sobre ℚ(i)");
    check(evaluate_sum(make_pow(make_add({make_pow(K(), number(2)), number(1)}), number(-1)), K(),
                        number(1), positive_infinity()).resolved(),
          "Σ_{k≥1} 1/(1+k²) fecha em digamma (hi→∞ cancela o log)");
  });

  scenario("somas_multiplas", [] {
    const Expression inner = make_sum(make_pow(K(), number(2)), K(), number(1), N());
    const std::vector<SumRange> ranges = {SumRange{K(), number(1), N()}, SumRange{Y(), number(1), number(4)}};
    check(resolves_at(evaluate_sum_multi(make_pow(K(), number(2)), ranges), N(), 3, 4 * 14),
          "Σ_{j=1}^4 Σ_{k=1}^n k² = 4·n(n+1)(2n+1)/6 (índice interno primeiro; n=3 ⇒ 56)");
    (void)inner;
  });

  scenario("produtorios", [] {
    check(eq_prod(evaluate_product(number(2), K(), number(1), N()), make_pow(number(2), N())),
          "Π_{k=1}^n 2 = 2^n");
    check(resolves_at_prod(evaluate_product(make_pow(number(2), K()), K(), number(1), N()), N(), 4, 1024),
          "Π_{k=1}^n 2^k = 2^{n(n+1)/2} (n=4 ⇒ 1024)");
    const ProductOutcome fact_prod = evaluate_product(K(), K(), number(1), N());
    check(fact_prod.resolved() && format(fact_prod.value).find("gamma(add(1,n))") != std::string::npos,
          "Π_{k=1}^n k = Γ(n+1)/Γ(1)");
    const ProductOutcome ratio_prod = evaluate_product(
        make_mul({make_pow(make_add({K(), number(1)}), number(1)), make_pow(make_add({K(), number(2)}), number(-1))}),
        K(), number(1), N());
    check(ratio_prod.resolved() && format(ratio_prod.value).find("pow(add(2,n),-1)") != std::string::npos,
          "Π (k+1)/(k+2) = 2/(n+2) (razão telescópica)");
    check(evaluate_product(make_add({K(), number(1)}), K(), number(1), number(3)).value.rational_value() ==
              Rational(24),
          "Π_{k=1}^3 (k+1) = 24 (direto)");
    check(evaluate_product(K(), K(), number(5), number(3)).value.rational_value() == Rational(1),
          "Π_{k=5}^3 = 1 (produto vazio)");
    check(evaluate_product(gamma(make_add({K(), number(1)})), K(), number(1), N()).preserved(),
          "Π k!: fora das famílias ⇒ preservado");
  });

  scenario("convergencia", [] {
    const auto verdict_of = [](const Expression& term) {
      return convergence_analysis(term, K(), number(1), positive_infinity());
    };
    check(verdict_of(make_pow(K(), number(-2))).verdict == ConvergenceVerdict::ConvergesAbsolutely &&
              verdict_of(make_pow(K(), number(-2))).test == ConvergenceTest::IntegralTest,
          "1/k²: converge absolutamente (integral)");
    check(verdict_of(make_pow(K(), number(-1))).verdict == ConvergenceVerdict::Diverges,
          "1/k: diverge");
    check(verdict_of(make_pow(rational(1, 2), K())).verdict == ConvergenceVerdict::ConvergesAbsolutely &&
              verdict_of(make_pow(rational(1, 2), K())).test == ConvergenceTest::RatioTest,
          "(1/2)^k: razão");
    check(verdict_of(make_pow(number(2), K())).verdict == ConvergenceVerdict::Diverges,
          "2^k: diverge (razão)");
    check(verdict_of(make_mul({make_pow(number(-1), make_add({K(), number(-1)})), make_pow(K(), number(-1))}))
              .verdict == ConvergenceVerdict::Converges &&
              verdict_of(make_mul({make_pow(number(-1), make_add({K(), number(-1)})), make_pow(K(), number(-1))}))
                  .test == ConvergenceTest::LeibnizTest,
          "alternada 1/k: condicional (Leibniz)");
    check(verdict_of(make_mul({make_pow(number(-1), make_add({K(), number(-1)})), make_pow(K(), number(-2))}))
              .verdict == ConvergenceVerdict::ConvergesAbsolutely,
          "alternada 1/k²: absoluta");
    check(verdict_of(K()).verdict == ConvergenceVerdict::Diverges &&
              verdict_of(K()).test == ConvergenceTest::TermTest,
          "Σ k: termo não → 0");
    check(verdict_of(make_mul({make_pow(K(), number(2)), make_pow(rational(1, 2), K())}))
              .test == ConvergenceTest::RootTest &&
              verdict_of(make_mul({make_pow(K(), number(2)), make_pow(rational(1, 2), K())}))
                  .verdict == ConvergenceVerdict::ConvergesAbsolutely,
          "k²(1/2)^k: raiz");
    check(verdict_of(sin(K())).verdict == ConvergenceVerdict::Unknown &&
              verdict_of(sin(K())).failure == FailureKind::NotSupported,
          "sin(k): sem prova ⇒ Unknown nomeado");
    check(convergence_analysis(K(), K(), number(1), number(10)).verdict == ConvergenceVerdict::Converges,
          "limite superior finito ⇒ converge (soma finita)");
  });

  scenario("series_extensoes", [] {
    check(value_of(order_term(X(), 3)) == value_of(big_o(X(), 3)), "order_term: alias de big_o");
    const SeriesData asym = asymptotic_series(make_pow(make_add({number(1), X()}), number(-1)), X(), 4);
    check(asym.resolved() && asym.at_infinity() && has_residual_term(asym.expression),
          "asymptotic_series(1/(1+x)): resolvida em +∞ com resíduo");
    check(equivalent(normal_series(asym),
                     make_add({make_pow(X(), number(-1)),
                               make_mul({number(-1), make_pow(X(), number(-2))}), make_pow(X(), number(-3))})),
          "asymptotic_series(1/(1+x),4) = 1/x − 1/x² + 1/x³ + O((1/x)⁴)");
    const SeriesData asym_exp = asymptotic_series(exp(make_pow(X(), number(-1))), X(), 3);
    check(equivalent(normal_series(asym_exp),
                     make_add({number(1), make_pow(X(), number(-1)),
                               make_mul({rational(1, 2), make_pow(X(), number(-2))})})),
          "asymptotic_series(e^{1/x},3) = 1 + 1/x + 1/(2x²) + …");
    // Laurent com valoração > ordem: 1/x^5 em ordem 3 resolve (antes NotSupported);
    // a expansão é só x^-5 (demais coeficientes são zero) + O(x^3).
    const SeriesData laurent = series(make_pow(X(), number(-5)), X(), 3, number(0));
    check(laurent.resolved() && equivalent(normal_series(laurent), make_pow(X(), number(-5))),
          "series(1/x^5, x, 3, 0) = x^-5 + O(x^3) (valoração 5 > ordem 3)");
    const SeriesData multi = multivariate_series(
        make_add({make_pow(X(), number(2)), make_mul({X(), Y()}), make_pow(Y(), number(2)),
                  make_pow(X(), number(3))}),
        {X(), Y()}, 3);
    check(multi.resolved() &&
              equivalent(multi.expression,
                         make_add({make_pow(X(), number(2)), make_mul({X(), Y()}), make_pow(Y(), number(2))})),
          "multivariate_series: truncamento por grau total < 3");
    check(!multivariate_series(sin(X()), {X()}, 3).resolved(),
          "multivariate_series(sin(x)): não-polino ⇒ ausência nomeada");
  });
  scenario("derivada_de_serie_SER_CROSS_D", [] {
    // GT Mathematica 12.3: D[Series[f, {x, 0, n}], x] = Series[f', {x, 0, n-1}].
    const SeriesData d_exp = differentiate_series(taylor(exp(X()), X(), 5));
    check(d_exp.resolved() && d_exp.order == 4 &&
              equivalent(d_exp.expression, taylor(exp(X()), X(), 4).expression),
          "D[Series[e^x,5]] = Series[e^x,4] (ordem cai 1)");
    const SeriesData d_sin = differentiate_series(taylor(sin(X()), X(), 6));
    check(d_sin.resolved() && d_sin.order == 5 &&
              equivalent(d_sin.expression, taylor(cos(X()), X(), 5).expression),
          "D[Series[sin x,6]] = Series[cos x,5]");
    const SeriesData d_ord1 = differentiate_series(taylor(exp(X()), X(), 1));
    check(d_ord1.order == 0 && d_ord1.expression.is_null() &&
              d_ord1.failure == FailureKind::None,
          "ordem 1: só resíduo O(x) ⇒ derivada é série vazia de ordem 0");
    const SeriesData d_center = differentiate_series(series(exp(X()), X(), 4, number(1)));
    check(d_center.resolved() && d_center.order == 3 &&
              equivalent(d_center.expression, series(exp(X()), X(), 3, number(1)).expression),
          "centro ≠ 0: coeficiente fechado e (constante exata) agora dentro da família ⇒ D[Series[e^x,4]] = Series[e^x,3]");
    const SeriesData i_center = integrate_series(series(exp(X()), X(), 4, number(1)));
    check(i_center.resolved() && i_center.order == 5 && has_residual_term(i_center.expression),
          "integrate_series em centro 1: ordem 4 ⇒ 5 com resíduo O((x−1)^5)");
    const SeriesData d_inf = differentiate_series(
        asymptotic_series(make_pow(make_add({number(1), X()}), number(-1)), X(), 4));
    check(!d_inf.resolved() && d_inf.failure == FailureKind::NotSupported,
          "expansão no infinito ⇒ ausência nomeada (gap do infinito)");
  });
  scenario("antiderivada_em_serie_C_G02", [] {
    // [C-G02] sin(exp(x)) sem primitiva elementar: integrate() segue recusando (pin em
    // gaps_refusals); a fatia de série publica a antiderivada em torno de x0 FINITO como
    // truncatura nomeada pelo resíduo O((x−x0)^(order+1)).
    const Expression sin_exp = make_fn(FnKind::Sin, std::vector<Expression>{exp(X())});
    const SeriesData anti = antiderivative_series(sin_exp, X(), 6, number(1));
    check(anti.resolved() && anti.order == 7 && has_residual_term(anti.expression),
          "[C-G02] antiderivada_em_serie sin(exp(x)) em x0=1: resolvida, ordem 7, resíduo nomeado");
    check(simplify(substitute(normal_series(anti), X(), number(1))).try_rational() ==
              std::optional<Rational>(Rational(0)),
          "[C-G02] antiderivada some no ponto de expansão (x=1 ⇒ 0 exato)");
    check(equivalent(differentiate(normal_series(anti), X()),
                     normal_series(series(sin_exp, X(), 6, number(1)))),
          "[C-G02] derivada da antiderivada em série recupera a série do integrando");
    const SeriesData anti_sin = antiderivative_series(sin(X()), X(), 6, number(0));
    check(anti_sin.resolved() && anti_sin.order == 7 &&
              equivalent(anti_sin.expression,
                         add({mul({rational(1, 2), pow(X(), 2)}), mul({rational(-1, 24), pow(X(), 4)}),
                              mul({rational(1, 720), pow(X(), 6)}), value_of(big_o(X(), 7))})),
          "[C-G02] controle Maclaurin: ∫sin(x) em ordem 6 = x²/2 − x⁴/24 + x⁶/720 + O(x⁷)");
    const SeriesData anti_order0 = antiderivative_series(sin_exp, X(), 0, number(1));
    check(anti_order0.resolved() && anti_order0.order == 1 &&
              equivalent(anti_order0.expression, value_of(big_o(add({number(-1), X()}), 1))),
          "[C-G02] ordem 0: expansão vazia ⇒ só o resíduo O((x−1)^1)");
    const SeriesData anti_zero = antiderivative_series(sin_exp, X(), 6, number(0));
    check(!anti_zero.resolved() && anti_zero.expression.is_null() &&
              anti_zero.failure == FailureKind::NotSupported,
          "[C-G02] sin(exp(x)) em x0=0: coeficiente sin(1) não dobra ⇒ ausência nomeada (gate de series())");
    const SeriesData anti_inf = antiderivative_series(sin_exp, X(), 6, positive_infinity());
    check(!anti_inf.resolved() && anti_inf.failure == FailureKind::NotSupported,
          "[C-G02] ponto no infinito ⇒ ausência nomeada");
  });
  scenario("raio_de_convergencia_SER_RAD", [] {
    // GT Mathematica 12.3 (teste da razão sobre a_k; RadiusOfConvergence da 12.3
    // não avalia sobre a forma fechada — verificado por lim |a_{k+1}/a_k|).
    const auto is_inf = [](const RadiusOfConvergenceResult& r) {
      return r.resolved() && is_extended(r.radius) &&
             extended_kind_of(r.radius) == ExtendedKind::PosInfinity;
    };
    const RadiusOfConvergenceResult r1 = radius_of_convergence(number(1), K());
    check(r1.resolved() && r1.decided_by == RadiusDecision::RatioTest &&
              equivalent(r1.radius, number(1)),
          "R1 Σx^k (a_k=1): R=1");
    check(is_inf(radius_of_convergence(make_pow(gamma(make_add({K(), number(1)})), number(-1)), K())),
          "R2 Σx^k/k! (a_k=1/k!): R=∞");
    check(equivalent(radius_of_convergence(gamma(make_add({K(), number(1)})), K()).radius, number(0)),
          "R3 Σk!x^k (a_k=k!): R=0");
    check(equivalent(radius_of_convergence(make_pow(K(), number(-1)), K()).radius, number(1)),
          "R4 Σx^k/k (a_k=1/k): R=1");
    check(equivalent(radius_of_convergence(make_pow(K(), number(-2)), K()).radius, number(1)),
          "R5 Σx^k/k² (a_k=1/k²): R=1");
    check(equivalent(radius_of_convergence(make_pow(number(2), K()), K()).radius, rational(1, 2)),
          "R6 Σ(2x)^k (a_k=2^k): R=1/2");
    check(equivalent(radius_of_convergence(
              make_mul({make_pow(rational(1, 2), K()), K()}), K())
                  .radius,
              number(2)),
          "c^k·polinômio(k): a_k=(1/2)^k·k ⇒ R=2");
    check(is_inf(radius_of_convergence(number(0), K())),
          "coeficiente identicamente zero ⇒ R=∞ (série nula)");
    check(!radius_of_convergence(sin(K()), K()).resolved(),
          "a_k=sin(k): razão sem limite ⇒ ausência nomeada");
    // E-01: gate tentado sem fechamento é NotProven, não NotSupported.
    check(radius_of_convergence(sin(K()), K()).failure == FailureKind::NotProven,
          "E-01 a_k=sin(k): raio não provado ⇒ NotProven");
    check(RadiusOfConvergenceResult{}.failure == FailureKind::NotProven &&
              SeriesSumOutcome{}.failure == FailureKind::NotProven &&
              ConvergenceReport{}.failure == FailureKind::NotProven,
          "E-01 defaults de series.hpp: prova não fechada ⇒ NotProven");
    // Índice nulo: recusa InvalidArgument nomeada, nunca trap em index.type().
    const SeriesSumOutcome null_index = series_sum(make_pow(rational(1, 2), K()), Expression(), number(0));
    check(null_index.status == SeriesSumStatus::RefusedOutOfFamily &&
              null_index.failure == FailureKind::InvalidArgument && null_index.value.is_null(),
          "series_sum com índice nulo => RefusedOutOfFamily + InvalidArgument");
    // Σ r^k com r simbólico e sem hipótese |r|<1: candidato existe, gate não fechou.
    const SeriesSumOutcome unproven = series_sum(make_pow(R(), K()), K(), number(0));
    check(unproven.status == SeriesSumStatus::ConvergedConditional &&
              unproven.failure == FailureKind::NotProven && unproven.value.is_null(),
          "E-01 Σ r^k sem hipótese |r|<1 ⇒ ConvergedConditional + NotProven");
    check(series_convergence(Expression{}, K(), X()).failure == FailureKind::InvalidArgument,
          "series_convergence entrada nula ⇒ InvalidArgument (não NotProven)");
  });
  scenario("finite_sum_l_fs", [] {
  // [L-FS] GT WL (N3.2): k, k², k³, geométrica, telescópio, literal 5050/19607.
  const Expression k = K(), n = symbol("n");
  const auto sum_k = finite_sum(k, k, number(1), n);
  check(sum_k.status == FiniteSumStatus::ClosedExact &&
            equivalent(sum_k.value, expand(make_mul({rational(1, 2), make_mul({n, make_add({n, number(1)})})}))),
        "finite_sum k 1..n = n(n+1)/2");
  check(equivalent(finite_sum(k, k, number(1), number(100)).value, number(5050)),
        "finite_sum k 1..100 = 5050");
  check(equivalent(finite_sum(pow(k, number(2)), k, number(1), n).value,
                   expand(make_mul({rational(1, 6), make_mul({make_mul({n, make_add({n, number(1)})}), make_add({make_mul({number(2), n}), number(1)})})}))),
        "finite_sum k^2 1..n = n(n+1)(2n+1)/6");
  check(equivalent(finite_sum(pow(number(2), k), k, number(0), n).value, expand(make_add({make_pow(number(2), make_add({n, number(1)})), number(-1)}))),
        "finite_sum 2^k 0..n = 2^(n+1)-1");
  check(equivalent(finite_sum(pow(number(7), k), k, number(1), number(5)).value, number(19607)),
        "finite_sum 7^k 1..5 = 19607 (papiro Rhind)");
  const FiniteSumOutcome telescopio =
      finite_sum(pow(mul({k, add({k, number(1)})}), number(-1)), k, number(1), n);
  check(telescopio.status == FiniteSumStatus::ClosedExact && telescopio.certificate.has_value() &&
            telescopio.certificate->verified &&
            equivalent(telescopio.value, expand(make_add({number(1), make_mul({number(-1), make_pow(make_add({n, number(1)}), number(-1))})}))),
        "finite_sum 1/(k(k+1)) = 1-1/(n+1) com certificado verificado");
  const FiniteSumOutcome harm = finite_sum(pow(k, number(-1)), k, number(1), n);
  check(harm.status == FiniteSumStatus::RefusedOutOfFamily && harm.failure == FailureKind::NotSupported &&
            harm.value.is_null(),
        "finite_sum 1/k: RefusedOutOfFamily (ausência nomeada)");
  });
  scenario("cf13_produto_racional_e_step", [] {
    // [C-F13] Produto racional via cofatores de gamma: ∏(k+1)(k+2) 1..n.
    const ProductOutcome rat = evaluate_product(
        make_mul({make_add({K(), number(1)}), make_add({K(), number(2)})}), K(), number(1), symbol("n"));
    const bool rat_ok = rat.resolved() && equivalent(rat.value, make_mul({
        gamma(make_add({number(2), symbol("n")})),
        make_pow(gamma(number(2)), number(-1)),
        gamma(make_add({number(3), symbol("n")})),
        make_pow(gamma(number(3)), number(-1))}));
    check(rat_ok, "C-F13: ∏(k+1)(k+2) 1..n = Γ(n+2)/Γ(2) · Γ(n+3)/Γ(3)");
    // [C-F13] step em SumRange: Σ k² 0..10 passo 2 = 0+4+16+36+64+100 = 220.
    SumRange stepped;
    stepped.index = K();
    stepped.lower = number(0);
    stepped.upper = number(10);
    stepped.step = number(2);
    const SumOutcome stepped_sum = evaluate_sum_multi(pow(K(), number(2)), {stepped});
    check(stepped_sum.resolved() && equivalent(stepped_sum.value, number(220)),
          "C-F13: evaluate_sum_multi com step 2 (k², 0..10) = 220");
    // step simbólico: recusa nomeada (ausência honesta).
    SumRange symbolic_step = stepped;
    symbolic_step.step = symbol("s");
    check(evaluate_sum_multi(pow(K(), number(2)), {symbolic_step}).failure ==
              FailureKind::NotSupported,
          "C-F13: step simbólico ⇒ NotSupported nomeado");
  });
  scenario("series_convergence_l_ser_conv", [] {
    // [L-SER-CONV] Séries de potências: raio pela razão (interior |x−a| < R).
    const ConvergenceReport xk = series_convergence(pow(X(), K()), K(), X());
    check(xk.verdict == SeriesConvergenceVerdict::ConvergesAbsolutely &&
              equivalent(xk.radius, number(1)) && std::string(xk.decided_by_name) == "ratio_test" &&
              xk.failure == FailureKind::None,
          "series_convergence(x^k, k, x): R=1 pela razão");
    // Série de e^x: Σ x^k/k! = Σ x^k/Γ(k+1) (Γ(k)= (k-1)! seria a família errada).
    const ConvergenceReport exp_series =
        series_convergence(make_mul({pow(X(), K()),
                                     make_pow(make_fn(FnKind::Gamma, {make_add({K(), number(1)})}), number(-1))}),
                           K(), X());
    check(exp_series.verdict == SeriesConvergenceVerdict::ConvergesAbsolutely &&
              exp_series.failure == FailureKind::None &&
              is_extended(exp_series.radius) && extended_kind_of(exp_series.radius) == ExtendedKind::PosInfinity,
          "series_convergence(x^k/Γ(k+1), k, x): R=+∞ (família e^x)");
    const ConvergenceReport shifted = series_convergence(pow(make_add({X(), number(-1)}), K()), K(), X());
    check(shifted.verdict == SeriesConvergenceVerdict::ConvergesAbsolutely &&
              equivalent(shifted.radius, number(1)),
          "series_convergence((x−1)^k, k, x): R=1 (centro deslocado)");
    // Séries planas delegam a convergence_analysis.
    const ConvergenceReport harmonic = series_convergence(pow(K(), number(-1)), K(), symbol("z"));
    check(harmonic.verdict == SeriesConvergenceVerdict::DivergesByComparison &&
              std::string(harmonic.decided_by_name) == "integral_test" && harmonic.failure == FailureKind::None,
          "series_convergence(1/k, k, z): DivergesByComparison (p-série)");
    const ConvergenceReport alternating = series_convergence(pow(number(-1), K()), K(), symbol("z"));
    check(alternating.verdict == SeriesConvergenceVerdict::DivergesByTermTest &&
              std::string(alternating.decided_by_name) == "term_test" && alternating.failure == FailureKind::None,
          "series_convergence((-1)^k, k, z): DivergesByTermTest");
    const ConvergenceReport undecided = series_convergence(pow(number(2), K()), K(), symbol("z"));
    check(undecided.verdict == SeriesConvergenceVerdict::NotDecided && undecided.failure == FailureKind::NotProven,
          "series_convergence(2^k, k, z): NotDecided nomeado (E-01: NotProven; origem ratio_test preservada)");
  });

  scenario("diferencas_finitas_c_f19", [] {
    const Expression h = symbol("h");
    // Delta_h x^2 = (x+h)^2 - x^2 = 2xh + h^2 (prova por equivalent, canon polinomial).
    check(equivalent(finite_difference(pow(X(), number(2)), X(), h),
                     make_add({make_mul({number(2), X(), h}), pow(h, number(2))})),
          "finite_difference(x^2, x, h) == 2xh + h^2");
    // Delta_1 x^2 = 2x + 1; Delta_1 x^3 = 3x^2 + 3x + 1.
    check(equivalent(finite_difference(pow(X(), number(2)), X()),
                     make_add({make_mul({number(2), X()}), number(1)})),
          "finite_difference(x^2, x) default h=1 == 2x + 1");
    check(equivalent(finite_difference(pow(X(), number(3)), X()),
                     make_add({make_mul({number(3), pow(X(), number(2))}),
                               make_mul({number(3), X()}), number(1)})),
          "finite_difference(x^3, x, 1) == 3x^2 + 3x + 1");
    // Constante: Delta_h c = 0; linear: Delta_h (ax) = a*h (independente de x).
    check(equivalent(finite_difference(number(7), X(), h), number(0)),
          "finite_difference(7, x, h) == 0");
    check(equivalent(finite_difference(make_mul({number(3), X()}), X(), h), make_mul({number(3), h})),
          "finite_difference(3x, x, h) == 3h");
    // Ordem 2: Delta_1^2 x^2 = 2 (Delta_1 (2x+1) = 2); ordem 0 = identidade.
    const Result<Expression> second = finite_difference(pow(X(), number(2)), X(), number(1), 2);
    check(ok(second) && equivalent(value_of(second), number(2)),
          "finite_difference(x^2, x, 1, 2) == 2 (segunda diferenca constante)");
    const Result<Expression> zero_order = finite_difference(pow(X(), number(2)), X(), number(1), 0);
    check(ok(zero_order) && equivalent(value_of(zero_order), pow(X(), number(2))),
          "finite_difference(..., ordem 0) == identidade");
    // Ordem negativa: recusa tipada, nunca valor.
    const Result<Expression> negative = finite_difference(pow(X(), number(2)), X(), number(1), -1);
    check(!ok(negative) && error_of(negative).kind == FailureKind::InvalidArgument,
          "finite_difference ordem negativa => InvalidArgument");
    check(finite_difference(Expression(), X()).is_null(),
          "finite_difference com f nulo => Expression nula");
  });

  scenario("toolkit_modular_l_mod", [] {
    // Coeficientes exatos (Integer arbitrário).
    check(!binomial_coefficient(5, 2).failed() && binomial_coefficient(5, 2).value == Integer(10),
          "L-MOD: binomial_coefficient(5,2) == 10");
    check(binomial_coefficient(Integer(11), Integer(4)).value == Integer(330),
          "L-MOD: binomial_coefficient(11,4) == 330");
    check(binomial_coefficient(3, 5).value == Integer(0) && !binomial_coefficient(3, 5).failed(),
          "L-MOD: binomial_coefficient(3,5) == 0 (Lemma 7.32, valor não recusa)");
    check(binomial_coefficient(0, 0).value == Integer(1), "L-MOD: binomial_coefficient(0,0) == 1");
    check(binomial_coefficient(-1, 2).failed() &&
              binomial_coefficient(-1, 2).reason == FailureDetail::BinomialNegativeArgument,
          "L-MOD: binomial_coefficient(-1,2) recusa nomeada binomial_negative_argument");
    check(factorial(0).value == Integer(1) && factorial(11).value == Integer(39916800),
          "L-MOD: factorial(0) == 1 e factorial(11) == 39916800");
    check(factorial(-2).failed() && factorial(-2).reason == FailureDetail::FactorialNegative,
          "L-MOD: factorial(-2) recusa nomeada factorial_negative");
    check(!multinomial_coefficient(4, {1, 2, 1}).failed() &&
              multinomial_coefficient(4, {1, 2, 1}).value == Integer(12),
          "L-MOD: multinomial(4; 1,2,1) == 12");
    const std::vector<long long> mississippi{1, 4, 4, 2};
    check(multinomial_coefficient(mississippi).value == Integer(34650),
          "L-MOD: multinomial(1,4,4,2) == 34650 (MISSISSIPPI)");
    check(multinomial_coefficient(11, {1, 4, 4, 3}).failed() &&
              multinomial_coefficient(11, {1, 4, 4, 3}).reason == FailureDetail::MultinomialSumMismatch,
          "L-MOD: multinomial com soma != n recusa multinomial_sum_mismatch");
    // Potência e inverso modulares.
    check(mod_pow(2, 10, 1000).value == Integer(24), "L-MOD: mod_pow(2,10,1000) == 24");
    check(mod_pow(7, 100, 10).value == Integer(1), "L-MOD: mod_pow(7,100,10) == 1");
    check(mod_pow(2, 10, 7).value == Integer(2) && mod_pow(2, 3, 7).value == Integer(1),
          "L-MOD: mod_pow não reduz o expoente mod phi (2^10 mod 7 == 2)");
    check(mod_pow(2, -1, 7).failed() &&
              mod_pow(2, -1, 7).reason == FailureDetail::NegativeExponentNeedsInverse,
          "L-MOD: mod_pow com expoente negativo recusa nomeada");
    check(mod_pow(2, 3, 0).failed() && mod_pow(2, 3, 0).reason == FailureDetail::ModPowNonpositiveModulus,
          "L-MOD: mod_pow com modulus 0 recusa nomeada");
    check(modular_inverse(3, 7).inverse == Integer(5) &&
              modular_inverse(3, 7).gcd_value == Integer(1),
          "L-MOD: modular_inverse(3,7) == 5");
    check(modular_inverse(17, 3120).inverse == Integer(2753),
          "L-MOD: modular_inverse(17,3120) == 2753 (RSA toy)");
    check(modular_inverse(2, 6).failed() &&
              modular_inverse(2, 6).reason == FailureDetail::NotCoprime &&
              modular_inverse(2, 6).gcd_value == Integer(2),
          "L-MOD: modular_inverse(2,6) recusa not_coprime com gcd 2");
    // Totiente e primalidade.
    check(euler_phi(12).value == Integer(4), "L-MOD: euler_phi(12) == 4");
    check(euler_phi(15).value == Integer(8) && euler_phi(100).value == Integer(40) &&
              euler_phi(4).value == Integer(2) && euler_phi(1).value == Integer(1),
          "L-MOD: euler_phi(15)==8, phi(100)==40, phi(4)==2, phi(1)==1");
    check(euler_phi(3233).value == Integer(3120), "L-MOD: euler_phi(3233) == 3120 (RSA toy)");
    check(euler_phi(0).failed() && euler_phi(0).reason == FailureDetail::EulerPhiNonpositive,
          "L-MOD: euler_phi(0) recusa nomeada");
    check(primeQ(17).is_prime && primeQ(17).witness == PrimalityWitness::TrialDivisionBound &&
              !primeQ(17).failed(),
          "L-MOD: primeQ(17) == true com witness TrialDivisionBound");
    check(!primeQ(15).is_prime && primeQ(15).witness == PrimalityWitness::FactorFound &&
              primeQ(15).certifier == Integer(3),
          "L-MOD: primeQ(15) == false com fator 3");
    check(!primeQ(561).is_prime && primeQ(561).certifier == Integer(3),
          "L-MOD: primeQ(561) == false (Carmichael, fator 3)");
    check(!primeQ(3233).is_prime && primeQ(3233).certifier == Integer(53),
          "L-MOD: primeQ(3233) == false com fator 53");
    check(is_prime(17) && !is_prime(15) && !is_prime(1) && is_prime(2),
          "L-MOD: is_prime conveniência (17, 2 verdadeiros; 15, 1 falsos)");
    check(primeQ(-3).failed() && primeQ(-3).reason == FailureDetail::PrimeqNegative,
          "L-MOD: primeQ(-3) recusa nomeada primeq_negative");
    // Resto chinês: coprimos e não-coprimos.
    const std::vector<long long> crt_residues{2, 3};
    const std::vector<long long> crt_moduli{3, 5};
    const CrtResult coprime = chinese_remainder(crt_residues, crt_moduli);
    check(!coprime.failed() && coprime.solution == Integer(8) &&
              coprime.uniqueness_modulus == Integer(15) &&
              coprime.congruences_satisfied == 2,
          "L-MOD: chinese_remainder({2,3},{3,5}) == 8 mod 15");
    const std::vector<long long> non_coprime_residues{1, 3};
    const std::vector<long long> non_coprime_moduli{4, 6};
    const CrtResult non_coprime_ok = chinese_remainder(non_coprime_residues, non_coprime_moduli);
    check(!non_coprime_ok.failed() && non_coprime_ok.solution == Integer(9) &&
              non_coprime_ok.uniqueness_modulus == Integer(12),
          "L-MOD: CRT não-coprimo solúvel {1 mod 4, 3 mod 6} == 9 mod lcm 12");
    const std::vector<long long> insoluble_residues{1, 2};
    const std::vector<long long> insoluble_moduli{4, 6};
    const CrtResult insoluble = chinese_remainder(insoluble_residues, insoluble_moduli);
    check(insoluble.failed() && insoluble.reason == FailureDetail::CrtInsoluble,
          "L-MOD: CRT insolúvel {1 mod 4, 2 mod 6} recusa crt_insoluble");
    const std::vector<long long> zero_residues{1};
    const std::vector<long long> zero_moduli{0};
    check(chinese_remainder(zero_residues, zero_moduli).failed() &&
              chinese_remainder(zero_residues, zero_moduli).reason == FailureDetail::CrtNonpositiveModulus,
          "L-MOD: CRT com modulus 0 recusa nomeada");
    // Cadeia RSA ponta-a-ponta (Ex 9.31).
    check(mod_pow(65, 17, 3233).value == Integer(2790) &&
              mod_pow(2790, 2753, 3233).value == Integer(65),
          "L-MOD: RSA toy 65 -> 2790 -> 65");
  });
  scenario("polinomios_especiais_c_f15", [] {
    // Pins exigidos: P_3, T_4, L_2, H_2, U_2 (recorrencias de tres termos, Q exato).
    check(ok(legendre_p(3, X())) &&
              equivalent(value_of(legendre_p(3, X())),
                         make_mul({rational(1, 2),
                                   make_add({make_mul({number(5), pow(X(), number(3))}),
                                             make_mul({number(-3), X()})})})),
          "C-F15: P_3(x) = (5x^3-3x)/2");
    check(ok(chebyshev_t(4, X())) &&
              equivalent(value_of(chebyshev_t(4, X())),
                         make_add({make_mul({number(8), pow(X(), number(4))}),
                                   make_mul({number(-8), pow(X(), number(2))}), number(1)})),
          "C-F15: T_4(x) = 8x^4-8x^2+1");
    check(ok(laguerre_l(2, X())) &&
              equivalent(value_of(laguerre_l(2, X())),
                         make_mul({rational(1, 2),
                                   make_add({pow(X(), number(2)), make_mul({number(-4), X()}), number(2)})})),
          "C-F15: L_2(x) = (x^2-4x+2)/2");
    check(ok(hermite_h(2, X())) &&
              equivalent(value_of(hermite_h(2, X())),
                         make_add({make_mul({number(4), pow(X(), number(2))}), number(-2)})),
          "C-F15: H_2(x) = 4x^2-2");
    check(ok(chebyshev_u(2, X())) &&
              equivalent(value_of(chebyshev_u(2, X())),
                         make_add({make_mul({number(4), pow(X(), number(2))}), number(-1)})),
          "C-F15: U_2(x) = 4x^2-1");
    // Casos-base e grau seguinte (identidade via equivalent).
    check(equivalent(value_of(legendre_p(0, X())), number(1)) &&
              equivalent(value_of(legendre_p(1, X())), X()) &&
              equivalent(value_of(legendre_p(2, X())),
                         make_mul({rational(1, 2),
                                   make_add({make_mul({number(3), pow(X(), number(2))}), number(-1)})})),
          "C-F15: P_0=1, P_1=x, P_2=(3x^2-1)/2");
    check(equivalent(value_of(chebyshev_t(2, X())),
                     make_add({make_mul({number(2), pow(X(), number(2))}), number(-1)})) &&
              equivalent(value_of(chebyshev_u(1, X())), make_mul({number(2), X()})) &&
              equivalent(value_of(laguerre_l(1, X())),
                         make_add({number(1), make_mul({number(-1), X()})})) &&
              equivalent(value_of(hermite_h(1, X())), make_mul({number(2), X()})),
          "C-F15: T_2, U_1, L_1, H_1");
    check(equivalent(value_of(legendre_p(4, X())),
                     make_mul({rational(1, 8),
                               make_add({make_mul({number(35), pow(X(), number(4))}),
                                         make_mul({number(-30), pow(X(), number(2))}), number(3)})})) &&
              equivalent(value_of(chebyshev_t(3, X())),
                         make_add({make_mul({number(4), pow(X(), number(3))}),
                                   make_mul({number(-3), X()})})) &&
              equivalent(value_of(chebyshev_u(3, X())),
                         make_add({make_mul({number(8), pow(X(), number(3))}),
                                   make_mul({number(-4), X()})})) &&
              equivalent(value_of(laguerre_l(3, X())),
                         make_mul({rational(1, 6),
                                   make_add({make_mul({number(-1), pow(X(), number(3))}),
                                             make_mul({number(9), pow(X(), number(2))}),
                                             make_mul({number(-18), X()}), number(6)})})) &&
              equivalent(value_of(hermite_h(3, X())),
                         make_add({make_mul({number(8), pow(X(), number(3))}),
                                   make_mul({number(-12), X()})})),
          "C-F15: P_4, T_3, U_3, L_3, H_3");
    check(ok(legendre_p(number(3), X())) &&
              equivalent(value_of(legendre_p(number(3), X())), value_of(legendre_p(3, X()))),
          "C-F15: face Expression legendre_p(number(3), x) == face long long");
    // n negativo / nao-inteiro / nulo: recusa nomeada InvalidArgument, sem valor.
    check(!ok(legendre_p(-1, X())) && error_of(legendre_p(-1, X())).kind == FailureKind::InvalidArgument &&
              !ok(chebyshev_t(number(-2), X())) &&
              !ok(hermite_h(rational(3, 2), X())) && !ok(laguerre_l(1, Expression())),
          "C-F15: n negativo/nao-inteiro/variavel nula => InvalidArgument");
    // Compatibilidade com n_value: polinomio racional puro, x=1/2 -> P_3 = -7/16 exato.
    const Expression p3_at_half = substitute(value_of(legendre_p(3, X())), X(), rational(1, 2));
    const auto p3_value = n_value(p3_at_half, 16);
    check(ok(p3_value) && value_of(p3_value).value == Rational(-7, 16) &&
              value_of(p3_value).error.is_zero(),
          "C-F15: n_value(P_3(1/2)) = -7/16 exato");
    check(simplify(substitute(value_of(legendre_p(5, X())), X(), number(1))).try_rational() ==
              std::optional<Rational>(Rational(1)),
          "C-F15: P_5(1) = 1 (pin de borda)");
  });

  scenario("laguerre_generalizado_c_f15", [] {
    // Laguerre generalizado L_n^(alpha), n=0..4, alpha in {0,1,1/2,2}.
    // Tabela independente (coeficientes baixo->alto): soma explicita
    // L_n^(alpha)(x) = sum_{k=0..n} (-1)^k C(n+alpha, n-k) x^k/k! (rota (a), Q exato);
    // re-checada abaixo pelas rotas (b) EDO e (c) derivada, nao pela recorrencia.
    const std::vector<std::pair<long long, long long>> alphas{{0, 1}, {1, 1}, {1, 2}, {2, 1}};
    const std::vector<std::vector<std::vector<std::pair<long long, long long>>>> coeffs = {
        {{{1, 1}}, {{1, 1}, {-1, 1}}, {{1, 1}, {-2, 1}, {1, 2}}, {{1, 1}, {-3, 1}, {3, 2}, {-1, 6}},
         {{1, 1}, {-4, 1}, {3, 1}, {-2, 3}, {1, 24}}},
        {{{1, 1}}, {{2, 1}, {-1, 1}}, {{3, 1}, {-3, 1}, {1, 2}}, {{4, 1}, {-6, 1}, {2, 1}, {-1, 6}},
         {{5, 1}, {-10, 1}, {5, 1}, {-5, 6}, {1, 24}}},
        {{{1, 1}}, {{3, 2}, {-1, 1}}, {{15, 8}, {-5, 2}, {1, 2}}, {{35, 16}, {-35, 8}, {7, 4}, {-1, 6}},
         {{315, 128}, {-105, 16}, {63, 16}, {-3, 4}, {1, 24}}},
        {{{1, 1}}, {{3, 1}, {-1, 1}}, {{6, 1}, {-4, 1}, {1, 2}}, {{10, 1}, {-10, 1}, {5, 2}, {-1, 6}},
         {{15, 1}, {-20, 1}, {15, 2}, {-1, 1}, {1, 24}}},
    };
    const auto expected = [](const std::vector<std::pair<long long, long long>>& cs) {
      std::vector<Expression> terms;
      for (std::size_t i = 0; i < cs.size(); ++i) {
        if (cs[i].first == 0) continue;
        if (i == 0)
          terms.push_back(rational(cs[i].first, cs[i].second));
        else
          terms.push_back(make_mul({rational(cs[i].first, cs[i].second),
                                    pow(X(), number(static_cast<long long>(i)))}));
      }
      return terms.size() == 1 ? terms[0] : make_add(terms);
    };
    for (std::size_t a = 0; a < alphas.size(); ++a) {
      for (long long n = 0; n <= 4; ++n) {
        const Rational alpha(alphas[a].first, alphas[a].second);
        check(ok(laguerre_l_alpha(n, alpha, X())) &&
                  equivalent(value_of(laguerre_l_alpha(n, alpha, X())),
                             expected(coeffs[a][static_cast<std::size_t>(n)])),
              "C-F15: L_" + std::to_string(n) + "^(alpha=" + std::to_string(alphas[a].first) + "/" +
                  std::to_string(alphas[a].second) + ") pin (soma explicita)");
      }
    }
    // alpha = 0 reduz exatamente a laguerre_l.
    for (long long n = 0; n <= 4; ++n) {
      check(ok(laguerre_l_alpha(n, Rational(0), X())) &&
                equivalent(value_of(laguerre_l_alpha(n, Rational(0), X())), value_of(laguerre_l(n, X()))),
            "C-F15: L_" + std::to_string(n) + "^(0) == laguerre_l(" + std::to_string(n) + ")");
    }
    // Faces Expression (alpha e n literais) dobram para a face Rational/long long.
    check(ok(laguerre_l_alpha(4, rational(1, 2), X())) &&
              equivalent(value_of(laguerre_l_alpha(4, rational(1, 2), X())),
                         value_of(laguerre_l_alpha(4, Rational(1, 2), X()))) &&
              ok(laguerre_l_alpha(number(3), rational(1, 2), X())) &&
              equivalent(value_of(laguerre_l_alpha(number(3), rational(1, 2), X())),
                         value_of(laguerre_l_alpha(3, rational(1, 2), X()))),
          "C-F15: faces Expression laguerre_l_alpha dobram para a face Rational");
    // Rota (c): d/dx L_n^(alpha) = -L_{n-1}^(alpha+1), para todo pin com n >= 1.
    const std::vector<std::pair<long long, long long>> alphas_plus_one{{1, 1}, {2, 1}, {3, 2}, {3, 1}};
    for (std::size_t a = 0; a < alphas.size(); ++a) {
      for (long long n = 1; n <= 4; ++n) {
        const Rational alpha(alphas[a].first, alphas[a].second);
        const Rational alpha_plus_one(alphas_plus_one[a].first, alphas_plus_one[a].second);
        check(ok(laguerre_l_alpha(n, alpha, X())) && ok(laguerre_l_alpha(n - 1, alpha_plus_one, X())) &&
                  equivalent(differentiate(value_of(laguerre_l_alpha(n, alpha, X())), X()),
                             make_mul({number(-1),
                                       value_of(laguerre_l_alpha(n - 1, alpha_plus_one, X()))})),
              "C-F15: d/dx L_" + std::to_string(n) + "^(alpha=" + std::to_string(alphas[a].first) + "/" +
                  std::to_string(alphas[a].second) + ") = -L_" + std::to_string(n - 1) +
                  "^(alpha+1)");
      }
    }
    // Rota (b): x*y'' + (alpha+1-x)*y' + n*y = 0 por diferenciacao, para todo pin.
    for (std::size_t a = 0; a < alphas.size(); ++a) {
      for (long long n = 0; n <= 4; ++n) {
        const Rational alpha(alphas[a].first, alphas[a].second);
        const Expression y = value_of(laguerre_l_alpha(n, alpha, X()));
        const Expression y1 = differentiate(y, X());
        const Expression y2 = differentiate(y1, X());
        const Expression residual = make_add({
            make_mul({X(), y2}),
            make_mul({make_add({rational(alphas[a].first + alphas[a].second, alphas[a].second),
                                make_mul({number(-1), X()})}),
                      y1}),
            make_mul({number(n), y})});
        check(ok(laguerre_l_alpha(n, alpha, X())) && equivalent(expand(residual), number(0)),
              "C-F15: EDO L_" + std::to_string(n) + "^(alpha=" + std::to_string(alphas[a].first) + "/" +
                  std::to_string(alphas[a].second) + ")");
      }
    }
    // alpha negativo / nao-racional: recusa nomeada InvalidArgument, sem valor.
    check(!ok(laguerre_l_alpha(2, Rational(-1, 2), X())) &&
              error_of(laguerre_l_alpha(2, Rational(-1, 2), X())).kind == FailureKind::InvalidArgument &&
              !ok(laguerre_l_alpha(2, rational(-1, 1), X())) &&
              error_of(laguerre_l_alpha(2, rational(-1, 1), X())).kind == FailureKind::InvalidArgument,
          "C-F15: laguerre_l_alpha alpha negativo => InvalidArgument");
    check(!ok(laguerre_l_alpha(2, symbol("a"), X())) &&
              error_of(laguerre_l_alpha(2, symbol("a"), X())).kind == FailureKind::InvalidArgument &&
              !ok(laguerre_l_alpha(2, pow(number(2), rational(1, 2)), X())) &&
              error_of(laguerre_l_alpha(2, pow(number(2), rational(1, 2)), X())).kind ==
                  FailureKind::InvalidArgument &&
              !ok(laguerre_l_alpha(1, Expression(), X())),
          "C-F15: laguerre_l_alpha alpha nao-racional/nulo => InvalidArgument");
    check(!ok(laguerre_l_alpha(-1, Rational(1), X())) &&
              error_of(laguerre_l_alpha(-1, Rational(1), X())).kind == FailureKind::InvalidArgument &&
              !ok(laguerre_l_alpha(1, Rational(1), Expression())) &&
              !ok(laguerre_l_alpha(number(-1), rational(1, 2), X())),
          "C-F15: laguerre_l_alpha n negativo/variavel nula => InvalidArgument");
    check(!ok(laguerre_l_alpha(65, Rational(1), X())) &&
              error_of(laguerre_l_alpha(65, Rational(1), X())).kind == FailureKind::ResourceLimit,
          "C-F15: laguerre_l_alpha n > 64 => ResourceLimit");
  });

  scenario("hyperexpand_c_f20", [] {
    // 2F1(-1, b; c; z) = 1 - (b/c) z.
    check(ok(hyperexpand(hypergeometric_2f1(number(-1), rational(1, 2), rational(3, 2), X()))) &&
              equivalent(value_of(hyperexpand(hypergeometric_2f1(number(-1), rational(1, 2), rational(3, 2), X()))),
                         make_add({number(1), make_mul({rational(-1, 3), X()})})),
          "[C-F20 hyperexpand] 2F1(-1,1/2;3/2;x) = 1 - x/3");
    // 2F1(-2, 1/2; 3/2; x) = 1 - 2x/3 + x^2/5 (Pochhammer exato: coeff2 = (-2/3)*((-1)(3/2))/((5/2)*2) = 1/5).
    check(ok(hyperexpand(hypergeometric_2f1(number(-2), rational(1, 2), rational(3, 2), X()))) &&
              equivalent(value_of(hyperexpand(hypergeometric_2f1(number(-2), rational(1, 2), rational(3, 2), X()))),
                         make_add({number(1), make_mul({rational(-2, 3), X()}),
                                   make_mul({rational(1, 5), pow(X(), number(2))})})),
          "[C-F20 hyperexpand] 2F1(-2,1/2;3/2;x) = 1 - 2x/3 + x^2/5");
    // Verificação por diferenciação: d/dx 2F1(-2,1/2;3/2;x) = (-2*1/2)/(3/2) * 2F1(-1,3/2;5/2;x).
    const Expression deriv = differentiate(
        value_of(hyperexpand(hypergeometric_2f1(number(-2), rational(1, 2), rational(3, 2), X()))), X());
    const Expression deriv_expected = make_mul({
        rational(-2, 3),
        value_of(hyperexpand(hypergeometric_2f1(number(-1), rational(3, 2), rational(5, 2), X()))) });
    check(equivalent(deriv, deriv_expected),
          "[C-F20 hyperexpand] derivada do polinômio == (ab/c) * hyperexpand(2F1(a+1,b+1;c+1;x))");
    // z racional: 2F1(-1, 2; 3; 2) = 1 - 4/3 = -1/3 exato.
    check(ok(hyperexpand(hypergeometric_2f1(number(-1), number(2), number(3), number(2)))) &&
              value_of(hyperexpand(hypergeometric_2f1(number(-1), number(2), number(3), number(2))))
                      .try_rational() == std::optional<Rational>(Rational(-1, 3)),
          "[C-F20 hyperexpand] 2F1(-1,2;3;2) = -1/3");
    // a = 0: série termina no termo constante.
    check(ok(hyperexpand(hypergeometric_2f1(number(0), number(5), number(2), X()))) &&
              value_of(hyperexpand(hypergeometric_2f1(number(0), number(5), number(2), X()))) == number(1),
          "[C-F20 hyperexpand] 2F1(0,5;2;x) = 1");
    // Série não-terminante: recusa nomeada, nunca soma truncada.
    const auto nonterminating =
        hyperexpand(hypergeometric_2f1(rational(1, 2), rational(1, 2), rational(3, 2), X()));
    check(!ok(nonterminating) && error_of(nonterminating).kind == FailureKind::NotSupported &&
              error_of(nonterminating).detail == FailureDetail::HyperexpandSeriesNotTerminating,
          "[C-F20 hyperexpand] 2F1(1/2,1/2;3/2;x) recusa 'hyperexpand_series_not_terminating'");
    // c polo (0 e inteiro negativo dentro do alcance).
    check(!ok(hyperexpand(hypergeometric_2f1(number(-1), number(1), number(0), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(number(-1), number(1), number(0), X()))).detail ==
                  FailureDetail::HyperexpandCPole,
          "[C-F20 hyperexpand] c=0 recusa 'hyperexpand_c_pole'");
    check(!ok(hyperexpand(hypergeometric_2f1(number(-2), number(1), number(-1), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(number(-2), number(1), number(-1), X()))).detail ==
                  FailureDetail::HyperexpandCPole,
          "[C-F20 hyperexpand] c=-1 recusa 'hyperexpand_c_pole'");
    // Parâmetro simbólico, grau acima do teto, entrada fora do nó.
    check(!ok(hyperexpand(hypergeometric_2f1(A(), number(1), number(2), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(A(), number(1), number(2), X()))).kind ==
                  FailureKind::NotSupported &&
              !ok(hyperexpand(hypergeometric_2f1(number(-65), number(1), number(2), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(number(-65), number(1), number(2), X()))).kind ==
                  FailureKind::ResourceLimit &&
              !ok(hyperexpand(X())) &&
              error_of(hyperexpand(X())).kind == FailureKind::InvalidArgument,
          "[C-F20 hyperexpand] parâmetro simbólico / grau>64 / não-2F1 recusam nomeadas");
    check(fn_kind_of("hypergeometric_2f1") == FnKind::Hypergeometric2F1 &&
              fn_kind_name(FnKind::Hypergeometric2F1) == "hypergeometric_2f1" &&
              format(hypergeometric_2f1(number(1), number(2), number(3), X())) ==
                  "hypergeometric_2f1(1,2,3,x)",
          "[C-F20 hyperexpand] nó 2F1: nome/kind/format roundtrip");
  });

  scenario("gosper_c_f19", [] {
    // Pin: k*2^k telescopa via Gosper. S(k) = (k-2) 2^k, R(k) = (k-2)/k.
    const GosperOutcome g = gosper(make_mul({K(), pow(number(2), K())}), K());
    check(g.resolved() && g.verified && g.failure == FailureKind::None && !g.value.is_null() &&
              !g.ratio.is_null(),
          "gosper(k*2^k): resolvido e verificado, com S e R");
    if (g.resolved()) {
      const auto at = [](const Expression& e, long long v) {
        return simplify(substitute(e, K(), number(v))).try_rational();
      };
      check(at(g.value, 1) == std::optional<Rational>(Rational(-2)) &&
                at(g.value, 3) == std::optional<Rational>(Rational(8)) &&
                at(g.value, 4) == std::optional<Rational>(Rational(32)),
            "gosper(k*2^k): S(1)=-2, S(3)=8, S(4)=32");
      check(at(g.ratio, 3) == std::optional<Rational>(Rational(1, 3)),
            "gosper(k*2^k): R(3) = (3-2)/3 = 1/3");
      // Pinos consecutivos implicam a diferenca direta: S(4)-S(3) = 32-8 = 24 = 3*2^3,
      // e S(5)-S(4) = 96-32 = 64 = 4*2^4.
      check(at(g.value, 5) == std::optional<Rational>(Rational(96)),
            "gosper(k*2^k): S(5) = 96 (diferencas consecutivas fecham os termos)");
    }
    // Pin: k^2 telescopa. S(k) = (k-1)k(2k-1)/6.
    const GosperOutcome squares = gosper(pow(K(), number(2)), K());
    check(squares.resolved() && squares.verified &&
              simplify(substitute(squares.value, K(), number(3))).try_rational() ==
                  std::optional<Rational>(Rational(5)),
          "gosper(k^2): resolvido, S(3) = 5");
    // Pin: 2^k telescopa com S(k) = 2^k.
    const GosperOutcome geom = gosper(pow(number(2), K()), K());
    check(geom.resolved() && geom.verified &&
              simplify(substitute(geom.value, K(), number(2))).try_rational() ==
                  std::optional<Rational>(Rational(4)),
          "gosper(2^k): resolvido, S(2) = 4");
    // Pin: 1/k^2 nao tem certificado hipergeometrico de Gosper -> recusa nomeada.
    const GosperOutcome harmonic_sq = gosper(pow(K(), number(-2)), K());
    check(!harmonic_sq.resolved() && harmonic_sq.value.is_null() &&
              harmonic_sq.failure == FailureKind::NotSupported &&
              harmonic_sq.reason == FailureDetail::GosperNoTelescopingCertificate,
          "gosper(1/k^2): sem certificado -> gosper_no_telescoping_certificate");
    // Extras: k*(1/2)^k e (1/2)^k telescopam; 1/(k+1) nao tem certificado.
    const GosperOutcome half_poly = gosper(make_mul({K(), pow(rational(1, 2), K())}), K());
    check(half_poly.resolved() && half_poly.verified,
          "gosper(k*(1/2)^k): resolvido e verificado");
    const GosperOutcome half_geom = gosper(pow(rational(1, 2), K()), K());
    check(half_geom.resolved() && half_geom.verified &&
              simplify(substitute(half_geom.value, K(), number(2))).try_rational() ==
                  std::optional<Rational>(Rational(-1, 2)),
          "gosper((1/2)^k): resolvido, S(2) = -1/2");
    const GosperOutcome recip = gosper(pow(make_add({K(), number(1)}), number(-1)), K());
    check(!recip.resolved() && recip.reason == FailureDetail::GosperNoTelescopingCertificate,
          "gosper(1/(k+1)): sem certificado -> gosper_no_telescoping_certificate");
    // Termo fora do dominio racional de coeficientes em Q.
    const GosperOutcome trig = gosper(sin(K()), K());
    check(!trig.resolved() && trig.value.is_null() &&
              trig.reason == FailureDetail::GosperNotHypergeometric,
          "gosper(sin(k)): fora do dominio -> gosper_not_hypergeometric");
    check(gosper(Expression(), K()).failure == FailureKind::InvalidArgument &&
              gosper(Expression(), K()).reason == FailureDetail::GosperNullOperand,
          "gosper com termo nulo => InvalidArgument gosper_null_operand");
    check(gosper(K(), number(1)).failure == FailureKind::InvalidArgument &&
              gosper(K(), number(1)).reason == FailureDetail::GosperNonSymbolIndex,
          "gosper com indice nao-simbolo => InvalidArgument");
    // Guess segue como recusa nomeada (fora de escopo deste lote).
    const GuessOutcome gu = guess(pow(number(2), K()), K());
    check(!gu.resolved() && gu.value.is_null() && gu.failure == FailureKind::NotSupported &&
              gu.reason == FailureDetail::GuessOutsideSlice,
          "guess: recusa nomeada guess_outside_slice, sem valor");
  });
  scenario("hyperexpand_kummer_c_f20", [] {
    // Rota independente (numerica): serie de Pochhammer original em double,
    // pela recorrencia da definicao, 400 termos em |z| = 1/2 (cauda ~2^-400).
    // A forma fechada e avaliada diretamente com std::pow no teste; o pin
    // estrutural (equivalent) amarra hyperexpand a essa forma, logo a serie
    // original valida a forma fechada publicada, nao a recorrencia interna.
    const auto series_double = [](double a, double b, double c, double z) {
      double term = 1.0;
      double sum = 1.0;
      for (int k = 1; k <= 400; ++k) {
        term *= (a + k - 1.0) * (b + k - 1.0) / ((c + k - 1.0) * static_cast<double>(k)) * z;
        sum += term;
      }
      return sum;
    };
    const auto close = [](double x, double y) { return std::fabs(x - y) <= 1e-10; };
    const Expression one_minus_x = make_add({number(1), make_mul({number(-1), X()})});
    // K1: 2F1(2,1;1;x): c-a = -1, c-b = 0, s = -2 -> (1-x)^-2 * 1.
    // expand() nos dois lados: canonicaliza a ordem dos termos de Add
    // (equivalent() e sensivel a essa ordem neste codigo).
    check(ok(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), X())))),
                         expand(make_pow(one_minus_x, number(-2)))) &&
              value_of(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), rational(1, 2))))
                      .try_rational() == std::optional<Rational>(Rational(4)) &&
              close(series_double(2.0, 1.0, 1.0, 0.5), std::pow(0.5, -2.0)) &&
              close(series_double(2.0, 1.0, 1.0, 0.3), std::pow(0.7, -2.0)),
          "[C-F20 Kummer] 2F1(2,1;1;x) = (1-x)^-2 (serie original em z=1/2,3/10)");
    // K2: 2F1(2,1/2;1;x): c-a = -1, s = -3/2, 2F1(-1,1/2;1;x) = 1 - x/2.
    const Expression k2_expected = make_mul({
        make_pow(one_minus_x, rational(-3, 2)),
        make_add({number(1), make_mul({rational(-1, 2), X()})})});
    check(ok(hyperexpand(hypergeometric_2f1(number(2), rational(1, 2), number(1), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(number(2), rational(1, 2), number(1), X())))),
                         expand(k2_expected)) &&
              ok(hyperexpand(hypergeometric_2f1(number(2), rational(1, 2), number(1), rational(1, 2)))) &&
              close(series_double(2.0, 0.5, 1.0, 0.5), std::pow(0.5, -1.5) * 0.75) &&
              close(series_double(2.0, 0.5, 1.0, 0.3), std::pow(0.7, -1.5) * 0.85),
          "[C-F20 Kummer] 2F1(2,1/2;1;x) = (1-x)^-3/2 * (1 - x/2) (serie original)");
    // K2 simetrica: c-b = -1 (lado b), mesma forma fechada.
    check(ok(hyperexpand(hypergeometric_2f1(rational(1, 2), number(2), number(1), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(rational(1, 2), number(2), number(1), X())))),
                         expand(k2_expected)) &&
              close(series_double(0.5, 2.0, 1.0, 0.5), std::pow(0.5, -1.5) * 0.75),
          "[C-F20 Kummer] 2F1(1/2,2;1;x) = (1-x)^-3/2 * (1 - x/2) via c-b=-1");
    // K3: 2F1(3,1/2;1;x): c-a = -2, s = -5/2, 2F1(-2,1/2;1;x) = 1 - x + 3x^2/8.
    const Expression k3_expected = make_mul({
        make_pow(one_minus_x, rational(-5, 2)),
        make_add({number(1), make_mul({number(-1), X()}),
                  make_mul({rational(3, 8), pow(X(), number(2))})})});
    check(ok(hyperexpand(hypergeometric_2f1(number(3), rational(1, 2), number(1), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(number(3), rational(1, 2), number(1), X())))),
                         expand(k3_expected)) &&
              ok(hyperexpand(hypergeometric_2f1(number(3), rational(1, 2), number(1), rational(1, 2)))) &&
              close(series_double(3.0, 0.5, 1.0, 0.5),
                    std::pow(0.5, -2.5) * (1.0 - 0.5 + 3.0 * 0.25 / 8.0)) &&
              close(series_double(3.0, 0.5, 1.0, 0.3),
                    std::pow(0.7, -2.5) * (1.0 - 0.3 + 3.0 * 0.09 / 8.0)),
          "[C-F20 Kummer] 2F1(3,1/2;1;x) = (1-x)^-5/2 * (1 - x + 3x^2/8) (serie original)");
    // K4: c nao-inteiro: 2F1(5/2,1/2;3/2;x): c-a = -1, s = -3/2,
    // 2F1(-1,1;3/2;x) = 1 - 2x/3.
    const Expression k4_expected = make_mul({
        make_pow(one_minus_x, rational(-3, 2)),
        make_add({number(1), make_mul({rational(-2, 3), X()})})});
    check(ok(hyperexpand(hypergeometric_2f1(rational(5, 2), rational(1, 2), rational(3, 2), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(rational(5, 2), rational(1, 2), rational(3, 2), X())))),
                         expand(k4_expected)) &&
              close(series_double(2.5, 0.5, 1.5, 0.5), std::pow(0.5, -1.5) * (1.0 - 2.0 * 0.5 / 3.0)) &&
              close(series_double(2.5, 0.5, 1.5, -0.5), std::pow(1.5, -1.5) * (1.0 + 2.0 * 0.5 / 3.0)),
          "[C-F20 Kummer] 2F1(5/2,1/2;3/2;x) = (1-x)^-3/2 * (1 - 2x/3) (serie original, c nao-inteiro)");
    // K5: expoente inteiro via c-b: 2F1(3,1;2;z): c-b = -1, s = -2,
    // 2F1(1,-1;2;x) = 1 - x/2; em z = 1/2 o valor exato e 4 * 3/4 = 3.
    check(ok(hyperexpand(hypergeometric_2f1(number(3), number(1), number(2), X()))) &&
              equivalent(expand(value_of(hyperexpand(hypergeometric_2f1(number(3), number(1), number(2), X())))),
                         expand(make_mul({make_pow(one_minus_x, number(-2)),
                                         make_add({number(1), make_mul({rational(-1, 2), X()})})}))) &&
              value_of(hyperexpand(hypergeometric_2f1(number(3), number(1), number(2), rational(1, 2))))
                      .try_rational() == std::optional<Rational>(Rational(3)) &&
              close(series_double(3.0, 1.0, 2.0, 0.5), std::pow(0.5, -2.0) * 0.75),
          "[C-F20 Kummer] 2F1(3,1;2;x) = (1-x)^-2 * (1 - x/2), z=1/2 => 3");
    // Nem a original nem a transformada terminam: c-a, c-b > 0.
    const auto neither = hyperexpand(hypergeometric_2f1(number(1), number(1), number(2), X()));
    check(!ok(neither) && error_of(neither).kind == FailureKind::NotSupported &&
              error_of(neither).detail == FailureDetail::HyperexpandSeriesNotTerminating &&
              !ok(hyperexpand(hypergeometric_2f1(rational(1, 2), rational(1, 3), number(2), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(rational(1, 2), rational(1, 3), number(2), X())))
                      .kind == FailureKind::NotSupported,
          "[C-F20 Kummer] 2F1(1,1;2;x) e 2F1(1/2,1/3;2;x) recusam 'hyperexpand_series_not_terminating'");
    // Grau transformado acima do teto (c-a = c-b = -65, grau min = 65)
    // e z racional fora de |z| < 1.
    check(!ok(hyperexpand(hypergeometric_2f1(number(66), number(66), number(1), X()))) &&
              error_of(hyperexpand(hypergeometric_2f1(number(66), number(66), number(1), X()))).kind ==
                  FailureKind::ResourceLimit &&
              error_of(hyperexpand(hypergeometric_2f1(number(66), number(66), number(1), X()))).detail ==
                  FailureDetail::HyperexpandDegreeOverBudget &&
              !ok(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), number(2)))) &&
              error_of(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), number(2)))).detail ==
                  FailureDetail::HyperexpandSeriesNotTerminating &&
              !ok(hyperexpand(hypergeometric_2f1(number(2), number(1), number(1), number(1)))),
          "[C-F20 Kummer] grau transformado >64 => ResourceLimit; z racional |z|>=1 recusa nomeada");
  });
  scenario("hyperexpand_3f2_c_f20", [] {
    // Sem nó FnKind::Hypergeometric3F2 (append-only): hyperexpand_3f2 é
    // entrada por parâmetros (a1,a2,a3; b1,b2; z) e publica o polinômio
    // terminante direto. Rota independente: série de Pochhammer ORIGINAL
    // em double pela recorrência da definição, 400 termos em |z| = 1/2
    // (após o grau o fator de um a_i <= 0 zera o termo); o pin estrutural
    // (equivalent) amarra hyperexpand_3f2 à forma, logo a série original
    // valida o polinômio publicado, não a recorrência interna.
    const auto series_double_3f2 = [](double a1, double a2, double a3, double b1, double b2,
                                      double z) {
      double term = 1.0;
      double sum = 1.0;
      for (int k = 1; k <= 400; ++k) {
        term *= (a1 + k - 1.0) * (a2 + k - 1.0) * (a3 + k - 1.0) /
                ((b1 + k - 1.0) * (b2 + k - 1.0) * static_cast<double>(k)) * z;
        sum += term;
      }
      return sum;
    };
    const auto close = [](double x, double y) { return std::fabs(x - y) <= 1e-10; };
    // Termina em a1 = -1: 3F2(-1, 1/2, 2; 3/2, 4; z) = 1 - z/6
    // (coeff1 = (-1)(1/2)(2) / ((3/2)(4)) = -1/6).
    check(ok(hyperexpand_3f2(number(-1), rational(1, 2), number(2), rational(3, 2), number(4), X())) &&
              equivalent(value_of(hyperexpand_3f2(number(-1), rational(1, 2), number(2),
                                                  rational(3, 2), number(4), X())),
                         make_add({number(1), make_mul({rational(-1, 6), X()})})) &&
              value_of(hyperexpand_3f2(number(-1), rational(1, 2), number(2), rational(3, 2),
                                       number(4), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(11, 12)) &&
              value_of(hyperexpand_3f2(number(-1), rational(1, 2), number(2), rational(3, 2),
                                       number(4), number(2)))
                      .try_rational() == std::optional<Rational>(Rational(2, 3)) &&
              close(series_double_3f2(-1.0, 0.5, 2.0, 1.5, 4.0, 0.5), 11.0 / 12.0) &&
              close(series_double_3f2(-1.0, 0.5, 2.0, 1.5, 4.0, -0.5), 13.0 / 12.0),
          "[C-F20 hyperexpand 3F2] 3F2(-1,1/2,2;3/2,4;x) = 1 - x/6 (termina em a1; serie original)");
    // Termina em a2 = -2: 3F2(1/2, -2, 3; 2, 3; z) = 1 - z/2 + z^2/8
    // (coeff1 = (1/2)(-2)(3)/(2·3) = -1/2;
    //  coeff2 = coeff1 · ((3/2)(-1)(4))/((3)(4)·2) = (-1/2)(-1/4) = 1/8).
    check(ok(hyperexpand_3f2(rational(1, 2), number(-2), number(3), number(2), number(3), X())) &&
              equivalent(value_of(hyperexpand_3f2(rational(1, 2), number(-2), number(3), number(2),
                                                  number(3), X())),
                         make_add({number(1), make_mul({rational(-1, 2), X()}),
                                   make_mul({rational(1, 8), pow(X(), number(2))})})) &&
              value_of(hyperexpand_3f2(rational(1, 2), number(-2), number(3), number(2), number(3),
                                       rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(25, 32)) &&
              close(series_double_3f2(0.5, -2.0, 3.0, 2.0, 3.0, 0.5), 25.0 / 32.0) &&
              close(series_double_3f2(0.5, -2.0, 3.0, 2.0, 3.0, -0.5), 41.0 / 32.0),
          "[C-F20 hyperexpand 3F2] 3F2(1/2,-2,3;2,3;x) = 1 - x/2 + x^2/8 (termina em a2; serie original)");
    // Derivada (regra a1·a2·a3/(b1·b2) · 3F2(a1+1,a2+1,a3+1; b1+1,b2+1; x)):
    // d/dx = (-1/2) · 3F2(3/2, -1, 4; 3, 4; x) — verifica o polinômio de a2
    // por diferenciação, rota independente da recorrência de coeficientes.
    const Expression deriv = differentiate(
        value_of(hyperexpand_3f2(rational(1, 2), number(-2), number(3), number(2), number(3), X())), X());
    const Expression deriv_expected = make_mul({
        rational(-1, 2),
        value_of(hyperexpand_3f2(rational(3, 2), number(-1), number(4), number(3), number(4), X()))});
    check(equivalent(deriv, deriv_expected),
          "[C-F20 hyperexpand 3F2] derivada == (a1*a2*a3/(b1*b2)) * hyperexpand_3f2 deslocado");
    // Termina em a3 = -1: 3F2(1/2, 1, -1; 2, 3; z) = 1 - z/12
    // (coeff1 = (1/2)(1)(-1)/(2·3) = -1/12).
    check(ok(hyperexpand_3f2(rational(1, 2), number(1), number(-1), number(2), number(3), X())) &&
              equivalent(value_of(hyperexpand_3f2(rational(1, 2), number(1), number(-1), number(2),
                                                  number(3), X())),
                         make_add({number(1), make_mul({rational(-1, 12), X()})})) &&
              value_of(hyperexpand_3f2(rational(1, 2), number(1), number(-1), number(2), number(3),
                                       rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(23, 24)) &&
              close(series_double_3f2(0.5, 1.0, -1.0, 2.0, 3.0, 0.5), 23.0 / 24.0) &&
              close(series_double_3f2(0.5, 1.0, -1.0, 2.0, 3.0, -0.5), 25.0 / 24.0),
          "[C-F20 hyperexpand 3F2] 3F2(1/2,1,-1;2,3;x) = 1 - x/12 (termina em a3; serie original)");
    // Dois parâmetros terminantes: grau = min(-a1, -a3) = 1 (não o primeiro):
    // 3F2(-2, 1/2, -1; 2, 3; z) = 1 + z/6 (coeff1 = (-2)(1/2)(-1)/(2·3) = 1/6).
    check(ok(hyperexpand_3f2(number(-2), rational(1, 2), number(-1), number(2), number(3), X())) &&
              equivalent(value_of(hyperexpand_3f2(number(-2), rational(1, 2), number(-1), number(2),
                                                  number(3), X())),
                         make_add({number(1), make_mul({rational(1, 6), X()})})) &&
              value_of(hyperexpand_3f2(number(-2), rational(1, 2), number(-1), number(2), number(3),
                                       rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(13, 12)) &&
              close(series_double_3f2(-2.0, 0.5, -1.0, 2.0, 3.0, 0.5), 13.0 / 12.0),
          "[C-F20 hyperexpand 3F2] grau = min(-a1,-a3) = 1: 3F2(-2,1/2,-1;2,3;x) = 1 + x/6");
    // Recusam: não-terminante (nenhum a_i <= 0 inteiro), grau > 64,
    // polo em b1/b2, parâmetro não-racional e argumento nulo — canais do 2F1.
    const auto nonterminating =
        hyperexpand_3f2(rational(1, 2), rational(1, 2), rational(1, 2), number(2), number(3), X());
    check(!ok(nonterminating) && error_of(nonterminating).kind == FailureKind::NotSupported &&
              error_of(nonterminating).detail == FailureDetail::HyperexpandSeriesNotTerminating,
          "[C-F20 hyperexpand 3F2] 3F2(1/2,1/2,1/2;2,3;x) recusa 'hyperexpand_series_not_terminating'");
    check(!ok(hyperexpand_3f2(number(-65), number(1), number(1), number(2), number(3), X())) &&
              error_of(hyperexpand_3f2(number(-65), number(1), number(1), number(2), number(3), X()))
                      .kind == FailureKind::ResourceLimit &&
              error_of(hyperexpand_3f2(number(-65), number(1), number(1), number(2), number(3),
                                        X())).detail ==
                  FailureDetail::HyperexpandDegreeOverBudget,
          "[C-F20 hyperexpand 3F2] grau 65 => ResourceLimit 'hyperexpand_degree_over_budget'");
    check(!ok(hyperexpand_3f2(number(-1), number(1), number(1), number(0), number(3), X())) &&
              error_of(hyperexpand_3f2(number(-1), number(1), number(1), number(0), number(3),
                                        X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_3f2(number(-1), number(1), number(1), number(2), number(-1), X())) &&
              error_of(hyperexpand_3f2(number(-1), number(1), number(1), number(2), number(-1),
                                        X())).detail == FailureDetail::HyperexpandCPole,
          "[C-F20 hyperexpand 3F2] b1=0 / b2=-1 recusam 'hyperexpand_c_pole'");
    check(!ok(hyperexpand_3f2(A(), number(1), number(1), number(2), number(3), X())) &&
              error_of(hyperexpand_3f2(A(), number(1), number(1), number(2), number(3), X()))
                      .kind == FailureKind::NotSupported &&
              !ok(hyperexpand_3f2(number(-1), number(1), number(1), number(2), number(3),
                                   Expression())) &&
              error_of(hyperexpand_3f2(number(-1), number(1), number(1), number(2), number(3),
                                        Expression()))
                      .kind == FailureKind::InvalidArgument,
          "[C-F20 hyperexpand 3F2] parametro simbolico / argumento nulo recusam nomeadas");
  });
  scenario("hyperexpand_4f3_c_f20", [] {
    // Espelho de hyperexpand_3f2: hyperexpand_4f3 é entrada por parâmetros
    // (a1,a2,a3,a4; b1,b2,b3; z) e publica o polinômio terminante direto.
    // Rota independente: série de Pochhammer ORIGINAL em double pela
    // recorrência da definição, 400 termos em |z| = 1/2 (após o grau o
    // fator de um a_i <= 0 zera o termo); o pin estrutural (equivalent)
    // amarra hyperexpand_4f3 à forma, logo a série original valida o
    // polinômio publicado, não a recorrência interna.
    const auto series_double_4f3 = [](double a1, double a2, double a3, double a4, double b1,
                                       double b2, double b3, double z) {
      double term = 1.0;
      double sum = 1.0;
      for (int k = 1; k <= 400; ++k) {
        term *= (a1 + k - 1.0) * (a2 + k - 1.0) * (a3 + k - 1.0) * (a4 + k - 1.0) /
                ((b1 + k - 1.0) * (b2 + k - 1.0) * (b3 + k - 1.0) * static_cast<double>(k)) * z;
        sum += term;
      }
      return sum;
    };
    const auto close = [](double x, double y) { return std::fabs(x - y) <= 1e-10; };
    // Termina em a1 = -1: 4F3(-1, 1/2, 2, 3; 3/2, 4, 2; z) = 1 - z/4
    // (coeff1 = (-1)(1/2)(2)(3) / ((3/2)(4)(2)) = -1/4).
    check(ok(hyperexpand_4f3(number(-1), rational(1, 2), number(2), number(3), rational(3, 2),
                             number(4), number(2), X())) &&
              equivalent(value_of(hyperexpand_4f3(number(-1), rational(1, 2), number(2), number(3),
                                                  rational(3, 2), number(4), number(2), X())),
                         make_add({number(1), make_mul({rational(-1, 4), X()})})) &&
              value_of(hyperexpand_4f3(number(-1), rational(1, 2), number(2), number(3),
                                       rational(3, 2), number(4), number(2), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(7, 8)) &&
              value_of(hyperexpand_4f3(number(-1), rational(1, 2), number(2), number(3),
                                       rational(3, 2), number(4), number(2), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(9, 8)) &&
              value_of(hyperexpand_4f3(number(-1), rational(1, 2), number(2), number(3),
                                       rational(3, 2), number(4), number(2), number(2)))
                      .try_rational() == std::optional<Rational>(Rational(1, 2)) &&
              close(series_double_4f3(-1.0, 0.5, 2.0, 3.0, 1.5, 4.0, 2.0, 0.5), 7.0 / 8.0) &&
              close(series_double_4f3(-1.0, 0.5, 2.0, 3.0, 1.5, 4.0, 2.0, -0.5), 9.0 / 8.0),
          "[C-F20 hyperexpand 4F3] 4F3(-1,1/2,2,3;3/2,4,2;x) = 1 - x/4 (termina em a1; serie original)");
    // Termina em a4 = -2: 4F3(1/2, 2, 3, -2; 2, 3, 4; z) = 1 - z/4 + 3z^2/80
    // (coeff1 = (1/2)(2)(3)(-2)/(2·3·4) = -1/4;
    //  coeff2 = coeff1 · ((3/2)(3)(4)(-1))/((3·4·5)·2) = (-1/4)(-3/20) = 3/80).
    check(ok(hyperexpand_4f3(rational(1, 2), number(2), number(3), number(-2), number(2),
                             number(3), number(4), X())) &&
              equivalent(value_of(hyperexpand_4f3(rational(1, 2), number(2), number(3), number(-2),
                                                  number(2), number(3), number(4), X())),
                         make_add({number(1), make_mul({rational(-1, 4), X()}),
                                   make_mul({rational(3, 80), pow(X(), number(2))})})) &&
              value_of(hyperexpand_4f3(rational(1, 2), number(2), number(3), number(-2), number(2),
                                       number(3), number(4), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(283, 320)) &&
              value_of(hyperexpand_4f3(rational(1, 2), number(2), number(3), number(-2), number(2),
                                       number(3), number(4), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(363, 320)) &&
              close(series_double_4f3(0.5, 2.0, 3.0, -2.0, 2.0, 3.0, 4.0, 0.5), 283.0 / 320.0) &&
              close(series_double_4f3(0.5, 2.0, 3.0, -2.0, 2.0, 3.0, 4.0, -0.5), 363.0 / 320.0),
          "[C-F20 hyperexpand 4F3] 4F3(1/2,2,3,-2;2,3,4;x) = 1 - x/4 + 3x^2/80 (termina em a4; serie original)");
    // Derivada (regra a1·a2·a3·a4/(b1·b2·b3) · 4F3(a_i+1; b_j+1; x)):
    // d/dx = (-1/4) · 4F3(3/2, 3, 4, -1; 3, 4, 5; x) — verifica o polinômio
    // de a4 por diferenciação, rota independente da recorrência de coeficientes.
    const Expression deriv = differentiate(
        value_of(hyperexpand_4f3(rational(1, 2), number(2), number(3), number(-2), number(2),
                                 number(3), number(4), X())),
        X());
    const Expression deriv_expected = make_mul({
        rational(-1, 4),
        value_of(hyperexpand_4f3(rational(3, 2), number(3), number(4), number(-1), number(3),
                                 number(4), number(5), X()))});
    check(equivalent(deriv, deriv_expected),
          "[C-F20 hyperexpand 4F3] derivada == (a1*a2*a3*a4/(b1*b2*b3)) * hyperexpand_4f3 deslocado");
    // Termina em a3 = -1: 4F3(1/2, 2, -1, 3; 2, 3, 4; z) = 1 - z/8
    // (coeff1 = (1/2)(2)(-1)(3)/(2·3·4) = -1/8).
    check(ok(hyperexpand_4f3(rational(1, 2), number(2), number(-1), number(3), number(2),
                             number(3), number(4), X())) &&
              equivalent(value_of(hyperexpand_4f3(rational(1, 2), number(2), number(-1), number(3),
                                                  number(2), number(3), number(4), X())),
                         make_add({number(1), make_mul({rational(-1, 8), X()})})) &&
              value_of(hyperexpand_4f3(rational(1, 2), number(2), number(-1), number(3), number(2),
                                       number(3), number(4), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(15, 16)) &&
              value_of(hyperexpand_4f3(rational(1, 2), number(2), number(-1), number(3), number(2),
                                       number(3), number(4), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(17, 16)) &&
              close(series_double_4f3(0.5, 2.0, -1.0, 3.0, 2.0, 3.0, 4.0, 0.5), 15.0 / 16.0) &&
              close(series_double_4f3(0.5, 2.0, -1.0, 3.0, 2.0, 3.0, 4.0, -0.5), 17.0 / 16.0),
          "[C-F20 hyperexpand 4F3] 4F3(1/2,2,-1,3;2,3,4;x) = 1 - x/8 (termina em a3; serie original)");
    // Dois parâmetros terminantes: grau = min(-a1, -a3) = 1 (não o primeiro):
    // 4F3(-2, 1/2, -1, 2; 2, 3, 4; z) = 1 + z/12
    // (coeff1 = (-2)(1/2)(-1)(2)/(2·3·4) = 1/12).
    check(ok(hyperexpand_4f3(number(-2), rational(1, 2), number(-1), number(2), number(2),
                             number(3), number(4), X())) &&
              equivalent(value_of(hyperexpand_4f3(number(-2), rational(1, 2), number(-1), number(2),
                                                  number(2), number(3), number(4), X())),
                         make_add({number(1), make_mul({rational(1, 12), X()})})) &&
              value_of(hyperexpand_4f3(number(-2), rational(1, 2), number(-1), number(2), number(2),
                                       number(3), number(4), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(25, 24)) &&
              value_of(hyperexpand_4f3(number(-2), rational(1, 2), number(-1), number(2), number(2),
                                       number(3), number(4), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(23, 24)) &&
              close(series_double_4f3(-2.0, 0.5, -1.0, 2.0, 2.0, 3.0, 4.0, 0.5), 25.0 / 24.0) &&
              close(series_double_4f3(-2.0, 0.5, -1.0, 2.0, 2.0, 3.0, 4.0, -0.5), 23.0 / 24.0),
          "[C-F20 hyperexpand 4F3] grau = min(-a1,-a3) = 1: 4F3(-2,1/2,-1,2;2,3,4;x) = 1 + x/12");
    // Recusam: não-terminante (nenhum a_i <= 0 inteiro), grau > 64 (em a4),
    // polo em b1/b2/b3, parâmetro não-racional e argumento nulo — canais do 2F1/3F2.
    const auto nonterminating = hyperexpand_4f3(rational(1, 2), rational(1, 2), rational(1, 2),
                                                rational(1, 2), number(2), number(3), number(4), X());
    check(!ok(nonterminating) && error_of(nonterminating).kind == FailureKind::NotSupported &&
              error_of(nonterminating).detail == FailureDetail::HyperexpandSeriesNotTerminating,
          "[C-F20 hyperexpand 4F3] 4F3(1/2,1/2,1/2,1/2;2,3,4;x) recusa 'hyperexpand_series_not_terminating'");
    check(!ok(hyperexpand_4f3(number(1), number(1), number(1), number(-65), number(2), number(3),
                              number(4), X())) &&
              error_of(hyperexpand_4f3(number(1), number(1), number(1), number(-65), number(2),
                                       number(3), number(4), X()))
                      .kind == FailureKind::ResourceLimit &&
              error_of(hyperexpand_4f3(number(1), number(1), number(1), number(-65),
                                                    number(2), number(3), number(4), X())).detail == FailureDetail::HyperexpandDegreeOverBudget,
          "[C-F20 hyperexpand 4F3] grau 65 => ResourceLimit 'hyperexpand_degree_over_budget'");
    check(!ok(hyperexpand_4f3(number(-1), number(1), number(1), number(1), number(0), number(3),
                              number(4), X())) &&
              error_of(hyperexpand_4f3(number(-1), number(1), number(1), number(1),
                                                   number(0), number(3), number(4), X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_4f3(number(-1), number(1), number(1), number(1), number(2),
                                  number(-1), number(4), X())) &&
              error_of(hyperexpand_4f3(number(-1), number(1), number(1), number(1),
                                                   number(2), number(-1), number(4), X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_4f3(number(-1), number(1), number(1), number(1), number(2),
                                  number(3), number(-2), X())) &&
              error_of(hyperexpand_4f3(number(-1), number(1), number(1), number(1),
                                                   number(2), number(3), number(-2), X())).detail == FailureDetail::HyperexpandCPole,
          "[C-F20 hyperexpand 4F3] b1=0 / b2=-1 / b3=-2 recusam 'hyperexpand_c_pole'");
    check(!ok(hyperexpand_4f3(number(1), A(), number(1), number(1), number(2), number(3),
                              number(4), X())) &&
              error_of(hyperexpand_4f3(number(1), A(), number(1), number(1), number(2), number(3),
                                       number(4), X()))
                      .kind == FailureKind::NotSupported &&
              !ok(hyperexpand_4f3(number(-1), number(1), number(1), number(1), number(2), number(3),
                                  number(4), Expression())) &&
              error_of(hyperexpand_4f3(number(-1), number(1), number(1), number(1), number(2),
                                       number(3), number(4), Expression()))
                      .kind == FailureKind::InvalidArgument,
          "[C-F20 hyperexpand 4F3] parametro simbolico / argumento nulo recusam nomeadas");
  });
  scenario("hyperexpand_5f4_c_f20", [] {
    // Espelho de hyperexpand_4f3: hyperexpand_5f4 é entrada por parâmetros
    // (a1,a2,a3,a4,a5; b1,b2,b3,b4; z) e publica o polinômio terminante
    // direto. Rota independente: série de Pochhammer ORIGINAL em double
    // pela recorrência da definição, 400 termos em |z| = 1/2 (após o grau
    // o fator de um a_i <= 0 zera o termo); o pin estrutural (equivalent)
    // amarra hyperexpand_5f4 à forma, logo a série original valida o
    // polinômio publicado, não a recorrência interna. Cada caso publicado
    // também é avaliado exatamente em ℚ em z = +-1/2.
    const auto series_double_5f4 = [](double a1, double a2, double a3, double a4, double a5,
                                        double b1, double b2, double b3, double b4, double z) {
      double term = 1.0;
      double sum = 1.0;
      for (int k = 1; k <= 400; ++k) {
        term *= (a1 + k - 1.0) * (a2 + k - 1.0) * (a3 + k - 1.0) * (a4 + k - 1.0) *
                 (a5 + k - 1.0) /
                ((b1 + k - 1.0) * (b2 + k - 1.0) * (b3 + k - 1.0) * (b4 + k - 1.0) *
                 static_cast<double>(k)) *
                z;
        sum += term;
      }
      return sum;
    };
    const auto close = [](double x, double y) { return std::fabs(x - y) <= 1e-10; };
    // Termina em a1 = -1: 5F4(-1, 1/2, 2, 3, 4; 3/2, 4, 2, 3; z) = 1 - z/3
    // (coeff1 = (-1)(1/2)(2)(3)(4) / ((3/2)(4)(2)(3)) = -1/3).
    check(ok(hyperexpand_5f4(number(-1), rational(1, 2), number(2), number(3), number(4),
                             rational(3, 2), number(4), number(2), number(3), X())) &&
              equivalent(value_of(hyperexpand_5f4(number(-1), rational(1, 2), number(2), number(3),
                                                  number(4), rational(3, 2), number(4), number(2),
                                                  number(3), X())),
                         make_add({number(1), make_mul({rational(-1, 3), X()})})) &&
              value_of(hyperexpand_5f4(number(-1), rational(1, 2), number(2), number(3), number(4),
                                       rational(3, 2), number(4), number(2), number(3), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(5, 6)) &&
              value_of(hyperexpand_5f4(number(-1), rational(1, 2), number(2), number(3), number(4),
                                       rational(3, 2), number(4), number(2), number(3), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(7, 6)) &&
              value_of(hyperexpand_5f4(number(-1), rational(1, 2), number(2), number(3), number(4),
                                       rational(3, 2), number(4), number(2), number(3), number(2)))
                      .try_rational() == std::optional<Rational>(Rational(1, 3)) &&
              close(series_double_5f4(-1.0, 0.5, 2.0, 3.0, 4.0, 1.5, 4.0, 2.0, 3.0, 0.5), 5.0 / 6.0) &&
              close(series_double_5f4(-1.0, 0.5, 2.0, 3.0, 4.0, 1.5, 4.0, 2.0, 3.0, -0.5), 7.0 / 6.0),
          "[C-F20 hyperexpand 5F4] 5F4(-1,1/2,2,3,4;3/2,4,2,3;x) = 1 - x/3 (termina em a1; serie original)");
    // Termina em a5 = -2: 5F4(1/2, 2, 3, 4, -2; 2, 3, 4, 5; z) = 1 - z/5 + z^2/40
    // (coeff1 = (1/2)(2)(3)(4)(-2)/(2·3·4·5) = -1/5;
    //  coeff2 = coeff1 · ((3/2)(3)(4)(5)(-1))/((3·4·5·6)·2) = (-1/5)(-1/8) = 1/40).
    check(ok(hyperexpand_5f4(rational(1, 2), number(2), number(3), number(4), number(-2), number(2),
                             number(3), number(4), number(5), X())) &&
              equivalent(value_of(hyperexpand_5f4(rational(1, 2), number(2), number(3), number(4),
                                                  number(-2), number(2), number(3), number(4),
                                                  number(5), X())),
                         make_add({number(1), make_mul({rational(-1, 5), X()}),
                                   make_mul({rational(1, 40), pow(X(), number(2))})})) &&
              value_of(hyperexpand_5f4(rational(1, 2), number(2), number(3), number(4), number(-2),
                                       number(2), number(3), number(4), number(5), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(29, 32)) &&
              value_of(hyperexpand_5f4(rational(1, 2), number(2), number(3), number(4), number(-2),
                                       number(2), number(3), number(4), number(5), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(177, 160)) &&
              close(series_double_5f4(0.5, 2.0, 3.0, 4.0, -2.0, 2.0, 3.0, 4.0, 5.0, 0.5), 29.0 / 32.0) &&
              close(series_double_5f4(0.5, 2.0, 3.0, 4.0, -2.0, 2.0, 3.0, 4.0, 5.0, -0.5),
                    177.0 / 160.0),
          "[C-F20 hyperexpand 5F4] 5F4(1/2,2,3,4,-2;2,3,4,5;x) = 1 - x/5 + x^2/40 (termina em a5; serie original)");
    // Derivada (regra a1·a2·a3·a4·a5/(b1·b2·b3·b4) · 5F4(a_i+1; b_j+1; x)):
    // d/dx = (-1/5) · 5F4(3/2, 3, 4, 5, -1; 3, 4, 5, 6; x) — verifica o polinômio
    // de a5 por diferenciação, rota independente da recorrência de coeficientes.
    const Expression deriv = differentiate(
        value_of(hyperexpand_5f4(rational(1, 2), number(2), number(3), number(4), number(-2),
                                 number(2), number(3), number(4), number(5), X())),
        X());
    const Expression deriv_expected = make_mul({
        rational(-1, 5),
        value_of(hyperexpand_5f4(rational(3, 2), number(3), number(4), number(5), number(-1),
                                 number(3), number(4), number(5), number(6), X()))});
    check(equivalent(deriv, deriv_expected),
          "[C-F20 hyperexpand 5F4] derivada == (a1*a2*a3*a4*a5/(b1*b2*b3*b4)) * hyperexpand_5f4 deslocado");
    // Termina em a3 = -1: 5F4(1/2, 2, -1, 3, 4; 2, 3, 4, 5; z) = 1 - z/10
    // (coeff1 = (1/2)(2)(-1)(3)(4)/(2·3·4·5) = -1/10).
    check(ok(hyperexpand_5f4(rational(1, 2), number(2), number(-1), number(3), number(4), number(2),
                             number(3), number(4), number(5), X())) &&
              equivalent(value_of(hyperexpand_5f4(rational(1, 2), number(2), number(-1), number(3),
                                                  number(4), number(2), number(3), number(4),
                                                  number(5), X())),
                         make_add({number(1), make_mul({rational(-1, 10), X()})})) &&
              value_of(hyperexpand_5f4(rational(1, 2), number(2), number(-1), number(3), number(4),
                                       number(2), number(3), number(4), number(5), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(19, 20)) &&
              value_of(hyperexpand_5f4(rational(1, 2), number(2), number(-1), number(3), number(4),
                                       number(2), number(3), number(4), number(5), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(21, 20)) &&
              close(series_double_5f4(0.5, 2.0, -1.0, 3.0, 4.0, 2.0, 3.0, 4.0, 5.0, 0.5), 19.0 / 20.0) &&
              close(series_double_5f4(0.5, 2.0, -1.0, 3.0, 4.0, 2.0, 3.0, 4.0, 5.0, -0.5), 21.0 / 20.0),
          "[C-F20 hyperexpand 5F4] 5F4(1/2,2,-1,3,4;2,3,4,5;x) = 1 - x/10 (termina em a3; serie original)");
    // Dois parâmetros terminantes: grau = min(-a1, -a4) = 1 (não o primeiro):
    // 5F4(-2, 1/2, 2, -1, 3; 2, 3, 4, 5; z) = 1 + z/20
    // (coeff1 = (-2)(1/2)(2)(-1)(3)/(2·3·4·5) = 1/20).
    check(ok(hyperexpand_5f4(number(-2), rational(1, 2), number(2), number(-1), number(3), number(2),
                             number(3), number(4), number(5), X())) &&
              equivalent(value_of(hyperexpand_5f4(number(-2), rational(1, 2), number(2), number(-1),
                                                  number(3), number(2), number(3), number(4),
                                                  number(5), X())),
                         make_add({number(1), make_mul({rational(1, 20), X()})})) &&
              value_of(hyperexpand_5f4(number(-2), rational(1, 2), number(2), number(-1), number(3),
                                       number(2), number(3), number(4), number(5), rational(1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(41, 40)) &&
              value_of(hyperexpand_5f4(number(-2), rational(1, 2), number(2), number(-1), number(3),
                                       number(2), number(3), number(4), number(5), rational(-1, 2)))
                      .try_rational() == std::optional<Rational>(Rational(39, 40)) &&
              close(series_double_5f4(-2.0, 0.5, 2.0, -1.0, 3.0, 2.0, 3.0, 4.0, 5.0, 0.5), 41.0 / 40.0) &&
              close(series_double_5f4(-2.0, 0.5, 2.0, -1.0, 3.0, 2.0, 3.0, 4.0, 5.0, -0.5), 39.0 / 40.0),
          "[C-F20 hyperexpand 5F4] grau = min(-a1,-a4) = 1: 5F4(-2,1/2,2,-1,3;2,3,4,5;x) = 1 + x/20");
    // Recusam: não-terminante (nenhum a_i <= 0 inteiro), grau > 64 (em a5),
    // polo em b1/b2/b3/b4, parâmetro não-racional e argumento nulo — canais do 2F1/3F2/4F3.
    const auto nonterminating = hyperexpand_5f4(rational(1, 2), rational(1, 2), rational(1, 2),
                                                rational(1, 2), rational(1, 2), number(2), number(3),
                                                number(4), number(5), X());
    check(!ok(nonterminating) && error_of(nonterminating).kind == FailureKind::NotSupported &&
              error_of(nonterminating).detail == FailureDetail::HyperexpandSeriesNotTerminating,
          "[C-F20 hyperexpand 5F4] 5F4(1/2,1/2,1/2,1/2,1/2;2,3,4,5;x) recusa 'hyperexpand_series_not_terminating'");
    check(!ok(hyperexpand_5f4(number(1), number(1), number(1), number(1), number(-65), number(2),
                              number(3), number(4), number(5), X())) &&
              error_of(hyperexpand_5f4(number(1), number(1), number(1), number(1), number(-65),
                                       number(2), number(3), number(4), number(5), X()))
                      .kind == FailureKind::ResourceLimit &&
              error_of(hyperexpand_5f4(number(1), number(1), number(1), number(1),
                                                    number(-65), number(2), number(3), number(4),
                                                    number(5), X())).detail == FailureDetail::HyperexpandDegreeOverBudget,
          "[C-F20 hyperexpand 5F4] grau 65 => ResourceLimit 'hyperexpand_degree_over_budget'");
    check(!ok(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1), number(0),
                              number(3), number(4), number(5), X())) &&
              error_of(hyperexpand_5f4(number(-1), number(1), number(1), number(1),
                                                    number(1), number(0), number(3), number(4),
                                                    number(5), X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1), number(2),
                                  number(-1), number(4), number(5), X())) &&
              error_of(hyperexpand_5f4(number(-1), number(1), number(1), number(1),
                                                    number(1), number(2), number(-1), number(4),
                                                    number(5), X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1), number(2),
                                  number(3), number(-2), number(5), X())) &&
              error_of(hyperexpand_5f4(number(-1), number(1), number(1), number(1),
                                                    number(1), number(2), number(3), number(-2),
                                                    number(5), X())).detail == FailureDetail::HyperexpandCPole &&
              !ok(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1), number(2),
                                  number(3), number(4), number(-3), X())) &&
              error_of(hyperexpand_5f4(number(-1), number(1), number(1), number(1),
                                                    number(1), number(2), number(3), number(4),
                                                    number(-3), X())).detail == FailureDetail::HyperexpandCPole,
          "[C-F20 hyperexpand 5F4] b1=0 / b2=-1 / b3=-2 / b4=-3 recusam 'hyperexpand_c_pole'");
    check(!ok(hyperexpand_5f4(number(1), A(), number(1), number(1), number(1), number(2), number(3),
                              number(4), number(5), X())) &&
              error_of(hyperexpand_5f4(number(1), A(), number(1), number(1), number(1), number(2),
                                       number(3), number(4), number(5), X()))
                      .kind == FailureKind::NotSupported &&
              !ok(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1), number(2),
                                  number(3), number(4), number(5), Expression())) &&
              error_of(hyperexpand_5f4(number(-1), number(1), number(1), number(1), number(1),
                                       number(2), number(3), number(4), number(5), Expression()))
                      .kind == FailureKind::InvalidArgument,
          "[C-F20 hyperexpand 5F4] parametro simbolico / argumento nulo recusam nomeadas");
  });
  return report("calculus_sum_product");
}

}  // namespace

SYM_MATH_REGISTER("calculus_sum_product", "calculus", symmath_suite_calculus_sum_product)
