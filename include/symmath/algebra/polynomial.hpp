// Polinômios — superfície de Collect, Coefficient, CoefficientList, CoefficientRules,
// MonomialList/TermsList, Exponent/Degree, PolynomialQuotient/Remainder/GCD e os fundamentos
// Q[x] (resultante/discriminante/square-free). ESTADO REAL: tudo implementado sobre a camada
// canônica compartilhada (`internal/poly_canon`); não é esqueleto.
// CANAIS DE AUSÊNCIA DA FAMÍLIA (norma [B1], tabula completa em core/failure_matrix.hpp):
//   * consultas (coefficient/exponent): AUSENÇA TIPADA por Expression nulo ("não achei" ≠ "achei zero");
//   * listas (coefficient_list/monomial_list/terms_list/coefficient_rules): vetor vazio;
//   * degree(): struct TRIESTADO DegreeResult (inteiros não carregam os três significados);
//   * polynomial_gcd(): ausência muda na face pura; o canal NOMEADO vive em `polynomial_gcd_report`
//     (DES12-F / norma A1 de core/failure.hpp), aditivo puro — nada acima mudou de assinatura.
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Agrupa/coleta termos pela(s) variável(is) indicada(s) (análogo de Collect).
/// Variável deve ser átomo; fora do domínio polinomial a saída é identidade honesta
/// — para NOMEAR a recusa use `collect_report()` (DES12-F).
/// Ex.: `collect(x*y + x*z, x)` agrupa em `(y + z)·x`.
SYMMATH_API Expression collect(const Expression& expression, const Expression& variable);
/// Variante multi-variável; política conservadora: se QUALQUER variável cai fora do
/// domínio, o canal report marca InvalidArgument (ver abaixo).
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

/// Coeficiente do termo de ordem 0 em `variable` (análogo de Coefficient[expr, var]).
/// Ausência tipada: coeficiente ZERO OMITIDO da árvore devolve Expression() nulo
/// ("não achei" ≠ "achei zero") — mesma semântica usada por series_coefficient().
/// Ex.: `coefficient(3*x^2 + 2, x)` carrega 0 explícito apenas quando escrito na árvore.
SYMMATH_API std::optional<Expression> coefficient(const Expression& expression, const Expression& variable);
/// Coeficiente da ordem `n` exata; mesma ausência tipada quando o monômio não existe.
SYMMATH_API std::optional<Expression> coefficient(const Expression& expression, const Expression& variable, long long n);

/// Coeficientes em ordem crescente de expoente (análogo de CoefficientList).
/// Ausência: lista vazia quando não há leitura polinomial.
/// Ex.: `coefficient_list(x^2 - 1, x)` publica os coeficientes de 1, x e x².
SYMMATH_API std::vector<Expression> coefficient_list(const Expression& expression,
                                         const Expression& variable);

// Regra (expoentes, coeficiente), como CoefficientRules.
struct CoefficientRule {
  std::vector<long long> exponents;
  Expression coefficient;
};
/// Regras (expoentes, coeficiente) como CoefficientRules; vetor vazio = ausência.
SYMMATH_API std::vector<CoefficientRule> coefficient_rules(const Expression& expression);

/// Monômios distintos da expressão (lista de valores; vazia = ausência).
SYMMATH_API std::vector<Expression> monomial_list(const Expression& expression);
/// Termos somados da expressão (par ordenado de monomial_list; vazia = ausência).
SYMMATH_API std::vector<Expression> terms_list(const Expression& expression);

// Resultado de degree: um inteiro nao carrega bem tres significados distintos
// (nao polinomial, polinomio zero, grau n).
struct DegreeResult {
  bool is_polynomial = false;
  bool is_zero = false;
  long long degree = -1;   // valido apenas quando is_polynomial && !is_zero
};

/// Expoente máximo de `variable` na expressão (análogo de Exponent).
/// Ausência tipada: fora do alcance devolve Expression() nulo.
/// Ex.: `exponent(pow(x, 3), x)` carrega 3.
SYMMATH_API std::optional<Expression> exponent(const Expression& expression, const Expression& variable);
/// Grau como resultado TRIESTADO explícito: um inteiro simples não carregaria bem
/// "não-polinomial" vs "polinômio zero" vs "grau n" — os campos decidem.
/// Ex.: grau de 5 em `degree(x^5 + 1, x)` com is_polynomial && !is_zero.
SYMMATH_API DegreeResult degree(const Expression& expression, const Expression& variable);

/// Quociente da divisão polinomial exata sobre Q[v] (coeficientes racionais arbitrários).
/// Pré-condição matemática: divisível em Q[v]; fora do domínio (variável não atômica,
/// expoente fraco...) a saída é AUSÊNCIA (Expression() nulo), nunca palpite nem identidade.
/// Ex.: `polynomial_quotient(x^2 - 1, x - 1, x)` vale x + 1.
SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);
/// Resto da divisão polinomial sobre Q[v]; mesma disciplina de ausência do quociente
/// (Expression() nulo fora do domínio).
/// Ex.: `polynomial_remainder(x^2, x - 1, x)` vale o escalar 1.
SYMMATH_API Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable);
/// MDC polinomial sobre Q[v]; gcd(a, 0) == a (normalizado); fora do domínio, AUSÊNCIA
/// (Expression() nulo — ver polynomial_gcd_report para a recusa nomeada de cada frente).
/// Ex.: `polynomial_gcd(x^2 - 1, x - 1, x)` vale x - 1.
SYMMATH_API Expression polynomial_gcd(const Expression& a, const Expression& b);

// [B4] Canal adjunto de recusa ESTRUTURADA (DES12-F / norma A1): `polynomial_gcd` devolve AUSÊNCIA
// (Expression nulo) em seis frentes hoje indistinguíveis entre si. O report nomeia cada uma COM O
// MESMO valor matemático da API pura (fonte única: `gcd_internal`, padrão CollectResult):
//   InvalidArgument "outside_polynomial_domain"  — algum lado não canonicaliza em Q[átomos];
//   InvalidArgument "gcd_no_shared_atom"         — nenhum átomo comum determinístico entre os lados;
//   ResourceLimit   "gcd_euclid_over_budget"     — Euclides/divisão canônica cortou pelo orçamento;
//   ResourceLimit   "gcd_parametric_split_failed"— separação por potências em Q(átomos)[v] estourou;
//   NotSupported    "gcd_unit_not_published"     — gcd é constante/coprimo: a casa NÃO publica unidade;
//   InvalidArgument "gcd_render_failed"          — reconstrução da forma canônica falhou.
// REGRA DE PRECEDÊNCIA do FrontierReport vale: sob recusa `.expression` ecoa `a` (entrada recebida)
// e NUNCA é resultado matemático; em sucesso (`failed() == false`) é EXATAMENTE o retorno de
// `polynomial_gcd(a, b)`. Nota honesta: nesta família TODA ausência publicada pela face pura vira
// recusa nomeada aqui — não existe "ausência silenciosa" restante no canal report.
SYMMATH_API FrontierReport polynomial_gcd_report(const Expression& a, const Expression& b);

// [ROAD-008] Resultante de DOIS polinômios sobre Q[v] (coeficientes racionais EXatos), via
// matriz de Sylvester + Bareiss racional (internal/rat_detail — sem segunda verdade aritmética).
// Contrato honesto: ambos os lados com grau >= 1 e coeficientes em Q; fora do domínio
// (outro átomo livre, variável não atômica, grau zero) devolve AUSENÇA (null), nunca palpite.
SYMMATH_API std::optional<Expression> polynomial_resultant(const Expression& a, const Expression& b,
                                            const Expression& variable);
// Canal adjunto: entrada nula = InvalidArgument ("null_expression", literal da matriz);
// face pura nula = NotSupported sem literal novo (reason nullptr). Sucesso: failure None.
SYMMATH_API FrontierReport polynomial_resultant_report(const Expression& a, const Expression& b,
                                                       const Expression& variable);

// [ROAD-009] Discriminante de um polinômio sobre Q[v]: disc(f) = (-1)^{n(n-1)/2}·Res(f,f')/lc(f),
// exatamente como a definição clássica (raiz dupla ⇒ 0). Exige grau >= 2 e coeficientes em Q;
// fora do domínio devolve ausência (null) — sem inventar convenção para grau < 2.
SYMMATH_API std::optional<Expression> polynomial_discriminant(const Expression& poly, const Expression& variable);
SYMMATH_API FrontierReport polynomial_discriminant_report(const Expression& poly,
                                                          const Expression& variable);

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
  SYMMATH_API bool resolved() const { return failure == FailureKind::None && !parts.empty(); }
};

SYMMATH_API SquareFreeResult square_free_decomposition(const Expression& poly,
                                                       const Expression& variable);

}  // namespace symmath
