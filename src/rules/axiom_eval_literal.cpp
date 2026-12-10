// ── Axiom evaluation — the literal recurrence evaluator (6a) ─────────────────
// Node-driven unfolding of f(k) for a LITERAL Int k ≥ 0 (plan §4 recorte): each
// step compiles one axiom's lhs on demand, matches, gates on the instantiated
// domain, instantiates the rhs and descends into nested calls under one budget.
// Every non-Value outcome is an honest report with a reason; exceeding a limit
// is never a mathematical claim (same policy as every bounded pipeline).
#include <algebra/rules/axiom_eval_detail.hpp>

#include <algebra/simplify/simplify.hpp>   // only for short_print-free reasons? no — N() fold instead
#include <algorithm>
#include <set>
#include <utility>

namespace algebra {
namespace detail {
namespace axeval {

// Replaces every f-call nested inside `node` by its evaluated value (in place).
// A nested refusal propagates WHOLE: a partially unfolded product is not a
// value, and fabricating one is exactly what this module refuses to do.
auto unfold_calls(EvalCtx& ctx, UExpr& node, int depth) -> AxiomEvalResult {
    AxiomEvalResult done;
    done.status = AxiomEvalStatus::Value;
    if (!node) return done;
    if (node->op == Expr::Op::Apply && node->name() == ctx.fa->name
        && node->args().size() == 1) {
        auto sub = eval_call(ctx, *node, depth);
        if (sub.status != AxiomEvalStatus::Value) return sub;
        node = std::move(sub.value);
        return done;
    }
    auto walk = [&](UExpr& child) {
        auto r = unfold_calls(ctx, child, depth);
        if (r.status != AxiomEvalStatus::Value) done = std::move(r);
    };
    switch (node->op) {
        case Expr::Op::Neg:                              walk(node->lhs); break;
        case Expr::Op::Add: case Expr::Op::Sub:
        case Expr::Op::Mul: case Expr::Op::Div:
        case Expr::Op::Pow:                             walk(node->lhs); walk(node->rhs); break;
        case Expr::Op::Apply:
            for (auto& a : node->args()) walk(a);
            break;
        case Expr::Op::Number: case Expr::Op::Variable: break;
    }
    return done;
}

auto eval_call(EvalCtx& ctx, const Expr& call, int depth) -> AxiomEvalResult {
    AxiomEvalResult res;
    if (depth > ctx.budget.max_depth) {
        res.status = AxiomEvalStatus::ResourceLimit;
        res.reason = "unfold depth exhausted at level " + std::to_string(depth);
        return res;
    }
    // Scope check first (the 6a recorte): only LITERAL Int ≥ 0 unfolds. The
    // argument is folded VALUE-wise, not just syntactically: an instantiation
    // produces Sub(5,1)-style trees that must still count as the literal 4.
    auto av = call.args().empty() ? std::nullopt : num_of(*call.args()[0]);
    auto k  = av ? av->as_int() : std::nullopt;
    if (!av || !k || *k < 0) {
        res.status = AxiomEvalStatus::OutOfDomain;
        res.reason = ctx.fa->name + "(" + call.print() +
                     "): outside literal scope (Int >= 0) — refused, tree untouched";
        return res;
    }
    if (ctx.fires >= ctx.budget.max_fires) {
        res.status = AxiomEvalStatus::ResourceLimit;
        res.reason = "firing budget exhausted (" + std::to_string(ctx.budget.max_fires) + ")";
        return res;
    }

    // Canonical literal argument: every later instantiation sees folded leaves.
    auto target = app1(ctx.fa->name, Expr::number_int(*k));

    bool saw_match     = false;
    UExpr candidate;
    std::string refuse_reason;
    for (const auto& a : ctx.fa->axioms) {
        auto fv  = a.lhs->free_variables();   // ONE vector: begin/end must pair
        std::set<std::string> metas(fv.begin(), fv.end());
        Pattern pat(a.lhs->clone(), metas);
        auto m = match(*target, pat.compiled_tree(), pat.internal_names());
        if (!m.matched) continue;
        saw_match = true;
        if (eval_tri(*a.domain, pat.user_bindings(m)) != Tri::True) {
            // False AND Unknown refuse to fire — see the gate's contract.
            if (refuse_reason.empty())
                refuse_reason = "axiom " + a.id + " domain not satisfied for "
                              + target->print();
            continue;
        }
        ++ctx.fires;
        ctx.fired_ids.push_back(a.id);
        candidate = Replacement(a.rhs->clone(), metas, pat).instantiate(m);
        break;
    }
    res.fires = ctx.fires;
    if (!candidate) {
        res.status = saw_match ? AxiomEvalStatus::OutOfDomain : AxiomEvalStatus::NoAxiom;
        res.reason = saw_match ? refuse_reason
                               : ("no axiom of " + ctx.fa->name + " matches " + target->print());
        return res;
    }

    // Unfold nested f-calls under the same budget (recursive descent).
    auto inner = unfold_calls(ctx, candidate, depth + 1);
    if (inner.status != AxiomEvalStatus::Value) {
        inner.fires = ctx.fires;
        return inner;
    }

    // Final fold: closed exact arithmetic (Int while it fits, Rational promotion;
    // overflow poisons honestly — ResourceLimit is about budget, Overflow about range).
    auto v = N(*candidate);
    if (!v.ok()) {
        res.status = AxiomEvalStatus::Overflow;
        res.reason = "closed arithmetic poisoned (overflow/domain) at " + candidate->short_print();
        return res;
    }
    res.status = AxiomEvalStatus::Value;
    res.value  = Expr::number(v);
    res.fires  = ctx.fires;
    return res;
}

} // namespace axeval
} // namespace detail
} // namespace algebra

namespace algebra {

auto eval_recurrence(const FunctionAxioms& fa, const Expr& arg,
                     const AxiomEvalBudget& budget) -> AxiomEvalResult {
    using namespace detail::axeval;
    EvalCtx ctx;
    ctx.fa     = &fa;
    ctx.budget = budget;
    // House normalization: non-positive fields mean "library default" (PolyLimits).
    if (ctx.budget.max_fires <= 0) ctx.budget.max_fires = 1024;
    if (ctx.budget.max_depth <= 0) ctx.budget.max_depth = 200;
    ctx.budget.max_depth = std::min(ctx.budget.max_depth, kMaxTransformDepth);

    auto call = app1(fa.name, arg.clone());
    auto res  = eval_call(ctx, *call, 0);
    res.fires = ctx.fires;
    res.used  = ctx.fired_ids;   // provenance for premiss consumers (Batch C)
    return res;
}

} // namespace algebra