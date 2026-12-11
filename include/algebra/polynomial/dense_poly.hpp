#pragma once
// ── Dense univariate polynomial over Q — DADOS PUROS ────────────────────────────────
// "Dados != Função" (política firmada 2026-12-11): este tipo guarda estado e mais nada.
// Toda aritmética é função livre do módulo (dense_add, dense_mul, dense_to_expr, …) —
// declarada aqui, definida em src/core/polynomial/dense_poly.cpp.
//
// Por que isso serve ao alvo ESP32 antes de servir à estética: corpo de função em header
// é cobrado POR TU (cada includer emitia sua cópia dos operadores), então mover os corpos
// para uma TU tira bytes da ROM; e um tipo sem método não tem como esconder estado, o que
// mantém a representação honesta: variável por IDENTIDADE (SymbolId) e coeficientes num
// vetor contíguo. Nenhuma string aqui — a debt de chave-de-texto desta camada fecha junto.
//
// Invariantes (mantidas pelas funções do módulo, nunca por um método):
//   * coeffs[i] é o coeficiente exato de var^i; zeros internos são eliminados (normalize);
//   * o polinômio nulo é {var qualquer, coeffs = {0}};
//   * var == kNoSymbol significa "variável ainda não fixada".
#include <algebra/expr/expr.hpp>          // Expr/UExpr: as duas funções de fronteira
#include <algebra/numeric/rational_number.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace algebra::detail::polynomial {

struct DensePoly {
    SymbolId var = kNoSymbol;         // identidade da variável (não é nome)
    std::vector<Rational> coeffs;     // coeffs[i] * var^i, ascending

    // SÓ construtores triviais — dado, não comportamento. Normalizar é função do módulo.
    DensePoly() = default;
    DensePoly(SymbolId v, std::vector<Rational> c) : var(v), coeffs(std::move(c)) {}
};

// ── Funções do módulo (definições em src/core/polynomial/dense_poly.cpp) ────────────

// Representação canônica: corta zeros de cauda; garante ao menos um coeficiente.
void dense_normalize(DensePoly& p);

[[nodiscard]] bool dense_is_zero(const DensePoly& p);
[[nodiscard]] std::int64_t dense_degree(const DensePoly& p);       // -1 quando nulo
[[nodiscard]] Rational dense_leading_coeff(const DensePoly& p);
[[nodiscard]] Rational dense_coeff(const DensePoly& p, std::size_t i);

[[nodiscard]] DensePoly dense_neg(DensePoly a);
[[nodiscard]] DensePoly dense_add(const DensePoly& a, const DensePoly& b);
[[nodiscard]] DensePoly dense_sub(const DensePoly& a, const DensePoly& b);
[[nodiscard]] DensePoly dense_mul(const DensePoly& a, const DensePoly& b);

// Árvore → polinômio. Quem chama RESOLVE o nome na própria borda (`find_var`) e entrega a
// IDENTIDADE: este módulo não recebe texto. Var inválido = "alvo ainda não fixado" — a
// árvore então ADOTTA a própria variável em vez de recusar.
[[nodiscard]] std::optional<DensePoly> dense_from_expr_id(const Expr& e, Var target);

// Polinômio → árvore: aqui, e só aqui, a identidade volta a ser nome (decodificação na
// fronteira de apresentação).
[[nodiscard]] UExpr dense_to_expr(const DensePoly& p);

}  // namespace algebra::detail::polynomial