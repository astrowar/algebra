// Expressoes racionais — ESQUELETO (Together, Cancel, Apart).
#pragma once
#include "symmath/core/api.hpp"

#include <optional>
#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"

namespace symmath {

SYMMATH_API Expression together(const Expression& expression);

SYMMATH_API Expression apart(const Expression& expression);
SYMMATH_API Expression apart(const Expression& expression, const Expression& variable);

// Cancela fatores comuns; a restricao de dominio original deve ser preservada.
SYMMATH_API Expression cancel(const Expression& expression);

// Restricoes de dominio registradas durante a manipulacao racional (ex.: x != 1).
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

// Variante de cancel que devolve a forma e suas restricoes de dominio.
SYMMATH_API GuardedExpression cancel_with_domain(const Expression& expression);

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

SYMMATH_API std::vector<DomainRestriction> domain_restrictions(const Expression& original);

}  // namespace symmath
