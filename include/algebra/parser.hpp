#pragma once
// ── Parser ─────────────────────────────────────────────────────────────────────
// Recursive-descent parser for Expr and for Condition (Phase 7).
//
// Arithmetic grammar (parse):
//   expr    = term  (('+' | '-') term)*
//   term    = unary (('*' | '/') unary | implicit unary)*
//   unary   = '-' unary | power
//   power   = primary ('^' unary)?   (right-associative; ^ binds tighter than unary '-')
//   primary = '(' expr ')' | NUMBER | name  (+ postfix !)
// Precedence: ! > ^ > unary '-' > * / > + -
//   i.e. -x^2 parses as -(x^2), not (-x)^2.
//
// Condition grammar (parse_condition, Phase 7; WL-compatible precedence):
//   boolean    = and-chain ( '||' and-chain )*
//   and        = comparison ( '&&' comparison )*
//   comparison = '!' comparison | expr cmp-op expr | True | False
//   cmp-op     = '==' | '!=' | '<' | '<=' | '>' | '>='
// so comparisons bind tighter than '&&', '&&' tighter than '||', and
// prefix '!' is looser than comparisons but tighter than '&&':
// `!a == b && c > 0` → And(Not(Eq(a, b)), Gt(c, 0)). The postfix
// factorial '!' (primary level) is unaffected. A bare arithmetic
// expression without a comparison operator is only valid as True/False.
//
// Numeric literals: an all-digit literal is an Int leaf (int64, range-checked:
// an out-of-range literal is a parse error, never a silent wrap). A literal
// with a fractional part or exponent is a Real leaf (double). The tree has no
// numeric type — both kinds coexist freely (1 + 3.14).
//
// Call vs. product: a name immediately followed by '(' is a function call
// Apply(name, ...) UNLESS the name is in the variable set (default x,y,z,w,
// a,b,c), in which case it is a variable and the '(' starts implicit
// multiplication — so x(y+1) = x*(y+1). The variable set is an optional
// argument to parse() (see default_variable_names).

#include <algebra/expr.hpp>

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

// ── Name disambiguation ───────────────────────────────────────────────────────
// Names treated as variables when deciding whether `name(` is a function call
// or implicit multiplication. Any name NOT in this set, when followed by '(',
// is parsed as a function call.
[[nodiscard]] inline const std::set<std::string>& default_variable_names() {
    static const std::set<std::string> v{"x", "y", "z", "w", "a", "b", "c"};
    return v;
}

namespace detail {
namespace parser {
struct Parser;   // defined below; bodies in <algebra/parser_detail.hpp>

// One primary token (see the grammar above). Defined in parser_detail.hpp,
// pulled in at the bottom of this header (after Parser is complete).
[[nodiscard]] inline auto parse_primary(Parser& p) -> std::unique_ptr<Expr>;

struct Parser {
    std::string_view   s;
    std::size_t        pos = 0;
    std::set<std::string> variables;   // names treated as variables (not calls)

    explicit Parser(std::string_view input,
                    std::set<std::string> vars = default_variable_names())
        : s{input}, variables{std::move(vars)} {}

    [[nodiscard]] auto eof() const -> bool { return pos >= s.size(); }
    [[nodiscard]] auto peek() const -> char { return eof() ? '\0' : s[pos]; }

    auto skip_space() -> void {
        while (!eof() && s[pos] == ' ') ++pos;
    }

    auto primary() -> std::unique_ptr<Expr> {
        return parse_primary(*this);
    }

    auto power() -> std::unique_ptr<Expr> {
        auto base = primary();
        skip_space();
        if (peek() == '^') {
            ++pos;
            auto exp = unary();
            return Expr::pow(std::move(base), std::move(exp));
        }
        return base;
    }

    // Unary minus binds tighter than * / but looser than ^.
    auto unary() -> std::unique_ptr<Expr> {
        skip_space();
        if (peek() == '-') {
            ++pos;
            return Expr::neg(unary());
        }
        return power();
    }

    auto term() -> std::unique_ptr<Expr> {
        auto left = unary();
        while (true) {
            skip_space();
            char c = peek();
            if (c == '*') {
                ++pos;
                left = Expr::mul(std::move(left), unary());
            } else if (c == '/') {
                ++pos;
                left = Expr::div(std::move(left), unary());
            } else if (std::isalpha(static_cast<unsigned char>(c)) ||
                       std::isdigit(static_cast<unsigned char>(c)) ||
                       c == '(') {
                // Implicit multiplication: 2x, (x+1)(x-1). A bare `name(` is a
                // function call (handled in primary()), so it never gets here.
                left = Expr::mul(std::move(left), unary());
            } else {
                return left;
            }
        }
    }

    [[nodiscard]] auto expr() -> std::unique_ptr<Expr> {
        auto left = term();
        while (true) {
            skip_space();
            if (peek() == '+') {
                ++pos;
                left = Expr::add(std::move(left), term());
            } else if (peek() == '-') {
                ++pos;
                left = Expr::sub(std::move(left), term());
            } else {
                return left;
            }
        }
    }
};
}  // namespace parser
}  // namespace detail

// ── Public API ─────────────────────────────────────────────────────────────────

[[nodiscard]] inline auto parse(std::string_view s,
                                std::set<std::string> variables = default_variable_names())
    -> std::unique_ptr<Expr> {
    detail::parser::Parser p{s, std::move(variables)};
    auto result = p.expr();
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}

} // namespace algebra

#include <algebra/parser_detail.hpp>
#include <algebra/parser_condition.hpp>
