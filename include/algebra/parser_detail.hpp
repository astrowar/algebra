#pragma once
// ── Parser — primary-token parsing (internal) ─────────────────────────────────
// The primary() body: parentheses, names (variable vs call), exact integer /
// floating-point literals, and postfix factorial. Split out of parser.hpp so
// both stay ≤ 200 lines.
#include <algebra/expr.hpp>

#include <cctype>
#include <cmath>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace algebra {

template <Numeric N>
struct Parser;

namespace detail {

// Parse one primary token (see the grammar in <algebra/parser.hpp>).
template <Numeric N>
auto parse_primary(Parser<N>& p) -> std::unique_ptr<Expr<N>> {
        p.skip_space();
        if (p.eof()) throw std::runtime_error{"unexpected end of input"};

        char c = p.peek();

        std::unique_ptr<Expr<N>> result;

        if (c == '(') {
            ++p.pos;
            auto inner = p.expr();
            p.skip_space();
            if (p.eof() || p.peek() != ')')
                throw std::runtime_error{"expected ')' at position " + std::to_string(p.pos)};
            ++p.pos;
            result = std::move(inner);
        } else if (std::isalpha(static_cast<unsigned char>(c))) {
            std::string name;
            while (!p.eof() && (std::isalnum(static_cast<unsigned char>(p.peek())) || p.peek() == '_')) {
                name.push_back(p.peek());
                ++p.pos;
            }
            p.skip_space();
            if (p.peek() == '(' && p.variables.find(name) == p.variables.end()) {
                ++p.pos;
                std::vector<std::unique_ptr<Expr<N>>> a;
                a.push_back(p.expr());
                p.skip_space();
                while (p.peek() == ',') {
                    ++p.pos;
                    a.push_back(p.expr());
                    p.skip_space();
                }
                if (p.eof() || p.peek() != ')')
                    throw std::runtime_error{"expected ')' in function call at position " + std::to_string(p.pos)};
                ++p.pos;
                result = Expr<N>::apply(std::move(name), std::move(a));
            } else {
                result = Expr<N>::variable(std::move(name));
            }
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            // Integer part. Exact types accumulate in int64 and are
            // range-checked against N: a literal beyond N's exact range is
            // an error, never a silent wrap. Floating-point N keeps the
            // gradual double accumulation.
            const std::size_t start = p.pos;
            std::int64_t digits = 0;
            bool digits_overflow = false;
            N val{};
            while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) {
                const int d = static_cast<int>(p.peek()) - '0';
                if (!digits_overflow) {
                    if (digits > (std::numeric_limits<std::int64_t>::max() - d) / 10)
                        digits_overflow = true;
                    else
                        digits = digits * 10 + d;
                }
                if constexpr (std::is_floating_point_v<N>)
                    val = val * static_cast<N>(10) + static_cast<N>(d);
                ++p.pos;
            }
            if constexpr (std::is_floating_point_v<N>) {
                if (!p.eof() && p.peek() == '.') {
                    ++p.pos;
                    N frac_scale = N{0.1};
                    while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) {
                        val += static_cast<N>(static_cast<int>(p.peek()) - '0') * frac_scale;
                        frac_scale *= N{0.1};
                        ++p.pos;
                    }
                }
                if (!p.eof() && (p.peek() == 'e' || p.peek() == 'E')) {
                    ++p.pos;
                    bool neg_exp = false;
                    if (!p.eof() && (p.peek() == '+' || p.peek() == '-')) {
                        neg_exp = (p.peek() == '-');
                        ++p.pos;
                    }
                    if (p.eof() || !std::isdigit(static_cast<unsigned char>(p.peek())))
                        throw std::runtime_error{"expected digit in exponent at position " + std::to_string(p.pos)};
                    int exp_val = 0;
                    while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) {
                        exp_val = exp_val * 10 + (static_cast<int>(p.peek()) - '0');
                        ++p.pos;
                    }
                    double mult = std::pow(10.0, neg_exp ? -static_cast<double>(exp_val) : static_cast<double>(exp_val));
                    val = static_cast<N>(static_cast<double>(val) * mult);
                }
                result = Expr<N>::number(val);
            } else {
                if (digits_overflow)
                    throw std::runtime_error{"integer literal out of exact range at position " + std::to_string(start)};
                if constexpr (std::integral<N>) {
                    if (digits > static_cast<std::int64_t>(std::numeric_limits<N>::max()))
                        throw std::runtime_error{"integer literal out of range at position " + std::to_string(start)};
                    result = Expr<N>::number(static_cast<N>(digits));
                } else {   // Rational
                    result = Expr<N>::number(Rational(digits));
                }
            }
        } else {
            throw std::runtime_error{"expected number, variable, or '(' at position " + std::to_string(p.pos)};
        }

        // Postfix factorial: n!
        p.skip_space();
        if (p.peek() == '!') {
            ++p.pos;
            std::vector<std::unique_ptr<Expr<N>>> a;
            a.push_back(std::move(result));
            result = Expr<N>::apply("fact", std::move(a));
        }

        return result;
}

} // namespace detail
} // namespace algebra
