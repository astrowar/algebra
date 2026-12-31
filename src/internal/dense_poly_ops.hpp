// dense_poly_ops.hpp — operações densas sobre solver_detail::DensePoly
// (grau CRESCENTE). Casa única para scalar_times/poly_minus/trim_dense/
// dense_add/dense_mul: extraídas de integ_detail.cpp (anteriormente
// reimplementadas por TU com convenções divergentes).
#pragma once

#include <algorithm>
#include <vector>

#include "internal/poly_canon.hpp"  // canon_rat_add/mul/neg
#include "internal/dense_rat_poly.hpp"  // densepoly::Dense
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace dense_poly_ops {

namespace solver_detail { using DensePoly = densepoly::Dense; }
using solver_detail::DensePoly;


// --- utilidades densas (grau CRESCENTE, mesma convenção de solver_detail) ------------------

/**
 * @details Multiplica cada coeficiente de um polinômio denso crescente por um racional exato.
 * @param poly polinômio denso.
 * @param factor fator racional.
 * @return Polinômio escalado, na mesma convenção crescente.
 */
DensePoly scalar_times(const DensePoly& poly, const Rational& factor) {
  DensePoly out;
  out.reserve(poly.size());
  for (const Rational& coeff : poly) out.push_back(canon_rat_mul(coeff, factor));
  return out;
}


/**
 * @details a − b com padding de zeros: base do passo "phi ← phi − A·ĥ" do cover-up.
 * @return DensePoly produzido pela operação.
 */
DensePoly poly_minus(const DensePoly& left, const DensePoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  DensePoly out(size, Rational{});
  for (std::size_t i = 0; i < size; ++i) {
    const Rational a = i < left.size() ? left[i] : Rational{};
    const Rational b = i < right.size() ? right[i] : Rational{};
    out[i] = canon_rat_add(a, canon_rat_neg(b));
  }
  while (!out.empty() && out.back().is_zero()) out.pop_back();
  return out;
}


/**
 * @details Remove zeros finais de um polinômio denso, preservando a convenção crescente.
 * @param poly polinômio denso.
 * @return Polinômio sem coeficientes finais zero.
 */
DensePoly trim_dense(DensePoly poly) {
  while (!poly.empty() && poly.back().is_zero()) poly.pop_back();
  return poly;
}


/**
 * @details Soma dois polinômios densos com preenchimento de zeros e remoção de zeros finais.
 * @param left primeiro polinômio.
 * @param right segundo polinômio.
 * @return Soma densa aparada.
 */
DensePoly dense_add(const DensePoly& left, const DensePoly& right) {
  const std::size_t size = std::max(left.size(), right.size());
  DensePoly out(size, Rational{});
  for (std::size_t i = 0; i < size; ++i) {
    const Rational a = i < left.size() ? left[i] : Rational{};
    const Rational b = i < right.size() ? right[i] : Rational{};
    out[i] = canon_rat_add(a, b);
  }
  return trim_dense(std::move(out));
}


/**
 * @details Produto densos (grau CRESCENTE), resto truncado a zero — mesma semântica do poly_mul paramétrico da camada ExprPoly, sobre Racionais puros (solver_detail::DensePoly).
 * @return DensePoly produzido pela operação.
 */
DensePoly dense_mul(const DensePoly& left, const DensePoly& right) {
  if (left.empty() || right.empty()) return {};
  DensePoly out(left.size() + right.size() - 1, Rational{});
  for (std::size_t i = 0; i < left.size(); ++i)
    for (std::size_t j = 0; j < right.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(left[i], right[j]));
  return trim_dense(std::move(out));
}

}  // namespace dense_poly_ops
}  // namespace symmath
