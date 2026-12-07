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

#include <algebra/core/limits.hpp>
#include <algebra/expr/expr.hpp>

#include <cctype>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Name disambiguation ───────────────────────────────────────────────────────
// Names treated as variables when deciding whether `name(` is a function call
// or implicit multiplication. Any name NOT in this set, when followed by '(',
// is parsed as a function call.
[[nodiscard]] const std::set<std::string>& default_variable_names();

namespace detail {
namespace parser {
struct Parser;   // defined below; bodies in <algebra/parser_detail.hpp>

// One primary token (see the grammar above). Defined in parser_detail.hpp,
// pulled in at the bottom of this header (after Parser is complete).
// Returns nullopt and records p.error on malformed input (never throws).
[[nodiscard]] auto parse_primary(Parser& p) -> std::optional<UExpr>;

struct Parser {
    std::string_view   s;
    std::size_t        pos = 0;
    std::set<std::string> variables;   // names treated as variables (not calls)
    // Nesting guard. The parser is recursive-descent, so a pathological input
    // such as "((((…))))" would run the stack out before the token stream ran
    // out. Exceeding the depth is an input error, reported exactly like any
    // other malformed input.
    int depth = 0;
    int max_depth = kMaxParseDepth;
    // No-exceptions error channel: a failed step sets failed + error; the
    // recursive helpers propagate nullopt up to parse(), which reports it.
    bool failed = false;
    std::string error;
    void fail(std::string m) { if (!failed) { error = std::move(m); failed = true; } }

    explicit Parser(std::string_view input,
                    std::set<std::string> vars = default_variable_names(),
                    int max_nesting = kMaxParseDepth)
        : s{input}, variables{std::move(vars)}, max_depth{max_nesting} {}

    // RAII recursion counter: one level per expr()/unary() descent. Exceeding
    // the depth records a failure (never throws) and the parse bails.
    // `over` lets the caller unwind immediately instead of continuing to
    // descend with a recorded failure — without that, a pathological input
    // keeps recursing (past the stack's reach under ASan) until the token
    // stream runs out (robustness ROB-04 / sanitize stack-overflow).
    struct DepthGuard {
        bool over = false;
        explicit DepthGuard(Parser& pp) : p(pp) {
            if (p.depth >= p.max_depth) {
                p.fail("parse: expression nesting exceeds depth limit ("
                    + std::to_string(p.max_depth) + ") at position "
                    + std::to_string(p.pos));
                over = true;
                return;
            }
            ++p.depth;
        }
        ~DepthGuard() { if (!over) --p.depth; }
        DepthGuard(const DepthGuard&) = delete;
        DepthGuard& operator=(const DepthGuard&) = delete;
        Parser& p;
    };

    [[nodiscard]] auto eof() const -> bool { return pos >= s.size(); }
    [[nodiscard]] auto peek() const -> char { return eof() ? '\0' : s[pos]; }

    auto skip_space() -> void {
        while (!eof() && s[pos] == ' ') ++pos;
    }

    auto primary() -> std::optional<UExpr> {
        return parse_primary(*this);
    }

    auto power() -> std::optional<UExpr> {
        auto base = primary();
        if (!base) return std::nullopt;
        skip_space();
        if (peek() == '^') {
            ++pos;
            auto exp = unary();
            if (!exp) return std::nullopt;
            return Expr::pow(std::move(*base), std::move(*exp));
        }
        return base;
    }

    // Unary minus binds tighter than * / but looser than ^.
    auto unary() -> std::optional<UExpr> {
        DepthGuard guard{*this};
        if (guard.over) return std::nullopt;  // bail: unwinding, not descending
        skip_space();
        if (peek() == '-') {
            ++pos;
            auto sub = unary();
            if (!sub) return std::nullopt;
            return Expr::neg(std::move(*sub));
        }
        return power();
    }

    auto term() -> std::optional<UExpr> {
        auto left = unary();
        if (!left) return std::nullopt;
        while (true) {
            skip_space();
            char c = peek();
            if (c == '*') {
                ++pos;
                auto r = unary();
                if (!r) return std::nullopt;
                left = Expr::mul(std::move(*left), std::move(*r));
            } else if (c == '/') {
                ++pos;
                auto r = unary();
                if (!r) return std::nullopt;
                left = Expr::div(std::move(*left), std::move(*r));
            } else if (std::isalpha(static_cast<unsigned char>(c)) ||
                       std::isdigit(static_cast<unsigned char>(c)) ||
                       c == '(') {
                // Implicit multiplication: 2x, (x+1)(x-1). A bare `name(` is a
                // function call (handled in primary()), so it never gets here.
                auto r = unary();
                if (!r) return std::nullopt;
                left = Expr::mul(std::move(*left), std::move(*r));
            } else {
                return left;
            }
        }
    }

    [[nodiscard]] auto expr() -> std::optional<UExpr> {
        DepthGuard guard{*this};
        if (guard.over) return std::nullopt;  // bail: unwinding, not descending
        auto left = term();
        if (!left) return std::nullopt;
        while (true) {
            skip_space();
            if (peek() == '+') {
                ++pos;
                auto r = term();
                if (!r) return std::nullopt;
                left = Expr::add(std::move(*left), std::move(*r));
            } else if (peek() == '-') {
                ++pos;
                auto r = term();
                if (!r) return std::nullopt;
                left = Expr::sub(std::move(*left), std::move(*r));
            } else {
                return left;
            }
        }
    }
};
}  // namespace parser
}  // namespace detail

// ── Public API ─────────────────────────────────────────────────────────────────

// parse() returns nullptr and sets *err (when non-null) on malformed input;
// with exceptions enabled it used to throw -- the result is the same.
[[nodiscard]] auto parse(std::string_view s,
                         std::set<std::string> variables = default_variable_names(),
                         int max_nesting = kMaxParseDepth,
                         std::string* err = nullptr)
    -> UExpr;

} // namespace algebra

#include <algebra/parser/parser_detail.hpp>
#include <algebra/parser/parser_condition.hpp>
