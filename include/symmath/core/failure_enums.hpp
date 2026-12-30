// Enumeracoes de falha: FailureKind (especie) e FailureFamily (familia dona).
//
// Header FOLHA (so api.hpp): failure_detail.hpp, failure.hpp e
// failure_matrix.hpp dependem dele sem ciclo. Os valores sao APPEND-ONLY
// (DEC-35): estaveis bit-a-bit; novos valores so no fim.
#pragma once
#include "symmath/core/api.hpp"

namespace symmath {

// Especie de falha do canal estruturado.
enum class FailureKind {
  None,            // operacao concluiu dentro dos limites
  NotSupported,    // operacao ainda nao tem implementacao (estagio esqueleto)
  InvalidArgument, // entrada fora do dominio esperado (ex.: denominador zero)
  ResourceLimit,   // iteracoes, profundidade, nos ou orcamento temporal estourados
  // APPEND-ONLY (E-01/DEC-35): valores 0..3 acima sao estaveis bit-a-bit; novos
  // valores so sao acrescentados no fim. ResourceLimit permanece legal como valor
  // legado (catch-all historico); os valores abaixo o substituem em novos sitios.
  BudgetExhausted,    // um teto/orcamento cortou o trabalho (retentavel com maior orcamento)
  NotProven,          // candidato existe, mas um gate de verificacao nao fechou
  SingularityEncountered, // polo/singularidade nao-integravel encontrada (E-07)
  Divergent,          // serie/soma provada divergente (nao e "nao implementado")
  Incomplete          // resultado parcial publicado; completude nao estabelecida (E-01)
};

// Familia DONA do motivo: espelha as pastas publicas de `include/symmath/`.
// Ordem estavel (append-only, ver bloco de topo): nao renumerar.
enum class FailureFamily { Numeric, Algebra, Solver, Calculus, Linalg, Engine,
                           // [DESIG-FASE1] espelho da pasta publica include/symmath/inequalities/
                           // (append-only no fim: renumerar migraria consumidores dos literais).
                           Inequalities,
                           // Sentinela append-only: contagem de familias reais (valores 0..6
                           // estaveis). Nao eh uma familia; failure_family_name(Count) == "?".
                           Count };


/**
 * @details Retorna o nome diagnóstico canônico de um FailureKind.
 * @param kind Tipo de falha consultado.
 * @return Literal ASCII do tipo; "?" para valor fora do enum.
 */
SYMMATH_API const char* failure_kind_name(FailureKind kind);

/**
 * @details Testa se um FailureKind representa falha.
 * @param kind Tipo de falha consultado.
 * @return true quando o tipo não é FailureKind::None.
 */
SYMMATH_API bool is_failure(FailureKind kind);

}  // namespace symmath
