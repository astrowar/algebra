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
// Motor real desde a Fase 3: simplify escolhe a menor-candidata com desempate
// determinístico via structural_order; candidate_forms expõe exatamente a lista auditável
// que o motor considerou. Sem garantia de forma mínima (igual ao Wolfram documentado).
#pragma once
#include "symmath/core/api.hpp"

#include <functional>
#include <vector>

#include "symmath/algebra/rational.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/complexity.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/engine/composition.hpp"  // ExprFunction
#include "symmath/engine/limits.hpp"       // ResourceLimits

namespace symmath {

enum class TransformationScope { Automatic, Extended };

SYMMATH_API const char* transformation_scope_name(TransformationScope scope);  // diagnostico

// [ROM-PAS-2] Callback sem std::function na superficie publica: uma funcao livre + contexto
// opaco. O poder expressivo e o MESMO de um lambda com captura (o capturador passa o proprio
// endereco como contexto), sem a maquina de alocomcao/tabelas-virtuais de std::function no
// binario de cada consumidor. Nulo em `call` = ausencia nomeada (transformacao nao aplicada).
struct RewriteFunctor {
  Expression (*call)(const Expression& expression, void* context) = nullptr;
  void* context = nullptr;
};

/// Aplica um functor; functor ausente devolve ausencia (Expression nula), nunca um palpite.
SYMMATH_API Expression apply_rewrite(const RewriteFunctor& functor, const Expression& expression);

/// Transformacoes predefinidas por escopo, na representacao leve da superficie.
/// Ordem identica a do preset historico (a ordem eh observavel: decide o desempate do seletor).
SYMMATH_API std::vector<RewriteFunctor> default_rewrite_functors(TransformationScope scope);

// Face LEGADA (adapter sobre default_rewrite_functors). Mantida para compilar consumidores
// existentes; codigo novo usa RewriteFunctor, cujo custo de linkage e menor.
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

/// Conjunto controlado de transformações, priorizando desempenho.
/// Ausência: no esgotamento de ResourceLimits a API pura pode devolver ausência muda;
/// `simplify_report()` nomeia o motivo (ResourceLimit "candidate_search_truncated").
/// Ex.: `simplify(x/x, {nonzero(x)})` vale 1; sem hipótese permanece honesto.
SYMMATH_API Expression simplify(const Expression& expression);
/// Variante sob hipóteses (habilitam cancelamentos e regras condicionais guardadas).
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions);
/// Variante com critério/transformações/limites explícitos.
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options);

/// Busca mais ampla (escopo Extended: mesmo critério e limites de simplify,
/// só o conjunto de regras muda), com custo potencialmente muito maior.
/// Ausência e recusas seguem a mesma disciplina de simplify() + full_simplify_report().
SYMMATH_API Expression full_simplify(const Expression& expression);
/// Variante sob hipóteses.
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions);
/// Variante com opções explícitas.
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options);

/// Todas as formas candidatas geradas (coletada, expandida, fatorada, juntas racionais),
/// na ordem em que o motor as avaliaria; empate resolvido por structural_order (determinismo).
/// AUDITORIA: expor a lista permite justificar por que uma forma venceu.
/// Vetor vazio = nenhuma candidata gerada (ausência tipada por contêiner).
SYMMATH_API std::vector<Expression> candidate_forms(const Expression& expression,
                                       const Assumptions& assumptions,
                                       const SimplifyOptions& options);

/// Melhor candidata segundo o critério de `options.cost`; identidade legítima classe-L:
/// quando nada supera, devolve a ENTRADA (não é falha).
/// Ex.: `best_candidate(add(x,y), {}, ...)` permanece `x + y`.
SYMMATH_API Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options);

/// Avaliação condicional sob hipóteses (análogo de Refine): aplica regras do motor ligadas
/// às hypotheses declaradas (paridade/periodicidade, cancelamento guardado coberto).
/// Honestidade: SEM hipótese que cubram a forma, a saída tende à identidade — nunca chute.
/// Ausência: expressão nula entra, expressão nula sai (pura).
SYMMATH_API Expression refine(const Expression& expression, const Assumptions& assumptions);

// [DEC-05 fase 1 / COR-05] Consumidor receptivo (canal duplo): simplifica la forma del
// GuardedExpression CONSUMIENDO sus condiciones como premissas (habilitan el cancelamiento
// guardado, S05) y REPROPAGA la restriccion en la salida: conditions devueltas =
// premissas nuevas && condiciones originales && Nonzero de los denominadores que sobrevivan
// en la forma resultante. El cancelamiento nunca pierde el witness de dominio original.
// Entrada malformada (expression nula) => ausencia explicita GuardedExpression{}.
SYMMATH_API GuardedExpression simplify(const GuardedExpression& guarded,
                        const Assumptions& premises = Assumptions());

// [DES12-F] Canal adjunto de recusa ESTRUTURADA (FrontierReport em core/failure.hpp) para a
// família simplify/full_simplify: em sucesso, failure==None e a forma é idêntica à da API pura;
// corte por ResourceLimits sai NAMED como ResourceLimit "candidate_search_truncated" (onde a API
// pura devolve ausência muda via COR-02) e entrada nula como InvalidArgument "null_expression".
// A identidade legítima classe-L ("procurei e nada mudou") permanece None — não é erro.
SYMMATH_API FrontierReport simplify_report(const Expression& expression,
                          const Assumptions& assumptions = Assumptions(),
                          const SimplifyOptions& options = SimplifyOptions());
SYMMATH_API FrontierReport full_simplify_report(const Expression& expression,
                          const Assumptions& assumptions = Assumptions());

}  // namespace symmath
