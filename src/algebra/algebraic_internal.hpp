// Shared internal kernel for algebraic_field / algebraic_root.
// Dense rational-polynomial helpers over symmath::Rational, plus the
// irreducibility/factorization proof engine. Not part of the public API.
#pragma once

#include <optional>
#include <utility>
#include <vector>

#include "symmath/algebra/algebraic.hpp"

namespace symmath::algebraic::detail {

// Rational arithmetic on the existing normalized Rational (constructor
// normalizes; division by zero is guarded by callers / returns nullopt).
/**
 * @details Negação exata de um racional (denominador positivo).
 */
Rational r_neg(const Rational& a);
Rational r_add(const Rational& a, const Rational& b);
Rational r_sub(const Rational& a, const Rational& b);
Rational r_mul(const Rational& a, const Rational& b);
/**
 * @details Divisão exata; `nullopt` se `b` for zero.
 */
std::optional<Rational> r_div(const Rational& a, const Rational& b);
Rational r_abs(const Rational& a);
bool r_is_square(const Rational& a);  // numerator and denominator both squares
bool i_is_square(const Integer& a);
inline Rational r_from_ll(long long v) { return Rational{v}; }
int coeff_bit_length(const Rational& a);

// QPoly helpers (ascending, trimmed; empty == 0).
void trim(QPoly& p);
bool is_zero_poly(const QPoly& p);
int degree_of_poly(const QPoly& p);  // -1 for zero
/**
 * @details Soma de polinômios sobre Q com denominador comum (um `gcd`
 *        por coeficiente de saída).
 */
QPoly p_add(const QPoly& a, const QPoly& b);
QPoly p_sub(const QPoly& a, const QPoly& b);
QPoly p_neg(const QPoly& a);
QPoly p_scale(const QPoly& a, const Rational& s);
/**
 * @details Produto por convolução com denominador comum (inteira) e
 *        redução única por coeficiente de saída.
 */
QPoly p_mul(const QPoly& a, const QPoly& b);
/**
 * @details Divisão euclidiana `a = q*b + r` por pseudo-divisão
 *        fraction-free sobre Z. `b` não nulo.
 */
std::pair<QPoly, QPoly> p_divrem(const QPoly& a, const QPoly& b);  // b != 0
/**
 * @details Forma inteira de `p_divrem`: quociente `q_num/q_den` e resto
 *        `r_num/r_den`, sem redução (só na conversão para `QPoly`).
 */
struct DivRemInt { ZPoly q_num; Integer q_den{1}; ZPoly r_num; Integer r_den{1}; };
/**
 * @details Divisão euclidiana na forma inteira (ver `DivRemInt`).
 */
DivRemInt p_divrem_int(const QPoly& a, const QPoly& b);  // integer form of p_divrem
/**
 * @details Resto de `a` por `b` (segundo componente de `p_divrem`).
 */
QPoly p_rem(const QPoly& a, const QPoly& b);
/**
 * @details Produto `a*b` módulo `m` em aritmética inteira (pseudo-
 *        redução pelo módulo inteiro).
 */
QPoly mul_mod(const QPoly& a, const QPoly& b, const QPoly& m);  // a*b mod m, integer-only
QPoly p_deriv(const QPoly& a);
Rational p_eval(const QPoly& a, const Rational& x);
/**
 * @details MDC mônico sobre Q por Euclidiano (resultado mônico).
 */
QPoly p_gcd_monic(const QPoly& a, const QPoly& b);
QPoly p_squarefree_part(const QPoly& a);  // monic a/gcd(a,a')
QPoly p_monic(const QPoly& a);            // requires non-zero
std::optional<QPoly> p_exact_quotient(const QPoly& a, const QPoly& b);
bool p_is_monic(const QPoly& a);
std::uint32_t max_coeff_bits(const QPoly& a);

// ZPoly helpers (ascending, trimmed; empty == 0).
void trim(ZPoly& p);
bool is_zero_z(const ZPoly& p);
int degree_of_z(const ZPoly& p);
ZPoly z_from_rational(const QPoly& a);  // clear denominators, primitive, lead > 0
QPoly qpoly_from_integer(const ZPoly& a);  // monic rational version
Integer z_content(const ZPoly& a);
bool z_is_primitive(const ZPoly& a);
std::optional<QPoly> z_exact_quotient_int(const ZPoly& a, const ZPoly& b);  // monic divisor

// // |exponent| as uint64_t, safe for INT64_MIN (negation would overflow).
inline std::uint64_t exponent_magnitude(std::int64_t exponent) {
  return exponent < 0 ? static_cast<std::uint64_t>(-(exponent + 1)) + 1ull
                      : static_cast<std::uint64_t>(exponent);
}

// Solve A x = b over Q by Gauss-Jordan elimination (exact Rational
// arithmetic). Free variables are set to 0. nullopt when inconsistent.
// Shared by algebraic_compositum.cpp and algebraic_expression.cpp.
inline std::optional<std::vector<Rational>> solve_linear_system_rational(
    std::vector<std::vector<Rational>> a, std::vector<Rational> b) {
  const std::size_t rows = a.size();
  if (rows == 0) return std::nullopt;
  const std::size_t cols = a[0].size();
  std::vector<std::size_t> pivots(cols, static_cast<std::size_t>(-1));
  std::size_t r = 0;
  for (std::size_t c = 0; c < cols && r < rows; ++c) {
    std::size_t piv = rows;
    for (std::size_t i = r; i < rows; ++i) {
      if (!a[i][c].is_zero()) {
        piv = i;
        break;
      }
    }
    if (piv == rows) continue;
    std::swap(a[piv], a[r]);
    std::swap(b[piv], b[r]);
    const auto inv = detail::r_div(Rational{1}, a[r][c]);
    if (!inv) return std::nullopt;
    for (std::size_t j = c; j < cols; ++j) a[r][j] = detail::r_mul(a[r][j], *inv);
    b[r] = detail::r_mul(b[r], *inv);
    for (std::size_t i = 0; i < rows; ++i) {
      if (i == r || a[i][c].is_zero()) continue;
      const Rational factor = a[i][c];
      for (std::size_t j = c; j < cols; ++j)
        a[i][j] = detail::r_sub(a[i][j], detail::r_mul(factor, a[r][j]));
      b[i] = detail::r_sub(b[i], detail::r_mul(factor, b[r]));
    }
    pivots[c] = r;
    ++r;
  }
  for (std::size_t i = 0; i < rows; ++i) {
    bool all_zero = true;
    for (std::size_t j = 0; j < cols; ++j)
      if (!a[i][j].is_zero()) all_zero = false;
    if (all_zero && !b[i].is_zero()) return std::nullopt;
  }
  std::vector<Rational> x(cols, Rational{});
  for (std::size_t c = 0; c < cols; ++c)
    if (pivots[c] != static_cast<std::size_t>(-1)) x[c] = b[pivots[c]];
  return x;
}

// Uniform early-return guard for field APIs: invalid field handle /
// domain mismatch. `message` differs per field kind ("invalid field"
// vs. "invalid function field", ...); callers wrap with their message.
template <typename T>
Result<T> field_error_result(ErrorCode code, const char* message) {
  return Result<T>::make_err(code, message);
}

// Budget bookkeeping: false when a check fails.
struct WorkGuard {
  Limits limits;
  std::uint64_t work = 0;
  bool spend(std::uint64_t units = 1) {
    work += units;
    return work <= limits.max_work;
  }
  bool coeff_bits_ok(const QPoly& p) const {
    for (const Rational& c : p)
      if (coeff_bit_length(c) > limits.max_coeff_bits) return false;
    return true;
  }
  bool coeff_bits_ok_z(const ZPoly& p) const {
    for (const Integer& c : p)
      if (static_cast<std::uint32_t>(c.bit_length()) > limits.max_coeff_bits)
        return false;
    return true;
  }
};

// Irreducibility / factorization proof engine (integer primitive polys).
// Returns factorization into monic irreducible integer factors (with
// multiplicity) for a squarefree primitive poly, or nullopt when the proof
// budget is exhausted. When `irreducible_out` is set, a single factor of
// full degree certifies irreducibility.
/**
 * @details Fatoração completa de um polinômio primitivo square-free
 *        sobre Q, com prova (fatoração mod p + levantamento de Hensel +
 *        bound de Mignotte). Devolve os fatores mônicos irredutíveis, ou
 *        `nullopt` quando o orçamento de prova se esgota.
 */
std::optional<std::vector<ZPoly>> factor_squarefree_int(const ZPoly& primitive,
                                                        const Limits& limits,
                                                        WorkGuard* guard);

// Squarefree decomposition over Q: list of (squarefree poly, multiplicity).
std::vector<std::pair<QPoly, std::uint32_t>> squarefree_decomp(const QPoly& p);

// Shared helpers defined in algebraic_root.cpp (real isolation), reused
// by the Phase C complex isolation in algebraic_complex.cpp.
std::optional<std::vector<QPoly>> build_sturm(const QPoly& squarefree);
// Distinct roots of chain[0] (squarefree) in the open interval (lo, hi),
// by sign variations; nullopt when the evaluation budget is exceeded.
std::optional<int> count_open(const std::vector<QPoly>& chain, const Rational& lo,
                              const Rational& hi, const Limits& limits);
std::optional<int> count_open(const std::vector<QPoly>& chain, const Rational& lo,
                              const Rational& hi, const Limits& limits);
std::optional<std::vector<QPoly>> factor_squarefree_q(const QPoly& sf,
                                                      const Limits& limits);

// Phase C implementation (algebraic_complex.cpp): certified complex root
// isolation by the argument principle over rational rectangles. The
// public wrappers in algebraic_root.cpp forward to these.
Result<Number> root_in_box_impl(const QPoly& p, const RationalInterval& re,
                                const RationalInterval& im, const Limits& limits);
Result<std::vector<Number>> roots_complex_impl(const QPoly& p, const Limits& limits);
// Phase C `is_real` for complex-box numbers: bisects only the Im side of
// the certified box (reusing count_roots_in_box) until the Im interval is
// a point at 0 (real) or excludes 0 (non-real). nullopt on budget failure.
std::optional<bool> is_real_box(const QPoly& minpoly, const RationalInterval& re,
                                const RationalInterval& im, const Limits& limits);

// Eisenstein certificate (plain, integer shifts when use_translation).
bool eisenstein_proves_irreducible(const ZPoly& primitive, const Limits& limits);

}  // namespace symmath::algebraic::detail
