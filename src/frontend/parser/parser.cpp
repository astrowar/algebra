// ── Definitions for <algebra/parser.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/parser/parser.hpp>

#include <cctype>
#include <cstdint>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

const std::set<std::string>& default_variable_names() {
    static const std::set<std::string> v{"x", "y", "z", "w", "a", "b", "c"};
    return v;
}

auto parse(std::string_view s,
           std::set<std::string> variables ,
           int max_nesting ,
           std::string* err)
    -> UExpr {
    detail::parser::Parser p{s, std::move(variables), max_nesting};
    auto result = p.expr();
    p.skip_space();
    if (!p.eof())
        p.fail("trailing characters at position " + std::to_string(p.pos));
    if (p.failed || !result) {
        if (err) *err = p.failed ? p.error : std::string{"parse: failed"};
        return nullptr;
    }
    return std::move(*result);
}
}  // namespace algebra
