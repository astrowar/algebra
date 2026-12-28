// Limites de recursos — ESQUELETO (tipado, sem strings).
//
// traduz $RecursionLimit / $IterationLimit e os limites de custo ja usados pelas
// opcoes de transformacao. Centralizar aqui evita que cada modulo invente o seu
// proprio par de contadores, e mantem a diagnostica enumerada.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/complexity.hpp"   // estimate_footprint (cobrança pré-alocação R4(1))

#include <chrono>
#include <cstddef>

namespace symmath {

// [MEM-BUDGET/R4] Orçamento de memória LIGADO por default conforme a arbitragem do dono
// (docs/arbitragem_rodada_consolidacao.md, item "Memory budget 256 KB — Aprovar"). O valor zero
// PERMANECE como desligamento explícito documentado ("sem teto de memória"), preservando o
// comportamento histórico desktop a critério do chamador.
inline constexpr std::size_t kDefaultMemoryBudgetBytes = 256 * 1024;

// Fator de segurança sobre estimate_footprint() — requisito R4(4). Medido (sonda de pico com
// override de operator new/delete, docs/memoria_embarcada_es32.md §Conclusões): a estimativa
// SUBESTIMA o heap real em ~1,6× no caso pesado; o fator inteiro conservativo 2 cobre essa
// subestimação e contabiliza de forma consistente tanto buffers temporários quanto nós
// permanentes dentro da mesma cobrança pré-alocação. A sonda de medição NÃO entra na lib.
inline constexpr std::size_t kFootprintSafetyFactor = 2;

/**
 * @details Indica se uma forma excede o orçamento de memória estimado.
 * @param form Expressão cuja pegada é estimada.
 * @param memory_budget_bytes Orçamento em bytes; zero desliga o teto.
 * @return true quando a estimativa de pegada multiplicada pelo fator de segurança excede o orçamento.
 */
SYMMATH_API bool over_memory_estimate(const Expression& form, std::size_t memory_budget_bytes);

enum class LimitExceeded;  // definido abaixo; `ResourceLimits::check` já o usa

struct ResourceLimits {
  long long recursion_depth = 256;   // analogous a $RecursionLimit
  long long iterations = 32;         // analogous a $IterationLimit
  std::size_t max_nodes = 1024;      // teto de crescimento da AST
  std::chrono::milliseconds time_budget{0};  // 0 => sem limite temporal

  // Orçamento em BYTES (D25). Contar nós não basta em alvo embarcado: sizeof(Node) medido é 192
  // bytes em x86-64, e cada nó ainda aloca buffers filhos. Zero significa "sem teto de memória"
  // (desligamento EXPLÍCITO documentado); o default ligado é kDefaultMemoryBudgetBytes (R4(5)).
  std::size_t memory_budget_bytes = kDefaultMemoryBudgetBytes;

  /**
   * @details Indica se uma contagem de nós excede o teto de nós.
   * @param nodes Número de nós a verificar.
   * @return true quando nodes é maior que max_nodes.
   */
  SYMMATH_API bool exceeds(std::size_t nodes) const;

  /**
   * @details Indica se um tamanho estimado em bytes excede o orçamento de memória.
   * @param estimated_bytes Tamanho estimado a verificar.
   * @return true quando o orçamento está ligado e estimated_bytes é maior que ele.
   */
  SYMMATH_API bool exceeds_memory(std::size_t estimated_bytes) const;

  /**
   * @details Indica se uma estimativa de pegada excede o orçamento de memória após o fator de segurança.
   * @param footprint_bytes Estimativa de pegada antes do fator de segurança.
   * @return true quando a pegada com fator de segurança excede o orçamento ligado.
   */
  SYMMATH_API bool exceeds_memory_estimate(std::size_t footprint_bytes) const;

  /**
   * @details Indica se uma profundidade de recursão excede o teto `recursion_depth`.
   * @param depth Profundidade observada (folha = 1).
   * @return true somente quando `recursion_depth > 0` e depth é maior que ele; teto <= 0 desliga o teto.
   */
  SYMMATH_API bool exceeds_recursion_depth(std::size_t depth) const;

  /**
   * @details Indica se um tempo decorrido excede o orçamento temporal `time_budget`.
   * @param elapsed Tempo decorrido desde o início da chamada, em relógio steady.
   * @return true somente quando `time_budget` é positivo e elapsed é maior que ele; zero desliga o teto.
   */
  SYMMATH_API bool exceeds_time_budget(std::chrono::steady_clock::duration elapsed) const;

  /**
   * @details Checagem única dos tetos, na precedência RecursionDepth > Iterations > NodeBudget >
   * MemoryBudget > TimeBudget (primeiro teto violado vence; os demais campos são só lidos).
   * @param depth Profundidade observada (folha = 1).
   * @param iterations_used Passadas já completadas.
   * @param nodes Contagem de nós observada.
   * @param footprint_bytes Estimativa de pegada antes do fator de segurança.
   * @param elapsed Tempo decorrido desde o início da chamada.
   * @return Primeiro `LimitExceeded` violado, ou `LimitExceeded::None` se nenhum teto estourou.
   */
  SYMMATH_API LimitExceeded check(std::size_t depth, long long iterations_used, std::size_t nodes,
                                  std::size_t footprint_bytes,
                                  std::chrono::steady_clock::duration elapsed) const;
};

enum class LimitExceeded { None, RecursionDepth, Iterations, NodeBudget, MemoryBudget, TimeBudget };  // TimeBudget append-only (S-10)

/**
 * @details Devolve o nome textual de um motivo de limite excedido.
 * @param reason Motivo cuja representação textual é pedida.
 * @return Nome ASCII do motivo ou ? para valor desconhecido.
 */
SYMMATH_API const char* limit_exceeded_name(LimitExceeded reason);  // diagnostico

/**
 * @details Devolve os limites padrão de recursos vigentes.
 * @return Cópia dos ResourceLimits padrão atuais.
 * @note A leitura é por cópia do estado global de configuração single-thread.
 */
SYMMATH_API ResourceLimits default_limits();

/**
 * @details Substitui os limites padrão de recursos vigentes.
 * @param limits Conjunto completo de novos limites.
 * @note Configuração global sem lock, no contrato single-thread; zero em um teto numérico desliga esse teto.
 */
SYMMATH_API void set_default_limits(const ResourceLimits& limits);

/**
 * @details Escopo RAII sobre os limites padrão: instala `limits` na construção e restaura
 * exatamente os limites vigentes antes da construção na destruição.
 * @param limits Limites a instalar durante a vida do escopo.
 * @note Mantém o fallback global legado (`default_limits`/`set_default_limits`) sem vazamento
 * entre cenários; preferir passar `ResourceLimits` por chamada nas faces que aceitam um.
 */
class LimitsScope {
 public:
  explicit LimitsScope(ResourceLimits limits);
  ~LimitsScope();

  LimitsScope(const LimitsScope&) = delete;
  LimitsScope& operator=(const LimitsScope&) = delete;
  LimitsScope(LimitsScope&&) = delete;
  LimitsScope& operator=(LimitsScope&&) = delete;

 private:
  ResourceLimits saved_;
};

}  // namespace symmath
