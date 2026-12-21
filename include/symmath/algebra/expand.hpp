// Expansao algebrica real (Expand / ExpandAll) sobre internal/poly_canon.
// Contratos gerais da familia (ver tambem docs/API.md §2):
//   * puramente funcional (C1): argumentos intactos, mesmo input => mesma saida;
//   * ausencia: formas fora do dominio polinomial sao ATOMOS HONESTOS (permanecem
//     intactos — nao e ausencia); aEXPANSAO em si nunca devolve Expression nulo por
//     "nao sei", apenas identidade ou forma expandida real;
//   * entrada invalida segue a politica de trap (core/trap.hpp).
//
// [B4] CANAL DE RECUSA ESTRUTURADA (`*_report`, norma A1 de core/failure.hpp + tabula normativa
// core/failure_matrix.hpp): adicao pura, NENHUMA assinatura acima muda. Criterio usado nesta
// familia (registrado para nao inflar superficie sem informacao): a expansao NAO TEM sitio de
// recusa invalidante — estouro de orcamento cai em descenso estrutural e formas fora do dominio
// viram atomos honestos (classe-L legitima: "procurei e nada distribuiu" = failure None).
// Por isso `expand_report`/`expand_all_report` nomeiam o UNICO sítio real de recusa (entrada
// nula -> InvalidArgument "null_expression") e, no demais, espelham EXATAMENTE a face pura:
// em sucesso (failure == None) `.expression` é byte-idêntico ao retorno de expand()/expand_all().
#pragma once
#include "symmath/core/api.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Distribuição em nível SUPERIOR apenas: o topo é normalizado e reconstruído expandido;
/// subárvores não-canonicalizáveis permanecem átomos intactos.
/// Ex.: `expand((x + 1) * (x - 1))` == forma de `x^2 - 1` (igualdade via equivalent()).
SYMMATH_API Expression expand(const Expression& expression);
/// Variante sob hipóteses (ex.: positive(b) habilita `(b^m)^q -> b^(m*q)` dentro da expansão).
SYMMATH_API Expression expand(const Expression& expression, const Assumptions& assumptions);

/// Expande RECURSIVAMENTE todas as subestruturas (mesma política de átomos honestos nas folhas).
/// Ex.: `expand_all((x + 1)^2 * y)` distribui também dentro da potência.
SYMMATH_API Expression expand_all(const Expression& expression);
/// Variante recursiva sob hipóteses.
SYMMATH_API Expression expand_all(const Expression& expression, const Assumptions& assumptions);

// [B4] Irmãs `*_report` (DES12-F / canal único `*_report` da norma A1): entrada nula é a única
// recusa da familia e sai NOMEADA (InvalidArgument "null_expression", literal já normatizado na
// matriz de core/failure_matrix.hpp). Em todo outro caso `failed() == false` e `.expression`
// coincide com a face pura correspondente — paridade por construção (mesmo corpo, sem lógica nova).
SYMMATH_API FrontierReport expand_report(const Expression& expression);
SYMMATH_API FrontierReport expand_report(const Expression& expression, const Assumptions& assumptions);

SYMMATH_API FrontierReport expand_all_report(const Expression& expression);
SYMMATH_API FrontierReport expand_all_report(const Expression& expression,
                                            const Assumptions& assumptions);

/// Expansao de `Piecewise` sob aritmetica (análogo de PiecewiseExpand do Wolfram,
/// medido no oráculo 12.3): distribui `Add`/`Mul` sobre os casos e `Pow` com
/// expoente inteiro >= 0 literal sobre cada valor; o produto de DOIS `Piecewise`
/// combina os casos por produto cartesiano com `cond_and` nas condicoes. As
/// condicoes sao preservadas (sem simplificacao de condicoes); o caso padrao
/// (`otherwise`) distribui como qualquer caso. Sem superficie `Piecewise`, ou
/// expoente nao inteiro literal, a forma permanece fiel (identidade classe-L).
/// Ex.: `piecewise_expand(2 * piecewise({{x>0, x}, {x<=0, -x}}))` vale o
/// `Piecewise` com valores `2*x` e `-2*x` sob as mesmas condicoes.
SYMMATH_API Expression piecewise_expand(const Expression& expression);

}  // namespace symmath
