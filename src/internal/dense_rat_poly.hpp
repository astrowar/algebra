// dense_rat_poly.hpp — DONO interno dos utilitários densos de polinômio RACIONAL exato
// [SPRINT-2] compartilhados por calculus/rational_shape e solver/recurrence (sem segunda
// verdade aritmética: tudo deriva de canon_rat_*/Integer/Rational existentes).
//
// SUPERFÍCIE (namespace symmath::densepoly, coeficientes ASCENDENTES c0..cn):
//   * trim_high/horner/ruffini_deflate — avaliação e deflação exatas;
//   * scan_rational_roots — varredura COMPLETA por teorema da raíz racional (p | a₀, q | a_n
//     em long long com cota nomeada kMaxDivisorMagnitude), devolve raízes agregadas com
//     multiplicidade em ordem canônica + o factor RESIDUAL (decisão de completude);
//   * poly_gcd_monic/poly_div/poly_exact_quotient — Euclides e divisão exatas em Q.
// ARQUIVO INTERNAL: não é API pública; literais/limits vivem aqui uma única vez.
#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace densepoly {

using Dense = std::vector<Rational>;   // coeficientes ASCENDENTES c0..cn

/// Cota da varredura de divisores (parede NOMEADA, não silêncio): trial division é O(√m);
/// acima disto a ausência vira "aborted", nunca trava o embedder.
inline constexpr long long kMaxDivisorMagnitude = 1'000'000LL;

/**
 * @details Remove os coeficientes de maior grau nulos do final de um polinômio denso.
 * @param poly Polinômio com coeficientes ascendentes, ajustado in place.
 */
void trim_high(Dense& poly);

/// @details Soma densa (a + b) com coeficientes ascendentes, aparada (trim_high).
Dense poly_add(const Dense& a, const Dense& b);

/// @details Produto denso (a * b) com coeficientes ascendentes, aparado (trim_high).
Dense poly_mul(const Dense& a, const Dense& b);

/// Subtração canônica (a − b): soma com o simétrico — mesma aritmética única da casa.

/**
 * @details Avalia um polinômio denso racional em um ponto exato pelo método de Horner.
 * @param coeffs Coeficientes ascendentes c0..cn.
 * @param point Ponto de avaliação.
 * @return Valor exato do polinômio em `point` (0 para polinômio vazio).
 */
Rational horner(const Dense& coeffs, const Rational& point);

/**
 * @details Deflaciona um polinômio denso por uma raiz, devolvendo o quociente por (x − r).
 * @param coeffs Coeficientes ascendentes do polinômio.
 * @param root Raiz do polinômio.
 * @return Quociente da deflação, com coeficientes ascendentes.
 * @note Pré-condição: horner(coeffs, root) == 0.
 */
Dense ruffini_deflate(const Dense& coeffs, const Rational& root);

/**
 * @details Calcula a cota de Cauchy para as raízes de um polinômio denso.
 * @param coeffs Coeficientes ascendentes c0..cn.
 * @return 1 + max|c_i/c_n|, ou std::nullopt se o polinômio for vazio ou o líder for zero.
 */
std::optional<Rational> cauchy_bound(const Dense& coeffs);

struct RootScanResult {
  bool complete = false;   ///< varredura FEBOU sem cota (restante não tem mais raiz racional)
  bool aborted = false;    ///< cota/tipo estourou: sem veredicto de completude
  /// Raízes encontradas AGREGADAS (mesma raiz somada) em ordem canônica Crescente.
  std::vector<std::pair<Rational, unsigned>> roots;
  /// Factor restante no fim da deflação (constante quando split completo; nullopt se abortado).
  std::optional<Dense> residual;
};

/**
 * @details Varre todas as raízes racionais de um polinômio denso pelo teorema da raiz racional.
 * @param coeffs Coeficientes ascendentes; uma cópia é consumida pela varredura.
 * @return Raízes agregadas por multiplicidade em ordem crescente, o fator residual e se a varredura completou ou abortou por cota.
 */
RootScanResult scan_rational_roots(Dense coeffs);

/**
 * @details Calcula o máximo divisor comum mônico de dois polinômios densos por Euclides exato.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @return MDC mônico dos dois polinômios.
 */
Dense poly_gcd_monic(Dense a, Dense b);

struct DivWithRemainder { Dense quotient; Dense remainder; };

/**
 * @details Divide um polinômio denso por outro, com quociente e resto.
 * @param a Dividendo.
 * @param b Divisor.
 * @return Quociente e resto, ou std::nullopt quando deg(a) < deg(b) ou o divisor for zero.
 */
std::optional<DivWithRemainder> poly_div(const Dense& a, const Dense& b);

/**
 * @details Divide um polinômio denso por outro exigindo divisão exata.
 * @param a Dividendo.
 * @param b Divisor.
 * @return Quociente, ou std::nullopt quando a divisão não é exata.
 */
std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b);

}  // namespace densepoly
}  // namespace symmath
