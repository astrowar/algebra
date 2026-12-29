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

/**
 * @details Testa se um par gaussiano é o zero de Q(i).
 * @return Verdadeiro quando parte real e imaginária são ambas zero.
 */
bool gauss_is_zero(const Gauss& value);

/**
 * @details Colapsa um par gaussiano real para um racional, quando a parte imaginária é zero.
 * @return Parte real quando a parte imaginária é zero, ou std::nullopt para um gaussiano genuíno.
 */
std::optional<Rational> gauss_real_if_collapse(const Gauss& value);

/**
 * @details Nega um par gaussiano componente a componente.
 */
Gauss gauss_neg(const Gauss& value);

/**
 * @details Soma dois pares gaussianos componente a componente.
 */
Gauss gauss_add(const Gauss& a, const Gauss& b);

/**
 * @details Subtrai dois pares gaussianos componente a componente.
 */
Gauss gauss_sub(const Gauss& a, const Gauss& b);

/**
 * @details Multiplica dois pares gaussianos em Q(i).
 */
Gauss gauss_mul(const Gauss& a, const Gauss& b);

/**
 * @details Calcula o inverso exato de um par gaussiano por racionalização.
 * @return Inverso z⁻¹ = conj(z)/|z|², ou std::nullopt para o par zero.
 */
std::optional<Gauss> gauss_inv(const Gauss& z);

/**
 * @details Divide dois pares gaussianos em Q(i).
 * @return a/b, ou std::nullopt quando o divisor é o par zero.
 */
std::optional<Gauss> gauss_div(const Gauss& a, const Gauss& b);

/**
 * @details Eleva um par gaussiano a um expoente inteiro não negativo por expoente binário.
 * @return Potência do par.
 */
std::optional<Gauss> gauss_pow(const Gauss& base, unsigned long long exponent);

// (gauss_pow_negative removido: sem chamador — gaussian_pow só expõe expoente unsigned.)
}  // namespace symmath::detail
