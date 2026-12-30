// Simplificacao REAL (Simplify / FullSimplify / Refine) guiada por ComplexityFunction injetável.
//
// espelha a superficie das referencias de Simplify e FullSimplify:
//   criterio       ComplexityFunction (valor, nao regra escondida no algoritmo)
//   transformacoes lista de ExprFunction + escopo do preset padrao
//   orcamento      ResourceLimits e TimeConstraint (milissegundos)
//   hipoteses      Assumptions compartilhadas, passadas separadamente
//
// A diferenca entre simplify e full_simplify nesta API e apenas o escopo das
// transformacoes (Automatic vs Extended): mesmo criterio, mesmos limites. Ambos sem
// garantia de forma minima — igual ao comportamento documentado no Wolfram.
//
// [C-F21 — DECISAO ADOTADA 2026-12-27] `simplify != together` e CONTRATO, nao bug:
// a juncao de fracoes (`together_transform`, src/algebra/simplify.cpp:606-620) fica
// SOMENTE no preset Extended (full_simplify); o preset Automatic de `simplify` nao
// a contem. Mesmo em Extended, a forma juntada `(x+y)/(x*y)` perde por custo
// (apply_choice, src/algebra/simplify.cpp:686-699) contra a forma `Pow(-1)`
// `x^(-1) + y^(-1)` de `simplify(1/x+1/y)`. Promover `together_transform` a
// Automatic exigiria mudar o modelo de custo e re-pin de goldens — nao e feito.
// A forma unica (x+y)/(x*y) vem da face explicita `together()` (rational.hpp).
//
// Motor real desde a Fase 3: simplify escolhe a menor-candidata com desempate
// determinístico via structural_order; candidate_forms expõe exatamente a lista auditável
// que o motor considerou. Sem garantia de forma mínima (igual ao Wolfram documentado).
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <optional>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/complexity.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/frontier_report.hpp"
#include "symmath/engine/composition.hpp"  // ExprFunction
#include "symmath/engine/limits.hpp"       // ResourceLimits

namespace symmath {

enum class TransformationScope { Automatic, Extended };

  // diagnostico

// [ROM-PAS-2] Callback sem std::function na superficie publica: uma funcao livre + contexto
// opaco. O poder expressivo e o MESMO de um lambda com captura (o capturador passa o proprio
// endereco como contexto), sem a maquina de alocomcao/tabelas-virtuais de std::function no
// binario de cada consumidor. Nulo em `call` = ausencia nomeada (transformacao nao aplicada).
struct RewriteFunctor {
  Expression (*call)(const Expression& expression, void* context) = nullptr;
  void* context = nullptr;
};

/**
 * @details Aplica um functor de reescrita a uma expressão.
 * @param functor Functor aplicado.
 * @param expression Expressão reescrita.
 * @return Resultado do functor; Expression nulo quando o functor está ausente.
 */
SYMMATH_API Expression apply_rewrite(const RewriteFunctor& functor, const Expression& expression);
/**
 * @details Versão `optional` de apply_rewrite: nullopt quando o functor está ausente
 * ou devolve Expression() nula (a face `Expression` devolve nulo no mesmo caso).
 * @param functor Functor aplicado.
 * @param expression Expressão reescrita.
 * @return Resultado do functor, ou nullopt para ausência.
 */
SYMMATH_API std::optional<Expression> try_apply_rewrite(const RewriteFunctor& functor,
                                                         const Expression& expression);

/**
 * @details Lista as transformações predefinidas por escopo na representação leve.
 * @param scope Escopo das transformações.
 * @return RewriteFunctors na ordem do preset histórico, observável no desempate do seletor.
 */
SYMMATH_API std::vector<RewriteFunctor> default_rewrite_functors(TransformationScope scope);

/**
 * @details Lista as transformações predefinidas por escopo na representação legada.
 * @param scope Escopo das transformações.
 * @return ExprFunctions na ordem do preset histórico.
 */
SYMMATH_API std::vector<ExprFunction> default_transformations(TransformationScope scope);

struct SimplifyOptions {
  SYMMATH_API ComplexityFunction cost = node_count_cost();
  // [ROM-PAS-2] Breaking change medido: vector<ExprFunction> foi substituido por
  // vector<RewriteFunctor>. Migracao: um lambda com captura vira uma funcao livre + endereco
  // do capturador em `context`; um lambda sem captura vira apenas `call`.
  std::vector<RewriteFunctor> transformations;  // vazio => default_rewrite_functors(scope)
  ResourceLimits limits;   // iteracoes, crescimento da AST e orcamento temporal
  TransformationScope scope = TransformationScope::Automatic;
};

/**
 * @details Simplifica uma expressão com conjunto controlado de transformações.
 * @param expression Expressão simplificada.
 * @return Forma simplificada; no esgotamento de ResourceLimits pode devolver ausência muda.
 * @note Para o motivo nomeado da recusa, use simplify_report().
 */
SYMMATH_API Expression simplify(const Expression& expression);
// [C-F21] Contrato: `simplify` NAO junta fracoes — `simplify(1/x+1/y)` permanece
// na forma `Pow(-1)` `x^(-1) + y^(-1)` (custo menor que a forma juntada). A juncao
// fica com `together()` explicita e, como candidata apenas no preset Extended,
// com `full_simplify` (ver nota de cabecalho).
/**
 * @details Simplifica uma expressão sob hipóteses.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses que habilitam cancelamentos e regras condicionais.
 * @return Forma simplificada sob as hipóteses.
 */
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Simplifica uma expressão com critério, transformações e limites explícitos.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return Forma simplificada segundo as opções.
 */
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options);

/**
 * @details Simplifica uma expressão em escopo estendido.
 * @param expression Expressão simplificada.
 * @return Forma simplificada com busca mais ampla; ausência e recusas seguem a disciplina de simplify() e full_simplify_report().
 * @note [C-F21] O preset Extended inclui `together_transform` como CANDIDATA, mas a
 * escolha continua por custo: para `1/x+1/y` a forma juntada nao vence a forma
 * `Pow(-1)` — a juncao garantida e a face explicita `together()`.
 */
SYMMATH_API Expression full_simplify(const Expression& expression);
/**
 * @details Simplifica uma expressão em escopo estendido sob hipóteses.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @return Forma simplificada em escopo estendido.
 */
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions);
/**
 * @details Simplifica uma expressão em escopo estendido com opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return Forma simplificada em escopo estendido.
 */
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options);

/**
 * @details Lista todas as formas candidatas geradas para uma expressão.
 * @param expression Expressão candidata.
 * @param assumptions Hipóteses das candidatas.
 * @param options Opções com critério e transformações.
 * @return Formas candidatas na ordem de avaliação, com desempate por structural_order; vetor vazio quando nenhuma é gerada.
 */
SYMMATH_API std::vector<Expression> candidate_forms(const Expression& expression,
                                       const Assumptions& assumptions,
                                       const SimplifyOptions& options);

/**
 * @details Escolhe a melhor candidata segundo o critério das opções.
 * @param expression Expressão de origem.
 * @param assumptions Hipóteses das candidatas.
 * @param options Opções com o critério.
 * @return Melhor candidata; devolve a entrada quando nada a supera, identidade legítima e não falha.
 */
SYMMATH_API Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options);

/**
 * @details Aplica avaliação condicional sob hipóteses declaradas.
 * @param expression Expressão refinada.
 * @param assumptions Hipóteses das regras.
 * @return Forma refinada; sem hipóteses que cubram a forma tende à identidade.
 * @note Expressão nula entra e sai nula.
 */
SYMMATH_API Expression refine(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Simplifica uma expressão guardada consumindo suas condições como premissas.
 * @param guarded Expressão com condições de domínio.
 * @param premises Premissas adicionais.
 * @return GuardedExpression com a forma simplificada e as condições repropagadas; entrada malformada devolve ausência explícita.
 */
SYMMATH_API GuardedExpression simplify(const GuardedExpression& guarded,
                        const Assumptions& premises = Assumptions());

// [C-F02 — DECISÃO ADOTADA 2026-12-27] Face irmã guardada de simplify/full_simplify/
// refine (D-06): a face pura `simplify(Expression)` continua intacta — sem hipótese
// declarada, o cancelamento racional permanece vedado (S05/D01). Aqui as condições
// `Nonzero` dos denominadores NÃO são exigidas declaradas: são GERADAS, viajam em
// `GuardedExpression.conditions` junto da forma, e só então habilitam o mesmo
// pipeline de candidatas (guards_covered passa a valer sob as condições geradas).
// `conditions` = hipóteses declaradas + Nonzero(d) para todo denominador d da
// entrada e todo denominador remanescente da saída ainda não coberto por
// nonzero/positive. Entrada nula devolve GuardedExpression default (ausência).
// `simplify_report`/`full_simplify_report` NÃO mudam de retorno (FrontierReport);
// esta face é o canal GuardedExpression da decisão.
/**
 * @details Simplifica com as condições `Nonzero` dos denominadores geradas em vez de exigidas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas (preservadas nas condições geradas).
 * @return GuardedExpression com a forma simplificada e as condições Nonzero geradas; entrada nula devolve GuardedExpression default.
 */
SYMMATH_API GuardedExpression simplify_with_domain(const Expression& expression,
                        const Assumptions& assumptions = Assumptions());
/**
 * @details Simplifica com condições de domínio geradas sob critério, transformações e limites explícitos.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @param options Critério, transformações e limites.
 * @return GuardedExpression com a forma simplificada sob as condições geradas.
 */
SYMMATH_API GuardedExpression simplify_with_domain(const Expression& expression,
                        const Assumptions& assumptions, const SimplifyOptions& options);
/**
 * @details Simplifica em escopo estendido com as condições `Nonzero` dos denominadores geradas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @return GuardedExpression com a forma simplificada em escopo estendido e as condições geradas.
 */
SYMMATH_API GuardedExpression full_simplify_with_domain(const Expression& expression,
                        const Assumptions& assumptions = Assumptions());
/**
 * @details Simplifica em escopo estendido com condições de domínio geradas e opções explícitas.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses declaradas.
 * @param options Critério, transformações e limites.
 * @return GuardedExpression com a forma simplificada em escopo estendido e as condições geradas.
 */
SYMMATH_API GuardedExpression full_simplify_with_domain(const Expression& expression,
                        const Assumptions& assumptions, const SimplifyOptions& options);
/**
 * @details Refina com as condições `Nonzero` dos denominadores geradas em vez de exigidas declaradas.
 * @param expression Expressão refinada.
 * @param assumptions Hipóteses declaradas (preservadas nas condições geradas).
 * @return GuardedExpression com a forma refinada e as condições Nonzero geradas; entrada nula devolve GuardedExpression default.
 */
SYMMATH_API GuardedExpression refine_with_domain(const Expression& expression,
                        const Assumptions& assumptions);

/**
 * @details Relata a simplificação com canal estruturado de recusa.
 * @param expression Expressão simplificada.
 * @param assumptions Hipóteses da simplificação.
 * @param options Critério, transformações e limites.
 * @return FrontierReport com a forma idêntica à API pura em sucesso; ResourceLimit "candidate_search_truncated" ao cortar por ResourceLimits e InvalidArgument "null_expression" para entrada nula.
 */
SYMMATH_API FrontierReport simplify_report(const Expression& expression,
                          const Assumptions& assumptions = Assumptions(),
                          const SimplifyOptions& options = SimplifyOptions());
/**
 * @details Relata a simplificação em escopo estendido com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com full_simplify() em sucesso.
 */
SYMMATH_API FrontierReport full_simplify_report(const Expression& expression,
                          const Assumptions& assumptions = Assumptions());

}  // namespace symmath
