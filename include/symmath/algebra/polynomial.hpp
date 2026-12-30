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
#include "symmath/core/failure_detail.hpp"

#include <string>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/frontier_report.hpp"

namespace symmath {

/**
 * @details Agrupa os termos de uma expressão pela variável indicada.
 * @param expression Expressão coletada.
 * @param variable Variável de agrupamento.
 * @return Forma coletada; fora do domínio polinomial devolve a entrada como identidade honesta.
 * @note A variável deve ser átomo.
 */
SYMMATH_API Expression collect(const Expression& expression, const Expression& variable);
/**
 * @details Agrupa os termos de uma expressão pelas variáveis indicadas.
 * @param expression Expressão coletada.
 * @param variables Variáveis de agrupamento.
 * @return Forma coletada; fora do domínio polinomial devolve a entrada como identidade honesta.
 */
SYMMATH_API Expression collect(const Expression& expression,
                   const std::vector<Expression>& variables);

/**
 * @details Relata a coleta de termos por uma variável com canal estruturado de recusa.
 * @param expression Expressão coletada.
 * @param variable Variável de agrupamento.
 * @return FrontierReport com a forma coletada em sucesso; sob recusa, ecoa a entrada original e nomeia variável não atômica, domínio polinomial ou falha de renderização.
 */
SYMMATH_API FrontierReport collect_report(const Expression& expression, const Expression& variable);
/**
 * @details Relata a coleta de termos pelas variáveis indicadas com canal estruturado de recusa.
 * @param variables Variáveis pelas quais os termos são agrupados.
 * @return FrontierReport cuja expressão coincide com collect() em sucesso; sob recusa, ecoa a entrada original.
 */
SYMMATH_API FrontierReport collect_report(const Expression& expression,
                   const std::vector<Expression>& variables);

/**
 * @details Obtém o coeficiente da ordem zero em uma variável.
 * @param expression Expressão consultada.
 * @param variable Variável do coeficiente.
 * @return Coeficiente quando presente na árvore; Expression nulo quando o coeficiente zero está omitido.
 */
SYMMATH_API std::optional<Expression> coefficient(const Expression& expression, const Expression& variable);
/**
 * @details Obtém o coeficiente da ordem exata n em uma variável.
 * @param expression Expressão consultada.
 * @param variable Variável do coeficiente.
 * @param n Ordem exata do monômio.
 * @return Coeficiente do monômio de ordem n; nullopt quando o monômio não existe.
 */
SYMMATH_API std::optional<Expression> coefficient(const Expression& expression, const Expression& variable, long long n);

/**
 * @details Lista os coeficientes de uma expressão em ordem crescente de expoente.
 * @param expression Expressão consultada.
 * @param variable Variável dos coeficientes.
 * @return Coeficientes em ordem crescente de expoente; vetor vazio quando não há leitura polinomial.
 */
SYMMATH_API std::vector<Expression> coefficient_list(const Expression& expression,
                                         const Expression& variable);

// Regra (expoentes, coeficiente), como CoefficientRules.
struct CoefficientRule {
  std::vector<long long> exponents;
  Expression coefficient;
};
/**
 * @details Lista as regras de expoentes e coeficientes de uma expressão.
 * @param expression Expressão consultada.
 * @return CoefficientRules com expoentes e coeficientes; vetor vazio é a ausência.
 */
SYMMATH_API std::vector<CoefficientRule> coefficient_rules(const Expression& expression);

/**
 * @details Lista os monômios distintos de uma expressão.
 * @param expression Expressão consultada.
 * @return Monômios distintos; vetor vazio é a ausência.
 */
SYMMATH_API std::vector<Expression> monomial_list(const Expression& expression);
/**
 * @details Lista os termos somados de uma expressão.
 * @param expression Expressão consultada.
 * @return Termos somados; vetor vazio é a ausência.
 */
SYMMATH_API std::vector<Expression> terms_list(const Expression& expression);

// Resultado de degree: um inteiro nao carrega bem tres significados distintos
// (nao polinomial, polinomio zero, grau n).
struct DegreeResult {
  bool is_polynomial = false;
  bool is_zero = false;
  long long degree = -1;   // valido apenas quando is_polynomial && !is_zero
};

/**
 * @details Obtém o expoente máximo de uma variável na expressão.
 * @param expression Expressão consultada.
 * @param variable Variável do expoente.
 * @return Expoente máximo quando dentro do alcance; Expression nulo fora dele.
 */
SYMMATH_API std::optional<Expression> exponent(const Expression& expression, const Expression& variable);
/**
 * @details Obtém o grau de uma expressão em uma variável como resultado triestado.
 * @param expression Expressão consultada.
 * @param variable Variável do grau.
 * @return DegreeResult distinguindo não polinomial, polinômio zero e grau n.
 */
SYMMATH_API DegreeResult degree(const Expression& expression, const Expression& variable);

/**
 * @details Calcula o quociente da divisão polinomial sobre Q[v].
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return Quociente quando divisível em Q[v]; Expression nulo fora do domínio, nunca palpite nem identidade.
 */
SYMMATH_API Expression polynomial_quotient(const Expression& numerator, const Expression& denominator,
                               const Expression& variable);
/**
 * @details Relata o quociente da divisão polinomial sobre Q[v] com a espécie da recusa.
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return FrontierReport com o quociente em sucesso; sob recusa, ecoa o dividendo e nomeia
 * entrada nula, variável não atômica, divisor zero ou domínio polinomial.
 */
SYMMATH_API FrontierReport polynomial_quotient_report(const Expression& numerator,
                                                      const Expression& denominator,
                                                      const Expression& variable);
/**
 * @details Calcula o resto da divisão polinomial sobre Q[v].
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return Resto da divisão; Expression nulo fora do domínio.
 */
SYMMATH_API Expression polynomial_remainder(const Expression& numerator, const Expression& denominator,
                                const Expression& variable);
/**
 * @details Relata o resto da divisão polinomial sobre Q[v] com a espécie da recusa.
 * @param numerator Dividendo.
 * @param denominator Divisor.
 * @param variable Variável da divisão.
 * @return FrontierReport com o resto em sucesso; sob recusa, ecoa o dividendo e nomeia
 * entrada nula, variável não atômica, divisor zero ou domínio polinomial.
 */
SYMMATH_API FrontierReport polynomial_remainder_report(const Expression& numerator,
                                                       const Expression& denominator,
                                                       const Expression& variable);
/**
 * @details Calcula o MDC polinomial de dois polinômios sobre Q[v].
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @return MDC normalizado, com gcd(a, 0) igual a a; Expression nulo fora do domínio.
 */
SYMMATH_API Expression polynomial_gcd(const Expression& a, const Expression& b);

/**
 * @details Relata o MDC polinomial nomeando cada frente de ausência da face pura.
 * @param a Primeiro polinômio, ecoado sob recusa.
 * @param b Segundo polinômio.
 * @return FrontierReport com o MDC em sucesso; sob recusa, ecoa a e nomeia domínio, átomo comum, orçamento, divisão paramétrica, unidade ou renderização.
 */
SYMMATH_API FrontierReport polynomial_gcd_report(const Expression& a, const Expression& b);

/**
 * @details Calcula a resultante de dois polinômios sobre Q[v] com coeficientes racionais exatos.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @param variable Variável da resultante.
 * @return Resultante quando ambos têm grau pelo menos 1 e coeficientes em Q; nullopt fora do domínio.
 */
SYMMATH_API std::optional<Expression> polynomial_resultant(const Expression& a, const Expression& b,
                                            const Expression& variable);
/**
 * @details Relata a resultante de dois polinômios com canal estruturado de recusa.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @param variable Variável da resultante.
 * @return FrontierReport com a resultante em sucesso; InvalidArgument "null_expression" para entrada nula e NotSupported para face pura nula.
 */
SYMMATH_API FrontierReport polynomial_resultant_report(const Expression& a, const Expression& b,
                                                       const Expression& variable);

/**
 * @details Calcula o discriminante clássico de um polinômio sobre Q[v].
 * @param poly Polinômio de grau pelo menos 2.
 * @param variable Variável do discriminante.
 * @return Discriminante pela definição com resultante de f e f'; nullopt fora do domínio, sem convenção para grau menor que 2.
 */
SYMMATH_API std::optional<Expression> polynomial_discriminant(const Expression& poly, const Expression& variable);
/**
 * @details Relata o discriminante de um polinômio com canal estruturado de recusa.
 * @return FrontierReport com o discriminante em sucesso e o motivo nomeado da recusa quando fora do domínio.
 */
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
  // [D-06] Motivo nomeado da recusa quando failure != None (literal da failure_matrix,
  // prefixo "square_free_*"); nullptr em sucesso (failure == None). APPEND-ONLY no fim do
  // agregado, antes de resolved(): não muda resolved() nem parts/content.
  FailureDetail reason = FailureDetail::None;
  /**
   * @details Indica se a decomposição square-free foi resolvida com partes não vazias.
   * @return true somente quando não há falha e parts não é vazio.
   */
  SYMMATH_API bool resolved() const { return failure == FailureKind::None && !parts.empty(); }
};

/**
 * @details Decompõe um polinômio em classes de multiplicidade sobre Q na variável indicada.
 * @param poly Polinômio univariado decomposto.
 * @param variable Variável do polinômio.
 * @return SquareFreeResult com conteúdo racional e partes ordenadas por multiplicidade crescente, ou recusa com failure nomeado e reason distinto por sítio (nullptr + failure None em sucesso).
 */
SYMMATH_API SquareFreeResult square_free_decomposition(const Expression& poly,
                                                       const Expression& variable);

}  // namespace symmath
