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

#include <optional>

#include <string_view>
#include <vector>

#include "symmath/core/expression.hpp"

namespace symmath {

// §1 — as seis relações. ORDEM ESTÁVEL (append-only, espelho de DEC-35): não renumerar.
enum class Relation { Equal, NotEqual, Less, LessEqual, Greater, GreaterEqual };

/**
 * @details Retorna o símbolo ASCII canônico de uma relação.
 * @param relation Relação a representar.
 * @return Símbolo da relação: "=", "!=", "<", "<=", ">" ou ">=".
 * @note Valor fora do enumerador devolve "?".
 */
SYMMATH_API std::string_view relation_symbol(Relation relation);
/**
 * @details Constrói o nó AST relacional para uma relação e seus dois lados.
 * @param relation Relação a representar.
 * @param lhs Lado esquerdo.
 * @param rhs Lado direito.
 * @return Nó AST correspondente, ou nullopt se algum lado for nulo ou a relação estiver fora do enumerador.
 */
SYMMATH_API std::optional<Expression> relation_to_expression(Relation relation, const Expression& lhs,
                                              const Expression& rhs);
/**
 * @details Reconhece um nó AST relacional binário e extrai a relação correspondente.
 * @param expression Expressão a inspecionar.
 * @return Relação quando `expression` é um dos seis nós relacionais binários; nullopt caso contrário.
 * @note `out` nulo ou nó de outra forma devolvem false.
 */
SYMMATH_API std::optional<Relation> relation_from_expression(const Expression& expression);

/**
 * @details Indica se uma relação é estrita.
 * @param relation Relação a verificar.
 * @return true apenas para Less e Greater.
 */
SYMMATH_API bool relation_is_strict(Relation relation);
/**
 * @details Inverte o sentido de uma relação ao trocar os lados.
 * @param relation Relação a inverter.
 * @return Relação invertida; Equal e NotEqual são simétricas e permanecem iguais.
 * @note Valor fora do enumerador devolve Equal.
 */
SYMMATH_API Relation relation_reverse(Relation relation);
/**
 * @details Retorna o complemento lógico de uma relação.
 * @param relation Relação a negar.
 * @return Relação negada, por exemplo Less vira GreaterEqual.
 * @note Valor fora do enumerador devolve Equal.
 */
SYMMATH_API Relation relation_negate(Relation relation);

/// Uma desigualdade atômica: lhs R rhs (§10). Lados como `std::optional`:
/// nullopt = lado ausente (make_constraint engaja os dois; is_valid_constraint
/// distingue ausência de valor — nunca Expression() nulo como sentinela).
struct InequalityConstraint {
  std::optional<Expression> lhs;
  Relation relation = Relation::Equal;
  std::optional<Expression> rhs;
};

/**
 * @details Indica se uma constraint tem ambos os lados presentes.
 * @param constraint Constraint a validar.
 * @return true quando lhs e rhs não são nulos.
 * @note Não verifica sinal nem ordem matemática.
 */
SYMMATH_API bool is_valid_constraint(const InequalityConstraint& constraint);
/**
 * @details Compara estruturalmente duas constraints.
 * @param a Primeira constraint.
 * @param b Segunda constraint.
 * @return true quando lhs, relation e rhs são iguais nos dois operandos.
 * @note Comparação estrutural, não equivalência matemática.
 */
SYMMATH_API bool operator==(const InequalityConstraint& a, const InequalityConstraint& b);
/**
 * @details Indica se duas constraints diferem estruturalmente.
 * @param a Primeira constraint.
 * @param b Segunda constraint.
 * @return true quando `a` não é estruturalmente igual a `b`.
 */
SYMMATH_API bool operator!=(const InequalityConstraint& a, const InequalityConstraint& b);
/**
 * @details Constrói uma InequalityConstraint a partir de dois lados e de uma relação.
 * @param lhs Lado esquerdo.
 * @param relation Relação entre os lados.
 * @param rhs Lado direito.
 * @return Constraint construída com os valores recebidos.
 * @note Não valida os lados: quem consome deve checar is_valid_constraint.
 */
SYMMATH_API InequalityConstraint make_constraint(const Expression& lhs, Relation relation,
                                                const Expression& rhs);
/**
 * @details Converte uma constraint para seu nó AST relacional.
 * @param constraint Constraint a converter.
 * @return Nó AST correspondente, ou nullopt quando um lado é nulo.
 */
SYMMATH_API std::optional<Expression> constraint_to_expression(const InequalityConstraint& constraint);
/**
 * @details Reconstrói uma constraint a partir de um nó relacional binário.
 * @param expression Expressão a inspecionar.
 * @return Constraint quando `expression` é um nó relacional binário; nullopt caso contrário.
 * @note `out` nulo ou forma não relacional devolvem false.
 */
SYMMATH_API std::optional<InequalityConstraint> constraint_from_expression(
                                            const Expression& expression);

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

/**
 * @details Reconstrói um sistema de desigualdades a partir de uma expressão lógica.
 * @param expression Expressão a inspecionar.
 * @return Sistema quando `expression` é um nó relacional único ou uma List/EvAnd/EvOr de constraints atômicas; nullopt caso contrário.
 * @note `out` nulo ou qualquer filho não atômico invalida o sistema inteiro (tudo-ou-nada).
 */
SYMMATH_API std::optional<InequalitySystem> system_from_expression(
                                            const Expression& expression);
/**
 * @details Converte um sistema de desigualdades para sua expressão lógica.
 * @param system Sistema a converter.
 * @return Nó AST do sistema, ou nullopt quando o sistema está vazio ou contém constraint inválido.
 * @note Sistema unitário vira o nó direto; sistemas maiores viram cond_and/cond_or conforme `op`.
 */
SYMMATH_API std::optional<Expression> system_to_expression(const InequalitySystem& system);

}  // namespace symmath