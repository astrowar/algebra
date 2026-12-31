// Fatoracao REAL sobre Q (content + trinômio + diferença de quadrados). Cobre a superfície
// de Factor, FactorTerms, FactorList, FactorComplete e FactorContentAndPrimitive da referência.
// Contratos gerais: puramente funcional (C1); fora do domínio polinomial as funções escalares
// devolvem a PRÓPRIA ENTRADA como identidade honesta (ausência nomeada vive nos canais *_report);
// quem precisa distinguir "irredutível" de "recusado" usa factor_report() (DES12-F).
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"

#include <string>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/frontier_report.hpp"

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


// Um fator com sua multiplicidade: (x - 2)^1, (x + 3)^2, ...


// Canal de recusa de factor_list (D-06): mesmo conteúdo de factor_list() em `entries`, mais o
// motivo nomeado da recusa. `failure == FailureKind::None` (sucesso) implica `reason == nullptr`;
// sob recusa total, `entries` fica vazio e apenas failure+reason significam. Parcial de domínio
// (limite de grau/coeficiente: forma remanescente publicada como irredutível) é distinguida
// por failure == Incomplete com `entries` preservadas — a completude não estabelecida viaja
// no relatório em vez de ser mascarada como sucesso. O valor-padrão é o estado de sucesso
// (None): um default-constructed report nunca finge uma recusa NotSupported. Os construtores
// canônicos são as fábricas ok/refused/incomplete — use-as em vez de montar o report à mão.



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
 * @return FrontierReport com a forma fatorada em sucesso; BudgetExhausted com o motivo nomeado quando um teto de orçamento corta a varredura, Incomplete com o motivo nomeado em parcial de domínio (grau/coeficiente fora dos tetos) e InvalidArgument "outside_polynomial_domain" fora do domínio.
 */
SYMMATH_API FrontierReport factor_report(const Expression& expression);
/**
 * @details Relata a fatoração sobre Q sob hipóteses nomeando interrupções da varredura de raízes.
 * @return FrontierReport com a forma fatorada em sucesso ou o motivo nomeado da recusa.
 */
SYMMATH_API FrontierReport factor_report(const Expression& expression,
                                         const Assumptions& assumptions);

}  // namespace symmath
