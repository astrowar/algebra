#pragma once
// ── Parser — primary-token parsing (internal) ─────────────────────────────────
// The primary() body: parentheses, names (variable vs call), Int / Real
// literals, and postfix factorial. Pulled in at the bottom of <algebra/parser.hpp>,
// by which time Parser is complete.
#include <algebra/expr.hpp>

#include <cctype>
#include <cstdint>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra {

struct Parser;

namespace detail {
namespace parser {

// Parse one primary token (see the grammar in <algebra/parser.hpp>).
[[nodiscard]] inline auto parse_primary(Parser& p) -> std::unique_ptr<Expr> {
        p.skip_space();
        if (p.eof()) throw std::runtime_error{"unexpected end of input"};

        char c = p.peek();

        std::unique_ptr<Expr> result;
        bool name_token = false;   // the name branch runs its own factorial check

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
            // A name's factorial is decided at the name's own cursor: the
            // call-check skip_space below would otherwise move the cursor
            // past a spaced '!' (e.g. the '!' of the '!=' operator) and make
            // it look adjacent. A spaced '!' is never a factorial.
            const bool fact = !p.eof() && p.peek() == '!';
            if (fact) ++p.pos;
            p.skip_space();
            if (p.peek() == '(' && p.variables.find(name) == p.variables.end()) {
                ++p.pos;
                std::vector<std::unique_ptr<Expr>> a;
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
                result = Expr::apply(std::move(name), std::move(a));
            } else {
                result = Expr::variable(std::move(name));
            }
            if (fact) {
                std::vector<std::unique_ptr<Expr>> a;
                a.push_back(std::move(result));
                result = Expr::apply("fact", std::move(a));
            }
            name_token = true;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            // All-digit literal → Int leaf (int64, range-checked). A literal
            // with a fractional part or exponent → Real leaf (double).
            const std::size_t start = p.pos;
            std::int64_t digits = 0;
            bool digits_overflow = false;
            while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) {
                const int d = static_cast<int>(p.peek()) - '0';
                if (!digits_overflow) {
                    if (digits > (std::numeric_limits<std::int64_t>::max() - d) / 10)
                        digits_overflow = true;
                    else
                        digits = digits * 10 + d;
                }
                ++p.pos;
            }
            bool real_literal = false;
            if (!p.eof() && p.peek() == '.') {
                real_literal = true;
                ++p.pos;
                while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) ++p.pos;
            }
            if (!p.eof() && (p.peek() == 'e' || p.peek() == 'E')) {
                real_literal = true;
                ++p.pos;
                if (!p.eof() && (p.peek() == '+' || p.peek() == '-')) ++p.pos;
                if (p.eof() || !std::isdigit(static_cast<unsigned char>(p.peek())))
                    throw std::runtime_error{"expected digit in exponent at position " + std::to_string(p.pos)};
                while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) ++p.pos;
            }
            if (real_literal) {
                const std::string token(p.s.substr(start, p.pos - start));
                double val = 0.0;
                try {
                    val = std::stod(token);
                } catch (const std::out_of_range&) {
                    throw std::runtime_error{
                        "floating-point literal out of range at position " + std::to_string(start)};
                }
                result = Expr::number_real(val);
            } else {
                if (digits_overflow)
                    throw std::runtime_error{
                        "integer literal out of range at position " + std::to_string(start)};
                result = Expr::number_int(digits);
            }
        } else {
            throw std::runtime_error{"expected number, variable, or '(' at position " + std::to_string(p.pos)};
        }

        // Postfix factorial for number / parenthesized-group primaries: the
        // '!' must be ADJACENT (the cursor is right after the token). For a
        // NAME the decision already ran at the name's own cursor above
        // (name_token) — the call-check skip_space would make a spaced '!'
        // (e.g. the '!' of '!=') look adjacent.
        if (!name_token && p.peek() == '!') {
            ++p.pos;
            std::vector<std::unique_ptr<Expr>> a;
            a.push_back(std::move(result));
            result = Expr::apply("fact", std::move(a));
        }

        return result;
}

}  // namespace parser
}  // namespace detail
} // namespace algebra
