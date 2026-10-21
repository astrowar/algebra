// ── Definitions for <algebra/domain.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/domain/domain.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

auto default_function_registry() -> FunctionRegistry {
    FunctionRegistry r;
    // Pure and total on the reals.
    for (const char* n : {"sin", "cos", "exp", "sinh", "cosh", "tanh",
                          "atan", "abs", "sign", "floor", "ceil"})
        r[n] = FunctionSemantics{};
    r["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
    r["log"]  = FunctionSemantics{true, ArgDomain::Positive};
    r["tan"]  = FunctionSemantics{true, ArgDomain::CosNonZero};
    // Interval domains not expressible with the current guard set:
    // characterizing them is deferred (spec §5), and deferring means
    // unresolved — never silently total.
    r["asin"] = FunctionSemantics{true, ArgDomain::Any, true};
    r["acos"] = FunctionSemantics{true, ArgDomain::Any, true};
    return r;
}

auto to_string(GuardKind k) -> std::string_view {
    switch (k) {
        case GuardKind::NonZero:     return "!=0";
        case GuardKind::NonNegative: return ">=0";
        case GuardKind::Positive:    return ">0";
    }
    return "?";
}
}  // namespace algebra
