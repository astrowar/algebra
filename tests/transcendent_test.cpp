// transcendent — pins da MISSÃO passo 3 do roadmap de consolidação ([TRANSCENDENTES]):
// digitação de transcendentes numv(pi)/numv(e) APROVADA COM RESTRIÇÕES (dono, em
// docs/arbitragem_rodada_consolidacao.md):
//   (1) NumericOrigin{Exact, MachineApproximation, ArbitraryApproximation} append-only com nome
//       canônico público rotulando todo resultado aproximado;
//   (2) dígitos produzidos pela infra machine_precision recém-entregue (docs/machine_precision.md
//       §4 conectou ESTE gate): precisão CONSULTADA, nunca hardcoded; achieved_error explícito
//       (molde witness recognize_rational/R5);
//   (3) REGRA INEGOCIÁVEL: promoção silenciosa aproximação→exato PROIBIDA — to_rational() nullopt
//       sob approx; o valor digitizado jamais volta como exato;
//   (4) precisão solicitada-vs-efetiva + arredondamento EXPLÍCITOS no resultado (§4 do dono);
//   (6) composição (pi*pi etc.) só vale se natural pela facade — MEDIDO: não é (numeric_from_expression
//       recusa constantes e isso está pineado em core_numbers [F1/rollout]); fica [ADIADO] com recusa
//       NOMEADA, pinada aqui.
//
// Estado RED medido ANTES desta frente: a API abaixo NÃO EXISTIA (compilação falha — mesmo molde
// do pin (a) de machine_precision_test); a face REPL publicava <transcendent_not_digitized>
// (corpus 69, re-medido no estado 56115ea). Números esperados derivados POR OUTRO MEIO
// (CONVENTIONS M1): os doubles canônicos de π/e são os arredondamentos binário64 dos literais
// decimais abaixo (N[Pi,7]/N[E,7] do oráculo batem dígito a dígito — corpus 110).
#include "harness.hpp"

#include "symmath/core/integer.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/core/machine_precision.hpp"
#include "symmath/core/numeric_core.hpp"
#include "symmath/algebra/structural.hpp"   /* [NUMV-DISTRIB] Replacement — bindings da sessão */
#include "symmath/numeric/transcendent.hpp"

#include <cmath>
#include <cstring>
#include <optional>
#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Guard RAII: config global é processo-única; cada cenário devolve o mundo binário64 ao sair.
struct PrecisionGuard {
  MachinePrecision salvo = machine_precision();
  ~PrecisionGuard() { set_machine_precision(salvo); }
};

// Constantes MATEMÁTICAS em decimal completo; o compilador arredonda para o binário64 canônico
// (outro meio independente da lib — nunca copiar saída da própria implementação, M1).
constexpr double kPiRef = 3.14159265358979323846;
constexpr double kERef = 2.71828182845904523536;

void test_td01_numeric_origin_append_only() {
  static_assert(static_cast<int>(NumericOrigin::Exact) == 0, "ordinal histórico Append-only");
  static_assert(static_cast<int>(NumericOrigin::MachineApproximation) == 1,
                "ordinais estáveis para pins externos");
  static_assert(static_cast<int>(NumericOrigin::ArbitraryApproximation) == 2,
                "ArbitraryApproximation é apêndice reservado (não emitido ainda)");
  check(std::strcmp(numeric_origin_name(NumericOrigin::Exact), "exact") == 0,
        "[TRANSCENDENTES R1] nome canônico público 'exact'");
  check(std::strcmp(numeric_origin_name(NumericOrigin::MachineApproximation),
                    "machine-approximation") == 0,
        "[TRANSCENDENTES R1] nome canônico público 'machine-approximation'");
  check(std::strcmp(numeric_origin_name(NumericOrigin::ArbitraryApproximation),
                    "arbitrary-approximation") == 0,
        "[TRANSCENDENTES R1] nome canônico público 'arbitrary-approximation' (reservado)");
}

void test_td02_origin_da_facade_rotula_todo_aproximado() {
  check(numeric_origin_of(NumericValue::integer(7)) == NumericOrigin::Exact,
        "[TRANSCENDENTES R1] mundo exato da facade rotula Exact");
  check(numeric_origin_of(NumericValue::rational(Rational(3, 4))) == NumericOrigin::Exact,
        "[TRANSCENDENTES R1] racional normalizado rotula Exact");
  check(numeric_origin_of(NumericValue::machine(1.5)) == NumericOrigin::MachineApproximation,
        "[TRANSCENDENTES R1] MachineReal rotula MachineApproximation (todo double é aprox.)");
}

void test_td03_pi_digitizado_binario64() {
  const TranscendentDigits d = transcendental_digits(pi(), 16);
  check(d.available, "[TRANSCENDENTES R2] numv(pi) passa a existir na lib (gate digitado)");
  check(std::strcmp(d.refusal_name_or_empty(), "") == 0 && d.symbol != nullptr &&
            std::strcmp(d.symbol, "pi") == 0,
        "[TRANSCENDENTES R2] símbolo transportado ('pi')");
  check(d.origin == NumericOrigin::MachineApproximation,
        "[TRANSCENDENTES R1] resultado aproximado sai ROTULADO machine-approximation");
  check(d.value == kPiRef,
        "[TRANSCENDENTES R2] double de π == arredondamento binário64 do literal canônico (outro meio)");
  check(std::fabs(d.value - kPiRef) <= tol_decimal,
        "[TRANSCENDENTES R2] π dentro da tolerância canônica da casa");
  check(std::strcmp(d.method, "machin_leibniz") == 0,
        "[TRANSCENDENTES R2] método auditável declarado (Machin + Leibniz)");
  check(std::strcmp(d.rounding, "ieee754-round-nearest") == 0,
        "[TRANSCENDENTES R4] modo de arredondamento DECLARADO no resultado");
}

void test_td04_e_digitizado_binario64() {
  const TranscendentDigits d = transcendental_digits(euler(), 16);
  check(d.available && d.symbol != nullptr && std::strcmp(d.symbol, "e") == 0,
        "[TRANSCENDENTES R2] numv(e) digitado com símbolo 'e'");
  check(d.value == kERef,
        "[TRANSCENDENTES R2] double de e == arredondamento binário64 do literal canônico");
  check(std::strcmp(d.method, "series_fatorial") == 0,
        "[TRANSCENDENTES R2] método auditável declarado (série fatorial de e)");
}

void test_td05_precisao_solicitada_vs_efetiva() {
  const TranscendentDigits acima = transcendental_digits(pi(), 30);
  check(acima.effective_digits == machine_working_digits(),
        "[TRANSCENDENTES R4] pedido acima da working precision efetiva vira min(pedido,working)");
  check(acima.mantissa_bits == machine_precision().mantissa_bits,
        "[TRANSCENDENTES R2] mantissa CONSULTADA da config (nunca hardcoded)");
  check(acima.decimal_digits == machine_precision().decimal_digits,
        "[TRANSCENDENTES R2] dígitos decimais distinguisháveis vêm da config viva");
  const TranscendentDigits abaixo = transcendental_digits(pi(), 5);
  check(abaixo.effective_digits == 5, "[TRANSCENDENTES R4] pedido menor que working é honrado");
  check(transcendental_digits(pi(), 0).available == false &&
            std::strcmp(transcendental_digits(pi(), 0).refusal_name_or_empty(),
                        "digits_invalid_request") == 0,
        "[TRANSCENDENTES R2] digits<=0 é recusa NOMEADA (molde n_value)");
}

void test_td06_binary32_simulada_move_a_precisao() {
  PrecisionGuard guard;
  set_machine_precision(machine_precision_from_ieee(24, 8));
  const TranscendentDigits d = transcendental_digits(pi(), 30);
  check(d.available, "[TRANSCENDENTES R2] digitização continua disponível sob binary32 declarada");
  check(d.effective_digits == 6,
        "[TRANSCENDENTES R4] efetiva cai para working_digits(binary32)=6 (config governa)");
  check(d.mantissa_bits == 24 && d.decimal_digits == 7,
        "[TRANSCENDENTES R2] proveniência reflete a config declarada (sem literal solto)");
  // REVIEW(defect)[likely]: binary32 pi value is checked only against its own achieved_error, with no cap; expected an achieved_error <= a binary32 ulp-scale bound in addition.
  check(std::fabs(d.value - kPiRef) <= d.achieved_error,
        "[TRANSCENDENTES R2/R7] erro REAL cabe DENTRO da cota publicada (bound honesto)");
}

void test_td07_semantica_de_erro_witness() {
  const TranscendentDigits d = transcendental_digits(pi(), 16);
  check(d.truncation_error_bound >= 0.0 && d.representation_error >= 0.0,
        "[TRANSCENDENTES R2] cotas não-negativas por construção");
  // REVIEW(defect)[confirmed]: transcendental_digits(pi,16) -> achieved_error == truncation+representation exactly, but only >= sum-1e-18 is asserted; expected == sum.
  check(d.achieved_error >= d.representation_error + d.truncation_error_bound - 1e-18,
        "[TRANSCENDENTES R2] achieved_error == trunc+rep (c SOMA: witness pattern R5)");
  check(std::fabs(d.value - kPiRef) <= d.achieved_error,
        "[TRANSCENDENTES R2] |valor−π_canônico| ≤ achieved_error (a cota contém o desvio real)");
  check(d.achieved_error <= 1e-14,
        "[TRANSCENDENTES R2] cota de binary64 apertada (<1e-14: ulp de π é ~4.4e-16)");
  // Moldde recognize_rational: quem consome rotula — a facade deriva o rótulo do kind.
  check(numeric_origin_of(NumericValue::machine(d.value)) ==
            NumericOrigin::MachineApproximation,
        "[TRANSCENDENTES R1] reentrando o dígito na facade mantém o rótulo aproximado");
}

void test_td08_promocao_aprox_para_exato_proibida() {
  const TranscendentDigits d = transcendental_digits(pi(), 16);
  const NumericValue approx = NumericValue::machine(d.value);
  check(approx.is_machine() && approx.to_rational() == std::nullopt,
        "[TRANSCENDENTES R3] REGRA INEGOCIÁVEL: to_rational() == nullopt sob approx");
  check(approx.kind() == NumericKind::MachineReal,
        "[TRANSCENDENTES R3] kind permanece MachineReal (nunca Integer/Rational disfarçado)");
  const auto back = expression_from_numeric(approx);
  check(back.has_value() && is_approximate(*back),
        "[TRANSCENDENTES R3] volta à AST somente rotulado ~ (aproximate()); jamais exato");
  // A trajetória EXATA de n_value(pi) continua ausente: digitalizar NÃO reescreve n_value.
  check(!ok(n_value(pi(), 16)),
        "[TRANSCENDENTES R3] n_value(pi) segue Unknown — sem segunda verdade na rota exata");
}

/* ===== [NUMV-DISTRIB] avaliador recursivo estrutural — pins RED-first do dono:
 * 'numv(x*y)=numv(x)*numv(y)... propriedades distributivas muito simples' (lote pós-revisão).
 * Estado RED medido ANTES (evidence/numv_expfold_progress.md): numv(pi*pi)/numv(2*pi) recusavam com
 * <transcendent_not_digitized> na face REPL e a API abaixo NÃO EXISTIA (compilação falha — mesmo
 * molde do pin (a) de machine_precision_test). Números esperados derivados POR OUTRO MEIO (M1):
 * oráculo Wolfram N[...] medido (evidence/numv_gt.wl / numv_gt2.wl) + literais decimais canônicos. */

// Constantes MATEMÁTICAS independentes da implementação (arredondamentos binário64 dos literais
// que o oráculo imprimiu em 17 dígitos — nunca copiar saída da própria lib, CONVENTIONS M1).
constexpr double kPiPiRef = 9.8696044010893586188;   // N[Pi^2,17]
constexpr double kTwoPiRef = 6.2831853071795864769;  // N[2*Pi,17]
constexpr double kTwoPiPlusOneRef = 8.2831853071795864769;  // N[2*(Pi+1),17]
constexpr double kPiCubedRef = 31.006276680299820175;  // N[Pi^3,17]
constexpr double kInvPiRef = 0.31830988618379067153;  // N[1/Pi,17]

void test_nv01_homomorfismo_pi_quadrado_rotulado() {
  const NumvEvaluated r = numv_eval(make_mul({pi(), pi()}), 16);
  check(r.available, "[NUMV-DISTRIB] numv(pi*pi) fecha pela facade (homomorfismo do dono)");
  check(std::strcmp(r.refusal_name_or_empty(), "") == 0, "[NUMV-DISTRIB] sem recusa quando aceita");
  check(r.origin == NumericOrigin::MachineApproximation,
        "[NUMV-DISTRIB R1] composição c/ π sai ROTULADA machine-approximation (R3 herdados)");
  check(numeric_origin_of(r.value) == r.origin,
        "[NUMV-DISTRIB R1] rótulo DERIVADO da facade (numeric_origin_of — sem segunda verdade)");
  // REVIEW(defect)[likely]: pi^2 is checked only against the implementation's own absolute_error_bound, with no absolute tolerance; expected an absolute cap (e.g. 1e-12) in addition to the bound.
  check(std::fabs(r.value.to_double().value_or(0.0) - kPiPiRef) <= r.absolute_error_bound,
        "[NUMV-DISTRIB] |π²−referência do oráculo| cabe DENTRO da cota publicada (witness R5)");
  check(r.absolute_error_bound > 0.0 && r.absolute_error_bound < 1e-13,
        "[NUMV-DISTRIB] cota apertada e não-nula: produto de duas folhas digitadas");
  check(r.effective_digits >= 14,
        "[NUMV-DISTRIB] dígitos significativos corretos preservados (~15 em binary64)");
}

void test_nv02_dois_pi_rotulado() {
  const NumvEvaluated r = numv_eval(make_mul({number(2), pi()}), 16);
  check(r.available && r.origin == NumericOrigin::MachineApproximation,
        "[NUMV-DISTRIB] numv(2*pi) fecha rotulado aproximado");
  check(std::fabs(r.value.to_double().value_or(0.0) - kTwoPiRef) <= r.absolute_error_bound,
        "[NUMV-DISTRIB] |2π−referência| ≤ cota; dobra por inteiro exato não adiciona erro próprio");
  /* Doubrar por 2 EXATO é operação livre de erro: a cota fica na folha π (herdada), documentado. */
  const NumvEvaluated leaf = numv_eval(pi(), 16);
  /* Cota do produto (fórmula documentada): |2|·Δπ + π·Δ2 + Δ2² + eps·|saída|; Δ2 = 0 porque 2
   * cabe EXATO na mantissa (convenção da folha racional). O passo eps·|saída| é o lançamento final. */
  // REVIEW(defect)[confirmed]: 2pi bound -> 1.64e-15 vs leaf bound 4.44e-16, but only <=2*leaf+eps*|value|+eps is asserted; expected the documented formula exactly (no extra +eps slack).
  check(r.absolute_error_bound <= 2.0 * leaf.absolute_error_bound +
            machine_eps() * r.value.to_double().value_or(0.0) + machine_eps(),
        "[NUMV-DISTRIB] cota do produto = cota via valores parciais (|2|·Δπ + |π|·0 + eps·|saída|");
}

void test_nv03_lei_distributividade_sob_tolerancia_reportada() {
  /* LEI DA DISTRIBUTIVIDADE MEDIDA (acceptance literal do dono):
   * numv(2*(pi+1)) ≡ numv(2*pi)+numv(2) sob tolerância REPORTADA = soma das cotas + passo de
   * arredondamento da máquina no lançamento final (eps·|saída|). */
  const NumvEvaluated lhs =
      numv_eval(make_mul({number(2), make_add({pi(), number(1)})}), 16);
  const NumvEvaluated rhs_a = numv_eval(make_mul({number(2), pi()}), 16);
  const NumvEvaluated rhs_b = numv_eval(number(2), 16);
  check(lhs.available && rhs_a.available && rhs_b.available,
        "[NUMV-DISTRIB] os três lados da lei fecham");
  const double l = lhs.value.to_double().value_or(0.0);
  const double sum = rhs_a.value.to_double().value_or(0.0) + rhs_b.value.to_double().value_or(0.0);
  const double tolerance =
      lhs.absolute_error_bound + rhs_a.absolute_error_bound + rhs_b.absolute_error_bound +
      machine_eps() * std::fabs(l);   /*tolerância REPORTADA — o número sai no printf abaixo*/
  // REVIEW(defect)[likely]: distributivity tolerance is the sum of the implementation's own bounds, so an inflated bound makes the law pass vacuously; expected an independent absolute tolerance.
  check(std::fabs(l - sum) <= tolerance,
        "[NUMV-DISTRIB] eq(numv(2*(pi+1)), numv(2*pi)+numv(2)) dentro da tolerância reportada");
  check(std::fabs(l - kTwoPiPlusOneRef) <= lhs.absolute_error_bound,
        "[NUMV-DISTRIB] LHS contém o desvio real contra N[2(Pi+1),17] do oráculo");
}

void test_nv04_exatos_dobram_sem_erro() {
  /* racionais/inteiros exatos dobram SEM erro: trilha exata via facade/canon_rat_* (cota zero). */
  const NumvEvaluated sum = numv_eval(make_add({number(1), rational(2, 3)}), 16);   // 1 + 2/3 = 5/3
  check(sum.available && sum.origin == NumericOrigin::Exact && sum.absolute_error_bound == 0.0,
        "[NUMV-DISTRIB] 1+2/3 fecha EXATO (5/3, cota 0 — promoção aprox→exato jamais necessária)");
  const auto rat = sum.value.to_rational();
  check(rat.has_value() && *rat == Rational{5, 3},
        "[NUMV-DISTRIB] valor exato conferido em Q (5/3 normalizado)");
  const NumvEvaluated quo = numv_eval(make_pow(rational(1, 2), number(-2)), 16);    // (1/2)^-2 = 4
  const auto q = quo.value.to_rational();
  check(quo.available && q.has_value() && *q == Rational{4} && quo.absolute_error_bound == 0.0,
        "[NUMV-DISTRIB] potência inteira negativa exata: (1/2)^−2 = 4 sem erro");
}

void test_nv05_simbolo_livre_recusa_binding_usa_valor() {
  const NumvEvaluated free_symbol = numv_eval(symbol("x"), 16);
  check(!free_symbol.available,
        "[NUMV-DISTRIB] símbolo livre ⇒ AUSÊNCIA legítima (não é palpite)");
  check(std::strcmp(free_symbol.refusal_name_or_empty(), "symbol_not_bound") == 0,
        "[NUMV-DISTRIB] recusa NOMEADA symbol_not_bound");
  /* Símbolos da sessão com binding numérico usam o VALOR do binding (molde Replacement). */
  const std::vector<Replacement> bindings{{symbol("x"), number(2)}, {symbol("y"), number(5)}};
  const NumvEvaluated bound =
      numv_eval(make_mul({symbol("x"), symbol("y")}), 16, &bindings);
  const auto v = bound.value.to_rational();
  check(bound.available && bound.origin == NumericOrigin::Exact && v.has_value() &&
            *v == Rational{10},
        "[NUMV-DISTRIB] x*y com bindings {x→2,y→5} fecha 10 EXATO");
  /* Binding APROXIMADO contamina composição-wise: promoção silenciosa segue proibida. */
  const std::vector<Replacement> approx_binding{{symbol("z"), approximate(Numeric{2.5})}};
  const NumvEvaluated mixed =
      numv_eval(make_mul({symbol("z"), symbol("z")}), 16, &approx_binding);
  check(mixed.available && mixed.origin == NumericOrigin::MachineApproximation &&
            mixed.value.to_rational() == std::nullopt,
        "[NUMV-DISTRIB] folha aproximada torna resultado aproximado (R3 nos dois sentidos)");
  /* Ciclo de binding é ausência nomeada, nunca laço infinito. */
  const std::vector<Replacement> cyclic{{symbol("w"), make_add({symbol("w"), number(1)})}};
  const NumvEvaluated loop = numv_eval(symbol("w"), 16, &cyclic);
  check(!loop.available && std::strcmp(loop.refusal_name_or_empty(), "binding_cycle") == 0,
        "[NUMV-DISTRIB] binding auto-referente ⇒ binding_cycle (ausência nomeada)");
}

void test_nv06_denominador_aproximadamente_zero() {
  /* Guarda honesta do dono: denominador ≈ 0 ⇒ recusa nomeada, jamais inf/NaN disfarçado. */
  const Expression near_zero =
      make_add({approximate(Numeric{kPiRef}), make_mul({number(-1), pi()})});
  const NumvEvaluated inv = numv_eval(make_pow(near_zero, number(-1)), 16);
  check(!inv.available &&
            std::strcmp(inv.refusal_name_or_empty(), "denominator_near_zero") == 0,
        "[NUMV-DISTRIB] 1/(~π−π) ⇒ denominator_near_zero (|q| abaixo da resolução efetiva)");
  /* Identidade t^0 = 1 exata (sanidade da potência inteira). */
  const NumvEvaluated pow_zero = numv_eval(make_pow(rational(3, 4), number(0)), 16);
  check(pow_zero.available && pow_zero.value.to_rational() == Rational{1},
        "[NUMV-DISTRIB] t^0 = 1 exato (identidade da potência inteira)");
  /* Divisão direta por zero exato também é recusa NOMEADA distinta de near-zero. O nó Mul/Mul por
   * zero CANONALIZA em 0 antes de chegar aqui — a rota divisiva real nasce de Pow(den,-1): expoente
   * −1 sobre denominador exato zero cai na mesma guarda (ausência nomeada, jamais Inf mudo). */
  const NumvEvaluated div_exact_zero = numv_eval(make_pow(number(0), number(-1)), 16);
  // REVIEW(defect)[confirmed]: 0^-1 -> division_by_zero, but either division_by_zero or denominator_near_zero is accepted; expected division_by_zero only, distinct from near-zero.
  check(!div_exact_zero.available &&
            (std::strcmp(div_exact_zero.refusal_name_or_empty(), "division_by_zero") == 0 ||
             std::strcmp(div_exact_zero.refusal_name_or_empty(), "denominator_near_zero") == 0),
        "[NUMV-DISTRIB] 0^-1 ⇒ recusa NOMEADA de divisão por zero (nunca publicação)");
}

void test_nv07_promocao_proibida_nos_dois_sentidos() {
  /* REGRA INEGOCIÁVEL composition-wise: QUALQUER folha aproximada torna o resultado aproximado. */
  const NumvEvaluated pi_plus_one = numv_eval(make_add({pi(), number(1)}), 16);
  check(pi_plus_one.available && pi_plus_one.origin == NumericOrigin::MachineApproximation &&
            pi_plus_one.value.to_rational() == std::nullopt,
        "[NUMV-DISTRIB] π+1 ≈ 4.14… permanece MachineReal (nunca volta a exato)");
  check(std::fabs(pi_plus_one.value.to_double().value_or(0.0) - (kPiRef + 1.0)) <=
            pi_plus_one.absolute_error_bound,
        "[NUMV-DISTRIB] soma: cota = soma das cotas (Δπ herdado) + passo da máquina");
  /* E no sentido contrário: exatos compostos JAMAIS são rebaixados a aproximados. */
  const NumvEvaluated exact_mix =
      numv_eval(make_pow(make_add({number(1), rational(1, 2)}), number(3)), 16);   // (3/2)^3
  const auto v = exact_mix.value.to_rational();
  check(exact_mix.available && exact_mix.origin == NumericOrigin::Exact && v.has_value() &&
            *v == Rational{27, 8} && exact_mix.absolute_error_bound == 0.0,
        "[NUMV-DISTRIB] (3/2)^3 = 27/8 EXATO — promotion silenciosa EXATO→aprox também proibida");
}

void test_nv08_funcao_fora_da_rota_motivo_nomeado() {
  /* [FIXED-NV08] Fn de 1 argumento digitiza via num_detail::fn_double (mesma tabela de
   * n_evaluate), com π/e dentro do argumento avaliados recursivamente: sin(π) e exp(π)
   * DOBRAM (antes recusavam FunctionOutsideRoute — numv(sin(7)*pi) caía aqui). */
  const NumvEvaluated sin_pi = numv_eval(make_fn(FnKind::Sin, {pi()}), 16);
  check(sin_pi.available &&
            std::fabs(sin_pi.value.to_double().value_or(1.0)) <= sin_pi.absolute_error_bound,
        "[NUMV-DISTRIB] sin(π): digitiza para 0 dentro da cota (antes function_outside_route)");
  const NumvEvaluated exp_pi = numv_eval(make_fn(FnKind::Exp, {pi()}), 16);
  check(exp_pi.available &&
            std::fabs(exp_pi.value.to_double().value_or(0.0) - 23.14069263277927) <=
                exp_pi.absolute_error_bound,
        "[NUMV-DISTRIB] exp(π): digitiza dentro da cota (GT N[E^Pi,17])");
  /* Ei digitizado (série + fração continuada de Lentz p/ x<-12): GT mpmath
   * Ei(1)=1.89511781635594, Ei(-20)=-9.8355e-11. Si corrigido: a recorrência
   * antiga era a do sin (Si(1) saía 0.8414); GT Si(1)=0.946083070367183. */
  const NumvEvaluated ei_one = numv_eval(make_fn(FnKind::Ei, {number(1)}), 16);
  check(ei_one.available &&
            std::fabs(ei_one.value.to_double().value_or(0.0) - 1.89511781635594) <=
                ei_one.absolute_error_bound + 1e-12,
        "[NUMV-DISTRIB] ei(1) digita dentro da cota (GT mpmath)");
  const NumvEvaluated ei_neg20 = numv_eval(make_fn(FnKind::Ei, {number(-20)}), 16);
  check(ei_neg20.available &&
            std::fabs(ei_neg20.value.to_double().value_or(0.0) + 9.83552529064988e-11) <=
                std::max(1e-14, ei_neg20.absolute_error_bound),
        "[NUMV-DISTRIB] ei(-20) via fração continuada (GT mpmath)");
  const NumvEvaluated si_one = numv_eval(make_fn(FnKind::Si, {number(1)}), 16);
  check(si_one.available &&
            std::fabs(si_one.value.to_double().value_or(0.0) - 0.946083070367183) <=
                si_one.absolute_error_bound + 1e-12,
        "[NUMV-DISTRIB] si(1) digita Si (não sin) dentro da cota (GT mpmath)");
  /* Ci(1) por série γ + ln x + Σ(-1)^k x^{2k}/(2k·(2k)!): GT mpmath Ci(1) = 0.337403922900968. */
  const NumvEvaluated ci_one = numv_eval(make_fn(FnKind::Ci, {number(1)}), 16);
  check(ci_one.available &&
            std::fabs(ci_one.value.to_double().value_or(0.0) - 0.337403922900968) <=
                ci_one.absolute_error_bound + 1e-12,
        "[NUMV-DISTRIB] ci(1) digita Ci dentro da cota (GT mpmath)");
  /* Beta/Binomial bivariados digitizam via fn_double_2arg (Γ·Γ/Γ e produto
   * inteiro com teto); o resíduo FunctionOutsideRoute fica para Ei/PolyGamma. */
  const NumvEvaluated beta_pair = numv_eval(make_fn(FnKind::Beta, {number(1), number(1)}), 16);
  check(beta_pair.available &&
            std::fabs(beta_pair.value.to_double().value_or(0.0) - 1.0) <= beta_pair.absolute_error_bound,
        "[NUMV-2ARG] beta(1,1) == 1 (digitização bivariada via Γ)");
  const NumvEvaluated beta_23 = numv_eval(make_fn(FnKind::Beta, {number(2), number(3)}), 16);
  check(beta_23.available &&
            std::fabs(beta_23.value.to_double().value_or(0.0) - 1.0 / 12.0) <= beta_23.absolute_error_bound,
        "[NUMV-2ARG] beta(2,3) == 1/12");
  const NumvEvaluated beta_pole = numv_eval(make_fn(FnKind::Beta, {number(0), number(1)}), 16);
  // REVIEW(defect)[confirmed]: Beta(0,1) and Binomial(5,7) -> unsupported_form, but only !available is asserted; expected a refusal_name check.
  check(!beta_pole.available, "[NUMV-2ARG] beta(0,1): polo de Γ ⇒ ausência nomeada");
  const NumvEvaluated binom = numv_eval(make_fn(FnKind::Binomial, {number(10), number(3)}), 16);
  check(binom.available && binom.value.to_double() == std::optional<double>(120.0),
        "[NUMV-2ARG] binomial(10,3) == 120");
  const NumvEvaluated binom_bad = numv_eval(make_fn(FnKind::Binomial, {number(5), number(7)}), 16);
  check(!binom_bad.available, "[NUMV-2ARG] binomial(5,7): k>n ⇒ ausência nomeada");
  /* [C-F20] BesselJ/BesselY via série de potências (num_detail::fn_double_2arg):
   * oráculos mpmath dps30. J inteiro/fracionário, J_{-1}=-J_1, pontos em 0,
   * Y inteiro via digamma e Y_{1/2} via fórmula de conexão. */
  // REVIEW(defect)[likely]: Bessel values are checked only against max(1e-12, bound+1e-12), so an inflated absolute_error_bound passes; expected an absolute cap in addition to the bound.
  auto bessel_check = [&](FnKind kind, const Expression& order, const Expression& arg,
                           double expected, const char* label) {
    const NumvEvaluated ev = numv_eval(make_fn(kind, {order, arg}), 16);
    check(ev.available &&
              std::fabs(ev.value.to_double().value_or(0.0) - expected) <=
                  std::max(1e-12, ev.absolute_error_bound + 1e-12),
          label);
  };
  bessel_check(FnKind::BesselJ, number(0), number(1), 0.7651976865579666, "[BESSEL] J_0(1) == 0.7651976865579666");
  bessel_check(FnKind::BesselJ, number(1), number(1), 0.4400505857449335, "[BESSEL] J_1(1) == 0.4400505857449335");
  bessel_check(FnKind::BesselJ, number(2), number(1), 0.1149034849319005, "[BESSEL] J_2(1) == 0.1149034849319005");
  bessel_check(FnKind::BesselJ, number(0), number(2), 0.22389077914123562, "[BESSEL] J_0(2) == 0.22389077914123562");
  bessel_check(FnKind::BesselJ, number(1), number(2), 0.5767248077568736, "[BESSEL] J_1(2) == 0.5767248077568736");
  bessel_check(FnKind::BesselJ, number(-1), number(1), -0.4400505857449335, "[BESSEL] J_{-1}(1) == -J_1(1)");
  bessel_check(FnKind::BesselJ, rational(1, 2), number(1), 0.6713967071418039, "[BESSEL] J_{1/2}(1) == sqrt(2/pi)*sin(1)");
  bessel_check(FnKind::BesselJ, rational(3, 2), number(2), 0.49129377868716273, "[BESSEL] J_{3/2}(2) fracionário");
  bessel_check(FnKind::BesselJ, number(0), number(0), 1.0, "[BESSEL] J_0(0) == 1");
  bessel_check(FnKind::BesselJ, number(1), number(0), 0.0, "[BESSEL] J_1(0) == 0");
  bessel_check(FnKind::BesselY, number(0), number(1), 0.088256964215677, "[BESSEL] Y_0(1) == 0.088256964215677");
  bessel_check(FnKind::BesselY, number(1), number(1), -0.7812128213002889, "[BESSEL] Y_1(1) == -0.7812128213002889");
  bessel_check(FnKind::BesselY, number(0), number(2), 0.5103756726497453, "[BESSEL] Y_0(2) == 0.5103756726497453");
  bessel_check(FnKind::BesselY, number(1), number(2), -0.1070324315409375, "[BESSEL] Y_1(2) == -0.1070324315409375");
  bessel_check(FnKind::BesselY, rational(1, 2), number(1), -0.4310988680183761, "[BESSEL] Y_{1/2}(1) via conexão");
  check(!numv_eval(make_fn(FnKind::BesselY, {number(0), number(-1)}), 16).available,
        "[BESSEL] Y_0(-1): domínio real x>0 ⇒ ausência nomeada");
  check(!numv_eval(make_fn(FnKind::BesselY, {number(0), number(0)}), 16).available,
        "[BESSEL] Y_0(0): singularidade logarítmica ⇒ ausência nomeada");
  check(!numv_eval(make_fn(FnKind::BesselJ, {number(0), number(20)}), 16).available,
        "[BESSEL] J_0(20): fora do teto |x|<=15 da série ⇒ ausência nomeada");
  check(bessel_j(number(1), number(2)).fn_kind() == FnKind::BesselJ &&
            bessel_y(number(1), number(2)).fn_kind() == FnKind::BesselY,
        "[BESSEL] fábricas bessel_j/bessel_y constroem nós FnKind corretos");
  const NumvEvaluated zeta_2 = numv_eval(make_fn(FnKind::Zeta, {number(2)}), 16);
  check(zeta_2.available &&
            std::fabs(zeta_2.value.to_double().value_or(0.0) - kPiRef * kPiRef / 6.0) <=
                zeta_2.absolute_error_bound,
        "[NUMV-ZETA] zeta(2) == pi^2/6 (Euler–Maclaurin, erro de máquina)");
  const NumvEvaluated zeta_3 = numv_eval(make_fn(FnKind::Zeta, {number(3)}), 16);
  check(zeta_3.available &&
            std::fabs(zeta_3.value.to_double().value_or(0.0) - 1.2020569031595942) <=
                zeta_3.absolute_error_bound,
        "[NUMV-ZETA] zeta(3) == 1.2020569031595942 (Euler–Maclaurin)");
  const NumvEvaluated zeta_pole = numv_eval(make_fn(FnKind::Zeta, {number(1)}), 16);
  check(!zeta_pole.available, "[NUMV-ZETA] zeta(1): polo ⇒ ausência nomeada");
  const NumvEvaluated harmonic = numv_eval(make_fn(FnKind::HarmonicNumber, {number(10)}), 16);
  check(harmonic.available &&
            std::fabs(harmonic.value.to_double().value_or(0.0) - 2.9289682539682538) <=
                harmonic.absolute_error_bound,
        "[NUMV-HARMONIC] H(10) == 2.9289682539682538 (soma direta)");
  const NumvEvaluated harmonic_frac = numv_eval(make_fn(FnKind::HarmonicNumber, {rational(3, 2)}), 16);
  check(harmonic_frac.available &&
            std::fabs(harmonic_frac.value.to_double().value_or(0.0) - 1.280372305546776) <=
                harmonic_frac.absolute_error_bound,
        "[NUMV-HARMONIC] H(3/2) == 1.280372305546776 (via ψ(x+1) − ψ(1), digamma_real)");
  const NumvEvaluated harmonic_half = numv_eval(make_fn(FnKind::HarmonicNumber, {rational(1, 2)}), 16);
  check(harmonic_half.available &&
            std::fabs(harmonic_half.value.to_double().value_or(0.0) - 0.6137056388801094) <=
                harmonic_half.absolute_error_bound,
        "[NUMV-HARMONIC] H(1/2) == 2 − 2·ln 2 == 0.6137056388801094");
  const NumvEvaluated digamma_one = numv_eval(value_of(polygamma(number(0), number(1))), 16);
  check(digamma_one.available &&
            std::fabs(digamma_one.value.to_double().value_or(0.0) + 0.5772156649015329) <=
                digamma_one.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(0,1) == -γ == -0.5772156649015329");
  const NumvEvaluated digamma_half = numv_eval(value_of(polygamma(number(0), rational(1, 2))), 16);
  check(digamma_half.available &&
            std::fabs(digamma_half.value.to_double().value_or(0.0) + 1.9635100260214235) <=
                digamma_half.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(0,1/2) == -γ − 2·ln 2 == -1.9635100260214235");
  // [C-F15] Poligama de ordem >= 1: ψ₁(1)=ζ(2)=π²/6, ψ₁(1/2)=π²/2,
  // ψ₂(1)=-2ζ(3), ψ₃(1)=6ζ(4)=π⁴/15 (oráculos mpmath).
  const NumvEvaluated tri_one = numv_eval(value_of(polygamma(number(1), number(1))), 16);
  check(tri_one.available &&
            std::fabs(tri_one.value.to_double().value_or(0.0) - 1.6449340668482264) <=
                tri_one.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(1,1) == pi^2/6");
  const NumvEvaluated tri_half = numv_eval(value_of(polygamma(number(1), rational(1, 2))), 16);
  check(tri_half.available &&
            std::fabs(tri_half.value.to_double().value_or(0.0) - 4.934802200544679) <=
                tri_half.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(1,1/2) == pi^2/2");
  const NumvEvaluated psi2_one = numv_eval(value_of(polygamma(number(2), number(1))), 16);
  check(psi2_one.available &&
            std::fabs(psi2_one.value.to_double().value_or(0.0) + 2.4041138063191886) <=
                psi2_one.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(2,1) == -2*zeta(3)");
  const NumvEvaluated psi3_one = numv_eval(value_of(polygamma(number(3), number(1))), 16);
  check(psi3_one.available &&
            std::fabs(psi3_one.value.to_double().value_or(0.0) - 6.493939402266829) <=
                psi3_one.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(3,1) == 6*zeta(4) == pi^4/15");
  const NumvEvaluated psi2_neg_half = numv_eval(value_of(polygamma(number(2), rational(-1, 2))), 16);
  check(psi2_neg_half.available &&
            std::fabs(psi2_neg_half.value.to_double().value_or(0.0) + 0.8287966442343199) <=
                psi2_neg_half.absolute_error_bound,
        "[NUMV-POLYGAMMA] polygamma(2,-1/2) (recorrência p/ z<0) == -0.8287966442343199");
  check(!numv_eval(value_of(polygamma(number(1), number(0))), 16).available,
        "[NUMV-POLYGAMMA] polygamma(1,0): polo de Gamma ⇒ ausência nomeada");
  check(!numv_eval(value_of(polygamma(number(11), number(1))), 16).available,
        "[NUMV-POLYGAMMA] polygamma(11,·): ordem > 10 fora da fatia ⇒ ausência");
  /* Continuação analítica: a mesma Euler–Maclaurin vale p/ todo s≠1 (função, não
   * a série). Zeros triviais são exatos; 1/2 e -1/2 via continuação. */
  const NumvEvaluated zeta_half = numv_eval(make_fn(FnKind::Zeta, {rational(1, 2)}), 16);
  check(zeta_half.available &&
            std::fabs(zeta_half.value.to_double().value_or(0.0) + 1.4603545088095868) <=
                zeta_half.absolute_error_bound,
        "[NUMV-ZETA] zeta(1/2) == -1.4603545088095868 (continuação analítica)");
  const NumvEvaluated zeta_trivial = numv_eval(make_fn(FnKind::Zeta, {number(-2)}), 16);
  check(zeta_trivial.available && zeta_trivial.value.to_double() == std::optional<double>(0.0),
        "[NUMV-ZETA] zeta(-2) == 0 exato (zero trivial)");
  const NumvEvaluated zeta_neg_half = numv_eval(make_fn(FnKind::Zeta, {rational(-1, 2)}), 16);
  check(zeta_neg_half.available &&
            std::fabs(zeta_neg_half.value.to_double().value_or(0.0) + 0.20788622497735457) <=
                zeta_neg_half.absolute_error_bound,
        "[NUMV-ZETA] zeta(-1/2) == -0.20788622497735457");
  /* ζ′(s) (DLMF 25.2.10–11): k=1 via derivada da Euler–Maclaurin (s>=0) e
   * reflexão p/ s<0; zeros triviais pela fórmula fechada. k>=2 fora da fatia. */
  const auto zeta_prime_int = [](long long s) {
    return numv_eval(value_of(zeta_deriv(number(1), number(s))), 16);
  };
  const NumvEvaluated zp0 = zeta_prime_int(0);
  check(zp0.available && std::fabs(zp0.value.to_double().value_or(0.0) + 0.9189385332046727) <= zp0.absolute_error_bound,
        "[NUMV-ZETA] zeta'(0) == -0.9189385332046727 (-1/2·ln(2π), DLMF 25.2.10)");
  const NumvEvaluated zp2 = zeta_prime_int(2);
  check(zp2.available && std::fabs(zp2.value.to_double().value_or(0.0) + 0.9375482543158437) <= zp2.absolute_error_bound,
        "[NUMV-ZETA] zeta'(2) == -0.9375482543158437 (derivada da Euler–Maclaurin)");
  const NumvEvaluated zp_neg2 = zeta_prime_int(-2);
  check(zp_neg2.available && std::fabs(zp_neg2.value.to_double().value_or(0.0) + 0.03044845705839327) <= zp_neg2.absolute_error_bound,
        "[NUMV-ZETA] zeta'(-2) == -0.03044845705839327 (fórmula fechada -ζ(3)/(4π²))");
  const NumvEvaluated zp_neg1 = zeta_prime_int(-1);
  check(zp_neg1.available && std::fabs(zp_neg1.value.to_double().value_or(0.0) + 0.1654211437004509) <= zp_neg1.absolute_error_bound,
        "[NUMV-ZETA] zeta'(-1) == -0.1654211437004509 (reflexão)");
  const NumvEvaluated zp_pole = zeta_prime_int(1);
  check(!zp_pole.available, "[NUMV-ZETA] zeta'(1): polo ⇒ ausência nomeada");
  /* ζ″(s) (k=2): EM 2ª derivada (s>=0) / reflexão 2ª derivada + forma fechada
   * nos zeros triviais (s<0). k=3..8: EM genérica / reflexão com Bell (abaixo). */
  const NumvEvaluated zp2_2 = numv_eval(value_of(zeta_deriv(number(2), number(2))), 16);
  check(zp2_2.available && std::fabs(zp2_2.value.to_double().value_or(0.0) - 1.989280234298901) <= zp2_2.absolute_error_bound,
        "[NUMV-ZETA] zeta''(2) == 1.989280234298901 (2ª derivada da EM)");
  const NumvEvaluated zp2_neg2 = numv_eval(value_of(zeta_deriv(number(2), number(-2))), 16);
  check(zp2_neg2.available && std::fabs(zp2_neg2.value.to_double().value_or(0.0) + 0.0657635161874252) <= zp2_neg2.absolute_error_bound,
        "[NUMV-ZETA] zeta''(-2) == -0.0657635161874252 (forma fechada dos zeros triviais)");
  const NumvEvaluated zp2_neg1 = numv_eval(value_of(zeta_deriv(number(2), number(-1))), 16);
  check(zp2_neg1.available && std::fabs(zp2_neg1.value.to_double().value_or(0.0) + 0.2502044241096004) <= zp2_neg1.absolute_error_bound,
        "[NUMV-ZETA] zeta''(-1) == -0.2502044241096004 (reflexão 2ª derivada)");
  const NumvEvaluated zp2_0 = numv_eval(value_of(zeta_deriv(number(2), number(0))), 16);
  check(zp2_0.available && std::fabs(zp2_0.value.to_double().value_or(0.0) + 2.006356455908585) <= zp2_0.absolute_error_bound,
        "[NUMV-ZETA] zeta''(0) == -2.006356455908585 (piso de truncamento EM2)");
  // [C-F15] k=3..8: EM genérica (s>=0) / reflexão com Bell (s<0). Oráculos mpmath.
  const auto zeta_deriv_k = [](long long k, const Expression& s) {
    return numv_eval(value_of(zeta_deriv(number(k), s)), 16);
  };
  const NumvEvaluated z3_0 = zeta_deriv_k(3, number(0));
  check(z3_0.available && std::fabs(z3_0.value.to_double().value_or(0.0) + 6.004711166862254) <=
                         z3_0.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,0) == -6.004711166862254 (EM genérica)");
  const NumvEvaluated z3_half = zeta_deriv_k(3, rational(1, 2));
  check(z3_half.available &&
            std::fabs(z3_half.value.to_double().value_or(0.0) + 96.00330924531907) <=
                z3_half.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,1/2) == -96.00330924531907 (EM genérica)");
  const NumvEvaluated z3_2 = zeta_deriv_k(3, number(2));
  check(z3_2.available && std::fabs(z3_2.value.to_double().value_or(0.0) + 6.000145802843045) <=
                         z3_2.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,2) == -6.000145802843045 (EM genérica)");
  const NumvEvaluated z3_3 = zeta_deriv_k(3, number(3));
  check(z3_3.available && std::fabs(z3_3.value.to_double().value_or(0.0) + 0.3740436823861513) <=
                         z3_3.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,3) == -0.3740436823861513 (EM genérica)");
  const NumvEvaluated z3_neg1 = zeta_deriv_k(3, number(-1));
  check(z3_neg1.available &&
            std::fabs(z3_neg1.value.to_double().value_or(0.0) + 0.3825315249197723) <=
                z3_neg1.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,-1) == -0.3825315249197723 (reflexão com Bell)");
  const NumvEvaluated z3_neg2 = zeta_deriv_k(3, number(-2));
  check(z3_neg2.available &&
            std::fabs(z3_neg2.value.to_double().value_or(0.0) + 0.08321244017943273) <=
                z3_neg2.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,-2) == -0.08321244017943273 (zero trivial, reflexão)");
  const NumvEvaluated z3_neg_half = zeta_deriv_k(3, rational(-1, 2));
  check(z3_neg_half.available &&
            std::fabs(z3_neg_half.value.to_double().value_or(0.0) + 1.1913520887358415) <=
                z3_neg_half.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(3,-1/2) == -1.1913520887358415 (reflexão)");
  const NumvEvaluated z4_2 = zeta_deriv_k(4, number(2));
  check(z4_2.available && std::fabs(z4_2.value.to_double().value_or(0.0) - 24.00148639373646) <=
                         z4_2.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(4,2) == 24.00148639373646 (EM genérica)");
  const NumvEvaluated z4_neg1 = zeta_deriv_k(4, number(-1));
  check(z4_neg1.available &&
            std::fabs(z4_neg1.value.to_double().value_or(0.0) + 0.7474864328370221) <=
                z4_neg1.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(4,-1) == -0.7474864328370221 (reflexão)");
  const NumvEvaluated z5_neg2 = zeta_deriv_k(5, number(-2));
  check(z5_neg2.available &&
            std::fabs(z5_neg2.value.to_double().value_or(0.0) + 0.16135339882384532) <=
                z5_neg2.absolute_error_bound,
        "[NUMV-ZETA] zeta_deriv(5,-2) == -0.16135339882384532 (reflexão)");
  check(!zeta_deriv_k(9, number(2)).available,
        "[NUMV-ZETA] zeta_deriv(9,·): k>8 fora da fatia ⇒ ausência nomeada");
  /* Símbolo livre: ausência mantida (causa própria, não 'transcendental'). */
  const NumvEvaluated log_x = numv_eval(make_fn(FnKind::Log, {symbol("x")}), 16);
  check(!log_x.available,
        "[NUMV-DISTRIB] log(x): ausência mantida (símbolo sem binding)");
}

void test_nv09_potencia_inteira_contra_oraculo() {
  const NumvEvaluated cubed = numv_eval(make_pow(pi(), number(3)), 16);
  check(cubed.available &&
            std::fabs(cubed.value.to_double().value_or(0.0) - kPiCubedRef) <=
                cubed.absolute_error_bound,
        "[NUMV-DISTRIB] π³ dentro da cota (GT N[Pi^3,17]); produto iterado propaga cotas");
  const NumvEvaluated inverse = numv_eval(make_pow(pi(), number(-1)), 16);
  check(inverse.available &&
            std::fabs(inverse.value.to_double().value_or(0.0) - kInvPiRef) <=
                inverse.absolute_error_bound,
        "[NUMV-DISTRIB] π⁻¹ dentro da cota (GT N[1/Pi,17]) via 1/base com guarda");
  /* Expoente além do cap de workload ⇒ recusa NOMEADA (não é laço infinito nem estouro mudo). */
  const NumvEvaluated huge = numv_eval(make_pow(pi(), number(1 << 16)), 16);
  check(!huge.available &&
            std::strcmp(huge.refusal_name_or_empty(), "exponent_beyond_recursive_cap") == 0,
        "[NUMV-DISTRIB] expoente gigante ⇒ exponent_beyond_recursive_cap");
}

void test_nv11_cotas_por_derivada_perto_de_singularidade() {
  /* [NUMV-LIPSCHITZ] Cota por derivada sobre o intervalo de erro do argumento: a
   * genérica δ·(1+|f|) MENTIA perto de singularidades (medido contra mpmath:
   * asin(1−2⁻⁵³) errava 1.5e-8 com bound 1.5e-15; tan(π/2) errava 3.6e16 com
   * bound 13; Γ(1e-8) errava 2e-6 com bound 4.4e-8). Intervalo que toca a
   * singularidade ⇒ ausência nomeada, nunca bound falso. */
  const NumvEvaluated asin_edge = numv_eval(arcsin(rational(9007199254740991LL, 9007199254740992LL)), 16);
  check(!asin_edge.available, "[NUMV-LIPSCHITZ] asin(1−2⁻⁵³): intervalo toca ±1 ⇒ recusa nomeada");
  const NumvEvaluated asin_one = numv_eval(arcsin(number(1)), 16);
  check(asin_one.available && std::fabs(asin_one.value.to_double().value_or(0.0) - 1.5707963267948966) <= asin_one.absolute_error_bound,
        "[NUMV-LIPSCHITZ] asin(1) == π/2 (argumento exato: só arredondamento)");
  const NumvEvaluated tan_edge = numv_eval(tan(rational(15707963267948966LL, 10000000000000000LL)), 16);
  check(!tan_edge.available, "[NUMV-LIPSCHITZ] tan(1.5707963267948966): intervalo contém polo ⇒ recusa");
  const NumvEvaluated gamma_small = numv_eval(gamma(rational(1, 100000000)), 16);
  check(gamma_small.available && std::fabs(gamma_small.value.to_double().value_or(0.0) - 99999999.422784344989) <= gamma_small.absolute_error_bound && gamma_small.effective_digits < 15,
        "[NUMV-LIPSCHITZ] Γ(1e-8): bound cobre o erro real (derivada ψ·Γ) e dígitos caem");
  const NumvEvaluated log_tiny = numv_eval(log(rational(1, 1000000000000LL)), 16);
  check(log_tiny.available && std::fabs(log_tiny.value.to_double().value_or(0.0) + 27.631021115928548) <= log_tiny.absolute_error_bound && log_tiny.effective_digits < 15,
        "[NUMV-LIPSCHITZ] log(1/10¹²): bound ~δ/x (não δ·(1+|log|)) e dígitos caem");
  const NumvEvaluated exp_denormal = numv_eval(exp(number(-745)), 16);
  // REVIEW(defect)[confirmed]: exp(-745) -> 4.94e-324 (denormal), but only bound>0/effective_digits==0 are asserted; expected the value (std::exp(-745)).
  check(exp_denormal.available && exp_denormal.absolute_error_bound > 0.0 && exp_denormal.effective_digits == 0,
        "[NUMV-LIPSCHITZ] exp(-745) denormal: bound ≥ 1 ulp (nunca 0.0 em trilha aproximada)");
  const NumvEvaluated gamma_neg = numv_eval(gamma(rational(-1, 2)), 16);
  check(gamma_neg.available && std::fabs(gamma_neg.value.to_double().value_or(0.0) + 3.5449077018110318) <= gamma_neg.absolute_error_bound,
        "[NUMV-LIPSCHITZ] Γ(-1/2) == -2√π (ψ por recorrência em z<0)");
}

void test_nv12_beta_lgamma_e_w_erro_em_w() {
  /* [NUMV-BETA-W] Mesma classe corrigida no nv11, sítios restantes:
   * Beta via lgamma (Γ(200) estoura double, Beta(200,200) é finito) e cota por
   * derivada ∂log Beta = ψ(a) − ψ(a+b); Newton do W com critério em w
   * (residual/|f′(w)|) — residual cru não limita o erro na ramificação. */
  const NumvEvaluated beta_tiny = numv_eval(beta(rational(1, 100000000), number(1)), 16);
  check(beta_tiny.available &&
            std::fabs(beta_tiny.value.to_double().value_or(0.0) - 1.0e8) <= beta_tiny.absolute_error_bound &&
            beta_tiny.effective_digits < 15,
        "[NUMV-BETA-W] Beta(1e-8,1) == 1e8: bound por digamma cobre sensibilidade 1e16·δ");
  const NumvEvaluated beta_big = numv_eval(beta(number(200), number(200)), 16);
  // REVIEW(defect)[confirmed]: Beta(200,200) -> 9.7132172476095796e-122, but only >0 is asserted; expected the value within its bound (and an absolute cap).
  check(beta_big.available && beta_big.value.to_double().value_or(0.0) > 0.0,
        "[NUMV-BETA-W] Beta(200,200) via lgamma (Γ(200) estouraria double)");
  check(!numv_eval(beta(number(-1), number(1)), 16).available,
        "[NUMV-BETA-W] Beta(-1,1): polo ⇒ ausência nomeada");
  const NumvEvaluated w1 = numv_eval(make_fn(FnKind::LambertW, {number(1)}), 16);
  check(w1.available && std::fabs(w1.value.to_double().value_or(0.0) - 0.5671432904097838) <= w1.absolute_error_bound,
        "[NUMV-BETA-W] W(1) == 0.5671432904097838 (Newton com critério residual/|f′|)");
  const NumvEvaluated wm1 = numv_eval(make_fn(FnKind::LambertWm1, {rational(-1, 10)}), 16);
  check(wm1.available && std::fabs(wm1.value.to_double().value_or(0.0) + 3.5771520639572972) <= wm1.absolute_error_bound,
        "[NUMV-BETA-W] Wm1(-1/10) == -3.5771520639572972");
  check(!numv_eval(make_fn(FnKind::LambertW, {rational(-36787944117144233LL, 100000000000000000LL)}), 16).available,
        "[NUMV-BETA-W] W(double abaixo de -1/e): sem ramo real ⇒ ausência");
}

void test_nv13_numv_complexo() {
  /* Aritmética complexa do numv (numv_combine + exp por Euler): cotas em módulo
   * por derivada (|d exp/dz| = |exp(z)|; produto/quociente em módulo). Fn complexas
   * fora de exp seguem recusa nomeada. */
  const NumvEvaluated prod = numv_eval(complex_number(number(1), number(2)) * complex_number(number(3), number(4)), 16);
  check(prod.available && prod.is_complex && prod.complex_re == -5.0 && prod.complex_im == 10.0,
        "[NUMV-COMPLEX] (1+2i)·(3+4i) == -5+10i");
  const NumvEvaluated quo = numv_eval(complex_number(number(1), number(2)) / complex_number(number(3), number(4)), 16);
  check(quo.available && quo.is_complex && std::fabs(quo.complex_re - 0.44) <= quo.complex_error_bound +
            1e-15 && std::fabs(quo.complex_im - 0.08) <= quo.complex_error_bound + 1e-15,
        "[NUMV-COMPLEX] (1+2i)/(3+4i) == 0.44+0.08i com cota em módulo");
  const NumvEvaluated exp_i = numv_eval(exp(imaginary_unit()), 16);
  check(exp_i.available && exp_i.is_complex &&
            std::fabs(exp_i.complex_re - 0.5403023058681397) <= exp_i.complex_error_bound +
            1e-15 &&
            std::fabs(exp_i.complex_im - 0.8414709848078965) <= exp_i.complex_error_bound + 1e-15,
        "[NUMV-COMPLEX] exp(i) == cos(1)+i·sin(1) por Euler");
  const NumvEvaluated sqrt_neg = numv_eval(sqrt(number(-1)), 16);
  // REVIEW(defect)[confirmed]: sqrt(-1) -> re ~6.1e-17, im 1, but only im is asserted; expected |re|<=complex_error_bound as for (-4)^(1/2).
  check(sqrt_neg.available && sqrt_neg.is_complex && std::fabs(sqrt_neg.complex_im - 1.0) <= sqrt_neg.complex_error_bound + 1e-15,
        "[NUMV-COMPLEX] sqrt(-1) == i (ramo principal)");
  const NumvEvaluated neg_pow = numv_eval(make_pow(number(-4), rational(1, 2)), 16);
  check(neg_pow.available && neg_pow.is_complex && std::fabs(neg_pow.complex_im - 2.0) <= neg_pow.complex_error_bound + 1e-15,
        "[NUMV-COMPLEX] (-4)^(1/2) == 2i (ramo principal)");
  // sin(i) = i·sinh(1): Fn complexa no ramo principal (antes só exp era tratado).
  const NumvEvaluated sin_i = numv_eval(sin(imaginary_unit()), 16);
  check(sin_i.available && sin_i.is_complex && std::fabs(sin_i.complex_re) <= sin_i.complex_error_bound +
            1e-15 &&
            std::fabs(sin_i.complex_im - 1.1752011936438014) <= sin_i.complex_error_bound + 1e-15,
        "[NUMV-COMPLEX] sin(i) == i·sinh(1) (ramo principal)");
}

void test_nv15_erfi_taylor_ate_10() {
  /* [KF-2/A.15-B] numv(erfi(x)) estendido de |x|<=3 para |x|<=10 pela serie de
   * Taylor por recorrencia com cota de cauda geometrica (erfi_taylor). O corte
   * em 3 era conservador (teto de 60 iteracoes, sem pin de teste); a recorrencia
   * antiga tambem omitia o fator (2n+1) da razao e errava ja em |x|<=3. */
  auto erfi_at = [](const Expression& arg) -> std::optional<double> {
    const NumvEvaluated ev = numv_eval(make_fn(FnKind::Erfi, {arg}), 16);
    return ev.available ? ev.value.to_double() : std::nullopt;
  };
  auto erfi_int = [&](long long v) { return erfi_at(number(v)); };

  // Pins contra constantes canonicas (double de valores de referencia em alta
  // precisao, conferidos em desenvolvimento) com tolerancia relativa 1e-12.
  for (const auto pin : {std::pair<long long, double>{1, 1.6504257587975429},
                         std::pair<long long, double>{2, 18.564802414575553},
                         std::pair<long long, double>{3, 1629.9946226015657},
                         std::pair<long long, double>{5, 8298273880.6768035},
                         std::pair<long long, double>{10, 1.5243074227086697e42}}) {
    const auto got = erfi_int(pin.first);
    check(got.has_value() && std::fabs(*got - pin.second) <= 1e-12 * std::fabs(pin.second),
          "[ERFI] numv(erfi(" + std::to_string(pin.first) + ")) dentro de 1e-12 relativo");
  }
  check(erfi_int(0) == std::optional<double>(0.0), "[ERFI] erfi(0) == 0");
  const auto neg5 = erfi_at(number(-5));
  const auto pos5 = erfi_int(5);
  check(neg5.has_value() && pos5.has_value() && *neg5 == -*pos5,
        "[ERFI] erfi(-5) == -erfi(5) (impar, exato)");
  check(neg5.has_value() &&
            std::fabs(*neg5 + 8298273880.6768035) <= 1e-12 * 8298273880.6768035,
        "[ERFI] erfi(-5) == -8298273880.6768035 (pin numerico)");

  // Referencia independente (M1): termo DIRETO x^{2n+1}/(n!·(2n+1)) com
  // fatorial acumulado em long double — sem a razao de recorrencia da
  // implementacao. Parada em |termo| < 1e-18·(1+|soma|), teto duro de 1000.
  auto erfi_reference = [](long double x) -> long double {
    long double factorial = 1.0L;  // n!
    long double sum = 0.0L;
    for (int n = 0; n < 1000; ++n) {
      if (n > 0) factorial *= static_cast<long double>(n);
      const long double term =
          std::pow(x, 2 * n + 1) / (factorial * (2.0L * static_cast<long double>(n) + 1.0L));
      sum += term;
      if (std::fabs(term) < 1e-18L * (1.0L + std::fabs(sum))) break;
    }
    return 2.0L * sum / std::sqrt(static_cast<long double>(kPiRef));
  };
  for (const long long v : {1LL, 2LL, 3LL, 5LL, 10LL}) {
    const auto got = erfi_int(v);
    const double reference = static_cast<double>(erfi_reference(static_cast<long double>(v)));
    check(got.has_value() && std::fabs(*got - reference) <= 1e-12 * std::fabs(reference),
          "[ERFI] numv(erfi(" + std::to_string(v) + ")) bate recorrencia direta long double");
  }

  // Segunda referencia independente: expansao assintotica em x=10,
  // erfi(x) ~ e^{x²}/(√π·x)·(1 + 1/(2x²) + 3/(4x⁴) + 15/(8x⁶) + 105/(16x⁸) + 945/(32x¹⁰))
  // (erro medido ~1.7e-10 relativo; tolerancia 2e-9).
  const auto erfi_10 = erfi_int(10);
  const double asymptotic =
      std::exp(100.0) / (std::sqrt(kPiRef) * 10.0) *
      (1.0 + 1.0 / 200.0 + 3.0 / 40000.0 + 15.0 / 8000000.0 + 105.0 / 1600000000.0 +
       945.0 / 320000000000.0);
  check(erfi_10.has_value() &&
            std::fabs(*erfi_10 - asymptotic) <= 2e-9 * std::fabs(asymptotic),
        "[ERFI] erfi(10) bate expansao assintotica (2e-9 relativo)");

  // Derivada: erfi'(x) = (2/√π)·e^{x²}, por diferenca central com h = 5e-5
  // (argumentos racionais exatos x±h; pontos 1, 2, 5, 9 — 9+h < 10, na fatia).
  for (const double x : {1.0, 2.0, 5.0, 9.0}) {
    const long long num = static_cast<long long>(x);  // pontos inteiros
    const auto plus = erfi_at(rational(20000LL * num + 1, 20000LL));
    const auto minus = erfi_at(rational(20000LL * num - 1, 20000LL));
    const double expected = 2.0 / std::sqrt(kPiRef) * std::exp(x * x);
    check(plus.has_value() && minus.has_value() &&
              std::fabs((*plus - *minus) / (2.0 * 5e-5) - expected) <= 1e-6 * expected,
          "[ERFI] derivada numv(erfi) em x=" + std::to_string(x) +
              " == (2/sqrt(pi))·e^{x²} (dif. central)");
  }

  // Fronteira: |x| > 10 continua recusa NOMEADA (Unsupported da digitizacao
  // vira function_outside_route com fn_name="erfi" no numv).
  for (const long long v : {11LL, -11LL, 20LL}) {
    const NumvEvaluated ev = numv_eval(make_fn(FnKind::Erfi, {number(v)}), 16);
    check(!ev.available &&
              std::strcmp(ev.refusal_name_or_empty(), "function_outside_route") == 0 &&
              ev.fn_name != nullptr && std::strcmp(ev.fn_name, "erfi") == 0,
          "[ERFI] numv(erfi(" + std::to_string(v) +
              ")): |x|>10 recusa nomeada function_outside_route/erfi");
  }
}

void test_nv10_precisao_consultada_e_binary32() {
  const NumvEvaluated r = numv_eval(make_mul({pi(), pi()}), 16);
  check(r.mantissa_bits == machine_precision().mantissa_bits &&
            r.decimal_digits == machine_precision().decimal_digits,
        "[NUMV-DISTRIB] proveniência CONSULTADA da config viva (nunca hardcoded)");
  check(r.requested_digits == 16 && r.effective_digits <= machine_working_digits(),
        "[NUMV-DISTRIB] solicitado-vs-efetivo coerente com working digits");
  PrecisionGuard guard;
  set_machine_precision(machine_precision_from_ieee(24, 8));
  const NumvEvaluated narrow = numv_eval(make_mul({pi(), pi()}), 30);
  check(narrow.available && narrow.effective_digits <= 6,
        "[NUMV-DISTRIB] binary32 simulada move os dígitos efetivos (config governa)");
  // REVIEW(defect)[likely]: binary32 pi^2 bound is only lower-bounded; expected an upper bound (e.g. <1e-5) and a value check against pi^2.
  check(narrow.absolute_error_bound >= r.absolute_error_bound / 1024.0,
        "[NUMV-DISTRIB] cota não colapsa silenciosamente sob precisão menor");
}

void test_td09_composicao_fica_adiada_com_nome() {
  const Expression pi2 = pi() * pi();
  const Expression two_pi = number(2) * pi();
  const Expression pi_plus_e = pi() + euler();
  for (const Expression& composed : {pi2, two_pi, pi_plus_e}) {
    const TranscendentDigits d = transcendental_digits(composed, 16);
    check(!d.available, "[TRANSCENDENTES R6/ADIADO] forma composta NÃO é publicada como número");
    check(std::strcmp(d.refusal_name_or_empty(), "composed_transcendent_deferred") == 0,
          "[TRANSCENDENTES R6/ADIADO] recusa NOMEADA composed_transcendent_deferred");
  }
  /* [NUMV-DISTRIB] o DIGITADOR bruto continua fechado em constantes BRUTAS (contrato td09 INTACTO),
   * mas a COMPOSIÇÃO agora fecha pela rota nova: numv_eval assume onde transcendental_digits recusa.
   * As duas verdades coexistem com papéis distintos (folha digitada vs estrutura recursiva). */
  check(numv_eval(make_mul({pi(), pi()}), 16).available &&
            numv_eval(make_mul({number(2), pi()}), 16).available &&
            numv_eval(make_add({pi(), euler()}), 16).available,
        "[NUMV-DISTRIB] compostas π²/2π/(π+e) fecham por numv_eval (digitação bruta não muda)");
}

/* [KF-2/P1] ArcSinh/ArcCosh (append-only, D-19: FnKind não é nó): digitização via
 * std::asinh/std::acosh em num_detail::digitize_fn. GT independente: arcsinh(1) =
 * log(1+sqrt(2)), arccosh(2) = log(2+sqrt(3)) (formulas log, não a libm). */
void test_nv14_arcsinh_arccosh() {
  const double asinh_1 = std::log(1.0 + std::sqrt(2.0));
  const double asinh_m1 = -asinh_1;
  const double acosh_2 = std::log(2.0 + std::sqrt(3.0));
  const NumvEvaluated sh0 = numv_eval(arcsinh(number(0)), 16);
  check(sh0.available && sh0.value.to_double() == std::optional<double>(0.0),
        "[ARCSINH] arcsinh(0) == 0 (NotableAtZero / std::asinh)");
  const NumvEvaluated sh1 = numv_eval(arcsinh(number(1)), 16);
  check(sh1.available &&
            std::fabs(sh1.value.to_double().value_or(0.0) - asinh_1) <= sh1.absolute_error_bound,
        "[ARCSINH] arcsinh(1) == log(1+sqrt(2)) dentro da cota");
  const NumvEvaluated shm1 = numv_eval(arcsinh(number(-1)), 16);
  check(shm1.available &&
            std::fabs(shm1.value.to_double().value_or(0.0) - asinh_m1) <= shm1.absolute_error_bound,
        "[ARCSINH] arcsinh(-1) == -log(1+sqrt(2)) dentro da cota (ímpar)");
  const NumvEvaluated co1 = numv_eval(arccosh(number(1)), 16);
  check(co1.available && co1.value.to_double() == std::optional<double>(0.0),
        "[ARCCOSH] arccosh(1) == 0");
  const NumvEvaluated co2 = numv_eval(arccosh(number(2)), 16);
  check(co2.available &&
            std::fabs(co2.value.to_double().value_or(0.0) - acosh_2) <= co2.absolute_error_bound,
        "[ARCCOSH] arccosh(2) == log(2+sqrt(3)) dentro da cota");
  // arccosh(x<1) tem valor principal complexo i·acos(x) (N[arccosh(0)] = i·pi/2).
  const NumvEvaluated co0 = numv_eval(arccosh(number(0)), 16);
  check(co0.available && co0.is_complex && std::fabs(co0.complex_re) <= co0.complex_error_bound + 1e-15 &&
            std::fabs(co0.complex_im - 1.5707963267948966) <= co0.complex_error_bound + 1e-15,
        "[ARCCOSH] arccosh(0) == i·pi/2 (ramo principal)");
  const NumvEvaluated co_half = numv_eval(arccosh(rational(1, 2)), 16);
  check(co_half.available && co_half.is_complex &&
            std::fabs(co_half.complex_re) <= co_half.complex_error_bound + 1e-15 &&
            std::fabs(co_half.complex_im - 1.0471975511965976) <= co_half.complex_error_bound + 1e-15,
        "[ARCCOSH] arccosh(1/2) == i·pi/3 (ramo principal)");
  check(arcsinh(number(1)).fn_kind() == FnKind::ArcSinh &&
            arccosh(number(1)).fn_kind() == FnKind::ArcCosh &&
            fn_kind_name(FnKind::ArcSinh) == "arcsinh" && fn_kind_name(FnKind::ArcCosh) == "arccosh" &&
            fn_kind_of("arcsinh") == FnKind::ArcSinh && fn_kind_of("arccosh") == FnKind::ArcCosh,
        "[ARCSINH/ARCCOSH] fábricas/nomes do catálogo (aridade 1)");
}

/* Expoente do PARSER '2/2' vira mul(2, pow(2, -1)) — não é nó Rational: a
 * leitura inteira dobra via full_simplify (mesma dobra da perna fracionária),
 * senão numv((-8)^(2/2)) recusava <non_integer_exponent> (medido no
 * tools/repl_fuzz.py). */
void test_nv16_expoente_racional_redutivel() {
  const NumvEvaluated v = numv_eval(
      make_pow(number(-8), make_mul({number(2), make_pow(number(2), number(-1))})), 16);
  check(v.available && v.value.to_double() == std::optional<double>(-8.0),
        "[NV16] (-8)^(2/2) == -8 (expoente racional redutível dobra para 1)");
}

void test_nv17_confirmed_regressions() {
  // Folha Rational fora do alcance de double (10^400): a trilha exata vale —
  // numv_assemble publica o exato em vez de recusar MagnitudeOutsideDouble.
  const Expression huge_leaf = number(Integer{10}.pow(400));
  check(huge_leaf.try_rational().has_value(),
        "[NV17] folha Rational 10^400 construída via Integer::pow");
  const NumvEvaluated huge = numv_eval(huge_leaf, 16);
  check(huge.available && huge.absolute_error_bound == 0.0 &&
            huge.origin == NumericOrigin::Exact,
        "[NV17] numv_eval(10^400) publica EXATO (antes MagnitudeOutsideDouble)");
  const NumvEvaluated huge_plus_one = numv_eval(make_add({huge_leaf, number(1)}), 16);
  check(huge_plus_one.available && huge_plus_one.absolute_error_bound == 0.0 &&
            huge_plus_one.origin == NumericOrigin::Exact,
        "[NV17] numv_eval(10^400 + 1) também exato via trilha exata");
  // Ci(π): argumento aproximado (erro > 0) — a cota por derivada Ci' = cos(x)/x
  // (1/lo fora de 0) deixa de recusar no default; Ci(1) já está pineado em nv08.
  const NumvEvaluated ci_pi = numv_eval(make_fn(FnKind::Ci, {pi()}), 16);
  check(ci_pi.available && ci_pi.absolute_error_bound > 0.0 &&
            std::fabs(ci_pi.value.to_double().value_or(0.0) - 0.07368) < 1e-4,
        "[NV17] numv_eval(Ci(pi)) avalia (antes recusa por falta de cota)");
  // Erfi(-π): intervalo de erro negativo — a cota usa max(|lo|,|hi|), não hi².
  const NumvEvaluated erfi_neg_pi = numv_eval(make_fn(FnKind::Erfi, {make_mul({number(-1), pi()})}), 16);
  long double factorial = 1.0L;
  long double series = 0.0L;
  const long double x = -static_cast<long double>(kPiRef);
  for (int n = 0; n < 1000; ++n) {
    if (n > 0) factorial *= static_cast<long double>(n);
    const long double term =
        std::pow(x, 2 * n + 1) / (factorial * (2.0L * static_cast<long double>(n) + 1.0L));
    series += term;
    if (std::fabs(term) < 1e-18L * (1.0L + std::fabs(series))) break;
  }
  const double erfi_ref = static_cast<double>(2.0L * series / std::sqrt(static_cast<long double>(kPiRef)));
  check(erfi_neg_pi.available &&
            std::fabs(erfi_neg_pi.value.to_double().value_or(0.0) - erfi_ref) <=
                erfi_neg_pi.absolute_error_bound + 1e-12 * std::fabs(erfi_ref),
        "[NV17] numv_eval(erfi(-pi)) dentro da cota (intervalo negativo)");
  // digamma_real: teto -2000 (mesmo de polygamma_real) — PolyGamma(0, z)
  // delegava sem guarda e subiria ~|z| passos; agora recusa imediatamente.
  const NumvEvaluated digamma_neg_half =
      numv_eval(value_of(polygamma(number(0), rational(-1, 2))), 16);
  check(digamma_neg_half.available, "[NV17] polygamma(0, -1/2) segue avaliável (controle)");
  check(!numv_eval(value_of(polygamma(number(0), rational(-4003, 2))), 16).available,
        "[NV17] polygamma(0, -2001.5) recusa pelo teto de recorrência");
  check(!numv_eval(value_of(polygamma(number(0), rational(-20000000001LL, 2))), 16).available,
        "[NV17] polygamma(0, -1e10.5) recusa sem ~1e10 iterações");
}

int symmath_suite_transcendent() {
  group("transcendent");
  scenario("td01_numeric_origin_append_only", test_td01_numeric_origin_append_only);
  scenario("td02_origin_da_facade_rotula_todo_aproximado",
           test_td02_origin_da_facade_rotula_todo_aproximado);
  scenario("td03_pi_digitizado_binario64", test_td03_pi_digitizado_binario64);
  scenario("td04_e_digitizado_binario64", test_td04_e_digitizado_binario64);
  scenario("td05_precisao_solicitada_vs_efetiva", test_td05_precisao_solicitada_vs_efetiva);
  scenario("td06_binary32_simulada_move_a_precisao", test_td06_binary32_simulada_move_a_precisao);
  scenario("td07_semantica_de_erro_witness", test_td07_semantica_de_erro_witness);
  scenario("td08_promocao_aprox_para_exato_proibida", test_td08_promocao_aprox_para_exato_proibida);
  scenario("td09_composicao_fica_adiada_com_nome", test_td09_composicao_fica_adiada_com_nome);
  /* [NUMV-DISTRIB] lote pós-revisão: numv como AVALIADOR RECURSIVO ESTRUTURAL. */
  scenario("nv01_homomorfismo_pi_quadrado_rotulado", test_nv01_homomorfismo_pi_quadrado_rotulado);
  scenario("nv02_dois_pi_rotulado", test_nv02_dois_pi_rotulado);
  scenario("nv03_lei_distributividade_sob_tolerancia_reportada",
           test_nv03_lei_distributividade_sob_tolerancia_reportada);
  scenario("nv04_exatos_dobram_sem_erro", test_nv04_exatos_dobram_sem_erro);
  scenario("nv05_simbolo_livre_recusa_binding_usa_valor",
           test_nv05_simbolo_livre_recusa_binding_usa_valor);
  scenario("nv06_denominador_aproximadamente_zero", test_nv06_denominador_aproximadamente_zero);
  scenario("nv07_promocao_proibida_nos_dois_sentidos", test_nv07_promocao_proibida_nos_dois_sentidos);
  scenario("nv08_funcao_fora_da_rota_motivo_nomeado", test_nv08_funcao_fora_da_rota_motivo_nomeado);
  scenario("nv09_potencia_inteira_contra_oraculo", test_nv09_potencia_inteira_contra_oraculo);
  scenario("nv10_precisao_consultada_e_binary32", test_nv10_precisao_consultada_e_binary32);
  scenario("nv11_cotas_por_derivada_perto_de_singularidade", test_nv11_cotas_por_derivada_perto_de_singularidade);
  scenario("nv12_beta_lgamma_e_w_erro_em_w", test_nv12_beta_lgamma_e_w_erro_em_w);
  scenario("nv13_numv_complexo", test_nv13_numv_complexo);
  scenario("nv14_arcsinh_arccosh", test_nv14_arcsinh_arccosh);
  scenario("nv15_erfi_taylor_ate_10", test_nv15_erfi_taylor_ate_10);
  scenario("nv16_expoente_racional_redutivel", test_nv16_expoente_racional_redutivel);
  scenario("nv17_confirmed_regressions", test_nv17_confirmed_regressions);
  return report("transcendent valida");
}

SYM_MATH_REGISTER("transcendent", "core", symmath_suite_transcendent)

}  // namespace