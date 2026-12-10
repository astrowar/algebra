// ── Definitions for <algebra/matching/matching_ac.hpp> (compiled once, not per TU) ──
#include <algebra/matching/matching_ac.hpp>

#include <algebra/manipulation/expand.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace algebra {

namespace {

auto count_nodes(const Expr& n) -> size_t {
    size_t c = 1;
    if (n.lhs) c += count_nodes(*n.lhs);
    if (n.rhs) c += count_nodes(*n.rhs);
    for (auto& a : n.args()) c += count_nodes(*a);
    return c;
}

auto is_ac_op(Expr::Op op) -> bool {
    return op == Expr::Op::Add || op == Expr::Op::Mul;
}

// Flatten a nested same-AC-op tree into its operand list. A child of a
// different op stays a single operand (a sub-product inside an Add).
auto flatten_ac(const Expr& n, Expr::Op op, std::vector<const Expr*>& out) -> void {
    if (n.op == op && n.lhs && n.rhs) {
        flatten_ac(*n.lhs, op, out);
        flatten_ac(*n.rhs, op, out);
    } else {
        out.push_back(&n);
    }
}

// Value of a metavariable group: one member → that member; otherwise a
// left-nested tree of that op over the members (in operand order).
auto group_value(const std::vector<const Expr*>& members, Expr::Op op) -> UExpr {
    using E = Expr;
    auto acc = members.front()->clone();
    for (size_t i = 1; i < members.size(); ++i) {
        auto c = members[i]->clone();
        acc = (op == E::Op::Add)
            ? E::add(std::move(acc), std::move(c))
            : E::mul(std::move(acc), std::move(c));
    }
    return acc;
}

// The mutually-recursive core (bag ⇄ operand ⇄ structure): each recursion
// step either descends one level of the tree or consumes a pattern
// operand, so termination follows the finite tree size.
auto ac_aware_equal(const Expr& a, const Expr& b) -> bool;
auto ac_aware_match(const Expr& e, const Expr& p,
                    const std::set<std::string>& pvars, Bindings& binds) -> bool;
auto ac_bag_match(const std::vector<const Expr*>& pats,
                  std::vector<const Expr*> targets, Expr::Op op,
                  const std::set<std::string>& pvars, Bindings& binds) -> bool;
auto operand_match(const Expr& t, const Expr& p,
                   const std::set<std::string>& pvars, Bindings& binds) -> bool;

// AC-aware equality (public as ac_equivalent): Add/Mul at ANY nesting
// depth compare as operand multisets (order-insensitive, elements compared
// recursively — (w+z) ≡ (z+w)); Sub, Div, Pow and Apply stay strictly
// positional (numerator≄denominator, base≄exponent, arg order kept);
// different ops are never equal. For metavariable-free trees this is pure
// syntax + AC commutativity/associativity — no 0/1 arithmetic.
auto ac_aware_equal(const Expr& a, const Expr& b) -> bool {
    using E = Expr;
    if (a.op != b.op) return false;
    if (a.op == E::Op::Number) return a.num() == b.num();
    if (a.op == E::Op::Variable) return a.name() == b.name();
    if (a.op == E::Op::Apply) {
        if (a.name() != b.name() || a.args().size() != b.args().size()) return false;
        for (std::size_t i = 0; i < a.args().size(); ++i)
            if (!ac_aware_equal(*a.args()[i], *b.args()[i])) return false;
        return true;
    }
    if (a.op == E::Op::Neg)
        return a.lhs && b.lhs && ac_aware_equal(*a.lhs, *b.lhs);
    if (is_ac_op(a.op)) {
        std::vector<const E*> fa, fb;
        flatten_ac(a, a.op, fa);
        flatten_ac(b, b.op, fb);
        if (fa.size() != fb.size()) return false;
        std::vector<bool> used(fb.size(), false);
        // The recursion carries its own copies; naming them the same as the
    // enclosing function's parameters hid which one a line referred to.
    auto rec = [&](auto&& self, size_t i) -> bool {
            if (i == fa.size()) return true;
            for (size_t j = 0; j < fb.size(); ++j) {
                if (used[j] || !ac_aware_equal(*fa[i], *fb[j])) continue;
                used[j] = true;
                if (self(self, i + 1)) return true;
                used[j] = false;
            }
            return false;
        };
        return rec(rec, 0);
    }
    // Sub / Div / Pow — pairwise, no operand swapping.
    return a.lhs && b.lhs && a.rhs && b.rhs &&
           ac_aware_equal(*a.lhs, *b.lhs) && ac_aware_equal(*a.rhs, *b.rhs);
}

// AC-aware structural matcher with a SHARED binding table: same AC op on
// both sides → bag matching (flatten both); same non-AC op → pairwise
// recursion; different ops → no match. Metavariables bind to a CLONE of
// the subtree; a re-occurrence must be AC-EQUIVALENT to the existing
// binding (u = x+1 stays consistent with 1+x), never structurally
// identical.
auto ac_aware_match(const Expr& e, const Expr& p,
                    const std::set<std::string>& pvars,
                    Bindings& binds_in) -> bool {
    using E = Expr;
    if (p.op == E::Op::Number)
        return e.op == E::Op::Number && e.num() == p.num();
    if (p.op == E::Op::Variable) {
        if (pvars.count(p.name())) {
            auto it = binds_in.find(p.name());
            if (it != binds_in.end())
                return ac_aware_equal(e, *it->second);
            binds_in[p.name()] = std::shared_ptr<const E>(e.clone().release());
            return true;
        }
        return e.op == E::Op::Variable && e.name() == p.name();
    }
    if (e.op != p.op) return false;
    if (is_ac_op(e.op)) {
        std::vector<const E*> po, to;
        flatten_ac(p, e.op, po);
        flatten_ac(e, e.op, to);
        return ac_bag_match(po, to, e.op, pvars, binds_in);
    }
    if (e.op == E::Op::Neg)
        return e.lhs && p.lhs &&
               ac_aware_match(*e.lhs, *p.lhs, pvars, binds_in);
    if (e.op == E::Op::Apply) {
        if (e.name() != p.name()) return false;
        if (e.args().size() != p.args().size()) return false;
        for (std::size_t i = 0; i < p.args().size(); ++i)
            if (!ac_aware_match(*e.args()[i], *p.args()[i], pvars, binds_in))
                return false;
        return true;
    }
    return e.lhs && p.lhs && e.rhs && p.rhs &&
           ac_aware_match(*e.lhs, *p.lhs, pvars, binds_in) &&
           ac_aware_match(*e.rhs, *p.rhs, pvars, binds_in);
}

// One operand vs one pattern operand: same AC op → recursive multiset
// match (both operands flatten; a compound literal operand (w+z) may
// consume a GROUP of target elements, PM-114/120); otherwise → AC-aware
// structural with shared bindings (covers the u in sin(u)/cos(u)).
auto operand_match(const Expr& t, const Expr& p,
                   const std::set<std::string>& pvars,
                   Bindings& binds_in) -> bool {
    using E = Expr;
    if (t.op == p.op && is_ac_op(t.op)) {
        std::vector<const E*> fp, ft;
        flatten_ac(p, p.op, fp);
        flatten_ac(t, t.op, ft);
        return ac_bag_match(fp, ft, t.op, pvars, binds_in);
    }
    return ac_aware_match(t, p, pvars, binds_in);
}

// Finite backtracking over the target-operand partition. Each pattern
// operand consumes a disjoint NONEMPTY group (no invented empty captures);
// the whole target bag must be covered. Metavariable operands bind to the
// group value; a re-occurrence must agree with the existing binding
// AC-aware (a+a vs x+y fails). Non-metavariable operands use operand_match
// and the binding snapshot is rolled back when the partition fails,
// keeping one consistent solution.
auto ac_bag_match(const std::vector<const Expr*>& pats,
                  std::vector<const Expr*> targets,
                  Expr::Op op,
                  const std::set<std::string>& pvars,
                  Bindings& binds) -> bool {
    // The recursion carries its own copies; naming them the same as the
    // enclosing function's parameters hid which one a line referred to.
    auto rec = [&](auto&& self,
                   std::vector<const Expr*> pats_in,
                   std::vector<const Expr*> targets_in,
                   Bindings& binds_in) -> bool {
        if (pats_in.empty()) return targets_in.empty();
        std::vector<const Expr*> pats_rest;
        pats_rest.insert(pats_rest.begin(), pats_in.begin() + 1, pats_in.end());
        const Expr* p = pats_in.front();
        if (p->op == Expr::Op::Variable && pvars.count(p->name())) {
            const uint32_t n = static_cast<uint32_t>(targets_in.size());
            if (n > 30) return false;  // finite: mask enumeration is bounded
            const std::string m = p->name();
            auto bound = binds_in.find(m);
            for (uint32_t mask = 1; mask < (1u << n); ++mask) {
                std::vector<const Expr*> grp;
                for (uint32_t i = 0; i < n; ++i)
                    if (mask & (1u << i)) grp.push_back(targets_in[i]);
                auto v = group_value(grp, op);
                if (bound != binds_in.end() && !ac_aware_equal(*v, *bound->second))
                    continue;
                Bindings b2 = binds_in;
                if (bound == binds_in.end())
                    b2[m] = std::shared_ptr<const Expr>(v.release());
                std::vector<const Expr*> rest_t;
                for (uint32_t i = 0; i < n; ++i)
                    if (!(mask & (1u << i))) rest_t.push_back(targets_in[i]);
                if (self(self, pats_rest, std::move(rest_t), b2)) {
                    binds_in = std::move(b2);
                    return true;
                }
            }
            return false;
        }
        for (size_t i = 0; i < targets_in.size(); ++i) {
            if (!operand_match(*targets_in[i], *p, pvars, binds_in)) continue;
            // operand_match may have bound metavariables inside the pattern
            // operand (the u in cos(u)); snapshot and roll back if the
            // remainder of the partition fails.
            Bindings saved = binds_in;
            std::vector<const Expr*> rest_t;
            for (size_t j = 0; j < targets_in.size(); ++j)
                if (j != i) rest_t.push_back(targets_in[j]);
            if (self(self, pats_rest, std::move(rest_t), binds_in)) return true;
            binds_in = std::move(saved);
        }
        return false;
    };
    return rec(rec, pats, targets, binds);
}

// Root dispatch:
//  - same AC op on both sides → bag matching over the flat operand
//    multisets;
//  - same non-AC root (Sub, Div, Pow, Apply, Neg) → the AC-aware structural
//    matcher (AC still honored inside nested Add/Mul positions: the base
//    of (3+2*x)^5 ~ (a*x+b)^n);
//  - different roots → the strict structural matcher. Cross-operator roots
//    NEVER match (no implicit operands, no distribution, no exponent
//    arithmetic): x*x*y ~ a*a+b is NO, x+x*y ~ a*b is NO.
auto ac_root_match(const Expr& e, const Expr& p,
                   const std::set<std::string>& pvars) -> MatchResult {
    MatchResult r;
    if (e.op == p.op && is_ac_op(e.op)) {
        std::vector<const Expr*> po, to;
        flatten_ac(p, e.op, po);
        flatten_ac(e, e.op, to);
        if (ac_bag_match(po, to, e.op, pvars, r.bindings)) {
            r.matched = true;
            r.outcome = MatchOutcome::Matched;
        }
    } else if (e.op == p.op) {
        Bindings binds;
        if (ac_aware_match(e, p, pvars, binds)) {
            r.matched = true;
            r.outcome = MatchOutcome::Matched;
            r.bindings = std::move(binds);
        }
    } else {
        r = match(e, p, pvars);   // cross-root: the structural verdict carries its own outcome
    }
    return r;
}

// Optional limited normalization: expand the target (product distribution),
// then enforce the node budget. `ok` distinguishes "within budget" from
// "exceeded" — match_ac turns an exceeded budget into MatchOutcome::LimitExceeded,
// never into a silent negative.
auto normalize_target(const Expr& expr, const AcMatchOptions& opts,
                      bool& ok) -> UExpr {
    UExpr target = expr.clone();
    if (opts.normalize == MatchNormalize::Expand) {
        target = expand(std::move(target));
        if (count_nodes(*target) > opts.max_nodes) { ok = false; return nullptr; }
    }
    ok = true;
    return target;
}

}  // namespace

auto match_ac(const Expr& expr, const Expr& pattern,
              const std::set<std::string>& pattern_vars,
              const AcMatchOptions& opts) -> MatchResult {
    bool within_budget = false;
    auto target = normalize_target(expr, opts, within_budget);
    if (!target) {
        // The budget ran out — INCONCLUSIVE, never a definitive NO_MATCH (§2.1).
        MatchResult r;
        r.outcome = MatchOutcome::LimitExceeded;
        r.reason  = "expansion exceeded max_nodes=" + std::to_string(opts.max_nodes);
        return r;
    }
    return ac_root_match(*target, pattern, pattern_vars);
}

auto find_matches_ac(const Expr& expr, const Expr& pattern,
                     const std::set<std::string>& pattern_vars,
                     const AcMatchOptions& opts) -> std::vector<AcMatchHit> {
    bool within_budget = false;
    auto target = normalize_target(expr, opts, within_budget);
    if (!target) return {};
    std::vector<AcMatchHit> hits;
    std::function<void(const Expr&)> walk = [&](const Expr& n) {
        if (auto r = ac_root_match(n, pattern, pattern_vars); r.matched)
            hits.push_back(AcMatchHit{UExpr{n.clone()}, std::move(r.bindings)});
        if (n.lhs) walk(*n.lhs);
        if (n.rhs) walk(*n.rhs);
        for (auto& a : n.args()) walk(*a);
    };
    walk(*target);
    return hits;
}

auto find_matches_ac_checked(const Expr& expr, const Expr& pattern,
                             const std::set<std::string>& pattern_vars,
                             const AcMatchOptions& opts) -> AcSearchResult {
    AcSearchResult res;
    bool within_budget = false;
    auto target = normalize_target(expr, opts, within_budget);
    if (!target) {
        res.outcome = MatchOutcome::LimitExceeded;
        res.reason  = "expansion exceeded max_nodes=" + std::to_string(opts.max_nodes);
        return res;
    }
    // The root-position verdict of match_ac rides in `outcome`; `hits` lists
    // EVERY position (root included). A decisive negative here is exhaustive.
    res.outcome = ac_root_match(*target, pattern, pattern_vars).outcome;
    std::function<void(const Expr&)> walk = [&](const Expr& n) {
        if (auto r = ac_root_match(n, pattern, pattern_vars); r.matched)
            res.hits.push_back(AcMatchHit{UExpr{n.clone()}, std::move(r.bindings)});
        if (n.lhs) walk(*n.lhs);
        if (n.rhs) walk(*n.rhs);
        for (auto& a : n.args()) walk(*a);
    };
    walk(*target);
    return res;
}

auto ac_equivalent(const Expr& a, const Expr& b) -> bool {
    return ac_aware_equal(a, b);
}

auto instantiate_bindings(const Expr& n, const Bindings& binds) -> UExpr {
    using E = Expr;
    switch (n.op) {
        case E::Op::Number:
            return E::number(n.num());
        case E::Op::Variable: {
            auto it = binds.find(n.name());
            if (it != binds.end()) return (*it->second).clone();
            return E::variable(n.name());
        }
        case E::Op::Neg:
            return E::neg(instantiate_bindings(*n.lhs, binds));
        case E::Op::Add:
            return E::add(instantiate_bindings(*n.lhs, binds),
                          instantiate_bindings(*n.rhs, binds));
        case E::Op::Sub:
            return E::sub(instantiate_bindings(*n.lhs, binds),
                          instantiate_bindings(*n.rhs, binds));
        case E::Op::Mul:
            return E::mul(instantiate_bindings(*n.lhs, binds),
                          instantiate_bindings(*n.rhs, binds));
        case E::Op::Div:
            return E::div(instantiate_bindings(*n.lhs, binds),
                          instantiate_bindings(*n.rhs, binds));
        case E::Op::Pow:
            return E::pow(instantiate_bindings(*n.lhs, binds),
                          instantiate_bindings(*n.rhs, binds));
        case E::Op::Apply: {
            std::vector<UExpr> args;
            for (auto& a : n.args())
                args.push_back(instantiate_bindings(*a, binds));
            return E::apply(n.name(), std::move(args));
        }
    }
    return n.clone();
}

}  // namespace algebra
