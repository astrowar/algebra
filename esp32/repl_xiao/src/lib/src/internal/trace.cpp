// Implementacao do coletor de tracing — ver src/internal/trace.hpp e docs/trace_design.md.
// Compila a NADA quando SYMMATH_TRACE esta off (o header nem declara nada neste caso).
#include "internal/trace.hpp"

#if defined(SYMMATH_TRACE) && SYMMATH_TRACE

#include <utility>

namespace symmath {
namespace {

/**
 * @details Devolve o armazenamento estático do coletor de tracing deste build de diagnóstico.
 * @return Vetor compartilhado de passos acumulados.
 */
std::vector<TraceStep>& trace_store() {
  static std::vector<TraceStep> store;
  return store;
}

}  // namespace

/**
 * @details Indica se o coletor de tracing está ativo neste build de diagnóstico.
 * @return Sempre verdadeiro neste build de diagnóstico.
 */
bool trace_enabled() { return true; }

/**
 * @details Descarta todos os passos acumulados pelo coletor de tracing.
 */
void trace_clear() { trace_store().clear(); }

/**
 * @details Devolve a sequência acumulada de passos e limpa o coletor.
 * @return Passos acumulados, em ordem de registro.
 */
std::vector<TraceStep> trace_drain() {
  std::vector<TraceStep> drained = trace_store();
  trace_store().clear();
  return drained;
}

namespace internal {

/**
 * @details Registra um passo de tracing com estágio, entrada, saída e nota.
 * @param stage Nome do estágio, por convenção "módulo/regra".
 * @note Nunca lança: uma falha do tracer não pode derrubar a operação auditada.
 */
void trace_record(std::string stage, const Expression& input, const Expression& output,
                  std::string note) {
  trace_store().push_back(TraceStep{std::move(stage), input, output, std::move(note)});
}

}  // namespace internal

// --- corpos inline extraídos do header (declarações ficam no .hpp) ---
namespace internal {

/**
 * @details Converte um Rational para a forma Expression canônica de um campo de TraceStep.
 * @return Expressão canônica do racional.
 */
Expression trace_expression(const Rational& value) {
  return canon_rat_expr(value);   // forma canônica única (inteiro vira number(Integer))
}

/**
 * @details Devolve a própria expressão para um campo de TraceStep.
 * @return `value` inalterada.
 */
Expression trace_expression(const Expression& value) { return value; }

}  // namespace internal
}  // namespace symmath

#endif
