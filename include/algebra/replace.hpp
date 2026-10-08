#pragma once
// ── Replace ────────────────────────────────────────────────────────────────────
// Substitutes every occurrence of `name` with `replacement`.

#include <algebra/expr.hpp>

#include <string>
#include <string_view>

namespace algebra {

template <Numeric N>
auto replace(std::unique_ptr<Expr<N>> e, std::string_view name, std::unique_ptr<Expr<N>> replacement) -> std::unique_ptr<Expr<N>> {
    if (e->is_var(name))
        return replacement->clone();
    auto r_copy = replacement->clone();
    if (e->lhs) e->lhs = replace(std::move(e->lhs), name, std::move(replacement));
    if (e->rhs) e->rhs = replace(std::move(e->rhs), name, std::move(r_copy));
    return e;
}

} // namespace algebra
