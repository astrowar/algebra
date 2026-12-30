// EDOs — face AVANÇADA: eventos, valor de contorno, rigidez e jacobiana automática.
//
// POR QUE ESTE ARQUIVO EXISTE SEPARADO DE numeric/ode.hpp
// `ode.hpp` declara o DOMÍNIO do integrador com honestidade: problema de valor inicial (IVP), sem
// valor de contorno, sem DAE, sem atraso. Cada lacuna seguinte do docs/roadmap_edo.txt (§2/§5/§6)
// precisa de superfície PÚBLICA nova — enum aditivo (DEC-35), campo novo ou função nova — e a casa
// tem regra para isso: superfície não nasce sem corpo mensurado, mas TAMBÉM não fica invisível.
// Este cabeçalho é a SUPERFÍCIE DECLARADA dessas lacunas: tipos + funções que existem, linkam e
// respondem, e cujo corpo devolve AUSÊNCIA NOMEADA (FailureKind + literal `reason`) até que os
// cards correspondentes (EDO-002b eventos, SOLV-F4b/EDO-R-BVP contorno, EDO-005/EDO-R-IMPL rigidez,
// ROAD-012 jacobiana) tenham corpo medido. A recusa carrega o canal; nenhum número é fabricado.
//
// Duas lições da Wolfram moldam o desenho daqui (mesmas de ode.hpp):
//   * um evento não é "um valor especial que aparece na saída" — é uma CONDIÇÃO com cruzamento
//     datado; por isso `OdeEvent` guarda a condição e `OdeCrossing` guarda onde ela mudou de sinal.
//     Enquanto não há gancho no integrador, o outcome diz que não há cruzamento MEDIDO, nunca zero.
//   * valor de contorno não é IVP com outro rótulo: y(a)=α e y(b)=β pedem um laço externo sobre a
//     trajetória (shooting/diferenças finitas/colocação). Sem esse laço, `bvp_shooting` recusa em vez
//     de chutar a derivada inicial que faria o problema fechar.
//
// ORDEM DE CHECAGEM (contrato único deste arquivo): validação estrutural da entrada ANTES da
// capacidade. Entrada fora do domínio => `FailureKind::InvalidArgument` com motivo próprio; entrada
// bem-formada mas sem corpo => `FailureKind::NotProven` (E-05: ausência de capacidade não é
// `NotSupported`) com o literal de `ode_advanced_absence_reason`. Desde E-02, cada recusa viaja
// também como `OdeAdvancedRefusal` tipado no campo `refusal` dos outcomes; `reason` é só o
// diagnóstico derivado de `ode_advanced_refusal_name`.
// As faces NUNCA lançam: a ausência volta tipada no resultado, para funcionar igual nos dois perfis
// (exceções em host e trap embarcado) — pinável em `ctest` sem depender do modo de compilação.
//
// TAMANHO (prioridade declarada do dono, docs/mission_rules.md + size_ledger.md): este lote é só
// declaração — structs triviais, enums e quatro funções curtas. Nenhum byte de tabela de método,
// nenhum coeficiente de Runge-Kutta novo entra aqui; quem medir footprint depois desta frente deve
// ver que a surface custa quase nada e o corpo (quando vier) é que paga KiB (EDO-005 ≈ 8–12 KiB EST).
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure_enums.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/numeric/ode.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

// Registro OBSERVÁVEL das faces deste cabeçalho. Serve para o chamador perguntar "isso existe no
// build atual?" sem fazer heurística por string: hoje as quatro resposta `false`, e essa verdade é
// pinada por teste (tests/ode_advanced_contract_test.cpp). Quando um corpo landar, ONLY o bit
// daquela face muda — a forma das structs não muda, e por isso nada existente repina.
enum class OdeAdvancedFace { Events, BoundaryValue, StiffnessDiagnosis, AutomaticJacobian };

/**
 * @details Indica se a capacidade da face avançada de EDO está disponível neste build.
 * @return true somente quando um corpo medido está presente; atualmente false para todas as faces.
 */
SYMMATH_API bool ode_advanced_available(OdeAdvancedFace face);

// E-02: recusa TIPADA das faces avançadas (docs/architecture/modules/numeric.md §4). Um valor
// por defeito nomeável; `reason` (const char*) nos outcomes é diagnóstico DERIVADO de
// `ode_advanced_refusal_name`, nunca a fonte da verdade. Os valores de capacidade são por face
// (o literal histórico de `ode_advanced_absence_reason` é o nome de cada um), não um genérico
// único, para que dois defeitos distintos nunca compartilhem um valor.
// APPEND-ONLY: valores 0..12 estáveis; novos motivos só no fim.
enum class OdeAdvancedRefusal {
  SystemWithoutUnknowns,          // equações ou unknowns ausentes (InvalidArgument)
  SystemWithoutVariable,          // variável nula (InvalidArgument)
  EmptyEventList,                 // lista de eventos vazia (InvalidArgument)
  NullCondition,                  // condição de evento nula (InvalidArgument)
  DirectionOutOfRange,            // direction fora de {-1, 0, +1} (InvalidArgument)
  NonRationalIntervalBounds,      // borda de intervalo não-racional (InvalidArgument)
  MissingBoundaryConditions,      // condições de contorno ausentes (InvalidArgument)
  ComponentOutOfRange,            // componente fora de unknowns (InvalidArgument)
  NullBoundaryValue,              // valor de borda nulo (InvalidArgument)
  EventDetectionNotImplemented,   // capacidade: sem gancho de detecção de eventos (NotProven)
  BvpBackendNotImplemented,       // capacidade: sem backend de shooting (NotProven)
  StiffnessMeasureNotImplemented, // capacidade: sem medição de rigidez (NotProven)
  JacobianNotImplemented          // capacidade: sem conversão estado->símbolo (NotProven)
};

/**
 * @details Devolve a recusa tipada de ausência da face avançada de EDO.
 * @return OdeAdvancedRefusal da capacidade ausente (enum; a conversao para
 * texto e da UI). Valor fora de faixa cai em BvpBackendNotImplemented (primeira
 * capacidade declarada) — nunca UB por valor invalido.
 */
SYMMATH_API OdeAdvancedRefusal ode_advanced_absence_reason(OdeAdvancedFace face);

/**
 * @details Devolve o literal diagnóstico canônico de um OdeAdvancedRefusal.
 * @return Nome ASCII do motivo (o literal histórico da face), ou "?" para valor fora de faixa.
 */
SYMMATH_API const char* ode_advanced_refusal_name(OdeAdvancedRefusal refusal);

/**
 * @details Mapeia um OdeAdvancedRefusal para o FailureKind canônico (E-01).
 * @return InvalidArgument para defeitos de entrada; NotProven para capacidade ausente
 *         (os demais FailureKind novos — BudgetExhausted/SingularityEncountered/Divergent/
 *         Incomplete — não têm evidência nesta TU stub: nenhum orçamento, polo, divergência
 *         ou resultado parcial é medido aqui); InvalidArgument para valor fora de faixa.
 */
SYMMATH_API FailureKind ode_advanced_refusal_failure_kind(OdeAdvancedRefusal refusal);

// --- Eventos / detecção de cruzamentos (EDO-002b, alias de busca EDO-R-EVT) ---------------------

/// Condição monitorada durante a integração. Convenção: `condition` é lida como `g(x, y) == 0`;
/// o cruzamento é a troca de sinal de g ao longo dos nós da trajetória.
///   direction = 0  accepts any crossing; +1/-1 keep only the increasing/decreasing ones;
///   terminal    = true declares that the integration STOPS at the hit (the event ends the model,
///                 not just annotates it — e.g. impact, threshold, breakdown).
struct OdeEvent {
  Expression condition;         // expressão em x e nas componentes do sistema; null => InvalidArgument
  long long direction = 0;      // -1 | 0 | +1; outro valor => InvalidArgument (não há "qualquer sinal")
  bool terminal = false;        // interromper a integração no cruzamento
};

/// O que SERIA publicado quando existir corpo: um cruzamento datado sobre a trajetória.
/// `position` é o nó onde a troca de sinal foi observada (refinamento futuro pode estreitá-lo com
/// bisseção racional de src/numeric/roots.cpp — decisão pendente do dono, ver docs/tests/
/// ode_avancado_numerico.md). `value` é g naquele nó, assinado — a evidência do cruzamento.
struct OdeCrossing {
  std::size_t event_index = 0;   // qual OdeEvent da lista entrou em cruzamento — 0-based: 0 é o primeiro evento da lista (índice em std::vector<OdeEvent>)
  Rational position;             // abscissa do nó onde o sinal trocou
  Rational value;                // valor da condição no nó (sinal da evidência)
};

/// Resultado COM canal: `crossings` vazio + NotProven/"no_event_detection_hook" = capacidade
/// ausente; InvalidArgument = entrada malformada; None + Converged = cruzamentos medidos (só no
/// dia em que houver corpo — hoje inalcançável por construção). Vazio mudo NÃO é resultado válido.
/// `refusal` é a recusa tipada (E-02); `reason` é seu diagnóstico derivado.
struct OdeEventsOutcome {
  std::vector<OdeCrossing> crossings;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotProven;
  std::optional<OdeAdvancedRefusal> refusal;  // presente em toda recusa; vazio em sucesso
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Verifica se há cruzamentos resolvidos sem falha.
   * @return true quando failure não é falha e crossings não está vazio.
   */
  SYMMATH_API bool resolved() const {
    return !is_failure(failure) && !crossings.empty();
  }
};

/**
 * @details Localiza cruzamentos de eventos ao longo da solução do sistema.
 * @param events condições de evento monitoradas.
 * @return OdeEventsOutcome com cruzamentos quando medidos, ou ausência nomeada.
 * @note Entrada malformada devolve InvalidArgument com um destes literais (mesma ordem de checagem do corpo): "empty_event_list", "null_condition", "direction_out_of_range", "system_without_unknowns" (equações ou unknowns ausentes), "system_without_variable" ou "non_rational_interval_bounds"; entrada bem-formada devolve NotProven "no_event_detection_hook" (refusal EventDetectionNotImplemented), pois ainda não há gancho de detecção.
 */
SYMMATH_API OdeEventsOutcome locate_ode_events(const OdeSystem& system, const OdeRange& range,
                                              const std::vector<OdeEvent>& events);

// --- Problema de valor de contorno (SOLV-F4b, alias de busca EDO-R-BVP) -------------------------
// `ode.hpp` diz explicitamente que valor de contouro esta FORA do dominio daquele cabecalho. A
// superficie abaixo declara a Borda sem inventar metodo: quem chama recebe recusa nomeada, nao um
// shooting silencioso com derivada inicial chutada.

/// Uma condição de contorno: exige `y_component(a) == at_start` e `y_component(b) == at_end`.
/// Os valores são expressões (o contrato exato da casa pede racionais para o laço interno; o gate
/// de irracionalidade é decisão do dono e por isso NÃO é simulado aqui).
struct BvpCondition {
  std::size_t component = 0;     // 0-based: índice em BvpProblem::system.unknowns (0 = unknowns[0], primeiro unknown; faixa [0, unknowns.size()-1])
  Expression at_start;           // valor pedido na borda esquerda do intervalo
  Expression at_end;             // valor pedido na borda direita do intervalo
};

/// Problema de valor de contorno de segunda ordem reduzido à forma canônica de primeira ordem
/// MESMA aceita por `OdeSystem` (ordem > 1 continua alcançável só por composição vetorial — a regra
/// declarada em src/numeric/ode.cpp não muda aqui).
struct BvpProblem {
  OdeSystem system;                        // equações na forma y_i' = g_i(x, y_1..y_n)
  OdeRange interval;                       // [a, b]; as duas bordas precisam ser racionais
  std::vector<BvpCondition> conditions;    // >= 1; vazio => problema sub-determinado
};

/// Resultado do laço de shooting (ou de qualquer backend de contorno): a solução só vem preenchida
/// com corpo real; `residual` é o erro de fechamento da borda que não pegou — HOJE nenhum dos dois
/// é produzido, e `integrated == false` marca exatamente isso. Resíduo SEM corpo seria palpite, por
/// isso ele vive em `std::optional<Rational>`: opcional vazio = "nada alegável".
struct ShootingOutcome {
  OdeSolution solution;                     // vazio enquanto não há corpo (status default = ausência)
  std::optional<Rational> residual;         // |y(b) - beta| na norma escolhida; ausente hoje
  bool integrated = false;                  // true somente quando a trajetória foi efetivamente medida
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotProven;
  std::optional<OdeAdvancedRefusal> refusal;  // presente em toda recusa; vazio em sucesso
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Verifica se o resultado de shooting foi integrado sem falha.
   * @return true quando integrated é verdadeiro e failure não é falha.
   */
  SYMMATH_API bool resolved() const { return integrated && !is_failure(failure); }
};

/**
 * @details Resolve um problema de valor de contorno pelo método de shooting.
 * @return ShootingOutcome com solução e resíduo quando integrados, ou ausência nomeada.
 * @note Entrada malformada devolve InvalidArgument; entrada bem-formada devolve NotProven "bvp_backend_not_implemented" (refusal BvpBackendNotImplemented).
 */
SYMMATH_API ShootingOutcome bvp_shooting(const BvpProblem& problem, const OdeOptions& options = {});

// --- Diagnóstico de rigidez (EDO-005 / EDO-R-IMPL) ---------------------------------------------

/// Veredito de rigidez. Campos de capacidade futura (`fastest_scale`, `slowest_scale`,
/// `ratio_estimate`) ficam como opcionais VAZIOS: publicá-los preenchidos sem corpo é fabulação.
/// Rigidez é uma propriedade MEDIDA (razão entre escalas temporais da trajetória), não inferida do
/// nome do método — por isso a face devolve ausência em vez de um `bool stiff` opinativo.
struct StiffnessDiagnosis {
  std::optional<Rational> fastest_scale;   // escala temporal rápida; ausente sem corpo
  std::optional<Rational> slowest_scale;   // escala temporal lenta; ausente sem corpo
  std::optional<Rational> ratio_estimate;  // razão declarada; ausente sem corpo
  long long sampled_nodes = 0;             // nós usados na medição; 0 = nenhuma amostra colhida
  bool stiff_declared = false;             // true somente quando há medição sustentando a palavra
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotProven;
  std::optional<OdeAdvancedRefusal> refusal;  // presente em toda recusa; vazio em sucesso
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Verifica se o diagnóstico de rigidez foi declarado sem falha.
   * @return true quando failure não é falha e stiff_declared é verdadeiro.
   */
  SYMMATH_API bool resolved() const { return !is_failure(failure) && stiff_declared; }
};

/**
 * @details Estima a rigidez do sistema sobre o intervalo.
 * @return StiffnessDiagnosis com escalas quando medidas, ou ausência nomeada.
 * @note Entrada malformada devolve InvalidArgument; entrada bem-formada devolve NotProven "stiffness_measure_not_implemented" (refusal StiffnessMeasureNotImplemented).
 */
SYMMATH_API StiffnessDiagnosis stiffness_diagnosis(const OdeSystem& system, const OdeRange& range);

// --- Jacobiana automática do campo (ROAD-012, pré-requisito de EDO-005) -------------------------

/// Matriz jacobiana ∂g_i/∂y_j do campo, em linha-major (i por componente, j por derivada).
/// Linhas vazias = nenhuma linha medida. `complete()` é a única fonte de verdade sobre a reach:
/// hoje falso, por construção.
struct JacobianOutcome {
  std::vector<std::vector<Expression>> rows;   // rows.size() == components quando completo
  std::size_t components = 0;                  // tamanho do estado declarado no sistema
  FailureKind failure = FailureKind::NotProven;
  std::optional<OdeAdvancedRefusal> refusal;  // presente em toda recusa; vazio em sucesso
  NumericStatus status = NumericStatus::NotConverged;
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Verifica se a jacobiana está completa sem falha.
   * @return true quando failure não é falha, rows cobre todos os componentes e components é maior que zero.
   */
  SYMMATH_API bool complete() const {
    return !is_failure(failure) && rows.size() == components && components > 0;
  }
};

/**
 * @details Calcula a jacobiana simbólica do campo vetorial do sistema.
 * @return JacobianOutcome com as linhas da jacobiana quando completas, ou ausência nomeada.
 * @note Entrada malformada devolve InvalidArgument; entrada bem-formada devolve NotProven "state_back_substitution_not_implemented" (refusal JacobianNotImplemented).
 */
SYMMATH_API JacobianOutcome ode_jacobian(const OdeSystem& system);

}  // namespace symmath