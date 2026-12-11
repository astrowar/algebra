#pragma once
// ── SolveResult's root store — bounded storage owned by US, DADOS PUROS ─────────────
// Não faz parte da API pública: quem consome lê por pointer+len (solve_root_count /
// solve_root_at). Este tipo é a máquina por baixo — e desde 2026-12-11 é só REPRESENTAÇÃO:
// os operadores vivem como funções livres em src/core/solve/solve_result.cpp ("Dados !=
// Função"; motivo medido: corpo em header é cobrado por TU e o alvo é flash limitado).
//
// ONE backend, no conditional compilation (decisão 2026-12-11 — core storage é nosso mais C,
// nunca biblioteca externa): array fixo de slots, contagem explícita e flag de recusa
// explícita. O teto vem da política do próprio solver, então esgotá-lo é visível, não mudo.
#include <algebra/expr/expr.hpp>   // full Expr: os destructores precisam de sizeof, não de fwd decl

#include <cstddef>
#include <memory>

namespace algebra {

// Teto DERIVADO da política do solver, não chutado: a busca por raízes racionais para em
// 100 tentativas (uma divisão aceita por raiz) e um fator residual quadrático/cúbico/quártico
// soma no máximo 3 — 104 é o teto matemático; 128 deixa margem. Acima disso as raízes são
// RECUSADAS e marcadas, nunca descartadas em silêncio.
inline constexpr std::size_t kMaxRootStore = 128;

namespace detail {
namespace solve {

struct RootStore {
    std::unique_ptr<Expr> items[kMaxRootStore];
    std::size_t n = 0;          // quantos slots estão ocupados
    bool refused = false;       // "cabou": informado, não silenciado
};

[[nodiscard]] auto root_store_count(const RootStore& s) noexcept -> std::size_t;
[[nodiscard]] auto root_store_refused(const RootStore& s) noexcept -> bool;

// Empréstimo (contrato de indexação: i < root_store_count()).
[[nodiscard]] auto root_store_at(const RootStore& s, std::size_t i) noexcept -> const Expr*;
[[nodiscard]] auto root_store_at(RootStore& s, std::size_t i) noexcept -> Expr*;

// Admissão: move uma raiz para dentro; reporta recusa em vez de capturar.
auto root_store_add(RootStore& s, UExpr e) -> bool;

// Libera o slot i para o chamador (mesclagem resultado-resultado), preservando a ordem.
[[nodiscard]] auto root_store_take(RootStore& s, std::size_t i) -> UExpr;

}  // namespace solve
}  // namespace detail
}  // namespace algebra