#pragma once
// ── Replace ────────────────────────────────────────────────────────────────────
// Substitutes every occurrence of `name` with `replacement`.

#include <algebra/expr/expr.hpp>

#include <string>
#include <string_view>

namespace algebra {

auto replace(UExpr e, std::string_view name, UExpr replacement) -> UExpr;

} // namespace algebra
