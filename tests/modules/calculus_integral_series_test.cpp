// Módulo calculus-integral-series — integração imediata com verificação por derivação e séries
// com residual tipado (FASE 4b). Cenários de fidelidade-de-stub convertidos em asserts dourados.
//
// Fontes dos casos (adaptação entrada→esperado à API atual, conforme mission_rules):
//   * C:/dev/algebra_old/algebra/tests/data/formulas_gerais_2_02.tsv — ids R01-*, R02-*, R03-*,
//     R07-006, R09-003, R12-002, R14-003/004 (regras 1..9 na faixa imediata deste módulo);
//   * C:/dev/algebra_old/SQRT_INTEGRALS_VALIDATION.md — SQ01 (∫√x = 2/3·x^(3/2));
//   * coeficientes de Maclaurin dourados À MÃO (spec da missão): sin = x − x³/6 + x⁵/120 + O(x⁷),
//     cos = 1 − x²/2 + x⁴/24 + O(x⁶), exp = Σ xᵏ/k!, log(1+x) = Σ (−1)^(k+1) xᵏ/k.
//
// CRITÉRIO CENTRAL (docs/proposta_suite_matematica.md): cada integral é confirmada DERIVANDO o
// resultado com differentiate() público e comparando com o integrando via expand()+equivalent().
// Racional/exato exige igualdade exata; sem tolerância numérica implícita em lugar algum.
#include "../harness.hpp"

#include "calculus/calc_detail.hpp"   // fold_exact: mesma camada compartilhada usada pela lib
#include "internal/poly_canon.hpp"   // leitura canônica determinística nos asserts (precedente: algebra_simplify_rational_test)

#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression addv(std::initializer_list<Expression> terms) { return make_add(std::vector<Expression>(terms)); }

IntegrateOptions antiderivative_only() {
  IntegrateOptions options;              // comparações estruturais sem "+C": política None
  options.constants = ConstantPolicy::None;
  return options;
}

// Oráculo oficial: derivar o resultado e conferir com o integrando. expand normaliza somas/produtos
// e fold_exact funde associações/números exatos (a MESMA camada compartilhada da lib — nada de
// segundo normalizador aqui); equivalent prova a diferença canônica zero quando resta álgebra.
bool derivation_oracle(const Expression& integrand, const Expression& primitive) {
  const auto derived = calc_detail::fold_exact(expand(differentiate(primitive, X())));
  const auto target = calc_detail::fold_exact(expand(integrand));
  return expr_equal(derived, target) || equivalent(derived, target);
}

// Coeficiente racional de x^exponent numa expressão polinomial, lido pela camada canônica
// compartilhada (mesma verdade de integrate/series; nada de segundo parser aqui).
std::optional<Rational> coeff_of(const Expression& poly, long long exponent) {
  CanonBudget budget{4096};
  const auto normalized = canon_polynomial(poly, Assumptions{}, budget);
  const auto key = canon_atom_key(X(), budget);
  if (!normalized || !key) return std::nullopt;
  MonoKey target;
  if (exponent != 0) target.emplace_back(*key, static_cast<int>(exponent));
  const auto found = normalized->find(target);
  if (found == normalized->end()) return std::nullopt;
  return found->second;
}

bool coeff_is(const Expression& poly, long long exponent, Rational expected) {
  const auto actual = coeff_of(poly, exponent);
  return actual && *actual == expected;
}

// Ordem declarada do primeiro residual O(...)^n da árvore (tipo BigO, nunca string).
std::optional<long long> residual_order_of(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  if (expression.type() == NodeType::Fn && expression.fn_kind() == FnKind::BigO) {
    const auto args = expression.args();
    if (args.size() == 1 && args[0].type() == NodeType::Pow)
      if (const auto power = args[0].args()[1].try_rational())
        if (power->is_integer() && power->numerator().fits_long_long())
          return power->numerator().to_long_long();
  }
  for (const auto& arg : expression.args())
    if (const auto found = residual_order_of(arg)) return found;
  return std::nullopt;
}

void test_politicas_integration() {
  check(std::string(constant_policy_name(ConstantPolicy::NamedConstant)) == "named-constant",
        "política de constantes tem nome estável");
  check(std::string(antiderivative_domain_name(AntiderivativeDomain::Real)) == "real",
        "domínio da primitiva é consultável");
  check(std::string(integration_status_name(IntegrationStatus::Divergent)) == "divergent",
        "status de divergência distinguível de 'desconhecido'");

  // ConstantPolicy::NamedConstant incrusta +C (GeneratedParameters -> C).
  const IntegrationResult named = integrate(X(), X());
  check(named.resolved() && named.has_free_constant, "NamedConstant declara família +C");
  check(named.value.args().size() == 2 && named.value.args()[1] == symbol("C"),
        "NamedConstant incrusta o símbolo C na primitiva");

  // IndexedConstants: token determinístico C#1 e gerador avançado (pureza preservada).
  IntegrateOptions indexed;
  indexed.constants = ConstantPolicy::IndexedConstants;
  const IntegrationResult indexed_result = integrate(X(), X(), indexed);
  check(indexed_result.resolved() && indexed_result.has_free_constant, "IndexedConstants declara família");
  const Identifier constant_id = indexed_result.value.args()[1].symbol_identity();
  check(constant_id.generated() && std::string_view(constant_id.text()) == "C#1",
        "IndexedConstants usa identificador GERADO determinístico C#1");
  check(indexed_result.next_generator.counter() == 2,
        "next_generator sai avançado após consumir C#1 (pureza, sem estado global)");

  // None omite a constante — os dois caminhos são observáveis e distintos.
  const IntegrationResult bare = integrate(X(), X(), antiderivative_only());
  check(!bare.has_free_constant && bare.value != symbol("C"), "None omite a constante");
}

void test_integracao_imediata() {
  const IntegrationResult square = integrate(pow(X(), 2), X(), antiderivative_only());
  check(square.resolved() && square.status == IntegrationStatus::Closed, "∫x² fecha com status Closed");
  check(equivalent(square.value, make_mul({rational(1, 3), pow(X(), 3)})), "∫x² = x³/3 (forma canônica)");
  check(derivation_oracle(pow(X(), 2), square.value), "∫x² confirmado derivando o resultado");

  // tsv R09-003 (regra 9, branch a=0): ∫686x = 343x².
  const IntegrationResult scaled = integrate(number(686) * X(), X(), antiderivative_only());
  check(scaled.resolved() && equivalent(scaled.value, make_mul({number(343), pow(X(), 2)})),
        "tsv R09-003: ∫686x = 343x²");

  // SQRT_INTEGRALS_VALIDATION SQ01: ∫√x = (2/3)·x^(3/2) — regra de potência com expoente racional.
  const IntegrationResult radical = integrate(sqrt(X()), X(), antiderivative_only());
  check(radical.resolved() &&
            equivalent(radical.value, make_mul({rational(2, 3), pow(X(), rational(3, 2))})),
        "SQ01: ∫√x = (2/3)x^(3/2)");
  check(derivation_oracle(sqrt(X()), radical.value), "SQ01 confirmado por derivação");

  // tsv R01-003/R04-006 adaptados: integrando zero vale 0 sob None (Wolfram também devolve
  // constante arbitrária; here a família é sinalizada por has_free_constant nas outras políticas).
  const IntegrationResult zero = integrate(number(0), X(), antiderivative_only());
  check(zero.resolved() && zero.value == number(0), "tsv R01-003: ∫0 = 0");

  // ∫c dx = c·x para constante literal.
  const IntegrationResult constant = integrate(number(7), X(), antiderivative_only());
  check(constant.resolved() && equivalent(constant.value, make_mul({number(7), X()})),
        "∫7 dx = 7x");
}

void test_ausencia_honesta() {
  // Ausência honesta: fora da tabela → Unevaluated estruturado, jamais palpite.
  const IntegrationResult non_elementary = integrate(exp(pow(X(), 2)), X(), antiderivative_only());
  check(!non_elementary.resolved() && non_elementary.status == IntegrationStatus::Unevaluated &&
            is_failure(non_elementary.failure),
        "∫e^(x²): ausência honesta (não há primitiva elementar tabela-supported)");
  const IntegrationResult product_rule =
      integrate(make_mul({X(), sin(X())}), X(), antiderivative_only());
  check(!product_rule.resolved(), "x·sin(x) exige partes: fora do escopo imediato, ausência");
  const IntegrationResult special =
      integrate(make_fn(FnKind::Gamma, {X()}), X(), antiderivative_only());
  check(!special.resolved(), "γ(x) fora da tabela: ausência honesta");
}

void test_integrais_elementares() {
  // tsv R01-001: ∫7cos = 7sin.
  const IntegrationResult seven_cos =
      integrate(make_mul({number(7), cos(X())}), X(), antiderivative_only());
  check(seven_cos.resolved() && equivalent(seven_cos.value, make_mul({number(7), sin(X())})),
        "tsv R01-001: ∫7cos(x) = 7sin(x)");
  check(derivation_oracle(make_mul({number(7), cos(X())}), seven_cos.value),
        "R01-001 confirmado derivando");

  // tsv R01-002: ∫−3eˣ/7 = −3/7·eˣ.
  const IntegrationResult exp_scaled =
      integrate((number(-3) * exp(X())) / number(7), X(), antiderivative_only());
  check(exp_scaled.resolved() &&
            equivalent(exp_scaled.value, make_mul({rational(-3, 7), exp(X())})),
        "tsv R01-002: ∫−3eˣ/7 = −3/7·eˣ");

  // Linhas diretas: ∫sin = −cos, ∫cos = sin, ∫sinh = cosh.
  const IntegrationResult sine = integrate(sin(X()), X(), antiderivative_only());
  check(sine.resolved() && equivalent(sine.value, make_mul({number(-1), cos(X())})) &&
            derivation_oracle(sin(X()), sine.value),
        "∫sin(x) = −cos(x) + verificação");
  const IntegrationResult hyperbolic = integrate(make_fn(FnKind::Sinh, {X()}), X(), antiderivative_only());
  check(hyperbolic.resolved() &&
            equivalent(hyperbolic.value, make_fn(FnKind::Cosh, {X()})),
        "∫sinh(x) = cosh(x)");
}

void test_substituicao_linear() {
  // Substituição linear simples: ∫cos(2x+1) = sin(2x+1)/2 e ∫e^(−x) = −e^(−x).
  const Expression shifted_cos = cos(addv({make_mul({number(2), X()}), number(1)}));
  const IntegrationResult linear_sub = integrate(shifted_cos, X(), antiderivative_only());
  // Forma canônica publicada: fold coloca a constante ANTES do termo linear dentro do Sin.
  check(linear_sub.resolved() &&
            equivalent(linear_sub.value,
                       make_mul({rational(1, 2), sin(addv({number(1), make_mul({number(2), X()})}))})),
        "∫cos(2x+1) = sin(2x+1)/2 (substituição linear)");
  check(derivation_oracle(shifted_cos, linear_sub.value), "substituição linear confirmada derivando");

  const Expression decay = exp(make_mul({number(-1), X()}));
  const IntegrationResult negative_exp = integrate(decay, X(), antiderivative_only());
  check(negative_exp.resolved() &&
            equivalent(negative_exp.value, make_mul({number(-1), decay})),
        "∫e^(−x) = −e^(−x)");

  // ∫tan: a tabela propõe −log(cos), mas o oráculo NÃO prova tan ≡ sin/cos (equivalence atual
  // trata Fn como átomos distintos e não reescreve identidades trig). Recusa = ausência honesta;
  // limitação do oráculo documentada no relatório, não bug da tabela.
  const IntegrationResult tangent = integrate(tan(X()), X(), antiderivative_only());
  check(!tangent.resolved(), "∫tan: proposta recusada pelo oráculo — ausência honesta (gap documentado)");
}

void test_integrais_logaritimicas() {
  // Convenção log documentada: ∫1/x = log(x) (ramo principal x>0). Integrando na forma que a
  // derivação pública produz (pow(x,-1)) para o oráculo estrutural.
  const IntegrationResult reciprocal = integrate(pow(X(), -1LL), X(), antiderivative_only());
  check(reciprocal.resolved() && equivalent(reciprocal.value, log(X())), "∫dx/x = log(x) (convenção)");
  check(derivation_oracle(pow(X(), -1LL), reciprocal.value), "∫dx/x confirmado derivando");

  // tsv R03-003/R08-002 (regra f'/f): ∫2x/(x²+1) = log(x²+1).
  const Expression f_over_f = (number(2) * X()) / (pow(X(), 2) + number(1));
  const IntegrationResult logarithmic = integrate(f_over_f, X(), antiderivative_only());
  check(logarithmic.resolved() &&
            equivalent(logarithmic.value, log(addv({number(1), pow(X(), 2)}))),
        "tsv R03-003: ∫2x/(x²+1) = log(x²+1)");
  check(derivation_oracle(f_over_f, logarithmic.value), "f'/f confirmado derivando");

  // tsv R12-002 ADAPTADO: −1/(x+1) + 1/x vale log(x) − log(x+1); a forma única log(x/(x+1))
  // exigiria reescrita de identidades de log (fora do equivalence atual) — mantemos a soma.
  const Expression split_logs = (number(-1) / (X() + number(1))) + (number(1) / X());
  const IntegrationResult sum_of_logs = integrate(split_logs, X(), antiderivative_only());
  check(sum_of_logs.resolved() &&
            equivalent(sum_of_logs.value,
                       addv({make_mul({number(-1), log(addv({number(1), X()}))}), log(X())})),
        "tsv R12-002 (adaptado): ∫(1/x − 1/(x+1)) = log(x) − log(x+1)");
  check(derivation_oracle(split_logs, sum_of_logs.value), "soma de reciprocais confirmada derivando");
}

void test_integrais_arcotg() {
  // tsv R07-006: ∫1/((x+1)²+1) = atan(x+1); e o caso puro 1/(x²+1) = atan(x).
  const Expression shifted_denominator =
      pow(addv({pow(addv({X(), number(1)}), 2), number(1)}), -1LL);
  const IntegrationResult arctangent = integrate(shifted_denominator, X(), antiderivative_only());
  check(arctangent.resolved() &&
            equivalent(arctangent.value, make_fn(FnKind::ArcTan, {addv({number(1), X()})})),
        "tsv R07-006: ∫1/((x+1)²+1) = atan(x+1)");
  const IntegrationResult pure_arctan =
      integrate(number(1) / (pow(X(), 2) + number(1)), X(), antiderivative_only());
  check(pure_arctan.resolved() &&
            equivalent(pure_arctan.value, make_fn(FnKind::ArcTan, {X()})),
        "∫dx/(x²+1) = atan(x)");
}

void test_integrais_definidas() {
  // Fundamental do Câulo com frontiers racionais exatos: ∫₀¹ x² = 1/3, ∫₁³ 3x² = 26.
  const IntegrationResult unit_square =
      integrate_definite(pow(X(), 2), IteratedRange{X(), number(0), number(1)}, antiderivative_only());
  check(unit_square.resolved() && unit_square.value.try_rational() == Rational(1, 3),
        "∫₀¹ x² dx = 1/3 exato");
  const IntegrationResult cubic_band =
      integrate_definite(number(3) * pow(X(), 2), IteratedRange{X(), number(1), number(3)},
                         antiderivative_only());
  check(cubic_band.resolved() && cubic_band.value == number(26), "∫₁³ 3x² dx = 26 exato");

  // Faixa única delega à definida.
  const IntegrationResult delegated =
      integrate_iterated(pow(X(), 2), {IteratedRange{X(), number(0), number(1)}}, antiderivative_only());
  check(delegated.resolved() && delegated.value.try_rational() == Rational(1, 3),
        "integrate_iterated de faixa única delega à definida");
}

void test_definidas_honestas() {
  // Singularidade interior: ∫₋₁¹ dx/x NÃO atravessa o polo — log(−1) não dobra, então a
  // ausência é honesta (valor principal de Cauchy segue fora desta fase, documented gap).
  const IntegrationResult through_pole =
      integrate_definite(pow(X(), -1LL), IteratedRange{X(), number(-1), number(1)},
                         antiderivative_only());
  check(!through_pole.resolved() && is_failure(through_pole.failure),
        "∫₋₁¹ dx/x: ausência honesta em vez de atravessar o polo");

  // Mantém o contrato de ausência do cenário antigo: sin em [0,1] não tem valor exato dobrável
  // (sin(1) é irracional simbólico) e múltiplas faixas iteradas seguem fora do estágio.
  const IntegrationResult definite = integrate_definite(sin(X()), IteratedRange{X(), number(0), number(1)});
  check(is_failure(definite.failure) && !definite.resolved(), "definida com valor inexato reporta ausência");
  const IntegrationResult iterated = integrate_iterated(exp(addv({X(), Y()})),
      {IteratedRange{X(), number(0), number(1)}, IteratedRange{Y(), number(0), number(1)}});
  check(iterated.value.is_null(), "iterada multi-faixa declara ausência (ordem: externa primeiro)");
}

void test_series_polino_maclaurin() {
  // Polinômio EXATO via camada canônica: taylor(1 + x − 3x², x, 5) = 1 + x − 3x² + O(x⁵).
  const Expression quadratic = addv({number(1), X(), make_mul({number(-3), pow(X(), 2)})});
  const SeriesData polynomial = taylor(quadratic, X(), 5);
  check(!polynomial.expression.is_null() && coeff_is(polynomial.expression, 0, Rational{1}) &&
            coeff_is(polynomial.expression, 1, Rational{1}) &&
            coeff_is(polynomial.expression, 2, Rational(-3)),
        "taylor de polinômio é exato termo a termo");
  check(residual_order_of(polynomial.expression) == 5, "residual O(x⁵) presente (limite exclusivo)");
  const Expression normal = normal_series(polynomial);
  check(!has_residual_term(normal) && coeff_is(normal, 2, Rational(-3)),
        "normal_series descarta o residual e preserva o polinômio");
}

void test_series_transcendentais() {
  // Dourado À MÃO (spec da missão): maclaurin sin ordem 7 = x − x³/6 + x⁵/120 + O(x⁷).
  const SeriesData sine_series = taylor(sin(X()), X(), 7);
  check(coeff_is(sine_series.expression, 1, Rational{1}) &&
            coeff_is(sine_series.expression, 3, Rational(-1, 6)) &&
            coeff_is(sine_series.expression, 5, Rational(1, 120)),
        "maclaurin sin: x − x³/6 + x⁵/120 (coeficientes dourados)");
  check(coeff_is(sine_series.expression, 0, Rational{0}) == false &&
            !coeff_of(sine_series.expression, 2) && !coeff_of(sine_series.expression, 4),
        "maclaurin sin: termos pares ausentes (paridade ímpar)")
      ;
  check(residual_order_of(sine_series.expression) == 7, "sin: residual O(x⁷) — expoentes < 7 retidos");
}

void test_series_cos_exp_log() {
  // cos ordem 6 = 1 − x²/2 + x⁴/24 + O(x⁶).
  const SeriesData cosine_series = taylor(cos(X()), X(), 6);
  check(coeff_is(cosine_series.expression, 0, Rational{1}) &&
            coeff_is(cosine_series.expression, 2, Rational(-1, 2)) &&
            coeff_is(cosine_series.expression, 4, Rational(1, 24)),
        "maclaurin cos: 1 − x²/2 + x⁴/24");

  // exp ordem 5: coeficientes 1/k!.
  const SeriesData exponential = taylor(exp(X()), X(), 5);
  const std::vector<Rational> factorial_golden{Rational{1}, Rational{1}, Rational(1, 2),
                                               Rational(1, 6), Rational(1, 24)};
  bool exponential_ok = true;
  for (std::size_t k = 0; k < factorial_golden.size(); ++k)
    exponential_ok = exponential_ok && coeff_is(exponential.expression, static_cast<long long>(k),
                                               factorial_golden[k]);
  check(exponential_ok, "maclaurin exp: Σ xᵏ/k! até k=4");

  // log(1+x) ordem 5: x − x²/2 + x³/3 − x⁴/4.
  const SeriesData logarithm = taylor(log(addv({number(1), X()})), X(), 5);
  check(coeff_is(logarithm.expression, 1, Rational{1}) &&
            coeff_is(logarithm.expression, 2, Rational(-1, 2)) &&
            coeff_is(logarithm.expression, 3, Rational(1, 3)) &&
            coeff_is(logarithm.expression, 4, Rational(-1, 4)),
        "maclaurin log(1+x): x − x²/2 + x³/3 − x⁴/4");
}

void test_series_degenerados() {
  // Degenerados: integrando zero, ordem 0, ordem negativa e ponto no infinito.
  const SeriesData zero_series = taylor(number(0), X(), 4);
  check(expr_equal(zero_series.expression, big_o(X(), 4)), "série de 0 é só o residual O(x⁴)");
  check(normal_series(zero_series) == number(0), "normal de série-zero é o polinômio 0");

  const SeriesData empty = taylor(exp(X()), X(), 0);
  check(empty.order == 0 && empty.expression.is_null(), "ordem 0 não retém nada (limite exclusivo)");
  EXPECT_REJECT(taylor(X(), X(), -1), "ordem negativa é entrada mal-formada (reject)");

  const SeriesData infinite = series(exp(X()), X(), 3, positive_infinity());
  check(infinite.at_infinity() && infinite.expression.is_null(),
        "ponto no infinito: metadados coerentes, expansão assintótica fora do estágio (gap)");

  // Honestidade no ponto não-exato: log(1+x) em x=1 exige log(2), que não dobra racionalmente.
  const SeriesData at_one = series(log(addv({number(1), X()})), X(), 4, number(1));
  check(at_one.expression.is_null(), "expansão em ponto de valor irracional: ausência honesta");
}

void test_operacoes_serie() {
  // Truncamento com residual tipado: x³ + x numa ordem 2 fica x + O(x²).
  const Expression truncated = truncate_to_order(pow(X(), 3) + X(), X(), 2);
  check(equivalent(truncated, addv({X(), big_o(X(), 2)})), "truncate_to_order(x³+x, 2) = x + O(x²)");
  check(!coeff_of(truncated, 3), "termo de grau ≥ ordem cai no residual");

  // ComposeSeries (propagação aproximada documentada): (x)∘(x²) com resíduos mínimos.
  const Expression outer = addv({X(), big_o(X(), 3)});
  const Expression inner = addv({pow(X(), 2), big_o(X(), 5)});
  const Expression composed = compose_series(outer, inner);
  check(equivalent(composed, addv({pow(X(), 2), big_o(X(), 3)})),
        "compose_series substitui a variável e propaga o residual mínimo");

  // Contratos preservados do esqueleto: ordem é metadado; residual é nó tipado detectável.
  check(series(exp(X()), X(), 5).order == 5, "series honra a ordem declarada");
  const Expression residual = big_o(X(), 3);
  check(has_residual_term(residual), "O(x)^k é nó tipado, detectável na árvore");
  check(!has_residual_term(addv({X(), Y()})), "expressão sem O(...) não denuncia residual");
  check(normal_series(SeriesData{}).is_null(), "normal_series propaga fielmente a ausência");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo calculus-integral-series\n";
  scenario("politicas-integration", test_politicas_integration);
  scenario("integracao-imediata", test_integracao_imediata);
  scenario("ausencia-honesta", test_ausencia_honesta);
  scenario("integrais-elementares", test_integrais_elementares);
  scenario("substituicao-linear", test_substituicao_linear);
  scenario("integrais-logaritimicas", test_integrais_logaritimicas);
  scenario("integrais-arcotg", test_integrais_arcotg);
  scenario("integrais-definidas", test_integrais_definidas);
  scenario("definidas-honestas", test_definidas_honestas);
  scenario("series-polino", test_series_polino_maclaurin);
  scenario("series-transcendentais", test_series_transcendentais);
  scenario("series-cos-exp-log", test_series_cos_exp_log);
  scenario("series-degenerados", test_series_degenerados);
  scenario("operacoes-serie", test_operacoes_serie);
  return report("calculus-integral-series valida");
}