// ── Definitions for <algebra/replace.hpp> (compiled once, not per TU)─────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/replace.hpp>

#include <string>
#include <string_view>

namespace algebra {

auto replace(UExpr e, std::string_view name, UExpr replacement) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
    if (expr_is_var(e, name))
        return replacement->clone();
    auto r_copy = replacement->clone();
    if (e->lhs) e->lhs = replace(std::move(e->lhs), name, std::move(replacement));
    if (e->rhs) e->rhs = replace(std::move(e->rhs), name, std::move(r_copy));
    return e;
}
}  // namespace algebra
