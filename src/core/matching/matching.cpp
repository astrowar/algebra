// ── Definitions for <algebra/matching.hpp> (compiled once, not per TU)────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/matching/matching.hpp>

#include <map>
#include <memory>
#include <set>
#include <string>

namespace algebra {

auto structurally_equal(const Expr& a, const Expr& b) -> bool {
    using E = Expr;
    if (a.op != b.op) return false;
    switch (a.op) {
        case E::Op::Number:   return a.num() == b.num();
        // Both leaves ARE Variables here: compare the SYMBOL IDs the registry handed
        // out — one integer test, no decode, no memcmp (CORE_TEXT_INVENTORY.md §4).
        case E::Op::Variable: return a.sym_id() == b.sym_id();
        case E::Op::Neg:
            return a.lhs && b.lhs && structurally_equal(*a.lhs, *b.lhs);
        case E::Op::Apply:
            if (a.sym_id() != b.sym_id()) return false;   // same f? by identity
            if (a.args().size() != b.args().size()) return false;
            for (std::size_t i = 0; i < a.args().size(); ++i)
                if (!structurally_equal(*a.args()[i], *b.args()[i])) return false;
            return true;
        default:
            return a.lhs && b.lhs && a.rhs && b.rhs &&
                   structurally_equal(*a.lhs, *b.lhs) &&
                   structurally_equal(*a.rhs, *b.rhs);
    }
}

auto match(
    const Expr& expr,
    const Expr& pattern,
    const std::set<SymbolId>& pattern_vars
) -> MatchResult {
    using E = Expr;
    Bindings binds;

    auto rec = [&](auto&& self, const E& e, const E& p) -> bool {
        // Numbers must match exactly
        if (p.op == E::Op::Number)
            return e.op == E::Op::Number && e.num() == p.num();

        // Variables: metavariables bind, object variables match literally
        if (p.op == E::Op::Variable) {
            if (pattern_vars.count(p.sym_id())) {
                auto it = binds.find(p.sym_id());
                if (it != binds.end())
                    return structurally_equal(e, *it->second);
                binds[p.sym_id()] = std::shared_ptr<const E>(e.clone().release());
                return true;
            }
            // An OBJECT variable must literally be this variable: identity, not text.
            return e.op == E::Op::Variable && e.sym_id() == p.sym_id();
        }

        // Operators must match
        if (e.op != p.op) return false;

        // Unary
        if (p.op == E::Op::Neg)
            return e.lhs && p.lhs && self(self, *e.lhs, *p.lhs);

        // Function application: names must match, then args
        if (p.op == E::Op::Apply) {
            if (e.sym_id() != p.sym_id()) return false;
            if (e.args().size() != p.args().size()) return false;
            for (std::size_t i = 0; i < p.args().size(); ++i)
                if (!self(self, *e.args()[i], *p.args()[i])) return false;
            return true;
        }

        // Binary
        return e.lhs && p.lhs && e.rhs && p.rhs &&
               self(self, *e.lhs, *p.lhs) &&
               self(self, *e.rhs, *p.rhs);
    };

    MatchResult result;
    result.matched = rec(rec, expr, pattern);
    if (result.matched) {
        result.bindings = std::move(binds);
        result.outcome  = MatchOutcome::Matched;
    }
    // The structural matcher has no budget: a negative here is exhaustive —
    // NoMatch, never LimitExceeded.
    return result;
}

auto matches(
    const Expr& expr,
    const Expr& pattern,
    const std::set<SymbolId>& pattern_vars
) -> bool {
    return match(expr, pattern, pattern_vars).matched;
}
}  // namespace algebra
