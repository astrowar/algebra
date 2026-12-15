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
//
// [DEC-52/GAP-AM · convenção-de-aridade-vazia DECLARADA] As duas verdades convivem por design:
// - lado ESTRUTURAL (este módulo): a espécie Add/Mul exige arity >= 1 e node_invariants_hold
//   reporta make_add({})/make_mul({}) como violação — a detecção permanece intacta;
// - lado CANONICAL (poly_canon/equivalent/expand): soma vazia ≡ 0 e produto vazio ≡ 1 valem
//   como identidades de anel (verificação exata à mão registrada em DEC-52 Q2) e são publicadas
//   abertamente. Recusa é contrato para AUSÊNCIA-de-suporte, nunca para identidade-algébrica-
//   provada — logo a aridade vazia NÃO é aqui rejeitada nem endurecida (forma-c DEC-38).
// Pin discriminante da convenção: grupo dec52_convencao_aridade_vazia em core_integrity_test.
SYMMATH_API bool node_invariants_hold(const Expression& expression);

// Nome do problema encontrado, ou nullptr quando o no e valido (diagnostico).
SYMMATH_API const char* invariant_violation(const Expression& expression);

}  // namespace symmath
