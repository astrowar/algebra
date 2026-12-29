// Composicao e operacoes funcionais REAIS desde a Fase 2 (finding F13) —
// traversal, iteração e fold com limite declarados; funcoes sempre Expression -> Expression.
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
// global. As rotas iterativas têm irmãs `*_report` que nomeiam a parada
// (CompositionOutcome); as faces puras mantêm seu contrato histórico de trap/ausência.
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"

#include <functional>
#include <initializer_list>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"  // FailureKind/FrontierReport — canal BUG-11
#include "symmath/engine/patterns.hpp"  // Pattern/MatchResult — casamento REAL da face DEC-FUT-03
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

/**
 * @details Embrulha um termo simbólico como função executável em C++.
 * @param function_term Termo simbólico, tipicamente um Lambda, a aplicar.
 * @return Função que aplica o termo ao argumento dado, reduzindo a beta localmente.
 * @note Acima do teto interno de rodadas beta, a função devolve Expression nulo; use apply_term_report() para o motivo nomeado.
 */
SYMMATH_API ExprFunction apply_term(const Expression& function_term);


/**
 * @details Aplica uma função a cada termo da AST.
 * @param expression Expressão percorrida.
 * @param function Função aplicada a cada termo.
 * @return Árvore reconstruída, ou nullopt quando a expressão é nula ou um passo devolve ausência.
 * @note A propagação de ausência interrompe a rota inteira, sem publicar vizinhos não mapeados.
 */
SYMMATH_API std::optional<Expression> map_terms(const Expression& expression, ExprFunction function);

/**
 * @details Aplica uma função somente nos níveis endereçados por uma especificação de níveis.
 * @param expression Expressão percorrida.
 * @param function Função aplicada nos níveis endereçados.
 * @param levels Níveis a visitar.
 * @return Árvore reconstruída nos níveis endereçados, ou nullopt em ausência ou passo nulo.
 */
SYMMATH_API std::optional<Expression> map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels);

/**
 * @details Encadeia passos à esquerda, aplicando cada passo ao resultado anterior.
 * @param expression Expressão inicial.
 * @param steps Passos aplicados em ordem.
 * @return Resultado de steps aplicados em sequência; nullopt quando um passo devolve ausência.
 * @note Lista de passos vazia devolve a entrada; use compose_report() para o motivo nomeado.
 */
SYMMATH_API std::optional<Expression> compose(const Expression& expression,
                   const std::initializer_list<ExprFunction>& steps);

/**
 * @details Compõe duas funções como valor executável.
 * @param outer Função aplicada por último.
 * @param inner Função aplicada primeiro.
 * @return Função que aplica inner e depois outer ao argumento.
 */
SYMMATH_API ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);

/**
 * @details Aplica uma função um número de vezes à expressão.
 * @param expression Expressão inicial.
 * @param times Número de aplicações; zero é identidade.
 * @param function Função aplicada a cada etapa.
 * @return Resultado após times aplicações.
 * @note Contagem negativa é entrada inválida na face pura; use nest_list_report() para o motivo nomeado.
 */
SYMMATH_API Expression nest(const Expression& expression, long long times, ExprFunction function);

/**
 * @details Aplica uma função repetidamente e devolve todas as etapas em ordem.
 * @param expression Expressão inicial.
 * @param times Número de aplicações; zero devolve apenas a inicial.
 * @param function Função aplicada a cada etapa.
 * @return Vetor com a expressão inicial seguida de cada resultado, em ordem.
 * @note Ausência devolvida por um passo interrompe a rota na face pura.
 */
SYMMATH_API std::vector<Expression> nest_list(const Expression& expression, long long times,
                                 ExprFunction function);

/**
 * @details Aplica uma função enquanto um predicado se mantém verdadeiro sobre o estado corrente.
 * @param expression Expressão inicial.
 * @param keep_going Predicado que decide continuar.
 * @param function Função aplicada a cada etapa.
 * @return Última forma observada antes do predicado falhar ou do teto ser atingido.
 * @note Sem teto próprio além do orçamento padrão; use nest_while_report() para a parada nomeada.
 */
SYMMATH_API Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
                      ExprFunction function);

/**
 * @details Acumula elementos com uma operação binária na ordem da lista.
 * @param initial Acumulador inicial.
 * @param elements Elementos acumulados em ordem.
 * @param operation Operação binária de acumulação.
 * @return Acumulador final após processar todos os elementos.
 */
SYMMATH_API Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation);

/**
 * @details Itera uma função até estabilizar em um ponto fixo ou esgotar os tetos.
 * @param expression Expressão inicial.
 * @param function Função iterada.
 * @return Última forma observada ao parar.
 * @note Use fixed_point_report() para convergência, teto e motivo nomeados.
 */
SYMMATH_API Expression fixed_point(const Expression& expression, ExprFunction function);

/**
 * @details Filtra as subexpressões que satisfazem um predicado, em pré-ordem.
 * @param expression Expressão percorrida.
 * @param predicate Predicado de seleção.
 * @return Cópias das subexpressões correspondentes, em pré-ordem; vetor vazio quando nenhuma corresponde.
 * @note Entrada nula é recusa; use try_select_subexpressions() para o motivo nomeado.
 */
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
                                               ExpressionPredicate predicate);

/**
 * @details Aplica uma função nas posições correspondentes de várias listas.
 * @param function Função aplicada a cada tupla de elementos correspondentes.
 * @param operand_lists Listas zipadas por posição.
 * @return Lista com o resultado de cada posição, ou nullopt quando operandos não são listas ou têm comprimentos desalinhados.
 */
SYMMATH_API std::optional<Expression> map_thread(ExprMultiFunction function,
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
  FailureDetail reason = FailureDetail::None;       // sitio da parada; nullptr quando convergiu
  /**
   * @details Indica se o resultado de uma rota iterativa não convergiu ou registrou falha.
   * @return true quando converged é falso ou failure não é None.
   */
  SYMMATH_API bool failed() const { return !converged || is_failure(failure); }
};

/**
 * @details Itera uma função até o ponto fixo com canal estruturado de parada.
 * @param expression Expressão inicial.
 * @param function Função iterada.
 * @return CompositionOutcome com a última forma, passos usados, convergência, FailureKind e motivo da parada.
 * @note Ciclo estrutural registra converged falso com failure None; ausência de passo é InvalidArgument.
 */
SYMMATH_API CompositionOutcome fixed_point_report(const Expression& expression,
                                                        ExprFunction function);

/**
 * @details Aplica uma função enquanto um predicado se mantém, com canal estruturado de parada.
 * @param expression Expressão inicial.
 * @param keep_going Predicado que decide continuar.
 * @param function Função aplicada a cada etapa.
 * @return CompositionOutcome com a última forma, passos usados e motivo da parada, se houver.
 * @note Predicado ainda verdadeiro no teto de iterações é ResourceLimit; teto de memória também é ResourceLimit.
 */
SYMMATH_API CompositionOutcome nest_while_report(const Expression& expression,
                                                       ExpressionPredicate keep_going,
                                                       ExprFunction function);

/**
 * @details Aplica uma função nas posições correspondentes de várias listas com canal nomeado.
 * @param function Função aplicada a cada tupla de elementos correspondentes.
 * @param operand_lists Listas zipadas por posição.
 * @param results Resultados por posição, limpos em recusa.
 * @param report Relatório de sucesso ou recusa nomeada.
 * @return true quando todas as listas têm o mesmo comprimento; false com report nomeado em caso contrário.
 * @note Lista vazia alinhada é sucesso legítimo com results vazio.
 */
SYMMATH_API bool try_map_thread(ExprMultiFunction function,
                                const std::initializer_list<Expression>& operand_lists,
                                std::vector<Expression>& results, FrontierReport& report);

/**
 * @details Filtra subexpressões por predicado com canal nomeado de recusa.
 * @param expression Expressão percorrida.
 * @param predicate Predicado de seleção.
 * @param matches Correspondências encontradas, limpas em recusa.
 * @param report Relatório de sucesso ou recusa nomeada.
 * @return false somente para entrada nula; zero correspondências é sucesso.
 * @note Entrada nula é InvalidArgument com matches limpo.
 */
SYMMATH_API bool try_select_subexpressions(const Expression& expression,
                                           ExpressionPredicate predicate,
                                           std::vector<Expression>& matches, FrontierReport& report);

/**
 * @details Aplica uma função a cada elemento de um nó List.
 * @param fn Função aplicada a cada elemento, na ordem de entrada.
 * @param seq Nó List de elementos.
 * @return Lista com os resultados na mesma ordem, ou nullopt quando a entrada não é List, a função é vazia ou um elemento devolve ausência.
 * @note Lista vazia devolve lista vazia; a aplicação é de profundidade 1, sem descer em listas aninhadas.
 */
SYMMATH_API std::optional<Expression> map_list(ExprFunction fn, const Expression& seq);

/**
 * @details Aplica uma função a cada elemento de um nó List com canal nomeado.
 * @param fn Função aplicada a cada elemento.
 * @param seq Nó List de elementos.
 * @param results Resultados por elemento, limpos em recusa.
 * @param report Relatório de sucesso ou recusa nomeada.
 * @return true quando todos os elementos são mapeados; false com motivo nomeado em caso contrário.
 * @note Função vazia, alvo não-List e elemento ausente têm motivos distintos.
 */
SYMMATH_API bool try_map_list(ExprFunction fn, const Expression& seq,
                              std::vector<Expression>& results, FrontierReport& report);

/**
 * @details Aplica um termo funcional simbólico a cada elemento de um nó List.
 * @param function_term Termo funcional, tipicamente um Lambda.
 * @param seq Nó List de elementos.
 * @return Lista com a aplicação beta de cada elemento, ou nullopt quando o termo é nulo ou o alvo não é List.
 * @note A redução beta é delegada à mesma unidade de apply_term; não há segunda implementação de substituição.
 */
SYMMATH_API std::optional<Expression> map_term(const Expression& function_term, const Expression& seq);

/**
 * @details Troca a cabeça de uma lista pelos argumentos fornecidos pelo termo funcional.
 * @param function_term Termo usado como nova cabeça.
 * @param args Nó List cujos elementos viram argumentos.
 * @return Aplicação com a nova cabeça, ou nullopt quando o termo é nulo ou args não é List.
 * @note Nada é reduzido nesta etapa; a redução beta pertence à rota de aplicação de termo.
 */
SYMMATH_API std::optional<Expression> apply_fn(const Expression& function_term, const Expression& args);

/**
 * @details Aplica um termo funcional a uma lista com canal nomeado de recusa.
 * @param function_term Termo usado como nova cabeça.
 * @param args Nó List de argumentos.
 * @param report Relatório de sucesso ou recusa nomeada.
 * @return true quando a troca de cabeça é construída; false com motivo nomeado em caso contrário.
 * @note Termo nulo e alvo não-List têm motivos distintos.
 */
SYMMATH_API bool try_apply_fn(const Expression& function_term, const Expression& args,
                              FrontierReport& report);

/**
 * @details Filtra subexpressões por padrão estrutural, em pré-ordem.
 * @param expression Expressão percorrida.
 * @param pattern Padrão usado como filtro.
 * @return Cópias das subexpressões que casam com o padrão, em pré-ordem; vetor vazio quando nenhuma corresponde.
 * @note Entrada nula é recusa; Pattern é valor sem estado nulo, logo não há motivo de padrão nulo.
 */
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
                                               const Pattern& pattern);

/**
 * @details Filtra subexpressões por padrão estrutural com canal nomeado de recusa.
 * @param expression Expressão percorrida.
 * @param pattern Padrão usado como filtro.
 * @param matches Correspondências encontradas, limpas em recusa.
 * @param report Relatório de sucesso ou recusa nomeada.
 * @return false somente para entrada nula; zero correspondências é sucesso.
 * @note Entrada nula é InvalidArgument com matches limpo.
 */
SYMMATH_API bool try_select_subexpressions(const Expression& expression,
                                           const Pattern& pattern,
                                           std::vector<Expression>& matches, FrontierReport& report);

// [BUG-11b (=F13)] Canal de falha NOMEADO para as rotas de composicao SEM iteracao deterministica
// (compose / nest_list / fold_left) — adicao pura no mesmo padrao do lote anterior: as assinaturas
// puras acima permanecem INTACTAS (inclusive seus traps historicos de contagem negativa) e cada irma
// `_report` reutiliza CompositionOutcome — sem enum paralelo, sem segunda verdade. Semantica:
// converged=true <=> todas as aplicacoes planejadas decorreram e a forma final foi observada;
// failed() = !converged || failure != None, logo ausencia JAMAIS se disfarca de sucesso. Motivos
// ASCII distintos por caso (lista vazia != functor-nulo != ausencia devolvida != teto != entrada
// nula). Sob SYMMATH_NO_EXCEPTIONS o canal nao lana nada (functor vazio e detectado antes de ser
// chamado); excecoes de functors de usuario continuam PROPAGANDO (regra da casa).
// ENTRADA NAO-APLICAVEL (aridade errada de um passo) SO é detectavel AO avaliar: este canal NAO
// pre-inspeciona — declarado em vez de avaliado em silencio (avaliar o passo É o contrato da rota).

/**
 * @details Encadeia passos à esquerda com canal nomeado de recusa.
 * @param expression Expressão inicial.
 * @param steps Passos aplicados em ordem.
 * @return CompositionOutcome com a última forma válida, passos aplicados e motivo da parada, se houver.
 * @note Lista vazia, functor nulo e passo ausente têm motivos distintos; exceções de functors de usuário propagam.
 */
SYMMATH_API CompositionOutcome compose_report(const Expression& expression,
                    const std::initializer_list<ExprFunction>& steps);

/**
 * @details Aplica uma função repetidamente com histórico e canal nomeado de parada.
 * @param expression Expressão inicial.
 * @param times Número de aplicações; zero devolve apenas a inicial.
 * @param function Função aplicada a cada etapa.
 * @param history Inicial seguida das etapas válidas executadas.
 * @return CompositionOutcome com a última forma válida e motivo da parada, se houver.
 * @note history nunca recebe ausência nem forma acima do orçamento de memória; contagem negativa e teto de iterações têm motivos distintos.
 */
SYMMATH_API CompositionOutcome nest_list_report(const Expression& expression, long long times,
                    ExprFunction function, std::vector<Expression>& history);
/**
 * @details Aplica um termo simbólico a um argumento com canal nomeado de teto beta.
 * @param function_term Termo simbólico, tipicamente um Lambda.
 * @param argument Argumento aplicado ao termo.
 * @return CompositionOutcome com a última forma observável, rodadas usadas e motivo de parada, se houver.
 * @note Abaixo do teto interno, o resultado coincide com apply_term; acima dele, converged é falso e failure é ResourceLimit.
 */
SYMMATH_API CompositionOutcome apply_term_report(const Expression& function_term,
                                                      const Expression& argument);


/**
 * @details Acumula elementos com uma operação binária e canal nomeado de recusa.
 * @param initial Acumulador inicial.
 * @param elements Elementos acumulados em ordem.
 * @param operation Operação binária de acumulação.
 * @return CompositionOutcome com o acumulador final e motivo da parada, se houver.
 * @note Lista de elementos vazia é sucesso legítimo com zero aplicações; inicial nulo, operação vazia, teto, elemento nulo e ausência da operação têm motivos distintos.
 */
SYMMATH_API CompositionOutcome fold_left_report(const Expression& initial,
                    const std::vector<Expression>& elements, ExprBinary operation);

}  // namespace symmath
