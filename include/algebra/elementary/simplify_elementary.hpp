#pragma once
// ── Elementary simplification engine (Plano_Simplificacao_Elementar.md) ──────
// Transforms elementary expressions (trig, quotients, powers, roots, logs)
// with explicit domain contract:
//   - PreserveDomain: only domain-preserving transformations under context
//   - OnOriginalDomain: returns simpler expression + necessary domain restrictions
#include <algebra/domain/domain.hpp>
#include <algebra/elementary/elementary_types.hpp>
#include <algebra/expr/expr.hpp>

namespace algebra {

// Main entry point for elementary simplification:
[[nodiscard]] auto simplify_elementary(
    const Expr& input,
    const EqualityContext& context = {},
    const SimplifyOptions& options = {}) -> SimplificationResult;

[[nodiscard]] auto simplify_elementary(
    UExpr input,
    const EqualityContext& context = {},
    const SimplifyOptions& options = {}) -> SimplificationResult;

}  // namespace algebra
