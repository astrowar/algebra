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

#include "symmath/core/constants.hpp"
#include "symmath/core/machine_precision.hpp"
#include "symmath/core/numeric_core.hpp"
#include "symmath/numeric/transcendent.hpp"

#include <cmath>
#include <cstring>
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
  check(std::fabs(d.value - kPiRef) <= d.achieved_error,
        "[TRANSCENDENTES R2/R7] erro REAL cabe DENTRO da cota publicada (bound honesto)");
}

void test_td07_semantica_de_erro_witness() {
  const TranscendentDigits d = transcendental_digits(pi(), 16);
  check(d.truncation_error_bound >= 0.0 && d.representation_error >= 0.0,
        "[TRANSCENDENTES R2] cotas não-negativas por construção");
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
  check(!n_value(pi(), 16).trustworthy(),
        "[TRANSCENDENTES R3] n_value(pi) segue Unknown — sem segunda verdade na rota exata");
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
  return report("transcendent valida");
}

SYM_MATH_REGISTER("transcendent", "core", symmath_suite_transcendent)

}  // namespace