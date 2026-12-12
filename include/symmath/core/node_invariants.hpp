// Invariantes de construcao da AST — ESQUELETO.
//
// Feedback (item 3.1): o modelo atual usa uma struct cujos campos dependem de `type`,
// permitindo estados invalidos. Este modulo oferece um verificador explicito para testes
// e depuracao; a mudanca estrutural recomendada (Node interno + fabricas validadas em
// detail::, ou std::variant por especie de no) permanece pendente e precisa decidir antes
// do Algebra Engine, pois afeta todas as construcoes internas.
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/expression.hpp"

namespace symmath {

// true quando o no respeita as aridades/identidades exigidas por sua especie.
SYMMATH_API bool node_invariants_hold(const Expression& expression);

// Nome do problema encontrado, ou nullptr quando o no e valido (diagnostico).
SYMMATH_API const char* invariant_violation(const Expression& expression);

}  // namespace symmath
