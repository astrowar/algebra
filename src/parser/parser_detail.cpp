// ── Definitions for <algebra/parser_detail.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <parser.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/parser/parser.hpp>
#include <algebra/parser/parser_detail.hpp>

#include <cctype>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::parser {

auto parse_primary(Parser& p) -> std::optional<UExpr> {
        p.skip_space();
        if (p.eof()) { p.fail("unexpected end of input"); return std::nullopt; }

        char c = p.peek();

        std::optional<UExpr> result;
        bool name_token = false;   // the name branch runs its own factorial check

        if (c == '(') {
            ++p.pos;
            auto inner = p.expr();
            p.skip_space();
            if (!inner || p.eof() || p.peek() != ')') {
                p.fail("expected ')' at position " + std::to_string(p.pos));
                return std::nullopt;
            }
            ++p.pos;
            result = std::move(*inner);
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
                std::vector<UExpr> a;
                auto e0 = p.expr();
                if (!e0) { p.fail("expected expression in function call at position " + std::to_string(p.pos)); return std::nullopt; }
                a.push_back(std::move(*e0));
                p.skip_space();
                while (p.peek() == ',') {
                    ++p.pos;
                    auto ei = p.expr();
                    if (!ei) { p.fail("expected expression in function call at position " + std::to_string(p.pos)); return std::nullopt; }
                    a.push_back(std::move(*ei));
                    p.skip_space();
                }
                if (p.eof() || p.peek() != ')') {
                    p.fail("expected ')' in function call at position " + std::to_string(p.pos));
                    return std::nullopt;
                }
                ++p.pos;
                result = Expr::apply(std::move(name), std::move(a));
            } else {
                result = Expr::variable(std::move(name));
            }
            if (fact) {
                std::vector<UExpr> a;
                a.push_back(std::move(*result));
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
                if (p.eof() || !std::isdigit(static_cast<unsigned char>(p.peek()))) {
                    p.fail("expected digit in exponent at position " + std::to_string(p.pos));
                    return std::nullopt;
                }
                while (!p.eof() && std::isdigit(static_cast<unsigned char>(p.peek()))) ++p.pos;
            }
            if (real_literal) {
                const std::string token(p.s.substr(start, p.pos - start));
                // No-exceptions: strtod + errno instead of the stod throw.
                errno = 0;
                char* end = nullptr;
                const double val = std::strtod(token.c_str(), &end);
                if (errno == ERANGE) {
                    p.fail("floating-point literal out of range at position " + std::to_string(start));
                    return std::nullopt;
                }
                result = Expr::number_real(val);
            } else {
                if (digits_overflow) {
                    p.fail("integer literal out of range at position " + std::to_string(start));
                    return std::nullopt;
                }
                result = Expr::number_int(digits);
            }
        } else {
            p.fail("expected number, variable, or '(' at position " + std::to_string(p.pos));
            return std::nullopt;
        }

        // Postfix factorial for number / parenthesized-group primaries: the
        // '!' must be ADJACENT (the cursor is right after the token). For a
        // NAME the decision already ran at the name's own cursor above
        // (name_token) — the call-check skip_space would make a spaced '!'
        // (e.g. the '!' of '!=') look adjacent.
        if (!name_token && p.peek() == '!') {
            ++p.pos;
            std::vector<UExpr> a;
            a.push_back(std::move(*result));
            result = Expr::apply("fact", std::move(a));
        }

        return result;
}
}  // namespace algebra::detail::parser
