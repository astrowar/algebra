#pragma once
// ── Parser — boolean/condition levels (Phase 7, internal) ─────────────────────
// The top three grammar levels above arithmetic, producing Condition trees:
//   boolean    = and-chain ( '||' and-chain )*
//   and        = comparison ( '&&' comparison )*
//   comparison = '!' comparison | expr cmp-op expr | True | False
// Pulled in at the bottom of <algebra/parser.hpp>, by which time Parser is
// complete. The arithmetic levels (expr/term/unary/power/primary) are
// unchanged — a condition is just a boolean built over arithmetic exprs.
#include <algebra/condition/condition.hpp>
#include <algebra/expr/expr.hpp>

#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <string>

namespace algebra {
namespace detail {
namespace parser {

struct Parser;   // defined in <algebra/parser.hpp>, complete at this include point

[[nodiscard]] inline auto parse_boolean(Parser& p) -> std::optional<UCond>;
[[nodiscard]] inline auto parse_comparison(Parser& p) -> std::optional<UCond>;

// Consume a comparison operator at the cursor, advancing p.pos past it
// (two-character operators are matched first, so '==' beats a lone '<'/'>').
[[nodiscard]] auto consume_cmp_op(Parser& p) -> std::optional<Condition::Op>;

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
[[nodiscard]] auto parse_comparison(Parser& p) -> std::optional<UCond>;

// Flatten two connectives of kind k into one (a && b && c → ONE And node
// with three children, no nesting), matching the NNF shape the solver
// consumes. The children vector is built by hand — a vector of unique_ptrs
// cannot be list-initialized (move-only elements).
[[nodiscard]] auto combine(Condition::Op k,
                           UCond a,
                           UCond b)
    -> UCond;

// and = comparison ('&&' comparison)*
[[nodiscard]] auto parse_and(Parser& p) -> std::optional<UCond>;

// boolean = and ('||' and)* — flattened the same way.
[[nodiscard]] auto parse_boolean(Parser& p) -> std::optional<UCond>;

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
// Nesting is bounded by the same kMaxParseDepth guard as parse(). On failure
// returns nullptr and sets *err (never throws).
[[nodiscard]] auto parse_condition(std::string_view s,
                                         std::set<std::string> variables = default_variable_names(),
                                         int max_nesting = kMaxParseDepth,
                                         std::string* err = nullptr)
    -> UCond;

} // namespace algebra
