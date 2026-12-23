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

bool gauss_is_zero(const Gauss& value);

// Colapso REP01: quando o resultado tem im==0 é um RATIONAL; a chamada devolve optional para o
// consumidor escolher entre montar NumericValue::rational (facade) ou Expressão racional (AST).
std::optional<Rational> gauss_real_if_collapse(const Gauss& value);

Gauss gauss_neg(const Gauss& value);

Gauss gauss_add(const Gauss& a, const Gauss& b);

Gauss gauss_sub(const Gauss& a, const Gauss& b);

Gauss gauss_mul(const Gauss& a, const Gauss& b);

// Inverso exato por racionalização clássica z⁻¹ = conj(z)/|z|² (CA09: 1/i = -i). Zero gaussiano ⇒
// AUSÊNCIA tipada (nulo), jamais inf/NaN disfarçado (§6 da spec: ausência ≠ palpite).
std::optional<Gauss> gauss_inv(const Gauss& z);

// Divisão fechada: a/b = a·b⁻¹; divisor zero ⇒ ausência nomeada pelo canal optional.
std::optional<Gauss> gauss_div(const Gauss& a, const Gauss& b);

// Potência inteira por expoente binário (mesmo algoritmo determinístico do anterior LitC em
// complex.cpp; expoente negativo exige inverso exato — nullopt em base zero).
std::optional<Gauss> gauss_pow(const Gauss& base, unsigned long long exponent);

// (gauss_pow_negative removido: sem chamador — gaussian_pow só expõe expoente unsigned.)
}  // namespace symmath::detail