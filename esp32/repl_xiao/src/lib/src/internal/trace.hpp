// Coleta de tracing estruturado — unidade privada (nao e API publica).
//
// Canal unico de auditoria/derivacao dos modulos de calculo, controlado por TOGGLE DE BUILD:
//   cmake -DSYMMATH_TRACE=ON   (define SYMMATH_TRACE=1 para lib e consumidores)
// Com o flag OFF (release/embarcado/caminho shipped) a macro TRACE_STEP expande para ((void)0):
// o codigo de coleta NAO EXISTE — custo zero garantido em tempo de compilacao e nenhum impacto no
// orcamento por modulo (build-embed nunca define o flag). See docs/trace_design.md.
//
// Contrato C1: no caminho shipped nada aqui existe, logo nada viola pureza. Em build de diagnostico
// (opt-in via SYMMATH_TRACE) o coletor usa um vetor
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

/**
 * @details Indica se o coletor de tracing está ativo neste build de diagnóstico.
 * @return Verdadeiro quando compilado com SYMMATH_TRACE.
 */
SYMMATH_API bool trace_enabled();                 // sempre true quando compilado; reserva futura
/**
 * @details Descarta todos os passos acumulados pelo coletor de tracing.
 */
SYMMATH_API void trace_clear();                   // descarta passos acumulados
/**
 * @details Devolve a sequência acumulada de passos e limpa o coletor.
 * @return Passos acumulados, em ordem de registro.
 */
SYMMATH_API std::vector<TraceStep> trace_drain(); // devolve (e limpa) a sequencia acumulada

namespace internal {

/**
 * @details Converte um Rational para a forma Expression canônica de um campo de TraceStep.
 * @return Expressão canônica do racional.
 */
Expression trace_expression(const Rational& value);

/**
 * @details Devolve a própria expressão para um campo de TraceStep.
 * @return `value` inalterada.
 */
Expression trace_expression(const Expression& value);

/**
 * @details Registra um passo de tracing com estágio, entrada, saída e nota.
 * @param stage Nome do estágio, por convenção "módulo/regra".
 * @note Nunca lança: uma falha do tracer não pode derrubar a operação auditada.
 */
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
