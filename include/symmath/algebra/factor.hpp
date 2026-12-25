// Fatoracao REAL sobre Q (content + trinômio + diferença de quadrados). Cobre a superfície
// de Factor, FactorTerms, FactorList, FactorComplete e FactorContentAndPrimitive da referência.
// Contratos gerais: puramente funcional (C1); fora do domínio polinomial as funções escalares
// devolvem a PRÓPRIA ENTRADA como identidade honesta (ausência nomeada vive nos canais *_report);
// quem precisa distinguir "irredutível" de "recusado" usa factor_report() (DES12-F).
#pragma once
#include "symmath/core/api.hpp"

#include <string>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/**
 * @details Fatora um polinômio sobre Q.
 * @param expression Expressão fatorada.
 * @return Forma fatorada; não-polinomial ou irredutível devolve a entrada intacta.
 */
SYMMATH_API Expression factor(const Expression& expression);
/**
 * @details Fatora um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses que podem ampliar o domínio.
 * @return Forma fatorada; não-polinomial ou irredutível devolve a entrada intacta.
 */
SYMMATH_API Expression factor(const Expression& expression, const Assumptions& assumptions);

/**
 * @details Extrai os fatores que não dependem da variável indicada.
 * @param expression Expressão fatorada por termos.
 * @param variable Variável cuja dependência é separada.
 * @return Forma com fatores livres da variável separados; fora do domínio polinomial devolve a entrada intacta.
 */
SYMMATH_API Expression factor_terms(const Expression& expression, const Expression& variable);

// Um fator com sua multiplicidade: (x - 2)^1, (x + 3)^2, ...
struct FactorEntry {
  Expression base;
  long long exponent = 1;
};

/**
 * @details Lista os fatores de um polinômio sobre Q com multiplicidade.
 * @param expression Expressão fatorada.
 * @return Vetor de FactorEntry; entrada zero ou não-polinomial devolve vetor vazio.
 */
SYMMATH_API std::vector<FactorEntry> factor_list(const Expression& expression);

/**
 * @details Fatora completamente um polinômio sobre Q.
 * @param expression Expressão fatorada.
 * @return Forma fatorada sobre Q; não-polinomial ou irredutível devolve a entrada intacta.
 * @note Extensões algébricas radicais, como x²−2 em (x−√2)(x+√2), são gap documentado e não alargam o domínio.
 */
SYMMATH_API Expression factor_complete(const Expression& expression);
/**
 * @details Fatora completamente um polinômio sobre Q sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses que podem ampliar o domínio.
 * @return Forma fatorada sobre Q; não-polinomial ou irredutível devolve a entrada intacta.
 */
SYMMATH_API Expression factor_complete(const Expression& expression, const Assumptions& assumptions);

// Conteudo (fator numerico/nao dependente) mais a parte primitiva restante.
// Sao duas expressoes com papeis distintos, logo nao se usa FactorEntry aqui.
struct FactorTermsResult {
  Expression content;
  Expression primitive_part;
};

/**
 * @details Separa o conteúdo racional de Gauss de um polinômio e sua parte primitiva.
 * @param expression Expressão separada.
 * @return FactorTermsResult com conteúdo positivo e parte primitiva cuja recomposição fecha exata; fora do domínio, os campos ficam nulos.
 */
SYMMATH_API FactorTermsResult factor_content_and_primitive(const Expression& expression);

/**
 * @details Relata a fatoração sobre Q nomeando interrupções da varredura de raízes.
 * @param expression Expressão fatorada.
 * @return FrontierReport com a forma fatorada em sucesso; ResourceLimit com motivo nomeado quando a varredura é interrompida e InvalidArgument "outside_polynomial_domain" fora do domínio.
 */
SYMMATH_API FrontierReport factor_report(const Expression& expression);
/**
 * @details Relata a fatoração sobre Q sob hipóteses nomeando interrupções da varredura de raízes.
 * @return FrontierReport com a forma fatorada em sucesso ou o motivo nomeado da recusa.
 */
SYMMATH_API FrontierReport factor_report(const Expression& expression,
                                         const Assumptions& assumptions);

}  // namespace symmath
