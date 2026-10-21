// ── Definitions for <algebra/trig_reduce.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/trig/trig_reduce.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace algebra::detail::trig_rewrite {

auto collect_mul_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_mul_factors(*n.lhs, out);
        collect_mul_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

auto collect_add_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Add && n.lhs && n.rhs) {
        collect_add_factors(*n.lhs, out);
        collect_add_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

auto is_number(const Expr& e, std::int64_t v) -> bool {
    return e.op == Expr::Op::Number && e.num == NumValue{v};
}

auto is_apply(const Expr& f, const char* name, const Expr** arg) -> bool {
    if (f.op != Expr::Op::Apply || f.name != name || f.args.size() != 1) return false;
    *arg = f.args[0].get();
    return true;
}

auto is_sq(const Expr& f, const Expr** base) -> bool {
    if (f.op != Expr::Op::Pow || !f.lhs || !f.rhs) return false;
    if (!is_number(*f.rhs, 2)) return false;
    *base = f.lhs.get();
    return true;
}

auto two_of(const Expr& u) -> UExpr {
    using E = Expr;
    if (u.op == E::Op::Mul && u.lhs && u.rhs) {
        if (u.lhs->op == E::Op::Number)
            return E::mul(E::number(u.lhs->num * NumValue{std::int64_t{2}}),
                          u.rhs->clone());
        if (u.rhs->op == E::Op::Number)
            return E::mul(u.lhs->clone(),
                          E::number(u.rhs->num * NumValue{std::int64_t{2}}));
    }
    return E::mul(E::number(NumValue{std::int64_t{2}}), u.clone());
}

auto reduce_tan_double(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    std::vector<const E*> numf;
    collect_mul_factors(*n->lhs, numf);
    const E* two = nullptr;
    const E* u = nullptr;
    for (const E* f : numf) {
        if (is_number(*f, 1)) continue;
        if (is_number(*f, 2)) { if (two) return false; two = f; continue; }
        if (f->op == E::Op::Apply && f->name == "tan" && f->args.size() == 1) {
            if (u) return false;
            u = f->args[0].get();
            continue;
        }
        return false;
    }
    if (!two || !u) return false;
    if (n->rhs->op != E::Op::Add) return false;
    std::vector<const E*> denf;
    collect_add_factors(*n->rhs, denf);
    const E* one = nullptr;
    const E* v = nullptr;
    for (const E* f : denf) {
        if (is_number(*f, 1)) { if (one) return false; one = f; continue; }
        if (f->op == E::Op::Pow && f->lhs && f->rhs) {
            const E* base = nullptr;
            if (is_sq(*f, &base) && base->op == E::Op::Apply
                && base->name == "tan" && base->args.size() == 1) {
                if (v) return false;
                v = base->args[0].get();
                continue;
            }
        }
        return false;
    }
    if (!one || !v) return false;
    if (!structurally_equal(*u, *v)) return false;
    std::vector<UExpr> a;
    a.push_back(two_of(*u));
    n = E::apply("sin", std::move(a));
    return true;
}

auto reduce_pyth_den(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    if (!is_number(*n->lhs, 1) || n->rhs->op != E::Op::Add) return false;
    std::vector<const E*> denf;
    collect_add_factors(*n->rhs, denf);
    const E* one = nullptr;
    const E* v = nullptr;
    for (const E* f : denf) {
        if (is_number(*f, 1)) { if (one) return false; one = f; continue; }
        if (f->op == E::Op::Pow && f->lhs && f->rhs) {
            const E* base = nullptr;
            if (is_sq(*f, &base) && base->op == E::Op::Apply
                && base->name == "tan" && base->args.size() == 1) {
                if (v) return false;
                v = base->args[0].get();
                continue;
            }
        }
        return false;
    }
    if (!one || !v) return false;
    std::vector<UExpr> a;
    a.push_back(v->clone());
    n = E::pow(E::apply("cos", std::move(a)), E::number(NumValue{std::int64_t{2}}));
    return true;
}

auto reduce_tan_cancel(UExpr& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_mul_factors(*n, factors);
    const E* u = nullptr;
    const E* v = nullptr;
    for (const E* f : factors) {
        if (is_number(*f, 1)) continue;
        if (f->op == E::Op::Apply && f->args.size() == 1) {
            if (f->name == "tan") { if (u) return false; u = f->args[0].get(); continue; }
            if (f->name == "cos") { if (v) return false; v = f->args[0].get(); continue; }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    std::vector<UExpr> a;
    a.push_back(u->clone());
    n = E::apply("sin", std::move(a));
    return true;
}
}  // namespace algebra::detail::trig_rewrite
