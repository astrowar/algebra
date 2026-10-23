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
#include <stdexcept>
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
           int max_nesting )
    -> UExpr {
    detail::parser::Parser p{s, std::move(variables), max_nesting};
    auto result = p.expr();
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}
}  // namespace algebra
