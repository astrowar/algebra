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

void trim_high(Dense& poly);

/// Subtração canônica (a − b): soma com o simétrico — mesma aritmética única da casa.

/// Horner EXATO (canon_rat_*; nenhum double em lugar nenhum).
Rational horner(const Dense& coeffs, const Rational& point);

/// Deflação por Ruffini: quociente de coeffs por (x − r); exige horner(coeffs,r)==0.
Dense ruffini_deflate(const Dense& coeffs, const Rational& root);

/// Cota de Cauchy: toda raiz satisfaz |x| ≤ 1 + max|c_i/c_n| (coeficientes ascendentes).
/// nullopt se vazio ou líder zero. Dona única — antes havia cópias em numeric/roots
/// (mapa esparso) e solver/root_isolation (denso); a correção do |·| (SHC-239) só
/// estava comentada numa delas.
std::optional<Rational> cauchy_bound(const Dense& coeffs);

struct RootScanResult {
  bool complete = false;   ///< varredura FEBOU sem cota (restante não tem mais raiz racional)
  bool aborted = false;    ///< cota/tipo estourou: sem veredicto de completude
  /// Raízes encontradas AGREGADAS (mesma raiz somada) em ordem canônica Crescente.
  std::vector<std::pair<Rational, unsigned>> roots;
  /// Factor restante no fim da deflação (constante quando split completo; nullopt se abortado).
  std::optional<Dense> residual;
};

/// Varredura COMPLETA por teorema da raíz racional. consome uma CÓPIA de `coeffs`.
RootScanResult scan_rational_roots(Dense coeffs);

/// Euclides EXATO em Rational; devolve o gcd MÔNICO.
Dense poly_gcd_monic(Dense a, Dense b);

struct DivWithRemainder { Dense quotient; Dense remainder; };

/// Divisão polinomial com resto (deg a >= deg b exigido pelo chamador; nullopt senão).
std::optional<DivWithRemainder> poly_div(const Dense& a, const Dense& b);

/// Quociente EXATO (resto deve zerar). nullopt quando não divide exatamente.
std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b);

}  // namespace densepoly
}  // namespace symmath