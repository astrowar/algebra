// Invariantes de construcao da AST — ESQUELETO.
//
// Feedback (item 3.1): o modelo atual usa uma struct cujos campos dependem de `type`,
// permitindo estados invalidos. Este modulo oferece um verificador explicito para testes
// e depuracao; a mudanca estrutural recomendada (Node interno + fabricas validadas em
// detail::, ou std::variant por especie de no) permanece pendente e precisa decidir antes
// do Algebra Engine, pois afeta todas as construcoes internas.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/fwd.hpp"  // so declaracoes: const Expression&

namespace symmath {

/**
 * @details Testa se o nó respeita as aridades e identidades exigidas por sua espécie.
 * @param expression Expressão examinada.
 * @return true quando bem formado; expressão nula conta como válida.
 */
SYMMATH_API bool node_invariants_hold(const Expression& expression);

/**
 * @details Retorna o nome do problema encontrado, ou nullptr quando válido.
 * @param expression Expressão examinada.
 * @return "invariante de no violada" quando inválida; nullptr caso contrário.
 */
SYMMATH_API const char* invariant_violation(const Expression& expression);

}  // namespace symmath
