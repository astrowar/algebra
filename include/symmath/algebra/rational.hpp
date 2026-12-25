// Expressoes racionais — ESQUELETO (Together, Cancel, Apart).
#pragma once
#include "symmath/core/api.hpp"

#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/**
 * @details Coloca uma soma de frações sobre denominador comum único.
 * @param expression Expressão racional colocada sobre denominador comum.
 * @return Forma sobre denominador comum em aritmética exata; fora do domínio devolve identidade honesta.
 */
SYMMATH_API Expression together(const Expression& expression);

/**
 * @details Decompõe uma expressão racional em frações parciais.
 * @param expression Expressão decomposta.
 * @return Decomposição em frações parciais; fora da família coberta devolve identidade honesta.
 */
SYMMATH_API Expression apart(const Expression& expression);
/**
 * @details Decompõe uma expressão racional em frações parciais na variável indicada.
 * @param expression Expressão decomposta.
 * @param variable Variável da decomposição.
 * @return Decomposição em frações parciais na variável indicada; fora da família coberta devolve identidade honesta.
 */
SYMMATH_API Expression apart(const Expression& expression, const Expression& variable);

/**
 * @details Cancela fatores comuns entre numerador e denominador.
 * @param expression Expressão cancelada.
 * @return Forma cancelada; pode valer em mais pontos que a original, sem preservar o domínio.
 */
SYMMATH_API Expression cancel(const Expression& expression);

/// Restrição de domínio registrada durante a manipulação racional (ex.: Nonzero(x - 1)).
/// Carrega UMA condição por estrutura: o consumidor não pode descartar o witness
/// sem descartar a struct.
struct DomainRestriction {
  Expression condition;
};

// Expressao junto das condicoes sob as quais ela vale. Existe porque uma forma
// simplificada pode ser definida em mais pontos que a original:
//   cancel((x^2-1)/(x-1)) == x + 1, sob a condicao x != 1.
// Mantem dominio e valor juntos, para que o consumidor nao possa descartar um sem o outro.
struct GuardedExpression {
  Expression expression;
  Assumptions conditions;
};

/**
 * @details Cancela fatores comuns preservando as condições de domínio junto à expressão.
 * @param expression Expressão cancelada.
 * @return GuardedExpression com a forma cancelada e as restrições Nonzero dos denominadores; entrada nula devolve GuardedExpression default.
 */
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);

/**
 * @details Relata a colocação sobre denominador comum com canal estruturado de recusa.
 * @param expression Expressão colocada sobre denominador comum.
 * @return FrontierReport com o mesmo resultado da API pura em sucesso; InvalidArgument com motivo nomeado em recusa, ecoando a entrada.
 */
SYMMATH_API FrontierReport together_report(const Expression& expression);
/**
 * @details Relata a decomposição em frações parciais com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com apart() em sucesso.
 */
SYMMATH_API FrontierReport apart_report(const Expression& expression);
/**
 * @details Relata a decomposição em frações parciais na variável indicada com canal estruturado de recusa.
 * @param variable Variável da decomposição.
 * @return FrontierReport cuja expressão coincide com apart() na variável indicada em sucesso.
 */
SYMMATH_API FrontierReport apart_report(const Expression& expression, const Expression& variable);
/**
 * @details Relata o cancelamento de fatores comuns com canal estruturado de recusa.
 * @return FrontierReport cuja expressão coincide com cancel() em sucesso.
 */
SYMMATH_API FrontierReport cancel_report(const Expression& expression);

// [DEC-01(B)] Equivalencia como FUNCAO RACIONAL com dominio comum PUBLICADO.
// Prova lhs == rhs por multiplicacao cruzada sobre o motor canonico compartilhado
// (canon_rat_functions_equal — unica verdade da normalizacao; nada de aritmetica nova aqui).
// Porta ADITIVA: o equivalent() booleano publico mantem seu contrato estrito original
// (D01 x/x e D04 0*(1/x) seguem nao provados la); esta funcao e uma porta adicional,
// nunca uma substituicao.
//
// CONTRATO DE DOMINIO: cross-multiplicacao prova igualdade no dominio COMUM. O resultado
// devolvido carrega essa fronteira: GuardedExpression.conditions = premissas dadas + todas
// as restricoes Nonzero dos denominadores sintaticos de ambos os lados (x/x vale 1 sob
// x != 0; 0*(1/x) vale 0 sob x != 0). O consumidor nao pode descartar a condicao junto
// da prova. `.expression` carrega `lhs`: sob `conditions`, lhs e rhs sao identicos.
//
// AUSÊNCIA > PALPITE: std::nullopt significa "sem prova" — formas fora do dominio
// racionalizavel (Numeric aproximado NS-05, Lambda/Hold/List..., orçamento esgotado)
// ou funções genuinamente distintas. Atomos transcendentes (sin(x), sqrt(x^2)...) entram
// como atomos OPAcos no canon: a prova continua sound no dominio comum, incluindo a
// condicao de nao-anulação do proprio átomo; identidades que exigem aritmetica
// transcendental externa (sen^2+cos^2 == 1) NAO passam por este canal.
// Pura e deterministica (contrato C1); malformado (Expressao nula) vira ausencia explicita.
SYMMATH_API std::optional<GuardedExpression>
rational_equivalent(const Expression& lhs, const Expression& rhs,
                    const Assumptions& premises = Assumptions());

/**
 * @details Lista as restrições de domínio explícitas de uma expressão.
 * @param original Expressão inspecionada.
 * @return DomainRestrictions para denominadores sintáticos não nulos; vetor vazio quando não há restrições detectáveis.
 */
SYMMATH_API std::vector<DomainRestriction> domain_restrictions(const Expression& original);

/**
 * @details Reduz uma expressão à forma racional canônica num/den.
 * @param expression Expressão reduzida.
 * @return Forma racional canônica provadamente idêntica à entrada; Expression nula fora do domínio da redução ou sob recusa nomeada.
 * @note Domínio da onda 1: expoentes |k| ≤ 64, folhas distribuídas ≤ 64 e bases distintas ≤ 8; publica somente quando a igualdade como função racional é provada.
 */
SYMMATH_API Expression rational_reduce(const Expression& expression);
/**
 * @details Relata a redução racional canônica com canal estruturado de recusa.
 * @param expression Expressão reduzida.
 * @return FrontierReport com a forma reduzida provada em sucesso; InvalidArgument "null_expression", "outside_polynomial_domain" ou "rebuild_failed" em recusa, ecoando a entrada.
 */
SYMMATH_API FrontierReport rational_reduce_report(const Expression& expression);

}  // namespace symmath
