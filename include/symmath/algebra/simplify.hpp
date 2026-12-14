// Simplificacao — ESQUELETO (Simplify / FullSimplify / Refine).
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
// Nada disso existe como algoritmo ainda: simplify devolve a entrada, e
// candidate_forms expoe justamente a lista que o motor usaria, para auditoria.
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

// Transformacoes predefinidas por escopo. Vazio neste estagio; o preset Extended eh
// o superset usado por full_simplify (identidades de funcoes especiais, etc.).
SYMMATH_API std::vector<ExprFunction> default_transformations(TransformationScope scope);

struct SimplifyOptions {
  SYMMATH_API ComplexityFunction cost = node_count_cost();
  std::vector<ExprFunction> transformations;  // vazio => default_transformations(scope)
  ResourceLimits limits;   // iteracoes, crescimento da AST e orcamento temporal
  TransformationScope scope = TransformationScope::Automatic;
};

// Conjunto controlado de transformacoes, priorizando desempenho.
SYMMATH_API Expression simplify(const Expression& expression);
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression simplify(const Expression& expression, const Assumptions& assumptions,
                    const SimplifyOptions& options);

// Busca mais ampla (escopo Extended), com custo potencialmente muito maior.
SYMMATH_API Expression full_simplify(const Expression& expression);
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions);
SYMMATH_API Expression full_simplify(const Expression& expression, const Assumptions& assumptions,
                         const SimplifyOptions& options);

// Todas as formas candidatas geradas, na ordem em que seriam avaliadas pelo
// criterio. Expor isso permite auditar por que uma forma foi escolhida.
SYMMATH_API std::vector<Expression> candidate_forms(const Expression& expression,
                                       const Assumptions& assumptions,
                                       const SimplifyOptions& options);

// Melhor candidata segundo o criterio; devolve a entrada quando nada supera.
SYMMATH_API Expression best_candidate(const Expression& expression, const Assumptions& assumptions,
                          const SimplifyOptions& options);

// Avaliacao condicional sob hipoteses (analoge de Refine).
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
