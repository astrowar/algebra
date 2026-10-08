#pragma once
// ── Parser ─────────────────────────────────────────────────────────────────────
// Recursive-descent parser for Expr<N>.
//
// Grammar:
//   expr    = term  (('+' | '-') term)*
//   term    = unary (('*' | '/') unary | implicit unary)*
//   unary   = '-' unary | power
//   power   = primary ('^' unary)?   (right-associative; ^ binds tighter than unary '-')
//   primary = '(' expr ')' | NUMBER | name  (+ postfix !)
// Precedence: ! > ^ > unary '-' > * / > + -
//   i.e. -x^2 parses as -(x^2), not (-x)^2.
//
// Call vs. product: a name immediately followed by '(' is a function call
// Apply(name, ...) UNLESS the name is in the variable set (default x,y,z,w,
// a,b,c), in which case it is a variable and the '(' starts implicit
// multiplication — so x(y+1) = x*(y+1). The variable set is an optional
// argument to parse() (see default_variable_names).
//
// Integer literals must fit N's exact range (int: 32-bit, Rational: 64-bit):
// an out-of-range literal is a parse error, never a silent wrap.

#include <algebra/expr.hpp>
#include <algebra/parser_detail.hpp>

#include <cctype>
#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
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

template <Numeric N>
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

    auto primary() -> std::unique_ptr<Expr<N>> {
        return detail::parse_primary(*this);
    }

    auto power() -> std::unique_ptr<Expr<N>> {
        auto base = primary();
        skip_space();
        if (peek() == '^') {
            ++pos;
            auto exp = unary();
            return Expr<N>::pow(std::move(base), std::move(exp));
        }
        return base;
    }

    // Unary minus binds tighter than * / but looser than ^.
    auto unary() -> std::unique_ptr<Expr<N>> {
        skip_space();
        if (peek() == '-') {
            ++pos;
            return Expr<N>::neg(unary());
        }
        return power();
    }

    auto term() -> std::unique_ptr<Expr<N>> {
        auto left = unary();
        while (true) {
            skip_space();
            char c = peek();
            if (c == '*') {
                ++pos;
                left = Expr<N>::mul(std::move(left), unary());
            } else if (c == '/') {
                ++pos;
                left = Expr<N>::div(std::move(left), unary());
            } else if (std::isalpha(static_cast<unsigned char>(c)) ||
                       std::isdigit(static_cast<unsigned char>(c)) ||
                       c == '(') {
                // Implicit multiplication: 2x, (x+1)(x-1). A bare `name(` is a
                // function call (handled in primary()), so it never gets here.
                left = Expr<N>::mul(std::move(left), unary());
            } else {
                return left;
            }
        }
    }

    [[nodiscard]] auto expr() -> std::unique_ptr<Expr<N>> {
        auto left = term();
        while (true) {
            skip_space();
            if (peek() == '+') {
                ++pos;
                left = Expr<N>::add(std::move(left), term());
            } else if (peek() == '-') {
                ++pos;
                left = Expr<N>::sub(std::move(left), term());
            } else {
                return left;
            }
        }
    }
};

// ── Public API ─────────────────────────────────────────────────────────────────

template <Numeric N>
[[nodiscard]] auto parse(std::string_view s,
                         std::set<std::string> variables = default_variable_names())
    -> std::unique_ptr<Expr<N>> {
    Parser<N> p{s, std::move(variables)};
    auto result = p.expr();
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}

} // namespace algebra
