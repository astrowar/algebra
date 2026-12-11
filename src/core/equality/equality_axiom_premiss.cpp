// ── Equality engine — axiom premiss folding (Batch C) ────────────────────────
// The context's declared FunctionAxioms act as PREMISSSES: every literal call
// f(knot) in either tree is folded through the recurrence evaluator BEFORE the
// tiers run, and the fired ids ride into the trace. This is deliberately narrow:
// only LITERAL integer arguments fold (the 6a recorte), symbolic calls stay
// untouched so the pipeline answers them with an honest Unknown, and a bundle
// whose evaluation refuses (out of domain, budget, overflow) leaves its call
// alone — a refusal here never becomes a verdict claim.
#include "core/equality/equality_detail.hpp"

#include <algebra/rules/axiom_eval.hpp>

#include <string>
#include <utility>

namespace algebra::detail::equality {
namespace {

// One tree pass: replace every applicable f-call in place. Returns the ids that
// fired; a non-Value evaluation (any status but Value) leaves the node alone.
auto fold_side(const FunctionAxioms& fa, UExpr& node, std::string& note) -> void {
    if (!node) return;
    // Candidate f-call? Evaluate first, descend second — an evaluated call is
    // replaced wholesale (its nested knots folded inside eval_recurrence).
    if (node->op == Expr::Op::Apply && name_eq(node->name(), fa.name)
        && node->args().size() == 1) {
        auto res = eval_recurrence(fa, *node->args()[0]);
        if (res.status == AxiomEvalStatus::Value && res.value) {
            // The note names WHAT fired: the call's argument, printed as itself.
            // Printing the argument subtree is what this used to fake with
            // `print().substr(name.size() + 1)` — slicing TEXT to recover structure,
            // which is exactly the decision-on-substring the P4 rule forbids (and it
            // silently breaks whenever the printer's spacing changes).
            note += fa.name + "(" + node->args()[0]->print() + ")";
            for (const auto& id : res.used) note += "," + id;
            note += "; ";
            node = std::move(res.value);
            return;
        }
    }
    if (node->lhs) fold_side(fa, node->lhs, note);
    if (node->rhs) fold_side(fa, node->rhs, note);
    for (auto& a : node->args()) fold_side(fa, a, note);
}

} // namespace

auto apply_axiom_premisses(const Expr& a, const Expr& b,
                           const EqualityContext& ctx) -> AxiomPremissResult {
    AxiomPremissResult out;
    out.left  = a.clone();
    out.right = b.clone();
    for (const auto& fa : ctx.axioms) {
        fold_side(fa, out.left, out.note);
        fold_side(fa, out.right, out.note);
    }
    out.changed = !out.note.empty();
    return out;
}

} // namespace algebra::detail::equality