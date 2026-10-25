#pragma once
// ── Symbolic differentiation — outer-derivative table (internal) ─────────────
// apply_outer_derivative: F'(u) for the registered single-argument functions
// (the chain-rule table in derivative.hpp). Returns nullopt when the whole
// application's derivative is exactly 0 (constant argument under floor/ceil/
// fact). For non-differentiable or unknown functions it returns nullopt AND
// sets *err (when non-null) -- the no-exceptions stand-in for the old throw.
#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
namespace detail {
namespace derivative {

[[nodiscard]] auto apply_outer_derivative(std::string_view name,
                                          UExpr inner_copy,
                                          std::string* err = nullptr)
    -> std::optional<UExpr>;

}  // namespace derivative
}  // namespace detail
}  // namespace algebra
