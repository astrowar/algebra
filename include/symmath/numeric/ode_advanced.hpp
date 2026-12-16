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
// bem-formada mas sem corpo => `FailureKind::NotSupported` com o literal de `ode_advanced_absence_reason`.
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
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/numeric/ode.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

// Registro OBSERVÁVEL das faces deste cabeçalho. Serve para o chamador perguntar "isso existe no
// build atual?" sem fazer heurística por string: hoje as quatro resposta `false`, e essa verdade é
// pinada por teste (tests/ode_advanced_contract_test.cpp). Quando um corpo landar, ONLY o bit
// daquela face muda — a forma das structs não muda, e por isso nada existente repina.
enum class OdeAdvancedFace { Events, BoundaryValue, StiffnessDiagnosis, AutomaticJacobian };

/// Nome diagnóstico da face ("events", "boundary-value", "stiffness-diagnosis", "automatic-jacobian").
/// Mesma família de diagnostico de `failure_kind_name`/`numeric_status_name`: ASCII estável, nunca
/// traduzido, porque é canal de log — não texto de apresentação.
SYMMATH_API const char* ode_advanced_face_name(OdeAdvancedFace face);

/// Literais de AUSÊNCIA por face: a razão nomeada que toda recusa-not-supported deste cabeçalho
/// carrega no campo `reason`. Expor o literal aqui (e não espalhá-lo no .cpp) permite ao consumidor
/// comparar por identidade de nome sem copiar strings: mesma técnica do [DES12-F] `FrontierReport`.
SYMMATH_API const char* ode_advanced_absence_reason(OdeAdvancedFace face);

/// Capacidade REAL do build nesta face. Hoje: sempre `false`. Não é stub preguiçoso — é a declaração
/// executável de que a capacidade ainda não foi medida/landed (docs/BLOCKING.md §C: EDO-002b, EDO-005).
SYMMATH_API bool ode_advanced_available(OdeAdvancedFace face);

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
  std::size_t event_index = 0;   // qual OdeEvent da lista entrou em cruzamento
  Rational position;             // abscissa do nó onde o sinal trocou
  Rational value;                // valor da condição no nó (sinal da evidência)
};

/// Resultado COM canal: `crossings` vazio + NotSupported/"no_event_detection_hook" = capacidade
/// ausente; InvalidArgument = entrada malformada; None + Converged = cruzamentos medidos (só no
/// dia em que houver corpo — hoje inalcançável por construção). Vazio mudo NÃO é resultado válido.
struct OdeEventsOutcome {
  std::vector<OdeCrossing> crossings;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
  SYMMATH_API bool resolved() const {
    return !is_failure(failure) && !crossings.empty();
  }
};

/// Localiza cruzamentos de eventos AO LONGO da solução do sistema.
///
/// CONTRATO hoje (superfície declarada, sem corpo): valida a entrada e devolve ausência nomeada.
///   events vazio                       -> InvalidArgument "empty_event_list"
///   alguma condition is_null           -> InvalidArgument "null_condition"
///   direction fora de {-1,0,+1}        -> InvalidArgument "direction_out_of_range"
///   caso contrário                     -> NotSupported "no_event_detection_hook"
/// Ausência real (não palpite): o integrador de `ode_solve_numeric` caminha em PASSOS ACEITOS sem
/// gancho de root-finding entre nós; publicar cruzamentos exigiria (a) amostrar g em cada nó,
/// (b) decidir política de refinamento entre nós racionais vizinhos e (c) tratar g nula exata num nó
/// (tangência ≠ cruzamento). Nenhuma dessas três decisões está ratificada pelo dono, logo a face
/// recusa em vez de escolher uma leitura plausible. Cards: EDO-002b (+2–3 KiB EST) / EDO-R-EVT.
///
/// @code
///   OdeSystem s = harmonic();               // x' = y, y' = -x, x(0)=1, y(0)=0
///   OdeEventsOutcome out = locate_ode_events(s, OdeRange{number(0), number(7)},
///                                             {OdeEvent{custom_function(X().symbol_identity(), {X()})}});
///   out.resolved();                            // false
///   out.failure == FailureKind::NotSupported;  // true
///   out.reason != nullptr;                     // "no_event_detection_hook"
/// @endcode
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
  std::size_t component = 0;     // índice em BvpProblem::system.unknowns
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
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return integrated && !is_failure(failure); }
};

/// Resolve um problema de valor de contorno pelo método de shooting.
///
/// CONTRATO hoje (superfície declarada, sem corpo): valida a entrada e devolve ausência nomeada.
///   system sem equações ou sem unknowns  -> InvalidArgument "system_without_unknowns"
///   variable nula                       -> InvalidArgument "system_without_variable"
///   condições vazias                    -> InvalidArgument "missing_boundary_conditions"
///   componente fora de unknowns         -> InvalidArgument "component_out_of_range"
///   at_start/at_end nulos               -> InvalidArgument "null_boundary_value"
///   bordas não racionais                -> InvalidArgument "non_rational_interval_bounds"
///   caso contrário                      -> NotSupported "bvp_backend_not_implemented"
/// Ausência real: shooting exige escolher a derivada inicial desconhecida por um laço externo
/// (Newton/bisseção sobre a trajetória) e o laço depende de capacity que a casa ainda não mediu
/// (card SOLV-F4b; dependências registradas: famílias n∈ℤ, DES-10, trig_reduce automático). Um chute
/// de slope produziria um número plausível e errado — precisamente o que este projeto recusa.
/// Diferenças finitas e colocação NÃO têm função própria neste lote: ficam registradas como parte da
/// mesma ausência (mesmo card), para não criar dois donos para uma lacuna (regra de TODO_old).
///
/// @code
///   BvpProblem p;  p.system = second_order_as_pair();  p.interval = OdeRange{number(0), number(1)};
///   p.conditions = {BvpCondition{0, number(0), number(1)}};
///   ShootingOutcome out = bvp_shooting(p);
///   out.integrated == false;                       // nada foi medido
///   out.failure  == FailureKind::NotSupported;     // capacidade ausente
///   out.reason   != nullptr;                       // "bvp_backend_not_implemented"
/// @endcode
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
  FailureKind failure = FailureKind::NotSupported;
  const char* reason = nullptr;
  SYMMATH_API bool resolved() const { return !is_failure(failure) && stiff_declared; }
};

/// Estima a rigidez do sistema sobre o intervalo, para o chamador escolher o integrador.
///
/// CONTRATO hoje (superfície declarada, sem corpo): valida a entrada e devolve ausência nomeada.
///   system sem equações ou sem unknowns -> InvalidArgument "system_without_unknowns"
///   variable nula                       -> InvalidArgument "system_without_variable"
///   bordas não racionais                -> InvalidArgument "non_rational_interval_bounds"
///   caso contrário                      -> NotSupported "stiffness_measure_not_implemented"
/// Ausência real: medir rigidez exige Jacobiana do campo (ROAD-012, pré-requisito parcial de
/// EDO-005) e comparação de espectro autovalor — capacity que a casa registrou como ≥8–12 KiB EST e
/// HOLD-declarada sob prioridade-TAMANHO. Dizer "stiff" sem espectro seria exatamente o tipo de
/// resposta plausível que a casa recusa; `stiff_declared` por isso só liga com medição.
/// Nota de coerência: `OdeMethod::BDF` já devolve ausência estruturada em `ode_solve_numeric` (NUM-03
/// method-honesty) — esta face NÃO reabre nem contradiz esse fato, só o torna interrogável.
///
/// @code
///   StiffnessDiagnosis d = stiffness_diagnosis(problems_system(), OdeRange{number(0), number(1)});
///   d.stiff_declared == false;              // nenhuma medição
///   d.sampled_nodes   == 0;                 // nenhum nó colhido
///   d.failure == FailureKind::NotSupported; // capacidade ausente
/// @endcode
SYMMATH_API StiffnessDiagnosis stiffness_diagnosis(const OdeSystem& system, const OdeRange& range);

// --- Jacobiana automática do campo (ROAD-012, pré-requisito de EDO-005) -------------------------

/// Matriz jacobiana ∂g_i/∂y_j do campo, em linha-major (i por componente, j por derivada).
/// Linhas vazias = nenhuma linha medida. `complete()` é a única fonte de verdade sobre a reach:
/// hoje falso, por construção.
struct JacobianOutcome {
  std::vector<std::vector<Expression>> rows;   // rows.size() == components quando completo
  std::size_t components = 0;                  // tamanho do estado declarado no sistema
  FailureKind failure = FailureKind::NotSupported;
  NumericStatus status = NumericStatus::NotConverged;
  const char* reason = nullptr;
  SYMMATH_API bool complete() const {
    return !is_failure(failure) && rows.size() == components && components > 0;
  }
};

/// Jacobiana simbólica do campo vetorial de um `OdeSystem` (a parte direita de cada equação).
///
/// CONTRATO hoje (superfície declarada, sem corpo): valida a entrada e devolve ausência nomeada.
///   system sem equações ou sem unknowns -> InvalidArgument "system_without_unknowns"
///   variable nula                       -> InvalidArgument "system_without_variable"
///   caso contrário                      -> NotSupported "state_back_substitution_not_implemented"
/// Ausência real: dentro do sistema canônico o campo escreve as componentes como
/// `custom_function("y_j", {x})` (convenção pública do integrador). Derivar ∂/∂y_j exige converter
/// essas chamadas de volta em símbolos livres antes de chamar `derive_vector` — conversão que vive
/// COMO DETALHE INTERNO de src/numeric/ode.cpp (pareamento bijetivo pela cabeça da derivada) e ainda
/// não tem face pública testada. Reimplementá-la às cegas publicaria números simbólicos sem prova;
/// recusa nomeada é o comportamento honesto. Card: ROAD-012 (BACKLOG-HOLD), reabre junto de EDO-005.
///
/// @code
///   JacobianOutcome j = ode_jacobian(rotation_system());
///   j.complete() == false;                          // nada calculado
///   j.rows.empty();                                 // zero linhas publicadas
///   j.failure == FailureKind::NotSupported;         // capacidade ausente
/// @endcode
SYMMATH_API JacobianOutcome ode_jacobian(const OdeSystem& system);

}  // namespace symmath