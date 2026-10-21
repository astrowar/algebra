// ── Definitions for <algebra/rewrite/replace.hpp> (compiled once, not per TU) ──
// Root application (replace) and top-down tree application (replace_all).
#include <algebra/rewrite/replace.hpp>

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
    e->num  = n.num;
    e->name = n.name;
    if (n.lhs) e->lhs = rec(*n.lhs);
    if (n.rhs) e->rhs = rec(*n.rhs);
    for (const auto& a : n.args) e->args.push_back(rec(*a));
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

} // namespace algebra
