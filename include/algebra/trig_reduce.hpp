#pragma once
// ── TrigReduce — fixed trig relation table, reducing direction ──────────────
// Pure one-pass bottom-up rewrite (no domain machinery, no budgets, no
// trailing simplify): only the pre-defined relations of the table in
// trig.hpp fire; every other node is left untouched. Each rewrite is an
// identity on the original tree's domain (e.g. tan u · cos u = sin u where
// tan is defined); a lone tan(x) stays tan(x) (TR-08).
#include <algebra/expr.hpp>
#include <algebra/matching.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace algebra::detail::trig_rewrite {

// Flatten nested Mul into a leaf-factor list (Add has its own twin below).
inline auto collect_mul_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_mul_factors(*n.lhs, out);
        collect_mul_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

inline auto collect_add_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Add && n.lhs && n.rhs) {
        collect_add_factors(*n.lhs, out);
        collect_add_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

inline auto is_number(const Expr& e, std::int64_t v) -> bool {
    return e.op == Expr::Op::Number && e.num == NumValue{v};
}

// f is Apply(name, [arg])? Captures the single argument in `arg`.
inline auto is_apply(const Expr& f, const char* name, const Expr** arg) -> bool {
    if (f.op != Expr::Op::Apply || f.name != name || f.args.size() != 1) return false;
    *arg = f.args[0].get();
    return true;
}

// f is base²? Captures the base in `base`.
inline auto is_sq(const Expr& f, const Expr** base) -> bool {
    if (f.op != Expr::Op::Pow || !f.lhs || !f.rhs) return false;
    if (!is_number(*f.rhs, 2)) return false;
    *base = f.lhs.get();
    return true;
}

// Build 2·u, folding a numeric prefix: 2·(k·w) → (2k)·w — so the table's
// sin(2u) target prints sin(6x) for u = 3x (TR-02), not sin(2 * (3x)).
inline auto two_of(const Expr& u) -> std::unique_ptr<Expr> {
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

// (6) 2·tan(u) / (1 + tan(u)²) → sin(2u)          (TR-01, TR-02, TR-09)
inline auto reduce_tan_double(std::unique_ptr<Expr>& n) -> bool {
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
    std::vector<std::unique_ptr<E>> a;
    a.push_back(two_of(*u));
    n = E::apply("sin", std::move(a));
    return true;
}

// (5) 1 / (1 + tan(u)²) → cos(u)²                      (TR-07)
inline auto reduce_pyth_den(std::unique_ptr<Expr>& n) -> bool {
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
    std::vector<std::unique_ptr<E>> a;
    a.push_back(v->clone());
    n = E::pow(E::apply("cos", std::move(a)), E::number(NumValue{std::int64_t{2}}));
    return true;
}

// (7) tan(u)·cos(u) → sin(u)                             (TR-06)
inline auto reduce_tan_cancel(std::unique_ptr<Expr>& n) -> bool {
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
    std::vector<std::unique_ptr<E>> a;
    a.push_back(u->clone());
    n = E::apply("sin", std::move(a));
    return true;
}

// (1) sin(u)² + cos(u)² → 1                               (TR-03)
inline auto reduce_pyth_add(std::unique_ptr<Expr>& n) -> bool {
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
                && base->args.size() == 1) {
                if (base->name == "sin") { if (u) return false; u = base->args[0].get(); continue; }
                if (base->name == "cos") { if (v) return false; v = base->args[0].get(); continue; }
            }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    n = E::number(NumValue{std::int64_t{1}});
    return true;
}

// (2)/(3) 2·sin(u)·cos(u) → sin(2u);  sin(u)·cos(u) → sin(2u)/2
//                                                (TR-04, TR-05)
inline auto reduce_das_mul(std::unique_ptr<Expr>& n) -> bool {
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
        if (f->op == E::Op::Apply && f->args.size() == 1) {
            if (f->name == "sin") { if (u) return false; u = f->args[0].get(); continue; }
            if (f->name == "cos") { if (v) return false; v = f->args[0].get(); continue; }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    std::vector<std::unique_ptr<E>> a;
    a.push_back(two_of(*u));
    auto das = E::apply("sin", std::move(a));
    if (has_two) {
        n = std::move(das);
    } else {
        n = E::div(std::move(das), E::number(NumValue{std::int64_t{2}}));
    }
    return true;
}

// (4) cos(u)² − sin(u)² → cos(2u);  sin(u)² − cos(u)² → −cos(2u)   (TR-10)
inline auto reduce_dad_sub(std::unique_ptr<Expr>& n) -> bool {
    using E = Expr;
    if (n->op != E::Op::Sub || !n->lhs || !n->rhs) return false;
    auto match_sq = [](const E& f, const char* name, const E** out) -> bool {
        const E* base = nullptr;
        if (!is_sq(f, &base)) return false;
        if (base->op != E::Op::Apply || base->name != name || base->args.size() != 1)
            return false;
        *out = base->args[0].get();
        return true;
    };
    const E* u = nullptr;
    const E* v = nullptr;
    bool lhs_cos = match_sq(*n->lhs, "cos", &u);
    bool lhs_sin = match_sq(*n->lhs, "sin", &u);
    if (!lhs_cos && !lhs_sin) return false;
    if (lhs_cos) {
        if (!match_sq(*n->rhs, "sin", &v)) return false;
    } else {
        if (!match_sq(*n->rhs, "cos", &v)) return false;
    }
    if (!structurally_equal(*u, *v)) return false;
    std::vector<std::unique_ptr<E>> a;
    a.push_back(two_of(*u));
    auto das = E::apply("cos", std::move(a));
    n = lhs_cos ? std::move(das) : E::neg(std::move(das));
    return true;
}

}  // namespace algebra::detail::trig_rewrite

namespace algebra {

// One bottom-up pass of the fixed table (trig.hpp). Outputs never re-match
// a table rule, so a single pass is a fixed point of the table.
[[nodiscard]] inline auto trig_reduce(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
    namespace T = detail::trig_rewrite;
    std::function<void(std::unique_ptr<Expr>&)> rec =
        [&](std::unique_ptr<Expr>& n) {
            if (n->lhs) rec(n->lhs);
            if (n->rhs) rec(n->rhs);
            for (auto& a : n->args) rec(a);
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
