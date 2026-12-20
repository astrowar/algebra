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
Rational rat_sub(const Rational& a, const Rational& b);

/// Horner EXATO (canon_rat_*; nenhum double em lugar nenhum).
Rational horner(const Dense& coeffs, const Rational& point);

/// Deflação por Ruffini: quociente de coeffs por (x − r); exige horner(coeffs,r)==0.
Dense ruffini_deflate(const Dense& coeffs, const Rational& root);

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
std::optional<DivWithRemainder> poly_div(Dense a, const Dense& b);

/// Quociente EXATO (resto deve zerar). nullopt quando não divide exatamente.
std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b);

/// Grau (índice do último coeficiente não-nulo); -1 para o polinômio nulo.
long long poly_degree(const Dense& poly);

/// Derivada formal em Q[x].
Dense poly_derivative(const Dense& poly);

/// Produto (convolução) em Q[x]; cauda zero aparada (mínimo 1 coeficiente).
Dense poly_mul(const Dense& lhs, const Dense& rhs);

/// Conteúdo racional canônico + parte primitiva em Z[x]: devolve (content, prim) com
/// f == content * prim exato. nullopt para o polinômio nulo.
std::optional<std::pair<Rational, Dense>> content_and_primitive(const Dense& coeffs);

/// Normalização mônica (divide pelo líder). nullopt para o polinômio nulo.
std::optional<Dense> monic_normalize(Dense poly);

/// Euclides mônico COM guarda de iterações e estratégia anti-explosão: após cada
/// divrem, o resto é substituído pela sua parte primitiva (resto definido salvo
/// constante, irrelevante para o gcd mônico) — trava o inchaço de coeficientes
/// intermediários. `guard` é o valor inicial (chamador passa kWorkBudget+1);
/// esgotado, devolve nullopt (limiar preservado literalmente da rota anterior).
std::optional<Dense> poly_gcd_monic_bounded(Dense left, Dense right, long long guard);

}  // namespace densepoly
}  // namespace symmath