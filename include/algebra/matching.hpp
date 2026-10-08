#pragma once
#include <algebra/expr.hpp>
#include <map>
#include <memory>
#include <set>
#include <string>

namespace algebra {

// ── Structural equality ───────────────────────────────────────────────────────

template <Numeric N>
[[nodiscard]] auto structurally_equal(const Expr<N>& a, const Expr<N>& b) -> bool {
    using E = Expr<N>;
    if (a.op != b.op) return false;
    switch (a.op) {
        case E::Op::Number:   return a.value == b.value;
        case E::Op::Variable: return a.name == b.name;
        case E::Op::Neg:
            return a.lhs && b.lhs && structurally_equal(*a.lhs, *b.lhs);
        case E::Op::Apply:
            if (a.name != b.name) return false;
            if (a.args.size() != b.args.size()) return false;
            for (std::size_t i = 0; i < a.args.size(); ++i)
                if (!structurally_equal(*a.args[i], *b.args[i])) return false;
            return true;
        default:
            return a.lhs && b.lhs && a.rhs && b.rhs &&
                   structurally_equal(*a.lhs, *b.lhs) &&
                   structurally_equal(*a.rhs, *b.rhs);
    }
}

// ── Pattern Matching ──────────────────────────────────────────────────────────
// Structural pattern matching with metavariables.
//
// A metavariable is a variable name listed in `pattern_vars`. During matching,
// metavariables bind to sub-expressions; all other variables must match literally.
//
// Example:
//   expr   = (x+1)^2        →  Pow(Add(x,1), 2)
//   pattern = a^2           →  Pow(a, 2)
//   pattern_vars = {"a"}
//   → matched: a = (x+1)
//
//   expr   = (x+3)(x-4)     →  Mul(Add(x,3), Sub(x,4))
//   pattern = (x+a)*(x-a)   →  Mul(Add(x,a), Sub(x,a))
//   pattern_vars = {"a"}
//   → not matched (a would need to be both 3 and 4)

template <Numeric N>
using Bindings = std::map<std::string, std::shared_ptr<const Expr<N>>>;

template <Numeric N>
struct MatchResult {
    bool        matched  = false;
    Bindings<N> bindings;
};

template <Numeric N>
[[nodiscard]] auto match(
    const Expr<N>& expr,
    const Expr<N>& pattern,
    const std::set<std::string>& pattern_vars
) -> MatchResult<N> {
    using E = Expr<N>;
    Bindings<N> binds;

    auto rec = [&](auto&& self, const E& e, const E& p) -> bool {
        // Numbers must match exactly
        if (p.op == E::Op::Number)
            return e.op == E::Op::Number && e.value == p.value;

        // Variables: metavariables bind, object variables match literally
        if (p.op == E::Op::Variable) {
            if (pattern_vars.count(p.name)) {
                auto it = binds.find(p.name);
                if (it != binds.end())
                    return structurally_equal(e, *it->second);
                binds[p.name] = std::shared_ptr<const E>(e.clone().release());
                return true;
            }
            return e.op == E::Op::Variable && e.name == p.name;
        }

        // Operators must match
        if (e.op != p.op) return false;

        // Unary
        if (p.op == E::Op::Neg)
            return e.lhs && p.lhs && self(self, *e.lhs, *p.lhs);

        // Function application: names must match, then args
        if (p.op == E::Op::Apply) {
            if (e.name != p.name) return false;
            if (e.args.size() != p.args.size()) return false;
            for (std::size_t i = 0; i < p.args.size(); ++i)
                if (!self(self, *e.args[i], *p.args[i])) return false;
            return true;
        }

        // Binary
        return e.lhs && p.lhs && e.rhs && p.rhs &&
               self(self, *e.lhs, *p.lhs) &&
               self(self, *e.rhs, *p.rhs);
    };

    MatchResult<N> result;
    result.matched = rec(rec, expr, pattern);
    if (result.matched)
        result.bindings = std::move(binds);
    return result;
}

// Convenience: boolean check without extracting bindings.
template <Numeric N>
[[nodiscard]] auto matches(
    const Expr<N>& expr,
    const Expr<N>& pattern,
    const std::set<std::string>& pattern_vars
) -> bool {
    return match(expr, pattern, pattern_vars).matched;
}

} // namespace algebra
