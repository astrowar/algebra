// ── Definitions for <algebra/parser_detail.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <parser.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/parser/parser.hpp>
#include "frontend/parser/parser_detail.hpp"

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

// A numeric or complex literal: digits with an optional fraction/exponent,
// optionally followed by a STANDALONE 'i' (2i, 3.5i -> cx(0, number)). Split
// out of parse_primary so the NumValue locals stay out of the parser's hot
// frame: deeply nested input (e.g. thousands of '(') recurses through
// parse_primary, and under sanitizers (large frames + redzones) extra stack
// slots per frame would overflow before the depth guard can refuse it.
auto parse_numeric_literal(Parser& p) -> std::optional<UExpr> {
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
    NumValue num_val;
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
        num_val = NumValue{val};
    } else {
        if (digits_overflow) {
            p.fail("integer literal out of range at position " + std::to_string(start));
            return std::nullopt;
        }
        num_val = NumValue{digits};
    }
    // Complex literal: a number juxtaposed with the imaginary unit becomes the
    // exact complex leaf cx(0, number). Only a STANDALONE 'i' counts (not
    // followed by alnum/underscore), so 2ix is never read as 2*i*x. The
    // printer normalises the tree back to "3 + 2i", so to_string/parse
    // round-trips stably.
    if (!p.eof() && p.peek() == 'i') {
        const std::size_t after = p.pos + 1;
        const bool standalone = after >= p.s.size()
            || !(std::isalnum(static_cast<unsigned char>(p.s[after]))
                 || p.s[after] == '_');
        if (standalone) {
            ++p.pos;   // consume the 'i'
            return Expr::number(NumValue(NumValue{std::int64_t{0}},
                                         std::move(num_val)));
        }
    }
    return Expr::number(std::move(num_val));
}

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
                // Fixed-size names (symbol_name.hpp): refuse over-long identifiers
                // as a parse error — never truncate into a different symbol.
                if (name.size() >= kMaxSymbolLen) {
                    p.fail("identifier longer than " + std::to_string(kMaxSymbolLen)
                           + " characters at position " + std::to_string(p.pos));
                    return std::nullopt;
                }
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
            // Factories refuse with a NULL UExpr; `!result` alone only tests has_value(),
            // so both must be tested or the branches below dereference null (SIGSEGV in
            // print_into_impl on parse("unknown+1") with the registry full).
            if (!result || !*result) {
                p.fail("cannot intern '" + std::string(name) + "' (registry/arity ceiling)");
                return std::nullopt;
            }
            if (fact) {
                std::vector<UExpr> a;
                a.push_back(std::move(*result));
                result = Expr::apply("fact", std::move(a));
                if (!result || !*result) { p.fail("cannot apply 'fact' (ceiling)"); return std::nullopt; }
            }
            name_token = true;
        } else if (std::isdigit(static_cast<unsigned char>(c))) {
            // Numeric / complex literal — parsed by a helper so its NumValue
            // locals stay out of this function's (deep-recursion) frame.
            auto lit = parse_numeric_literal(p);
            if (!lit) return std::nullopt;
            result = std::move(*lit);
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
