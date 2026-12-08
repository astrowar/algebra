// ── Definitions for <algebra/rewrite/replace.hpp> (compiled once, not per TU) ──
// Root application (replace) and top-down tree application (replace_all).
#include <algebra/rewrite/replace.hpp>

#include <algebra/expr/expr_cons.hpp>

#include <functional>
#include <memory>
#include <optional>

namespace algebra {

namespace {

// Try `rules`, in list order, against one node. Returns the instantiated
// replacement of the first rule that matches, or nullopt. Budget exhaustion
// is recorded on `out` (stop = ResourceLimit) and ends the search.
auto try_rules(const Expr& node, const std::vector<Rule>& rules,
               const ReplaceOptions& opts, RewriteResult& out)
    -> std::optional<UExpr> {
    for (const auto& rule : rules) {
        ++out.usage.rules_tried;
        if (out.usage.rules_fired >= opts.max_rule_firings) {
            out.stop = RewriteStop::ResourceLimit;
            return std::nullopt;
        }
        auto m = match(node, rule.pattern.compiled_tree(),
                       rule.pattern.internal_names());
        if (!m.matched) continue;
        ++out.usage.rules_fired;
        out.changed = true;
        // The replacement is not re-tested in this pass.
        return rule.replacement.instantiate(m);
    }
    return std::nullopt;
}

auto rebuild(const Expr& n, std::function<UExpr(const Expr&)> rec) -> UExpr {
    // Leaves clone verbatim.
    if (n.op == Expr::Op::Number || n.op == Expr::Op::Variable)
        return n.clone();
    auto e = std::make_unique<Expr>();
    e->op   = n.op;
    e->num()  = n.num();
    e->name() = n.name();
    if (n.lhs) e->lhs = rec(*n.lhs);
    if (n.rhs) e->rhs = rec(*n.rhs);
    for (const auto& a : n.args()) e->args().push_back(rec(*a));
    return e;
}

} // namespace

auto replace(UExpr e, const Rule& rule) -> RewriteResult {
    RewriteResult out;
    out.expression = std::move(e);
    ++out.usage.rules_tried;
    auto m = match(*out.expression, rule.pattern.compiled_tree(),
                   rule.pattern.internal_names());
    if (m.matched) {
        ++out.usage.rules_fired;
        out.changed = true;
        out.expression = rule.replacement.instantiate(m);
    }
    return out;
}

auto replace(UExpr e, const std::vector<Rule>& rules) -> RewriteResult {
    RewriteResult out;
    out.expression = std::move(e);
    ReplaceOptions opts;
    if (auto fired = try_rules(*out.expression, rules, opts, out))
        out.expression = std::move(*fired);
    return out;
}

auto replace_all(UExpr e, const Rule& rule) -> RewriteResult {
    RewriteResult out;
    std::function<UExpr(const Expr&)> rec = [&](const Expr& n) -> UExpr {
        ++out.usage.rules_tried;
        if (out.usage.rules_fired < ReplaceOptions{}.max_rule_firings) {
            auto m = match(n, rule.pattern.compiled_tree(),
                           rule.pattern.internal_names());
            if (m.matched) {
                ++out.usage.rules_fired;
                out.changed = true;
                return rule.replacement.instantiate(m);
            }
        } else {
            out.stop = RewriteStop::ResourceLimit;
        }
        return rebuild(n, rec);
    };
    // Build the result from the original tree; the input is never mutated.
    out.expression = rec(*e);
    if (out.stop != RewriteStop::ResourceLimit)
        out.stop = RewriteStop::SinglePass;
    return out;
}

auto replace_all(UExpr e, const std::vector<Rule>& rules,
                 const ReplaceOptions& opts) -> RewriteResult {
    RewriteResult out;
    std::function<UExpr(const Expr&)> rec = [&](const Expr& n) -> UExpr {
        // First approved rule at this position replaces the node; the
        // original children are not visited and the replacement is not
        // re-tested in this pass.
        if (auto fired = try_rules(n, rules, opts, out))
            return std::move(*fired);
        // No rule at this position: visit the original children in
        // structural order and rebuild; the parent is not re-tested here.
        return rebuild(n, rec);
    };
    out.expression = rec(*e);
    if (out.stop != RewriteStop::ResourceLimit)
        out.stop = RewriteStop::SinglePass;
    return out;
}

// ── ReplaceRepeated ───────────────────────────────────────────────────────────
// FixedPoint looping over replace_all. The shared budget (max_total_firings)
// bounds the cumulative work; a pass truncated by it is discarded and the last
// committed state returned as ResourceLimit. Equality between consecutive states
// is FixedPoint; equality with an earlier state is CycleDetected.
//
// State identity is decided by an ExprCons interning table: a state that
// interns to a committed state's canonical pointer is equal by construction
// (interning verifies with structurally_equal at insert time), so the
// fixed-point and cycle checks are pointer comparisons — O(1) per committed
// state instead of O(n) structural equality per state per pass. A hash
// refusal (nullptr, over the node budget) or a pointer mismatch degrades to
// the structural-equality confirmation: the verdict is never weakened, only
// the fast path is lost.
auto replace_repeated(UExpr e, const std::vector<Rule>& rules,
                     const RepeatedOptions& opts) -> RewriteResult {
    RewriteResult res;
    res.expression = std::move(e);
    res.stop = RewriteStop::SinglePass;
    if (opts.max_passes <= 0 || opts.max_total_firings <= 0)
        return res;   // degenerate budget: nothing may run

    // Committed states, in run order. seen[i] is the state at the start of
    // pass i; seen.back() is the immediate predecessor of the next pass.
    // canon[i] is its canonical ExprCons pointer, or nullptr when interning
    // refused (over budget) — those states fall back to structural equality.
    ExprCons cons;
    std::vector<UExpr> seen;
    std::vector<const Expr*> canon;
    seen.push_back(res.expression->clone());
    canon.push_back(cons.intern(*seen.back()));

    long long used = 0;
    for (int pass = 0; pass < opts.max_passes; ++pass) {
        int remaining = opts.max_total_firings - static_cast<int>(used);
        if (remaining <= 0) break;   // shared budget exhausted
        ReplaceOptions po{};
        po.max_rule_firings = remaining;
        auto step = replace_all(res.expression->clone(), rules, po);
        used += step.usage.rules_fired;   // charge the pass, even if discarded

        // A pass truncated by the budget is incomplete: discard it and return
        // the last committed state. This is a ResourceLimit, never a fixed point.
        if (step.stop == RewriteStop::ResourceLimit &&
            used >= opts.max_total_firings) {
            res.stop = RewriteStop::ResourceLimit;
            return res;   // res.expression is still the last committed state
        }

        auto new_state = std::move(step.expression);
        const Expr* np = cons.intern(*new_state);
        // Fixed point: the new state equals the immediate predecessor. Covers
        // both "no rule fired" and "a rule fired but produced an equal tree",
        // which must not consume further passes.
        if ((np && np == canon.back()) ||
            structurally_equal(*new_state, *seen.back())) {
            res.expression = std::move(new_state);
            res.stop = RewriteStop::FixedPoint;
            return res;
        }
        // Cycle: the new state equals a strictly earlier committed state.
        for (size_t i = 0; i + 1 < seen.size(); ++i)
            if ((np && np == canon[i]) ||
                structurally_equal(*new_state, *seen[i])) {
                res.expression = std::move(new_state);
                res.stop = RewriteStop::CycleDetected;
                return res;
            }
        // A genuinely new state: commit it and continue.
        res.expression = std::move(new_state);
        seen.push_back(res.expression->clone());
        canon.push_back(np);
    }
    // The pass bound was exhausted without a fixed point or cycle.
    res.stop = RewriteStop::ResourceLimit;
    return res;
}

auto replace_repeated(UExpr e, Rule rule,
                     const RepeatedOptions& opts) -> RewriteResult {
    std::vector<Rule> rules;
    rules.push_back(std::move(rule));
    return replace_repeated(std::move(e), rules, opts);
}

} // namespace algebra
