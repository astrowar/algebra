// ── Definitions for <algebra/trig_reduce.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/trig/trig_reduce.hpp>
#include <algebra/matching/matching.hpp>

#include <functional>
#include <memory>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::trig_rewrite {
namespace fl = algebra::funclib;


auto reduce_pyth_add(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Add) return false;
    std::vector<const E*> factors;
    collect_add_factors(*n, factors);
    const E* u = nullptr;
    const E* v = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Pow && f->lhs && f->rhs) {
            const E* base = nullptr;
            if (is_sq(*f, &base) && base->op == E::Op::Apply
                && base->args().size() == 1) {
                if (fl::kind_of(base->sym_id()) == fl::Kind::Sin) { if (u) return false; u = base->args()[0].get(); continue; }
                if (fl::kind_of(base->sym_id()) == fl::Kind::Cos) { if (v) return false; v = base->args()[0].get(); continue; }
            }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    n = E::number(NumValue{std::int64_t{1}});
    return true;
}

auto reduce_das_mul(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_mul_factors(*n, factors);
    bool has_two = false;
    const E* u = nullptr;
    const E* v = nullptr;
    for (const E* f : factors) {
        if (is_number(*f, 1)) continue;
        if (is_number(*f, 2)) { if (has_two) return false; has_two = true; continue; }
        if (f->op == E::Op::Apply && f->args().size() == 1) {
            if (fl::kind_of(f->sym_id()) == fl::Kind::Sin) { if (u) return false; u = f->args()[0].get(); continue; }
            if (fl::kind_of(f->sym_id()) == fl::Kind::Cos) { if (v) return false; v = f->args()[0].get(); continue; }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    std::vector<UExpr> a;
    a.push_back(two_of(*u));
    auto das = E::apply(fl::name_of(fl::Kind::Sin), std::move(a));
    if (has_two) {
        n = std::move(das);
    } else {
        n = E::div(std::move(das), E::number(NumValue{std::int64_t{2}}));
    }
    return true;
}

auto reduce_dad_sub(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Sub || !n->lhs || !n->rhs) return false;
    auto match_sq = [](const E& f, std::string_view name, const E** out) -> bool {
        const E* base = nullptr;
        if (!is_sq(f, &base)) return false;
        if (base->op != E::Op::Apply || !name_eq(base->name(), name) || base->args().size() != 1)
            return false;
        *out = base->args()[0].get();
        return true;
    };
    const E* u = nullptr;
    const E* v = nullptr;
    bool lhs_cos = match_sq(*n->lhs, fl::name_of(fl::Kind::Cos), &u);
    bool lhs_sin = match_sq(*n->lhs, fl::name_of(fl::Kind::Sin), &u);
    if (!lhs_cos && !lhs_sin) return false;
    if (lhs_cos) {
        if (!match_sq(*n->rhs, fl::name_of(fl::Kind::Sin), &v)) return false;
    } else {
        if (!match_sq(*n->rhs, fl::name_of(fl::Kind::Cos), &v)) return false;
    }
    if (!structurally_equal(*u, *v)) return false;
    std::vector<UExpr> a;
    a.push_back(two_of(*u));
    auto das = E::apply(fl::name_of(fl::Kind::Cos), std::move(a));
    n = lhs_cos ? std::move(das) : E::neg(std::move(das));
    return true;
}
}  // namespace algebra::detail::trig_rewrite

namespace algebra {

[[nodiscard]] auto trig_reduce(UExpr e) -> UExpr {
    namespace T = detail::trig_rewrite;
    std::function<void(UExpr&)> rec =
        [&](UExpr& n) {
            if (n->lhs) rec(n->lhs);
            if (n->rhs) rec(n->rhs);
            for (auto& a : n->args()) rec(a);
            if (n->op == Expr::Op::Div) {
                if (T::reduce_tan_double(n) || T::reduce_pyth_den(n)) return;
            }
            if (n->op == Expr::Op::Mul) {
                if (T::reduce_tan_cancel(n) || T::reduce_das_mul(n)) return;
            }
            if (n->op == Expr::Op::Add && T::reduce_pyth_add(n)) return;
            if (n->op == Expr::Op::Sub && T::reduce_dad_sub(n)) return;
        };
    rec(e);
    return e;
}
}  // namespace algebra
