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
#include <algebra/funclib/funclib.hpp>

namespace algebra {
namespace fl = algebra::funclib;


auto default_function_registry() -> FunctionRegistry {
    FunctionRegistry r;
    // Pure and total on the reals.
    // Registered functions name themselves through the registry; abs/sign/
    // floor/ceil are structural predicates with no Kind row (by design).
    for (auto k : {fl::Kind::Sin, fl::Kind::Cos, fl::Kind::Exp, fl::Kind::Sinh,
                   fl::Kind::Cosh, fl::Kind::Tanh, fl::Kind::Atan})
        r[std::string(fl::name_of(k))] = FunctionSemantics{};
    // Primitives via the registry's own names (H1): no string literals here.
    for (auto k : {fl::Kind::Abs, fl::Kind::Sign, fl::Kind::Floor, fl::Kind::Ceil})
        r[std::string(fl::name_of(k))] = FunctionSemantics{};
    r[std::string(fl::name_of(fl::Kind::Sqrt))] = FunctionSemantics{true, ArgDomain::NonNegative};
    r[std::string(fl::name_of(fl::Kind::Log))]  = FunctionSemantics{true, ArgDomain::Positive};
    r[std::string(fl::name_of(fl::Kind::Tan))]  = FunctionSemantics{true, ArgDomain::CosNonZero};
    // Interval domains not expressible with the current guard set:
    // characterizing them is deferred (spec §5), and deferring means
    // unresolved — never silently total.
    r[std::string(fl::name_of(fl::Kind::Asin))] = FunctionSemantics{true, ArgDomain::Any, true};
    r[std::string(fl::name_of(fl::Kind::Acos))] = FunctionSemantics{true, ArgDomain::Any, true};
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
