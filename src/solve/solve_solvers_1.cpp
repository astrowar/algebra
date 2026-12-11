// ── Definitions for <algebra/solve_solvers.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/core/text_sink.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/expr/expr_eval.hpp>
#include <algebra/solve/solve_solvers.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::solve {
namespace fl = algebra::funclib;


auto all_numeric(const std::vector<UExpr>& coeffs) -> bool {
    for (const auto& c : coeffs)
        if (c->op != Expr::Op::Number) return false;
    return true;
}

auto solve_linear(UExpr a, UExpr b)
    -> SolveResult {
    auto x = algebra::simplify(Expr::div(Expr::neg(std::move(b)), std::move(a)));
    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(x->print());
    r.expr_roots.push_back(std::move(x));
    r.method = SolveMethod::Linear;
    return r;
}

auto solve_quadratic(UExpr a, UExpr b,
                     UExpr c) -> SolveResult {
    // Numeric fast-path: all coefficients are simple Number leaves.
    if (a->op == Expr::Op::Number && b->op == Expr::Op::Number
        && c->op == Expr::Op::Number) {
        return solve_quadratic_numeric(a->num(), b->num(), c->num());
    }

    // Symbolic path: x = (-b ± sqrt(b² - 4ac)) / (2a)
    auto a_clone = a->clone();
    auto b_clone = b->clone();
    auto c_clone = c->clone();

    auto b_sq = Expr::mul(std::move(b_clone), b->clone());
    auto ac = Expr::mul(std::move(a_clone), std::move(c_clone));
    auto four_ac = Expr::mul(Expr::number_int(4), std::move(ac));
    auto disc = Expr::sub(std::move(b_sq), std::move(four_ac));
    std::vector<UExpr> sqrt_args;
    sqrt_args.push_back(std::move(disc));
    auto sqrt_disc = Expr::apply(fl::name_of(fl::Kind::Sqrt), std::move(sqrt_args));

    auto neg_b = Expr::neg(b->clone());
    auto sqrt_disc_clone = sqrt_disc->clone();
    auto two_a = Expr::mul(Expr::number_int(2), a->clone());
    auto x1 = Expr::div(Expr::add(std::move(neg_b), std::move(sqrt_disc)), std::move(two_a));

    auto neg_b2 = Expr::neg(b->clone());
    auto two_a2 = Expr::mul(Expr::number_int(2), a->clone());
    auto x2 = Expr::div(Expr::sub(std::move(neg_b2), std::move(sqrt_disc_clone)), std::move(two_a2));

    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(x1->print());
    r.roots.push_back(x2->print());
    r.expr_roots.push_back(algebra::simplify(std::move(x1)));
    r.expr_roots.push_back(algebra::simplify(std::move(x2)));
    r.method = SolveMethod::QuadraticSymbolic;
    return r;
}

auto solve_quadratic_numeric(NumValue a, NumValue b, NumValue c) -> SolveResult {
    if (a == NumValue{std::int64_t{0}}) {
        // Degenerate (a == 0): not a quadratic. Reported, not thrown.
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = SolveMethod::DegenerateQuadratic;
        return r;
    }

    const NumValue disc = b * b - NumValue{std::int64_t{4}} * a * c;

    // Real coefficients → floating-point path.
    if (a.is_real() || b.is_real() || c.is_real() || disc.is_real()) {
        double da = a.to_real(), db = b.to_real(), dc = c.to_real();
        double d = db * db - 4.0 * da * dc;
        SolveResult r;
        r.method = SolveMethod::Quadratic;
        if (d < 0) {
            r.status = SolveStatus::None;
            r.roots.push_back("no real roots");
            return r;
        }
        double sd = std::sqrt(d);
        double x1 = (-db + sd) / (2.0 * da);
        double x2 = (-db - sd) / (2.0 * da);
        char t1[48], t2[48];
        (void)detail::text::format_real(x1, 12, t1, sizeof t1);   // NUL-terminated buffer is the contract
        (void)detail::text::format_real(x2, 12, t2, sizeof t2);
        r.status = SolveStatus::Finite;
        r.expr_roots.push_back(Expr::number(NumValue{x1}));
        r.roots.push_back(t1);
        if (std::abs(x1 - x2) >= 1e-12) {
            r.expr_roots.push_back(Expr::number(NumValue{x2}));
            r.roots.push_back(t2);
        }
        return r;
    }

    // Exact path: discriminant < 0 → no real roots.
    if (disc < NumValue{std::int64_t{0}}) {
        SolveResult r;
        r.status = SolveStatus::None;
        r.roots.push_back("no real roots");
        r.method = SolveMethod::Quadratic;
        return r;
    }

    std::int64_t d_num = disc.is_rational() ? disc.q.numerator() : disc.i;
    std::int64_t d_den = disc.is_rational() ? disc.q.denominator() : 1;

    // NumValue text form, local to this TU (the numeric headers carry no
    // stream operators): integral -> integer, else p/q, else the double.
    const auto num_text = [](const NumValue& v) -> std::string {
        detail::text::Sink os;
        if (const auto iv = v.as_int())
            os.put_int(*iv);
        else if (v.is_rational()) {
            const Rational q = v.to_rational();
            os.put_int(q.numerator());
            if (q.denominator() != 1) {
                os.put("/");
                os.put_int(q.denominator());
            }
        } else {
            char tb[48];
            (void)detail::text::format_real(v.to_real(), tb, sizeof tb);
            os.put(tb);
        }
        return os.str();
    };

    // Perfect square → closed-form rational roots.
    auto sn = expr::isqrt(d_num);
    auto sd = expr::isqrt(d_den);
    if (sn && sd) {
        auto sqrt_disc = NumValue{Rational{*sn, *sd}};
        auto x1 = (-b + sqrt_disc) / (NumValue{std::int64_t{2}} * a);
        auto x2 = (-b - sqrt_disc) / (NumValue{std::int64_t{2}} * a);
        const std::string t1 = num_text(x1);
        const std::string t2 = num_text(x2);
        SolveResult r;
        r.status = SolveStatus::Finite;
        r.method = SolveMethod::Quadratic;
        r.expr_roots.push_back(Expr::number(x1));
        r.roots.push_back(t1);
        if (x1 != x2) {
            r.expr_roots.push_back(Expr::number(x2));
            r.roots.push_back(t2);
        }
        return r;
    }

    // Irrational
    detail::text::Sink os;
    os.put("(-");
    os.put(num_text(b));
    os.put(" ± ");
    if (disc.is_rational()) {
        os.put(num_text(disc));
        os.put("^(1/2)) / (");
        os.put(num_text(NumValue{std::int64_t{2}}));
        os.put(" * ");
        os.put(num_text(a));
        os.put(")");
    } else {
        os.put("sqrt(");
        os.put(num_text(disc));
        os.put(")) / ");
        os.put(num_text(NumValue{std::int64_t{2}} * a));
    }
    SolveResult r;
    r.status = SolveStatus::Finite;
    r.roots.push_back(os.str());
    r.method = SolveMethod::QuadraticIrrational;
    return r;
}
}  // namespace algebra::detail::solve
