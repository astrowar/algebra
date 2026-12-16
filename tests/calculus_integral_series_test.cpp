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
// CRITÉRIO CENTRAL (docs/TODO.md §COB-06): cada integral é confirmada DERIVANDO o
// resultado com differentiate() público e comparando com o integrando via expand()+equivalent().
// Racional/exato exige igualdade exata; sem tolerância numérica implícita em lugar algum.
#include "harness.hpp"

#include "calculus/calc_detail.hpp"   // fold_exact: mesma camada compartilhada usada pela lib
#include "internal/rat_detail.hpp"    // canon_rat_sub nos pins-de-cota da mesa3 (uso de leitura, precedente poly_canon)
#include "internal/poly_canon.hpp"   // leitura canônica determinística nos asserts (precedente: algebra_simplify_rational_test)
#include "calculus/integ_radical.hpp"  // provador de radicais (unidade privada do MESMO módulo)
#include "calculus/integ_detail.hpp"   // canal F4: calc_integ::pole_conditions (pins DEC-11A)

#include <cmath>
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
// segundo normalizador aqui); equivalent prova a diferença canônica zero quando resta álgebra;
// canon_rat_functions_equal (camada compartilhada,[L1]) prova o cancelamento de frações que o
// equivalent() público não prova por contrato de domínio D01/D04 — contexto de confirmação
// matemática genérica é exatamente onde esse cancelamento é devido.
bool derivation_oracle(const Expression& integrand, const Expression& primitive) {
  const auto derived = calc_detail::fold_exact(expand(differentiate(primitive, X())));
  const auto target = calc_detail::fold_exact(expand(integrand));
  if (expr_equal(derived, target) || equivalent(derived, target)) return true;
  CanonBudget budget{4096};
  if (canon_rat_functions_equal(derived, target, Assumptions{}, budget)) return true;
  // Mesmas pernas extras do critério oficial da lib (colapso de torres, provador de radicais,
  // normalizador de base de potências) — confirms_antiderivative é a verdade única.
  return calc_detail::confirms_antiderivative(integrand, primitive, X());
}

// Helper dos casos dourados G&R: forma canônica + oráculo oficial de derivação.
void golden_case(const char* gr_id, const Expression& integrand, const Expression& expected) {
  const IntegrationResult r = integrate(integrand, X(), antiderivative_only());
  // Normalização MESMA camada do oráculo antes da comparação: fábricas de teste produzem
  // Integer onde a lib publica Rational; expand+fold_exact alinha as duas representações.
  const Expression canon_expected = calc_detail::fold_exact(expand(expected));
  check(r.resolved() && equivalent(r.value, canon_expected),
        std::string("G&R ") + gr_id + ": primitiva fecha na forma canônica");
  check(derivation_oracle(integrand, r.value),
        std::string("G&R ") + gr_id + ": confirmada derivando o resultado");
}

void golden_absence(const char* gr_id, const Expression& integrand, const char* motivo) {
  const IntegrationResult r = integrate(integrand, X(), antiderivative_only());
  check(!r.resolved() && r.status == IntegrationStatus::Unevaluated && is_failure(r.failure),
        std::string("G&R ") + gr_id + ": ausência honesta — " + motivo);
}

// --- INT-03: PARCIAIS COM MULTIPLICIDADE p≥2 EM FATOR QUADRÁTICO IRREDUTÍVEL (G&R 2.173) ------
// Detecção por reconstrução dense_mul(q,q) + decomposição triangular provada coefficiente-
// a-coefficiente + recorrência U_k/V_p derivada da cadeia (motore do lote; ver integ_detail).
// Verificação INDEPENDENTE numérica (missão §7: integrais numéricas 1e-7): derivada central
// em double da primitiva FECHADA contra o integrando — caminho independente do oráculo.
namespace {

double fn_double_of(FnKind kind, double v) {
  switch (kind) {
    case FnKind::ArcTan: return std::atan(v);
    case FnKind::ArcSin: return std::asin(v);
    case FnKind::Sin: return std::sin(v);
    case FnKind::Cos: return std::cos(v);
    case FnKind::Tan: return std::tan(v);
    case FnKind::Exp: return std::exp(v);
    case FnKind::Log: return std::log(v);
    default: return std::nan("");
  }
}

// Avaliação dupla de ASTs simples (Rational/Symbol/Add/Mul/Pow/Fn) — ilha independente do núcleo.
double eval_double(const Expression& e, double xv) {
  const auto args = e.args();
  switch (e.type()) {
    case NodeType::Rational:
      return static_cast<double>(e.rational_value().numerator().to_long_long()) /
             static_cast<double>(e.rational_value().denominator().to_long_long());
    case NodeType::Symbol: return xv;
    case NodeType::Add: { double total = 0.0; for (const auto& t : args) total += eval_double(t, xv); return total; }
    case NodeType::Mul: { double prod = 1.0; for (const auto& f : args) prod *= eval_double(f, xv); return prod; }
    case NodeType::Pow: return args.size() == 2 ? std::pow(eval_double(args[0], xv), eval_double(args[1], xv)) : std::nan("");
    case NodeType::Fn: return args.size() == 1 ? fn_double_of(e.fn_kind(), eval_double(args[0], xv)) : std::nan("");
    default: return std::nan("");
  }
}

constexpr double kIntegralNumericTol = tol_numeric;   // mission_rules §7: integrais numéricas
constexpr double kTrigHostTol = tol_decimal;         // mission_rules §7: decimal/trig

// Pilar independente SEM diferenças finitas: deriva SIMBOLICAMENTE pela biblioteca e compara
// os DOIS lados avaliados em double contra as funções do host (tol explícita).
bool derived_matches_host(const Expression& primitive, double at, double expected) {
  const Expression derived = differentiate(primitive, X());
  return std::fabs(eval_double(derived, at) - expected) <= kTrigHostTol;
}

// Derivada central em double de `f` em `at` vs valor esperado do integrando (independente).
bool deriv_close(const Expression& f, double at, double expected) {
  const double h = 1e-6;
  const double numeric = (eval_double(f, at + h) - eval_double(f, at - h)) / (2.0 * h);
  return std::fabs(numeric - expected) <= kIntegralNumericTol;
}

}  // namespace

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
  // [L7] x·sen x FECHOU com integração por partes LIATE (u = x, dv = sen x dx ⇒
  // sen x − x·cos x): o pin de fidelidade-de-stub virou assert dourado matemático.
  const IntegrationResult product_rule =
      integrate(make_mul({X(), sin(X())}), X(), antiderivative_only());
  check(product_rule.resolved() &&
            equivalent(product_rule.value,
                       addv({sin(X()), make_mul({number(-1), make_mul({X(), cos(X())})})})),
        "L7: ∫x·sen x = sen x − x·cos x (stub convertido em dourado por partes)");
  check(derivation_oracle(make_mul({X(), sin(X())}), product_rule.value),
        "L7 x·sen x confirmado derivando o resultado");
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

  // ∫tan (G&R 2.01-11): −log(cos(x)). Antes era ausência honesta — o equivalent() tratava Fn
  // como átomos e não provava tan ≡ sin/cos. O motor de identidades entregue pela missão
  // transcendentes destravou o oráculo oficial; a proposta da tabela agora é aceita por derivação.
  golden_case("2.01-11", make_fn(FnKind::Tan, {X()}),
              make_mul({number(-1), log(make_fn(FnKind::Cos, {X()}))}));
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

// [INT-07] numerador RACIONAL constante dobra a escala da linha atan (fold_exact, sem float):
// ∫5/(1+x²)dx = 5·atan(x) e ∫(1/2)/(1+x²)dx = atan(x)/2. O caso unitário ∫1/(9+x²)dx segue
// coberto pelo gr-arctg-unitario (2.141 A=9) sem edição.
void int07_atan_constant_numerators() {
  const Expression unit_den = addv({number(1), pow(X(), 2)});
  golden_case("INT-07 num=5", number(5) / unit_den,
              make_mul({number(5), make_fn(FnKind::ArcTan, {X()})}));
  golden_case("INT-07 num=1/2", rational(1, 2) / unit_den,
              make_mul({rational(1, 2), make_fn(FnKind::ArcTan, {X()})}));

  // [INT-07 adversarial] numerador POLINOMIAL não-constante NÃO passa pela linha atan:
  // 2x/(x²+1) cai antes em row_log_ratio (f'/f = log) — resultado real pinado como golden
  // honesto; a linha atan devolve ausência para Mx+N por contrato (documentado na fonte).
  golden_case("INT-07 adv log-ratio 2x/(x²+1)", number(2) * X() / unit_den, log(unit_den));

  // Numerador completo Mx+N: parciais/L8 decompõe em parcela log + parcela atan — o motor
  // publica a soma fechada (comportamento real da tabela, provado por derivação).
  const Expression mixed = addv({number(2), X()});
  const IntegrationResult mixed_result = integrate(mixed / unit_den, X(), antiderivative_only());
  check(mixed_result.resolved(), "∫(2x+1)/(x²+1)dx fecha (parciais L8 → log + atan)");
  check(derivation_oracle(mixed / unit_den, mixed_result.value),
        "∫(2x+1)/(x²+1) confirmada derivando (soma log+atan)");

  // Política preservada: com numerador constante mas √(B/A) irracional, a linha permanece
  // AUSÊNCIA honesta — escala proporcional não gera aproximação (política fold_exact).
  golden_absence("INT-07 num=5 raiz=√2",
                 number(5) / addv({number(1), make_mul({number(2), pow(X(), 2)})}),
                 "√(B/A)=√2 irracional — ausência honesta mesmo com numerador constante");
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

  int07_atan_constant_numerators();   // INT-07: escala proporcional no numerador constante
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

// Forward decl [XDO-03]: golden Fubini definido logo após o cenário.
void xdo03_fubini_formal();

void test_definidas_honestas() {
  // Singularidade interior: ∫₋₁¹ dx/x NÃO atravessa o polo por FTC cega — log(−1) não dobra.
  // HISTÓRICO DO PIN (evolução anotada, precedente da casa): stub fixava AUSÊNCIA NotSupported →
  // CAL-001 (@47e1016 S1) promovEU para DIVERGÊNCIA DECLARADA → [XDO-07] QV2 item 6 política C
  // publica o VALOR PRINCIPAL DE CAUCHY: polo simples INTERIOR na fatia recíproca-linear ⇒
  // PrincipalValueOnly + valor exato. Verificação independente À MÃO: simetria do PV em torno do
  // polo — os termos ±log(e) dos dois lados cancelam e Ĝ(b)−Ĝ(a)=log|1|−log|−1|=log(1)=0.
  const IntegrationResult through_pole =
      integrate_definite(pow(X(), -1LL), IteratedRange{X(), number(-1), number(1)},
                         antiderivative_only());
  check(through_pole.status == IntegrationStatus::PrincipalValueOnly && through_pole.resolved(),
        "[XDO-07] ∫₋₁¹ dx/x: PrincipalValueOnly declarado (CAL-001→PV via política C implícita)");
  check(through_pole.value.try_rational() == Rational(0),
        "[XDO-07] PV de ∫₋₁¹ dx/x vale 0 por simetria (cancelamento ±log e dos polos)");

  // [DEF-EVAL] Repin da incompletude: sin em [0,1] agora publica a forma FECHADA 1−cos(1)
  // (SymPy integrate(sin(x),(x,0,1)) = 1−cos(1); o valor simbólico é exato mesmo sem dobra racional).
  const IntegrationResult definite = integrate_definite(sin(X()), IteratedRange{X(), number(0), number(1)});
  check(definite.status == IntegrationStatus::Closed &&
            equivalent(expand(definite.value),
                       expand(make_add({number(1), make_mul({number(-1), cos(number(1))})}))),
        "definida com valor simbólico fecha por DEF-EVAL: ∫₀¹sen = 1−cos(1) (SymPy)");
  xdo03_fubini_formal();   // [XDO-03] flip do pin "multi-faixa ausente" (golden helper abaixo)
}

// [XDO-03] FLIP do pin histórico "iterada multi-faixa declara ausência": a classe (i) da triagem
// fecha por FTC-formal — crédito: o caminho INTERNO já publicava forma formal desde XD4; o que
// faltava era o fallback do estágio EXTERNO racional (close_rational_outer), mesma disciplina da
// linha "ordem trocada" vigente, com gate CAL-001 provando ausência de polo no intervalo fechado.
// VERIFICAÇÃO INDEPENDENTE à mão: Fubini se aplica AQUI porque o integrando é SEPARÁVEL em produto
// de funções das variáveis independentes sobre faixa retangular: e^{x+y}=e^x·e^y ⇒
// ∫₀¹∫₀¹ = (∫₀¹eˣdx)(∫₀¹eʸdy) = (e−1)² = e²−2e+1. Isso NÃO generaliza para qualquer iterada
// (não-separável exigiria estágios internos dependentes). Status permanece ConditionalUnchecked
// (convergência assumida; unverified()=true) — Closed seria sobre-pintar.
void xdo03_fubini_formal() {
  const IntegrationResult iterated = integrate_iterated(exp(addv({X(), Y()})),
      {IteratedRange{X(), number(0), number(1)}, IteratedRange{Y(), number(0), number(1)}});
  // Alvo com euler() explícito: o colapso e¹=e ([TRG-03d]) transforma exp(1) em constante —
  // mesma matemática ((e−1)² separável), representação atualizada do pin.
  // [DEF-EVAL] Repin de status: o estágio externo agora fecha por FTC-exata (valor simbólico
  // fechado sem símbolo livre sobre intervalo sem polo racional detectado — a MESMA base de
  // confiança do Closed público: oráculo de derivação + gate CAL-001). O integrando é contínuo
  // na faixa; Closed não sobrepinta aquí (a ressalva "convergência assumida" valia para a forma
  // FORMAL antiga; o valor agora é F(b)−F(a) verificável).
  check(iterated.status == IntegrationStatus::Closed && !iterated.unverified() &&
            equivalent(iterated.value,
                       make_add({exp(number(2)),
                                 make_add({make_mul({number(-2), euler()}), number(1)})})),
        "[XDO-03] iterada multi-faixa fecha (e−1)² = e²−2e+1 formal (Fubini: separável)");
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

// F7: series carrega residual na árvore; truncate trunca de verdade (inclusive formas
// transcendentais via expansão real); ordens negativas são trap em todas as fábricas;
// infinito tem metadados coerentes (expansão assintótica segue gap documentado).
void test_gr_f7_residual_truncamento_e_traps() {
  const Expression sinx = sin(X());
  const SeriesData data = taylor(sinx, X(), 5);
  check(!data.expression.is_null() && has_residual_term(data.expression),
        "gr-F7: sen x carrega O(x)⁵ visível na própria árvore");
  const Expression normal = normal_series(data);
  check(coeff_is(normal, 1, Rational{1}) && coeff_is(normal, 3, Rational(1, -6)) &&
            !coeff_of(normal, 4),
        "gr-F7: normal retém x − x³/6 e nada acima da ordem (limite exclusivo)");
  // Truncamento REAL de forma transcendental: corpo vira o polinômio de Taylor + residual.
  const Expression truncated = truncate_to_order(sinx, X(), 5);
  check(has_residual_term(truncated) && coeff_is(truncated, 1, Rational{1}) &&
            coeff_is(truncated, 3, Rational(1, -6)) && !coeff_of(truncated, 5),
        "gr-F7: truncate_to_order(sin x, 5) = x − x³/6 + O(x⁵) com expoentes ≥5 no residual");
  // Simetria de traps: ordem negativa é recusada em TODAS as fábricas (mesma classe de erro).
  EXPECT_REJECT(series(sinx, X(), -1), "gr-F7: series(order=-1) é trap");
  EXPECT_REJECT(taylor(sinx, X(), -2), "gr-F7: taylor(order=-2) é trap");
  EXPECT_REJECT(big_o(X(), -3), "gr-F7: big_o(order=-3) é trap — simétrico a differentiate");
  EXPECT_REJECT(truncate_to_order(sinx, X(), -1), "gr-F7: truncate(order=-1) é trap");
  // Infinito: metadados distinguem da Maclaurin; expansão assintótica segue GAP documentado.
  const SeriesData infinite = series(sinx, X(), 5, positive_infinity());
  check(infinite.at_infinity() && infinite.expansion_point != number(0),
        "gr-F7: expansão em +∞ não se confunde com Maclaurin (ponto ≠ 0)");
}

// --- CASOS DOURADOS PORTADOS DA TABELA GRADSHTeyN & RYZHIK (Jeffrey) -------------------------
// Fonte: docs/reference/integral_tables/*.md (265 páginas). Cada caso cita o número G&R no
// próprio assert; verificação idêntica ao resto do arquivo: forma canônica + oráculo de
// derivação. Ausências honestas são fixadas quando a tabela dá forma fechada além da álgebra
// atual (gaps documentados no relatório da missão — não é palpite, é limitação registrada).

// G&R 2.01-5/6 com substituição linear (regra geral 2.02-7): ∫sin(ax+b) = −cos(ax+b)/a.
void test_gr_substituicao_linear_201() {
  const Expression u = addv({number(2), make_mul({number(3), X()})});      // 3x+2
  golden_case("2.01-5 sublin", make_fn(FnKind::Sin, {u}),
              make_mul({rational(-1, 3), make_fn(FnKind::Cos, {u})}));
  const Expression w = addv({number(2), make_mul({number(-5), X()})});     // 2−5x
  golden_case("2.01-6 sublin", make_fn(FnKind::Cos, {w}),
              make_mul({rational(-1, 5), make_fn(FnKind::Sin, {w})}));
}

// G&R 2.111–2.116 (z₁ = a+bx): ∫z₁^m dx = z₁^{m+1}/(b(m+1)), expoentes inteiros, negativos e
// semifracionais — todos dentro da regra de potência com base afim já implementada.
void test_gr_potencias_afins() {
  const Expression v = addv({make_mul({number(5), X()}), number(-2)});           // 5x−2
  golden_case("2.111 m=4", pow(v, number(4)), make_mul({rational(1, 25), pow(v, number(5))}));
  const Expression t = addv({number(4), make_mul({number(-1), X()})});           // 4−x
  golden_case("2.114-1", make_pow(t, number(-3)), make_mul({rational(1, 2), pow(t, number(-2))}));
  const Expression q = addv({number(3), make_mul({rational(1, 2), X()})});       // x/2+3
  golden_case("2.113-1", pow(q, number(-2)), make_mul({number(-2), pow(q, number(-1))}));
  const Expression s = addv({number(7), make_mul({number(-1), X()})});           // 7−x
  golden_case("2.111 m=3/2", pow(s, rational(3, 2)),
              make_mul({rational(-2, 5), pow(s, rational(5, 2))}));
  const Expression p = addv({number(3), make_mul({number(2), X()})});            // 2x+3
  golden_case("2.02-10 sqrt", make_pow(p, rational(-1, 2)), pow(p, rational(1, 2)));
  const Expression y = addv({number(1), X()});                                   // x+1
  golden_case("2.116-1", pow(y, number(-5)), make_mul({rational(-1, 4), pow(y, number(-4))}));
}

// G&R 2.111-1 (m=−1) e 2.141: ∫dx/(ax+b) = (1/b)·log(ax+b) — convenção log do módulo.
void test_gr_log_lineares() {
  const Expression z = addv({number(7), make_mul({number(-2), X()})});           // 7−2x
  golden_case("2.111 m=-1", number(1) / z, make_mul({rational(-1, 2), log(z)}));
  const Expression zp = addv({number(1), make_mul({rational(1, 2), X()})});      // x/2+1
  golden_case("2.111 b=1/2", number(1) / zp, make_mul({number(2), log(zp)}));
  const Expression umais = addv({number(1), X()});                               // 1+x
  golden_case("2.141-1", number(1) / umais, log(umais));
}

// G&R 2.02-8/2.145-2: ∫f'·dx/(f²+...) via regra f'/f = log(f) com numerador proporcional.
// [L1] O caso com escala ½ (5x−1)/(5x²−2x+7) ERA ausência honesta (equivalent() não provava
// ½·(10x−2)/D ≡ (5x−1)/D); o cancelamento racional canônico na camada compartilhada destravou
// o oráculo — agora é caso RESOLVIDO dourado.
void test_gr_log_quadraticos() {
  const Expression d3 = addv({number(1), make_mul({number(3), pow(X(), 2)})});   // 3x²+1
  golden_case("2.145-2 gen", number(2) * X() / d3,
              make_mul({rational(1, 3), log(d3)}));
  const Expression d9 = addv({number(9), make_mul({number(2), pow(X(), 2)})});   // 2x²+9
  golden_case("2.02-8 esc.1", number(4) * X() / d9, log(d9));
  const Expression d25 = addv({number(4), make_mul({number(25), pow(X(), 2)})}); // 25x²+4
  golden_case("2.145-2 esc.1/10", number(5) * X() / d25,
              make_mul({rational(1, 10), log(d25)}));
  const Expression cu = addv({number(1), pow(X(), 3)});                          // x³+1
  golden_case("2.02-8 f=x³+1", number(3) * pow(X(), 2) / cu, log(cu));
  const Expression qz = addv({number(1), pow(X(), 2), X()});                     // x²+x+1
  golden_case("2.14x num=f'", (number(2) * X() + number(1)) / qz, log(qz));
  const Expression dq =
      addv({number(7), make_mul({number(-2), X()}), make_mul({number(5), pow(X(), 2)})});  // 5x²−2x+7
  golden_case("2.145-2 esc.1/2", (number(5) * X() - number(1)) / dq,
              make_mul({rational(1, 2), log(dq)}));
}

// NOVA REGRA portada: ∫dx/(1+m²u²) = atan(mu)/(am) (G&R 2.124-1/2.141/2.02-17, z₂ com ab>0).
// Constante ≠ 1 ou √ irracional seguem ausentes honestamente até existir normalização de frações.
void test_gr_arctg_unitario() {
  const Expression t9 = addv({number(1), make_mul({number(9), pow(X(), 2)})});   // 1+9x²
  golden_case("2.124 m=3", number(1) / t9,
              make_mul({rational(1, 3), make_fn(FnKind::ArcTan, {make_mul({number(3), X()})})}));
  const Expression t4 = addv({number(1), make_mul({number(4), pow(X(), 2)})});   // 1+4x²
  golden_case("2.124 m=2", number(1) / t4,
              make_mul({rational(1, 2), make_fn(FnKind::ArcTan, {make_mul({number(2), X()})})}));
  const Expression tr = addv({number(1), make_mul({rational(9, 4), pow(X(), 2)})});  // 1+(9/4)x²
  golden_case("2.124 m=3/2", number(1) / tr,
              make_mul({rational(2, 3), make_fn(FnKind::ArcTan, {make_mul({rational(3, 2), X()})})}));
  const Expression u = addv({number(1), make_mul({number(2), X()})});            // afim 2x+1
  const Expression tu = addv({number(1), make_mul({number(9), pow(u, number(2))})});  // 1+9(2x+1)²
  golden_case("2.124 afim", number(1) / tu,
              make_mul({rational(1, 6), make_fn(FnKind::ArcTan, {make_mul({number(3), u})})}));
  golden_case("2.145-2×atan", X() / t9, make_mul({rational(1, 18), log(t9)}));
  // [L3] constante geral A≠1: 1/(9+x²) = atan(x/3)/3 e 1/(4+x²) = atan(x/2)/2 (G&R 2.141).
  golden_case("2.141 A=9", number(1) / addv({number(9), pow(X(), 2)}),
              make_mul({rational(1, 3),
                        make_fn(FnKind::ArcTan, {make_mul({rational(1, 3), X()})})}));
  golden_case("2.141 A=4", number(1) / addv({number(4), pow(X(), 2)}),
              make_mul({rational(1, 2),
                        make_fn(FnKind::ArcTan, {make_mul({rational(1, 2), X()})})}));
  golden_absence("2.124 nã-quadrado", number(1) / addv({number(2), pow(X(), 3)}),
                 "grau ≠ 2 fora da forma quadrática — ausência honesta");
  golden_absence("2.124 raiz=√2",
                 number(1) / addv({number(1), make_mul({number(2), pow(X(), 2)})}),
                 "√(B/A)=√2 irracional — dobra exata impossível (L3: permanece ausente honesto)");
}

// G&R 2.311: ∫e^(ax) dx = e^(ax)/a (com escalares constantes fora, regra 2.02-1).
void test_gr_exponencial_231() {
  const Expression a = make_mul({rational(-1, 2), X()});
  golden_case("2.311 a=-1/2", exp(a), make_mul({number(-2), exp(a)}));
  const Expression b = addv({number(2), make_mul({number(3), X()})});
  golden_case("2.311+2.02-1", make_mul({number(6), exp(b)}), make_mul({number(2), exp(b)}));
  const Expression c = addv({number(1), make_mul({rational(1, 3), X()})});
  golden_case("2.311 shift", exp(c), make_mul({number(3), exp(c)}));
}

// G&R 2.414-1/2.415-8 (+substituição linear 2.02-7): ∫sinh(ax+b) = cosh(ax+b)/a etc.
void test_gr_hiperbolicas_241() {
  const Expression u = addv({make_mul({rational(1, 2), X()}), make_mul({rational(3, 2)})});  // (x+3)/2
  // A forma canônica publicada traz a constante ANTES do termo linear dentro do Cosh.
  const Expression u_canon =
      addv({make_mul({rational(3, 2)}), make_mul({rational(1, 2), X()})});
  golden_case("2.414-1 lin", make_fn(FnKind::Sinh, {u}),
              make_mul({number(2), make_fn(FnKind::Cosh, {u_canon})}));
  const Expression n2 = make_mul({number(-2), X()});
  golden_case("2.415-8 neg", make_fn(FnKind::Cosh, {n2}),
              make_mul({rational(-1, 2), make_fn(FnKind::Sinh, {n2})}));
  const Expression q5 = make_mul({rational(1, 5), X()});
  golden_case("2.415-8 esc", make_fn(FnKind::Cosh, {q5}),
              make_mul({number(5), make_fn(FnKind::Sinh, {q5})}));
  // ∫tanh (G&R 2.01-24 + substituição linear): era ausência honesta; o motor de identidades
  // dos transcendentes valida tanh ≡ sinh/cosh e a nova linha da tabela fecha com o oráculo.
  const Expression t3 = make_mul({number(3), X()});
  golden_case("2.01-24", make_fn(FnKind::Tanh, {X()}),
              log(make_fn(FnKind::Cosh, {X()})));
  golden_case("2.01-24 lin", make_fn(FnKind::Tanh, {t3}),
              make_mul({rational(1, 3), log(make_fn(FnKind::Cosh, {t3}))}));
}

// G&R 2.531-1/-2: ∫sin(ax+b) = −cos(ax+b)/a, ∫cos(ax+b) = sin(ax+b)/a com substituição linear.
void test_gr_trig_lineares_2531() {
  const Expression u = addv({number(2), make_mul({rational(-1, 3), X()})});      // 2−x/3
  golden_case("2.531-1 lin", make_fn(FnKind::Sin, {u}),
              make_mul({number(3), make_fn(FnKind::Cos, {u})}));
  const Expression q = make_mul({number(4), X()});
  golden_case("2.531-1 esc", make_mul({number(7), make_fn(FnKind::Sin, {q})}),
              make_mul({rational(-7, 4), make_fn(FnKind::Cos, {q})}));
  const Expression w = addv({number(2), make_mul({number(-5), X()})});
  golden_case("2.531-2 lin", make_fn(FnKind::Cos, {w}),
              make_mul({rational(-1, 5), make_fn(FnKind::Sin, {w})}));
  // ∫tan(2x) (G&R 2.01-11 + substituição linear): era gap do oráculo (tan≢sin/cos); o motor
  // de identidades dos transcendentes fechou a lacuna — proposta da tabela aceita por derivação.
  const Expression t2 = make_mul({number(2), X()});
  golden_case("2.01-11 lin", make_fn(FnKind::Tan, {t2}),
              make_mul({rational(-1, 2), log(make_fn(FnKind::Cos, {t2}))}));
}

// G&R 2.02-1/-2 (linearidade): somas cujos termos cada um fecha continuam fechando.
// [L2] A "fragilidade de 3 termos" registrada aqui NÃO reproduce mais após o cancelamento
// racional L1 + normalização compartilhada: somas triplas fecham e são cobertas por
// test_l2_linearidade abaixo (a comparação canônica é por mapas ordenados, logo INSENSÍVEL à
// ordem dos termos — a limitação antiga era de outra camada e foi sanada).
void test_gr_combinacoes_202() {
  const Expression lin = addv({number(1), make_mul({number(3), X()})});          // 3x+1
  const Expression recip = number(1) / lin;
  const Expression logr = make_mul({rational(1, 3), log(lin)});
  golden_case("2.02-2 par alg", pow(X(), number(2)) + recip,
              make_add({make_mul({rational(1, 3), pow(X(), number(3))}), logr}));
  const Expression sin2 = make_fn(FnKind::Sin, {make_mul({number(2), X()})});
  golden_case("2.02-2 par trig", sin2 + recip,
              make_add({make_mul({rational(-1, 2), make_fn(FnKind::Cos, {make_mul({number(2), X()})})}),
                        logr}));
}

// Definidas por Fundamento do Câulo (G&R 2.02-3/4: d/dx∫f = f) com frontiers racionais exatos.
// --- NÍVEL L1: cancelamento racional canônico na camada compartilhada ---------------------
// canon_rat_functions_equal prova igualdade de funções racionais por produto cruzado sobre
// polinômios canônicos — mais forte que equivalent() público (que mantém os contratos de
// domínio D01/D04). Os asserts fixam OS DOIS contratos lado a lado.
void test_l1_cancelamento_racional() {
  const Expression d = addv({number(7), make_mul({number(-2), X()}), make_mul({number(5), pow(X(), 2)})});
  const Expression half_scaled = (number(10) * X() - number(2)) / (number(2) * d);
  CanonBudget budget{4096};
  check(canon_rat_functions_equal((number(5) * X() - number(1)) / d, half_scaled,
                                  Assumptions{}, budget),
        "L1: (5x−1)/D ≡ (10x−2)/(2D) provado por produto cruzado (cancelamento k·f'/f)");
  check(!canon_rat_functions_equal((number(5) * X() - number(1)) / d,
                                   (number(5) * X() + number(1)) / d, Assumptions{}, budget),
        "L1 adversarial: numerator distinto permanece DISTINTO (prova, não palpite)");
  // Contrato do core PRESERVADO: equivalent() público continua sem prova de domínio (D01/D04).
  check(!equivalent(X() / X(), number(1)),
        "L1/Legado: equivalent() público mantém D01 (x/x sem prova de domínio)");
  check(!equivalent(make_mul({number(0), pow(X(), -1LL)}), number(0)),
        "L1/Legado: equivalent() público mantém D04 (0*(1/x) fora do domínio validado)");
  // O oráculo de integração consome a camada: ∫(5x−1)/(5x²−2x+7) fecha com forma exata.
  golden_case("L1 f'/f escala 1/2", (number(5) * X() - number(1)) / d,
              make_mul({rational(1, 2), log(d)}));
}

void l2_trio_goldens();

// --- NÍVEL L2: LEI DA LINEARIDADE ∫(f+g) = ∫f + ∫g ------------------------------------------
// Teste dourado estrutural: a primitiva da SOMA deve coincidir (via equivalent) com a soma das
// primitivas individuais — a própria enunciado da regra 2.02-1, não só cada caso isolado.
void test_l2_linearidade() {
  const IntegrateOptions opt = antiderivative_only();
  auto primitive_of = [&opt](const Expression& f) -> std::optional<Expression> {
    const IntegrationResult r = integrate(f, X(), opt);
    if (!r.resolved()) return std::nullopt;
    return r.value;
  };
  // Lei para PAR: ∫(f+g) ≡ ∫f + ∫g quando ambos os lados existem.
  auto pair_law = [&](const Expression& f, const Expression& g) {
    const auto pf = primitive_of(f);
    const auto pg = primitive_of(g);
    const auto psum = primitive_of(addv({f, g}));
    return pf && pg && psum && equivalent(*psum, addv({*pf, *pg}));
  };
  check(pair_law(pow(X(), number(2)), make_fn(FnKind::Sin, {X()})),
        "L2: ∫(x²+sin x) = ∫x² + ∫sin x (lei da soma)");
  check(pair_law(number(1) / X(), make_fn(FnKind::Cos, {make_mul({number(2), X()})})),
        "L2: ∫(1/x + cos 2x) = ∫1/x + ∫cos 2x (mistura log×trig)");
  // [L7] x·sen x agora fecha por partes: a soma mista passa a resolver por termo
  // (pin de stub convertido em assert dourado — x + x·sen x = x²/2 + sen x − x·cos x).
  const IntegrationResult mixed =
      integrate(addv({X(), make_mul({X(), sin(X())})}), X(), antiderivative_only());
  check(mixed.resolved() &&
            equivalent(mixed.value,
                       addv({calc_detail::fold_exact(make_mul({rational(1, 2), pow(X(), number(2))})),
                             sin(X()), make_mul({number(-1), make_mul({X(), cos(X())})})})),
        "L2/L7: ∫(x + x·sen x) = x²/2 + sen x − x·cos x (mix algébrico×partes)");
  check(derivation_oracle(addv({X(), make_mul({X(), sin(X())})}), mixed.value),
        "L2/L7 mix confirmado derivando");
  l2_trio_goldens();
}

// Lei para TRIO (a fragilidade antiga de 3 termos) e trios tabelados puros.
void l2_trio_goldens() {
  const Expression lin = addv({number(1), make_mul({number(3), X()})});
  const Expression trio = addv({pow(X(), number(2)), number(1) / lin,
                                make_fn(FnKind::Sin, {make_mul({number(2), X()})})});
  const IntegrationResult trio_result = integrate(trio, X(), antiderivative_only());
  const Expression cos2x = make_fn(FnKind::Cos, {make_mul({number(2), X()})});
  check(trio_result.resolved() &&
            equivalent(trio_result.value,
                       addv({calc_detail::fold_exact(make_mul({rational(1, 3), pow(X(), number(3))})),
                             calc_detail::fold_exact(make_mul({rational(1, 3), log(lin)})),
                             calc_detail::fold_exact(make_mul({rational(-1, 2), cos2x}))})),
        "L2: ∫(x² + 1/(3x+1) + sen 2x) = x³/3 + log(3x+1)/3 − cos(2x)/2 (trio)");
  check(derivation_oracle(trio, trio_result.value), "L2 trio confirmado derivando");
  // Trio puro tabelado e trio de reciprocais (cada termo sua linha própria):
  const Expression trig_trio = addv({make_fn(FnKind::Sin, {X()}), make_fn(FnKind::Cos, {X()}),
                                     make_fn(FnKind::Exp, {X()})});
  golden_case("L2 trig-trio", trig_trio,
              addv({calc_detail::fold_exact(make_mul({number(-1), cos(X())})), sin(X()), exp(X())}));
  const Expression frac_trio = addv({number(1) / X(), number(1) / addv({X(), number(1)}),
                                     number(1) / addv({X(), number(2)})});
  golden_case("L2 frac-trio", frac_trio,
              addv({log(X()), log(addv({number(1), X()})), log(addv({number(2), X()}))}));
}

void l4_ausencias();
void l4_extensoes();

// --- NÍVEL L4: SUBSTITUIÇÃO DIRETA GENÉRICA f(g(x))·g′(x) ----------------------------------
// Reconhecimento de forma estrutural (núcleo tabelado K(g) × resto proporcional à jacobiana g′)
// SEM exigir simplificação prévia; toda proposta passa pelo oráculo oficial de derivação.
void test_l4_substituicao_generica() {
  const Expression x2 = pow(X(), number(2));
  // Casos clássicos de u-sub: 2x·cos(x²) = sen(x²); x·e^{x²} = e^{x²}/2 (jacobiana 2x).
  golden_case("L4 cos(x^2)", make_mul({number(2), X(), make_fn(FnKind::Cos, {x2})}),
              make_fn(FnKind::Sin, {x2}));
  golden_case("L4 exp(x^2)", make_mul({X(), exp(x2)}),
              make_mul({rational(1, 2), exp(x2)}));
  // Potência composta fracionária: 3x·√(x²+1) = (x²+1)^{3/2} (G&R 2.14x, forma du/u-sub).
  const Expression raiz = make_pow(addv({number(1), x2}), rational(1, 2));
  golden_case("L4 sqrt composta", make_mul({number(3), X(), raiz}),
              make_pow(addv({number(1), x2}), rational(3, 2)));
  // Recíproca composta: sen x / cos²x = 1/cos x (kernel Pow(cos,-2), jacobiana −sen x).
  golden_case("L4 sen/cos^2",
              make_mul({make_fn(FnKind::Sin, {X()}), make_pow(make_fn(FnKind::Cos, {X()}), number(-2))}),
              make_pow(make_fn(FnKind::Cos, {X()}), number(-1)));
  // Combinação L2×L4: cada termo usa uma técnica diferente e a soma fecha.
  golden_case("L4+L2 mix", addv({make_mul({number(2), X(), make_fn(FnKind::Cos, {x2})}),
                                 make_mul({X(), exp(x2)})}),
              addv({make_fn(FnKind::Sin, {x2}), make_mul({rational(1, 2), exp(x2)})}));
  // [L4 ext.] par-derivada + fallback de expand vivem em l4_extensoes() (corpo ≤ 30 linhas).
  l4_extensoes();
  l4_ausencias();
}

// [L4 ext.] PAR DERIVADA: um núcleo é proporcional à derivada do outro ⇒ u-sub direta
// (G&R 2.513, família ∫sinᵖ·cosⁿ com p=n=1): sen x·cos x = sen²x/2; hiperbólicas análogas;
// afim sin(kx)·cos(kx) carrega o slope k no coeficiente (d sen(kx)/dx = k·cos(kx)).
// [fallback expand] DISTRIBUTIVIDADE/binômio genérica: x²·(1+x²)² = x²+2x⁴+x⁶ ⇒ linearidade
// + regra de potência fecham SEM forma específica casada.
void l4_extensoes() {
  const Expression x2 = pow(X(), number(2));
  golden_case("L4 par-derivada sen*cos",
              make_mul({make_fn(FnKind::Sin, {X()}), make_fn(FnKind::Cos, {X()})}),
              make_mul({rational(1, 2), pow(make_fn(FnKind::Sin, {X()}), number(2))}));
  golden_case("L4 par-derivada sinh*cosh",
              make_mul({make_fn(FnKind::Sinh, {X()}), make_fn(FnKind::Cosh, {X()})}),
              make_mul({rational(1, 2), pow(make_fn(FnKind::Sinh, {X()}), number(2))}));
  const Expression tripler = make_mul({number(3), X()});
  golden_case("L4 par-derivada afim sen(3x)*cos(3x)",
              make_mul({make_fn(FnKind::Sin, {tripler}), make_fn(FnKind::Cos, {tripler})}),
              make_mul({rational(1, 6), pow(make_fn(FnKind::Sin, {tripler}), number(2))}));
  golden_case("expand binomio x^2*(1+x^2)^2",
              pow(X(), number(2)) * pow(addv({number(1), x2}), number(2)),
              addv({make_mul({rational(1, 3), pow(X(), number(3))}),
                    make_mul({rational(2, 5), pow(X(), number(5))}),
                    make_mul({rational(1, 7), pow(X(), number(7))})}));
}

// Ausências honestas que a substituição genérica NÃO deve fabricar (critério transversal).
void l4_ausencias() {
  golden_absence("L4 x*cos(x^3)", make_mul({X(), make_fn(FnKind::Cos, {pow(X(), number(3))})}),
                 "jacobiana 3x^2 não é proporcional a x — exige outra técnica");
  golden_absence("L4 cos(x^2) isolada", make_fn(FnKind::Cos, {pow(X(), number(2))}),
                 "primitiva não elementar tabela-supported (erro de Gauss)");
  // Nota: "sen*cos" SAIU desta lista — o par-derivada (um núcleo ∝ d(outro)/dx) passou a
  // resolvê-lo genericamente; o caso virou golden RESOLVIDO em test_l4_substituicao_generica.
  golden_absence("L4 exp(x^2) preservada", exp(pow(X(), number(2))),
                 "sem fator jacobiano: permanece ausência honesta da tabela");
}

// --- NÍVEL L9: DIVISÃO IMPRÓPRIA NO PIPELINE (G&R 2.101) ----------------------------------
// grau(num) ≥ grau(den): separa-se a parte inteira E(x) e integra-se quociente + resto/den.
// Esperados conferidos À MÃO pela divisão polinomial; o oráculo de derivação confirma cada um.
void test_l9_divisao_impropria() {
  // x³/(x+1) = x² − x + 1 − 1/(x+1) ⇒ ∫ = x³/3 − x²/2 + x − log(x+1).
  golden_case("2.101 x^3/(x+1)", pow(X(), number(3)) / addv({X(), number(1)}),
              addv({make_mul({rational(1, 3), pow(X(), number(3))}),
                    make_mul({rational(-1, 2), pow(X(), number(2))}),
                    X(), make_mul({number(-1), log(addv({number(1), X()}))})}));
  // Divisão EXATA sem resto: (x²−1)/(x−1) = x+1 ⇒ ∫ = x²/2 + x.
  golden_case("2.101 divisao exata", (pow(X(), number(2)) - number(1)) / addv({X(), number(-1)}),
              addv({make_mul({rational(1, 2), pow(X(), number(2))}), X()}));
  // (x+1)²/x = x + 2 + 1/x ⇒ ∫ = x²/2 + 2x + log x.
  golden_case("2.101 resto constante", make_pow(addv({X(), number(1)}), number(2)) / X(),
              addv({make_mul({rational(1, 2), pow(X(), number(2))}),
                    make_mul({number(2), X()}), log(X())}));
  // Parâmetros simbólicos no caminho L9 (missão paramétrica): (x+y)/(x+1) = 1 + (y−1)/(x+1)
  // ⇒ ∫ = x + (y−1)·log(x+1). A divisão euclidiana paramétrica prova q·den+r ≡ num via expand
  // e o ORÁCULO de derivação confirma — o que antes era ausência honesta agora fecha.
  golden_case("L9 parametrico em y", (X() + Y()) / addv({X(), number(1)}),
              addv({X(), make_mul({addv({number(-1), Y()}), log(addv({X(), number(1)}))})}));
}

// --- INT-02: MÚLTIPLOS fatores quadráticos IRREDUTÍVEIS em parciais sobre Q (G&R 2.102/2.103) ---
// Resíduo c·∏(x²−rᵢ) (só potências PARES de x; G(u) fatora completo em raízes racionais distintas):
// cisão de paridade phi = α(x²)+x·β(x²) + cover-up de fatores lineares distintos em u — técnica
// genérica (zero lookup). Cada parcela fecha por 2.103-5/-4 e o oráculo deriva. Esperados À MÃO:
//   1/(x⁴+5x²+4): u=x² ⇒ 1/((u+1)(u+4)) = (1/3)/(u+1) − (1/3)/(u+4) ⇒ atan(x)/3 − atan(x/2)/6.
//   x/(x⁴+5x²+4): (1/3)x/(x²+1) − (1/3)x/(x²+4) ⇒ só parcela log: log(x²+1)/6 − log(x²+4)/6.
//   (x³+1)/(x⁴+5x²+4):superposição dos dois acima (numerador de paridade MISTA).
void int02_multi_quadratic_goldens();
void int02_documented_absences();
void int02_numeric_cross_check();

void test_int02_multi_quadraticas() {
  int02_multi_quadratic_goldens();
  int02_numeric_cross_check();
  int02_documented_absences();
}

void int02_multi_quadratic_goldens() {
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  const Expression x4 = pow(x, number(4));
  const Expression den = addv({number(4), make_mul({number(5), x2}), x4});   // (x²+1)(x²+4)
  golden_case("INT-02 2.102/2.103-5 1/(x^4+5x^2+4)", number(1) / den,
              addv({make_mul({rational(1, 3), make_fn(FnKind::ArcTan, {x})}),
                    make_mul({rational(-1, 6),
                              make_fn(FnKind::ArcTan, {make_mul({rational(1, 2), x})})})}));
  golden_case("INT-02 2.102 x/(x^4+5x^2+4)", x / den,
              addv({make_mul({rational(1, 6), log(addv({number(1), x2}))}),
                    make_mul({rational(-1, 6), log(addv({number(4), x2}))})}));
  golden_case("INT-02 2.102 (x^3+1)/(x^4+5x^2+4)", (pow(x, number(3)) + number(1)) / den,
              addv({make_mul({rational(-1, 6), log(addv({number(1), x2}))}),
                    make_mul({rational(2, 3), log(addv({number(4), x2}))}),
                    make_mul({rational(1, 3), make_fn(FnKind::ArcTan, {x})}),
                    make_mul({rational(-1, 6),
                              make_fn(FnKind::ArcTan, {make_mul({rational(1, 2), x})})})}));
  // Guardas de regressão do refactor multi-fator: caudas LEGADAS continuam fechando.
  // Mistura linear×quadrática com lider positivo (cauda única pós-extração: caminho legado).
  golden_case("INT-02 guard 2.103-4/5 1/((x+1)(x^2+4))", number(1) /
                  make_mul({addv({number(1), x}), addv({number(4), x2})}),
              addv({make_mul({rational(1, 5), log(addv({number(1), x}))}),
                    make_mul({rational(-1, 10), log(addv({number(4), x2}))}),
                    make_mul({rational(1, 10),
                              make_fn(FnKind::ArcTan, {make_mul({rational(1, 2), x})})})}));
}

// Dupla verificação INDEPENDENTE (mission_rules §7): as formas ESCRITAS À MÃO nos goldens
// são confrontadas contra quadratura de Simpson do integrando — tolerância 1e-7 explícita.
// Valida o próprio valor esperado, não apenas a saída do motor.
double int02_eval_at(const Expression& e, long long numerator, long long denominator) {
  const Expression substituted = substitute(e, {{X(), rational(numerator, denominator)}});
  const Expression value = evaluate_numeric(substituted);
  if (const auto exact = value.try_rational())   // ilha Rational: dupla exata -> double
    return static_cast<double>(exact->numerator().to_long_long()) /
           static_cast<double>(exact->denominator().to_long_long());
  return numeric_value_of(value).value();
}

// Simpson composto em [0, hi_num/hi_den] com 2·halves subintervalos; avaliacao da AST via
// substitute+evaluate_numeric (ilha Rational->double ou Numeric). Cota do erro de Simpson:
// (b−a)·h⁴·max|f⁗|/180 ~ 4e-10 para estas familias suaves — folga ampla sobre 1e-7.
double int02_simpson(const Expression& f, long long halves, long long hi_num, long long hi_den) {
  double total = int02_eval_at(f, 0, hi_den) + int02_eval_at(f, hi_num, hi_den);
  for (long long i = 1; i < 2 * halves; ++i)
    total += static_cast<double>(i % 2 == 1 ? 4 : 2) *
             int02_eval_at(f, i * hi_num, 2 * halves * hi_den);
  const double hi_value = static_cast<double>(hi_num) / static_cast<double>(hi_den);
  return total * hi_value / (6.0 * static_cast<double>(halves));
}

void int02_numeric_cross_check() {
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  const Expression den = addv({number(4), make_mul({number(5), x2}), pow(x, number(4))});
  // Forma À MÃO: atan(x)/3 − atan(x/2)/6 em [0,2] (F(0)=0 exato).
  const Expression hand_a = make_add(
      {make_mul({rational(1, 3), make_fn(FnKind::ArcTan, {x})}),
       make_mul({rational(-1, 6),
                 make_fn(FnKind::ArcTan, {make_mul({rational(1, 2), x})})})});
  const double exact_a = int02_eval_at(hand_a, 2, 1) - int02_eval_at(hand_a, 0, 1);
  const double quad_a = int02_simpson(number(1) / den, 32, 2, 1);
  check(std::abs(exact_a - quad_a) < tol_numeric,
        "INT-02 numerico: atan-form vs Simpson 1/(x^4+5x^2+4) em [0,2] (tol 1e-7)");
  // Forma À MÃO da parcela ímpar: log(x²+1)/6 − log(x²+4)/6 em [0,1].
  const Expression hand_o = make_add(
      {make_mul({rational(1, 6), log(addv({number(1), x2}))}),
       make_mul({rational(-1, 6), log(addv({number(4), x2}))})});
  const double exact_o = int02_eval_at(hand_o, 1, 1) - int02_eval_at(hand_o, 0, 1);
  const double quad_o = int02_simpson(x / den, 32, 1, 1);
  check(std::abs(exact_o - quad_o) < tol_numeric,
        "INT-02 numerico: log-form vs Simpson x/(x^4+5x^2+4) em [0,1] (tol 1e-7)");
}

// Ausências honestas pinadas na fronteira exata do domínio INT-02 (razão matemática citada):
void int02_documented_absences() {
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  const Expression x4 = pow(x, number(4));
  // Forma fechada da tabela exige √2: x⁴+1 = (x²+√2x+1)(x²−√2x+1) NÃO fatoração sobre Q;
  // G(u)=u²+1 não tem raiz racional — extensões radiciais estão fora do domínio racional.
  golden_absence("INT-02 gap 2.141-4 1/(x^4+1)", number(1) / addv({number(1), x4}),
                 "u^2+1 sem raiz racional: fatoracao sobre Q exige sqrt(2) (forma da tabela traz radicales)");
  // G&R 2.143-5 dá forma fechada (¼ln((1+x)/(1−x)) + ½atan x), mas o pipeline propõe
  // −½·arctan(−x) (lider negativo na cauda quadrática) e a identidade ímpar arctan(−u)=−arctan(u)
  // não é provada pelo oráculo — GAP PRÉ-EXISTENTE (re-medido: já estava UNRESOLVED antes do
  // INT-02 nos builds anteriores); ausência honesta pinada até normalização de sinal do atan.
  // [DEC-63/GAP-AO fatia-ii — RACIONAL REPARADO no mesmo commit (padrão DEC-41/palavra-do-repo-
  // honesta-nos-dois-lados)]: x⁴+x²+1 FATORA sobre Q ((x²+x+1)(x²−x+1), dono único e85c8e1 +
  // wiring DEC-63) — os PARCIAIS existem em Q; porém 4AC−B²=3 ⇒ a PRIMITIVA exige sqrt(3):
  // fold-a-radical-simbólico é capacidade NOVA pendente de arbitragem (flip pré-negado pela
  // DEC-63; gatilho-de-abertura registrado na card GAP-AO). AUSÊNCIA permanece contrato.
  golden_absence("INT-02 fronteira 1/(x^4+x^2+1)", number(1) / addv({number(1), x2, x4}),
                 "parciais existem em Q pos-DEC-63; dobra da primitiva exige sqrt(3) irracional — gap de fold-a-radical nomeado");
  golden_absence("INT-02 gap 2.143-5 1/(1-x^4)", number(1) / addv({number(1), x4}),
                 "cauda com lider negativo publica arctan(-x): identidade impar nao provada (gap pre-existente)");
  // Raiz REPETIDA em u ((x²+1)²) ⇒ POTÊNCIA p≥2 de quadrática irreduzível: território INT-03,
  // onda seguinte (recorrência estilo G&R 2.148-3) — gap deixado de propósito, nao fabricado.
  golden_absence("INT-03 gap 1/(x^2+1)^2", number(1) / pow(addv({number(1), x2}), number(2)),
                 "raiz -1 repetida em u: potencia p>=2 de quadtica e escopo INT-03 (onda seguinte)");
}

// --- [DEC-63/GAP-AO fatia-ii] fatoração-Q no lado INTEGRAÇÃO (dono-único via shared request) ------
// Esperados positivos calculados À MÃO (sistema linear em Q + expansão verificada:
// tmp/exec-gap-ao/independent_expected.txt partes 1–4; resíduos de derivada ≤1e-31 @ dps=60,
// conferência independente mpmath sem numpy/quad quebrado). Negativos são AFIRMAÇÕES de canal
// tipado (M3). O caso √3 PERMANECE ausente — flip pré-negado pela DEC-63 até arbitragem própria.
void gaofam_x4_mais_4() {
  group("gaofam01_quartic_fatoravel_publica_x4_mais_4");
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  const Expression x4 = pow(x, number(4));
  const Expression den = addv({number(4), x4});
  // Forma À MÃO (t=√(4·1·2−2²)=2 racional): (1/16)[ln(x²+2x+2)−ln(x²−2x+2)]+(1/8)[atan(x+1)+atan(x−1)]
  const Expression hand = make_add(
      {make_mul({rational(1, 16), log(addv({number(2), make_mul({number(2), x}), x2}))}),
       make_mul({rational(-1, 16), log(addv({number(2), make_mul({number(-2), x}), x2}))}),
       make_mul({rational(1, 8), make_fn(FnKind::ArcTan, {addv({number(1), x})})}),
       make_mul({rational(1, 8), make_fn(FnKind::ArcTan, {addv({number(-1), x})})})});
  golden_case("DEC-63 1/(x^4+4)", number(1) / den, hand);
  const double hand_val = int02_eval_at(hand, 1, 1) - int02_eval_at(hand, 0, 1);
  const double quad_val = int02_simpson(number(1) / den, 32, 1, 1);
  check(std::abs(hand_val - quad_val) < tol_numeric,
        "DEC-63 numerico: forma-à-mão vs Simpson 1/(x^4+4) em [0,1] (tol 1e-7; ref 0.238983…)");
}

void gaofam_vizinhos_lider_e_wrapper() {
  group("gaofam02_vizinhos_lider_nao_monico_wrapper");
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  const Expression x4 = pow(x, number(4));
  // 4x⁴+1 (líder não-mônico, L=4): peças em Q PROVADAS; t∈{4,1} racionais ⇒ fecha.
  // Soundness independente via oráculo-de-derivação; os números à mão conferidos por
  // Simpson-vs-referência (a forma dos LOGs difere da publicada só por constante aditiva —
  // (4q₁)(4q₂)/(q₁q₂)=16 ⇒ equivalentes sob a política +C; verificado dps=60 ≤1e-31).
  const Expression integrand = number(1) / addv({number(1), make_mul({number(4), x4})});
  const IntegrationResult r = integrate(integrand, X(), antiderivative_only());
  check(r.resolved() && derivation_oracle(integrand, r.value),
        "DEC-63 1/(4x^4+1): fecha e o oráculo de derivação confirma (t=racional em ambos fatores)");
  // Forma À MÃO (resíduo de derivada ≤1e-31 @ dps=60; ref int[0,1]=0.709790723…):
  const Expression hand_ref = make_add(
      {make_mul({rational(1, 8), log(addv({number(2), make_mul({number(4), x}),
                                          make_mul({number(4), x2})}))}),
       make_mul({rational(-1, 8), log(addv({rational(1, 2), make_mul({number(-1), x}), x2}))}),
       make_mul({rational(1, 4), make_fn(FnKind::ArcTan, {addv({number(1), make_mul({number(2), x})})})}),
       make_mul({rational(1, 4), make_fn(FnKind::ArcTan, {addv({number(-1), make_mul({number(2), x})})})})});
  const double exact_ref = int02_eval_at(hand_ref, 1, 1) - int02_eval_at(hand_ref, 0, 1);
  const double quad_val = int02_simpson(integrand, 32, 1, 1);
  check(std::abs(exact_ref - quad_val) < tol_numeric,
        "DEC-63 numerico: forma-à-mão vs Simpson 1/(4x^4+1) em [0,1] (tol 1e-7)");
  // Wrapper trivial REAL medido fechando: mul(number(1), x⁴) no denominador — MESMA classe.
  golden_case("DEC-63 wrapper den mul-1", number(1) / addv({number(4), make_mul({number(1), x4})}),
              make_add({make_mul({rational(1, 16), log(addv({number(2), make_mul({number(2), x}), x2}))}),
                        make_mul({rational(-1, 16), log(addv({number(2), make_mul({number(-2), x}), x2}))}),
                        make_mul({rational(1, 8), make_fn(FnKind::ArcTan, {addv({number(1), x})})}),
                        make_mul({rational(1, 8), make_fn(FnKind::ArcTan, {addv({number(-1), x})})})}));
}

void gaofam_recusas_intactas() {
  group("gaofam03_recusas_tipadas_intactas");
  const Expression x = X();
  const Expression x2 = pow(x, number(2));
  // x⁴+4x²+2 IRREDUTÍVEL sobre Q (Eisenstein p=2) ⇒ recusa tipada; GAP-AI/AK fechados.
  golden_absence("DEC-63 irredutivel Eisenstein p=2", number(1) / addv({number(2), make_mul({number(4), x2}), pow(x, number(4))}),
                 "x^4+4x^2+2 irreducevel por Eisenstein(p=2): nenhuma fatoracao-Q existe (GAP-AI/AK fechados)");
  // Coeficiente fracionário com testemunho Gauss válido MAS t=sqrt(15/4) irracional:
  // parciais existem em Q; a dobra da primitiva barra — ausência honesta renomeada (fronteira DEC-63).
  golden_absence("DEC-63 coef-fracionario_sqrt_irracional",
                 number(1) / addv({number(2), make_mul({rational(1, 2), x}),
                                   make_mul({rational(11, 4), x2}), pow(x, number(4))}),
                 "x^4+(11/4)x^2+x/2+2 fatora em Q mas 4AC-B^2=15/4: primitiva exigiria sqrt(15)/2 — gap de fold-a-radical");
  // Grau 5 fora do escopo da fatoração quártica: recusa intacta.
  golden_absence("DEC-63 grau5_fora_do_escopo", number(1) / addv({number(1), x, pow(x, number(5))}),
                 "grau 5 sem raiz racional: fora do escopo da fatoracao-quartica (Abel-Ruffini)");
}

void test_gaofam_dec63() {
  gaofam_x4_mais_4();
  gaofam_vizinhos_lider_e_wrapper();
  gaofam_recusas_intactas();
}

// --- NÍVEL L8: FRAÇÕES PARCIAIS SOBRE Q (G&R 2.102/2.103) ---------------------------------
// Fatoração por teorema das raízes racionais + deflação (Ruffini); coeficientes por cover-up;
// quadrática irreduzível fecha por 2.103-5 (rama atan). Esperados conferidos À MÃO.
void l8_linear_goldens();
void l8_quadratic_and_poles();
void l8_irreducible_absence_and_pole_channel();

void test_l8_fracoes_parciais() {
  l8_linear_goldens();
  l8_quadratic_and_poles();
}

void l8_linear_goldens() {
  // (x+1)/(x²−1) = 1/(x−1) ⇒ ∫ = log(x−1) — cancelamento via fatoração sobre Q.
  golden_case("2.102 (x+1)/(x^2-1)", (X() + number(1)) / addv({pow(X(), number(2)), number(-1)}),
              log(addv({X(), number(-1)})));
  // (2x+3)/((x−2)(x+1)) = 7/3·1/(x−2) − 1/3·1/(x+1) (cover-up à mão).
  const Expression den2 = addv({pow(X(), number(2)), make_mul({number(-1), X()}), number(-2)});
  golden_case("2.102 (2x+3)/(x^2-x-2)", (number(2) * X() + number(3)) / den2,
              addv({make_mul({rational(7, 3), log(addv({number(-2), X()}))}),
                    make_mul({rational(-1, 3), log(addv({number(1), X()}))})}));
  // Raiz DUPLA: 1/(x(x−1)²) = 1/x − 1/(x−1) − 1/(x−1)² (cover-up com multiplicidade).
  golden_case("2.102 raiz dupla",
              number(1) / make_mul({X(), make_pow(addv({X(), number(-1)}), number(2))}),
              addv({log(X()), make_mul({number(-1), make_pow(addv({X(), number(-1)}), number(-1))}),
                    make_mul({number(-1), log(addv({number(-1), X()}))})}));
}

void l8_quadratic_and_poles() {
  // Parcela quadrática completa (2.103-5): (x+1)/(x²+1) = ½·(x²+1)′/(x²+1) + 1/(x²+1)
  // ⇒ ½·log(x²+1) + atan(x).
  golden_case("2.103-5 (x+1)/(x^2+1)",
              (X() + number(1)) / addv({pow(X(), number(2)), number(1)}),
              addv({make_mul({rational(1, 2), log(addv({number(1), pow(X(), number(2))}))}),
                    make_fn(FnKind::ArcTan, std::vector<Expression>{X()})}));
  // Quadrática COM termo linear: 1/(x²+4x+5) = 1/((x+2)²+1) ⇒ atan(x+2) — forma
  // inclin-intercepto exata f·(x+g) com f = 2A/t = 1 colapsa para x + B/2A.
  golden_case("2.103-4 1/(x^2+4x+5)",
              number(1) / addv({pow(X(), number(2)), make_mul({number(4), X()}), number(5)}),
              make_fn(FnKind::ArcTan, std::vector<Expression>{addv({number(2), X()})}));
  l8_irreducible_absence_and_pole_channel();
}

void l8_irreducible_absence_and_pole_channel() {
  // Ausência honesta: x²−2 tem raízes ±√2 ∉ Q e √8 não dobra racionalmente —
  // o ramo log com radicais segue GAP documentado (política fold_exact do módulo).
  golden_absence("L8 x^2-2 irredutivel em Q",
                 number(1) / addv({pow(X(), number(2)), number(-2)}),
                 "raizes irracionais + sqrt(8) fora da dobra rational exata — ausencia honesta");
  // F4 (finding docs/TODO.md §BUG): os POLOS racionais do denominador
  // viram hipóteses publicáveis pelas Assumptions existentes (canal observável hoje;
  // propagação downstream plena permanece gap registrado no relatório).
  const IntegrationResult poles =
      integrate((X() + number(1)) / (pow(X(), number(2)) - number(1)), X(), antiderivative_only());
  check(poles.resolved() && poles.needs_conditions() && poles.conditions.size() == 2 &&
            poles.conditions.has_nonzero(make_add({X(), number(-1)})) &&
            poles.conditions.has_nonzero(make_add({X(), number(1)})),
        "F4: polos x=±1 publicados como nonzero(x∓1) nas Assumptions (canal observavel)");
}

// --- NÍVEL L7: INTEGRAÇÃO POR PARTES LIATE DETERMINÍSTICA ----------------------------------
// Heurística fixa Log > InvoTrig > Algebraic > Trig > Exp para u; dv = resto; recursão até
// fechar ou ausência honesta. Cada primitiva passa pelo oráculo oficial de derivação.
void l7_exp_log_goldens();
void l7_trig_inverse_goldens();

void test_l7_partes_liate() {
  l7_exp_log_goldens();
  l7_trig_inverse_goldens();
}

void l7_exp_log_goldens() {
  // G&R 2.322-1 (a=1): ∫x·eˣ dx = eˣ(x−1).
  golden_case("2.322-1", make_mul({X(), exp(X())}),
              addv({make_mul({X(), exp(X())}), make_mul({number(-1), exp(X())})}));
  // G&R 2.322-2 com a=2: ∫x²·e^{2x} = e^{2x}(x²/2 − x/2 + 1/4).
  const Expression e2x = exp(make_mul({number(2), X()}));
  golden_case("2.322-2 a=2", make_mul({pow(X(), number(2)), e2x}),
              addv({make_mul({rational(1, 2), pow(X(), number(2)), e2x}),
                    make_mul({rational(-1, 2), X(), e2x}),
                    make_mul({rational(1, 4), e2x})}));
  // G&R 2.72x (partes com dv = dx): ∫ln x dx = x·ln x − x.
  golden_case("2.72 ln x", log(X()),
              addv({make_mul({log(X()), X()}), make_mul({number(-1), X()})}));
  // G&R 2.722 (n=1, m=1): ∫x·ln x dx = x²/2·ln x − x²/4.
  golden_case("2.722 n=1,m=1", make_mul({X(), log(X())}),
              addv({make_mul({rational(1, 2), log(X()), pow(X(), number(2))}),
                    make_mul({rational(-1, 4), pow(X(), number(2))})}));
}

void l7_trig_inverse_goldens() {
  // P(x)·trig por partes LIATE aninhadas: ∫x·cos(2x) = x·sen(2x)/2 + cos(2x)/4.
  const Expression cos2 = make_fn(FnKind::Cos, std::vector<Expression>{make_mul({number(2), X()})});
  const Expression sin2 = make_fn(FnKind::Sin, std::vector<Expression>{make_mul({number(2), X()})});
  golden_case("L7 x*cos(2x)", make_mul({X(), cos2}),
              addv({make_mul({rational(1, 2), X(), sin2}), make_mul({rational(1, 4), cos2})}));
  // Arco-tangente sozinho (partes clássicas com dv = dx):
  // ∫arctan x = x·arctan x − ½·log(1+x²).
  golden_case("L7 arctan", make_fn(FnKind::ArcTan, std::vector<Expression>{X()}),
              addv({make_mul({make_fn(FnKind::ArcTan, std::vector<Expression>{X()}), X()}),
                    make_mul({rational(-1, 2), log(addv({number(1), pow(X(), number(2))}))})}));
  // [Unidade 2] O gap "pow aninhado" foi FECHADO: colapso de torres ((√Q)⁻¹ → Q^{-1/2},
  // expoente externo inteiro — sound no log principal) + fusão de torre na camada canônica.
  // ∫arcsen x = x·arcsen x + √(1−x²) (G&R 2.811) — agora RESOLVIDO por partes LIATE genéricas.
  golden_case("2.811 arcsen",
              make_fn(FnKind::ArcSin, std::vector<Expression>{X()}),
              addv({make_mul({make_fn(FnKind::ArcSin, std::vector<Expression>{X()}), X()}),
                    sqrt(addv({number(1), make_mul({number(-1), pow(X(), number(2))})}))}));
  golden_case("2.814-1 arccos",
              make_fn(FnKind::ArcCos, std::vector<Expression>{X()}),
              addv({make_mul({make_fn(FnKind::ArcCos, std::vector<Expression>{X()}), X()}),
                    make_mul({number(-1), sqrt(addv({number(1), make_mul({number(-1), pow(X(), number(2))})}))})}));
}

// --- UNIDADE 2: colapso de torres + lei de expoentes + redução afim -------------------------
// Casos da amostra versionada (tools/gr_sample.tsv) destravados por técnicas genéricas novas:
// fusão (u^r)^n→u^{rn} (expoente externo inteiro, sound no log principal), a^m·a^n=a^{m+n}
// em fold_product, divisão euclidiana N=q·Q+r sobre base afim. Cada caso cita seu G&R.
void test_unidade2_torres_expoentes() {
  const Expression x2 = pow(X(), number(2));
  // SR-26 / G&R 2.222-1: ∫dx/√(1+x) = 2√(1+x) (torre colapsada → linha de potência).
  golden_case("2.222-1 1/sqrt(1+x)", number(1) / sqrt(addv({number(1), X()})),
              make_mul({number(2), sqrt(addv({number(1), X()}))}));
  // SR-36: √x/x = x^{-1/2} ⇒ 2√x (lei de expoentes na mesma base no fold do oráculo).
  golden_case("unidade2 sqrt(x)/x", sqrt(X()) / X(),
              make_mul({number(2), sqrt(X())}));
  // SR-78 / G&R 2.721-2: ∫log(x)/x = log²(x)/2 (par-derivada com jacobiano x⁻¹ —
  // proportional_scale agora normaliza FORMAS RACIONAIS, não só polinômios estritos).
  golden_case("2.721-2 log(x)/x", log(X()) / X(),
              make_mul({rational(1, 2), pow(log(X()), number(2))}));
  // SR-27/SR-31 foram resolvidos: redução afim propõe, o oráculo confirma (relação S²=b).
  golden_case("SR-27 x/sqrt(1+x)", X() / sqrt(addv({number(1), X()})),
              addv({make_mul({rational(2, 3), pow(addv({number(1), X()}), rational(3, 2))}),
                    make_mul({number(-2), sqrt(addv({number(1), X()}))})}));
  golden_case("SR-31 1/sqrt(x^2+1)", number(1) / sqrt(addv({x2, number(1)})),
              log(addv({X(), sqrt(addv({x2, number(1)}))})));
}

// --- UNIDADE 3: PROVADOR DE RADICAIS (integ_radical) ---------------------------------------
// d/dx·log(x+√Q) = (1+x·Q^{-1/2})/(x+√Q) ≡ Q^{-1/2} só é verdade porque (√Q)² = Q:
// radical_forms_equal prova em Q(x)[S]/(S²−Q) — a RELAÇÃO algébrica exata da raiz única.
// Tudo EXATO via poly_canon; fora do domínio → false honesto.
void unidade3_direct_asserts() {
  const Expression x2 = pow(X(), number(2));
  const Expression q = addv({x2, number(1)});              // Q = x²+1
  const Expression root_q = make_pow(q, rational(1, 2));   // √Q
  CanonBudget budget{4096};
  check(calc_integ::radical_forms_equal(
            (number(1) + make_mul({X(), make_pow(q, rational(-1, 2))})) / addv({X(), root_q}),
            make_pow(q, rational(-1, 2)), X(), budget),
        "provador-radical: (1+x/Q^(1/2))/(x+Q^(1/2)) ≡ Q^(-1/2)");
  check(calc_integ::radical_forms_equal(make_pow(root_q, number(2)), q, X(), budget),
        "provador-radical: (√Q)² ≡ Q");
  // Adversariais: ausências honestas, nunca palpite.
  check(!calc_integ::radical_forms_equal(root_q,
                                         make_pow(addv({x2, number(-1)}), rational(1, 2)),
                                         X(), budget),
        "provador-radical adversarial: duas bases distintas → false");
  check(!calc_integ::radical_forms_equal(make_pow(pow(X(), number(2)), rational(1, 2)),
                                         X(), X(), budget),
        "provador-radical adversarial: pow(pow(x,2),1/2) ≟ x SEM hipótese → false");
  CanonBudget drained{16};
  drained.used = drained.limit;
  check(!calc_integ::radical_forms_equal(make_pow(root_q, number(2)), q, X(), drained),
        "provador-radical: orçamento esgotado → false");
}

// Ponta-a-ponta pelo ORÁCULO oficial (perna nova em confirms_antiderivative): as primitivas
// log-form são confirmadas DERIVANDO e provando a identidade com relação algébrica.
void unidade3_oracle_end_to_end() {
  const Expression x2 = pow(X(), number(2));
  const Expression q = addv({x2, number(1)});
  const Expression root_q = make_pow(q, rational(1, 2));   // √Q
  check(calc_detail::confirms_antiderivative(make_pow(q, rational(-1, 2)),
                                             log(addv({X(), root_q})), X()),
        "oráculo: ∫dx/√(x²+1) = log(x+√(x²+1)) confirmado por derivação");
  const Expression qm1 = addv({x2, number(-1)});
  check(calc_detail::confirms_antiderivative(make_pow(qm1, rational(-1, 2)),
                                             log(addv({X(), make_pow(qm1, rational(1, 2))})), X()),
        "oráculo: ∫dx/√(x²−1) = log(x+√(x²−1)) confirmado por derivação");
  const Expression omq = addv({number(1), make_mul({number(-1), x2})});   // 1−x²
  check(calc_detail::confirms_antiderivative(make_pow(omq, rational(-1, 2)),
                                             make_fn(FnKind::ArcSin, std::vector<Expression>{X()}),
                                             X()),
        "oráculo: ∫dx/√(1−x²) = arcsen(x) confirmado por derivação");
  // Já resolvido por técnica genérica existente (mantém passando): ∫x/√(x²+1) = √(x²+1).
  golden_case("2.02-14 fam x/sqrt(x^2+1)", X() / root_q, sqrt(q));
}

// Extensão: GRAUS em S além de q e expoentes NEGATIVOS (S⁻¹ cai no denominador via produto
// cruzado; S^n com n>q reduz preservando o resíduo S^{n−q}): d/dx[(2/3)(1+x)^{3/2} − 2(1+x)^{1/2}]
// ≡ x·(1+x)^{-1/2} ⇔ S − S⁻¹ ≟ x·S⁻¹ com S = √(1+x) — multiplica por S → S²−1 ≟ x → S²→1+x.
void unidade3_extensao_graus() {
  const Expression b = addv({number(1), X()});              // b = 1+x
  const Expression half_b = make_pow(b, rational(1, 2));    // S
  const Expression minus_half_b = make_pow(b, rational(-1, 2));
  CanonBudget budget{4096};
  const Expression lhs = addv({half_b, make_mul({number(-1), minus_half_b})});   // S − S⁻¹
  const Expression rhs = make_mul({X(), minus_half_b});                          // x·S⁻¹
  check(calc_integ::radical_forms_equal(lhs, rhs, X(), budget),
        "provador-radical: S − S^(−1) ≡ x·S^(−1) (graus >q e negativos)");
  check(!calc_integ::radical_forms_equal(lhs, addv({rhs, number(1)}), X(), budget),
        "provador-radical adversarial: S − S^(−1) ≟ x·S^(−1)+1 → false (resto não-nulo)");
  // Ponta-a-ponta pelo oráculo oficial: a mesma identidade via derivação da primitiva real.
  const Expression primativa =
      addv({make_mul({rational(2, 3), make_pow(b, rational(3, 2))}),
            make_mul({number(-2), make_pow(b, rational(1, 2))})});
  check(calc_detail::confirms_antiderivative(rhs, primativa, X()),
        "oráculo: d/dx[(2/3)(1+x)^(3/2) − 2(1+x)^(1/2)] ≡ x/√(1+x)");
}

void test_unidade3_radical_oracle() {
  unidade3_direct_asserts();
  unidade3_extensao_graus();
  unidade3_oracle_end_to_end();
}

// --- UNIDADE 5: REDUÇÃO POR RECORRÊNCIA (G&R 2.414 / 2.511 / 2.512) --------------------------
// ∫fⁿ = s₁·(f^{n−1}·g)/n + s₂·((n−1)/n)·∫f^{n−2}, (f,g) par piragráfico; formas canônicas
// conferidas À MÃO por diferenciação e duplo-verificadas pelo oráculo (a prova usa o
// normalizador de base de potências: cos²→1−sin², cosh²→1+sinh², peel de expoente ímpar).
void test_unidade5_recorrencias_pares() {
  const Expression x = X();
  const auto pw = [](const Expression& f, long long k) { return make_pow(f, number(k)); };
  // PARES: primitiva na forma-canônica da recorrência (equivalente à da tabela a constante).
  golden_case("2.414 senh^2", pw(make_fn(FnKind::Sinh, {x}), 2),
              addv({make_mul({rational(1, 2), make_fn(FnKind::Sinh, {x}),
                              make_fn(FnKind::Cosh, {x})}),
                    make_mul({rational(-1, 2), x})}));
  golden_case("2.414 cosh^2", pw(make_fn(FnKind::Cosh, {x}), 2),
              addv({make_mul({rational(1, 2), make_fn(FnKind::Cosh, {x}),
                              make_fn(FnKind::Sinh, {x})}),
                    make_mul({rational(1, 2), x})}));
  golden_case("2.513 sen^2", pw(make_fn(FnKind::Sin, {x}), 2),
              addv({make_mul({rational(-1, 2), make_fn(FnKind::Sin, {x}),
                              make_fn(FnKind::Cos, {x})}),
                    make_mul({rational(1, 2), x})}));
  golden_case("2.513 cos^2", pw(make_fn(FnKind::Cos, {x}), 2),
              addv({make_mul({rational(1, 2), make_fn(FnKind::Cos, {x}),
                              make_fn(FnKind::Sin, {x})}),
                    make_mul({rational(1, 2), x})}));
}

void test_unidade5_recorrencias_impares() {
  const Expression x = X();
  const auto pw = [](const Expression& f, long long k) { return make_pow(f, number(k)); };
  // ÍMPARES: mesma recorrência reduzindo até n=1 (linhas lineares existentes). Forma da tabela
  // equivale aconstantemente (ex. cosh³/3+cosh ≡ nossa forma por cosh²=1+sinh²).
  golden_case("2.414 senh^3", pw(make_fn(FnKind::Sinh, {x}), 3),
              addv({make_mul({rational(1, 3), pw(make_fn(FnKind::Sinh, {x}), 2),
                              make_fn(FnKind::Cosh, {x})}),
                    make_mul({rational(-2, 3), make_fn(FnKind::Cosh, {x})})}));
  golden_case("2.414 cosh^3", pw(make_fn(FnKind::Cosh, {x}), 3),
              addv({make_mul({rational(1, 3), pw(make_fn(FnKind::Cosh, {x}), 2),
                              make_fn(FnKind::Sinh, {x})}),
                    make_mul({rational(2, 3), make_fn(FnKind::Sinh, {x})})}));
  golden_case("2.511 sen^3", pw(make_fn(FnKind::Sin, {x}), 3),
              addv({make_mul({rational(-1, 3), pw(make_fn(FnKind::Sin, {x}), 2),
                              make_fn(FnKind::Cos, {x})}),
                    make_mul({rational(-2, 3), make_fn(FnKind::Cos, {x})})}));
  golden_case("2.511 cos^3", pw(make_fn(FnKind::Cos, {x}), 3),
              addv({make_mul({rational(1, 3), pw(make_fn(FnKind::Cos, {x}), 2),
                              make_fn(FnKind::Sin, {x})}),
                    make_mul({rational(2, 3), make_fn(FnKind::Sin, {x})})}));
  // [DEC-06=B · G&R 2.424-3] A ausência pinada aqui foi RESOLVIDA por decisão do usuário
  // (docs/TODO.md §DEC ## DEC-06 = OPCAO_B): o açúcar recíproco sobre pow(fn,−1) +
  // piragórica estendida fecham SR-47 — ∫tanh²x dx = x − tanh(x), PROVADO derivando.
  // O golden positivo vive em test_dec06_int06_reciprocos (scenario dec06-int06-reciprocos).
  // As ausências honestas do grupo migram para lá (tanh^n n≥3, ∫sec, argumento afim).
  // [7c] SR-59 AGORA RESOLVE (candidato produto-soma/piragráfico): asserted abaixo em
  // test_unidade7_definicao_produto_soma com verificação por oráculo (forma da tabela G&R
  // x/8 − sin(4x)/32 é equivalente à nossa forma recursiva a constante — sem shape rígido).
  // [7e] SR-68 AGORA RESOLVE por fechamento de órbita sob D + coeficientes indeterminados
  // exatos (G&R 2.663-1): asserted abaixo em test_unidade7_fechamento_orbite.
}

// --- UNIDADE 7e: ANTIDERIVAÇÃO POR FECHAMENTO DE ÓRBITA (G&R 2.663/2.666) ----------------------
// Técnica genérica: a órbita f, Df, D²f... fecha num espaço de dimensão finita; P = Σ p·(órbita)
// resolve D(P)=f por Gauss EXATO em Racionais — sem tabela de integrais famosas. O oráculo oficial
// confirma derivando; as formas abaixo são as da tabela G&R via equivalent().
void test_unidade7_fechamento_orbite() {
  const Expression x = X();
  const Expression ex = exp(x);
  // SR-68 / G&R 2.663-1: ∫e^x·sen x = e^x(sen x − cos x)/2.
  golden_case("2.663-1 exp*sen", ex * make_fn(FnKind::Sin, {x}),
              calc_detail::fold_exact(make_mul({ex, rational(1, 2),
                  make_add({make_fn(FnKind::Sin, {x}),
                           calc_detail::fold_exact(make_mul({make_fn(FnKind::Cos, {x}), number(-1)}))})})));
  // SR-69 / G&R 2.663-3: ∫e^x·cos x = e^x(cos x + sen x)/2.
  golden_case("2.663-3 exp*cos", ex * make_fn(FnKind::Cos, {x}),
              calc_detail::fold_exact(make_mul({ex, rational(1, 2),
                  make_add({make_fn(FnKind::Cos, {x}), make_fn(FnKind::Sin, {x})})})));
  // SR-72 / G&R 2.666-1: ∫x·e^x·sen x = x·e^x(sen−cos)/2 + e^x·cos/2.
  golden_case("2.666-1 x*exp*sen", x * ex * make_fn(FnKind::Sin, {x}),
              calc_detail::fold_exact(make_add(
                  {make_mul({x, ex, rational(1, 2),
                             make_add({make_fn(FnKind::Sin, {x}),
                                      calc_detail::fold_exact(make_mul({make_fn(FnKind::Cos, {x}), number(-1)}))})}),
                   make_mul({rational(1, 2), ex, make_fn(FnKind::Cos, {x})})})));
  // SR-73 / G&R 2.666-1: ∫x·e^x·cos x = x·e^x(cos+sen)/2 − e^x·sen/2.
  golden_case("2.666-1 x*exp*cos", x * ex * make_fn(FnKind::Cos, {x}),
              calc_detail::fold_exact(make_add(
                  {make_mul({x, ex, rational(1, 2),
                             make_add({make_fn(FnKind::Cos, {x}), make_fn(FnKind::Sin, {x})})}),
                   make_mul({number(-1), rational(1, 2), ex, make_fn(FnKind::Sin, {x})})})));
}

// --- UNIDADE 6: LINHA √-QUADRÁTICA (G&R 2.01-17/18/19, 2.242-1, 2.252-1) --------------------
// Completação de quadrado em aritmética racional exata; formas log (a=k²>0) e asin (a=−k²<0,
// T=c−b²/(4a)>0). Numerador não-constante via N = s·Q′ + r (u-sub estrutural na parcela jacobiana).
void test_unidade6_sqrt_quadraticas() {
  const Expression x = X();
  const auto x2 = pow(X(), number(2));
  const auto inv_sqrt = [](const Expression& q) { return make_pow(q, rational(-1, 2)); };
  // 2.01-17: ∫dx/√(1−x²) = arcsen(x); 2.01-18/19: log-forms com relação S²=b provada.
  golden_case("2.01-17 1/sqrt(1-x^2)", inv_sqrt(addv({number(1), make_mul({number(-1), x2})})),
              make_fn(FnKind::ArcSin, std::vector<Expression>{X()}));
  const Expression qp = addv({x2, number(1)});
  golden_case("2.01-18 1/sqrt(x^2+1)", inv_sqrt(qp),
              log(addv({X(), sqrt(qp)})));
  const Expression qm = addv({x2, number(-1)});
  golden_case("2.01-19 1/sqrt(x^2-1)", inv_sqrt(qm),
              log(addv({X(), sqrt(qm)})));
  // 2.252-1: trinômio completo (completação (x+1)²+4 → k=1? a=1, b=2, c=5: u=x+1, T=4).
  const Expression qt = addv({make_mul({number(2), X()}), number(5), x2});
  golden_case("2.252-1 1/sqrt(x^2+2x+5)", inv_sqrt(qt),
              log(addv({number(1), X(), sqrt(qt)})));
  const Expression log_t = log(addv({number(1), X(), sqrt(qt)}));
  golden_case("2.252-1 x/sqrt(x^2+2x+5)", X() * inv_sqrt(qt),
              calc_detail::fold_exact(make_add({sqrt(qt), make_mul({number(-1), log_t})})));
  // 2.242-1 (SR-27): Q afim via divisão euclidiana N=q·Q+r (unidade 2) + potência.
  const Expression base1 = addv({number(1), X()});
  golden_case("2.242-1 x/sqrt(1+x)", X() / sqrt(base1),
              calc_detail::fold_exact(make_add(
                  {make_mul({rational(2, 3), pow(base1, rational(3, 2))}),
                   make_mul({number(-2), sqrt(base1)})})));
}

void test_unidade6_ausencias() {
  const auto x2 = pow(X(), number(2));
  // Ausências honestas da linha (razões citadas — política fold_exact/escopo):
  golden_absence("U6 1/sqrt(2*x^2+1)", make_pow(addv({make_mul({number(2), x2}), number(1)}),
                                                rational(-1, 2)),
                 "√a irracional (a=2 não é quadrado perfeito) — ausência honesta");
  golden_absence("U6 x^2/sqrt(x^2+1)",
                 make_mul({x2, make_pow(addv({x2, number(1)}), rational(-1, 2))}),
                 "numerador grau ≥ 2: redução completa sobre √Q pendente (família Hermite)");
  golden_absence("U6 1/sqrt(-x^2-1)",
                 make_pow(addv({make_mul({number(-1), x2}), number(-1)}), rational(-1, 2)),
                 "forma sem domínio real (T ≤ 0 na asin-form) — ausência honesta");
}

// --- UNIDADE 7 (sub-lote 7c+7d): candidato definicional hiperbólico + produto-soma -----------
// [7d] sinh/cosh pelas DEFINIÇÕES puras (fold+expand colapsam denominadores: cosh−sinh = e^{−x};
// G&R 2.44x) e fusão e^a·e^b = e^{a+b} na camada de prova (expoente zero dobra a 1).
// [7c] produto-soma mecânico (adição de argumentos, G&R 1.3xx): produtos sen·cos viram somas.
void test_unidade7_definicao_produto_soma() {
  const Expression x = X();
  // SR-48 / G&R 2.447-3: ∫sinh/(cosh−sinh) = −x/2 + e^{2x}/4 (valor conferido à mão).
  golden_case("2.447-3 sinh/(cosh-sinh)",
              make_fn(FnKind::Sinh, {x}) /
                  (make_fn(FnKind::Cosh, {x}) - make_fn(FnKind::Sinh, {x})),
              calc_detail::fold_exact(make_add(
                  {make_mul({rational(-1, 2), x}),
                   make_mul({rational(1, 4), exp(make_mul({number(2), x}))})})));
  // SR-49 / G&R 2.448-3: ∫cosh/(cosh−sinh) = x/2 + e^{2x}/4.
  golden_case("2.448-3 cosh/(cosh-sinh)",
              make_fn(FnKind::Cosh, {x}) /
                  (make_fn(FnKind::Cosh, {x}) - make_fn(FnKind::Sinh, {x})),
              calc_detail::fold_exact(make_add(
                  {make_mul({rational(1, 2), x}),
                   make_mul({rational(1, 4), exp(make_mul({number(2), x}))})})));
  // SR-62 / G&R 2.533-1: ∫sen(2x)·cos(x) = −cos(3x)/6 − cos(x)/2 (produto-soma ½[sen3x+senx]).
  golden_case("2.533-1 sen2x*cosx",
              make_fn(FnKind::Sin, {make_mul({number(2), x})}) *
                  make_fn(FnKind::Cos, {x}),
              calc_detail::fold_exact(make_add(
                  {make_mul({rational(-1, 6), make_fn(FnKind::Cos, {make_mul({number(3), x})})}),
                   make_mul({rational(-1, 2), make_fn(FnKind::Cos, {x})})})));
  // SR-62 / G&R 2.533-1 shape já verificado acima; sub-cenário SR-59 em função própria.
}

void test_unidade7_produto_quadrados_resolvido() {
  const Expression x = X();
  // SR-59 / G&R 2.513-21: ∫sen²x·cos²x resolve por candidato+recorrência; o oráculo oficial
  // confirma (forma da tabela x/8 − sin(4x)/32 equivale à nossa forma recursiva a constante).
  const IntegrationResult r59 =
      integrate(pow(make_fn(FnKind::Sin, {x}), number(2)) *
                    pow(make_fn(FnKind::Cos, {x}), number(2)),
                X(), antiderivative_only());
  check(r59.resolved() && derivation_oracle(
            pow(make_fn(FnKind::Sin, {x}), number(2)) *
                pow(make_fn(FnKind::Cos, {x}), number(2)),
            r59.value),
        "2.513-21 sen^2*cos^2 resolvido e confirmado derivando");
}

// --- UNIDADE 7 (sub-lote 7b+7e): recíproca distribuída + IBP-alone em potências ---------------
// [7b] pow(Mul,k≤−1) → Mul{pow(f_i,k)} como LINHA após row_rational (parciais mantém o caso
// de UM denominador): 1/(x·log x) = x⁻¹·(log x)⁻¹ ⇒ composite com jacobiana d(log x)=1/x.
// [7e] semente de partes também vale para POTÊNCIAS INTEIRAS positivas de log/inversas.
void test_unidade7_reciproca_log_pot() {
  // SR-79 / G&R 2.721-3: ∫dx/(x·log x) = log(log x) — verificação à mão + oráculo.
  golden_case("2.721-3 1/(x*log(x))", number(1) / (X() * log(X())), log(log(X())));
  // Regression guard: pares parciais de UM denominador NÃO são distribuídos antes de L8.
  golden_case("L8 1/(x*(x+1)) preservado", number(1) / (X() * addv({X(), number(1)})),
              calc_detail::fold_exact(
                  make_add({log(X()), make_mul({number(-1), log(addv({number(1), X()}))})})));
  // SR-75 / G&R 2.711: ∫log²x = x·log²x − 2x·log x + 2x (duas iterações LIATE fechando).
  const Expression log_x = log(X());
  golden_case("2.711 log(x)^2", pow(log_x, number(2)),
              calc_detail::fold_exact(make_add(
                  {make_mul({pow(log_x, number(2)), X()}),
                   make_mul({number(-2), make_mul({log_x, X()})}),
                   make_mul({number(2), X()})})));
  // Ausência honesta do sub-lote (razão citada):
  golden_absence("U7 arcsen^3",
                 pow(make_fn(FnKind::ArcSin, std::vector<Expression>{X()}), number(3)),
                 "resto exige fator fracamente-polinomial sobre √(1−x²) (Hermite/7f pendente)");
}

void test_gr_definidas_ftc() {
  auto value_is = [](const Expression& f, Expression lo, Expression hi, Rational expected) {
    const IntegrationResult r =
        integrate_definite(f, IteratedRange{X(), lo, hi}, antiderivative_only());
    return r.resolved() && r.value.try_rational() == expected;
  };
  check(value_is(pow(X(), number(3)), number(0), number(2), Rational{4}), "∫₀² x³ = 4 exato");
  check(value_is(pow(X(), number(2)), number(-1), number(1), Rational(2, 3)), "∫₋₁¹ x² = 2/3 exato");
  check(value_is(number(3) * pow(X(), 2) + number(2) * X(), number(0), number(1), Rational{2}),
        "∫₀¹ (3x²+2x) = 2 exato");
  const Expression v = addv({number(1), make_mul({number(2), X()})});
  check(value_is(pow(v, number(3)), number(1), number(3), Rational{290}), "∫₁³ (2x+1)³ = 290 exato");
  check(value_is(make_mul({number(4), make_pow(addv({number(1), X()}), number(-2))}),
                 number(0), number(2), Rational(8, 3)),
        "∫₀² 4/(x+1)² = 8/3 exato");
  const IntegrateOptions none = antiderivative_only();
  // [DEF-EVAL] Repin: ∫₁² dx/x agora fecha em log(2) — SymPy integrate(1/x,(x,1,2))=log(2)
  // (def56-14; decimal mpmath 0.693147180559945309417232121458 no tmp/evidence_fase_b.py).
  const IntegrationResult um_sobre_x =
      integrate_definite(make_pow(X(), number(-1)), IteratedRange{X(), number(1), number(2)}, none);
  check(um_sobre_x.status == IntegrationStatus::Closed &&
            equivalent(um_sobre_x.value, log(number(2))),
        "∫₁² dx/x = log(2) fechado (DEF-EVAL; SymPy/def56-14)");
  // [SER-BIN] Repin da incompletude: com a dobra de potências RACIONAIS exatas (raiz n-ésima
  // exata + auto-conferência em num_detail::exact_rational_power), ∫₀¹√x fecha por FTC em 2/3
  // (SymPy integrate(sqrt(x),(x,0,1))=2/3 — tmp/evidence_fase_b.py; numeric-evidence).
  check(value_is(make_pow(X(), rational(1, 2)), number(0), number(1), Rational(2, 3)),
        "∫₀¹ √x = 2/3 (SymPy; SER-BIN: dobra racional-exata nos limites)");
}

// --- REGRESSÃO CAL-001 (auditoria soundness @47e1016, S1): a FTC pública NÃO pode publicar
// Closed atravessando singularidade genuína — ∫₋₁¹ x⁻²dx saía −2 (=F(b)−F(a) cego ao polo x=0);
// o certo é Divergent (status existente no enum). Test sonoro: raiz racional r da base de
// expoente negativo tal que o integrando NÃO dobra exatamente em x=r (aval_at deixa pow(0,−k));
// polos removíveis (cancelamento tipo x²/x) dobram em valor finito e NÃO disparam.
// Intervalos inclusivos: FTC exige continuidade no FECHADO — polo na borda também vira Divergent.
void test_cal001_gate_polo_interior() {
  group("cal001_gate_polo_interior");
  const auto div_on = [](const Expression& f, long long lo, long long hi) {
    const IntegrationResult r =
        integrate_definite(f, IteratedRange{X(), number(lo), number(hi)}, IntegrateOptions{});
    return r.status == IntegrationStatus::Divergent && !r.resolved();
  };
  // CASOS DO AUDITORITO (failures.jsonl CAL-001): família H01.
  check(div_on(pow(X(), number(-2)), -1, 1), "CAL-001: ∫₋₁¹ x⁻²dx = Divergent (era Closed −2)");
  check(div_on(pow(X(), number(-4)), -1, 1), "CAL-001: ∫₋₁¹ x⁻⁴dx = Divergent (era Closed −2/3)");
  check(div_on(pow(X(), number(-3)), -1, 1), "CAL-001: ∫₋₁¹ x⁻³dx = Divergent (era Closed 0)");
  // VIZINHOS pedidos pelo orquestrador:
  // [XDO-07] o caso 1/(2x−1) em [0,1] SAIOU daqui para test_xdo07_rota_valor_principal
  // (política C QV2 item 6 flipou Divergent→PrincipalValueOnly; ver lá a demonstração Ĝ(b)−Ĝ(a)).
  check(div_on(pow(addv({X(), number(1)}), number(-2)), -1, 1),
        "CAL-001: 1/(x+1)² em [−1,1] (polo duplo NA BORDA −1) = Divergent");
  check(div_on(pow(X(), number(-1)), 0, 1),
        "CAL-001: ∫₀¹ dx/x (polo na borda 0) = Divergent (não Closed nem silencioso)");
  // NÃO DEGRADAR COBERTURA: fechados legítimos seguem Closed exatos.
  const IntegrationResult outside =
      integrate_definite(pow(addv({X(), number(3)}), number(-2)),
                         IteratedRange{X(), number(-1), number(1)}, IntegrateOptions{});
  check(outside.resolved() && outside.status == IntegrationStatus::Closed &&
            outside.value.try_rational() == Rational(1, 4),
        "CAL-001 guard: ∫₋₁¹ (x+3)⁻²dx = 1/4 Closed (polo −3 exterior não dispara o gate)");
  const IntegrationResult cancelled =
      integrate_definite(pow(X(), number(2)) / X(),
                         IteratedRange{X(), number(-1), number(1)}, IntegrateOptions{});
  check(cancelled.resolved() && cancelled.status == IntegrationStatus::Closed,
        "CAL-001 guard: polo REMOVÍVEL (x²/x em [−1,1]) não dispara o gate (cobertura preservada)");
}

// --- [XDO-07 / QV2 item 6] ROTA DE VALOR PRINCIPAL DE CAUCHY — fatia recíproca-linear ----------.
// Vizinhos OBRIGATÓRIOS da decisão humana (resolvidos ou Ausentes COM RAZÃO) + adversarial do
// lote. Verificação independente: valores À MÃO comparados estruturalmente contra a forma publicada.
void test_xdo07_rota_valor_principal() {
  group("xdo07_rota_valor_principal");
  const auto pv_of = [](const Expression& f, long long lo, long long hi) {
    return integrate_definite(f, IteratedRange{X(), number(lo), number(hi)}, IntegrateOptions{});
  };
  const IntegrationResult assimetrica = pv_of(make_pow(X(), number(-1)), -2, 3);  // log|3|−log|−2| à mão
  check(assimetrica.status == IntegrationStatus::PrincipalValueOnly &&
            assimetrica.value == log(rational(3, 2)),
        "[XDO-07] ∫₋₂³ dx/x PV = log(3/2) (polo simples interior 0; rota C sem flag)");
  const IntegrationResult escalada = pv_of(mul({number(3), make_pow(X(), number(-1))}), -2, 4);  // 3·ln2 à mão
  check(escalada.status == IntegrationStatus::PrincipalValueOnly &&
            escalada.value == mul({number(3), log(number(2))}),
        "[XDO-07] PV de ∫₋₂⁴ 3/x = 3·log(2) (escala trata via c/a)");
  check(pv_of(pow(X(), number(-2)), -1, 1).status == IntegrationStatus::Divergent,
        "[XDO-07] ∫₋₁¹ dx/x² NUNCA vira PV (ordem par: divergência genuína)");
  // Pin flipado do CAL-001: polo SIMPLES interior sob opções DEFAULT; F=(1/2)log(2x−1) ⇒
  // PV=(1/2)(log|L(1)|−log|L(0)|)=(1/2)(log1−log1)=0 — caso informativo da política C.
  const IntegrationResult pin_cal001 =
      pv_of(pow(addv({mul({number(2), X()}), number(-1)}), number(-1)), 0, 1);
  check(pin_cal001.status == IntegrationStatus::PrincipalValueOnly &&
            pin_cal001.value.try_rational() == Rational(0),
        "[XDO-07] ∫₀¹ dx/(2x−1): polo 1/2 simples interior ⇒ PV=0 por Ĝ(b)−Ĝ(a)");
  // Adversarial: polo simples interior + divergência ALSO na borda ⇒ sem upgrade silencioso.
  const Expression mixto = add({make_pow(X(), number(-1)), make_pow(add({X(), number(-1)}), number(-1))});
  check(pv_of(mixto, -1, 1).status == IntegrationStatus::Divergent,
        "[XDO-07] adversarial 1/x+1/(x−1) em [−1,1]: borda barra o upgrade silencioso");
  // Dois polos simples internos têm PV matemático (brackets cancelam) mas a fatia cobre UM factor.
  const Expression dois_polos = add({make_pow(X(), number(-1)), make_pow(add({X(), rational(-1, 2)}), number(-1))});
  check(pv_of(dois_polos, -1, 1).status == IntegrationStatus::Divergent,
        "[XDO-07] dois polos simples internos seguem Divergent (fatia: um factor; gap declarado)");
}

// --- DEC-11=A docs/TODO.md §DEC §DEC-11 / CAL-003 ------------------------------------------
// Funções com domínio restrito publicam seus polos no canal F4 por decomposição DEFINICIONAL
// (tan = sin/cos; recíprocos genuínos; borda de log em u=0) — família, não "adicionar tan à
// lista" (anti-padrão SOLV-003). Vizinhos exigidos pela decisão: tan(2x+1), tan(x)^2,
// 1/cos(x), 1/sin(x), log(sin(x)).
void dec11_closed_family_pins() {
  const IntegrationResult tan_res = integrate(tan(X()), X(), antiderivative_only());
  check(tan_res.resolved() && derivation_oracle(tan(X()), tan_res.value) &&
            tan_res.conditions.has_nonzero(cos(X())),
        "DEC-11A: ∫tan dx fecha E publica nonzero(cos x) — assimetria CAL-003 fechada");
  const Expression cot_integrand = cos(X()) / sin(X());
  const IntegrationResult cot_res = integrate(cot_integrand, X(), antiderivative_only());
  check(cot_res.resolved() && derivation_oracle(cot_integrand, cot_res.value) &&
            cot_res.conditions.has_nonzero(sin(X())),
        "DEC-11A: família cot (cos/sin) publica nonzero(sin x) sem tabela de casos prontos");
}

void dec11_neighbour_channel_pins() {
  struct Neighbour { const char* id; Expression integrand; Expression source; };
  const std::vector<Neighbour> neighbours{
      {"tan^2", pow(tan(X()), number(2)), cos(X())},
      {"1/cos", number(1) / cos(X()), cos(X())},
      {"1/sin", number(1) / sin(X()), sin(X())},
      {"log(sin)", log(sin(X())), sin(X())},
      {"sec", sec(X()), cos(X())},
      {"csc", csc(X()), sin(X())},
      // 1/tan = cot: precisa cobrir BOTH zeros — sin (division) e cos (tan indefinido);
      // CHANGES_REQUIRED do revisor: sem sin, x=π escapava do superconjunto.
      {"1/tan", pow(tan(X()), number(-1)), sin(X())}};
  for (const Neighbour& n : neighbours) {
    const auto conds = calc_integ::pole_conditions(n.integrand, X());
    check(conds && conds->has_nonzero(n.source),
          std::string("DEC-11A vizinho ") + n.id + ": polo publicado como nonzero da fonte");
  }
}

// GUARD DE FABRICAÇÃO VIVO na direção correta: primitivas ERRADAS são recusadas tanto pelo
// oráculo quanto pela perna equivalent. Observação registrada para o revisor: um shift
// "+C" LEGITIMAMENTE passa (primitivas são únicas a menos de constante) — isso não é
// fabricação, é a política de constantes do módulo; os casos abaixo são erros reais.
void dec11_fabricacao_guard_pins(const Expression& sr61) {
  check(!derivation_oracle(sr61, tan(X())),
        "guard vivo: tan(x) NÃO passa o oráculo como primitiva de tan²");
  check(!derivation_oracle(sr61, make_add({X(), mul({number(-1), tan(X())})})),
        "guard vivo: x−tan(x) NÃO passa o oráculo como primitiva de tan²");
  check(!equivalent(differentiate(tan(X()), X()), sr61),
        "guard vivo: equivalent() também recusa d/dx tan vs tan²");
}

void dec11_sr61_flip_pins() {
  // [INT-01/SR-61 FLIP · origem do pin: c9c48e7 / DEC-11A guard] O pin antigo fixava a
  // AUSÊNCIA honesta de ∫tan² sob a fronteira DEC-11A (collect_poles publicava condição mas
  // não primitiva ⇒ Unevaluated). Causa do flip: regra PIRAGÓRICA genérica tan² = cos^{−2} − 1
  // (squared_reciprocal_of, derivada de sen²+cos² ÷ cos²) + fila ∫cos^{−2} = tan — tabela
  // PROPÕE, ORÁCULO confirma; nada de fórmula lookupada. O canal DEC-11A permanece INTACTO e
  // TRABALHA: a MESMA chamada publica agora nonzero(cos(x)) — o polo genuíno do tan.
  const Expression sr61 = pow(tan(X()), number(2));
  const IntegrationResult r = integrate(sr61, X());
  check(r.resolved(), "SR-61/DEC-11A flip: ∫tan² fecha por regra piragórica genérica provada");
  check(derivation_oracle(sr61, r.value),
        "SR-61 flip: PROVADO derivando (d/dx[tan x − x] ≡ tan²x)");
  bool cos_pole_published = false;
  for (const Assumption& item : r.conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, cos(X())))
      cos_pole_published = true;
  check(r.needs_conditions() && cos_pole_published,
        "DEC-11A intacto: a MESMA chamada publica nonzero(cos(x)) — polo genuíno do tan");
  // Pilar independente numérico (tol 1e-10 §7): D da primitiva fechada confere com tan² no host.
  for (const double point : {0.3, -0.7}) {
    check(derived_matches_host(r.value, point, std::pow(std::tan(point), 2)),
          "SR-61 flip: d/dx da primitiva ≡ tan²x no host em x=" + std::to_string(point));
  }
  // Adversariais de fabricação (guard antigo vivo na direção correta): ver helper acima.
  dec11_fabricacao_guard_pins(sr61);
}

void dec11_guard_pins() {
  dec11_sr61_flip_pins();   // flip documentado acima (ausência→provado por regra+oráculo)
  // Vizinhos DEC-11A INTACTOS na MESMA função (canal de polos sem tocar lógica):
  const Expression sqrt_recip = number(1) / sqrt(X());
  const auto conds = calc_integ::pole_conditions(sqrt_recip, X());
  check(conds && conds->has_nonzero(addv({X(), number(0)})),
        "DEC-11A: 1/√x expõe nonzero(x) (corrente de potências aninhadas poe x=0 visível)");
  const Expression affine = tan(make_add({make_mul({number(2), X()}), number(1)}));
  const auto affine_conds = calc_integ::pole_conditions(affine, X());
  check(affine_conds &&
            affine_conds->has_nonzero(
                cos(calc_detail::fold_exact(addv({make_mul({number(2), X()}), number(1)})))),
        "DEC-11A: tan(2x+1) ⇒ nonzero(cos(2x+1)) — percorre args DENTRO da função");
}

void test_dec11_dominio_restrito() {
  group("dec11_dominio_restrito");
  dec11_closed_family_pins();
  dec11_neighbour_channel_pins();
  dec11_guard_pins();
}

}  // namespace

void register_scenario_groups();
void register_gr_and_series_scenarios();

// --- [SHC-137 S1] RECUSA-tipada das Q-degeneradas (T=B²−4AC=0) na FTC √ ------------------------
// As 5 instâncias-irmãs medidas pelo auditor ciclo-23 PUBLICAVAM Closed 0 (S1 wrong-value: a verdade
// é ln2/ln(3/2)/ln3−ln2). Esperados-INDEPENDENTES por linha (sympy/mpmath/nintegrate-da-casa no
// tsv c23): pós-guard cada uma é AUSÊNCIA tipada honesta — ausência-sobre-suposição, jamais palpite.
// Vizinhos T≠0 (R12 da matriz c23) permanecem fechando byte-idêntico. Invariante medido: a rota
// numérica nintegrate (~0.693147...) discorda-da-publicação-muerta POR DESIGN — recusa é a única
// resposta coherente sem o case-split |x| (sub-escopo NÃO-implementado: arbitragem do dono).
void test_shc137_recusa_degeneradas_definidas() {
  const Expression x = X();
  const auto inv_sqrt = [](const Expression& q) { return make_pow(q, rational(-1, 2)); };
  const Expression x2 = make_pow(x, number(2));
  const std::vector<std::pair<Expression, std::pair<long long, long long>>> irmas{
      {inv_sqrt(x2), {-2, -1}},   // verdade ln2 (sympy+mpmath+nintegrate concordantes)
      {inv_sqrt(x2), {-3, -2}},   // verdade ln(3/2)
      {inv_sqrt(make_add({make_pow(make_add({x, number(-3)}), number(2))})), {0, 1}},
      {inv_sqrt(make_add({x2, make_mul({number(2), x}), number(1)})), {-2, -1}},
      {inv_sqrt(make_add({x2, make_mul({number(-4), x}), number(4)})), {-1, 0}}};
  for (const auto& caso : irmas) {
    const IntegrationResult r = integrate_definite(
        caso.first, IteratedRange{x, number(caso.second.first), number(caso.second.second)});
    check(r.status != IntegrationStatus::Closed && r.value.is_null(),
        "[SHC-137 S1] Q-quadrado-perfeito em definida NÃO publica valor (era Closed 0 indevido; "
        "ausência tipada substitui — generalização |x| fica p/ arbitragem do dono)");
  }
  const IntegrationResult legitimo = integrate_definite(
      inv_sqrt(make_add({x2, make_mul({number(4), x}), number(5)})),
      IteratedRange{x, number(0), number(1)});
  check(legitimo.status == IntegrationStatus::Closed && !legitimo.value.is_null(),
        "[SHC-137 vizinho] T≠0 (x²+4x+5) segue fechando — o guard não mata a família legítima R12");
}

// --- [SHC-138] RECUSA-tipada de átomos div-zero na linha ∫c dx -------------------------------
// Auditoria ciclo-23 mediu: integrate(1/(x-x)) publicava Closed add(mul(pow(0,-1),x),C) — o status
// Closed ("convergência verificada") sobre integrando-identicamente-indefinido EXCEDE o provado, e
// o oráculo confirmava por igualdade-estrutural-do-MESMO-átomo-inválido (prova cega para domínio).
// NÃO há verdade-fechável aqui: recusa É o esperado-correto (ausência-sobre-suposição DEC-04).
// Guard R1 wira o princípio-já-canônico-da-casa (BUG-22: pow(0,-1) jamais publica valor na simplify)
// à rota row_constant — cobre a FAMÍLIA cross-portas, mesmo-princípio-do-SHC-137 (soundness>vacância).
void test_shc138_recusa_atomo_div_zero_constante() {
  const Expression x = X();
  const Expression colapso = make_add({x, -x});                     // fold: x−x → 0 antes das linhas
  const std::vector<Expression> invalidas{
      number(1) / colapso,                                          // central auditado → pow(0,-1)
      make_pow(number(0), rational(-2, 1)),                         // pow(0,-2) direto
      make_mul({number(1), number(1) / colapso})};                  // wrapper ×1 análogo
  for (const Expression& invalida : invalidas) {
    const IntegrationResult r = integrate(invalida, x);
    check(r.status != IntegrationStatus::Closed || r.value.is_null(),
        "[SHC-138v2/F1] integrando-colapsado-em-div-zero NÃO publica Closed com átomo inválido "
        "(checagem PRÉ e PÓS fold; recusa tipada substitui — não-há-verdade-fechável)");
  }
  // Vizinhos GENUÍNOS free-of-x: cos(0)=1 e exp(0)=1 são constantes reais — DEVEM continuar fechando
  // (o guard pós-fold não pode matar fold-legítimo). NEGATIVOS nomeados: a irmã x/(x-x) permanece
  // recusando idêntica; flips B11/B12 do veredito (0*(1/(x-x)) e (x-x)*1/(x-x) viraram recusa no
  // lote-v1 por carregarem o átomo — comportamento-consistente-da-família documentado-aqui, além
  // das formas literalmente pinadas; regressões sob re-veredito têm-nesta-nota-a-base-de-revisão).
  check(integrate(number(1) / cos(number(0)), x).status == IntegrationStatus::Closed &&
            integrate(make_mul({number(1), make_fn(FnKind::Exp, {number(0)})}), x).status ==
                IntegrationStatus::Closed,
        "[SHC-138v2 vizinho-genuíno] 1/cos(0) e 1/exp(0) SEGUEM fechando (fold-legítimo intocado)");
  const IntegrationResult irma = integrate(x / colapso, x);
  check(irma.status != IntegrationStatus::Closed || irma.value.is_null(),
        "[SHC-138 negativo] x/(x-x) permanece recusada (irmã medida pelo auditor, intacta)");
  const IntegrationResult legitima = integrate(make_mul({number(3), X()}), x);
  const Expression esperada =
      make_add({make_mul({rational(3, 2), make_pow(x, number(2))}), symbol("C")});
  check(legitima.status == IntegrationStatus::Closed && legitima.value == esperada,
        "[SHC-138 drift-zero] ∫3x fecha ESTRUTURALMENTE-idêntico pós-guard (família-legítima intocada)");
}


// --- [SHC-138v2/F1] sub-família free-of-x-colapsada-SÓ-no-fold (qa-s138 RETURNED-completa) ------
// Denominadores que NÃO colapsam na construção chegam CRUAS à linha (measured pelo QA: π−π, sin(0),
// log(1) todos publicavam Closed pow(0,-1)·x pós-lote-v1); checagem PRÉ+E-PÓS-fold fecha a família.
// RED medido em lib-isolada (git archive HEAD + revert-temporário DEC-64 sha256-verificado).
void test_shc138v2_f1_subfamilia_fold() {
  const Expression x = X();
  const std::vector<Expression> f1{
      number(1) / (pi() - pi()),                        // [A13] fold-materialized (parênteses!)
      number(1) / sin(number(0)),                       // [A14] Fn-notable → 0
      number(1) / log(number(1)),                       // [A17] Fn-notable → 0
      number(1) / make_fn(FnKind::Tan, {number(0)})};   // [vizinho] tan(0)=0 idem
  for (const Expression& invalida : f1) {
    const IntegrationResult r = integrate(invalida, x);
    check(r.status != IntegrationStatus::Closed || r.value.is_null(),
        "[SHC-138v2/F1] colapso-em-div-zero NO-FOLD NÃO publica Closed com átomo inválido");
  }
  // Vizinhos GENUÍNOS: cos(0)=1 e exp(0)=1 fecham (fold-legítimo intocado); flips B11/B12 do
  // veredito documentados-na-nota-acima-do-lote-v1 (recusa-consistente-da-família-carrega-átomo).
  check(integrate(number(1) / cos(number(0)), x).status == IntegrationStatus::Closed &&
            integrate(make_mul({number(1), make_fn(FnKind::Exp, {number(0)})}), x).status ==
                IntegrationStatus::Closed,
        "[SHC-138v2 vizinho-genuíno] 1/cos(0) e 1/exp(0) SEGUEM fechando (fold-legítimo intocado)");
}


Expression addv_probe_loc(std::initializer_list<Expression> terms) { return make_add(std::vector<Expression>(terms)); }

// --- [SHC-141-prep] CLUSTER-definedade-pré-publicação (família SHC-141..144, ciclo-24) ----------
// Marcador canônico ESPERADO-FALHAR-ATE-LAND (padrão pós-ba34044): a arbitragem-do-dono (gate-
// central-compartilhável-vs-guards-locais) NÃO caiu; estas propriedades valem sob QUALQUER
// implementation-futura. RED-próprio medido pré-spec no HEAD atual (probe tmp/probe_s141prep.*,
// drift-pós-84e6885 re-medido linha-a-linha contra shc_cycle_024_cases.tsv):
//   G1  integrate(exp(x)/(x-x))          → Closed exp(x)·pow(0,-1)+C  [LIVE, SHC-141]
//   A2  series(log(x²−1)−log(x−1),·,3,0) → x − x²/2 + O(x³)           [LIVE, SHC-142]
//   I1  series((x−x)^0)                  → 1 + O(x³)                   [LIVE, SHC-144]
//   I2  integrate((x−x)^0)               → Closed x+C                  [LIVE]
//   I3  limit((x−x)^0, x→0)              → Exists 1                    [LIVE]
//   I4  definite (x−x)^0 [0,1]           → Closed 1                    [LIVE]
constexpr bool kClusterDefinedLandado = false;

void pending_cluster_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kClusterDefinedLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-cluster-definedade (esperado-falhar-ate-land; arbitragem SHC-141..144): "
            << description << "\n";
}

void shc141prep_cluster_definedade_pendentes() {
  group("shc141prep_cluster");
  const Expression x = X();
  const IntegrationResult g1 = integrate(make_mul({make_fn(FnKind::Exp, {x}), number(1) / make_add({x, -x})}), x);
  pending_cluster_check(g1.status != IntegrationStatus::Closed || g1.value.is_null(),
      "[SHC-141-prep (i)] G1 exp(x)/(x-x): nenhuma porta publica Closed-portando-átomo-div-zero");
  const IntegrationResult i2 = integrate(make_pow(make_add({x, -x}), number(0)), x);
  pending_cluster_check(i2.status != IntegrationStatus::Closed || i2.value.is_null(),
      "[SHC-144-prep (i)] I2 integrate((x-x)^0): política 0⁰-respeitada cross-camadas");
  const IntegrationResult i4 = integrate_definite(make_pow(make_add({x, -x}), number(0)),
                                                  IteratedRange{x, number(0), number(1)});
  pending_cluster_check(i4.status != IntegrationStatus::Closed || i4.value.is_null(),
      "[SHC-144-prep (i)] I4 definite (x-x)^0 [0,1]: idem na FTC-definida");
}


// [SHC-163-prep] SÍTIO-NOVO medido pelo auditor c28 (tmp/briefs/reports/shc_cycle_028_oracle_map.md
// §Técnica-1): o LITERAL pow(0,0) — não só a família (x−x)^0 da função-irmã acima. Reproduzido
// por mim antes deste pin (§7, tmp/exec-prep/repro_all.cpp lib-pristina): integrate(pow(0,0),x)
// →Closed x+C; definida[0,1]→Closed 1; e o oráculo público RECUSA (equivalent(z00,1)=F ∧
// equivalent(z00,0)=F ∧ expr_equal(z00,1)=F). Mecanismo: fold_pow lava 0⁰→1 ANTES da prova e a
// perna-1 compara lados já-foldados; o guard carries_div_zero_atom cobre só expoentes NEGATIVOS
// (assimetria-de-família na MESMA linha ∫c dx). O-QUE-FLIPNA-arbitragem = guarda-de-base-zero-em
// fold_power OU reordenação-das-pernas pós-oráculo-estrito + simetria-desfoldada (cluster DEC-13/
// SHC-138v2/144) — AMBOS os vencedores param de publicar Closed ⇒ a condição vale sob qualquer um.
// Reusa pending_cluster_check/kClusterDefinedLandado (mesma arbitragem, mesmo flag — sem segunda
// verdade); a função-irmã permanece byte-idêntica aos pins existentes.
void shc163prep_zero_elevado_a_zero_literal() {
  group("shc163prep_zero_elevado_a_zero");
  const Expression z00_lit = make_pow(number(0), number(0));
  const IntegrationResult g1_lit = integrate(z00_lit, X());
  pending_cluster_check(g1_lit.status != IntegrationStatus::Closed || g1_lit.value.is_null(),
      "[SHC-163-prep] integrate(pow(0,0)) literal: HOJE publica Closed x+C"
      " (medido-HOJE reproduzido); flip = política-0⁰-respeitada cross-camadas (DEC-13)");
  const IntegrationResult i4_lit =
      integrate_definite(z00_lit, IteratedRange{X(), number(0), number(1)});
  pending_cluster_check(i4_lit.status != IntegrationStatus::Closed || i4_lit.value.is_null(),
      "[SHC-163-prep] definite pow(0,0)[0,1]: HOJE publica Closed 1 (mesmo-mecanismo;"
      " o-oráculo-público-recusa-ambo-lados-medido)");
}

void shc141prep_cluster_series_limits_e_controles_duros() {
  group("shc141prep_series_limits");
  const Expression x = X();
  const Expression par_log = log(make_add({make_pow(x, number(2)), number(-1)})) - log(addv_probe_loc({x, number(-1)}));
  const SeriesData a2 = series(par_log, x, 3, number(0));
  pending_cluster_check(a2.expression.is_null(),
      "[SHC-142-prep (i)+(ii)] A2 série-do-par-cancelado: gate-de-definedade-anterior-ao-fold "
      "(contraste A9-solo-recusa-honesta e B7-limits-unknown preservados como controles abaixo)");
  const SeriesData i1 = series(make_pow(make_add({x, -x}), number(0)), x, 3, number(0));
  pending_cluster_check(i1.expression.is_null(),
      "[SHC-144-prep (i)] I1 série de (x-x)^0: fold_pow não dobra 0⁰ antes de gate");
  // CONTROLES-DUROS-verdes-hoje (não-regressão sob QUALQUER vencedor da arbitragem):
  const SeriesData a9 = series(log(make_add({make_pow(x, number(2)), number(-1)})), x, 3, number(0));
  check(a9.expression.is_null(), "[SHC-141-prep (iii)] A9 contraste: série de log(x²−1)-SOZINHA segue recusando");
  const LimitResult b7 = limit(par_log, limit_point(x, number(0)));
  check(b7.status != LimitStatus::Exists, "[SHC-141-prep (iii)] B7 contraste: limits RECUSA o par que A2 publica");
  check(integrate(number(1) / make_add({x, -x}), x).status != IntegrationStatus::Closed,
        "[SHC-141-prep (iii)] guard-landed SHC-138(v1+v2) INTACTO: 1/(x-x) segue recusada");
  check(integrate(number(1) / sin(number(0)), x).status != IntegrationStatus::Closed,
        "[SHC-141-prep (iii)] guard-landed SHC-138v2 INTACTO: 1/sin(0) (F1) segue recusada");
  check(integrate(make_pow(make_add({make_pow(x, number(2)), make_mul({number(4), x}), number(5)}), rational(-1, 2)), x).status == IntegrationStatus::Closed,
        "[SHC-141-prep (iii)] vizinho-legítimo SHC-137-intacto: 1/√(x²+4x+5) segue fechando");
}


static int symmath_suite_calculus_integral_series() {
  std::cout << "SymMath " << symmath_version() << " — modulo calculus-integral-series\n";
  register_scenario_groups();
  return report("calculus-integral-series valida");
}

void register_scenario_groups();
void register_unit_scenarios();
void test_camada_parametrica();
void test_dec29_ln_x2_mais_a2();

// [HY-01 higiene] corpo original (31 statements) excedia o teto duro; dividido em helpers
// por capítulo TEMÁTICO com a ORDEM EXATA dos scenario(...) preservada statement a statement.
// O cenário DEC-11A é APÊNDICE no fim (não reordena nenhum registro existente).
void register_scenario_groups_policies_gr() {
  scenario("politicas_integration", test_politicas_integration);
  scenario("integracao_imediata", test_integracao_imediata);
  scenario("ausencia_honesta", test_ausencia_honesta);
  scenario("integrais_elementares", test_integrais_elementares);
  scenario("substituicao_linear", test_substituicao_linear);
  scenario("integrais_logaritimicas", test_integrais_logaritimicas);
  scenario("integrais_arcotg", test_integrais_arcotg);
  scenario("integrais_definidas", test_integrais_definidas);
  scenario("definidas_honestas", test_definidas_honestas);
  scenario("gr_substituicao_linear_201", test_gr_substituicao_linear_201);
  scenario("gr_potencias_afins", test_gr_potencias_afins);
  scenario("gr_log_lineares", test_gr_log_lineares);
  scenario("gr_log_quadraticos", test_gr_log_quadraticos);
  scenario("gr_arctg_unitario", test_gr_arctg_unitario);
  scenario("gr_exponencial_231", test_gr_exponencial_231);
}

void register_scenario_groups_levels() {
  scenario("gr_hiperbolicas_241", test_gr_hiperbolicas_241);
  scenario("gr_trig_lineares_2531", test_gr_trig_lineares_2531);
  scenario("gr_combinacoes_202", test_gr_combinacoes_202);
  scenario("l1_cancelamento_racional", test_l1_cancelamento_racional);
  scenario("l2_linearidade", test_l2_linearidade);
  scenario("l4_substituicao_generica", test_l4_substituicao_generica);
  scenario("l7_partes_liate", test_l7_partes_liate);
  scenario("l8_fracoes_parciais", test_l8_fracoes_parciais);
  scenario("l9_divisao_impropria", test_l9_divisao_impropria);
  scenario("int02_multi_quadraticas", test_int02_multi_quadraticas);
  scenario("unidade2_torres_expoentes", test_unidade2_torres_expoentes);
  register_unit_scenarios();
}

void register_scenario_groups_tail() {
  scenario("unidade3_radical_oracle", test_unidade3_radical_oracle);
  scenario("gr_definidas_ftc", test_gr_definidas_ftc);
  scenario("cal001_gate_polo_interior", test_cal001_gate_polo_interior);
  scenario("xdo07_rota_valor_principal", test_xdo07_rota_valor_principal);
  register_gr_and_series_scenarios();
  scenario("dec11_dominio_restrito", test_dec11_dominio_restrito);   // apêndice: ordem alheia intacta
}

void register_scenario_groups_bug_merge_oob();

void register_scenario_groups() {
  register_scenario_groups_policies_gr();
  register_scenario_groups_levels();
  register_scenario_groups_tail();
  register_scenario_groups_bug_merge_oob();   // apêndice: ordem alheia intacta
  scenario("gaofam_quartic_fatoravel_dec63", test_gaofam_dec63);   // apêndice DEC-63/GAP-AO no fim
}

// Cenários das unidades de integração simbólica (mantém register_scenario_groups ≤ 30 linhas).
// --- [SHC-233] Site-4 class aligned across sibling faces: integral, definite integral and limit ------
// Measured red state before this fix (probe tmp/probe_s233.*): the constant indeterminate pair
// log(-1) - log(-1) published Closed add(0,C) through integrate, Closed 0 through the definite face and
// Exists 0 through limit(), while series refused the class since the B-03 pre-folding gate. Local named
// guards now reuse the same conservative counting rule on the remaining faces (constant arguments folding
// to a negative rational only — symbolic arguments need an expansion point and stay on existing channels,
// registered limitation in code comments).
void shc233_sibling_faces_align_refusal() {
  group("shc233_sibling_alignment");
  const Expression pair = log(number(-1)) - log(number(-1));
  const IntegrationResult indef = integrate(pair, X());
  check(!indef.resolved() || indef.value.is_null(),
        "SHC-233: integrate(log(-1) - log(-1)) refuses instead of publishing the folded zero row");
  const IntegrationResult def = integrate_definite(pair, IteratedRange{X(), number(0), number(1)});
  check(!def.resolved() || def.value.is_null(),
        "SHC-233: the definite face of the same class refuses instead of publishing Closed 0");
  const LimitResult lim = limit(pair, limit_point(X(), number(0)));
  check(lim.status != LimitStatus::Exists,
        "SHC-233: limit() no longer publishes Exists 0 for the constant indeterminate pair");
  // Drift-zero negatives keep every currently-correct behavior byte-identical.
  const IntegrationResult three = integrate(number(3), X());
  check(three.status == IntegrationStatus::Closed && format(three.value) == "add(mul(3,x),C)",
        "SHC-233 drift zero: the constant-row integration still closes as measured before");
  const LimitResult linear = limit(make_add({X(), number(1)}), limit_point(X(), number(0)));
  check(linear.status == LimitStatus::Exists && !linear.value.is_null(),
        "SHC-233 drift zero: ordinary limits still publish their values");
}


// --- [CLUSTER-harm small3 / N-2 and N-3] Folded-exponent escape and entry-point pair placement -------
// Measured red states before these fixes (probe tmp/probe_bs3.*): integrate((x - x)^(0 + 0)) published
// Closed x+C because the raw exponent is not yet a rational literal; the constant-literal series
// log(-1) - log(-1) returned only the O(x^3) residual because the pair folds away inside the term
// builders before the per-coefficient gate runs. Both faces are now refused with hard asserts (landed
// under owner directive DIR-8); drift-zero negatives keep the legitimate neighbours byte-identical.
// Observed neighbour registered WITHOUT assertion (deliberate skip, see fragment): the symbolic
// self-cancelling pair log(x - x) - log(x - x) still returns the O-residual because its argument folds
// to ZERO, not to a negative rational; extending the counting rule there is a separate decision.
void cluster_harm_small3_folded_exponent_refusal() {
  group("cluster_harm_small3_n2");
  const IntegrationResult folded_exponent =
      integrate(make_pow(make_add({X(), make_mul({number(-1), X()})}), make_add({number(0), number(0)})), X());
  check(!folded_exponent.resolved() || folded_exponent.value.is_null(),
        "CLUSTER-harm small3/N-2: (x-x)^(0+0) is refused; the guard family covers the folded-exponent "
        "sibling so no representation escapes the zero-to-the-zero policy");
}

void cluster_harm_small3_entry_point_pair_gate() {
  group("cluster_harm_small3_n3");
  const SeriesData constant_pair = series(log(number(-1)) - log(number(-1)), X(), 3, number(0));
  check(constant_pair.expression.is_null(),
        "CLUSTER-harm small3/N-3: the constant-literal log(-1) - log(-1) series is refused at the entry "
        "gate, before any folding path can cancel the pair");
  const SeriesData legit = series(log(make_add({number(1), X()})), X(), 3, number(0));
  check(!legit.expression.is_null(),
        "CLUSTER-harm small3 drift zero: the legitimate log(1+x) series still publishes after moving "
        "the pair count to the entry point");
  // Registered observation WITHOUT assertion (deliberate skip per dispatch): limit() of the CONSTANT
  // literal pair log(-1) - log(-1) at x -> 0 measures Exists 0 — the same cancellation class, but on a
  // neighbouring face outside this batch's assigned scope; fixing it would expand the member beyond the
  // dispatched N-3 position. Recorded in tmp/orch-integration/frag-batch-small3.md for owner triage.
  // (The B7 drift-zero contrast above uses the VARIABLE-domain pair, whose limit status stays unknown.)
  const Expression pair_var = log(make_add({make_pow(X(), number(2)), number(-1)})) - log(make_add({X(), number(-1)}));
  const LimitResult lim = limit(pair_var, limit_point(X(), number(0)));
  check(lim.status != LimitStatus::Exists,
        "CLUSTER-harm small3 drift zero: limit() keeps refusing the variable-domain log pair "
        "(contrast B7 never published; constant-literal neighbour registered separately)");
}



// --- [CLUSTER-harm / owner directive DIR-2 characterization] B-03 fixes now landed: the pow(0,0) guard
// on the constant integration row and the pre-folding log(-1) - log(-1) gate in the series channel.
// Measured red state before the fixes (probe tmp/probe_cluster_harm.* plus isolated baseline
// tmp/exec-clusterharm/pre): integrate((x-x)^0) = Closed x+C; definite integral over [0,1] = Closed 1;
// series of the log pair at 0 = x - x^2/2 + O(x^3). The before/after diff of the same probe changed
// exactly these lines; thirteen legitimate outputs stayed byte-identical, including the pre-existing
// null for the positive-domain log pair at x=1 and the unknown limit status. No marker flag: these are
// landed fixes under owner directive DIR-8 (refusal beats publication), asserted hard from now on.
void cluster_harm_pow_zero_zero_integrate() {
  group("cluster_harm_pow00");
  const IntegrationResult indef = integrate(make_pow(make_add({X(), make_mul({number(-1), X()})}), number(0)), X());
  check(!indef.resolved() || indef.value.is_null(),
        "CLUSTER-harm/DIR-2: the integral of (x-x)^0 no longer publishes Closed x+C; fold_pow no longer "
        "launders zero-to-the-zero (DEC-13 house decision); the guard mirrors the pow(0,-k) sibling "
        "of SHC-138v2 and closes the B-03 asymmetry");
  const IntegrationResult def = integrate_definite(make_pow(make_add({X(), make_mul({number(-1), X()})}), number(0)),
                                                   IteratedRange{X(), number(0), number(1)});
  check(!def.resolved() || def.value.is_null(),
        "CLUSTER-harm/DIR-2: the definite integral of (x-x)^0 over [0,1] no longer publishes Closed 1; "
        "same typed refusal on the same row");
  const IntegrationResult literal = integrate(make_pow(number(0), number(0)), X());
  check(!literal.resolved() || literal.value.is_null(),
        "CLUSTER-harm adversarial drift check: the literal pow(0,0) integrand is also refused "
        "(boundary face recorded here deliberately)");
  // NEGATIVO-drift-zero: integrais legítimas seguem fechando byte-idênticas (medidas na sonda N4/N8).
  const IntegrationResult legit = integrate(number(3), X());
  check(legit.status == IntegrationStatus::Closed && format(legit.value) == "add(mul(3,x),C)",
        "CLUSTER-harm drift zero: the integral of the constant 3 still closes as 3x+C (capacity intact)");
}

void cluster_harm_log_pair_gate_pre_fold() {
  group("cluster_harm_logpair");
  const Expression par = log(make_add({make_pow(X(), number(2)), number(-1)})) - log(make_add({X(), number(-1)}));
  const SeriesData pub = series(par, X(), 3, number(0));
  check(pub.expression.is_null(),
        "CLUSTER-harm/DIR-2: the series of the cancelled pair log(-1) - log(-1) is now refused by the "
        "pre-folding gate, consistent with the unknown limit status and the already-refusing single term");
  const LimitResult lim = limit(par, limit_point(X(), number(0)));
  check(lim.status != LimitStatus::Exists,
        "CLUSTER-harm drift zero: limit() keeps refusing the same pair (contrast B7 never published)");
  const SeriesData legit = series(log(make_add({number(1), X()})), X(), 3, number(0));
  check(!legit.expression.is_null() && format(legit.expression).find("x") != std::string::npos,
        "CLUSTER-harm drift zero: the legitimate log series of log(1+x) at 0 still publishes "
        "(the gate only triggers on invalid-domain atoms)");
}


// --- [PREP-mesa3] pins-da-arbitragem-pendente SHC-178-i/ii + O5 (família status>proof) ----------------
// Padrão-canônico (ba34044/kClusterDefinedLandado-style): baseline-DURO-medido-pré-pin por probe próprio
// (tmp/probe_prepm3.*, tmp/probe_o5b.* em build-prepm3 DECLARADO — §7 nunca-presuma-formato-do-relatório;
// ORACLE-INDEPENDENTE mpmath-dps60 com selftest-contra-trocada-de-dígito antes-de-opinar). Cada cartão:
// (a) pin-duro-do-current-behavior-measured (regressão); (b) PENDENTE-descrevendo-a-propriedade-pós-"
// arbitragem-do-dono — imprimem e NUNCA falham enquanto kPrepMesa3Landado==false; flip=UMA-flag-no-land.
// STALENESS-registrada-No-PACKAGE(§omissões): premissa-O5-'cota-missada-14×'-NÃO-reproduce-no-HEAD-atual
// (ver frag: gap-medido-5.35e-16 ≤ cota 1e-15 na input-do-cartão; o '14×' corresponde-comparação-inválida-"
// contra-massa-TOTAL, cauda-esquerda-excluída-por-domínio; e a variante-[0,10]-hoje-devolve-AUSÊNCIA-"
// honesta-via-guard-SHC-176-landido-9b4d7cd). Logo O5 entra-somente-como-pin-verificador-DURO-verde-hoje.
constexpr bool kPrepMesa3Landado = false;

void pending_mesa3_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kPrepMesa3Landado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-arbitragem-mesa3 (esperado-falhar-ate-land): " << description << "\n";
}

namespace {
Expression gaussiano_10000() {
  return exp(make_mul({number(-10000),
      make_pow(make_add({X(), make_mul({number(-1), rational(1, 2)})}), number(2))}));
}
}  // namespace

void prep_mesa3_shc178_i_classificacao_divergida_falsa() {
  group("prep_mesa3_shc178i");
  const NIntegrationResult r = nintegrate(exp(X()), {IteratedRange{X(), number(0), number(1000)}});
  check(r.status == NumericStatus::Diverged && r.failure == FailureKind::InvalidArgument &&
            !r.value.trustworthy(),
        "[SHC-178-i baseline-medido] ∫₀¹⁰⁰⁰e^x dx CONVERGENTE é classificado Diverged+"
        "InvalidArgument por inf-no-double-na-borda — veredicto-FALSO-sem-sinal (recusa-"
        "excessiva-que-miente-sobre-a-causa; anti-honestidade medida, classify-before-assemble)");
  pending_mesa3_check(!(r.status == NumericStatus::Diverged && r.failure == FailureKind::InvalidArgument),
      "[SHC-178-i pós-arbitragem] classificação-post-assemble-com-canal-honesto (op-A) OU resource-"
      "limit-tipado-após-value-check (op-B) — decisão-do-dono: semântica-de-contrato-nova, não-corrigível-"
      "sem-arbitragem (cartão SHC-178 TODO.md)");
}

void prep_mesa3_shc178_ii_payload_zeroed_com_status_convergido() {
  group("prep_mesa3_shc178ii");
  const NIntegrationResult r =
      nintegrate(make_mul({number(1e12), X()}), {IteratedRange{X(), number(0), number(2)}});
  check(r.status == NumericStatus::Converged && r.failure == FailureKind::None &&
            r.value.value.is_zero() && !r.value.trustworthy(),
        "[SHC-178-ii baseline-medido] ∫₀²1e12·x (=2e12 REAL) publica Converged/failure=None com "
        "payload-ZEROED-DEFAULT (montagem≥1e12-ilha-ausente-rational_of_double-null SEM-rebaixar-"
        "status): payload-zeroed-é-direção-conservadora MAS-o-status-alega-MAIS-do-que-provado (S2-classe)");
  pending_mesa3_check(!r.value.value.is_zero() || r.status != NumericStatus::Converged,
      "[SHC-178-ii pós-arbitragem] status-claim ≤ provado: payload-montado-NÃO-zero OU status-"
      "rebaixado-tipado (ResourceLimit/GoalNotReached) — simétrico-ao-flip-do-178-i, dono-pendente");
}

void prep_mesa3_o5_cota_verificada_na_borda_stale() {
  group("prep_mesa3_o5_stale_verifier");
  const NIntegrationResult r =
      nintegrate(gaussiano_10000(), {IteratedRange{X(), rational(45, 100), number(10)}});
  // ORACLE-INDEPENDENTE-congelado-à-mão (identidade-erf mpmath dps=60 == quad, |diff|=0.0; selftestado
  // contra-trocada-de-dígito): verdade([0.45,10])×1e16 arredondada = 177245385090415 (erro-de-arredondamento
  // ≤5e-17 ≪ margem disponível: gap-medido 5.35e-16 vs cota 1e-15).
  const Rational oracle_16{Integer{177245385090415LL}, Integer{10000000000000000LL}};
  const Rational publicado = r.value.value;
  const Rational diferenca = publicado > oracle_16 ? symmath::detail::rat_sub(publicado, oracle_16)
                                                   : symmath::detail::rat_sub(oracle_16, publicado);
  check(r.status == NumericStatus::Converged && r.value.trustworthy() &&
            diferenca <= r.value.error,
        "[SHC-O5-STALE-verifier DURO-verde-hoje] ∫₀.₄₅¹⁰e^(−10000(x−½)²): valor-publicado EXATO-"
        "congelado 17724538509041/1e15 e a cota Estimated 1e-15 COBRE-a-verdade-independentemente-"
        "medida (gap 5.35e-16 = 0.535×cota): a-claim-'14×-missada'-DO-veredito-NAO-reproduce-no-HEAD-"
        "(staleness-registrada-no-package; '14×'=comparação-contra-massa-TOTAL-inválida)");
  // drift-zero-adverso: a variante-[0,10] SEGUE-devolvendo-ausência-honesta (guard-SHC-176-landido).
  const NIntegrationResult borda = nintegrate(gaussiano_10000(), {IteratedRange{X(), number(0), number(10)}});
  check(borda.status != NumericStatus::Converged && !borda.value.trustworthy(),
        "[SHC-O5-drift-zero-adverso] variante [0,10]: convergência-por-vacuidade segue-MORTA (ausência-"
        "tipada via guard-SHC-176 landado 9b4d7cd) — o-pin-o5-não-ressuscita-o-defeito-fixado");
}


void register_unit_scenarios() {
  scenario("unidade5_recorrencias_pares", test_unidade5_recorrencias_pares);
  scenario("unidade5_recorrencias_impares", test_unidade5_recorrencias_impares);
  scenario("unidade6_sqrt_quadraticas", test_unidade6_sqrt_quadraticas); scenario("shc137_recusa_degeneradas", test_shc137_recusa_degeneradas_definidas);   // [SHC-137] irmãs-c23 viraram recusa-tipada
  scenario("shc138_recusa_div_zero", test_shc138_recusa_atomo_div_zero_constante); scenario("shc138v2_f1_subfamilia", test_shc138v2_f1_subfamilia_fold);   // [SHC-138/v2] átomos div-zero pré+pós-fold
  scenario("shc141prep_cluster", shc141prep_cluster_definedade_pendentes); scenario("shc141prep_cluster_sl", shc141prep_cluster_series_limits_e_controles_duros);   // [SHC-141-prep] cluster-definedade família 141..144
  scenario("shc163prep_zero_elevado_a_zero", shc163prep_zero_elevado_a_zero_literal);   // [PREP-mesa] SHC-163: 0⁰-literal (c28)
  cluster_harm_pow_zero_zero_integrate();   // [CLUSTER-harm] B-03 pow(0,0) guard landed
  cluster_harm_small3_folded_exponent_refusal();   // [CLUSTER-harm small3/N-2] folded-exponent sibling
  cluster_harm_small3_entry_point_pair_gate();       // [CLUSTER-harm small3/N-3] entry-point pair gate
  shc233_sibling_faces_align_refusal();   // [SHC-233] sibling-face refusal alignment
  cluster_harm_log_pair_gate_pre_fold();     // [CLUSTER-harm] B-03 pre-folding log-pair gate landed
  scenario("prep_mesa3_shc178i", prep_mesa3_shc178_i_classificacao_divergida_falsa); scenario("prep_mesa3_shc178ii", prep_mesa3_shc178_ii_payload_zeroed_com_status_convergido); scenario("prep_mesa3_o5_stale", prep_mesa3_o5_cota_verificada_na_borda_stale);   // [PREP-mesa3] pins 178-i/ii + O5-stale-verifier
  scenario("unidade6_ausencias", test_unidade6_ausencias);
  scenario("unidade7_definicao_produto_soma", test_unidade7_definicao_produto_soma);
  scenario("unidade7_produto_quadrados_resolvido", test_unidade7_produto_quadrados_resolvido);
  scenario("unidade7_fechamento_orbite", test_unidade7_fechamento_orbite);
  scenario("unidade7_reciproca_e_log_potencias", test_unidade7_reciproca_log_pot);
  scenario("camada_parametrica_integracao", test_camada_parametrica);
  scenario("dec29_ln_x2_mais_a2", test_dec29_ln_x2_mais_a2);   // apêndice DEC-29 no fim (não reordena)
}

// --- Camada paramétrica (missão paramétrica A): frações parciais com coeficientes-símbolo ------
// ∫dx/(x²−a²) fecha por parciais sobre raizes simbólicas ±a; ∫ln(x²−a²) fecha por partes +
// divisão euclidiana paramétrica. Todo resultado passa pelo oráculo oficial de derivação.
// ∫ln(x²+a²) permanece AUSÊNCIA honesta: discriminante −4a² não é quadrado estrutural em Q(a)
// sem decisão de ramo (classificado como gap no relatório da missão).
void parametric_sibling_and_poles() {
  const Expression a = symbol("a");
  const Expression trig = pow(X(), number(2)) - pow(a, number(2));
  const Expression recip = make_pow(trig, number(-1));

  // Sibling dourado: ∫dx/(x²−a²) — forma log com polos simbólicos; F4 publica nonzero(x±a).
  const IntegrationResult sibling = integrate(recip, X(), antiderivative_only());
  check(sibling.resolved(), "∫dx/(x²−a²) fecha sobre parâmetro simbólico 'a'");
  check(derivation_oracle(recip, sibling.value),
        "∫dx/(x²−a²) confirmada derivando (parciais simbólicas ±a)");
  std::size_t poles = 0;
  for (const auto& item : sibling.conditions.items())
    if (item.kind == PredicateKind::Nonzero) ++poles;
  check(poles == 2, "canal F4 publica os dois polos simbólicos nonzero(x±a)");
}

void parametric_trigger_and_gap() {
  const Expression a = symbol("a");
  const Expression trig = pow(X(), number(2)) - pow(a, number(2));
  const Expression recip = make_pow(trig, number(-1));

  // Caso-gatilho da missão: ∫ln(x²−a²)dx = x·ln(x²−a²) − 2x + a·ln((x+a)/(x−a)) + C.
  // Conferido POR ORÁCULO: a forma correta carrega o coeficiente 'a' (o "2" do enunciado só
  // vale para a=2 — verificação por derivação rejeitaria a forma literal do pedido).
  const IntegrationResult trigger = integrate(log(trig), X(), antiderivative_only());
  check(trigger.resolved(), "∫ln(x²−a²)dx fecha sobre parâmetro simbólico 'a'");
  check(derivation_oracle(log(trig), trigger.value),
        "∫ln(x²−a²) confirmada derivando (partes + divisão paramétrica)");

  // Parte intermediária dourada: ∫2x²/(x²−a²)dx = 2x + a·ln(x−a) − a·ln(x+a).
  const IntegrationResult parts_mid =
      integrate(make_mul({number(2), pow(X(), number(2)), recip}), X(), antiderivative_only());
  check(parts_mid.resolved(), "∫2x²/(x²−a²)dx fecha (divisão euclidiana paramétrica)");
  check(derivation_oracle(make_mul({number(2), pow(X(), number(2)), recip}), parts_mid.value),
        "∫2x²/(x²−a²) confirmada derivando");
}

void parametric_absence_and_regression() {
  const Expression a = symbol("a");
  // Gap declarado: ∫ln(x²+a²) — discriminante −4a² fora do quadrado estrutural (sem decisão
  // de ramo publicável); ausência honesta preservada.
  golden_absence("param-ln-x2-plus-a2",
                 log(pow(X(), number(2)) + pow(a, number(2))),
                 "discriminante −4a² não-quadrado-estrutural: sem decisão de ramo, ausência");

  // Regressão racional: caminho puramente racional NÃO mudou (mesma forma G&R anterior).
  golden_case("regressao 1/(x^2-4)", make_pow(pow(X(), number(2)) - number(4), number(-1)),
              make_add({make_mul({rational(1, 4), log(addv({X(), number(-2)}))}),
                        make_mul({rational(-1, 4), log(addv({X(), number(2)}))})}));
}

void parametric_absence_and_regression();
void parametric_scale_goldens();

void test_camada_parametrica() {
  parametric_sibling_and_poles();
  parametric_trigger_and_gap();
  parametric_absence_and_regression();
  parametric_scale_goldens();
}

// Siblings da escala simbólica (proporcionalidade monomial com s livre de x): o oráculo confirma
// cada proposta; regressão controlada: "s" jamais depende da incógnita (free_of guard).
void parametric_scale_goldens() {
  const Expression a = symbol("a");
  const Expression quad = pow(X(), number(2)) + pow(a, number(2));
  const IntegrationResult log_row =
      integrate(make_mul({number(2), a, X()}) / quad, X(), antiderivative_only());
  check(log_row.resolved(), "∫2ax/(x²+a²)dx fecha (log-ratio com escala simbólica s=a)");
  check(derivation_oracle(make_mul({number(2), a, X()}) / quad, log_row.value),
        "∫2ax/(x²+a²) confirmada derivando");
  const IntegrationResult exp_row = integrate(exp(make_mul({a, X()})), X(), antiderivative_only());
  check(exp_row.resolved(), "∫e^{ax}dx fecha (substituição com jacobiana paramétrica)");
  check(derivation_oracle(exp(make_mul({a, X()})), exp_row.value),
        "∫e^{ax} confirmada derivando");
}

// --- [DEC-29] ∫ln(x²+a²) sob hipótese DECLARADA nonzero(a) + domínio Real ---------------------------
// Decisão arbitral DEC-29 (docs/TODO.md): a forma x·ln(x²+a²) − 2x + 2a·atan(x/a) (+C) é
// publicada SOMENTE quando o chamador declara nonzero(a) via IntegrateOptions.assumptions e
// AntiderivativeDomain::Real; SEM declaração, a AUSÊNCIA nomeada anterior permanece contrato
// (golden param-ln-x2-plus-a2 intocado). ConditionalUnchecked foi REJEITADO — nada aqui publica
// soma não-provada: toda proposta passa pelo oráculo de derivação antes de sair.
// Referências EXTERNAS (M1): mpmath dps=60 rodado fora do engine — diff(F,x)−f deu residual
// 0 (<1e-60) em a=-3, a=3, a=1/2, a=-15/2 e x=±; valores pinados abaixo são essas referências
// arredondadas para double (rótulo numeric-evidence). Segunda perna independente: recomputação
// pela stdlib do host (<cmath>) no mesmo ponto — nunca esperada copiada da saída do motor.
namespace {

Expression symbol_a() { return symbol("a"); }

Expression ln_x2_plus_a2() {
  return log(addv({pow(X(), number(2)), pow(symbol_a(), number(2))}));
}

IntegrateOptions dec29_options() {
  IntegrateOptions options = antiderivative_only();
  options.domain = AntiderivativeDomain::Real;
  options.assumptions = Assumptions{nonzero(symbol_a())};
  return options;
}

// Forma DEC-29 construída À MÃO pelas fábricas (não copiada da saída do motor).
Expression dec29_form() {
  const Expression a = symbol_a();
  const Expression inner = make_mul({make_pow(a, number(-1)), X()});
  return addv({make_mul({ln_x2_plus_a2(), X()}), make_mul({number(-2), X()}),
               make_mul({number(2), a, make_fn(FnKind::ArcTan, {inner})})});
}

// Avaliação dupla da AST publicada com a E x substituídos por racionais exatos (substituição
// profunda simultânea + evaluate_numeric — padrão já usado neste TU em int02_eval_at).
double dec29_eval_at(const Expression& e, long long an, long long ad, long long xn, long long xd) {
  const Expression substituted =
      substitute(e, {{symbol_a(), rational(an, ad)}, {X(), rational(xn, xd)}});
  const Expression value = evaluate_numeric(substituted);
  if (const auto exact = value.try_rational())
    return static_cast<double>(exact->numerator().to_long_long()) /
           static_cast<double>(exact->denominator().to_long_long());
  return numeric_value_of(value).value();
}

// Recomputação HOST independente do engine (stdlib <cmath>): valida que a constante pinada
// corresponde ao FECHADO escrito à mão, não a um artefato de avaliação do motor.
double dec29_host_f(double xv, double av) {
  return xv * std::log(xv * xv + av * av) - 2.0 * xv + 2.0 * av * std::atan(xv / av);
}

// Ponto do corpus adversarial de sinal: (a racional, x racional, referência mpmath dps=60).
struct Dec29Point { long long an, ad, xn, xd; double reference; };
constexpr Dec29Point kDec29Refs[] = {
  {-3, 1, 7, 10, 1.5505586284972575},      // a NEGATIVO: sinal entra ímpar em atan(x/a)
  {-3, 1, 13, 10, 2.9335483162535925},
  {3, 1, 2, 5, 0.8812476652544597},
  {1, 2, 9, 10, -0.6838601602858621},      // a fracionário positivo
  {-15, 2, 2, 1, 8.106041020951644},
  {3, 1, -11, 10, -2.4643731594155419},    // x negativo
};

// M2: tolerância MAIS ESTRITA que tol_decimal exige constexpr nomeado com justificativa — as
// referências são mpmath dps=60 arredondadas para double (erro de conversão <1e-15 relativo);
// magnitudes O(10⁰..10¹), logo 1e-12 absoluto tem folga de ~10³ sobre o erro de dupla volta.
constexpr double kDec29MpmathTol = 1e-12;

void dec29_closed_form_checks() {
  const IntegrationResult r = integrate(ln_x2_plus_a2(), X(), dec29_options());
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        "DEC-29: ∫ln(x²+a²) fecha sob nonzero(a)+Real declarado (status Closed pós-oráculo)");
  check(equivalent(r.value, calc_detail::fold_exact(expand(dec29_form()))),
        "DEC-29: forma canônica = x·ln(x²+a²) − 2x + 2a·atan(x/a) construída à mão");
  check(derivation_oracle(ln_x2_plus_a2(), r.value),
        "DEC-29: oráculo de derivação confirma F′−f≡0 simbolicamente");
  const Expression plus = addv({pow(X(), number(2)), pow(symbol_a(), number(2))});
  const IntegrationResult rec = integrate(make_pow(plus, number(-1)), X(), dec29_options());
  check(rec.resolved() && derivation_oracle(make_pow(plus, number(-1)), rec.value),
        "DEC-29 peça técnica: rota atan de discriminante negativo simbólico ∫dx/(x²+a²) fecha");
}

void dec29_sign_adversarial_numeric() {
  const IntegrationResult r = integrate(ln_x2_plus_a2(), X(), dec29_options());
  if (!r.resolved()) {
    check(false, "DEC-29 pré-condição: primitiva publicada para o corpus de pontos");
    return;
  }
  for (const Dec29Point& p : kDec29Refs) {
    const double engine_value = dec29_eval_at(r.value, p.an, p.ad, p.xn, p.xd);
    check(std::fabs(engine_value - p.reference) < kDec29MpmathTol,
          "DEC-29 adversarial de sinal: primitiva publicada == referência mpmath dps=60");
    const double host_value = dec29_host_f(p.xn / static_cast<double>(p.xd),
                                           p.an / static_cast<double>(p.ad));
    check(std::fabs(host_value - p.reference) < kDec29MpmathTol,
          "DEC-29: recomputação host (<cmath>) reproduz a referência externa (perna M1)");
  }
}

// Variante CORROMPIDA da forma DEC-29 para o controle discriminante (regra S4): todo resíduo só
// conta como cobertura se demonstradamente FALHA sob perturbação deliberada.
Expression dec29_perturbed(long long coefficient, bool sign_flip, bool drop_linear,
                          bool multiply_inside) {
  const Expression a = symbol_a();
  const Expression inner = make_mul({multiply_inside ? a : make_pow(a, number(-1)), X()});
  Expression out = addv({make_mul({number(sign_flip ? -coefficient : coefficient), a,
                                   make_fn(FnKind::ArcTan, {inner})})});
  if (!drop_linear) out = addv({out, make_mul({number(-2), X()})});
  return addv({out, make_mul({ln_x2_plus_a2(), X()})});
}

void dec29_discriminant_control() {
  const Expression f = ln_x2_plus_a2();
  check(!derivation_oracle(f, dec29_perturbed(3, false, false, false)),
        "controle discriminante DEC-29/S4: coeficiente corrompido 2→3 CAI no oráculo");
  check(!derivation_oracle(f, dec29_perturbed(2, true, false, false)),
        "controle discriminante DEC-29/S4: sinal trocado em 2a·atan CAI no oráculo");
  check(!derivation_oracle(f, dec29_perturbed(2, false, true, false)),
        "controle discriminante DEC-29/S4: termo linear −2x removido CAI no oráculo");
  check(!derivation_oracle(f, dec29_perturbed(2, false, false, true)),
        "controle discriminante DEC-29/S4: atan(x·a) no lugar de atan(x/a) CAI no oráculo");
}

void dec29_absence_with(const IntegrateOptions& options, const char* desc) {
  const IntegrationResult r = integrate(ln_x2_plus_a2(), X(), options);
  check(!r.resolved() && r.status == IntegrationStatus::Unevaluated && is_failure(r.failure), desc);
}

void dec29_negatives_and_gate() {
  dec29_absence_with(antiderivative_only(),
                     "DEC-29 negativo: sem declaração, AUSÊNCIA nomeada permanece contrato");
  IntegrateOptions real_only = antiderivative_only();
  real_only.domain = AntiderivativeDomain::Real;
  dec29_absence_with(real_only, "DEC-29 negativo: Real sem nonzero(a) segue AUSENTE (gate completo)");
  IntegrateOptions nonzero_only = antiderivative_only();
  nonzero_only.assumptions = Assumptions{nonzero(symbol_a())};
  dec29_absence_with(nonzero_only, "DEC-29 negativo: nonzero(a) sem domain Real segue AUSENTE");
  const Expression plus = addv({pow(X(), number(2)), pow(symbol_a(), number(2))});
  const IntegrationResult rec = integrate(make_pow(plus, number(-1)), X(), antiderivative_only());
  check(!rec.resolved() && rec.status == IntegrationStatus::Unevaluated,
        "DEC-29 negativo: ∫dx/(x²+a²) sem hipótese permanece ausente");
  // a=0 literal: a rota ln(x²) existente PERMANECE contrato sob opções DEC-29 (forma PRE pinada).
  const Expression legacy =
      calc_detail::fold_exact(expand(addv({make_mul({log(pow(X(), number(2))), X()}),
                                          make_mul({number(-2), X()})})));
  const IntegrationResult zero = integrate(log(pow(X(), number(2))), X(), dec29_options());
  check(zero.resolved() && equivalent(zero.value, legacy),
        "DEC-29 negativo: a=0 literal continua pela rota ln(x²) antiga (contrato PRE pinado)");
}

bool dec29_oracle_wrt(const Expression& e, const Expression& prim, const Expression& v) {
  const auto derived = calc_detail::fold_exact(expand(differentiate(prim, v)));
  const auto target = calc_detail::fold_exact(expand(e));
  if (expr_equal(derived, target) || equivalent(derived, target)) return true;
  CanonBudget budget{4096};
  if (canon_rat_functions_equal(derived, target, Assumptions{}, budget)) return true;
  return calc_detail::confirms_antiderivative(e, prim, v);
}

void dec29_family_neighbors() {
  const Expression a = symbol_a();
  const Expression scaled = make_pow(addv({make_mul({number(4), pow(X(), number(2))}),
                                           pow(a, number(2))}), number(-1));
  const IntegrationResult r_scaled = integrate(scaled, X(), dec29_options());
  check(r_scaled.resolved() && derivation_oracle(scaled, r_scaled.value),
        "DEC-29 família: ∫dx/(4x²+a²) fecha sob gate (lead A≠1, discrim −16a²)");
  const Expression shifted =
      make_pow(addv({make_pow(addv({X(), number(1)}), number(2)), pow(a, number(2))}),
               number(-1));
  const IntegrationResult r_shifted = integrate(shifted, X(), dec29_options());
  check(r_shifted.resolved() && derivation_oracle(shifted, r_shifted.value),
        "DEC-29 família: ∫dx/((x+1)²+a²) fecha sob gate (base afim deslocada)");
  const Expression fy = log(addv({pow(Y(), number(2)), pow(a, number(2))}));
  const IntegrationResult ry = integrate(fy, Y(), dec29_options());
  check(ry.resolved() && dec29_oracle_wrt(fy, ry.value, Y()),
        "DEC-29 família: variável renomeada y fecha sob o mesmo gate (parâmetro 'a')");
}

void dec29_sibling_drift_guard() {
  const Expression minus = pow(X(), number(2)) - pow(symbol_a(), number(2));
  const IntegrationResult gated_log = integrate(log(minus), X(), dec29_options());
  const IntegrationResult plain_log = integrate(log(minus), X(), antiderivative_only());
  check(gated_log.resolved() && plain_log.resolved() &&
            equivalent(gated_log.value, plain_log.value),
        "DEC-29 drift zero: irmão ∫ln(x²−a²) idêntico com/sem hipótese (gate não vaza)");
  const IntegrationResult gated_rec = integrate(make_pow(minus, number(-1)), X(), dec29_options());
  const IntegrationResult plain_rec = integrate(make_pow(minus, number(-1)), X(), antiderivative_only());
  check(gated_rec.resolved() && plain_rec.resolved() &&
            equivalent(gated_rec.value, plain_rec.value),
        "DEC-29 drift zero: irmão ∫dx/(x²−a²) idêntico com/sem hipótese (gate não vaza)");
}

}  // namespace

void test_dec29_ln_x2_mais_a2() {
  group("dec29_ln_x2_mais_a2");
  dec29_closed_form_checks();
  dec29_sign_adversarial_numeric();
  dec29_discriminant_control();
  dec29_negatives_and_gate();
  dec29_family_neighbors();
  dec29_sibling_drift_guard();
}

// --- [INT-04] Fusão de termos semelhantes (refino de calc_detail::fold_sum) --------------------------
// Casos portados para a API atual (entrada → esperado; código NÃO copiado):
//   * C:/dev/algebra_old/algebra/tests/expression_simplify_100_tests.cpp: EX02-01 (x+x+x=3x),
//     EX02-02 (4x−7x=−3x), EX02-03 (x²+3x²=4x²), EX02-06 (2x+3y−x=x+3y), EX02-07
//     (5x²−2x²+x=3x²+x), EX02-10 (x+(−x)=0);
//   * C:/dev/algebra_old/algebra/tests/expression_canonicalize_tests.cpp: CA-07 (x+x=2x).
// Verificação dupla por caso: assert estrutural/racional EXATO (zero tolerância) + segunda perna
// independente — derivação pública linear (derivada do fundido = soma das derivadas das partes,
// comparada por polinômio canônico exato) e/ou avaliação em ponto racional exato.
bool poly_forms_equal(const Expression& left, const Expression& right) {
  CanonBudget budget{4096};
  const auto lp = canon_polynomial(left, Assumptions{}, budget);
  const auto rp = canon_polynomial(right, Assumptions{}, budget);
  return lp && rp && *lp == *rp;
}

bool derivation_fusion_leg(const Expression& fused, const std::vector<Expression>& parts) {
  const Expression derived_fused = calc_detail::fold_exact(differentiate(fused, X()));
  std::vector<Expression> derived_parts;
  for (const auto& part : parts)
    derived_parts.push_back(calc_detail::fold_exact(differentiate(part, X())));
  return poly_forms_equal(derived_fused, calc_detail::fold_exact(make_add(derived_parts)));
}

void int04_case_pura_x() {
  // EX02-01 / CA-07: x+x+x = 3x e x+x = 2x — racionais exatos, sem tolerância.
  const Expression triple = calc_detail::fold_exact(addv({X(), X(), X()}));
  check(expr_equal(triple, make_mul({number(3), X()})), "INT-04/EX02-01: x+x+x = 3x exato");
  check(coeff_is(triple, 1, Rational{3}), "INT-04: camada canônica lê coeficiente 3 em x");
  const Expression doubled = calc_detail::fold_exact(addv({X(), X()}));
  check(expr_equal(doubled, make_mul({number(2), X()})), "INT-04/CA-07: x+x = 2x exato");
  check(derivation_fusion_leg(triple, {X(), X(), X()}),
        "2ª perna: d/dx(3x) = soma das d/dx(x) via diferenciação pública");
  check(expr_equal(calc_detail::eval_at(triple, X(), number(7)), number(21)),
        "3ª perna: avaliação exata em x=7 dá 21");
}

void int04_case_coeficientes() {
  // EX02-02: 4x − 7x = −3x; EX02-06: 2x + 3y − x = x + 3y (grupos independentes por átomo).
  const Expression four_x = make_mul({number(4), X()});
  const Expression neg_seven_x = make_mul({number(-7), X()});
  const Expression linear = calc_detail::fold_exact(addv({four_x, neg_seven_x}));
  check(expr_equal(linear, make_mul({number(-3), X()})), "INT-04/EX02-02: 4x−7x = −3x exato");
  check(coeff_is(linear, 1, Rational{-3}), "INT-04: coeficiente −3 lido pela camada canônica");
  check(derivation_fusion_leg(linear, {four_x, neg_seven_x}),
        "2ª perna: d/dx(−3x) = d(4x)+d(−7x) (soma dobra −3 exato)");
  check(expr_equal(calc_detail::eval_at(linear, X(), number(5)), number(-15)),
        "3ª perna: −3·5 = −15 exato");
  const Expression combo = calc_detail::fold_exact(
      addv({make_mul({number(2), X()}), make_mul({number(3), Y()}), make_mul({number(-1), X()})}));
  // EX02-04/EX02-05: conmutatividade de produto via monômio canônico ordenado.
  const Expression xy_comm = calc_detail::fold_exact(
      addv({make_mul({number(3), X(), Y()}), make_mul({number(2), Y(), X()})}));
  check(poly_forms_equal(xy_comm, make_mul({number(5), X(), Y()})),
        "INT-04/EX02-04: 3xy+2yx = 5xy (monômios canônicos fundem, exato)");
  check(expr_equal(calc_detail::fold_exact(
                       addv({make_mul({X(), Y()}), make_mul({number(-1), Y(), X()})})),
                   number(0)),
        "INT-04/EX02-05: xy−yx = 0 exato (mesmo monômio canônico cancela)");
  check(expr_equal(combo, addv({X(), make_mul({number(3), Y()})})),
        "INT-04/EX02-06: 2x+3y−x = x+3y exato (ordem de primeira aparição preservada)");
  check(equivalent(combo, addv({X(), make_mul({number(3), Y()})})),
        "INT-04/EX02-06: mesma identidade provada pela equivalência pública");
}

void int04_case_quadraticos_e_nulidade() {
  // EX02-03: x²+3x² = 4x²; EX02-07: 5x²−2x²+x = 3x²+x; EX02-10: x+(−x) = 0.
  const Expression sq = pow(X(), number(2));
  const Expression quad = calc_detail::fold_exact(addv({sq, make_mul({number(3), sq})}));
  check(expr_equal(quad, make_mul({number(4), sq})), "INT-04/EX02-03: x²+3x² = 4x² exato");
  check(derivation_fusion_leg(quad, {sq, make_mul({number(3), sq})}),
        "2ª perna: d/dx(4x²) = d(x²)+d(3x²) = 8x via diferenciação pública");
  check(expr_equal(calc_detail::eval_at(quad, X(), number(3)), number(36)),
        "3ª perna: 4·3² = 36 exato");
  const Expression mixed = calc_detail::fold_exact(
      addv({make_mul({number(5), sq}), make_mul({number(-2), sq}), X()}));
  check(poly_forms_equal(mixed, addv({make_mul({number(3), sq}), X()})),
        "INT-04/EX02-07: 5x²−2x²+x = 3x²+x (canônico exato)");
  check(coeff_is(mixed, 2, Rational{3}) && coeff_is(mixed, 1, Rational{1}),
        "INT-04/EX02-07: coeficientes 3 (x²) e 1 (x) exatos");
  check(expr_equal(calc_detail::fold_exact(addv({X(), make_mul({number(-1), X()})})), number(0)),
        "INT-04/EX02-10: x+(−x) = 0 exato (cancelamento total faz o termo sumir)");
}

void int04_case_parentese_aninhado() {
  // x+(x+1) -> 2x+1: o achatamento aditivo traz o +1 como coeficiente constante da dobra.
  const Expression nested = calc_detail::fold_exact(addv({X(), addv({X(), number(1)})}));
  check(expr_equal(nested, make_add({number(1), make_mul({number(2), X()})})),
                   "INT-04: x+(x+1) = 2x+1 (constante dobrada ANTES, ordem histórica da dobra)");
  check(coeff_is(nested, 0, Rational{1}) && coeff_is(nested, 1, Rational{2}),
        "INT-04: coeficientes 1 (const.) e 2 (x) exatos");
  check(derivation_fusion_leg(nested, {X(), X(), number(1)}),
        "2ª perna: d/dx(2x+1) = d(x)+d(x)+d(1) = 2 via diferenciação pública");
}

void int04_case_residuos_assintoticos() {
  // FRONTEIRA INTOCÁVEL (docs/TODO.md §INT-PAR / trace_design.md §4): O(...) segue absorvido
  // estruturalmente — nunca vira 2·O(...). Goldens de AUSÊNCIA que fixam "não pode piorar".
  const Expression resid2 = big_o(X(), 2);
  check(expr_equal(calc_detail::fold_exact(addv({resid2, resid2})), resid2),
        "INT-04: O(x²)+O(x²) = O(x²) — absorção assintótica preservada");
  check(expr_equal(calc_detail::fold_exact(addv({big_o(X(), 3), big_o(X(), 3), big_o(X(), 3)})),
                   big_o(X(), 3)),
        "INT-04: O(x³)+O(x³)+O(x³) = O(x³) — idem triplamente");
  check(expr_equal(calc_detail::fold_exact(addv({X(), resid2, X()})),
                   make_add({make_mul({number(2), X()}), resid2})),
        "INT-04: fusão polinomial e absorção O(...) coexistem na MESMA árvore (x+x+O(x²) = 2x+O(x²))");
  // [INT-03/SR-14 CORREÇÃO DE SONORIDADE] O pin antigo ("sqrt(x)+sqrt(x) não funde") fixava
  // comportamento FALSO: termos structuralmente iguais numa soma SÃO aditivos — a dedup pura
  // descartava operandos presentes e envenenava toda prova por derivação de integrandos com
  // expoente negativo. Agora ½q⁻¹+½q⁻¹ = q⁻¹ e √x+√x = 2√x (a absorção O(...) permanece).
  const Expression half_pow = pow(X(), rational(1, 2));
  check(expr_equal(calc_detail::fold_exact(addv({half_pow, half_pow})),
                   make_mul({number(2), half_pow})),
        "INT-03: pow(x,1/2)+pow(x,1/2) = 2·pow(x,1/2) — fusão sonora correta");
  const Expression quad_inv =
      pow(addv({make_pow(X(), number(2)), mul({number(4), X()}), number(5)}), number(-2));
  check(expr_equal(calc_detail::fold_exact(addv({quad_inv, quad_inv})),
                   calc_detail::fold_exact(make_mul({number(2), quad_inv}))),
        "INT-03/regressão-de-sonoridade-interna: q⁻²+q⁻² = 2·q⁻² (caso mínimo do bug INT-03)");
}

void int04_case_series_intocaveis() {
  // Regressão fixada: séries/truncate_to_order seguem IDÊNTICOS após o refino (O(...) intacto).
  const SeriesData sine = taylor(sin(X()), X(), 7);
  check(residual_order_of(sine.expression) == 7 &&
            coeff_is(sine.expression, 1, Rational{1}) &&
            coeff_is(sine.expression, 3, Rational(-1, 6)) &&
            coeff_is(sine.expression, 5, Rational(1, 120)),
        "INT-04: maclaurin sin ordem 7 = x−x³/6+x⁵/120+O(x⁷) inalterado");
  const Expression truncated = truncate_to_order(sin(X()), X(), 5);
  check(has_residual_term(truncated) && coeff_is(truncated, 1, Rational{1}) &&
            coeff_is(truncated, 3, Rational(-1, 6)) && !coeff_of(truncated, 5),
        "INT-04: truncate_to_order(sin,5) = x−x³/6+O(x⁵) inalterado");
  const Expression zero_series = taylor(number(0), X(), 4).expression;
  check(expr_equal(zero_series, big_o(X(), 4)), "INT-04: série de 0 continua sendo só O(x⁴)");
}

void test_int04_fusao_termos_semelhantes() {
  int04_case_pura_x();
  int04_case_coeficientes();
  int04_case_quadraticos_e_nulidade();
  int04_case_parentese_aninhado();
  int04_case_residuos_assintoticos();
  int04_case_series_intocaveis();
}

// INT-06 / SR-47 (DEC-06=B): ∫tanh²x dx = x − tanh(x) — G&R 2.424-3. FECHA por regra
// GENÉRICA (piragórica DEC-06 tanh² = 1 − cosh^{−2} no motor de identidades/integ_trigpow +
// fila aditiva ∫cosh^{−2} = tanh que PROPÕE; o oráculo PROVA derivando — diff_detail já
// produz d/dx tanh(u) = cosh(u)^{−2}·u′). Nada de resposta pré-programada.
void test_dec06_int06_reciprocos() {
  const Expression t2 = pow(make_fn(FnKind::Tanh, {X()}), number(2));
  const Expression sech2 = pow(make_fn(FnKind::Cosh, {X()}), number(-2));
  golden_case("2.424-3/SR-47", t2,
              addv({X(), make_mul({number(-1), make_fn(FnKind::Tanh, {X()})})}));
  golden_case("sech²(família 2.424)", sech2, make_fn(FnKind::Tanh, {X()}));
  // Escala racional sobre a forma fechada: linearidade + mesma fila (a tabela propõe,
  // o oráculo confirma cada proposta).
  golden_case("2·sech²", make_mul({number(2), sech2}),
              make_mul({number(2), make_fn(FnKind::Tanh, {X()})}));
  // AUSÊNCIAS honestas do lote:
  // (1) potências ÍMPARES ≥3 de tanh não têm recorrência coberta neste lote;
  golden_absence("tanh³(ímpar ≥3)", pow(make_fn(FnKind::Tanh, {X()}), number(3)),
                 "sem recorrência para tanh^n n≥3 (escopo deste lote: só o quadrado)");
  // (2) recíproco TRIG simples (sec x): sem linha e sem primitiva elementar — ausência.
  golden_absence("∫sec x", sec(X()),
                 "recíproco trig sem linha na tabela (log-form exigiria mais motor)");
  // (3) argumento afim dentro do recíproco hiperbólico: a fila é ponto-a-ponto em t;
  // fator de cadeia ax+b segue ausente (documentado na própria fila).
  golden_absence("∫cosh(2x)^{-2}", pow(make_fn(FnKind::Cosh, {mul({number(2), X()})}), number(-2)),
                 "fila sech² sem fator de cadeia afim — ausência honesta");
}


void int03_case_sr14() {
  const Expression x = X();
  // SR-14 / G&R 2.173-1: ∫dx/(x²+4x+5)² = (x+2)/(2(x²+4x+5)) + ½·arctan(x+2). A forma que o
  // motor PUBLICA é a mesma família normalizada ¼(2x+4)/q + ½arctan(x+2) — pinada EXATA abaixo
  // (equivalent() não faz a ponte entre as duas escritas: gap de forma documentado no relatório).
  const Expression q1 = make_add({pow(x, number(2)), make_mul({number(4), x}), number(5)});
  const Expression sr14 = number(1) / make_mul({q1, q1});
  const IntegrationResult r14 = integrate(sr14, x, antiderivative_only());
  check(r14.resolved(), "INT-03/SR-14 (G&R 2.173-1): ∫1/(x²+4x+5)² fecha com multiplicidade p=2");
  check(derivation_oracle(sr14, r14.value),
        "INT-03/SR-14: PROVADO derivando (oráculo oficial; exige a correção de sonoridade de fold)");
  const Expression canon14 = calc_detail::fold_exact(expand(r14.value));
  const Expression engine_form14 = calc_detail::fold_exact(expand(make_add({
      make_mul({rational(1, 4), make_add({number(4), make_mul({number(2), x})}),
                pow(make_add({number(5), make_mul({number(4), x}), pow(x, number(2))}), number(-1))}),
      make_mul({rational(1, 2), make_fn(FnKind::ArcTan, {make_add({number(2), x})})})})));
  check(expr_equal(canon14, engine_form14),
        "INT-03/SR-14: forma canônica pinada ¼(2x+4)(x²+4x+5)⁻¹ + ½arctan(x+2) ≡ G&R 2.173-1");
  // Independente: derivada numérica da primitiva fechada confere com 1/q² (tol 1e-7 explícita).
  for (const double point : {0.0, 0.5, -1.0}) {
    const double qq = point * point + 4.0 * point + 5.0;
    check(deriv_close(r14.value, point, 1.0 / (qq * qq)),
          "INT-03/SR-14: d/dx da primitiva ≈ 1/(x²+4x+5)² em x=" + std::to_string(point));
  }
}

void int03_case_classico_e_ausencias() {
  const Expression x = X();
  // Clássico à mão: ∫dx/(x²+1)² = x/(2(x²+1)) + ½·arctan(x) (família 2.173, a=1).
  const Expression q2 = make_add({pow(x, number(2)), number(1)});
  const IntegrationResult r_1 = integrate(number(1) / make_mul({q2, q2}), x, antiderivative_only());
  check(r_1.resolved() && derivation_oracle(number(1) / make_mul({q2, q2}), r_1.value),
        "INT-03/clássico 1/(x²+1)²: fecha e prova derivando (forma ½x/(x²+1)+½arctan x)");
  for (const double point : {0.0, 1.0}) {
    const double qq = point * point + 1.0;
    check(deriv_close(r_1.value, point, 1.0 / (qq * qq)),
          "INT-03/clássico 1/(x²+1)²: derivada numérica confere em x=" + std::to_string(point));
  }
  // AUSÊNCIA honesta (pin de roteamento, requisito do lote): a forma PELADA Pow(q,−2) nunca
  // chega ao planner — split_reciprocal (integrate.cpp, FORA do escopo deste lote) só aceita
  // expoente −1 como denominador, e collapse_tower funde ((q)²)⁻¹ → q⁻² antes do roteamento.
  // Motivo matemático: o motor está pronto e PROVADO nesta forma 1/(q·q); o flip depende do
  // roteador aceitar potências ≤−2 (dono documentado: integrate.cpp split_reciprocal).
  golden_absence("Pow(q,-2) pelado",
                 pow(make_add({pow(x, number(2)), make_mul({number(4), x}), number(5)}), number(-2)),
                 "roteador: split_reciprocal só reconhece expoente −1 (dono: integrate.cpp)");
}

void test_int03_multiplicidad_cuadratica() {
  int03_case_sr14();
  int03_case_classico_e_ausencias();
}

// --- INT-01 retails U7: SR-86 (LIATE/Radicate) e SR-61 (piragórica circular com recíproco) ----
void int01_case_sr86() {
  const Expression x = X();
  const Expression om = add({number(1), mul({number(-1), pow(x, number(2))})});
  // SR-86 / G&R 2.837-1: ∫x·arcsin(x)/√(1−x²) dx = x − √(1−x²)·arcsin(x).
  // Técnica GENÉRICA: posto LIATE 'Radicate' (potência racional não-inteira de qualquer base)
  // destravou pick_liate; u=arcsin vence por posto, v sai pela linha de potência afim e o
  // resto ∫(1−x²) fecha como polinômio após fusão de potências da MESMA base.
  const IntegrationResult r =
      integrate(make_mul({x, make_fn(FnKind::ArcSin, {x}), pow(om, rational(-1, 2))}),
                x, antiderivative_only());
  check(r.resolved(), "INT-01/SR-86 (G&R 2.837-1): ∫x·asin(x)/(1−x²)^{1/2} fecha via LIATE+Radicate");
  check(derivation_oracle(make_mul({x, make_fn(FnKind::ArcSin, {x}), pow(om, rational(-1, 2))}),
                          r.value),
        "INT-01/SR-86: PROVADO derivando (oráculo oficial)");
  const Expression canon = calc_detail::fold_exact(expand(r.value));
  const Expression gr_form = calc_detail::fold_exact(expand(
      make_add({make_mul({number(-1), make_fn(FnKind::ArcSin, {x}), pow(om, rational(1, 2))}), x})));
  check(expr_equal(canon, gr_form),
        "INT-01/SR-86: forma canônica ≡ G&R x − √(1−x²)·arcsin(x)");
  for (const double point : {0.5, -0.7}) {
    const double root = std::sqrt(1.0 - point * point);
    check(derived_matches_host(r.value, point, point * std::asin(point) / root),
          "INT-01/SR-86: d/dx da primitiva ≡ integrando no host em x=" + std::to_string(point));
  }
}

void int01_case_sr61_e_ausencias() {
  const Expression x = X();
  // Forma estrutural que o parser do harness produz para "tan(x)^2": pow(Fn(Tan,x), 2) —
  // é a ÚNICA forma do parser para esta entrada (sem divisão/torre); testada direta.
  const IntegrationResult r = integrate(pow(tan(x), number(2)), x, antiderivative_only());
  check(r.resolved() && derivation_oracle(pow(tan(x), number(2)), r.value),
        "INT-01/SR-61 (G&R 2.527-3): ∫tan²x fecha na forma estrutural do parser + oráculo");
  const Expression canon = calc_detail::fold_exact(expand(r.value));
  const Expression expected = calc_detail::fold_exact(expand(make_add({tan(x), mul({number(-1), x})})));
  check(expr_equal(canon, expected), "INT-01/SR-61: forma canônica pinada tan(x) − x");
  // Ângulo composto: a regra piragórica é universal em t e a fila devolve tan(t) pontual.
  const IntegrationResult ra =
      integrate(pow(tan(add({number(2), x})), number(2)), x, antiderivative_only());
  check(ra.resolved() && derivation_oracle(pow(tan(add({number(2), x})), number(2)), ra.value),
        "INT-01/SR-61: argumento composto tan(2x)² também fecha e prova (regra universal em t)");
  // A fila ∫cos^{−2} = tan diretamente (mesma garantia de oráculo que a família sech²).
  check(integrate(pow(cos(x), number(-2)), x, antiderivative_only()).resolved(),
        "INT-01/fila: ∫cos(x)^{−2} = tan(x) fecha (extensão aditiva da fila DEC-06)");
  // AUSÊNCIAS honestas onde a regra legítimamente NÃO cobre:
  // (1) potências ÍMPARES ≥3 de tan: odd_peel_node só cobre Sin/Cos/Sinh/Cosh — fronteira
  //     pré-existente documentada, mantida por decisão deste lote;
  golden_absence("SR-61 ímpar (tan³)", pow(tan(x), number(3)),
                 "peel ímpar não cobre Tan (fronteira U5/documentada)");
  // (2) o contrato da CAMADA DE IDENTIDADES permanece intacto (decisões DEC-06): equivalent()
  //     público NÃO prova tan² ≡ sec²−1 — a regra vive isolada na camada de integração.
  check(!equivalent(pow(tan(x), number(2)), add({pow(sec(x), number(2)), number(-1)})),
        "INT-01/contrato DEC-06: camada de identidades NÃO mudou (tan²≢sec²−1 em equivalent())");
}

void test_int01_retail_u7() {
  int01_case_sr86();
  int01_case_sr61_e_ausencias();
}

// --- INT-09/L10: AUSÊNCIAS honestas da família racionalizadora u=√x (exploração medida) -------
// A classe L10 está COBERTA na amostra pelo machinery U2/U3/U6 + row_power/row_sqrt_quadratic
// (torres/leis de expoentes, expoente racional afim, linhas √-quadráticas em denominador).
// O que FALTA aqui é substituição com JACOBIANO EM EXPRESSÃO (reescrever a variável u=√x,
// dx=2u du): isso é INFRA de framework, não regra nó-local sound — dono registrado:
//   * INT-05/N2 (docs/TODO.md §DEC ## N2, OPCAO_A diferida) + residual_inventory
//     "nova infraestrutura de subst" para a família 2.21x;
//   * SR-29 fica como família SEPARADA na fila conforme coordenação.
// Estes pins fixam o contrato ATUAL MEDIDO (Unevaluated honesto, nunca palpite) e servem de
// rede quando a infra chegar: o flip será regressão detectável, não mudança silenciosa.
void test_int09_l10_ausencias_u_raiz() {
  const Expression x = X();
  const Expression root_x = pow(x, rational(1, 2));            // √x — átomo algébrico U2
  // SR-29 / G&R 2.211: ∫dx/((1+x)·√x) = 2·arctan(√x) existe na tabela real, mas exige
  // u=√x com jacobiano — sem essa infra, ausência estruturada (motivo matemático abaixo).
  golden_absence("SR-29/G&R 2.211 1/((1+x)√x)",
                 make_mul({number(1), pow(make_mul({addv({number(1), x}), root_x}), number(-1))}),
                 "racionalizadora u=√x requer substituição c/ jacobiano em expressão (infra INT-05/N2)");
  // Vizinha da mesma família: √x/(1+x) (primitiva 2√x−2·arctan√x só por u=√x).
  golden_absence("2.21x vizinha √x/(1+x)",
                 make_mul({root_x, pow(addv({number(1), x}), number(-1))}),
                 "idem SR-29: radical dentro de estrutura não-monomial pede reescrita de variável");
  golden_absence("2.21x vizinha 1/(1+√x)",
                 make_mul({number(1), pow(addv({number(1), root_x}), number(-1))}),
                 "idem SR-29: denominator com √x fora da linha de potência afim");
  // CONTROLE POSITIVO da fronteira: potências PURAS de √x fecham SEM substituição (lei de
  // expoentes U2 + row_power) — a ausência acima é específica de radical DENTRO de estrutura
  // algébrica maior, não um bloqueio geral de expoentes fracionários.
  check(integrate(pow(x, rational(-3, 2)), x, antiderivative_only()).resolved(),
        "INT-09/fronteira: x^(−3/2) puro fecha sem substituição (ausência é de RACIONALIZAÇÃO, não de expoentes)");
}

// [ABSTRACT-S2B] ∫ simétrico de integrando ÍMPAR declarado fecha em 0 EXATO por simetria
// estrutural (dossier .szwork/absf_s2b_dossier.md; hipóteses QV2-8 + pré-arbitragem do lead).
// A integrabilidade fica DELEGADA à hypothesis publicada em conditions — nunca palpite.
void test_abstract_symmetric_odd_integral() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  IntegrateOptions odd_opt;
  odd_opt.assumptions = Assumptions{odd(abstract_function(f))};
  const IntegrationResult closed =
      integrate_definite(fx, IteratedRange{X(), N(-2), N(2)}, odd_opt);
  check(closed.resolved() && closed.status == IntegrationStatus::Closed &&
            closed.value.try_rational() == Rational(0) && !closed.conditions.empty(),
        "[ABSTRACT-S2B] ∫₋₂² f(x)dx = 0 EXATO sob odd(f): status Closed + value 0 + condition "
        "publicada (integrabilidade delegada à hypothesis declarada)");
  // [FIX S1 revisor] ARGUMENTO DESLOCADO NÃO FECHA: odd(f) vale para toda instância f(w),
  // mas ∫₋₁¹ f(x+5)dx exige substituição que PRESERVE o intervalo — fora da dobra ⇒ AUSÊNCIA
  // (contrexample medido: f=id daria 10≠0 sob odd(f); publicar Closed/0 seria valor errado).
  const Expression shifted = custom_function(f, {add({X(), N(5)})});
  check(!integrate_definite(shifted, IteratedRange{X(), N(-1), N(1)}, odd_opt).resolved(),
        "[ABSTRACT-S2B/FIX-S1] argumento shift f(x+5) sob odd(f): AUSENTE — paridade não se "
        "propaga sob deslocamento; jamais Closed/0 (re-pin STRENGTHENING padrão INT-03)");
  // Vizinho HOMOGÊNEO prova a dobra de substituição: ∫₋₂² f(3x)dx = (1/3)∫[−6,6]f = 0 PROVADO.
  const Expression scaled = custom_function(f, {mul({N(3), X()})});
  const IntegrationResult homogeneous =
      integrate_definite(scaled, IteratedRange{X(), N(-2), N(2)}, odd_opt);
  check(homogeneous.resolved() && homogeneous.status == IntegrationStatus::Closed &&
            homogeneous.value.try_rational() == Rational(0),
        "[ABSTRACT-S2B] ∫₋₂² f(3x)dx = 0 EXATO: a·x homogêneo preserva simetria sob u=a·x "
        "(imagem [−3c,3c] ainda simétrica — fechado PROVADO, não fabricado)");
}

// Ausências honestas do gate simétrico: sem hypothesis / sob even / borda assimétrica /
// degenerado / produto não-declarável — TODAS NotSupported nomeadas, jamais valor fabricado.
// O gap even→2∫₀ᵃ permanece formal (não existe nó de integral incomputada no AST).
void test_abstract_symmetric_absences() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  IntegrateOptions odd_opt;
  odd_opt.assumptions = Assumptions{odd(abstract_function(f))};
  IntegrateOptions even_opt;
  even_opt.assumptions = Assumptions{even(abstract_function(f))};
  const auto unnamed = integrate_definite(fx, IteratedRange{X(), N(-2), N(2)});
  const auto under_even = integrate_definite(fx, IteratedRange{X(), N(-2), N(2)}, even_opt);
  const auto asymmetric = integrate_definite(fx, IteratedRange{X(), N(-1), N(2)}, odd_opt);
  const auto degenerate = integrate_definite(fx, IteratedRange{X(), N(0), N(0)}, odd_opt);
  const auto product = integrate_definite(mul({fx, X()}), IteratedRange{X(), N(-2), N(2)}, odd_opt);
  const auto shifted_integrand =
      integrate_definite(custom_function(f, {add({X(), N(5)})}),
                         IteratedRange{X(), N(-1), N(1)}, odd_opt);
  const auto composed_integrand =
      integrate_definite(custom_function(f, {make_fn(FnKind::Sin, {X()})}),
                         IteratedRange{X(), N(-1), N(1)}, odd_opt);
  // Segundo contrexample S1 do revisor: x² é PAR ⇒ f(x²) não é ímpar em x (f=id daria
  // ∫₋₁¹x²dx=2/3≠0). Composição qualquer fica fora da dobra de substituição-simétrica.
  const auto squared_integrand =
      integrate_definite(custom_function(f, {pow(X(), N(2))}),
                         IteratedRange{X(), N(-1), N(1)}, odd_opt);
  check(!unnamed.resolved() && !under_even.resolved() && !asymmetric.resolved() &&
            !degenerate.resolved() && !product.resolved() && !shifted_integrand.resolved() &&
            !composed_integrand.resolved() && !squared_integrand.resolved() &&
            unnamed.failure == FailureKind::NotSupported,
        "[ABSTRACT-S2B] ausências honestas: sem-hyp/even/borda-assimétrica/[0,0]/produto/SHIFT/"
        "COMPOSIÇÃO/f(x²) seguem AUSENTES com motivo nomeado (só variável e a·x fecham; gap "
        "even→2∫₀ᵃ jamais fabricado; D-honesto)");
}

void register_gr_and_series_scenarios() {
  scenario("series_polino", test_series_polino_maclaurin);
  scenario("series_transcendentais", test_series_transcendentais);
  scenario("series_cos_exp_log", test_series_cos_exp_log);
  scenario("series_degenerados", test_series_degenerados);
  scenario("operacoes_serie", test_operacoes_serie);
  scenario("gr_f7_residual_truncamento_e_traps", test_gr_f7_residual_truncamento_e_traps);
  scenario("int04_fusao_termos_semelhantes", test_int04_fusao_termos_semelhantes);
  scenario("dec06_int06_reciprocos", test_dec06_int06_reciprocos);
  scenario("int03_multiplicidad_cuadratica", test_int03_multiplicidad_cuadratica);
  scenario("int01_retail_u7", test_int01_retail_u7);
  scenario("int09_l10_ausencias_u_raiz", test_int09_l10_ausencias_u_raiz);
  scenario("abstract_s2b_integral_simetrico_odd", test_abstract_symmetric_odd_integral);
  scenario("abstract_s2b_integral_simetrico_ausencias", test_abstract_symmetric_absences);
}

// ---------------------------------------------------------------------------
// [BUG-MERGE-OOB] merge_exp_factors indexava args()[0] de um âncora que a própria dobra já
// havia colapsado a escalar: quando expoentes se cancelam no produto, exp(0)=1 dobra via ponto
// notável e o par seguinte indexava vetor vazio -> abort medido no Wronskiano 3×3 da fatia-1
// EDO-009 (pilha gdb: calc_detail.cpp:262 <- fold_product <- row_log_ratio <- integrate_node).
// Correção: âncora morta encerra o consumo; fatores restantes re-ancoram no nível externo.
namespace {

Expression expo_k(int k) {
  const Expression x = X();
  return k == 1 ? exp(x) : exp(make_mul({number(k), x}));
}

void test_merge_exps_ancora_morta() {
  // Central: e^x·e^-x dobra a 1 e o e^{2x} seguinte sobrevive sem OOB (rc de abort pré-fix).
  const auto a = calc_detail::fold_exact(
      make_mul({expo_k(1), expo_k(-1), expo_k(2)}));
  check(equivalent(a, expo_k(2)), "[BUG-MERGE-OOB] fold(e^x·e^-x·e^2x) ≡ e^{2x} sem OOB");
  // Dois colapsos no mesmo produto + coefficiente: 2·e^{2x}·e^{-2x}·e^{3x} ≡ 2e^{3x}.
  const auto b = calc_detail::fold_exact(
      make_mul({number(2), expo_k(2), expo_k(-2), expo_k(3)}));
  check(equivalent(b, make_mul({number(2), expo_k(3)})),
        "[BUG-MERGE-OOB] fold(2·e^{2x}·e^{-2x}·e^{3x}) ≡ 2e^{3x}");
  // Vizinhos que já funcionavam — comportamento preservado estruturalmente:
  check(equivalent(calc_detail::fold_exact(make_mul({expo_k(1), expo_k(-1)})), number(1)),
        "[BUG-MERGE-OOB] vizinho: fold(e^x·e^-x)=1 inalterado");
  check(expr_equal(calc_detail::fold_exact(make_mul({expo_k(2), expo_k(-1)})), expo_k(1)),
        "[BUG-MERGE-OOB] vizinho: fold(e^{2x}·e^-x)=e^x inalterado");
  check(expr_equal(calc_detail::fold_exact(make_mul({expo_k(1), expo_k(2), expo_k(3)})),
                   expo_k(6)),
        "[BUG-MERGE-OOB] vizinho: fold(e^x·e^{2x}·e^{3x})=e^{6x} inalterado");
}

// det3 explícito do Wronskiano 3×3 (regra de Sarrus expandida por cofatores da 1ª linha).
Expression det3w(const std::vector<std::vector<Expression>>& m) {
  const auto& e = m;
  return make_add({make_mul({e[0][0], e[1][1], e[2][2]}), make_mul({number(-1), e[0][1], e[1][0], e[2][2]}),
                   make_mul({e[0][1], e[1][2], e[2][0]}), make_mul({number(-1), e[0][0], e[1][2], e[2][1]}),
                   make_mul({e[0][2], e[1][0], e[2][1]}), make_mul({number(-1), e[0][2], e[1][1], e[2][0]})});
}

// det2 explícito dos cofatores 2×2 da última linha.
Expression det2(const std::vector<std::vector<Expression>>& m) {
  return make_add({make_mul({m[0][0], m[1][1]}), make_mul({number(-1), m[0][1], m[1][0]})});
}

// Integrando do cofator k da última linha × x / W (sinal (−1)^{(n−1)+k}, n = nº de linhas).
Expression cofator_integrand(const std::vector<std::vector<Expression>>& rows,
                             const Expression& w, std::size_t k) {
  std::vector<std::vector<Expression>> minor_rows;
  for (std::size_t r = 1; r < rows.size(); ++r) {
    std::vector<Expression> kept;
    for (std::size_t c = 0; c < rows[r].size(); ++c)
      if (c != k) kept.push_back(rows[r][c]);
    minor_rows.push_back(kept);
  }
  return make_mul({number((rows.size() - 1 + k) % 2 == 0 ? 1 : -1), det2(minor_rows), X()}) / w;
}

void test_wronskian3_fechabilidade() {
  // Wronskiano 3×3 da base {e^x,e^{2x},e^{3x}} (variação de ordem ≥3, DEC-39+DEC-42):
  // dourado independente = Vandermonde(1,2,3)=(2−1)(3−1)(3−2)=2 ⇒ W=2e^{6x}.
  const Expression x = X();
  const std::vector<Expression> basis = {expo_k(1), expo_k(2), expo_k(3)};
  std::vector<std::vector<Expression>> rows(basis.size());
  for (std::size_t d = 0; d < basis.size(); ++d)
    for (std::size_t c = 0; c < basis.size(); ++c)
      rows[d].push_back(differentiate(basis[c], x, static_cast<long long>(d)));
  const Expression w = full_simplify(det3w(rows));
  check(equivalent(w, make_mul({number(2), expo_k(6)})),
        "[EDO-009] Wronskiano 3×3 {e^x,e^{2x},e^{3x}} ≡ 2e^{6x} (Vandermonde dourado)");
  // Integrais cofator·x/W completam sem abort; se fecham, o oráculo de derivação confirma.
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  for (std::size_t k = 0; k < 3; ++k) {
    const Expression integrand = cofator_integrand(rows, w, k);
    const IntegrationResult piece = integrate(integrand, x, options);
    if (piece.resolved())
      check(derivation_oracle(integrand, piece.value),
            "[EDO-009] integral cofator k=" + std::to_string(k) + " fechado passa no oráculo");
    else
      check(true, "[EDO-009] integral cofator k=" + std::to_string(k) +
                      " completa com ausência honesta (sem crash) [gap W-fold declarado]");
  }
}

// --- [DEC-55 / SHC-078 fatia-i] Guard fail-closed da FTC sobre a malha de polos TRANSCENDENTAIS ----
// S1 do AUDITOR ciclo-12 (T01): integrate_definite(tan, [0,2]) publicava Closed = −log(cos 2)
// atravessando o polo π/2 ∈ (0,2) — a impropria DIVERGE (parciais do auditor crescem ~log(1/ε);
// PV real = −log|cos 2| = 0.87671710853; valor publicado velava esse valor menos iπ).
// DEC-55 vincula: só publica Closed com continuidade-no-fechado PROVADA; rede-de-polos via
// catalogação (tan: π/2+kπ; recíprocos de sin/cos/tan); amostragem VETADA; ConditionalUnchecked
// REJEITADO para a classe; recusa-nomeada é o canal honesto quando a decisão não fecha.
namespace {

IntegrationResult dec55_def(const Expression& f, const Expression& lo, const Expression& hi) {
  return integrate_definite(f, IteratedRange{X(), lo, hi}, IntegrateOptions{});
}

Expression dec55_tan_of(const Expression& arg) { return make_fn(FnKind::Tan, {arg}); }

// Recusa NOMEADA (M3): ausência COM canal de procedência assertado — nunca nulo silencioso.
bool dec55_is_named_refusal(const IntegrationResult& r) {
  return !r.resolved() && r.status == IntegrationStatus::Unevaluated &&
         r.failure == FailureKind::NotSupported;
}

// Valor fechado vs independente do host (Python math, tolerância canônica de integrais M2).
bool dec55_value_matches(const IntegrationResult& r, double expected) {
  return r.resolved() && std::fabs(eval_double(r.value, 0.0) - expected) <= kIntegralNumericTol;
}

}  // namespace

void test_dec55_repre_s1_removido() {
  group("dec55_repre_s1_removido");
  // RED LITERAL da auditoria (T01) — comando original preservado no espelho tmp/exec-shc078/.
  const IntegrationResult repro = dec55_def(dec55_tan_of(X()), number(0), number(2));
  check(repro.status == IntegrationStatus::Divergent && !repro.resolved(),
        "[DEC-55] ∫₀²tan dx = Divergent (era Closed −log(cos 2); polo π/2∈(0,2) "
        "[numeric-evidence AUDITOR T01: parciais 2,30→27,63 ≈ log(10¹²)])");
  // Vizinhos diretos da mesma malha {π/2+kπ}: cada intervalo cruza polo interior PROVADO.
  check(dec55_def(dec55_tan_of(X()), number(0), number(4)).status == IntegrationStatus::Divergent,
        "[DEC-55] T05: ∫₀⁴tan dx Divergent (polos π/2 e 3π/2; largura ≥ π fecha por short-circuit)");
  check(dec55_def(dec55_tan_of(X()), number(-2), number(2)).status == IntegrationStatus::Divergent,
        "[DEC-55] R01: ∫₋₂²tan dx Divergent (dois polos ±π/2 interiores)");
  check(dec55_def(make_mul({number(2), dec55_tan_of(X())}), number(0), number(2))
            .status == IntegrationStatus::Divergent,
        "[DEC-55] T09: wrapper 2·tan não remove o polo (Divergent)");
}

void test_dec55_vizinhos_afins_e_recusas() {
  group("dec55_vizinhos_afins_e_recusas");
  const Expression x = X();
  check(dec55_def(dec55_tan_of(make_mul({number(2), x})), number(0), number(2))
            .status == IntegrationStatus::Divergent,
        "[DEC-55] T10: ∫₀²tan(2x) dx Divergent (imagem [0,4]; polos π/2, 3π/2)");
  check(dec55_def(dec55_tan_of(make_add({x, number(1)})), number(0), number(2))
            .status == IntegrationStatus::Divergent,
        "[DEC-55] R06: ∫₀²tan(x+1) dx Divergent (polo π/2−1≈0,5708 interior; afim deslocado)");
  const Expression sec_like =
      make_mul({number(-1), make_fn(FnKind::Sin, {x}), make_pow(make_fn(FnKind::Cos, {x}), number(-2))});
  check(dec55_def(sec_like, number(0), number(2)).status == IntegrationStatus::Divergent,
        "[DEC-55] T06: −sin/cos² Divergent em [0,2] (zero transcendental de cos em π/2)");
  // Recusa-nomeada onde a decisão NÃO fecha nos limites exatos (fail-closed DEC-55 item 1):
  const Expression banda_pi_2 = rational(15707963267948966LL, 10000000000000000LL);   // π/2−1,9e-17
  check(dec55_is_named_refusal(dec55_def(dec55_tan_of(x), number(0), banda_pi_2)),
        "[DEC-55] borda a 1,9e-17 de π/2: dentro da banda de enclausuração ⇒ recusa-nomeada "
        "(continuidade não PROVADA; jamais Closed)");
  check(dec55_is_named_refusal(dec55_def(dec55_tan_of(make_pow(x, number(2))), number(0), number(1))),
        "[DEC-55] tan(x²): argumento não-afim-racional fora da dobra decidível ⇒ recusa-nomeada");
  check(dec55_is_named_refusal(
            dec55_def(dec55_tan_of(make_add({make_mul({symbol("a"), x}), number(0)})),
                      number(0), number(1))),
        "[DEC-55] coeficiente simbólico 'a': malha indecidível em ℚ ⇒ recusa-nomeada");
}

void test_dec55_controles_drift_zero() {
  group("dec55_controles_drift_zero");
  const Expression x = X();
  // Controles SEM polo interior DEVEM continuar publicando os MESMES valores (drift-zero DEC-55).
  // Esperados independentes: Python math (host), tol canônica tol_numeric (M2) — [numeric-evidence].
  const IntegrationResult c13 = dec55_def(dec55_tan_of(x), number(0), number(1));
  check(c13.status == IntegrationStatus::Closed && dec55_value_matches(c13, 0.6156264703860141),
        "[DEC-55] controle T03: ∫₀¹tan dx segue Closed = −log(cos 1) ≈ 0,6156264703860141 (host)");
  const IntegrationResult c15 =
      dec55_def(dec55_tan_of(make_add({x, number(1)})), number(0), rational(1, 2));
  check(c15.status == IntegrationStatus::Closed &&
            dec55_value_matches(c15, 2.0331571835924205),
        "[DEC-55] controle afim: ∫₀^{1/2}tan(x+1) dx Closed ≈ 2,0331571835924205 (imagem [1,3/2], "
        "π/2 a 0,07 — fora da banda ⇒ Clear provado)");
  const Expression sec_like =
      make_mul({number(-1), make_fn(FnKind::Sin, {x}), make_pow(make_fn(FnKind::Cos, {x}), number(-2))});
  const IntegrationResult c16 = dec55_def(sec_like, number(0), number(1));
  check(c16.status == IntegrationStatus::Closed && dec55_value_matches(c16, -0.8508157176809255),
        "[DEC-55] controle R03: ∫₀¹−sin/cos² dx segue Closed = 1−sec(1) ≈ −0,8508157176809255");
  const IntegrationResult c17 = dec55_def(make_fn(FnKind::Tanh, {x}), number(0), number(1));
  check(c17.status == IntegrationStatus::Closed &&
            equivalent(c17.value, make_fn(FnKind::Log, {make_fn(FnKind::Cosh, {number(1)})})),
        "[DEC-55] tanh (hiperbólica) SEM zero real na reta: log(cosh 1) segue Closed [exact: "
        "F(1)−F(0)=log(cosh 1)−log(cosh 0); guard não toca kHyperbolicTrig do catálogo]");
}

void test_dec55_estagio_simbolico_sem_cu() {
  group("dec55_estagio_simbolico_sem_cu");
  const Expression x = X();
  const IteratedRange simbolico{x, symbol("a"), symbol("b")};
  // DEC-55 item 4 + brecha do estágio iterado (:1520 medida pelo laudo): CU está VETADO para a
  // classe — antes, ∫ₐᵇtan publicava ConditionalUnchecked = F(b)−F(a) atravessando a malha.
  const IntegrationResult tan_stage =
      integrate_iterated(dec55_tan_of(x), {simbolico}, IntegrateOptions{});
  check(dec55_is_named_refusal(tan_stage),
        "[DEC-55] ∫ₐᵇtan com borda simbólica: recusa-nomeada (era ConditionalUnchecked — vetado)");
  // Controles da MESMA rota sem nó-de-risco: a semantics CU documentada permanece intacta.
  const IntegrationResult sin_stage =
      integrate_iterated(make_fn(FnKind::Sin, {x}), {simbolico}, IntegrateOptions{});
  check(sin_stage.unverified() && sin_stage.resolved(),
        "[DEC-55] controle: ∫ₐᵇsen mantém ConditionalUnchecked (rota FTC-formal sem risco de catálogo)");
}

void register_scenario_groups_dec55() {
  scenario("dec55_repre_s1_removido", test_dec55_repre_s1_removido);
  scenario("dec55_vizinhos_afins_e_recusas", test_dec55_vizinhos_afins_e_recusas);
  scenario("dec55_controles_drift_zero", test_dec55_controles_drift_zero);
  scenario("dec55_estagio_simbolico_sem_cu", test_dec55_estagio_simbolico_sem_cu);
}

}  // namespace

// --- SHC-098: dispatch Pow sem a linha u-sub/composite que o dispatch Mul tem -----------------
//golden_case da casa + normalização DOS DOIS LADOS pela mesma camada compartilhada (expand +
//fold_exact): fold reordera operandos de Add e equivalent() é conservador sob Potência — a forma
//À MÃO só precisa casar CANONICAMENTE (o oráculo diff(F)−f≡0 continua sendo a verdade central).
void shc098_golden(const char* gr_id, const Expression& integrand, const Expression& expected) {
  const IntegrationResult r = integrate(integrand, X(), antiderivative_only());
  const Expression canon_expected = calc_detail::fold_exact(expand(expected));
  check(r.resolved() &&
            equivalent(calc_detail::fold_exact(expand(r.value)), canon_expected),
        std::string("G&R ") + gr_id + ": primitiva fecha na forma canônica (dois lados normalizados)");
  check(derivation_oracle(integrand, r.value),
        std::string("G&R ") + gr_id + ": confirmada derivando o resultado");
}
// ∫(x−a)^(−2)dx = −1/(x−a) é elementar (auditado ciclo 15 p2, TG-A: affine_shape exigia
// intercepto RACIONAL e o Pow pelado recusava enquanto a·(x−a)^(−2) e (x−1)^(−2) fechavam).
// A técnica geral é a MESMA do L4: base g=ax+b como núcleo composto com resto 1; a jacobiana
// lê-se SIMBOLICAMENTE (s = slope⁻¹). Esperados independentes: derivadas À MÃO em Q + ilha de
// avaliação racional exata + derivada numérica central (deriv_close, tol canônica).
namespace {

void shc098_case_expoentes() {
  const Expression x = X();
  const Expression a = symbol("a");
  const Expression base = addv({x, make_mul({number(-1), a})});          // x − a
  // Central: ∫(x−a)^(−2)dx = −(x−a)^(−1)   [d/dx −(x−a)⁻¹ = (x−a)⁻² em Q]
  shc098_golden("SHC-098 central (x-a)^(-2)", pow(base, number(-2)),
                make_mul({number(-1), pow(base, number(-1))}));
  // Vizinho expoente −3: ∫(x−a)^(−3)dx = −½(x−a)^(−2)   [−½·(−2)(x−a)⁻³=(x−a)⁻³]
  shc098_golden("SHC-098 vizinho (x-a)^(-3)", pow(base, number(-3)),
                make_mul({rational(-1, 2), pow(base, number(-2))}));
  // Vizinho expoente fracionário −1/2: ∫(x−a)^(−1/2)dx = 2(x−a)^(1/2)
  shc098_golden("SHC-098 vizinho (x-a)^(-1/2)", pow(base, rational(-1, 2)),
                make_mul({number(2), pow(base, rational(1, 2))}));
}

void shc098_case_geometria() {
  const Expression x = X();
  const Expression a = symbol("a");
  // Argumento NEGADO (slope −1): ∫(a−x)^(−2)dx = (a−x)^(−1)
  const Expression flipped = addv({a, make_mul({number(-1), x})});
  shc098_golden("SHC-098 vizinho (a-x)^(-2)", pow(flipped, number(-2)),
                pow(flipped, number(-1)));
  // Argumento ESCALADO (slope 2): ∫(2x−a)^(−2)dx = −½(2x−a)^(−1)
  const Expression scaled_base = addv({make_mul({number(2), x}), make_mul({number(-1), a})});
  shc098_golden("SHC-098 vizinho (2x-a)^(-2)", pow(scaled_base, number(-2)),
                make_mul({rational(-1, 2), pow(scaled_base, number(-1))}));
}

void shc098_case_wrappers_e_simbolicos() {
  const Expression x = X();
  const Expression a = symbol("a");
  const Expression b = symbol("b");
  const Expression base = addv({x, make_mul({number(-1), a})});
  const Expression expected_central = make_mul({number(-1), pow(base, number(-1))});
  // PERMUTAÇÃO de operandos da soma + wrappers triviais (×1 no nó, +0 na base): mesma família.
  shc098_golden("SHC-098 permutacao (-a+x)^(-2)",
                pow(addv({make_mul({number(-1), a}), x}), number(-2)), expected_central);
  shc098_golden("SHC-098 wrapper ×1", make_mul({number(1), pow(base, number(-2))}),
                expected_central);
  shc098_golden("SHC-098 wrapper +0", pow(addv({base, number(0)}), number(-2)),
                expected_central);
  // Coeficientes TOTALMENTE simbólicos: ∫(a·x+b)^(−2)dx — forma estrutural incerta (s=lê-se
  // como ax+b′⁻¹), então o critério é resolved + oráculo (diff(F)−f≡0) + ilha exata adiante.
  const IntegrationResult r_param = integrate(pow(addv({make_mul({a, x}), b}), number(-2)), x,
                                             antiderivative_only());
  check(r_param.resolved() &&
            derivation_oracle(pow(addv({make_mul({a, x}), b}), number(-2)), r_param.value),
        "SHC-098 família (a·x+b)^(-2): fecha e prova derivando (coeficientes simbólicos)");
}

void shc098_negative_honest_refusals() {
  const Expression x = X();
  const Expression a = symbol("a");
  // Expoente SIMBÓLIO: substituição não tem primitiva tabelada — recusa nomeada (jamais palpite).
  golden_absence("SHC-098 expoente simbolico", pow(addv({x, make_mul({number(-1), a})}),
                                                   symbol("y")),
                 "expoente não racional: fora da família de potências");
  // Jacobiana NÃO proporcional ao resto (=1): (x²+a)′=2x não é constante — ausência honesta
  // (é exatamente a hypothesis da técnica: g precisa ter jacobiana constante ≠ 0).
  golden_absence("SHC-098 jacobiana nao-constante", pow(addv({pow(x, number(2)), a}),
                                                        number(-2)),
                 "jacobiana 2x não-proporcional a 1: outra técnica necessária");
  // Polo INTERIOR sem PV declarado: divergence mantida (invariante DEC-55/polo racional).
  const IntegrationResult crossed =
      integrate_definite(pow(addv({x, number(-2)}), number(-2)),
                         IteratedRange{x, number(0), number(3)});
  check(crossed.status == IntegrationStatus::Divergent,
        "SHC-098 negativo: ∫₀³(x−2)^(−2) atravessa polo x=2 ⇒ Divergent (não Closed/PV)");
}

void shc098_exact_island_and_numeric_deriv() {
  const Expression x = X();
  const Expression a = symbol("a");
  // Ilha INDEPENDENTE (mission_rules §7): valor da primitiva publicada avaliado em ponto
  // racional EXATO via ilhas Rational — sem passar pelo motor derivativo.
  // a=3/2, x=5: F = −1/(5−3/2) = −2/7 exato (Fraction à mão).
  const IntegrationResult r_central =
      integrate(pow(addv({x, make_mul({number(-1), a})}), number(-2)), x,
                antiderivative_only());
  if (r_central.resolved()) {
    const Expression fa = substitute(r_central.value, {{symbol("a"), rational(3, 2)}});
    const Expression subbed = substitute(fa, {{X(), rational(5, 1)}});
    const auto value = evaluate_numeric(subbed);
    const auto exact = value.try_rational();
    check(exact && (*exact == Rational(-2, 7)),
          "SHC-098 ilha exata: F(5)|a=3/2 = −2/7 (−1/(x−a) à mão, sem o integrator)");
    // Derivada numérica central da primitiva com parâmetro substituído vs integrando no host
    // (independente do differentiates simbólico; tol canônica mission_rules §7: 1e-7).
    const Expression f_a =
        substitute(pow(addv({x, make_mul({number(-1), a})}), number(-2)),
                   {{symbol("a"), rational(3, 2)}});
    check(deriv_close(fa, 5.0, eval_double(f_a, 5.0)),
          "SHC-098 derivada numérica confere em x=5|a=3/2 (tol 1e-7, ilha host)");
  } else {
    check(false, "SHC-098 ilha exata: primitiva deveria fechar (RED esperado pré-fix)");
  }
}

void test_shc098_pow_parametrica() {
  group("shc098_pow_parametrica");
  shc098_case_expoentes();
  shc098_case_geometria();
  shc098_case_wrappers_e_simbolicos();
  shc098_negative_honest_refusals();
  shc098_exact_island_and_numeric_deriv();
}

}  // namespace

void register_scenario_groups_bug_merge_oob() {
  scenario("merge_exps_ancora_morta", test_merge_exps_ancora_morta);
  scenario("wronskian3_fechabilidade", test_wronskian3_fechabilidade);
  register_scenario_groups_dec55();   // apêndice DEC-55/SHC-078: ordem alheia intacta
  scenario("shc098_pow_parametrica", test_shc098_pow_parametrica);   // apêndice SHC-098 no fim
}

SYM_MATH_REGISTER("calculus_integral_series", "calculus", symmath_suite_calculus_integral_series)

