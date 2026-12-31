// calculus_isolated — testes isolados, função a função, do módulo calculus.
//
// Cada cenário exercita UMA função pública com inputs variados (válidos, tipos
// errados, fora de família) e verifica a saída exata (enum + valor por
// equivalent()/try_rational, nunca dump textual salvo onde a forma é o contrato).
// Oraculado contra o comportamento medido (probe) e os contratos dos headers.
//
// Ponto de partida: finite_sum. Os limites passam por uma camada de normalização
// (dobra exata): inteiro concreto após dobra — inclusive complex(3,0), cujo Im é
// provado zero, embora seja real por valor e Complex por NÓ — ou parâmetro inteiro
// simbólico (n, n+1). Só nulo, estendido, fração e raiz Fn recusam InvalidArgument.
// Fora da fatia declarada (grau>3, r simbólico, sin(k)) é NotSupported. Os dois
// canais são distinguidos de propósito.
#include "harness.hpp"
#include "symmath/calculus/series.hpp"

#include "internal/ast_args.hpp"  // ast_arg_at/ast_arg_count: detecção genérica de polo
#include "calculus/calc_detail.hpp"  // calc_detail::fold_exact: oráculo de força bruta

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression K() { return symbol("k"); }
Expression N() { return symbol("n"); }
Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression Sin(const Expression& e) { return make_fn(FnKind::Sin, {e}); }
Expression Exp(const Expression& e) { return make_fn(FnKind::Exp, {e}); }
Expression Floor(const Expression& e) { return make_fn(FnKind::Floor, {e}); }
Expression Abs_(const Expression& e) { return make_fn(FnKind::Abs, {e}); }

bool rational_is(const Expression& e, const Rational& expected) {
  const auto r = e.try_rational();
  return r && *r == expected;
}

// --- Oráculo de força bruta ---------------------------------------------------
// finite_sum não é testada contra fórmulas "lembradas": é testada contra a
// definição — somar o termo substituído em cada k inteiro, sem nenhuma teoria.
// Polo = pow(0, expoente inteiro <= 0) após substituição e fold exato: k<0 dá
// 1/0^|k| e k=0 dá 0^0, indeterminado (DEC-09). Cobre 1/(k(k+1)) em k=0,-1 e
// 0^k em k<=0 sem hardcodar os casos.
bool contains_undefined_zero_pow(const Expression& e) {
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    if (const auto b = calc_detail::fold_exact(ast_arg_at(e, 0)).try_rational();
        b && b->is_zero()) {
      if (const auto ex = ast_arg_at(e, 1).try_rational();
          ex && ex->is_integer() && ex->sign() <= 0)
        return true;
    }
  }
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (contains_undefined_zero_pow(ast_arg_at(e, i))) return true;
  return false;
}
bool has_pole(const Expression& term, const Expression& index, long long lo, long long hi) {
  for (long long k = lo; k <= hi; ++k)
    if (contains_undefined_zero_pow(calc_detail::fold_exact(
            substitute(term, index, number(k)))))
      return true;
  return false;
}
Expression brute_force(const Expression& term, const Expression& index, long long lo,
                       long long hi) {
  Expression acc = number(0);
  for (long long k = lo; k <= hi; ++k)
    acc = calc_detail::fold_exact(
        make_add({acc, calc_detail::fold_exact(substitute(term, index, number(k)))}));
  return acc;
}

void check_fs_refused(const FiniteSumOutcome& o, FailureKind expected_failure, const char* what) {
  check(o.status == FiniteSumStatus::RefusedOutOfFamily, std::string(what) + ": status RefusedOutOfFamily");
  check(o.failure == expected_failure, std::string(what) + ": failure esperado");
  check(o.failed() && o.value.is_null() && !o.certificate.has_value(),
        std::string(what) + ": sem valor nem certificado");
}

void check_fs_closed(const FiniteSumOutcome& o, const char* what) {
  check(o.status == FiniteSumStatus::ClosedExact, std::string(what) + ": status ClosedExact");
  check(o.failure == FailureKind::None && !o.failed() && !o.value.is_null(),
        std::string(what) + ": sem falha e com valor");
}

// Versão com valor esperado: um ClosedExact com fórmula errada NÃO passa.
// Para formas com expoente simbólico (2^k, telescópio) equivalent() não decide
// a identidade — esses call sites usam instanciação concreta em vez desta sobrecarga.
void check_fs_closed(const FiniteSumOutcome& o, const char* what, const Expression& expected) {
  check_fs_closed(o, what);
  check(o.status == FiniteSumStatus::ClosedExact && equivalent(o.value, expected),
        std::string(what) + ": valor fechado confere (equivalent)");
}

int symmath_suite_calculus_isolated() {
  // --- finite_sum: tipos de lower/upper/index ---------------------------------
  // A camada de normalização dobra os limites antes de julgar: inteiro concreto
  // (incl. complex(3,0), Im provado zero) ou parâmetro simbólico (n, n+1, 2n).
  // Só nulo, estendido, fração e raiz Fn recusam InvalidArgument.
  scenario("finite_sum_tipos_de_limites", [] {
    // Válidos: lower inteiro (positivo, zero, negativo) e upper símbolo/literal.
    // Σ_{k=lo}^n k = n(n+1)/2 − Σ_{k=lo}^{-1} k (termos negativos descontados).
    const Expression faulhaber_n = make_mul({N(), make_add({N(), number(1)}), rational(1, 2)});
    check_fs_closed(finite_sum(K(), K(), number(1), N()), "finite_sum k, 1..n", faulhaber_n);
    check_fs_closed(finite_sum(K(), K(), number(0), N()), "finite_sum k, 0..n", faulhaber_n);
    check_fs_closed(finite_sum(K(), K(), number(-2), N()), "finite_sum k, -2..n",
                    make_add({faulhaber_n, number(-3)}));
    check_fs_closed(finite_sum(K(), K(), number(1), number(10)), "finite_sum k, 1..10", number(55));

    // Normalização: formas que dobram para inteiro são aceitas como concretas.
    check_fs_closed(finite_sum(K(), K(), make_add({number(1), number(1)}), N()),
                    "finite_sum lower=1+1 (dobra para 2)", make_add({faulhaber_n, number(-1)}));
    check(rational_is(finite_sum(K(), K(), complex_number(number(3), number(0)), number(10)).value,
                      Rational{52}),
          "finite_sum lower=complex(3,0): aceito como 3 (Σ_{k=3}^{10} k = 52)");
    check(rational_is(finite_sum(K(), K(), number(1), complex_number(number(10), number(0))).value,
                      Rational{55}),
          "finite_sum upper=complex(10,0): aceito como 10");

    // lower simbólico: parâmetro inteiro formal — as fórmulas publicam nele.
    check_fs_closed(finite_sum(K(), K(), N(), N()), "finite_sum k, n..n (lower simbólico)", N());
    // upper polinomial: também parâmetro simbólico (antes: só símbolo puro).
    check_fs_closed(finite_sum(K(), K(), number(1), make_add({N(), number(1)})),
                    "finite_sum k, 1..n+1 (upper polinomial)",
                    make_mul({make_add({N(), number(1)}), make_add({N(), number(2)}), rational(1, 2)}));
    check(rational_is(simplify(substitute(
                               finite_sum(K(), K(), number(1), make_add({N(), number(1)})).value,
                               N(), number(3))),
                      Rational{10}),
          "Σ_{k=1}^{n+1} k em n=3 == 10 (upper polinomial normalizado)");

    // Inválidos: fração, complexo com Im não-zero, raiz Fn, nulo.
    check_fs_refused(finite_sum(K(), K(), rational(3, 2), N()), FailureKind::InvalidArgument,
                     "finite_sum lower=3/2 (fração)");
    check_fs_refused(finite_sum(K(), K(), complex_number(number(3), number(1)), N()),
                     FailureKind::InvalidArgument, "finite_sum lower=complex(3,1)");
    check_fs_refused(finite_sum(K(), K(), Sin(number(1)), N()), FailureKind::InvalidArgument,
                     "finite_sum lower=sin(1) (raiz Fn)");
    check_fs_refused(finite_sum(K(), K(), Expression(), N()), FailureKind::InvalidArgument,
                     "finite_sum lower nulo");
    check_fs_refused(finite_sum(K(), K(), number(1), Sin(N())), FailureKind::InvalidArgument,
                     "finite_sum upper=sin(n) (raiz Fn)");
    check_fs_refused(finite_sum(K(), K(), number(1), rational(21, 2)), FailureKind::InvalidArgument,
                     "finite_sum upper=21/2 (fração)");
    check_fs_refused(finite_sum(K(), K(), number(1), Expression()), FailureKind::InvalidArgument,
                     "finite_sum upper nulo (guarda de nulo antes de .type())");

    // index deve ser símbolo.
    check_fs_refused(finite_sum(K(), number(1), number(1), N()), FailureKind::InvalidArgument,
                     "finite_sum index=1 (número)");
    check_fs_refused(finite_sum(K(), Expression(), number(1), N()), FailureKind::InvalidArgument,
                     "finite_sum index nulo");

    // Telescópio exige lower concreto ≠ 0: lo=0 (1/0) e lo simbólico (lo=0 não
    // excluível) recusam InvalidArgument.
    const Expression tele = make_pow(make_mul({K(), make_add({K(), number(1)})}), number(-1));
    check_fs_refused(finite_sum(tele, K(), number(0), N()), FailureKind::InvalidArgument,
                     "finite_sum 1/(k(k+1)), 0..n");
    check_fs_refused(finite_sum(tele, K(), N(), N()), FailureKind::InvalidArgument,
                     "finite_sum 1/(k(k+1)), n..n (lower simbólico)");

    // Fora da fatia declarada: NotSupported (canal distinto de InvalidArgument).
    check_fs_refused(finite_sum(make_pow(K(), number(4)), K(), number(1), N()),
                     FailureKind::NotSupported, "finite_sum k^4 (grau>3)");
    check_fs_refused(finite_sum(make_pow(symbol("r"), K()), K(), number(0), N()),
                     FailureKind::NotSupported, "finite_sum r^k (r simbólico)");
    check_fs_refused(finite_sum(Sin(K()), K(), number(1), N()), FailureKind::NotSupported,
                     "finite_sum sin(k)");

    // Faixa vazia concreta (hi < lo): vale 0 — decisão de limite na normalização,
    // mesma convenção de evaluate_sum (a fórmula de Faulhaber daria -4).
    const FiniteSumOutcome empty = finite_sum(K(), K(), number(5), number(3));
    check_fs_closed(empty, "finite_sum k, 5..3 (faixa vazia)", number(0));
    check(rational_is(empty.value, Rational{0}), "finite_sum k, 5..3 == 0 (faixa vazia)");
  });

  // --- finite_sum: valores fechados --------------------------------------------
  scenario("finite_sum_valores", [] {
    check(rational_is(finite_sum(K(), K(), number(1), number(10)).value, Rational{55}),
          "Σ_{k=1}^{10} k = 55");
    check(rational_is(finite_sum(make_pow(K(), number(2)), K(), number(1), number(10)).value,
                      Rational{385}),
          "Σ_{k=1}^{10} k² = 385");
    check(equivalent(finite_sum(make_pow(K(), number(3)), K(), number(1), N()).value,
                     make_pow(make_mul({N(), make_add({N(), number(1)}), rational(1, 2)}), number(2))),
          "Σ_{k=1}^n k³ = (n(n+1)/2)²");
    check(rational_is(finite_sum(make_add({make_mul({number(2), K()}), number(1)}), K(), number(1),
                                 number(10))
                          .value,
                      Rational{120}),
          "Σ_{k=1}^{10} (2k+1) = 120");
    check(equivalent(finite_sum(number(5), K(), number(1), N()).value, make_mul({number(5), N()})),
          "Σ_{k=1}^n 5 = 5n");
    // Geométrica com upper simbólico: verifica por instanciação (equivalent não prova
    // identidades com expoente simbólico — mesma limitação dos testes de sum_product).
    const FiniteSumOutcome geo = finite_sum(make_pow(number(2), K()), K(), number(0), N());
    check_fs_closed(geo, "finite_sum 2^k, 0..n");
    check(rational_is(simplify(substitute(geo.value, N(), number(3))), Rational{15}),
          "Σ_{k=0}^n 2^k em n=3 == 15");
    check(rational_is(simplify(substitute(geo.value, N(), number(0))), Rational{1}),
          "Σ_{k=0}^n 2^k em n=0 == 1");
    check(rational_is(finite_sum(make_mul({number(3), make_pow(number(2), K())}), K(), number(1),
                                 number(10))
                          .value,
                      Rational{6138}),
          "Σ_{k=1}^{10} 3·2^k = 6138");
    check(equivalent(finite_sum(make_pow(number(1), K()), K(), number(1), N()).value, N()),
          "Σ_{k=1}^n 1^k = n (r=1)");
    // Telescópio: valor + certificado verificado g(k) = -1/k.
    const Expression tele = make_pow(make_mul({K(), make_add({K(), number(1)})}), number(-1));
    const FiniteSumOutcome tel = finite_sum(tele, K(), number(1), N());
    check_fs_closed(tel, "finite_sum 1/(k(k+1)), 1..n");
    // Valor por instanciação: Σ_{k=1}^n 1/(k(k+1)) = 1 − 1/(n+1) (n=3 ⇒ 3/4, n=1 ⇒ 1/2).
    check(rational_is(simplify(substitute(tel.value, N(), number(3))), Rational{3, 4}) &&
              rational_is(simplify(substitute(tel.value, N(), number(1))), Rational{1, 2}),
          "Σ_{k=1}^n 1/(k(k+1)) = 1−1/(n+1) (instanciação n=3 ⇒ 3/4, n=1 ⇒ 1/2)");
    check(tel.certificate && tel.certificate->verified, "telescópio: certificado verificado");
    check(tel.certificate && equivalent(tel.certificate->g,
                                        make_mul({number(-1), make_pow(K(), number(-1))})),
          "telescópio: g(k) = -1/k");
  });

  // --- differentiate -----------------------------------------------------------
  scenario("differentiate_isolado", [] {
    check(expr_equal(differentiate(make_pow(X(), number(2)), X()), make_mul({number(2), X()})),
          "D[x², x] = 2x");
    check(expr_equal(differentiate(Sin(X()), X()), make_fn(FnKind::Cos, {X()})),
          "D[sin(x), x] = cos(x)");
    check(equivalent(differentiate(Sin(make_pow(X(), number(2))), X()),
                     make_mul({make_fn(FnKind::Cos, {make_pow(X(), number(2))}),
                               make_mul({number(2), X()})})),
          "D[sin(x²), x] = 2x·cos(x²) (cadeia)");
    check(expr_equal(differentiate(number(5), X()), number(0)), "D[5, x] = 0");
    check(expr_equal(differentiate(Y(), X()), number(0)), "D[y, x] = 0 (variável distinta)");
    check(differentiate(Floor(X()), X()).is_null(),
          "D[floor(x), x] é ausência (Expression nulo), sem trap");

    const auto ord2 = differentiate(make_pow(X(), number(3)), X(), 2LL);
    check(ok(ord2) && equivalent(value_of(ord2), make_mul({number(6), X()})),
          "D[x³, x, 2] = 6x (forma medida: 3·(2x), equivalente)");
    const auto ord0 = differentiate(make_pow(X(), number(3)), X(), 0LL);
    check(ok(ord0) && expr_equal(value_of(ord0), make_pow(X(), number(3))),
          "D[x³, x, 0] = x³ (identidade)");
    const auto ord_neg = differentiate(make_pow(X(), number(3)), X(), -1LL);
    check(!ok(ord_neg) && error_of(ord_neg).kind == FailureKind::InvalidArgument,
          "D[x³, x, -1] é Result de erro InvalidArgument");
    check(!ok(ord_neg) && error_of(ord_neg).detail == FailureDetail::DifferentiateNegativeOrder,
          "D[x³, x, -1]: motivo DifferentiateNegativeOrder");
  });

  // --- limit -------------------------------------------------------------------
  scenario("limit_isolado", [] {
    const auto at = [](const Expression& e, const Expression& target) {
      return limit(e, limit_point(X(), target));
    };
    check(at(make_pow(X(), number(2)), number(1)).status == LimitStatus::Exists &&
              expr_equal(at(make_pow(X(), number(2)), number(1)).value, number(1)),
          "lim_{x→1} x² = 1");
    check(at(make_mul({make_add({make_pow(X(), number(2)), number(-1)}),
                       make_pow(make_add({X(), number(-1)}), number(-1))}),
             number(1))
              .value == number(2),
          "lim_{x→1} (x²-1)/(x-1) = 2 (cancelamento 0/0)");
    check(at(make_mul({Sin(X()), make_pow(X(), number(-1))}), number(0)).value == number(1),
          "lim_{x→0} sin(x)/x = 1");
    check(at(make_mul({X(), make_pow(make_add({X(), number(1)}), number(-1))}), positive_infinity())
              .value == number(1),
          "lim_{x→+∞} x/(x+1) = 1");
    check(at(make_mul({X(), make_pow(make_add({X(), number(1)}), number(-1))}), negative_infinity())
              .value == number(1),
          "lim_{x→-∞} x/(x+1) = 1");
    const LimitResult pole = at(make_pow(X(), number(-1)), number(0));
    check(pole.status == LimitStatus::Exists && is_extended(pole.value) &&
              extended_kind_of(pole.value) == ExtendedKind::ComplexInfinity,
          "lim_{x→0} 1/x existe como infinidade complexa");
    check(at(X(), number(0)).value == number(0), "lim_{x→0} x = 0");
    // Nota: alvo Expression() (nulo) NÃO é usado aqui — aborta por trap neste build
    // (is_extended sobre nulo); os testes existentes usam positive/negative_infinity().
  });

  // --- integrate ---------------------------------------------------------------
  scenario("integrate_isolado", [] {
    const IntegrationResult indef = integrate(make_pow(X(), number(2)), X());
    check(indef.status == IntegrationStatus::Closed && indef.resolved() &&
              equivalent(indef.value, make_add({make_mul({rational(1, 3), make_pow(X(), number(3))}),
                                                symbol("C")})),
          "∫x² dx = x³/3 + C (Closed)");
    // REVIEW(defect)[LIKELY]: ∫sin(x) and ∫1/x -> only status Closed checked, never the primitive; expected confirms_antiderivative or exact -cos(x)+C / log|x|+C.
    check(integrate(Sin(X()), X()).status == IntegrationStatus::Closed,
          "∫sin(x) dx fecha (Closed)");
    check(integrate(make_pow(X(), number(-1)), X()).status == IntegrationStatus::Closed,
          "∫1/x dx fecha (Closed)");
    const IntegrationResult bad = integrate(Floor(X()), X());
    check(bad.status == IntegrationStatus::Unevaluated && bad.failure == FailureKind::NotSupported &&
              !bad.resolved() && bad.value.is_null(),
          "∫floor(x) dx: Unevaluated + NotSupported, sem valor");

    const IntegrationResult def = integrate_definite(X(), IteratedRange{X(), number(0), number(1)});
    check(def.status == IntegrationStatus::Closed && rational_is(def.value, Rational{1, 2}),
          "∫₀¹ x dx = 1/2");
    const IntegrationResult divergent =
        integrate_definite(make_pow(X(), number(-1)), IteratedRange{X(), number(0), number(1)});
    check(divergent.status == IntegrationStatus::Divergent && divergent.value.is_null(),
          "∫₀¹ 1/x dx diverge (polo em 0)");
  });

  // --- series ------------------------------------------------------------------
  scenario("series_isolado", [] {
    const SeriesData exp4 = series(Exp(X()), X(), 4);
    check(exp4.resolved() && exp4.failure == FailureKind::None, "series(exp(x), x, 4) resolve");
    check_dump(exp4.expression,
               "add(1,x,mul(1/2,pow(x,2)),mul(1/6,pow(x,3)),O(pow(x,4)))",
               "series(exp(x), x, 4): forma com residual O(x⁴)");
    check_dump(taylor(Sin(X()), X(), 3).expression, "add(x,O(pow(x,3)))",
               "taylor(sin(x), x, 3) = x + O(x³)");
    const SeriesData bad = series(Floor(X()), X(), 3);
    check(!bad.resolved() && bad.failure == FailureKind::NotSupported && bad.expression.is_null(),
          "series(floor(x), x, 3): ausência NotSupported, sem expressão");
    check_dump(differentiate_series(series(Exp(X()), X(), 3)).expression,
               "add(1,x,O(pow(x,2)))", "differentiate_series(series(exp(x),3))");
    const SeriesData asy = asymptotic_series(make_pow(X(), number(-1)), X(), 2);
    check(asy.at_infinity(), "asymptotic_series(1/x, 2): expansão em +∞");
    check_dump(asy.expression, "add(pow(x,-1),O(pow(x,-2)))",
               "asymptotic_series(1/x, 2) = 1/x + O(1/x²)");
  });

  // --- sum_product: avaliação isolada ------------------------------------------
  scenario("evaluate_sum_product_isolado", [] {
    const SumOutcome s = evaluate_sum(K(), K(), number(1), N());
    check(s.resolved() && equivalent(s.value, make_mul({N(), make_add({N(), number(1)}), rational(1, 2)})),
          "evaluate_sum(k, k, 1, n) = n(n+1)/2");
    const SumOutcome expanded = evaluate_sum(Sin(K()), K(), number(1), number(5));
    check(expanded.resolved() && !expanded.preserved() &&
              equivalent(expanded.value,
                         make_add({Sin(number(1)), Sin(number(2)), Sin(number(3)), Sin(number(4)),
                                   Sin(number(5))})),
          "evaluate_sum(sin(k), k, 1, 5) expande termo a termo");
    const ProductOutcome p = evaluate_product(number(2), K(), number(1), number(4));
    check(p.resolved() && rational_is(p.value, Rational{16}), "evaluate_product(2, k, 1, 4) = 16");
  });

  // --- vector_ops --------------------------------------------------------------
  scenario("vector_ops_isolado", [] {
    const GradientResult g = gradient(make_pow(X(), number(2)), {diff_var(X()), diff_var(Y())});
    check(g.complete() && g.components.size() == 2 &&
              expr_equal(g.components[0], make_mul({number(2), X()})) &&
              expr_equal(g.components[1], number(0)),
          "gradient(x², {x, y}) = (2x, 0)");
    const GradientResult bad = gradient(Floor(X()), {diff_var(X())});
    check(!bad.complete() && bad.failure == FailureKind::NotSupported &&
              bad.blocked_at && *bad.blocked_at == 0,
          "gradient(floor(x), {x}): bloqueado no componente 0");

    const QuadraticFormReport pd =
        classify_quadratic_form(value_of(Matrix::from_rows({{number(2), number(0)}, {number(0), number(3)}})));
    check(!pd.failed() && pd.kind == Definiteness::PositiveDefinite &&
              pd.signature_pos == 2 && pd.signature_neg == 0,
          "classify_quadratic_form(diag(2,3)) = PositiveDefinite (2,0)");
    const QuadraticFormReport nonsym =
        classify_quadratic_form(value_of(Matrix::from_rows({{number(1), number(1)}, {number(0), number(1)}})));
    check(nonsym.failed() && nonsym.kind == Definiteness::Undecided &&
              nonsym.failure == FailureKind::InvalidArgument,
          "classify_quadratic_form(não-simétrica): recusa InvalidArgument, Undecided");
  });

  // --- rational_shape + continuity ----------------------------------------------
  scenario("rational_shape_continuity_isolado", [] {
    const RationalShapeReport rs =
        analyze_rational(make_pow(X(), number(2)), make_add({make_pow(X(), number(2)), number(-1)}), X());
    check(rs.verdict == RationalShapeVerdict::Analyzed && rs.resolved() &&
              rs.failure == FailureKind::None,
          "analyze_rational(x², x²-1, x) = Analyzed");
    const ContinuityReport abs0 = classify_continuity_at(Abs_(X()), X(), number(0));
    check(abs0.kind == ContinuityClass::Continuous && abs0.failure == FailureKind::None,
          "classify_continuity_at(|x|, x, 0) = Continuous");
    const ContinuityReport at1 = classify_continuity_at(X(), X(), number(1));
    check(at1.kind == ContinuityClass::Continuous && at1.value_at_point == number(1),
          "classify_continuity_at(x, x, 1) = Continuous, f(1) = 1");
  });

  // --- finite_sum contra força bruta: todos os limites pequenos ----------------
  // Para cada termo e cada (lo, hi) em [-5, 5]: se há polo, a função DEVE recusar;
  // senão, DEVE fechar e o valor deve ser a soma termo a termo (nunca a fórmula
  // "lembrada"). Pega polos esquecidos (telescópio em -1, 0^k em negativo),
  // hi<lo e r=0 sem fuzzer.
  scenario("finite_sum_forca_bruta", [] {
    const Expression k = K();
    const Expression terms[] = {
        make_pow(make_mul({K(), make_add({K(), number(1)})}), number(-1)),  // 1/(k(k+1))
        make_pow(number(2), K()),                                           // 2^k
        make_pow(number(0), K()),                                           // 0^k
        number(1),                                                          // 1
        make_pow(K(), number(3)),                                           // k^3
        // Formas de superfície que o walk só reconhece após expand/afim:
        make_mul({K(), K()}),                                               // k·k (= k²)
        make_pow(make_add({K(), number(1)}), number(2)),                    // (k+1)²
        make_pow(make_add({K(), number(1)}), number(3)),                    // (k+1)³
        number(0),                                                          // 0
        make_pow(K(), number(0)),                                           // k^0 (0^0 em k=0: polo)
        make_pow(number(2), make_add({K(), number(1)})),                    // 2^(k+1)
        make_pow(number(2), make_mul({number(2), K()})),                    // 2^(2k)
        make_pow(number(2), make_mul({number(-1), K()})),                   // 2^(-k)
        make_mul({number(2), number(3), make_pow(number(2), K())}),         // 6·2^k (3 fatores)
        make_mul({make_pow(K(), number(-1)),
                  make_pow(make_add({K(), number(1)}), number(-1))}),      // 1/k · 1/(k+1)
    };
    for (const Expression& term : terms) {
      for (long long lo = -5; lo <= 5; ++lo) {
        for (long long hi = -5; hi <= 5; ++hi) {
          const FiniteSumOutcome out = finite_sum(term, k, number(lo), number(hi));
          const std::string where =
              "finite_sum(lo=" + std::to_string(lo) + ", hi=" + std::to_string(hi) + ")";
          if (has_pole(term, k, lo, hi)) {
            check(out.status == FiniteSumStatus::RefusedOutOfFamily,
                  where + ": polo no intervalo => recusa");
          } else {
            check(out.status == FiniteSumStatus::ClosedExact,
                  where + ": sem polo => ClosedExact");
            if (out.status == FiniteSumStatus::ClosedExact)
              check(equivalent(out.value, brute_force(term, k, lo, hi)),
                    where + ": valor == força bruta");
          }
        }
      }
    }
  });

  // --- finite_sum simbólico: instanciação contra força bruta --------------------
  // Upper simbólico publica fórmula; a hipótese hi >= lo-1 fica em `conditions`.
  // Instanciar n em vários valores e comparar com a força bruta no hi concreto.
  scenario("finite_sum_simbolico_instanciado", [] {
    const Expression k = K(), n = N();
    const Expression terms[] = {make_pow(K(), number(3)), make_pow(number(2), K()), number(1),
                                make_pow(make_mul({K(), make_add({K(), number(1)})}), number(-1))};
    for (const Expression& term : terms) {
      const FiniteSumOutcome sym = finite_sum(term, k, number(1), n);
      check(sym.status == FiniteSumStatus::ClosedExact && !sym.conditions.empty(),
            "finite_sum(..., 1, n): ClosedExact com hipótese de faixa em conditions");
      const FiniteSumOutcome sym_plus = finite_sum(term, k, number(1), make_add({n, number(1)}));
      check(sym_plus.status == FiniteSumStatus::ClosedExact,
            "finite_sum(..., 1, n+1): ClosedExact (upper polinomial)");
      for (long long nv : {0LL, 1LL, 2LL, 3LL, 5LL, 10LL}) {
        const FiniteSumOutcome at = finite_sum(term, k, number(1), number(nv));
        check(at.status == FiniteSumStatus::ClosedExact &&
                  equivalent(calc_detail::fold_exact(substitute(sym.value, n, number(nv))),
                             at.value),
              "finite_sum simbólico em n=" + std::to_string(nv) + " == forma concreta");
        check(at.status == FiniteSumStatus::ClosedExact &&
                  equivalent(at.value, brute_force(term, k, 1, nv)),
              "finite_sum(1.." + std::to_string(nv) + ") == força bruta");
      }
    }
    // upper/lower igual ao índice: mistura variável ligada com a livre.
    check_fs_refused(finite_sum(K(), K(), number(1), K()), FailureKind::InvalidArgument,
                     "finite_sum upper=index");
    check_fs_refused(finite_sum(K(), K(), K(), N()), FailureKind::InvalidArgument,
                     "finite_sum lower=index");
    // 0^k com lower simbólico: 0^n não dobra e lo<0 não é excluível.
    check_fs_refused(finite_sum(make_pow(number(0), K()), K(), N(), N()),
                     FailureKind::InvalidArgument, "finite_sum 0^k, n..n");
  });

  // --- finite_sum: recusas de forma (controles negativos) -----------------------
  // Termos que parecem da família mas não são: telescópio com denominador errado
  // (2k+1 / k+2), limites simbólicos não polinomiais inteiros, k^0 com lower
  // simbólico (lo=0 não excluível).
  scenario("finite_sum_formas_recusadas", [] {
    const Expression tele_2k1 =
        make_pow(make_mul({K(), make_add({K(), K(), number(1)})}), number(-1));
    check_fs_refused(finite_sum(tele_2k1, K(), number(1), number(10)),
                     FailureKind::NotSupported, "finite_sum 1/(k(2k+1)): não é telescópio");
    const Expression tele_k2 =
        make_pow(make_mul({K(), make_add({K(), number(1), number(1)})}), number(-1));
    check_fs_refused(finite_sum(tele_k2, K(), number(1), number(10)),
                     FailureKind::NotSupported, "finite_sum 1/(k(k+2)): não é telescópio");
    check_fs_refused(finite_sum(K(), K(), number(1), make_pow(number(2), rational(1, 2))),
                     FailureKind::InvalidArgument, "finite_sum upper=sqrt(2)");
    check_fs_refused(finite_sum(K(), K(), number(1), constant("pi")),
                     FailureKind::InvalidArgument, "finite_sum upper=pi");
    check_fs_refused(finite_sum(K(), K(), number(1), approximate(Numeric{2.5})),
                     FailureKind::InvalidArgument, "finite_sum upper=approximate(2.5)");
    check_fs_refused(finite_sum(K(), K(), number(1), make_pow(number(2), N())),
                     FailureKind::InvalidArgument, "finite_sum upper=2^n (não polinomial)");
    check_fs_refused(finite_sum(K(), K(), number(1), make_mul({rational(1, 2), N()})),
                     FailureKind::InvalidArgument, "finite_sum upper=n/2 (coeficiente fracionário)");
    check_fs_closed(finite_sum(K(), K(), number(1), make_pow(N(), number(2))),
                    "finite_sum upper=n^2 (polinômio inteiro: aceito)",
                    make_mul({make_pow(N(), number(2)), make_add({make_pow(N(), number(2)), number(1)}),
                             rational(1, 2)}));
    check_fs_refused(finite_sum(make_pow(K(), number(0)), K(), N(), N()),
                     FailureKind::InvalidArgument, "finite_sum k^0, n..n (lo=0 possível)");
    check_fs_closed(finite_sum(make_pow(K(), number(0)), K(), number(1), number(10)),
                    "finite_sum k^0, 1..10 (lo>=1: termo é 1)", number(10));
  });

  return report("calculus_isolated: funções isoladas validadas");
}

}  // namespace

SYM_MATH_REGISTER("calculus_isolated", "calculus", symmath_suite_calculus_isolated)
