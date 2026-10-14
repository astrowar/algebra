#pragma once
// ── Parser — boolean/condition levels (Phase 7, internal) ─────────────────────
// The top three grammar levels above arithmetic, producing Condition trees:
//   boolean    = and-chain ( '||' and-chain )*
//   and        = comparison ( '&&' comparison )*
//   comparison = '!' comparison | expr cmp-op expr | True | False
// Pulled in at the bottom of <algebra/parser.hpp>, by which time Parser is
// complete. The arithmetic levels (expr/term/unary/power/primary) are
// unchanged — a condition is just a boolean built over arithmetic exprs.
#include <algebra/condition.hpp>
#include <algebra/expr.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>

namespace algebra {
namespace detail {
namespace parser {

struct Parser;   // defined in <algebra/parser.hpp>, complete at this include point

[[nodiscard]] inline auto parse_boolean(Parser& p) -> std::unique_ptr<Condition>;
[[nodiscard]] inline auto parse_comparison(Parser& p) -> std::unique_ptr<Condition>;

// Consume a comparison operator at the cursor, advancing p.pos past it
// (two-character operators are matched first, so '==' beats a lone '<'/'>').
[[nodiscard]] inline auto consume_cmp_op(Parser& p) -> std::optional<Condition::Op> {
    p.skip_space();
    if (p.pos + 1 < p.s.size()) {
        std::string_view two = p.s.substr(p.pos, 2);
        if (two == "==") { p.pos += 2; return Condition::Op::Eq; }
        if (two == "!=") { p.pos += 2; return Condition::Op::Ne; }
        if (two == "<=") { p.pos += 2; return Condition::Op::Le; }
        if (two == ">=") { p.pos += 2; return Condition::Op::Ge; }
    }
    char c = p.peek();
    if (c == '<') { ++p.pos; return Condition::Op::Lt; }
    if (c == '>') { ++p.pos; return Condition::Op::Gt; }
    return std::nullopt;
}

// comparison = expr cmp-op expr | '!' comparison | '(' boolean ')' | True | False
// '!' is prefix at the comparison level: `!a == b` is Not(Eq(a, b)) — the
// comparison inside binds tighter than the negation (WL precedence). The
// postfix factorial '!' (primary level) is untouched. Both sides are full
// arithmetic expressions (Parser::expr — additions, products, powers);
// the parse() entry point is a separate path and never sees the
// comparison level, so arithmetic input there still rejects '==' as
// trailing characters.
//
// '(' disambiguation: the group may be BOOLEAN — `(x == 1 || x == 2)` — or
// ARITHMETIC — `(x + 1) == 2`. The boolean reading is tried first: if the
// inner parse_boolean ends exactly at the closing paren, the group is a
// nested boolean and is returned as-is. Otherwise the cursor is rewound
// and the arithmetic primary handles the '(' group as usual (its expr then
// continues into the comparison operator that follows).
[[nodiscard]] inline auto parse_comparison(Parser& p) -> std::unique_ptr<Condition> {
    p.skip_space();
    if (!p.eof() && p.peek() == '!') {
        ++p.pos;
        auto inner = parse_comparison(p);
        return Condition::not_c(std::move(inner));
    }
    if (!p.eof() && p.peek() == '(') {
        const std::size_t save = p.pos;
        try {
            ++p.pos;                                    // consume '('
            auto inner = parse_boolean(p);
            p.skip_space();
            if (!p.eof() && p.peek() == ')') {
                ++p.pos;
                return inner;
            }
        } catch (const std::exception&) {
            // not a boolean group — fall through to the arithmetic reading
        }
        p.pos = save;
    }
    auto e = p.expr();
    if (auto cmp = consume_cmp_op(p)) {
        auto rhs = p.expr();
        return Condition::atom(*cmp, std::move(e), std::move(rhs));
    }
    // No comparison operator: only the True / False keywords are allowed in
    // boolean context (parsed as Variable nodes by the arithmetic level).
    if (e->op == Expr::Op::Variable) {
        if (e->name == "True") return Condition::true_c();
        if (e->name == "False") return Condition::false_c();
    }
    throw std::runtime_error{
        "expected a comparison operator (==, !=, <, <=, >, >=) at position "
        + std::to_string(p.pos)};
}

// Flatten two connectives of kind k into one (a && b && c → ONE And node
// with three children, no nesting), matching the NNF shape the solver
// consumes. The children vector is built by hand — a vector of unique_ptrs
// cannot be list-initialized (move-only elements).
[[nodiscard]] inline auto combine(Condition::Op k,
                                  std::unique_ptr<Condition> a,
                                  std::unique_ptr<Condition> b)
    -> std::unique_ptr<Condition> {
    std::vector<std::unique_ptr<Condition>> cs;
    cs.push_back(std::move(a));
    cs.push_back(std::move(b));
    return Condition::connective(k, std::move(cs));
}

// and = comparison ('&&' comparison)*
[[nodiscard]] inline auto parse_and(Parser& p) -> std::unique_ptr<Condition> {
    auto left = parse_comparison(p);
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '&' && p.s[p.pos + 1] == '&') {
            p.pos += 2;
            auto right = parse_comparison(p);
            left = combine(Condition::Op::And, std::move(left), std::move(right));
        } else {
            return left;
        }
    }
}

// boolean = and ('||' and)* — flattened the same way.
[[nodiscard]] inline auto parse_boolean(Parser& p) -> std::unique_ptr<Condition> {
    auto left = parse_and(p);
    while (true) {
        p.skip_space();
        if (p.pos + 1 < p.s.size() && p.s[p.pos] == '|' && p.s[p.pos + 1] == '|') {
            p.pos += 2;
            auto right = parse_and(p);
            left = combine(Condition::Op::Or, std::move(left), std::move(right));
        } else {
            return left;
        }
    }
}

}  // namespace parser
}  // namespace detail

// ── Public API ─────────────────────────────────────────────────────────────────

// Parse a boolean condition (comparisons combined with && / || / !).
// Arithmetic sub-expressions use the same grammar as parse(); the optional
// variable set has the same call-vs-product meaning. Examples:
//   "x^2 + 2 y^3 == 3681 && x > 0 && y > 0"
//   "x > 1 || x < -1"
//   "!x == 3"            → Not(Eq(x, 3))
//   "True", "False"      → boolean constants
[[nodiscard]] inline auto parse_condition(std::string_view s,
                                         std::set<std::string> variables = default_variable_names())
    -> std::unique_ptr<Condition> {
    detail::parser::Parser p{s, std::move(variables)};
    auto result = detail::parser::parse_boolean(p);
    p.skip_space();
    if (!p.eof())
        throw std::runtime_error{"trailing characters at position " + std::to_string(p.pos)};
    return result;
}

} // namespace algebra
