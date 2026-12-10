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

// ── Trail: one shared binding map with an undo log (M2-fix) ──────────────────
// The copy-per-candidate design could not work with continuations: downstream
// obligations observe the SHARED map while a candidate lives in a pending copy
// (over-match), and committing only after the chain closes hid earlier choices
// from later failures (under-match). Captures either ADD a key or verify an
// existing one without touching it, so an undo log of added keys is a complete
// rollback — every choice point marks, retries on failure, and leaves the trail
// intact only when the whole chain below succeeded.
struct Trail {
    Bindings& w;
    std::vector<std::string> added;
    explicit Trail(Bindings& m) : w(m) {}
    [[nodiscard]] auto mark() const -> std::size_t { return added.size(); }
    void rollback(std::size_t to) {
        while (added.size() > to) {
            w.erase(added.back());
            added.pop_back();
        }
    }
};

// Continuation-passing core: every matcher receives `after` — the pending
// obligations OUTSIDE the current node (remaining siblings of an Apply/Pow,
// …ultimately "done"). A bag whose later sibling constraint fails retries its
// next partition instead of committing the first that closed its own bag: that
// was PM-205/207/209/211/272 (`f(a+b,a)` shapes, ISSUES.md §2026-12-10).
using Cont = const std::function<bool()>&;

auto ac_aware_equal(const Expr& a, const Expr& b) -> bool;
auto ac_aware_match(const Expr& e, const Expr& p,
                    const std::set<std::string>& pvars, Trail& tr,
                    Cont after) -> bool;
auto ac_bag_match(const std::vector<const Expr*>& pats,
                  std::vector<const Expr*> targets, Expr::Op op,
                  const std::set<std::string>& pvars, Trail& tr,
                  Cont after) -> bool;
auto operand_match(const Expr& t, const Expr& p,
                   const std::set<std::string>& pvars, Trail& tr,
                   Cont after) -> bool;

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
// both sides → bag matching (flatten both); same non-AC op → positional chain
// (each child's continuation is its siblings, then what follows); different
// ops → no match. Metavariables bind to a CLONE of the subtree; re-occurrences
// must be AC-EQUIVALENT to the existing binding (x+1 ≡ 1+x).
auto ac_aware_match(const Expr& e, const Expr& p,
                    const std::set<std::string>& pvars, Trail& tr,
                    Cont after) -> bool {
    using E = Expr;
    if (p.op == E::Op::Number)
        return e.op == E::Op::Number && e.num() == p.num() && after();
    if (p.op == E::Op::Variable) {
        if (pvars.count(p.name())) {
            auto it = tr.w.find(p.name());
            if (it != tr.w.end())
                return ac_aware_equal(e, *it->second) && after();
            tr.w[p.name()] = std::shared_ptr<const E>(e.clone().release());
            tr.added.push_back(p.name());
            return after();
        }
        return e.op == E::Op::Variable && e.name() == p.name() && after();
    }
    if (e.op != p.op) return false;
    if (is_ac_op(e.op)) {
        std::vector<const E*> po, to;
        flatten_ac(p, e.op, po);
        flatten_ac(e, e.op, to);
        return ac_bag_match(po, to, e.op, pvars, tr, after);
    }
    if (e.op == E::Op::Neg)
        return e.lhs && p.lhs &&
               ac_aware_match(*e.lhs, *p.lhs, pvars, tr, after);
    if (e.op == E::Op::Apply) {
        if (e.name() != p.name()) return false;
        if (e.args().size() != p.args().size()) return false;
        // Positional args become a CHAIN of obligations: arg i's continuation
        // is "arg i+1, then whatever came after this Apply" — a failure in any
        // later argument rolls the earlier bags back to their next partition.
        std::function<bool()> chain = after;
        for (std::size_t i = e.args().size(); i-- > 0;) {
            const std::size_t k = i;
            std::function<bool()> next = std::move(chain);
            chain = [&, k, next]() -> bool {
                return ac_aware_match(*e.args()[k], *p.args()[k], pvars, tr,
                                      next);
            };
        }
        return chain();
    }
    if (!e.lhs || !p.lhs || !e.rhs || !p.rhs) return false;
    // Binary non-AC (Sub/Div/Pow): ONE obligation chain — the lhs completes
    // into "match the rhs, then whatever follows". (The earlier two-step form
    // ran the outer continuation right after the lhs, BEFORE the rhs was even
    // matched: guards saw candidates with unbound rhs captures.)
    std::function<bool()> rhs_chain =
        [&e, &p, &pvars, &tr, after]() -> bool {
            return ac_aware_match(*e.rhs, *p.rhs, pvars, tr, after);
        };
    return ac_aware_match(*e.lhs, *p.lhs, pvars, tr, rhs_chain);
}

// One operand vs one pattern operand: same AC op → recursive multiset match;
// otherwise → the AC-aware structural chain (covers the u in sin(u)/cos(u)).
auto operand_match(const Expr& t, const Expr& p,
                   const std::set<std::string>& pvars, Trail& tr,
                   Cont after) -> bool {
    using E = Expr;
    if (t.op == p.op && is_ac_op(t.op)) {
        std::vector<const E*> fp, ft;
        flatten_ac(p, p.op, fp);
        flatten_ac(t, t.op, ft);
        return ac_bag_match(fp, ft, t.op, pvars, tr, after);
    }
    return ac_aware_match(t, p, pvars, tr, after);
}

// Finite backtracking over the target-operand partition with TRAIL + CONTINUATION:
// each pattern operand consumes a disjoint NONEMPTY group (no invented empty
// captures); the whole target bag must be covered; when coverage completes,
// `after` runs the obligations outside this bag and THEIR failure gives this
// level its next candidate (the M2-fix crossing). Metavariable operands bind
// the group value; a re-occurrence must agree AC-aware with the existing
// binding. Every trial marks the trail and rolls back on failure.
auto ac_bag_match(const std::vector<const Expr*>& pats,
                  std::vector<const Expr*> targets, Expr::Op op,
                  const std::set<std::string>& pvars, Trail& tr,
                  Cont after) -> bool {
    auto rec = [&](auto&& self,
                   std::vector<const Expr*> pats_in,
                   std::vector<const Expr*> targets_in) -> bool {
        if (pats_in.empty())
            // Covered? Hand control to the obligations OUTSIDE this bag; their
            // failure returns false HERE so the candidates below get their turn.
            return targets_in.empty() ? after() : false;
        std::vector<const Expr*> pats_rest;
        pats_rest.insert(pats_rest.begin(), pats_in.begin() + 1, pats_in.end());
        const Expr* p = pats_in.front();
        if (p->op == Expr::Op::Variable && pvars.count(p->name())) {
            const uint32_t n = static_cast<uint32_t>(targets_in.size());
            if (n > 30) return false;   // finite: mask enumeration is bounded
            const std::string m = p->name();
            for (uint32_t mask = 1; mask < (1u << n); ++mask) {
                const std::size_t mk = tr.mark();
                std::vector<const Expr*> grp;
                for (uint32_t i = 0; i < n; ++i)
                    if (mask & (1u << i)) grp.push_back(targets_in[i]);
                auto v = group_value(grp, op);
                auto bound = tr.w.find(m);
                if (bound != tr.w.end()) {
                    if (!ac_aware_equal(*v, *bound->second)) {
                        tr.rollback(mk);
                        continue;
                    }
                    // Existing binding agrees: consume the remainder unbound.
                } else {
                    tr.w[m] = std::shared_ptr<const Expr>(v.release());
                    tr.added.push_back(m);
                }
                std::vector<const Expr*> rest_t;
                for (uint32_t i = 0; i < n; ++i)
                    if (!(mask & (1u << i))) rest_t.push_back(targets_in[i]);
                if (self(self, pats_rest, std::move(rest_t))) return true;
                tr.rollback(mk);
            }
            return false;
        }
        for (size_t i = 0; i < targets_in.size(); ++i) {
            const std::size_t mk = tr.mark();
            std::vector<const Expr*> rest_t;
            for (size_t j = 0; j < targets_in.size(); ++j)
                if (j != i) rest_t.push_back(targets_in[j]);
            auto cont = [&]() -> bool {
                return self(self, pats_rest, rest_t);
            };
            if (operand_match(*targets_in[i], *p, pvars, tr, cont))
                return true;
            tr.rollback(mk);
        }
        return false;
    };
    return rec(rec, pats, targets);
}// Root dispatch:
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
    // Top of every chain: once the tree is consumed, the match succeeds; the
    // trail commits into r.bindings exactly as the matcher's shared map does.
    const std::function<bool()> done = [] { return true; };
    Trail tr{r.bindings};
    if (e.op == p.op && is_ac_op(e.op)) {
        std::vector<const Expr*> po, to;
        flatten_ac(p, e.op, po);
        flatten_ac(e, e.op, to);
        if (ac_bag_match(po, to, e.op, pvars, tr, done)) {
            r.matched = true;
            r.outcome = MatchOutcome::Matched;
        }
    } else if (e.op == p.op) {
        if (ac_aware_match(e, p, pvars, tr, done)) {
            r.matched = true;
            r.outcome = MatchOutcome::Matched;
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

// Guarded AC match (S11/§2.1): the guard runs ONLY on complete candidates, and
// a rejection re-enters the backtracking — the next partition gets its turn.
// An UNKNOWN branch is remembered (`saw_undecided`) but never accepted; a
// budget stop stays a limit, never a negative (§2.1 carried from M1).
auto match_ac_guarded(const Expr& expr, const Expr& pattern,
                      const std::set<std::string>& pattern_vars,
                      const MatchGuard& guard,
                      const AcMatchOptions& opts) -> GuardedMatchResult {
    GuardedMatchResult res;
    bool within_budget = false;
    auto target = normalize_target(expr, opts, within_budget);
    if (!target) {
        res.limit_exceeded = true;
        res.reason = "expansion exceeded max_nodes=" + std::to_string(opts.max_nodes);
        return res;
    }
    Bindings final_bindings;
    Trail tr{final_bindings};
    bool saw_undecided = false;
    const std::function<bool()> done = [&]() -> bool {
        ++res.candidates;
        const auto v = guard(final_bindings);
        if (v == GuardVerdict::True) return true;
        if (v == GuardVerdict::Unknown) saw_undecided = true;
        return false;   // reject → the search continues with the next candidate
    };
    bool hit = false;
    if (target->op == pattern.op && is_ac_op(target->op)) {
        std::vector<const Expr*> po, to;
        flatten_ac(pattern, target->op, po);
        flatten_ac(*target, target->op, to);
        hit = ac_bag_match(po, to, target->op, pattern_vars, tr, done);
    } else if (target->op == pattern.op) {
        hit = ac_aware_match(*target, pattern, pattern_vars, tr, done);
    } else {
        // Cross-root: the structural matcher has no trail of its own yet (the
        // guarded enumeration rides the AC core); one candidate, honestly gated.
        auto sm = match(*target, pattern, pattern_vars);
        if (sm.matched) {
            const auto v = guard(sm.bindings);
            res.matched       = v == GuardVerdict::True;
            res.saw_undecided = v == GuardVerdict::Unknown;
            res.candidates    = 1;
            res.bindings      = std::move(sm.bindings);
            if (!res.matched)
                res.reason = res.saw_undecided ? "candidate left the guard Unknown"
                                               : "candidate refuted by the guard";
        }
        return res;
    }
    res.saw_undecided = saw_undecided;
    if (hit) {
        res.matched  = true;
        res.bindings = std::move(final_bindings);
    } else {
        res.reason = res.candidates == 0
            ? "no candidate matched structurally"
            : (saw_undecided ? std::to_string(res.candidates) +
                               " candidate(s) evaluated; some branches stayed Unknown"
                             : std::to_string(res.candidates) +
                               " candidate(s) evaluated; all refuted");
    }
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
