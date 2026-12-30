// machine_precision_test — família "machine_precision".
// PINS da missão "precisão da máquina como parâmetro de configuração":
//   (a) este arquivo FALHA (compilação) antes do plumbing — a API ainda não existe;
//   (b) default = binary64 MEDIDO ⇒ comportamentos IDÊNTICOS aos literais históricos
//       (recognize 1/3@1e-12, compare/approximately_equal com tolerância default antiga);
//   (c) config binary32 SIMULADA ⇒ recognizers exigem tolerância coerente com ~7 dígitos e
//       RECUSAM o que binary64 aceitava (tolerância abaixo da resolução da máquina = ausência
//       nomeada), witnesses carregam a precisão usada; config restaurada ao final (RAII).
#include "harness.hpp"

#include "symmath/core/machine_precision.hpp"

#include <limits>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Guard RAII: a config global é processo-único; cada cenário devolve o mundo binário64 ao sair.
struct PrecisionGuard {
  MachinePrecision salvo = machine_precision();
  ~PrecisionGuard() { set_machine_precision(salvo); }
};

// Config simulada de binary32 (IEEE 754 binário32: 24 bits de mantissa, 8 de expoente) — só
// números, sem hardware: documenta o impacto esperado no alvo embarcado (ESP32 FPU diverso).
MachinePrecision binary32_simulada() { return machine_precision_from_ieee(24, 8); }

void test_default_e_binary64_medido() {
  const MachinePrecision atual = machine_precision();
  check(atual.mantissa_bits == 53, "default: mantissa de binary64 (DBL_MANT_DIG=53)");
  check(atual.exponent_bits == 11, "default: campo expoente de binary64 (11 bits)");
  check(atual.decimal_digits == 16, "default: 16 dígitos decimais distinguíveis (ceil(53·log10 2))");
  check(atual.eps == std::numeric_limits<double>::epsilon(),
        "default: eps MEZIDO de numeric_limits<double> (não literal solto)");
  check(machine_eps() == std::numeric_limits<double>::epsilon(), "machine_eps() reflete a config");
}

void test_derivados_reproduzem_os_literais_historicos() {
  // A derivação NÃO pode mudar comportamento no mundo atual: estes literais são EXATAMENTE os
  // que o código usava hardcoded antes (pin de equivalência bit-a-bit).
  check(machine_default_tolerance() == 1e-12, "tolerância default derivada == 1e-12 histórico");
  check(machine_working_digits() == 15, "dígitos de trabalho derivados == 15 histórico");
  // REVIEW(unhandled)[confirmed]: machine_power_of_ten(-31) and (19) -> saturated 1e-30/1e18; expected a check of the documented [-30,18] clamp.
  check(machine_power_of_ten(-16) == 1e-16, "pow10(-16) == 1e-16 histórico (corte de convergentes)");
  check(machine_power_of_ten(15) == 1e15, "pow10(15) == 1e15 histórico (teto de magnitude)");
}

void test_comportamento_default_identico_ao_pre_plumbing() {
  const PrecisionGuard guard;   // default explícito por construction
  // Reconhecer-racional: mesmo veredicto pré-plumbing (1/3 dentro de 1e-12).
  const auto terceiro = recognize_rational(0.3333333333333333, 1e-12, 1000);
  check(terceiro.representative && *terceiro.representative == Rational{1, 3},
        "default: recognize 1/3@1e-12 continua aceito (comportamento inalterado)");
  check(terceiro.machine_mantissa_bits == 53,
        "witness carrega a precisão usada (binary64 no default)");
  check(terceiro.machine_resolution_floor == 0.0, "aceite não registra piso de recusa");
  // Comparação do mundo aproximado: defaults sem argumento continuam idênticos ao 1e-12 antigo.
  const Numeric soma{0.1 + 0.2};
  check(soma.compare(Numeric{0.3}) == 0, "default: compare sem tolerância ≈ igual ao 1e-12 antigo");
  check(soma.approximately_equal(Numeric{0.3}), "default: approximately_equal inalterado");
  check(!soma.approximately_equal(Numeric{0.3}, 1e-20),
        "tolerância EXPLÍCITA apertada continua recusando (sem cumplicidade da config)");
}

void test_binary32_simulada_recusa_o_que_binary64_aceitava() {
  const PrecisionGuard guard;
  const double valor = 0.3333333333333333;   // o MESMO valor que binary64 aceita em 1e-12
  // Mundo atual: aceito (pré-condição pinada acima). Sob binary32 simulada:
  set_machine_precision(binary32_simulada());
  check(machine_precision().eps == std::numeric_limits<float>::epsilon(),
        "binary32 simulada: eps medido de numeric_limits<float>");
  check(machine_working_digits() == 6, "binary32 simulada: 6 dígitos de trabalho garantidos");
  check(machine_decimal_digits() == 7, "binary32 simulada: 7 dígitos distinguíveis");
  // (c) tolerância pedido em 1e-12 está ABAIXO da resolução (~1.19e-7): recusa NOMEADA —
  // exatamente o que binary64 aceitava deixa de ser publicado sem prova possível.
  const auto recusado = recognize_rational(valor, 1e-12, 1000);
  check(!recusado.representative.has_value(),
        "binary32: recognize@1e-12 RECUSA (tolerância abaixo da resolução da máquina)");
  check(recusado.machine_resolution_floor == std::numeric_limits<float>::epsilon(),
        "binary32: recusa carrega o piso efetivo (justificativa nomeada consultável)");
  // Tolerância COERENTE com ~7 dígitos: publicada com witness rotulado pela precisão usada.
  const auto aceito = recognize_rational(valor, 1e-6, 1000);
  check(aceito.representative && *aceito.representative == Rational{1, 3},
        "binary32: recognize@1e-6 (coerente) continua reconhecendo 1/3");
  check(aceito.machine_mantissa_bits == 24, "binary32: witness rotula a mantissa usada (24)");
  check(aceito.achieved_error <= 1e-6, "binary32: achieved_error reportado dentro da tolerância");
  // Comparações do mundo aproximado sobem PROPORCIONALMENTE com a config.
  // REVIEW(defect)[confirmed]: binary32 machine_default_tolerance() -> 1e-3, but only >1e-12 is asserted; expected ==1e-3 (decimal_digits 7 - 4).
  check(machine_default_tolerance() > 1e-12, "binary32: tolerância default sobe (proporcional)");
  check(Numeric{1.0}.compare(Numeric{1.0 + 1e-4}) == 0,
        "binary32: compare sem argumento usa a tolerância derivada da config");
}

void test_set_get_consulta_unique() {
  PrecisionGuard guard;
  MachinePrecision custom = machine_precision_from_ieee(32, 8);   // formato declarado pelo embedder
  custom.decimal_digits = 10;                                     // dígitos explícitos da config
  set_machine_precision(custom);
  check(machine_precision().mantissa_bits == 32 && machine_precision().exponent_bits == 8,
        "set/get: config global única reflete o declarado pelo embedder");
  // REVIEW(defect)[confirmed]: custom decimal_digits=10 -> machine_default_tolerance() == 1e-6, but only !=1e-12 is asserted; expected ==1e-6.
  check(machine_default_tolerance() != 1e-12, "consultas derivadas seguem a config declarada");
  set_machine_precision(machine_precision_measure_binary64());
  check(machine_precision().eps == std::numeric_limits<double>::epsilon(),
        "restauração: measure_binary64() repõe o mundo medido do host");
}

int symmath_suite_machine_precision() {
  group("machine_precision");
  test_default_e_binary64_medido();
  test_derivados_reproduzem_os_literais_historicos();
  test_comportamento_default_identico_ao_pre_plumbing();
  test_binary32_simulada_recusa_o_que_binary64_aceitava();
  test_set_get_consulta_unique();
  return failures();
}

SYM_MATH_REGISTER("machine_precision", "machine_precision", symmath_suite_machine_precision)

}  // namespace