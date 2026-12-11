// ── Definitions for <algebra/equality_check.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/equality/equality_check.hpp>

#include <algorithm>

namespace algebra {

auto equals(const Expr& a, const Expr& b,
            EqualityOptions options )
    -> EqualityResult {
    return check_equality(a, b, EqualityContext{}, options);
}
}  // namespace algebra
