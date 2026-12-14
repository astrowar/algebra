// Polinomios — ESQUELETO. Superficie de Collect, Coefficient, CoefficientList,
// CoefficientRules, MonomialList, Exponent, Degree, PolynomialQuotient,
// PolynomialRemainder e PolynomialGCD.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

// Agrupa termos pela(s) variavel(is) indicada(s).
SYMMATH_API Expression collect(const Expression& expression, const Expression& variable);
SYMMATH_API Expression collect(const Expression& expression,
                   const std::vector<Expression>& variables);

// [DES12-F] Canal adjunto de recusa ESTRUTURADA (FrontierReport em core/failure.hpp): as três
// frentes que hoje são silenciosas (variável NÃO-atômica -> ausência mudo COR-02; fora do domínio
// polinomial -> identidade classe R; falha de renderização -> ausência mudo) saem NAMED com o
// MESMO resultado matemático da API pura. Sem recusa: failure==None e a forma é idêntica à da
// API pura. Política conservadora documentada: se QUALQUER variável do vetor caiu fora do domínio,
// o report marca InvalidArgument "outside_polynomial_domain" e `.expression` ecoa a entrada
// ORIGINAL (ausência > palpite: o consumidor não trata saída parcial como coleta completa).
SYMMATH_API FrontierReport collect_report(const Expression& expression, const Expression& variable);
SYMMATH_API FrontierReport collect_report(const Expression& expression,
                   const std::vector<Expression>& variables);

SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable);
SYMMATH_API Expression coefficient(const Expression& expression, const Expression& variable, long long n);

SYMMATH_API std::vector<Expression> coefficient_list(const Expression& expression,
                                         const Expression& variable);

// Regra (expoentes, coeficiente), como CoefficientRules.
struct CoefficientRule {
  std::vector<long long> exponents;
  Expression coefficient;
};
SYMMATH_API std::vector<CoefficientRule> coefficient_rules(const Expression& expression);

SYMMATH_API std::vector<Expression> monomial_list(const Expression& expression);
SYMMATH_API std::vector<Expression> terms_list(const Expression& expression);

// Resultado de degree: um inteiro nao carrega bem tres significados distintos
// (nao polinomial, polinomio zero, grau n).
struct DegreeResult {
  bool is_polynomial = false;
  bool is_zero = false;
  long long degree = -1;   // valido apenas quando is_polynomial && !is_zero
};

SYMMATH_API Expression exponent(const Expression& expression, const Expression& variable);
SYMMATH_API DegreeResult degree(const Expression& expression, const Expression& variable);

SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);
SYMMATH_API Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable);
SYMMATH_API Expression polynomial_gcd(const Expression& a, const Expression& b);

// [ROAD-008] Resultante de DOIS polinômios sobre Q[v] (coeficientes racionais EXatos), via
// matriz de Sylvester + Bareiss racional (internal/rat_detail — sem segunda verdade aritmética).
// Contrato honesto: ambos os lados com grau >= 1 e coeficientes em Q; fora do domínio
// (outro átomo livre, variável não atômica, grau zero) devolve AUSENÇA (null), nunca palpite.
SYMMATH_API Expression polynomial_resultant(const Expression& a, const Expression& b,
                                            const Expression& variable);

// [ROAD-009] Discriminante de um polinômio sobre Q[v]: disc(f) = (-1)^{n(n-1)/2}·Res(f,f')/lc(f),
// exatamente como a definição clássica (raiz dupla ⇒ 0). Exige grau >= 2 e coeficientes em Q;
// fora do domínio devolve ausência (null) — sem inventar convenção para grau < 2.
SYMMATH_API Expression polynomial_discriminant(const Expression& poly, const Expression& variable);

// [ROAD-010] Decomposição square-free por CLASSES DE MULTIPLICIDADE sobre Q[v]: f =
// content·∏ C_j^j, onde cada C_j reúne os fatores de multiplicidade exatamente j (refinar cada
// C_j em irredutíveis é papel de factor(); aqui a divisão é por multiplicidade, algoritmo de
// deflação por gcd(f,f')). Conteúdo RACIONAL vem no campo separado (recomposição fecha exata).
// Fora de Q[v] ou grau < 1: parts vazio + failure nomeado (ausência honesta).
struct SquareFreePart {
  long long multiplicity = 0;
  Expression factor;
};

struct SquareFreeResult {
  Expression content;                    // racional; null quando o conteúdo é 1
  std::vector<SquareFreePart> parts;     // ordenado por multiplicidade crescente
  FailureKind failure = FailureKind::NotSupported;
};

SYMMATH_API SquareFreeResult square_free_decomposition(const Expression& poly,
                                                       const Expression& variable);

}  // namespace symmath
