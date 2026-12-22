// Desigualdades — tipos fundamentais (§1/§10 da especificação do dono,
// docs/spec_desigualdades.md, commit 50f56e7).
//
// DECISÃO DE REPRESENTAÇÃO (registrada na spec e aqui):
//   * O portador EM AST é o já existente nó relacional de nível Expression
//     (FnKind EvEqual/EvNotEqual/EvLess/EvGreater +EvGreaterEq/EvLessEq [DESIG-FASE1]),
//     construído pelas fábricas cond_equal/cond_greater/.../cond_geq/cond_leq de
//     core/expression.hpp. UMA só verdade em AST: formatador, parser e solve continuam
//     vendo os mesmos nós de sempre (append-only no enumerador).
//   * `Relation` abaixo é a FACE TIPADA do módulo: enum fechado das SEIS relações da spec
//     (§1), com tabelas de inversão/negação/estrictidão — é sobre ele que as regras
//     matemáticas (properties/transformations) operam, nunca sobre reescrita cega de AST.
//   * Predicados de HIPÓTESE (positive/nonzero/greater de core/assumptions.hpp) permanecem
//     o canal de CONDIÇÕES: toda transformação publica validade via Assumptions (§objetivo
//     final da spec), e SignAnalysis (analysis.hpp) lê essas hipóteses.
//
// DESVIO DA SPEC DOCUMENTADO (§12 usa NodePtr nos structs): aqui lhs/rhs são `Expression`,
// o handle de valor da casa (NodePtr é ponteiro cru de nó sem semântica de nulidade pública;
// Expression carries is_null() tipado). Estruturalmente idêntico ao pedido.
#pragma once
#include "symmath/core/api.hpp"

#include <string_view>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// §1 — as seis relações. ORDEM ESTÁVEL (append-only, espelho de DEC-35): não renumerar.
enum class Relation { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

/// Nome ASCII canônico da relação (borda diagnóstica/impressão): "=", "!=", "<", "<=", ">", ">=".
SYMMATH_API std::string_view relation_symbol(Relation relation);
/// Nó AST portador da relação (cond_* correspondente). Lados nulos => Expression() nula.
SYMMATH_API std::optional<Expression> relation_to_expression(Relation relation, const Expression& lhs,
                                              const Expression& rhs);
/// Inverso de relation_to_expression: reconhece os SEIS nós relacionais binários;
/// falso para qualquer outro nó (logicos EvAnd/EvOr/EvNot ficam fora — ver InequalitySystem).
SYMMATH_API bool relation_from_expression(const Expression& expression, Relation* out);

/// ESTRITO (> ou <) vs não-estrito (>=, <=, ==, !=). §2: a estrictidão governa reflexividade
/// (a<a falso) e combinações transitivas mistas.
SYMMATH_API bool relation_is_strict(Relation relation);
/// TROCA DE SENTIDO (§4, tabela multiplicativa): inversão de < > e <= >=; = e != são simétricas.
SYMMATH_API Relation relation_reverse(Relation relation);
/// COMPLEMENTO lógico (negação): < vira >=, = vira != etc. — usado por recusas/exportações.
SYMMATH_API Relation relation_negate(Relation relation);

/// Uma desigualdade atômica: lhs R rhs (§10). Pré-condição das fábricas: lados não-nulos.
struct InequalityConstraint {
  Expression lhs = Expression();
  Relation relation = Relation::Equal;
  Expression rhs = Expression();
};

/// Validade estrutural: ambos os lados presentes. (Domínio matemático — sinal, ordem total —
/// NÃO é checado aqui: isso é papel do SignAnalysis e das regras.)
SYMMATH_API bool is_valid_constraint(const InequalityConstraint& constraint);
/// Igualdade ESTRUTURAL dos três campos (comparação útil para pins dourados e consumers;
/// equivalência MATEMÁTICA entre constraints vive em verify/regras, nunca aqui).
inline bool operator==(const InequalityConstraint& a, const InequalityConstraint& b) {
  return a.lhs == b.lhs && a.relation == b.relation && a.rhs == b.rhs;
}
inline bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b) {
  return !(a == b);
}
/// Fábrica validada: lados nulos => Expression() nulo no campo lhs marca invalidity? NÃO —
/// a casa recusa entrada inválida por ausência tipada: esta função devolve um constraint com
/// lhs nulo exatamente quando a entrada era inválida; quem consome checa is_valid_constraint.
SYMMATH_API InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                                const Expression& rhs);
/// Projeção para AST (o portador único de verdade — ver topo do arquivo).
SYMMATH_API std::optional<Expression> constraint_to_expression(const InequalityConstraint& constraint);
/// Reconstrução a partir de um nó relacional binário; falso se o nó não é desigualdade atômica.
SYMMATH_API bool constraint_from_expression(const Expression& expression,
                                            InequalityConstraint* out);

/// §10 — operador lógico de agregação. A árvore lógica RECURSIVA vive em AST
/// (cond_and/cond_or aninhados); este enum nomeia o laço local de um sistema.
enum class LogicalOperator { And, Or };

/// Sistema de desigualdades (§10): lista de constraints sob UM operador local.
/// Sistemas com aninhamento mais profundo são representados pela AST cond_and/cond_or;
/// system_from_expression/system_to_expression fazem a ponte nos dois sentidos.
struct InequalitySystem {
  std::vector<InequalityConstraint> constraints;
  LogicalOperator op = LogicalOperator::And;
};

/// Ponte AST -> sistema: aceita List de constraints atômicas unidas por EvAnd/EvOr na raiz.
/// Falso para qualquer outra forma (ausência tipada, jamais palpite).
SYMMATH_API bool system_from_expression(const Expression& expression, InequalitySystem* out);
/// Ponte sistema -> AST: um único constraint vira seu nó direto; n>1 vira cond_and/cond_or.
SYMMATH_API std::optional<Expression> system_to_expression(const InequalitySystem& system);

}  // namespace symmath