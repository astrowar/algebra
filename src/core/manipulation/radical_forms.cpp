// ── Radical forms: sqrtdenest + radsimp equivalents (see the header) ─────────
// Both identities close in exact Rational arithmetic, so every emitted tree is
// correct by construction — there is no sampling, no floating point, and no
// fabricated answer: unsupported shapes decline (empty stream / unchanged
// input plus a reason). Shared pieces stay local to this TU; the library pays
// no new surface beyond the two documented entry points.

#include <algebra/manipulation/radical_forms.hpp>

#include <algebra/funclib/funclib.hpp>

#include <algebra/expr/expr_eval.hpp>  // detail::expr::isqrt
#include <algebra/numeric/num_value.hpp>

#include <utility>

namespace algebra {
namespace fl = algebra::funclib;
namespace {

using E = Expr;
using detail::expr::isqrt;

// One decomposition x == a + c·sqrt(n) with a, c, n exact rationals
// (c signed — it carries the ± of the source term — and n >= 0).
struct Split {
    Rational a{0};
    Rational c{0};
    Rational n{0};
};

// Exact rational content of a Number node, or nullopt for variables, Real,
// complex or poisoned values — the transformation class is exact-only.
auto exact_rat(const Expr& node) -> std::optional<Rational> {
    if (node.op != E::Op::Number) return std::nullopt;
    const auto& v = node.num();
    if (v.bad || (v.kind != NumValue::Kind::Int && v.kind != NumValue::Kind::Rational))
        return std::nullopt;
    auto r = v.to_rational();
    return r.ok() ? std::optional<Rational>{r} : std::nullopt;
}

// Perfect rational square root via the library's checked integer isqrt on both
// components; nullopt for negatives and non-perfect squares (honest refusal).
auto rat_sqrt(Rational r) -> std::optional<Rational> {
    if (!(r >= Rational{0})) return std::nullopt;
    auto sn = isqrt(r.numerator());
    auto sd = isqrt(r.denominator());
    if (!sn || !sd || *sd == 0) return std::nullopt;
    return Rational{*sn, *sd};
}

// c·sqrt(n) in either Mul operand order, or a bare sqrt(n). Returns the split
// with a = 0; the caller fills in the constant term.
auto surd_term(const Expr& t) -> std::optional<Split> {
    const Expr* radicand = nullptr;
    const Expr* coeff    = nullptr;
    const auto is_surd = [](const Expr& u) {
        return u.op == E::Op::Apply && fl::kind_of(u.sym_id()) == fl::Kind::Sqrt && u.args().size() == 1;
    };
    if (is_surd(t)) {
        radicand = t.args()[0].get();
    } else if (t.op == E::Op::Mul && t.lhs && t.rhs) {
        if (is_surd(*t.rhs) && t.lhs->op == E::Op::Number) {
            radicand = t.rhs->args()[0].get();
            coeff    = t.lhs.get();
        } else if (is_surd(*t.lhs) && t.rhs->op == E::Op::Number) {
            radicand = t.lhs->args()[0].get();
            coeff    = t.rhs.get();
        } else {
            return std::nullopt;
        }
    } else {
        return std::nullopt;
    }
    auto n = exact_rat(*radicand);
    if (!n || *n < Rational{0}) return std::nullopt;
    Split s{Rational{0}, Rational{1}, *n};
    if (coeff) {
        auto cv = exact_rat(*coeff);
        if (!cv) return std::nullopt;
        s.c = *cv;
    }
    if (s.c == Rational{0}) return std::nullopt;
    return s;
}

// Fold a chain of Neg wrappers into the sign multiplier: strips Negs so the
// caller sees (value, signed value) with x == left + right holding exactly.
auto strip_neg(const Expr& t, Rational sgn) -> std::pair<const Expr*, Rational> {
    const Expr* cur = &t;
    Rational    s   = sgn;
    while (cur->op == E::Op::Neg && cur->lhs) {
        cur = cur->lhs.get();
        s   = -s;
    }
    return {cur, s};
}

// Decompose an additive expression into a constant plus one signed surd term.
// Accepts Add/Sub/Neg combinations of {Number, c·sqrt(n), sqrt(n)} only;
// anything richer (two distinct radicals, symbolic content) declines.
auto split_const_plus_surd(const Expr& x) -> std::optional<Split> {
    if (x.op == E::Op::Neg && x.lhs) {
        auto inner = split_const_plus_surd(*x.lhs);
        if (!inner) return std::nullopt;
        inner->a = -inner->a;
        inner->c = -inner->c;
        return inner;
    }
    if (x.op == E::Op::Add || x.op == E::Op::Sub) {
        if (!x.lhs || !x.rhs) return std::nullopt;
        const Rational sgn     = (x.op == E::Op::Sub) ? Rational{-1} : Rational{1};
        auto [lp, ls]          = strip_neg(*x.lhs, Rational{1});
        auto [rp, rs]          = strip_neg(*x.rhs, sgn);
        if (auto a = exact_rat(*lp)) {           // const + surd
            if (auto t = surd_term(*rp)) {
                t->a = *a;
                t->c = rs * t->c;
                return t;
            }
        }
        if (auto a = exact_rat(*rp)) {           // surd + const
            if (auto t = surd_term(*lp)) {
                t->a = *a;                       // already signed by strip_neg
                t->c = ls * t->c;
                return t;
            }
        }
        return std::nullopt;
    }
    if (auto a = exact_rat(x)) return Split{*a, Rational{0}, Rational{0}};
    return surd_term(x);
}

// sqrt(r) with perfect-square folding (sqrt(4) -> 2), numbers built through
// the standard factory so downstream passes treat them as native.
auto mk_root(Rational r) -> UExpr {
    if (auto s = rat_sqrt(r)) return E::number_rational(*s);
    std::vector<UExpr> a;
    a.push_back(E::number_rational(r));
    return E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a));
}

} // namespace

auto denest_sqrt(const Expr& e) -> lazy::generator<UExpr> {
    if (expr_too_deep(e)) co_return;                                 // house depth contract
    if (e.op != E::Op::Apply || fl::kind_of(e.sym_id()) != fl::Kind::Sqrt || e.args().size() != 1)
        co_return;
    auto sp = split_const_plus_surd(*e.args()[0]);
    if (!sp || sp->c == Rational{0}) co_return;
    // sqrt(a ± sqrt(B)) = sqrt(p) ± sqrt(q)  iff  p+q = a, 4pq = B  have
    // non-negative rational roots: disc = a^2 - B must be a perfect square.
    const Rational B    = sp->c * sp->c * sp->n;                   // (c·sqrt(n))^2
    auto          r     = rat_sqrt(sp->a * sp->a - B);             // refuses negatives
    if (!r) co_return;
    const Rational p    = (sp->a + *r) / Rational{2};
    const Rational q    = (sp->a - *r) / Rational{2};              // p >= q since r >= 0
    if (p < Rational{0} || q < Rational{0}) co_return;             // real non-negative roots only
    auto sq_p = mk_root(p);
    auto sq_q = mk_root(q);
    UExpr cand;
    if (q == Rational{0}) {
        cand = std::move(sq_p);                                    // ± 0 drops out
    } else if (p == Rational{0}) {
        cand = (sp->c >= Rational{0}) ? std::move(sq_q) : E::neg(std::move(sq_q));
    } else {
        // sign(c) picks the cross term: (+) gives a + sqrt(B), (−) a − sqrt(B).
        cand = (sp->c >= Rational{0}) ? E::add(std::move(sq_p), std::move(sq_q))
                            : E::sub(std::move(sq_p), std::move(sq_q));
    }
    co_yield std::move(cand);
}

auto rationalize_denominator(const Expr& e, std::string* err) -> UExpr {
    auto refuse = [&](const char* why) -> UExpr {
        if (err) *err = why;
        return e.clone();
    };
    if (expr_too_deep(e)) return refuse("depth limit");
    if (e.op != E::Op::Div || !e.lhs || !e.rhs)
        return refuse("rationalize_denominator: input is not a fraction");

    auto sp = split_const_plus_surd(*e.rhs);
    if (!sp || sp->c == Rational{0})
        return refuse("rationalize_denominator: denominator has no recognised surd");

    const auto& m       = *e.lhs;
    std::vector<UExpr> rad_args;
    rad_args.push_back(E::number_rational(sp->n));
    auto sqrt_n = E::apply(fl::name_of(fl::Kind::Sqrt), std::move(rad_args));

    if (sp->a == Rational{0}) {
        // Pure surd denominator c·sqrt(n): multiply through by sqrt(n) itself.
        auto num = E::mul(m.clone(), std::move(sqrt_n));
        return E::div(std::move(num), E::number_rational(sp->c * sp->n));
    }

    // Norm identity: (a + c√n)(a − c√n) = a^2 − c^2·n, exact in Rational.
    const Rational norm = sp->a * sp->a - sp->c * sp->c * sp->n;
    if (norm == Rational{0})
        return refuse("rationalize_denominator: zero-norm denominator (conjugate cancels)");

    // m·(a − c√n) over the rational norm; the surd stays in the numerator.
    auto t1 = E::mul(m.clone(), E::number_rational(sp->a));
    auto t2 = E::mul(E::mul(m.clone(), E::number_rational(sp->c)), std::move(sqrt_n));
    return E::div(E::sub(std::move(t1), std::move(t2)), E::number_rational(norm));
}

} // namespace algebra