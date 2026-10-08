#pragma once
// ── Parser ─────────────────────────────────────────────────────────────────────
// Recursive-descent parser for Expr<N>.
//
// Grammar:
//   expr    = term  (('+' | '-') term)*
//   term    = unary (('*' | '/') unary | implicit unary)*
//   unary   = '-' unary | power
//   power   = primary ('^' unary)?   (right-associative; ^ binds tighter than unary '-')
//   primary = '(' expr ')' | NUMBER | VAR | call  (+ postfix !)
// Precedence: ! > ^ > unary '-' > * / > + -
//   i.e. -x^2 parses as -(x^2), not (-x)^2.

#include <algebra/expr.hpp>

#include <cctype>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

template <Numeric N>
struct Parser {
    std::string_view s;
    std::size_t      pos = 0;

    explicit Parser(std::string_view input) : s{input} {}

    [[nodiscard]] auto eof() const -> bool { return pos >= s.size(); }
    [[nodiscard]] auto peek() const -> char { return eof() ? '\0' : s[pos]; }

    auto skip_space() -> void {
        while (!eof() && s[pos] == ' ') ++pos;
    }

    auto primary() -> std::unique_ptr<Expr<N>> {
        skip_space();
        if (eof()) throw std::runtime_error{"unexpected end of input"};

        char c = peek();

        std::unique_ptr<Expr<N>> result;

        if (c == '(') {
            ++pos;
            auto inner = expr();
            skip_space();
            if (eof() || peek() != ')')
                throw std::runtime_error{"expected ')' at position " + std::to_string(pos)};
            ++pos;
            result = std::move(inner);
        } else if (std::isalpha(static_cast<unsigned char>(c))) {
            std::string name;
            while (!eof() && (std::isalnum(static_cast<unsigned char>(peek())) || peek() == '_')) {
                name.push_back(peek());
                ++pos;
            }
            skip_space();
            if (peek() == '(') {
                ++pos;
                std::vector<std::unique_ptr<Expr<N>>> a;
                a.push_back(expr());
                skip_space();
                while (peek() == ',') {
                    ++pos;
                    a.push_back(expr());
                    skip_space();
                }
                if (eof() || peek() != ')')
                    throw std::runtime_error{"expected ')' in function call at position " + std::to_string(pos)};
                ++pos;
                result = Expr<N>::apply(std::move(name), std::move(a));
            } else {
                result = Expr<N>::variable(std::move(name));
            }
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            N val = static_cast<N>(static_cast<int>(c) - '0');
            ++pos;
            while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                val = val * static_cast<N>(10) + static_cast<N>(static_cast<int>(peek()) - '0');
                ++pos;
            }
            if constexpr (std::is_floating_point_v<N>) {
                if (!eof() && peek() == '.') {
                    ++pos;
                    N frac_scale = N{0.1};
                    while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                        val += static_cast<N>(static_cast<int>(peek()) - '0') * frac_scale;
                        frac_scale *= N{0.1};
                        ++pos;
                    }
                }
                if (!eof() && (peek() == 'e' || peek() == 'E')) {
                    ++pos;
                    bool neg_exp = false;
                    if (!eof() && (peek() == '+' || peek() == '-')) {
                        neg_exp = (peek() == '-');
                        ++pos;
                    }
                    if (eof() || !std::isdigit(static_cast<unsigned char>(peek())))
                        throw std::runtime_error{"expected digit in exponent at position " + std::to_string(pos)};
                    int exp_val = 0;
                    while (!eof() && std::isdigit(static_cast<unsigned char>(peek()))) {
                        exp_val = exp_val * 10 + (static_cast<int>(peek()) - '0');
                        ++pos;
                    }
                    double mult = std::pow(10.0, neg_exp ? -static_cast<double>(exp_val) : static_cast<double>(exp_val));
                    val = static_cast<N>(static_cast<double>(val) * mult);
                }
            }
            result = Expr<N>::number(val);
        } else {
            throw std::runtime_error{"expected number, variable, or '(' at position " + std::to_string(pos)};
        }

        // Postfix factorial: n!
        skip_space();
        if (peek() == '!') {
            ++pos;
            std::vector<std::unique_ptr<Expr<N>>> a;
            a.push_back(std::move(result));
            result = Expr<N>::apply("fact", std::move(a));
        }

        return result;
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
[[nodiscard]] auto parse(std::string_view s) -> std::unique_ptr<Expr<N>> {
    Parser<N> p{s};
    auto result = p.expr();
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}

} // namespace algebra
