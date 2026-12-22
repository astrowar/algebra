// Coleta de tracing estruturado — unidade privada (nao e API publica).
//
// Canal unico de auditoria/derivacao dos modulos de calculo, controlado por TOGGLE DE BUILD:
//   cmake -DSYMMATH_TRACE=ON   (define SYMMATH_TRACE=1 para lib e consumidores)
// Com o flag OFF (release/embarcado/caminho shipped) a macro TRACE_STEP expande para ((void)0):
// o codigo de coleta NAO EXISTE — custo zero garantido em tempo de compilacao e nenhum impacto no
// orcamento por modulo (build-embed nunca define o flag). See docs/trace_design.md.
//
// Contrato C1: no caminho shipped nada aqui existe, logo nada viola pureza. Em build de diagnostico
// (opt-in, como SYMMATH_ALLOW_EXCEPTIONS trata excecoes fora do embarcado) o coletor usa um vetor
// estatico sem sincronizacao: aceitável apenas nesse modo — builds de investigacao sao single-thread
// por convencao e o dreno (trace_drain) zera a colecao.
#pragma once

#if defined(SYMMATH_TRACE) && SYMMATH_TRACE

#include <string>
#include <vector>

#include "internal/poly_canon.hpp"   // canon_rat_expr (forma canônica de Rational)

#include "symmath/core/api.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {

// Um passo do canal de derivacao: em que estagio da regra, com que entrada e com que saida.
struct TraceStep {
  std::string stage;    // convenio "modulo/regra", ex.: "integrate/row_log_ratio"
  Expression input;     // expressao que entrou no estagio (pode ser nula)
  Expression output;    // expressao produzida (pode ser nula)
  std::string note;     // decisao/justificativa curta (coeficientes, motivo, custo...)
};

// Flags do coletor (compilados apenas neste modo):
SYMMATH_API bool trace_enabled();                 // sempre true quando compilado; reserva futura
SYMMATH_API void trace_clear();                   // descarta passos acumulados
SYMMATH_API std::vector<TraceStep> trace_drain(); // devolve (e limpa) a sequencia acumulada

namespace internal {

// Rational -> Expression para os campos input/output do TraceStep (somente modo diagnostico;
// no caminho shipped esta funcao nem existe — ver docs/trace_design.md).
inline Expression trace_expression(const Rational& value) {
  return canon_rat_expr(value);   // forma canônica única (inteiro vira number(Integer))
}

// Faceta identidade: Expression ja preenche o campo input/output de TraceStep como esta.
// Reusa o Core existente (sem segunda representacao); resolve os call sites que ja tem
// Expression pronto, ex.: src/linalg/solve.cpp determinant/det_symbolic. O overload de
// Rational permanece por correspondencia exata,logo nenhum site existente muda.
inline Expression trace_expression(const Expression& value) { return value; }

// Ponto de gravacao usado pela macro. Nunca lancca: em modo diagnostico falhar ao tracer nao pode
// derrubar a operacao auditada (contrato de ausencia explicita vale para o RESULTADO, nao o trace).
SYMMATH_API void trace_record(std::string stage, const Expression& input,
                              const Expression& output, std::string note);

}  // namespace internal
}  // namespace symmath

// Macro unica de instrumentacao. Argumentos nao sao avaliados quando o flag esta OFF.
#define TRACE_STEP(stage, input, output, note) \
  ::symmath::internal::trace_record((stage), (input), (output), (note))

#else  // sem toggle: compile-time zero, codigo nem existe

#define TRACE_STEP(stage, input, output, note) ((void)0)

#endif