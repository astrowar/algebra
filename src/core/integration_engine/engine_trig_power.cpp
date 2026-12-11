// ── Integration Engine v2 — half-angle, sin·cos, §10 reductions, §2.3 power reduction ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace detail {
// ── trig identities (power reduction & product) ──────────────────────────────
// ∫ sin²(x) dx = x/2 − sin(2x)/4 ;  ∫ cos²(x) dx = x/2 + sin(2x)/4
// (half-angle: sin² = (1−cos2x)/2, cos² = (1+cos2x)/2). The oracle reports
// these Unknown — the equality engine does not apply half-angle — which its
// criterion (!= NotEqual) accepts; the identities are standard, hand-checked.
auto trig_half_angle(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number || e.rhs->num() != NumValue{std::int64_t{2}})
        return nullptr;
    const bool is_sin = is_app_kind(*e.lhs, fl::Kind::Sin, ctx.var);
    if (!is_sin && !is_app_kind(*e.lhs, fl::Kind::Cos, ctx.var))
        return nullptr;
    auto two_x = Expr::mul(Expr::number(NumValue{std::int64_t{2}}),
                           Expr::variable(ctx.var));          // 2x
    auto sin_term = app1(fl::name_of(fl::Kind::Sin), *two_x); // sin(2x)
    auto sin2x_over4 =
        Expr::div(std::move(sin_term), Expr::number(NumValue{std::int64_t{4}})); // sin(2x)/4
    auto x_over2 =
        Expr::div(Expr::variable(ctx.var), Expr::number(NumValue{std::int64_t{2}})); // x/2
    return is_sin ? Expr::sub(std::move(x_over2), std::move(sin2x_over4))            // sin²
                  : Expr::add(std::move(x_over2), std::move(sin2x_over4));           // cos²
}

// ∫ sin(x)·cos(x) dx = sin²(x)/2   (u = sin(x); factor order free)
auto trig_sin_cos(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& a = *e.lhs;
    const Expr& b = *e.rhs;
    if (!((is_app_kind(a, fl::Kind::Sin, ctx.var) && is_app_kind(b, fl::Kind::Cos, ctx.var))
          || (is_app_kind(a, fl::Kind::Cos, ctx.var) && is_app_kind(b, fl::Kind::Sin, ctx.var))))
        return nullptr;
    auto xv = Expr::variable(ctx.var);
    auto sin_x = app1(fl::name_of(fl::Kind::Sin), *xv);
    auto sq = Expr::pow(std::move(sin_x), Expr::number(NumValue{std::int64_t{2}}));
    return Expr::div(std::move(sq), Expr::number(NumValue{std::int64_t{2}}));
}

// ∫ dx/(1+x²)^n for integer n ≥ 2, via the recursion of §10.2:
//   I_n = x/(2(n−1)·(1+x²)^{n−1}) + (2n−3)/(2n−2)·I_{n−1}
// The base arrives intact: n = 2 recurses on the PLAIN 1/(1+x²), which is
// atan_rule's input — the recursion bottoms out there honestly, never looping.
auto recip_sq_reduction(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (!(e.lhs->op == Expr::Op::Number && e.lhs->num() == num1()))
        return nullptr;
    if (e.rhs->op != Expr::Op::Pow || !e.rhs->lhs || !e.rhs->rhs)
        return nullptr;
    auto ni = e.rhs->rhs->num().as_int();
    if (!ni || *ni < 2)
        return nullptr; // n ≥ 2 (n=1 is atan_rule)
    const int n = static_cast<int>(*ni);
    const Expr& base = *e.rhs->lhs; // must be 1 + x² (both orders)
    if (base.op != Expr::Op::Add || !base.lhs || !base.rhs)
        return nullptr;
    auto is_one = [](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    if (!((is_var_square(*base.lhs, ctx.var) && is_one(*base.rhs))
          || (is_one(*base.lhs) && is_var_square(*base.rhs, ctx.var))))
        return nullptr;

    const NumValue n1_expr = num1();
    // I_{n−1}: n = 2 recurses on plain 1/(1+x²); higher n on the (n−1)-power.
    UExpr sub_den = (n == 2)
                        ? UExpr(base.clone())
                        : Expr::pow(base.clone(),
                                    Expr::number(num2() * (e.rhs->rhs->num() - n1_expr) / num2()));
    auto sub_integrand = Expr::div(Expr::number(num1()), std::move(sub_den));
    auto inner = solve(*sub_integrand, ctx);
    if (!inner)
        return nullptr;
    // x / (2(n−1)·(1+x²)^{n−1})
    const NumValue two_n_m1 = num2() * (e.rhs->rhs->num() - n1_expr);
    UExpr denpow =
        (n == 2) ? UExpr(base.clone()) : Expr::pow(base.clone(), Expr::number(two_n_m1 / num2()));
    auto t1 =
        Expr::div(Expr::variable(ctx.var), Expr::mul(Expr::number(two_n_m1), std::move(denpow)));
    // (2n−3)/(2n−2) · I_{n−1}
    const NumValue two_n = num2() * e.rhs->rhs->num();
    auto coef = Expr::number((two_n - num3()) / (two_n - num2()));
    return Expr::add(std::move(t1), Expr::mul(std::move(coef), std::move(inner)));
}

// ── trigonometric power reduction (§2.3) ─────────────────────────────────────
//   I_n = ∫ sin^n = −sin^{n−1}(x)·cos(x)/n + (n−1)/n·I_{n−2}
//   J_n = ∫ cos^n =  cos^{n−1}(x)·sin(x)/n + (n−1)/n·J_{n−2}
// Bottoms out honestly: I_0/J_0 recurse on the number 1 (const_rule), I_1/J_1
// on the bare application (direct rules). n = 2 works here too and agrees with
// the half-angle identities below.
auto trig_pow_reduce(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number)
        return nullptr;
    auto ni = e.rhs->num().as_int();
    if (!ni || *ni < 2)
        return nullptr; // n ≥ 2
    const bool is_sin = is_app_kind(*e.lhs, fl::Kind::Sin, ctx.var);
    if (!is_sin && !is_app_kind(*e.lhs, fl::Kind::Cos, ctx.var))
        return nullptr;

    const NumValue n = e.rhs->num();
    const NumValue nm1 = n - num1();
    auto x = Expr::variable(ctx.var);
    auto app_x = [&](fl::Kind k) { return app1(fl::name_of(k), *x); };
    // sin^{n−1}(x) · (the other function)
    auto high = [&](fl::Kind k) {
        return Expr::mul(Expr::pow(app_x(k), Expr::number(nm1)),
                         app_x(is_sin ? fl::Kind::Cos : fl::Kind::Sin));
    };
    // I_n = −sin^{n−1}·cos/n + (n−1)/n·I_{n−2} ; J_n = +cos^{n−1}·sin/n + …
    // The MINUS applies to the WHOLE sum for sin, not to its first term only.
    auto t1 = Expr::div(high(is_sin ? fl::Kind::Sin : fl::Kind::Cos), Expr::number(n));
    if (is_sin)
        t1 = Expr::neg(std::move(t1));
    // I_{n−2}, emitted so the base cases HIT existing rules instead of needing
    // new ones: n = 2 recurses on the number 1 (const_rule), n = 3 on the BARE
    // application (direct rules — a Pow(f,1) node would match nothing), and only
    // higher powers get a Pow node (n−2 ≥ 2 reaches half-angle/reduction).
    const auto kind = is_sin ? fl::Kind::Sin : fl::Kind::Cos;
    UExpr sub;
    if (nm1 == num1())
        sub = UExpr(Expr::number(num1()));
    else if (nm1 - num1() == num1())
        sub = app_x(kind);
    else
        sub = Expr::pow(app_x(kind), Expr::number(nm1 - num1()));
    auto inner = solve(*sub, ctx);
    if (!inner)
        return nullptr;
    auto scaled = Expr::mul(Expr::number(nm1 / n), std::move(inner));
    // t1 carries the sign for sin; both families then simply ADD the scaled tail.
    return Expr::add(std::move(t1), std::move(scaled));
}

} // namespace detail
} // namespace algebra::engine
