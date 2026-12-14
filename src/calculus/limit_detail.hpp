// limit_detail.hpp — nucleo privado do calculo REAL de limites (unidade interna do modulo
// calculus-derivative-limit; NAO e API publica).
//
// Tres caminhos honestos, na ordem:
//   1) avaliacao direta exata em aritmetica racional (pontos de continuidade);
//   2) funcoes racionais univariadas sobre internal/poly_canon: 0/0 por cancelamento de raizes
//      comuns, polos com paridade de multiplicidade (laterais), grau-vs-grau em +-infinito;
//   3) oscilacao detectada SINTATICAMENTE (sin/cos de argumento nao limitado) -> Bounded.
//   4) esmagamento por fator principal [CPL-08]: sin(coef·x)/(coef·x) -> produto dos coeficientes
//      em alvo com zero estrutural do argumento (sen(u)/u -> 1; sem lookup de forma famosa —
//      regra estrutural com argumento de sonoridade documentado na implementação).
//   5) fator principal de Exp [CPL-09]: (s·e^{cu·x}+S)/(dv·x) com S constante literal e s+S==0
//      publica s·cu/dv — derivado do fator principal de Taylor de exp (e^u = 1+u+O(u²)); classes
//      estruturalmente disjuntas da regra 4 (precedência documentada no código).
//   6) ∞−∞ ordem-2 [CPL-10]: diferença de dois recíprocos escalados s1/D1+s2/D2 com zero simples
//      comum EXATO no alvo; guard M'(t)=s1·a2+s2·a1==0 em Q cancela o dominante e publica o
//      cociente dos líderes de Taylor (coeficientes via as PRÓPRIAS derivadas do motor — sem
//      lookup de formas famosas). Classes disjuntas das regras 4/5 pelo tipo do nó-raiz.
// Tudo que nao cai nesses dominios devolve Unknown sem valor — ausencia, nunca palpite.
#pragma once

#include <optional>

#include "symmath/calculus/limit.hpp"   // DirectionKind, LimitStatus
#include "symmath/core/failure.hpp"
#include "internal/poly_canon.hpp"

namespace symmath {
namespace limit_detail {

enum class EvStatus { Value, Indeterminate, Unsupported };

struct EvVal {
  EvStatus status = EvStatus::Unsupported;
  Rational value;
};

// Avaliacao EXATA em x = target (racional). Fn so avalia nos pontos de valor exato tabelado
// (sin(0)=0, cos(0)=1, exp(0)=1, log(1)=0, ...); qualquer outra forma -> Unsupported.
EvVal eval_at(const Expression& expression, const Expression& variable, const Rational& target);

// Decomposicao sintatica de f em num/den (CanonPoly), SOMENTE se todas as monomias sao
// polinômios da unica variavel. nullopt => fora do dominio da analise racional.
struct RatParts {
  CanonPoly num;
  CanonPoly den;
};
std::optional<RatParts> split_rat(const Expression& expression, const Expression& variable,
                                  CanonBudget& budget);

struct PointResult {
  LimitStatus status = LimitStatus::Unknown;
  std::optional<Expression> value;
  FailureKind failure = FailureKind::None;
  bool used_cancellation = false;   // alimenta a geracao de condicoes (ConditionPolicy)
};

// Limite em alvo FINITO racional: direto -> cancelamento -> analise de polo por lateral.
PointResult finite_limit(const Expression& expression, const Expression& variable,
                         const Rational& target, DirectionKind direction, CanonBudget& budget);

// Limite em ALVO INFINITO (+-infinito) para racionais univariados: grau-vs-grau.
PointResult infinite_limit(const Expression& expression, const Expression& variable,
                           ExtendedKind kind, CanonBudget& budget);

// Detector SINTATICO de oscilacao: toda a expressao e sin(u)/cos(u) com u contendo a variavel
// e um fator de expoente negativo (u nao limitado no alvo). Verdadeiro => status Bounded.
bool oscillatory(const Expression& expression, const Expression& variable);

}  // namespace limit_detail
}  // namespace symmath