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

/// Embrulha um termo simbólico (Lambda) como função executável em C++:
/// aplica o corpo aos argumentos capturados na ordem dos parâmetros (beta reduzida local;
/// a redução GERAL pertence ao Algebra Engine). Distinção "dado simbólico" vs "código
/// executável" preservada (D10).
/// Ausência honesta: acima do teto interno de rodadas beta a resposta é nula — quem precisa
/// da forma residual + motivo usa `apply_term_report()`.
/// Ex.: aplicar `lambda({x}, x + number(1))` construído pela casa devolve a forma
/// aplicada; o resultado segue sempre o contrato de ausência da rota (nula acima do teto beta).
SYMMATH_API ExprFunction apply_term(const Expression& function_term);


/// Aplica `function` a cada termo da AST (traversal real por níveis).
/// Ausência propaga: se um passo devolve nulo, o canal não inventa substituto — o resultado
/// segue o comportamento documentado da rota; para motivo nomeado use as irmãs _report.
/// Ex.: `map_terms(add({x,y}), [](e){ return e; })` preserva a árvore.
SYMMATH_API std::optional<Expression> map_terms(const Expression& expression, ExprFunction function);

/// Map[f, expr, levelspec]: aplica somente nos níveis endereçados (LevelSpec de traversal.hpp;
/// use at_depth/every_level/including_root como fábricas legíveis).
SYMMATH_API std::optional<Expression> map_at_levels(const Expression& expression, ExprFunction function, LevelSpec levels);

/// Encadeia passos à esquerda: compose(e, {f1, f2, f3}) == f3(f2(f1(e))).
/// Casos-limite (lista de passos vazia) têm motivo NOMEADO em `compose_report()`.
SYMMATH_API std::optional<Expression> compose(const Expression& expression,
                   const std::initializer_list<ExprFunction>& steps);

// Composicao de funcoes como valor: compose_functions(outer, inner)(e).
SYMMATH_API ExprFunction compose_functions(ExprFunction outer, ExprFunction inner);

/// Nest: aplica `times` vezes, devolvendo apenas o resultado final (times==0 => identidade).
/// Contagem negativa é entrada inválida na face pura (trap histórico; `nest_list_report`
/// nomeia "nest_list_negative_times").
SYMMATH_API Expression nest(const Expression& expression, long long times, ExprFunction function);

/// NestList: todas as etapas intermediárias EM ORDEM (inicial + sucessivas).
/// Ausência devolvida por um passo interrompe a rota na face pura; a irmã nomeada reporta.
SYMMATH_API std::vector<Expression> nest_list(const Expression& expression, long long times,
                                 ExprFunction function);

/// NestWhile: itera enquanto `keep_going` se mantém verdadeiro sobre o estado corrente.
/// Sem teto próprio aqui: a parada depende do predicado; para parada nomeada use
/// `nest_while_report()`.
SYMMATH_API Expression nest_while(const Expression& expression, ExpressionPredicate keep_going,
                      ExprFunction function);

/// FoldLeft: acumula os elementos com a operação binária na ordem literal.
/// Elementos vazios/nulos na face pura seguem o trap histórico; a irmã `fold_left_report`
/// nomeia cada causa (incluindo lista VAZIA = sucesso legítimo classe-L).
SYMMATH_API Expression fold_left(const Expression& initial, const std::vector<Expression>& elements,
                     ExprBinary operation);

/// Itera `function` até estabilizar (ponto fixo) ou esgotar tetos — a face estruturada
/// (`fixed_point_report`) carrega converged/failure/reason quando isso importa.
SYMMATH_API Expression fixed_point(const Expression& expression, ExprFunction function);

/// Filtra os nós que satisfazem o predicado (pre-order), devolvendo uma COPIA imutável.
/// Zero correspondências é vetor vazio (ausência tipada por contêiner, nunca erro);
/// entrada nula é recusa — canal nomeado em `try_select_subexpressions()`.
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
                                               ExpressionPredicate predicate);

// MapThread[f, {l1, l2, ...}]: aplica f as posicoes correspondentes das listas
// (listas desiguais sao tratada por aligned_lengths em composition.cpp).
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
  const char* reason = nullptr;       // sitio da parada; nullptr quando convergiu
  SYMMATH_API bool failed() const { return !converged || is_failure(failure); }
};

SYMMATH_API CompositionOutcome fixed_point_report(const Expression& expression,
                                                        ExprFunction function);

SYMMATH_API CompositionOutcome nest_while_report(const Expression& expression,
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

// [MAP/APPLY] Combinadores funcionais sobre LISTAS — traducao fiel da referencia Wolfram
// (medicao propria no oráculo 12.3: evidence/map_apply_probe.wl). Distintos de map_terms (que
// varre a AST inteira) e de map_thread (zip de listas correspondentes): estes atuam sobre
// os ELEMENTOS de um no List e sobre sua CABECA.
//
// Map[f, {a,b,c}] -> {f(a), f(b), f(c)} (M1 medido): aplica `fn` a cada elemento na ordem
// LITERAL de entrada (determinismo de ordem preservado; M9 confirma profundidade-1 apenas —
// listas aninhadas passao adiante intactas). Lista vazia = sucesso classe-L completo com
// zero componentes (M7={} medido; paridade com derive_vector/limit_vector).
// Semântica de ausencia HONESTA (DIR-8/[SHC-234]): se um passo devolve nulo, a rota inteira
// devolve ausencia — vizinhos mapas nunca sao publicados como se completos.
// Ex.: map_list(sink, list({x,y})) where sink(e)=make_fn(FnKind::Sin,{e}) -> list(sin(x),sin(y)).
SYMMATH_API std::optional<Expression> map_list(ExprFunction fn, const Expression& seq);

// Canal NOMEADO do mapa por elementos: functor vazio -> "map_list_null_functor";
// alvo que nao é List -> "map_list_operand_not_a_list" (a pure face devolve ausencia calada,
// paridade map_thread); elemento que devolve ausencia -> "map_list_element_returns_absence".
// Em recusa `results` fica limpo e o report carries failure+reason canônicos.
SYMMATH_API bool try_map_list(ExprFunction fn, const Expression& seq,
                              std::vector<Expression>& results, FrontierReport& report);

// Map com TERMO FUNCIONAL SIMBÓLICO (Lambda etc.) como funcao: beta por elemento via a MESMA
// unidade da casa (apply_term/term_apply — nenhuma segunda implementacao de substituicao).
// Termo nulo -> "map_term_null_function_term"; alvo nao-List reusando o literal canonico do
// mapa puro (DEC-35: sem alias redundante). Ex.:
//   map_term(lambda({t}, add({symbol(t), number(1)})), list({x,y})) -> list(add(x,1),add(y,1)).
SYMMATH_API std::optional<Expression> map_term(const Expression& function_term, const Expression& seq);

// Apply[f, {a,b,c}] -> f[a,b,c] (M3 medido): TROCA DE CABECA — a lista fornece os ARGUMENTOS
// da aplicacao, ao contrario de Map (que atua nos elementos). Forma estrutural IDÊNTICA à de
// apply_to_args(termo, lista) (sem segunda verdade); nada e reduzido nesta etapa — sob cabeca
// Lambda a forma residual e publicada (a reducao beta pertence ao Algebra Engine, D10);
// para beta por elemento use map_term. Escopo desta fatia: ALVOS List — Apply sobre forma
// qualquer troca a propria cabeca (M8 medido) e segue fora do escopo com porta nomeada.
SYMMATH_API std::optional<Expression> apply_fn(const Expression& function_term, const Expression& args);

// Canal NOMEADO do apply: termo nulo -> "apply_fn_null_term"; alvo que nao é List ->
// "apply_fn_target_not_a_list" (ausencia declarada, nunca palpite sobre a forma certa).
SYMMATH_API bool try_apply_fn(const Expression& function_term, const Expression& args,
                              FrontierReport& report);

// [DEC-FUT-03] Selecao por PADRAO ESTRUTURAL: mesma semantica da irma de predicado acima
// (pre-order canônico — o no corrente ANTES dos filhos, na ordem dos args; copia imutavel;
// zero correspondencias = vetor vazio), mas o filtro e um `Pattern` casado pelo motor REAL de
// match() de patterns.hpp — nenhum matcher paralelo foi escrito aqui.
// Ausencia nomeada: `Pattern` e tipo-VALOR SEM estado nulo (o default eh `_`, casa qualquer no),
// logo NAO existe motivo "pattern nulo" na norma; a unica recusa desta sobrecarga continua sendo
// a ENTRADA NULA, reusando o literal canonico ja normatizado "select_null_expression"
// (DEC-35: sem alias redundante; decisao registrada em docs/MIGRATION.md).
// Pegadinha WL pinada (docs/consulta_wolfram_decisoes.md DEC-FUT-03): sin(x)^2 tem cabeca Power —
// a raiz NAO case com padrao de funcao; a subexpressao interna sin(x) segue alcancada pelo traversal.
// Ex.: select_subexpressions(pow(sin(x),2), satisfying(eh_sen)) devolve {sin(x)}, nao {} nem a raiz.
SYMMATH_API std::vector<Expression> select_subexpressions(const Expression& expression,
                                               const Pattern& pattern);

// Variante com canal NOMEADO (norma A1/MIGRATION.md): entrada nula -> InvalidArgument
// "select_null_expression" (literal REUSOTADO, ver bloco acima) com matches limpo; zeros
// casos seguem sucesso classe-L (report.failure None, reason nullptr) — paridade integral com a
// irma de predicado (mesmo contrato, segundo filtro).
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

// compose com canal: lista de passos vazia -> InvalidArgument "compose_empty_step_list";
// passo incapaz (std::function vazio) -> "compose_null_functor"; passo devolve ausencia ->
// "compose_step_returns_absence". Em recusa, expression ecoa a ultima forma valida observada.
SYMMATH_API CompositionOutcome compose_report(const Expression& expression,
                    const std::initializer_list<ExprFunction>& steps);

// nest_list com canal: contagem negativa -> InvalidArgument "nest_list_negative_times";
// times > teto de iteracoes -> ResourceLimit "nest_list_iteration_ceiling_exceeded" (recusado
// ANTES de avaliar qualquer passo); functor incapaz -> "nest_list_null_functor"; ausencia devolvida
// -> "nest_list_functor_returns_absence". history carrega inicial + etapas validas executadas
// (nunca recebe a ausencia); times==0 permanece {e} com sucesso explicito (paridade gr-F13).
SYMMATH_API CompositionOutcome nest_list_report(const Expression& expression, long long times,
                    ExprFunction function, std::vector<Expression>& history);
// [BATCH-engine-diag / SHC-205, ADDITIVE] Outcome sibling of apply_term following the established
// *_report convention (reuses CompositionOutcome; no parallel enum, no second truth):
//   * below the internal beta-round ceiling the result is identical to the pure functor;
//   * on ceiling exceedance the pure apply_term answers with honest absence (null), while this face
//     keeps the last observable form and names the stop: converged=false, failure=ResourceLimit and a
//     reason string pointing at the round ceiling. Consumers needing the residual-plus-reason use
//     this face; refusal beats publication under owner directive DIR-8.
SYMMATH_API CompositionOutcome apply_term_report(const Expression& function_term,
                                                      const Expression& argument);


// fold_left com canal: inicial nulo -> InvalidArgument "fold_left_null_initial"; operacao incapaz
// -> "fold_left_null_operation"; elementos alem do teto -> ResourceLimit
// "fold_left_iteration_ceiling_exceeded"; elemento nulo -> "fold_left_null_element"; a operacao
// devolve ausencia -> "fold_left_operation_returns_absence". Lista de elementos VAZIA e sucesso
// legitimo classe-L (fold definido, 0 aplicacoes, expression == inicial) — decisao registrada.
SYMMATH_API CompositionOutcome fold_left_report(const Expression& initial,
                    const std::vector<Expression>& elements, ExprBinary operation);

}  // namespace symmath
