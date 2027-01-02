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
//   7) L'Hôpital (alvos finito racional e simbólico): 0/0 via num'/den' do próprio motor,
//      com teto de profundidade; 1^∞ por log-exp (base -> 1 provado).
//   8) Alvos finitos simbólicos (√2, π, e, ...): continuidade simbólica (substituição +
//      fold_exact com guarda de domínio) e divisão sintética por (var − target) em
//      numerador/denominador de coeficientes-expressão.
//   9) Alvo infinito: caudas afins de funções especiais (arctan/erf/Ei/Si sobre TailRule),
//      exponenciais, log, log-vs-potência e coeficientes simbólicos por grau (symbolic_coeff_*).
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

/**
 * @details Avaliacao EXATA em x = target (racional).
 * @return EvVal produzido pela operação.
 * @note Fn so avalia nos pontos de valor exato tabelado (sin(0)=0, cos(0)=1, exp(0)=1, log(1)=0, ...); qualquer outra forma -> Unsupported.
 */
EvVal eval_at(const Expression& expression, const Expression& variable, const Rational& target);

// Decomposicao sintatica de f em num/den (CanonPoly), SOMENTE se todas as monomias sao
// polinômios da unica variavel. nullopt => fora do dominio da analise racional.
struct RatParts {
  CanonPoly num;
  CanonPoly den;
};
/**
 * @details Decompõe uma expressão em numerador e denominador polinomiais canônicos somente quando todas as monômias são na única variável.
 * @param expression expressão a decompor.
 * @param variable variável.
 * @param budget orçamento de canonização.
 * @return Partes num/den, ou nullopt fora do domínio racional univariado.
 */
std::optional<RatParts> split_rat(const Expression& expression, const Expression& variable,
                                  CanonBudget& budget);

struct PointResult {
  LimitStatus status = LimitStatus::Unknown;
  std::optional<Expression> value;
  FailureKind failure = FailureKind::None;
  bool used_cancellation = false;   // alimenta a geracao de condicoes (ConditionPolicy)
  // [C-F04] Append-only: espelho interno de LimitResult::accum_bounds; só é
  // preenchido onde um intervalo é provado (oscilação sin/cos, cauda Gamma).
  std::optional<std::pair<Expression, Expression>> accum_bounds;
};

/**
 * @details Limite em alvo FINITO racional: direto -> cancelamento -> analise de polo por lateral.
 * @return PointResult produzido pela operação.
 */
PointResult finite_limit(const Expression& expression, const Expression& variable,
                         const Rational& target, DirectionKind direction, CanonBudget& budget,
                         int lhopital_depth = 0);

/**
 * @details Limite em alvo FINITO SIMBÓLICO (não-racional): número real exato (√2, π, e e combinações), variável/parâmetro livre, constante, raiz (RootOf) ou chamada de função customizada.
 * @return PointResult produzido pela operação.
 * @note Camadas honestas, na ordem:
 * 1) continuidade simbólica: eval_at (substituição + fold_exact), PUBLICADO somente se o
 * resultado é livre da variável e SEM risco de domínio: Pow de expoente racional negativo
 * só sobre base provavelmente não-nula; Log só sobre argumento provavelmente positivo;
 * sem nós relacionais/equações. (1/a e log(a) ficam Unknown — exigem a≠0 / a>0.)
 * 2) 0/0 por divisão sintética EXPLÍCITA por (var − target) em numerador/denominador
 * polinomiais de coeficientes-expressão (álgebra exata; até 3 divisões). Cobre
 * (x²−2)/(x−√2) → 2√2 e (x²−a²)/(x−a) → 2a, que cancel() não extrai (átomo independente).
 * 3) sem decisão ⇒ Unknown (nunca palpite): polos em alvos irracionais exigem análise sobre
 * Q(target) que não existe nesta fatia; a lateral (direction) só decide polos racionais.
 */
PointResult symbolic_finite_limit(const Expression& expression, const Expression& variable,
                                  const Expression& target, DirectionKind direction,
                                  CanonBudget& budget, int lhopital_depth = 0);

/**
 * @details Limite em ALVO INFINITO (+-infinito) para racionais univariados: grau-vs-grau.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Borda -infinito em qualquer forma dobrada: Extended NegInfinity (chamadores da
 * biblioteca) OU Mul com exatamente um fator +infinito e produto racional -1 (adapter:
 * `-oo`/`-infinity`/`-inf` parseiam como menos-unario sobre o literal). Versao UNICA —
 * antes vivia so em integrate.cpp e limit() caia para continuidade simbolica em
 * Mul(-1, +inf), publicando exp(mul(-1,+infinity)) em vez de 0. Qualquer outra forma
 * nao e -infinito (ausencia, nunca palpite).
 */
bool is_negative_infinity_bound(const Expression& bound);

/**
 * @details Avalia o limite em alvo infinito (+∞ ou −∞) para racionais univariados pela comparação grau-vs-grau.
 * @param expression expressão.
 * @param variable variável tendendo ao infinito.
 * @param kind +∞ ou −∞.
 * @param budget orçamento de canonização.
 * @return Status e valor do limite no infinito, ou Unknown sem valor.
 */
PointResult infinite_limit(const Expression& expression, const Expression& variable,
                           ExtendedKind kind, CanonBudget& budget);

/**
 * @details Detector SINTATICO de oscilacao: toda a expressao e sin(u)/cos(u) com u contendo a variavel e um fator de expoente negativo (u nao limitado no alvo).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Verdadeiro => status Bounded.
 */
bool oscillatory(const Expression& expression, const Expression& variable);

}  // namespace limit_detail
}  // namespace symmath