// gauss_detail.hpp — DONA ÚNICA da aritmética literal em Q(i) sobre pares de Rationals
// (Lote 1 / plano §5.0 — proposta com lotes 0–2 autorizados na sessão,
// docs/analise_complex_como_valor.md §4-§5).
//
// Regras que mantêm a disciplina da casa:
//   * TODA operação usa canon_rat_* (internal/poly_canon.hpp) — "nenhuma segunda verdade aritmetica
//     vive aqui", mesmo contrato do audit_rational_sweep Tabela 2; este TU É a dona dos pares, e
//     src/algebra/complex.cpp + core/numeric_core.cpp são consumidores finos dela.
//   * Invariante do par armazenado: im != 0 ⇔ gaussiano genuíno. Pares com im==0 são o zero-canônico
//     do tipo e colapsam para o mundo Rational na FÁBRICA (REP01) — nunca via caminho silencioso.
//   * Sem AST aqui: este header NÃO monta Expressions (a convenção de partes/canonical_c continua em
//     algebra/complex.cpp); facade e motor consumam só os operadores puros.
#pragma once

#include <optional>

#include "internal/poly_canon.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath::detail {

// Par canônico em Q(i): re/q, im/q' normalizados por construção (canon_rat_* normaliza na fábrica).
struct Gauss {
  Rational re;
  Rational im;
};

inline const Gauss k_gauss_zero{Rational{}, Rational{}};

inline bool gauss_is_zero(const Gauss& value) { return value.re.is_zero() && value.im.is_zero(); }

// Colapso REP01: quando o resultado tem im==0 é um RATIONAL; a chamada devolve optional para o
// consumidor escolher entre montar NumericValue::rational (facade) ou Expressão racional (AST).
inline std::optional<Rational> gauss_real_if_collapse(const Gauss& value) {
  if (value.im.is_zero()) return value.re;
  return std::nullopt;
}

inline Gauss gauss_neg(const Gauss& value) {
  return Gauss{canon_rat_neg(value.re), canon_rat_neg(value.im)};
}

inline Gauss gauss_add(const Gauss& a, const Gauss& b) {
  return Gauss{canon_rat_add(a.re, b.re), canon_rat_add(a.im, b.im)};
}

inline Gauss gauss_sub(const Gauss& a, const Gauss& b) {
  return gauss_add(a, gauss_neg(b));
}

inline Gauss gauss_mul(const Gauss& a, const Gauss& b) {
  const Rational re = canon_rat_add(canon_rat_mul(a.re, b.re), canon_rat_neg(canon_rat_mul(a.im, b.im)));
  const Rational im = canon_rat_add(canon_rat_mul(a.re, b.im), canon_rat_mul(a.im, b.re));
  return Gauss{re, im};
}

// Inverso exato por racionalização clássica z⁻¹ = conj(z)/|z|² (CA09: 1/i = -i). Zero gaussiano ⇒
// AUSÊNCIA tipada (nulo), jamais inf/NaN disfarçado (§6 da spec: ausência ≠ palpite).
inline std::optional<Gauss> gauss_inv(const Gauss& z) {
  const Rational norm_sq = canon_rat_add(canon_rat_mul(z.re, z.re), canon_rat_mul(z.im, z.im));
  if (norm_sq.is_zero()) return std::nullopt;
  const auto re = canon_rat_div(z.re, norm_sq);
  const auto im = canon_rat_div(canon_rat_neg(z.im), norm_sq);
  if (!re || !im) return std::nullopt;
  return Gauss{*re, *im};
}

// Divisão fechada: a/b = a·b⁻¹; divisor zero ⇒ ausência nomeada pelo canal optional.
inline std::optional<Gauss> gauss_div(const Gauss& a, const Gauss& b) {
  const auto inverted = gauss_inv(b);
  if (!inverted) return std::nullopt;
  return gauss_mul(a, *inverted);
}

// Potência inteira por expoente binário (mesmo algoritmo determinístico do anterior LitC em
// complex.cpp; expoente negativo exige inverso exato — nullopt em base zero).
inline std::optional<Gauss> gauss_pow(const Gauss& base, unsigned long long exponent) {
  Gauss result{Rational{1}, Rational{}};
  Gauss accumulator = base;
  while (exponent != 0) {
    if (exponent & 1ULL) result = gauss_mul(result, accumulator);
    accumulator = gauss_mul(accumulator, accumulator);
    exponent >>= 1;
  }
  return result;
}

inline std::optional<Gauss> gauss_pow_negative(const Gauss& base, unsigned long long exponent) {
  const auto powered = gauss_pow(base, exponent);
  if (!powered) return std::nullopt;
  return gauss_inv(*powered);
}

}  // namespace symmath::detail