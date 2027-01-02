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

// Domínio de fatoração: Q (factor) ou Q(i) (factor_complex, que abre
// quadráticos/biquadrados de discriminante negativo). factor_call é o
// UNICO ponto de entrada para quem despacha por domínio (ex.: adaptador).
enum class FactorDomain { Rational, Complex };

/// Despacha para factor() ou factor_complex() conforme o domínio.
SYMMATH_API Expression factor_call(const Expression& expression, FactorDomain domain,
                                   const Assumptions& assumptions = {});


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

// Estado da fatoração parcial sobre Q: COMPLETE (todos os fatores irredutíveis
// no domínio, cofator residual == 1), IRREDUCIBLE (busca completa, sem fator:
// irreducível sobre Q), PARTIAL (fatores encontrados, cofator residual != 1
// ainda não resolvido), UNKNOWN (nenhum fator, sem prova de irredutibilidade),
// UNSUPPORTED (fora do domínio polinomial) e RESOURCE_LIMIT (orçamento cortou
// a varredura: nada é publicado como fatoração).
enum class FactorStatus { Complete, Irreducible, Partial, Unknown, Unsupported, ResourceLimit };

// Um fator irredutível encontrado (base + multiplicidade).
struct FactorizationFactor {
  Expression base;
  long long exponent = 1;
};

// Fatoração parcial com cofator residual: Factor(P) = c * f1^m1 * ... * fn^mn * Q,
// onde Q é o cofator residual (1 quando a fatoração é completa). Invariante em
// sucesso: expand(factored) == expand(entrada) e `verified` é essa recomposição.
// Em recusa (Unsupported/ResourceLimit), `factored` ecoa a entrada intacta,
// `factors` fica vazio e `verified` é false — nunca se publica palpite.
struct FactorizationDetails {
  Expression factored;
  std::vector<FactorizationFactor> factors;
  Expression residual;
  FactorStatus status = FactorStatus::Unsupported;
  bool verified = false;
};

/**
 * @details Fatora sobre Q devolvendo fatores, cofator residual e estado.
 * @param expression Expressão fatorada.
 * @return Fatoração parcial; entrada intacta quando não há fatoração.
 */
SYMMATH_API FactorizationDetails factor_details(const Expression& expression);
/**
 * @details Fatora sobre Q devolvendo fatores, cofator residual e estado.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração.
 * @return Fatoração parcial; entrada intacta quando não há fatoração.
 */
SYMMATH_API FactorizationDetails factor_details(const Expression& expression,
                                                const Assumptions& assumptions);

// Fatoração sobre Q(i): primeiro fatora sobre Q e abre, em Q(i), os fatores
// restantes de grau 2 (discriminante negativo quadrado racional) e biquadrados
// pares x^4 + p*x^2 + q. Grau 3 irredutível sobre Q continua irredutível sobre
// Q(i); graus >= 5 e multivariados ficam como peças de Q. Invariante:
// expand(factor_complex(P)) == expand(P) — falha de verificação devolve factor().
SYMMATH_API Expression factor_complex(const Expression& expression);
/**
 * @details Fatora sobre Q(i) sob hipóteses.
 * @param expression Expressão fatorada.
 * @param assumptions Hipóteses da fatoração sobre Q.
 * @return Forma fatorada sobre Q(i); não-polínomio devolve factor() (identidade honesta).
 */
SYMMATH_API Expression factor_complex(const Expression& expression,
                                      const Assumptions& assumptions);

// Divisão polinomial seguida de fatoração do quociente: a face que devolve
// "fatoração + remainder" — factor() puro não faz isto (sem divisor a
// expressão é apenas devolvida intacta quando irredutível). Invariante em
// sucesso: dividend == divisor * factorization + remainder (por expand),
// com factorization == factor(quotient). Recusa (dividend/divisor fora do
// domínio univariado em `variable`, divisor zero ou líder do divisor não
// racional): ambos os campos ficam nulos — ausência, nunca palpite.
struct FactorWithRemainderResult {
  Expression factorization;
  Expression remainder;
};

/**
 * @details Divide `dividend` por `divisor` em `variable` (átomo Symbol ou Fn,
 * ex.: cos(u+1)) e fatora o quociente.
 * @param dividend Dividendo.
 * @param divisor Divisor.
 * @param variable Átomo univariado da divisão.
 * @return Fatoração do quociente e resto; campos nulos fora do domínio.
 */
SYMMATH_API FactorWithRemainderResult factor_with_remainder(const Expression& dividend,
                                                            const Expression& divisor,
                                                            const Expression& variable);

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
