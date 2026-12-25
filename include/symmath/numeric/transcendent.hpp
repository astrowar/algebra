// [TRANSCENDENTES] Digitação HONESTA de pi/e — passo 3 do roadmap de consolidação
// (docs/arbitragem_rodada_consolidacao.md, decisão do dono "Digitação de transcendentes:
// Aprovar com restrições"). Semântica amarrada em tests/transcendent_test.cpp:
//   * π/e BRUTOS fecham em aproximação double ROTULADA (NumericOrigin::MachineApproximation);
//     a constante simbólica (Constant node) NÃO muda — segue existindo como exato;
//   * toda a precisão é CONSULTADA de include/symmath/core/machine_precision.hpp
//     (docs/machine_precision.md §4: "digitação futura consultará ESTA config") — zero literal
//     de precisão solto neste módulo;
//   * achieved_error é cota SUPERIOR ao erro real (resto da série + arredondamento do double),
//     no molde witness de recognize_rational/R5 — nunca palpite mudo;
//   * REGRA INEGOCIÁVEL: o resultado jamais volta a exato (to_rational() nullopt via facade);
//   * composição (pi*pi, 2*pi, pi+e…) fica [ADIADO]: MEDIDO, compor exigiria reabrir a borda
//     numeric_from_expression (recusa de constantes pineada em core_numbers [F1/rollout]) ou uma
//     segunda verdade de avaliação fora da trajetória auditável de n_value — recusa NOMEADA
//     "composed_transcendent_deferred" em vez de aproximação silenciosa.
#pragma once

#include "symmath/core/expression.hpp"
#include "symmath/core/numeric_facade.hpp"   // NumericOrigin — rótulo canônico append-only
#include "symmath/algebra/structural.hpp"    // [NUMV-DISTRIB] Replacement — bindings da sessão reusados

#include <cstddef>
#include <vector>

namespace symmath {

enum class TranscendentRefusal {
  ComposedDeferred,      // árvore composta com pi/e: só constantes BRUTAS são digitizadas ([ADIADO])
  InvalidDigitsRequest   // dígitos solicitados <= 0 (molde da recusa de n_value)
};

/**
 * @details Devolve o nome diagnóstico da recusa de transcendente.
 * @return Nome ASCII da recusa, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* transcendent_refusal_name(TranscendentRefusal refusal);

struct TranscendentDigits {
  bool available = false;
  TranscendentRefusal refusal = TranscendentRefusal::ComposedDeferred;
  const char* symbol = nullptr;                  // "pi"/"e" quando disponível
  NumericOrigin origin = NumericOrigin::Exact;   // available ⇒ MachineApproximation (rotulado)
  double value = 0.0;                           // aproximação representável na máquina (round-nearest)
  long long requested_digits = 0;               // (§4 do dono) precisão SOLICITADA pelo chamador
  long long effective_digits = 0;               // (§4) efetivamente representada: min(pedido, working)
  unsigned mantissa_bits = 0;                   // proveniência: machine_precision() na fabricação
  std::size_t decimal_digits = 0;               // idem (dígitos decimais distinguisháveis)
  double truncation_error_bound = 0.0;          // resto da série (Leibniz/geométrica): cota rigorosa
  double representation_error = 0.0;            // |double − referência H-dígitos| medido em Q EXATO
  double achieved_error = 0.0;                  // trunc + rep: contém o erro REAL (witness pattern R5)
  const char* method = nullptr;                 // "machin_leibniz" / "series_fatorial"
  const char* rounding = "ieee754-round-nearest";   // modo de arredondamento DECLARADO (§4 do dono)

  /**
   * @details Devolve o nome da recusa, ou "" quando a digitalização está disponível.
   * @return Nome da recusa, ou cadeia vazia quando disponível.
   */
  const char* refusal_name_or_empty() const {
    return available ? "" : transcendent_refusal_name(refusal);
  }
};

/**
 * @details Digitaliza uma constante bruta pi ou e com cota de erro honesta.
 * @param requested_digits dígitos solicitados pelo chamador; valores <= 0 são recusados.
 * @return TranscendentDigits com valor rotulado MachineApproximation e cota de erro, ou recusa nomeada.
 * @note Composição com pi/e é recusa nomeada; o resultado nunca volta a exato.
 */
SYMMATH_API TranscendentDigits transcendental_digits(const Expression& expression,
                                                     long long requested_digits);

// ===== [NUMV-DISTRIB] AVALIADOR RECURSIVO ESTRUTURAL de numv ====================================
// Decisão do dono (lote pós-revisão): 'numv(x*y)=numv(x)*numv(y)… propriedades distributivas muito
// simples'. Este avaliador PERCORRE a árvore aplicando o homomorfismo OPERADOR A OPERADOR, com:
//   * DUAS trilhas por nó — EXATA (facade numeric_* sobre canon_rat_*: racionais/inteiros dobram
//     SEM erro, cota zero) e APROXIMADA (double, válida quando as folhas cabem em double);
//   * promoção composition-wise: qualquer folha aproximada ⇒ resultado aproximado ROTULADO
//     (REGRA INEGOCIÁVEL nos DOIS sentidos: aprox→exato jamais; exato puro jamais rebaixado);
//   * propagação de ERRO pior-caso afim DOCUMENTADA por operador (o passo de arredondamento da
//     máquina entra como eps·|saída| em cada lançamento — consulta machine_precision(), nunca
//     literal solto):
//       soma         : Δsaída = Δa + Δb + eps·|saída|;
//       produto      : Δsaída = |a|·Δb + |b|·Δa + Δa·Δb + eps·|saída|   (cota via
//                      valores parciais — dono pediu exatamente este molde);
//       quociente    : Δsaída = (|a|·Δb + |b|·Δa + Δa·Δb)/q² + eps·|saída|, com GUARDA HONESTA de
//                      denominador≈0 (|q| abaixo da resolução distinguível ⇒ recusa nomeada;
//                      q exato zero ⇒ divisão_by_zero distinto);
//       potência inteira n: produto ITERADO |n| vezes aplicando a regra do produto (teto de
//                      workload documentado ⇒ exponent_beyond_recursive_cap); n<0 via 1/base^|n|.
//   * FOLHAS decididas por quem as possui: Rational ⇒ exato; pi/e ⇒ transcendental_digits acima
//     (digitização pela infra machine_precision do commit bdf3f2f — nunca hardcoded); ilha Numeric
//     ⇒ valor com cota de representação por convenção ulp (origem desconhecida: eps·|v|+eps);
//     símbolo com BINDING numérico usa o valor do binding (molde Replacement; ciclo ⇒ ausência
//     nomeada); símbolo livre ⇒ symbol_not_bound (ausência legítima — não é palpite).
// Dígitos EFETIVOS: trilha exata ⇒ min(pedido, working) com cota 0; aproximada ⇒ clamp(floor(log10
// (|v|/Δ)), 0, working) — dígitos significativos corretos na definição clássica.
// APPEND-ONLY: os ordinais abaixo são contrato para pins externos (tests/transcendent_test.cpp nv*).
enum class NumvRefusal {
  SymbolNotBound,          // símbolo sem binding numérico na sessão/lista recebida
  DivisionByZero,          // denominador EXATO zero (ausência nomeada, jamais Inf)
  DenominatorNearZero,     // |denominador| abaixo da resolução distinguível da config
  FunctionOutsideRoute,    // nó de função fora da rota numérica (sin(π), exp(π)…): fn_name nomeia
  NonIntegerExponent,      // expoente NÃO inteiro: a fatia do dono cobre '^ inteiro'
  ExponentBeyondCap,       // |expoente| além do cap de workload iterativo
  BindingCycle,            // binding auto-referente (laço infinito evitado por ausência)
  MagnitudeOutsideDouble,  // racional fora do alcance de double E sem trilha exata possível
  InvalidDigitsRequest,    // dígitos solicitados <= 0 (molde digits_invalid_request)
  UnsupportedForm          // qualquer outra forma (List, comparacoes, Extended, nulo…)
};

/**
 * @details Devolve o nome canônico ASCII da recusa do avaliador numv.
 * @return Nome ASCII da recusa, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* numv_refusal_name(NumvRefusal refusal);   // nomes canônicos ASCII

struct NumvEvaluated {
  bool available = false;
  NumvRefusal refusal = NumvRefusal::UnsupportedForm;
  /**
   * @details Devolve o nome da recusa, ou "" quando a avaliação está disponível.
   * @return Nome da recusa, ou cadeia vazia quando disponível.
   */
  const char* refusal_name_or_empty() const {
    return available ? "" : numv_refusal_name(refusal);
  }
  NumericValue value;               // presente ⇔ available (kind carrega o rótulo honesto)
  // Complexo: re/im aproximados com cota em MÓDULO (complex_error_bound). Quando
  // is_complex, `value` carrega apenas um marcador machine(0) — as partes vivem aqui.
  bool is_complex = false;
  double complex_re = 0.0;
  double complex_im = 0.0;
  double complex_error_bound = 0.0;
  NumericOrigin origin = NumericOrigin::Exact;   // DERIVADO de value (numeric_origin_of)
  double absolute_error_bound = 0.0;   // witness R5: contém o desvio REAL; 0.0 ⇔ trilha exata
  long long requested_digits = 0;      // (§4 do dono) precisão SOLICITADA pelo chamador
  long long effective_digits = 0;      // (§4) dígitos significativos EFETIVAMENTE corretos
  unsigned mantissa_bits = 0;           // proveniência: machine_precision() na fabricação
  std::size_t decimal_digits = 0;       // idem (dígitos decimais distinguisháveis)
  const char* method = nullptr;         // última regra aplicada: "soma_cotas", "produto_valores_
                                        // parciais", "quociente_guarda_eps",
                                        // "potencia_inteira_iterada", "folha_digitada",
                                        // "folha_ilha", "exact_canonical_fold"
  const char* fn_name = nullptr;        // FunctionOutsideRoute: nome do catálogo ("sin", "exp"…)
                                        // — motivo NOMEADO POR CASO do resíduo histórico
                                        // <transcendent_not_digitized>; nullptr nos demais casos
  const char* rounding = "ieee754-round-nearest";   // modo declarationado (§4 do dono)
};

/**
 * @details Avalia a árvore estruturalmente propagando trilha exata e aproximada.
 * @param requested_digits dígitos solicitados pelo chamador.
 * @param bindings bindings numéricos opcionais para símbolos, com padrão nullptr.
 * @return NumvEvaluated com valor rotulado e cota de erro, ou recusa nomeada.
 * @note Símbolo sem binding devolve ausência nomeada; a trilha exata nunca é promovida de aproximada.
 */
SYMMATH_API NumvEvaluated numv_eval(const Expression& root, long long requested_digits,
                                    const std::vector<Replacement>* bindings = nullptr);

}  // namespace symmath