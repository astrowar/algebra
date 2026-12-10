// ── Definitions for <algebra/simplify_checked.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_checked.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <memory>
#include <vector>

namespace algebra {

auto simplify_checked(UExpr e)
    -> SimplifyResult {
    auto original = e->clone();
    auto result = simplify(std::move(e));
    bool changed = !structurally_equal(*original, *result);
    return {std::move(result), {}, changed};
}
}  // namespace algebra
