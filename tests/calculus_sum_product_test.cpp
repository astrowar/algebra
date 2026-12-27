// calculus_sum_product — Sum/Product simbólicos, evaluate_sum/product e convergência.
// Oráculo: fórmulas verificadas no Mathematica 12.3 (Faulhaber até k^7, ζ(2m), aritmético-
// geométrica, telescópios G&R 0.133/0.125). Ausência honesta é pinada junto: o que não é
// provado preserva o nó (never palpite, never aproximação).
#include "harness.hpp"

#include <symmath/calculus/finite_sum.hpp>
#include <symmath/calculus/series.hpp>
#include <symmath/calculus/sum_product.hpp>
#include <symmath/core/constants.hpp>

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
    EXPECT_REJECT(make_sum(K(), K(), number(1), Expression()), "make_sum: limite nulo rejeitado");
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
    check(fact_sum.resolved() && format(fact_sum.value).find("gamma(add(2,n))") != std::string::npos &&
              format(fact_sum.value).find("gamma(2)") != std::string::npos,
          "Σ k·k! = Γ(n+2) − Γ(2) (G&R 0.125)");
  });

  scenario("somas_binomiais", [] {
    check(eq_val(evaluate_sum(value_of(binomial(N(), K())), K(), number(0), N()), make_pow(number(2), N())),
          "Σ_{k=0}^n C(n,k) = 2^n");
    check(evaluate_sum(make_mul({make_pow(number(-1), K()), value_of(binomial(N(), K()))}), K(), number(0), N())
              .value.rational_value() == Rational(0),
          "Σ_{k=0}^n (−1)^k C(n,k) = 0");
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
      check(r.resolved() && format(r.value).find("polygamma(0,2") != std::string::npos &&
                format(r.value).find("digamma") == std::string::npos,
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
    check(!d_center.resolved() && d_center.failure == FailureKind::NotSupported,
          "centro ≠ 0: coeficiente e (não-racional) fora da família ⇒ ausência nomeada");
    const SeriesData d_inf = differentiate_series(
        asymptotic_series(make_pow(make_add({number(1), X()}), number(-1)), X(), 4));
    check(!d_inf.resolved() && d_inf.failure == FailureKind::NotSupported,
          "expansão no infinito ⇒ ausência nomeada (gap do infinito)");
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
    const ConvergenceReport exp_series =
        series_convergence(make_mul({pow(X(), K()), make_pow(make_fn(FnKind::Gamma, {K()}), number(-1))}), K(), X());
    check(exp_series.verdict == SeriesConvergenceVerdict::ConvergesAbsolutely &&
              is_extended(exp_series.radius) && extended_kind_of(exp_series.radius) == ExtendedKind::PosInfinity,
          "series_convergence(x^k/Γ(k), k, x): R=+∞ (família e^x)");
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
    check(undecided.verdict == SeriesConvergenceVerdict::NotDecided && undecided.failure == FailureKind::NotSupported,
          "series_convergence(2^k, k, z): NotDecided nomeado (origem ratio_test preservada)");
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
              std::string(binomial_coefficient(-1, 2).reason) == "binomial_negative_argument",
          "L-MOD: binomial_coefficient(-1,2) recusa nomeada binomial_negative_argument");
    check(factorial(0).value == Integer(1) && factorial(11).value == Integer(39916800),
          "L-MOD: factorial(0) == 1 e factorial(11) == 39916800");
    check(factorial(-2).failed() && std::string(factorial(-2).reason) == "factorial_negative",
          "L-MOD: factorial(-2) recusa nomeada factorial_negative");
    check(!multinomial_coefficient(4, {1, 2, 1}).failed() &&
              multinomial_coefficient(4, {1, 2, 1}).value == Integer(12),
          "L-MOD: multinomial(4; 1,2,1) == 12");
    const std::vector<long long> mississippi{1, 4, 4, 2};
    check(multinomial_coefficient(mississippi).value == Integer(34650),
          "L-MOD: multinomial(1,4,4,2) == 34650 (MISSISSIPPI)");
    check(multinomial_coefficient(11, {1, 4, 4, 3}).failed() &&
              std::string(multinomial_coefficient(11, {1, 4, 4, 3}).reason) ==
                  "multinomial_sum_mismatch",
          "L-MOD: multinomial com soma != n recusa multinomial_sum_mismatch");
    // Potência e inverso modulares.
    check(mod_pow(2, 10, 1000).value == Integer(24), "L-MOD: mod_pow(2,10,1000) == 24");
    check(mod_pow(7, 100, 10).value == Integer(1), "L-MOD: mod_pow(7,100,10) == 1");
    check(mod_pow(2, 10, 7).value == Integer(2) && mod_pow(2, 3, 7).value == Integer(1),
          "L-MOD: mod_pow não reduz o expoente mod phi (2^10 mod 7 == 2)");
    check(mod_pow(2, -1, 7).failed() &&
              std::string(mod_pow(2, -1, 7).reason) == "negative_exponent_needs_inverse",
          "L-MOD: mod_pow com expoente negativo recusa nomeada");
    check(mod_pow(2, 3, 0).failed() && std::string(mod_pow(2, 3, 0).reason) ==
                                            "mod_pow_nonpositive_modulus",
          "L-MOD: mod_pow com modulus 0 recusa nomeada");
    check(modular_inverse(3, 7).inverse == Integer(5) &&
              modular_inverse(3, 7).gcd_value == Integer(1),
          "L-MOD: modular_inverse(3,7) == 5");
    check(modular_inverse(17, 3120).inverse == Integer(2753),
          "L-MOD: modular_inverse(17,3120) == 2753 (RSA toy)");
    check(modular_inverse(2, 6).failed() &&
              std::string(modular_inverse(2, 6).reason) == "not_coprime" &&
              modular_inverse(2, 6).gcd_value == Integer(2),
          "L-MOD: modular_inverse(2,6) recusa not_coprime com gcd 2");
    // Totiente e primalidade.
    check(euler_phi(12).value == Integer(4), "L-MOD: euler_phi(12) == 4");
    check(euler_phi(15).value == Integer(8) && euler_phi(100).value == Integer(40) &&
              euler_phi(4).value == Integer(2) && euler_phi(1).value == Integer(1),
          "L-MOD: euler_phi(15)==8, phi(100)==40, phi(4)==2, phi(1)==1");
    check(euler_phi(3233).value == Integer(3120), "L-MOD: euler_phi(3233) == 3120 (RSA toy)");
    check(euler_phi(0).failed() && std::string(euler_phi(0).reason) == "euler_phi_nonpositive",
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
    check(primeQ(-3).failed() && std::string(primeQ(-3).reason) == "primeq_negative",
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
    check(insoluble.failed() && std::string(insoluble.reason) == "crt_insoluble",
          "L-MOD: CRT insolúvel {1 mod 4, 2 mod 6} recusa crt_insoluble");
    const std::vector<long long> zero_residues{1};
    const std::vector<long long> zero_moduli{0};
    check(chinese_remainder(zero_residues, zero_moduli).failed() &&
              std::string(chinese_remainder(zero_residues, zero_moduli).reason) ==
                  "crt_nonpositive_modulus",
          "L-MOD: CRT com modulus 0 recusa nomeada");
    // Cadeia RSA ponta-a-ponta (Ex 9.31).
    check(mod_pow(65, 17, 3233).value == Integer(2790) &&
              mod_pow(2790, 2753, 3233).value == Integer(65),
          "L-MOD: RSA toy 65 -> 2790 -> 65");
  });
  scenario("gosper_guess_recusas_nomeadas_c_f19", [] {
    const GosperOutcome g = gosper(pow(K(), number(2)), K());
    check(!g.resolved() && g.value.is_null() && g.failure == FailureKind::NotSupported &&
              std::string(g.reason) == "gosper_outside_slice",
          "gosper: recusa nomeada gosper_outside_slice, sem valor");
    const GuessOutcome gu = guess(pow(number(2), K()), K());
    check(!gu.resolved() && gu.value.is_null() && gu.failure == FailureKind::NotSupported &&
              std::string(gu.reason) == "guess_outside_slice",
          "guess: recusa nomeada guess_outside_slice, sem valor");
    check(gosper(Expression(), K()).failure == FailureKind::InvalidArgument,
          "gosper com termo nulo => InvalidArgument");
  });
  return report("calculus_sum_product");
}

}  // namespace

SYM_MATH_REGISTER("calculus_sum_product", "calculus", symmath_suite_calculus_sum_product)
