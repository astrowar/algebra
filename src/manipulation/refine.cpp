// ── Definitions for <algebra/refine.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/refine.hpp>

#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

auto refine(UExpr e, std::string_view assumptions)
    -> RefineResult {
    auto original = e->clone();
    auto result = simplify(std::move(e), assumptions);
    bool changed = !structurally_equal(*original, *result);
    return {std::move(result), {}, changed};
}
}  // namespace algebra
