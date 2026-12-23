// Implementacao do coletor de tracing — ver src/internal/trace.hpp e docs/trace_design.md.
// Compila a NADA quando SYMMATH_TRACE esta off (o header nem declara nada neste caso).
#include "internal/trace.hpp"

#if defined(SYMMATH_TRACE) && SYMMATH_TRACE

#include <utility>

namespace symmath {
namespace {

// Estado do build de diagnostico: existencial somente nesta configuracao (ver cabecalho).
std::vector<TraceStep>& trace_store() {
  static std::vector<TraceStep> store;
  return store;
}

}  // namespace

// Sempre ativo neste build de diagnostico; existe como ponto unico caso um gate fino
// (ex.: NumericOptions.record_trace) queira consultar o estado do coletor.
bool trace_enabled() { return true; }

void trace_clear() { trace_store().clear(); }

std::vector<TraceStep> trace_drain() {
  std::vector<TraceStep> drained = trace_store();
  trace_store().clear();
  return drained;
}

namespace internal {

void trace_record(std::string stage, const Expression& input, const Expression& output,
                  std::string note) {
  trace_store().push_back(TraceStep{std::move(stage), input, output, std::move(note)});
}

}  // namespace internal

// --- corpos inline extraídos do header (declarações ficam no .hpp) ---
namespace internal {

Expression trace_expression(const Rational& value) {
  return canon_rat_expr(value);   // forma canônica única (inteiro vira number(Integer))
}

Expression trace_expression(const Expression& value) { return value; }

}  // namespace internal
}  // namespace symmath

#endif