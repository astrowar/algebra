// expand_factor_detail.hpp — helpers privados do módulo algebra-expand-factor.
//
// Tudo que expand/factor precisam além da superfície pública vive AQUI, sempre construído sobre
// internal/poly_canon (forma canônica única: mapa monômio->coeficiente Rational). Este arquivo
// NÃO reimplementa esse mapa: normaliza via canon_polynomial e reconstrói expressões concretas a
// partir do CanonPoly + registro de átomos. A aritmética racional local é escalar (conteúdo de
// Gauss, raiz quadrada exata de Inteiros), não estrutural.
#pragma once

#include "symmath/core/failure_detail.hpp"
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"

#include "internal/poly_canon.hpp"

namespace symmath {
namespace ef {

// Teto local de unidades de orçamento por operação (contém explosão combinatória; estouro aborta
// a expansão parcial de forma honesta, nunca vira reject — limitação não é entrada inválida).
inline constexpr std::size_t kDefaultBudget = 65536;

// Polinômio canônico + registro dos átomos concretos que ele referencia (chave -> Expression).
struct NormalizedPolynomial {
  CanonPoly poly;
  CanonAtoms atoms;
};

/**
 * @details Canonicaliza uma expressão em polinômio canônico com registro de átomos.
 * @param expr Expressão canonicalizada.
 * @param assumptions Hipóteses da canonicalização.
 * @return NormalizedPolynomial quando canonicalizável dentro do orçamento; nullopt caso contrário.
 */
std::optional<NormalizedPolynomial> normalize(const Expression& expr, const Assumptions& assumptions);

/**
 * @details Reconstrói a expressão concreta de um polinômio canônico.
 * @param poly Polinômio reconstruído.
 * @param atoms Registro de átomos.
 * @return Expressão reconstruída; Expression nula quando uma chave de átomo não está no registro.
 */
std::optional<Expression> rebuild(const CanonPoly& poly, const CanonAtoms& atoms);

/**
 * @details Calcula o conteúdo de Gauss de um polinômio canônico.
 * @param poly Polinômio consultado.
 * @return Conteúdo racional positivo para polinômio não nulo.
 */
Rational content_of(const CanonPoly& poly);            // conteúdo de Gauss > 0 (poly != 0)
/**
 * @details Escala todos os coeficientes de um polinômio canônico por um fator racional.
 * @param poly Polinômio escalado.
 * @param factor Fator racional aplicado a cada coeficiente.
 * @return Polinômio com os coeficientes multiplicados pelo fator.
 */
CanonPoly scale_poly(const CanonPoly& poly, const Rational& factor);
/**
 * @details Calcula o inverso multiplicativo de um racional.
 * @param r Racional invertido.
 * @return 1/r.
 * @note Pré-condição: r != 0, garantido pelo chamador.
 */
Rational reciprocal(const Rational& r);                // 1/r; r != 0 garantido pelo chamador
/**
 * @details Escala um coeficiente racional por um fator racional.
 * @param coeff Coeficiente escalado.
 * @param factor Fator aplicado ao coeficiente.
 * @return Produto dos dois racionais.
 */
Rational scale_coefficient(const Rational& coeff, const Rational& factor);

// Um fator com multiplicidade. `poly` usa sempre as chaves-átomo do registro original.
struct FactorPiece {
  CanonPoly poly;
  long long exponent = 1;
};

// Resultado completo: conteúdo racional (sinal já dobrado no conteúdo) + fatores primitivos.
struct FactorResult {
  Rational content = Rational(static_cast<long long>(1));
  std::vector<FactorPiece> pieces;
};

// Canal TIPADO de falha de factorize (T-20, docs/architecture/modules/algebra.md §5/§7,
// revalidação 28/dez/2026). Substitui o par `bool* truncated` + `FailureDetail* abort_reason`
// como a fonte primária da verdade: a recusa viaja como valor, não como side channel de
// string. Append-only: novos motivos só são acrescentados no fim.
enum class FactorRefusal {
  None,           // busca completa: `result` presente, `complete == true`
  NotApplicable,  // polinômio nulo: não há fatoração (nenhum resultado)
  BudgetExhausted,  // teto de orçamento/trabalho cortou a busca: nenhum resultado publicado
  DomainLimit,    // limite de domínio (grau/coeficiente fora de long long): forma remanescente
                  // publicada como irredutível em `result`, mas `complete == false`
};

/**
 * @details Mapeia um FactorRefusal para o FailureKind normativo (E-01).
 * @param refusal Recusa de fatoração mapeada.
 * @return None para busca completa; NotSupported para NotApplicable; BudgetExhausted
 * para corte de orçamento; Incomplete para parcial de domínio (resultado presente,
 * completude não estabelecida).
 */
FailureKind failure_kind_of(FactorRefusal refusal);

// Outcome tipado de factorize: o resultado (quando presente) carrega sua própria
// completude e recusa, em vez de o chamador recuperar a distinção de um nullopt
// reinterpretado. `reason` é o primeiro motivo nomeado de abort (nullptr em busca
// completa e em cortes de orçamento sem motivo nomeado — o chamador sintetiza
// "scan_interrupted_by_budget" nesse caso); `failure` é sempre
// failure_kind_of(refusal).
struct FactorOutcome {
  std::optional<FactorResult> result;  // presente exceto em NotApplicable / BudgetExhausted
  bool complete = false;               // true iff result presente e sem corte de orçamento nem abort de domínio
  FactorRefusal refusal = FactorRefusal::None;
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Fatora um polinômio canônico sobre Q com canal tipado de falha.
 * @param poly Polinômio fatorado.
 * @param budget Orçamento consumido.
 * @return FactorOutcome com result+complete em busca completa; result parcial com
 * refusal DomainLimit / failure Incomplete em limite de domínio; result ausente com
 * refusal BudgetExhausted / failure BudgetExhausted em corte de orçamento; e
 * refusal NotApplicable para polinômio nulo.
 * @note Truncamento por orçamento jamais se publica como fatoração completa;
 * limites não orçamentários devolvem a forma remanescente como irredutível, marcada
 * como parcial em vez de disfarçada de completa.
 */
FactorOutcome factorize_outcome(const CanonPoly& poly, CanonBudget& budget);

/**
 * @details Fatora um polinômio canônico sobre Q (face legada de compatibilidade).
 * @param poly Polinômio fatorado.
 * @param budget Orçamento consumido.
 * @param abort_reason Destino opcional do primeiro motivo nomeado de interrupção não orçamentária.
 * @return FactorResult com conteúdo e peças; nullopt para polinômio nulo ou busca interrompida por orçamento.
 * @note Wrapper fino sobre factorize_outcome(): preserva byte-a-byte a semântica
 * legada (result presente em limite de domínio, com *abort_reason nomeado; nullopt
 * sem tocar *abort_reason para polinômio nulo). Novos chamadores usam
 * factorize_outcome(); esta face permanece apenas para os consumidores legados
 * (rational.cpp / trigonometric.cpp).
 */
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      FailureDetail* abort_reason = nullptr);

}  // namespace ef
}  // namespace symmath