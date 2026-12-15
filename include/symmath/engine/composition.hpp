// Composicao e operacoes funcions — ESQUELETO (API puramente funcional).
//
// traduz as ideias de "Functional Operations" para o contrato funcional:
//   * funcao e valor                -> lambda / apply_function (no core)
//   * mapear sobre a AST (Map)      -> map_terms
//   * etapas encadeadas (Nest)      -> nest / nest_list / nest_while / compose
//   * acumuladores (Fold)           -> fold_left
//   * filtrar subexpressoes         -> select_subexpressions por predicado tipado
//   * substituicao em profundidade  -> substitute / replace_all (patterns.hpp)
//   * iterar ate estabilizar        -> fixed_point / rewrite
//
// Tudo recebe e devolve valores; nenhuma rotina muta argumentos nem usa estado
// global. Estado atual: construcao funciona, traversal/reducao ainda nao existem.
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <initializer_list>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"  // FailureKind/FrontierReport — canal BUG-11
#include "symmath/engine/traversal.hpp"  // LevelSpec

namespace symmath {

// Funcao pura expressao -> expressao (sem contexto mutavel, sem saida por referencia).
SYMMATH_API using ExprFunction = std::function<Expression(const Expression&)>;

// Predicado tipado sobre a AST (analoge de ?Positive aplicado a nos internos).
SYMMATH_API using ExpressionPredicate = std::function<bool(const Expression&)>;

// Operacao binaria acumulada (analoge de Fold / Plus@@@).
SYMMATH_API using ExprBinary = std::function<Expression(const Expression&, const Expression&)>;

// Operacao sobre uma tupla de expressoes correspondentes (MapThread).
SYMMATH_API using ExprMultiFunction = std::function<Expression(const std::vector<Expression>&)>;

// Embrulha um termo simbolico (Lambda) como funcao executavel em C++.
// Mantem a distincao entre "dado simbolico" e "codigo executavel" (ver D10).
SYMMATH_API ExprFunction apply_term(const Expression& function_term);

// Aplica `function` a cada termo da AST (traversal real por niveis, ver engine-rewriting).
SYMMATH_API Expression map_terms(const Expression& expression, ExprFunction function);

// Map[f, expr, levelspec]: aplica somente nos niveis enderecados (padrao {1}).
SYMMATH_API Expression map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels);

// Encadeia passos: compose(e, {f1, f2, f3}) == f3(f2(f1(e))).
SYMMATH_API Expression compose(const Expression& expression,
                   const std::initializer_list<ExprFunction>& steps);

// Composicao de funcoes como valor: compose_functions(outer, inner)(e).
SYMMATH_API ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);

// Nest: aplica n vezes, devolvendo apenas o resultado final.
SYMMATH_API Expression nest(const Expression& expression, long long times, ExprFunction function);

// NestList: todas as etapas intermediarias, em ordem.
SYMMATH_API std::vector<Expression> nest_list(const Expression& expression, long long times,
                                 ExprFunction function);

// NestWhile: itera enquanto o predicado de continuacao se mantem.
SYMMATH_API Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
                      ExprFunction function);

// FoldLeft: acumula os elementos de uma lista com a operacao binaria.
SYMMATH_API Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation);

// Itera `function` enquanto o resultado mudar (contrato de parada no topo deste header).
SYMMATH_API Expression fixed_point(const Expression& expression, ExprFunction function);

// Filtra os nos que satisfazem o predicado (pre-order), devolvendo uma copia.
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
                                               ExpressionPredicate predicate);

// MapThread[f, {l1, l2, ...}]: aplica f as posicoes correspondentes das listas
// (listas desiguais sao tratada por aligned_lengths em composition.cpp).
SYMMATH_API Expression map_thread(ExprMultiFunction function,
                      const std::initializer_list<Expression>& operand_lists);

// [BUG-11 (=F13)/DEC-24(5)] Canal de falha NOMEADO para as rotas ITERATIVAS — adicao pura:
// as assinaturas acima permanecem INTACTAS com o comportamento de hoje (o nucleo compartilhado
// garante paridade por construcao; padrao DEC-15/DES12-F). Criterio de sucesso destas rotas e
// `converged`: failed() = !converged || failure != None, logo ausencia JAMAIS se disfarca de
// sucesso (diferente do FrontierReport, onde classe-L legitima fica em None — aqui o ponto fixo
// / predicado precisam ser ATINGIDOS). Sob SYMMATH_NO_EXCEPTIONS o canal nao lana nada: o
// resultado estruturado carrega FailureKind + literal ASCII diagnostico (ausencia nomeada).
struct CompositionOutcome {
  Expression expression;              // ultima forma observavel (contrato igual a API pura)
  bool converged = false;             // true <=> ponto fixo atingido / predicado falso antes do teto
  long long steps_used = 0;           // aplicacoes de `function` consumidas
  FailureKind failure = FailureKind::None;  // categorizacao (None != sucesso: ver `converged`)
  const char* reason = nullptr;       // sitio da parada; nullptr quando convergiu
  SYMMATH_API bool failed() const { return !converged || is_failure(failure); }
};

SYMMATH_API CompositionOutcome fixed_point_with_status(const Expression& expression,
                                                        ExprFunction function);

SYMMATH_API CompositionOutcome nest_while_with_status(const Expression& expression,
                                                       ExpressionPredicate keep_going,
                                                       ExprFunction function);

// MapThread com canal NOMEADO: false => operandos nem todas listas (reason
// "map_thread_operand_not_a_list") ou tamanhos desalinhados ("map_thread_lists_length_mismatch"),
// results limpo; true => zip exato das posicoes (results), report.failure None (lista vazia
// alinhada e sucesso legitimo, paridade com a API antiga).
SYMMATH_API bool try_map_thread(ExprMultiFunction function,
                                const std::initializer_list<Expression>& operand_lists,
                                std::vector<Expression>& results, FrontierReport& report);

// Select com canal NOMEADO: entrada nula e recusa InvalidArgument ("select_null_expression");
// correspondencias ZERO permanecem sucesso legitimo (classe-L: procurei e nada achei != erro).
SYMMATH_API bool try_select_subexpressions(const Expression& expression,
                                           ExpressionPredicate predicate,
                                           std::vector<Expression>& matches, FrontierReport& report);

}  // namespace symmath
