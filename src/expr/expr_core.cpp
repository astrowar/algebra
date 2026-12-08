// ── Definitions for <algebra/expr_core.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/expr/expr_core.hpp>

#include <memory>
#include <sstream>
#include <string_view>

namespace algebra {

auto is_math_constant(std::string_view n) -> bool {
    // "i" is the imaginary unit (level B): formal.cpp already built exp(i·u)
    // with variable("i"), and no test uses i as a generic variable.
    return n == "pi" || n == "e" || n == "i";
}
}  // namespace algebra
