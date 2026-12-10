// ── Axiom evaluation — symbolic expansion + derived quotients (Batch B) ──────
// The two SYMBOLIC derivations: expand_recurrence peels f(...) outward through
// the first structurally matching axiom for a bounded number of firings (the
// symbol never disappears; steps exhausted leaves an honest partial reduction),
// and derive_shift_quotient compiles the unit quotient f(t+1)/f(t) → q(t) from
// a recurrence-shaped axiom WITH its derived NonZero guard reported to the
// consumer (cancel_checked style — a premise, never silently assumed).
#include <algebra/rules/axiom_eval_detail.hpp>

#include <algebra/simplify/simplify.hpp>
#include <algorithm>
#include <set>
#include <utility>

namespace algebra {
namespace {

// One outermost-first symbolic firing: expands the FIRST applicable f(...) found
// scanning root-before-children, so expand(f(x), steps) peels the outer layers.
auto expand_once(const FunctionAxioms& fa, UExpr& node) -> bool {
    if (!node) return false;
    if (node->op == Expr::Op::Apply && node->name() == fa.name
        && node->args().size() == 1) {
        for (const auto& a : fa.axioms) {
            auto fv  = a.lhs->free_variables();   // ONE vector: begin/end must pair
            std::set<std::string> metas(fv.begin(), fv.end());
            auto pat = Pattern(a.lhs->clone(), metas);
            auto m   = match(*node, pat.compiled_tree(), pat.internal_names());
            if (!m.matched) continue;
            node = simplify(Replacement(a.rhs->clone(), metas, pat).instantiate(m));
            return true;
        }
        return false;
    }
    if (node->lhs && expand_once(fa, node->lhs)) return true;
    if (node->rhs && expand_once(fa, node->rhs)) return true;
    for (auto& a : node->args())
        if (expand_once(fa, a)) return true;
    return false;
}

} // namespace

auto expand_recurrence(const FunctionAxioms& fa, const Expr& e, int steps) -> UExpr {
    auto out = e.clone();
    if (steps < 1) steps = 1;
    steps = std::min(steps, kMaxAxiomExpandSteps);
    for (int i = 0; i < steps; ++i)
        if (!expand_once(fa, out)) break;
    return out;
}

auto derive_shift_quotient(const FunctionAxioms& fa) -> std::optional<ShiftQuotient> {
    using detail::axeval::app1;
    // Functional shape: lhs = f(v) with ONE free variable v (the recurrence's
    // quantified argument). Knot axioms (closed lhs) cannot be shifted.
    const Axiom* src = nullptr;
    std::string v;
    for (const auto& a : fa.axioms) {
        if (!a.lhs || a.lhs->op != Expr::Op::Apply || a.lhs->name() != fa.name
            || a.lhs->args().size() != 1
            || a.lhs->args()[0]->op != Expr::Op::Variable)
            continue;
        src = &a;
        v   = a.lhs->args()[0]->name();
        break;
    }
    if (!src) return std::nullopt;

    auto var_v   = [&] { return Expr::variable(v); };
    auto call_v  = [&] { return app1(fa.name, var_v()); };
    auto call_v1 = [&] {
        return app1(fa.name, Expr::add(var_v(), Expr::number_int(1)));
    };

    // Shift the axiom: instantiate it at v := t+1 and reduce.
    std::set<std::string> metas{v};
    auto pat = Pattern(src->lhs->clone(), metas);
    auto m   = match(*call_v1(), pat.compiled_tree(), pat.internal_names());
    if (!m.matched) return std::nullopt;
    auto shifted = simplify(Replacement(src->rhs->clone(), metas, pat).instantiate(m));
    // The shift must yield q·f(t): the SAME call f(t) carried as a factor.
    UExpr q;
    if (shifted && shifted->op == Expr::Op::Mul) {
        if (shifted->rhs && structurally_equal(*shifted->rhs, *call_v()))
            q = shifted->lhs->clone();
        else if (shifted->lhs && structurally_equal(*shifted->lhs, *call_v()))
            q = shifted->rhs->clone();
    }
    if (!q) return std::nullopt;

    ShiftQuotient sq;
    auto rule = make_rule(Expr::div(call_v1(), call_v()), {v}, std::move(q), {v},
                          "axiom:" + src->id + ":quotient");
    if (!rule) return std::nullopt;
    sq.rule     = std::move(*rule);
    sq.guard    = DomainGuard(GuardKind::NonZero, call_v());
    sq.axiom_id = src->id;
    return sq;
}

} // namespace algebra