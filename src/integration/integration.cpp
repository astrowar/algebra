// ── Symbolic integration: driver + rule table ────────────────────────────────
// One-variable indefinite integration over exact real expressions.
// Stages 1-9: polynomial MVP, elementary affine table, inner-derivative
// substitution, rational backend (pending), parts (pending), trig, radical/
// inverse-trig patterns, domain preservation, scope control.
//
#include <algebra/integration/integration.hpp>

#include <algebra/equality/equality_check.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {

namespace {

using E = Expr;

// ── Tree preflight ────────────────────────────────────────────────────────────

auto tree_size(const E& e) -> long long {
    long long n = 1;
    if (e.lhs) n += tree_size(*e.lhs);
    if (e.rhs) n += tree_size(*e.rhs);
    for (const auto& a : e.args) n += tree_size(*a);
    return n;
}

auto tree_depth(const E& e) -> int {
    int d = 1;
    if (e.lhs) d = std::max(d, 1 + tree_depth(*e.lhs));
    if (e.rhs) d = std::max(d, 1 + tree_depth(*e.rhs));
    for (const auto& a : e.args) d = std::max(d, 1 + tree_depth(*a));
    return d;
}

auto has_real_leaf(const E& e) -> bool {
    if (e.op == E::Op::Number) return e.num.is_real();
    if (e.lhs && has_real_leaf(*e.lhs)) return true;
    if (e.rhs && has_real_leaf(*e.rhs)) return true;
    for (const auto& a : e.args)
        if (has_real_leaf(*a)) return true;
    return false;
}

auto has_free_var(const E& e, std::string_view var) -> bool {
    for (const auto& n : e.free_variables())
        if (n == var && !is_math_constant(n)) return true;
    return false;
}

// ── Exact-number / rational helpers ──────────────────────────────────────────

auto is_int_number(const E& e) -> std::optional<std::int64_t> {
    if (e.op == E::Op::Number) return e.num.as_int();
    if (e.op == E::Op::Neg && e.lhs && e.lhs->op == E::Op::Number)
        if (auto k = e.lhs->num.as_int()) return -*k;
    return std::nullopt;
}

auto is_rational_number(const E& e) -> std::optional<Rational> {
    if (e.op != E::Op::Number) return std::nullopt;
    return std::optional<Rational>{e.num.to_rational()};
}

auto number_zero() -> UExpr { return E::number_int(0); }
auto number_int(std::int64_t v) -> UExpr { return E::number_int(v); }
auto number_rat(const Rational& r) -> UExpr {
    return E::number(NumValue{r});
}
auto var_node(std::string_view v) -> UExpr { return E::variable(v); }
auto add2(UExpr l, UExpr r) -> UExpr { return E::add(std::move(l), std::move(r)); }
auto sub2(UExpr l, UExpr r) -> UExpr { return E::sub(std::move(l), std::move(r)); }
auto mul2(UExpr l, UExpr r) -> UExpr { return E::mul(std::move(l), std::move(r)); }
auto div2(UExpr l, UExpr r) -> UExpr { return E::div(std::move(l), std::move(r)); }
auto pow2(UExpr b, UExpr e) -> UExpr { return E::pow(std::move(b), std::move(e)); }
auto apply1(std::string_view name, UExpr a) -> UExpr {
    std::vector<UExpr> args;
    args.push_back(std::move(a));
    return E::apply(name, std::move(args));
}

// ── Affine recognition (rational coefficients only) ─────────────────────────
auto as_affine(const E& e, std::string_view var, Rational& a, Rational& b)
    -> bool {
    switch (e.op) {
        case E::Op::Number:
            a = 0; b = e.num.to_rational(); return true;
        case E::Op::Variable:
            if (e.name == var) { a = 1; b = 0; return true; }
            return false;
        case E::Op::Neg: {
            Rational aa, bb;
            if (!as_affine(*e.lhs, var, aa, bb)) return false;
            a = -aa; b = -bb; return true;
        }
        case E::Op::Mul: {
            if (e.lhs && is_rational_number(*e.lhs)) {
                Rational aa, bb;
                if (!as_affine(*e.rhs, var, aa, bb)) return false;
                Rational c = e.lhs->num.to_rational();
                a = c * aa; b = c * bb; return true;
            }
            if (e.rhs && is_rational_number(*e.rhs)) {
                Rational aa, bb;
                if (!as_affine(*e.lhs, var, aa, bb)) return false;
                Rational c = e.rhs->num.to_rational();
                a = c * aa; b = c * bb; return true;
            }
            return false;
        }
        case E::Op::Add: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la + ra; b = lb + rb; return true;
        }
        case E::Op::Sub: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la - ra; b = lb - rb; return true;
        }
        default:
            return false;
    }
}

// ── Constant ratio: is A a rational multiple of B? ─────────────────────────
auto constant_ratio(const E& A, const E& B) -> std::optional<Rational> {
    if (structurally_equal(A, B)) return Rational{1};
    auto ratio = simplify(E::div(UExpr(A.clone()), UExpr(B.clone())));
    if (auto r = is_rational_number(*ratio)) return *r;
    if (structurally_equal(A, *E::neg(UExpr(B.clone())))) return Rational{-1};
    return std::nullopt;
}

// ── TermOutcome ─────────────────────────────────────────────────────────────
struct TermOutcome {
    UExpr                       primitive;
    IntegrationCompletion        completion = IntegrationCompletion::Unevaluated;
    IntegrationStopReason        stop_reason = IntegrationStopReason::Finished;
    IntegrationCoverage         coverage    = IntegrationCoverage::Unresolved;
    std::vector<std::string>    conditions;
    std::string                 diagnostic;
    bool                        fired       = false;
};

// ── Substitution helpers ─────────────────────────────────────────────────────

// From a power u^n, if n is even and >= 2, return u^(n/2).
auto try_half_power(const E& pw) -> std::optional<UExpr> {
    if (pw.op != E::Op::Pow || !pw.lhs || !pw.rhs) return std::nullopt;
    auto n = is_int_number(*pw.rhs);
    if (!n || *n % 2 != 0 || *n < 2) return std::nullopt;
    return E::pow(UExpr(pw.lhs->clone()), number_int(*n / 2));
}

// Collect composite subexpressions that contain `var`.
auto collect_inner_candidates(const E& e, std::string_view var,
                              std::vector<const E*>& out) -> void {
    std::function<void(const E&)> rec = [&](const E& n) {
        if (has_free_var(n, var) && n.op != E::Op::Variable
            && n.op != E::Op::Number)
            out.push_back(&n);
        if (n.lhs) rec(*n.lhs);
        if (n.rhs) rec(*n.rhs);
        for (const auto& a : n.args) rec(*a);
    };
    rec(e);
}

// ── Quotient substitution ────────────────────────────────────────────────────
// Div(A, B) where A ∝ c·d(g)/dx for some g from B.
auto try_quotient_sub(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    if (e.op != E::Op::Div || !e.lhs || !e.rhs) return o;

    const E& A = *e.lhs;
    const E& B = *e.rhs;

    auto try_candidate = [&](const E& g) -> std::optional<TermOutcome> {
        auto dg = derivative(UExpr(g.clone()), var);
        auto c = constant_ratio(A, *dg);
        if (!c || *c == Rational{0}) return std::nullopt;
        auto mk = [&](UExpr&& core) -> TermOutcome {
            TermOutcome r;
            r.primitive = (*c == Rational{1}) ? std::move(core)
                : mul2(number_rat(*c), std::move(core));
            r.completion = C::Complete; r.fired = true;
            return r;
        };
        auto gc = UExpr(g.clone());

        if (structurally_equal(B, g)) {
            auto r = mk(apply1("log", apply1("abs", std::move(gc))));
            r.coverage = IntegrationCoverage::ConditionalRegion;
            r.conditions = {g.print() + " != 0"};
            return r;
        }
        // 1+g^2 -> atan(g)
        if (B.op == E::Op::Add && B.lhs && B.rhs) {
            auto is_one = [](const E& s) { return s.is_one(); };
            auto is_g_sq = [&](const E& s) -> bool {
                if (s.op == E::Op::Pow && s.lhs && s.rhs
                    && is_int_number(*s.rhs) == 2)
                    return structurally_equal(*s.lhs, g);
                auto hp = try_half_power(s);
                return hp.has_value() && structurally_equal(**hp, g);
            };
            if ((is_one(*B.lhs) && is_g_sq(*B.rhs))
                || (is_one(*B.rhs) && is_g_sq(*B.lhs))) {
                auto r = mk(apply1("atan", std::move(gc)));
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
        }
        // g^n, n>1
        if (B.op == E::Op::Pow && B.lhs && structurally_equal(*B.lhs, g)) {
            if (auto n = is_int_number(*B.rhs)) {
                if (*n > 1) {
                    auto gp = pow2(UExpr(g.clone()), number_int(*n - 1));
                    auto cf = number_rat(-*c / Rational{*n - 1});
                    TermOutcome r;
                    r.primitive = E::div(std::move(cf), std::move(gp));
                    r.completion = C::Complete; r.fired = true;
                    r.coverage = IntegrationCoverage::ConditionalRegion;
                    r.conditions = {g.print() + " != 0"};
                    return r;
                }
            }
        }
        // sqrt(g) -> 2c*sqrt(g)
        if (B.op == E::Op::Apply && B.name == "sqrt" && B.args.size() == 1
            && structurally_equal(*B.args[0], g)) {
            auto r = mk(apply1("sqrt", std::move(gc)));
            r.primitive = mul2(number_rat(Rational{2}), std::move(r.primitive));
            r.coverage = IntegrationCoverage::OriginalDomainCovered;
            return r;
        }
        // sqrt(1+g^2) -> log(g+sqrt(1+g^2))
        if (B.op == E::Op::Apply && B.name == "sqrt" && B.args.size() == 1) {
            auto& arg = *B.args[0];
            if (arg.op == E::Op::Add && arg.lhs && arg.rhs) {
                auto is_one = [](const E& s) { return s.is_one(); };
                auto is_g_sq = [&](const E& s) -> bool {
                    if (s.op == E::Op::Pow && s.lhs && s.rhs
                        && is_int_number(*s.rhs) == 2)
                        return structurally_equal(*s.lhs, g);
                    auto hp = try_half_power(s);
                    return hp.has_value() && structurally_equal(**hp, g);
                };
                if ((is_one(*arg.lhs) && is_g_sq(*arg.rhs))
                    || (is_one(*arg.rhs) && is_g_sq(*arg.lhs))) {
                    auto sq = pow2(UExpr(g.clone()), number_int(2));
                    auto sq1 = E::add(E::number_int(1), std::move(sq));
                    auto s2 = apply1("sqrt", std::move(sq1));
                    auto inner = E::add(UExpr(g.clone()), std::move(s2));
                    auto r = mk(apply1("log", std::move(inner)));
                    r.coverage = IntegrationCoverage::OriginalDomainCovered;
                    return r;
                }
            }
        }
        // sqrt(1-g^2) -> asin(g)
        if (B.op == E::Op::Apply && B.name == "sqrt" && B.args.size() == 1) {
            auto& arg = *B.args[0];
            if (arg.op == E::Op::Sub && arg.lhs && arg.rhs) {
                auto is_one = [](const E& s) { return s.is_one(); };
                auto is_g_sq = [&](const E& s) -> bool {
                    if (s.op == E::Op::Pow && s.lhs && s.rhs
                        && is_int_number(*s.rhs) == 2)
                        return structurally_equal(*s.lhs, g);
                    auto hp = try_half_power(s);
                    return hp.has_value() && structurally_equal(**hp, g);
                };
                if (is_one(*arg.lhs) && is_g_sq(*arg.rhs)) {
                    auto r = mk(apply1("asin", std::move(gc)));
                    r.coverage = IntegrationCoverage::ConditionalRegion;
                    r.conditions = {"-1 < " + g.print() + " < 1"};
                    return r;
                }
            }
        }
        // k+g (shifted log)
        if (B.op == E::Op::Add && B.lhs && B.rhs) {
            auto is_num = [](const E& s) { return is_rational_number(s).has_value(); };
            if ((is_num(*B.lhs) && structurally_equal(*B.rhs, g))
                || (is_num(*B.rhs) && structurally_equal(*B.lhs, g))) {
                auto r = mk(apply1("log", apply1("abs", UExpr(B.clone()))));
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {B.print() + " != 0"};
                return r;
            }
        }
        return std::nullopt;
    };

    auto try_direct = [&](const E& g) {
        if (o.fired) return;
        if (auto r = try_candidate(g)) { o = std::move(*r); }
    };

    if (has_free_var(B, var) && B.op != E::Op::Variable && B.op != E::Op::Number)
        try_direct(B);
    if (!o.fired && B.op == E::Op::Pow && B.lhs
        && has_free_var(*B.lhs, var))
        try_direct(*B.lhs);
    if (!o.fired && B.op == E::Op::Add && B.lhs && B.rhs) {
        auto is_one = [](const E& s) { return s.is_one(); };
        auto try_sq = [&](const E& sq) {
            if (sq.op == E::Op::Pow && sq.lhs && sq.rhs) {
                if (is_int_number(*sq.rhs) == 2)
                    try_direct(*sq.lhs);
                else if (auto hp = try_half_power(sq))
                    try_direct(**hp);
            }
        };
        if (!o.fired && is_one(*B.lhs)) try_sq(*B.rhs);
        if (!o.fired && is_one(*B.rhs)) try_sq(*B.lhs);
        auto is_num = [](const E& s) { return is_rational_number(s).has_value(); };
        if (!o.fired && is_num(*B.lhs) && has_free_var(*B.rhs, var))
            try_direct(*B.rhs);
        if (!o.fired && is_num(*B.rhs) && has_free_var(*B.lhs, var))
            try_direct(*B.lhs);
    }
    if (!o.fired && B.op == E::Op::Apply && B.name == "sqrt"
        && B.args.size() == 1) {
        auto& arg = *B.args[0];
        try_direct(arg);
        if (!o.fired && arg.op == E::Op::Add && arg.lhs && arg.rhs) {
            auto is_one = [](const E& s) { return s.is_one(); };
            auto try_sq2 = [&](const E& sq) {
                if (sq.op == E::Op::Pow && sq.lhs && sq.rhs) {
                    if (is_int_number(*sq.rhs) == 2)
                        try_direct(*sq.lhs);
                    else if (auto hp = try_half_power(sq))
                        try_direct(**hp);
                }
            };
            if (is_one(*arg.lhs)) try_sq2(*arg.rhs);
            else if (is_one(*arg.rhs)) try_sq2(*arg.lhs);
        }
    }
    if (!o.fired && B.op == E::Op::Mul && B.lhs && B.rhs) {
        if (has_free_var(*B.lhs, var)) try_direct(*B.lhs);
        if (!o.fired && has_free_var(*B.rhs, var)) try_direct(*B.rhs);
    }
    return o;
}

// ── Product substitution ─────────────────────────────────────────────────────
// Mul where one factor ∝ g' and the other is H(g).
auto try_product_sub(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return o;

    auto try_pair = [&](const E& deriv_side, const E& h_side) -> TermOutcome {
        TermOutcome r;
        std::vector<const E*> candidates;
        collect_inner_candidates(h_side, var, candidates);

        for (const E* g : candidates) {
            auto dg = derivative(UExpr(g->clone()), var);
            auto c = constant_ratio(deriv_side, *dg);
            if (!c || *c == Rational{0}) continue;
            auto gc = UExpr(g->clone());

            if (h_side.op == E::Op::Apply && h_side.name == "exp"
                && h_side.args.size() == 1
                && structurally_equal(*h_side.args[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("exp", std::move(gc))
                    : mul2(number_rat(*c), apply1("exp", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && h_side.name == "sin"
                && h_side.args.size() == 1
                && structurally_equal(*h_side.args[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? E::neg(apply1("cos", std::move(gc)))
                    : E::neg(mul2(number_rat(*c), apply1("cos", std::move(gc))));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && h_side.name == "cos"
                && h_side.args.size() == 1
                && structurally_equal(*h_side.args[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("sin", std::move(gc))
                    : mul2(number_rat(*c), apply1("sin", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Div && h_side.lhs && h_side.lhs->is_one()
                && structurally_equal(*h_side.rhs, *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("log", apply1("abs", std::move(gc)))
                    : mul2(number_rat(*c),
                           apply1("log", apply1("abs", std::move(gc))));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {g->print() + " != 0"};
                return r;
            }
            if (h_side.op == E::Op::Apply && h_side.name == "atan"
                && h_side.args.size() == 1
                && structurally_equal(*h_side.args[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("atan", std::move(gc))
                    : mul2(number_rat(*c), apply1("atan", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::OriginalDomainCovered;
                return r;
            }
            if (h_side.op == E::Op::Apply && h_side.name == "asin"
                && h_side.args.size() == 1
                && structurally_equal(*h_side.args[0], *g)) {
                r.primitive = (*c == Rational{1})
                    ? apply1("asin", std::move(gc))
                    : mul2(number_rat(*c), apply1("asin", std::move(gc)));
                r.completion = C::Complete; r.fired = true;
                r.coverage = IntegrationCoverage::ConditionalRegion;
                r.conditions = {"-1 < " + g->print() + " < 1"};
                return r;
            }
            if (h_side.op == E::Op::Pow && h_side.lhs && h_side.rhs
                && structurally_equal(*h_side.lhs, *g)) {
                auto k = is_int_number(*h_side.rhs);
                if (k) {
                    if (*k == 0) {
                        r.primitive = (*c == Rational{1})
                            ? std::move(gc)
                            : mul2(number_rat(*c), std::move(gc));
                        r.completion = C::Complete; r.fired = true;
                        r.coverage = IntegrationCoverage::OriginalDomainCovered;
                        return r;
                    } else if (*k != -1) {
                        auto top = pow2(UExpr(g->clone()), number_int(*k + 1));
                        if (*c != Rational{1})
                            top = mul2(number_rat(*c), std::move(top));
                        r.primitive = E::div(std::move(top), number_int(*k + 1));
                        r.completion = C::Complete; r.fired = true;
                        r.coverage = IntegrationCoverage::OriginalDomainCovered;
                        return r;
                    }
                }
            }
        }
        return r;
    };

    auto r1 = try_pair(*e.lhs, *e.rhs);
    if (r1.fired) return r1;
    auto r2 = try_pair(*e.rhs, *e.lhs);
    if (r2.fired) return r2;
    return o;
}

// ── Trig power reduction ─────────────────────────────────────────────────────
// sin(x)^2, cos(x)^2, sin(x)^3, cos(x)^3, 1/cos^2, tan, product-to-sum.
auto try_trig(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;

    auto trig_pow = [&](const char* fn, int n) -> std::optional<TermOutcome> {
        if (e.op != E::Op::Pow || !e.lhs || !e.rhs) return std::nullopt;
        if (is_int_number(*e.rhs) != n) return std::nullopt;
        auto& base = *e.lhs;
        if (base.op != E::Op::Apply || base.name != fn
            || base.args.size() != 1) return std::nullopt;
        auto& arg = *base.args[0];
        if (!arg.is_var(var)) return std::nullopt;

        TermOutcome r;
        r.completion = C::Complete; r.fired = true;
        r.coverage = IntegrationCoverage::OriginalDomainCovered;
        auto x1 = var_node(var);
        auto x2 = var_node(var);
        x2 = E::mul(std::move(x2), number_int(2));

        if (std::string(fn) == "sin") {
            if (n == 2) {
                r.primitive = sub2(div2(var_node(var), number_int(2)),
                    div2(apply1("sin", std::move(x2)), number_int(4)));
            } else if (n == 3) {
                auto cx = apply1("cos", var_node(var));
                auto cx3 = pow2(UExpr(cx->clone()), number_int(3));
                r.primitive = add2(E::neg(std::move(cx)),
                    div2(std::move(cx3), number_int(3)));
            } else return std::nullopt;
        } else if (std::string(fn) == "cos") {
            if (n == 2) {
                r.primitive = add2(div2(var_node(var), number_int(2)),
                    div2(apply1("sin", std::move(x2)), number_int(4)));
            } else if (n == 3) {
                auto sx = apply1("sin", var_node(var));
                auto sx3 = pow2(UExpr(sx->clone()), number_int(3));
                r.primitive = sub2(std::move(sx),
                    div2(std::move(sx3), number_int(3)));
            } else return std::nullopt;
        } else return std::nullopt;
        return r;
    };

    if (auto r = trig_pow("sin", 2)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("cos", 2)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("sin", 3)) { o = std::move(*r); return o; }
    if (auto r = trig_pow("cos", 3)) { o = std::move(*r); return o; }

    // 1/cos(x)^2 → tan(x)
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
        && e.rhs->op == E::Op::Pow && e.rhs->lhs && e.rhs->rhs) {
        auto& cb = *e.rhs->lhs;
        auto cn = is_int_number(*e.rhs->rhs);
        if (cn && *cn == 2 && cb.op == E::Op::Apply && cb.name == "cos"
            && cb.args.size() == 1 && cb.args[0]->is_var(var)) {
            o.primitive = apply1("tan", var_node(var));
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"cos(" + std::string(var) + ") != 0"};
            return o;
        }
    }

    // tan(x) → -log|cos(x)|
    if (e.op == E::Op::Apply && e.name == "tan" && e.args.size() == 1
        && e.args[0]->is_var(var)) {
        o.primitive = E::neg(apply1("log",
            apply1("abs", apply1("cos", var_node(var)))));
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions = {"cos(" + std::string(var) + ") != 0"};
        return o;
    }

    // Product-to-sum: sin(x)*cos(kx), cos(x)*cos(kx)
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto is_trig_kv = [&](const E& t, const char* fn, int k) -> bool {
            if (t.op != E::Op::Apply || t.name != fn || t.args.size() != 1)
                return false;
            auto& a = *t.args[0];
            if (a.is_var(var)) return k == 1;
            if (a.op == E::Op::Mul && a.lhs && a.rhs) {
                if (a.rhs->is_var(var)) {
                    auto kn = is_int_number(*a.lhs);
                    return kn && *kn == k;
                }
                if (a.lhs->is_var(var)) {
                    auto kn = is_int_number(*a.rhs);
                    return kn && *kn == k;
                }
            }
            return false;
        };
        auto try_prod = [&](const E& f1, const E& f2)
            -> std::optional<TermOutcome> {
            for (int k : {1, 2, 3}) {
                if (is_trig_kv(f1, "sin", 1) && is_trig_kv(f2, "cos", k)) {
                    TermOutcome r;
                    r.completion = C::Complete; r.fired = true;
                    r.coverage = IntegrationCoverage::OriginalDomainCovered;
                    auto lo = 1 - k, hi = 1 + k;
                    auto cl = apply1("cos",
                        E::mul(var_node(var), number_int(lo)));
                    auto ch = apply1("cos",
                        E::mul(var_node(var), number_int(hi)));
                    r.primitive = sub2(div2(std::move(cl), number_int(2)),
                        div2(std::move(ch), number_int(2 * hi)));
                    return r;
                }
                if (is_trig_kv(f1, "cos", 1) && is_trig_kv(f2, "cos", k)) {
                    TermOutcome r;
                    r.completion = C::Complete; r.fired = true;
                    r.coverage = IntegrationCoverage::OriginalDomainCovered;
                    auto lo = 1 - k, hi = 1 + k;
                    auto cl = apply1("cos",
                        E::mul(var_node(var), number_int(lo)));
                    auto ch = apply1("cos",
                        E::mul(var_node(var), number_int(hi)));
                    r.primitive = add2(div2(std::move(cl), number_int(2)),
                        div2(std::move(ch), number_int(2 * hi)));
                    return r;
                }
            }
            return std::nullopt;
        };
        if (auto r = try_prod(*e.lhs, *e.rhs)) { o = std::move(*r); return o; }
        if (auto r = try_prod(*e.rhs, *e.lhs)) { o = std::move(*r); return o; }
    }
    return o;
}

// ── c * var^n recognition ────────────────────────────────────────────────────
auto as_cvar_pow(const E& e, std::string_view var, Rational& c,
                std::int64_t& n) -> bool {
    if (e.op == E::Op::Pow && e.lhs && e.rhs && e.lhs->is_var(var)) {
        if (auto k = is_int_number(*e.rhs)) { c = 1; n = *k; return true; }
        return false;
    }
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto one_side = [&](const E& num, const E& pw) -> bool {
            if (!is_rational_number(num)) return false;
            if (pw.op != E::Op::Pow || !pw.lhs || !pw.rhs) return false;
            if (!pw.lhs->is_var(var)) return false;
            auto k = is_int_number(*pw.rhs);
            if (!k) return false;
            c = num.num.to_rational(); n = *k; return true;
        };
        if (one_side(*e.lhs, *e.rhs)) return true;
        if (one_side(*e.rhs, *e.lhs)) return true;
    }
    return false;
}

auto is_one_plus_var_sq(const E& e, std::string_view var) -> bool {
    if (e.op != E::Op::Add || !e.lhs || !e.rhs) return false;
    auto side_is_one   = [&](const E& s) { return is_int_number(s) == 1; };
    auto side_is_vsq   = [&](const E& s) {
        return s.op == E::Op::Pow && s.lhs && s.rhs && s.lhs->is_var(var)
            && is_int_number(*s.rhs) && (*is_int_number(*s.rhs) == 2);
    };
    return (side_is_one(*e.lhs) && side_is_vsq(*e.rhs))
        || (side_is_vsq(*e.lhs) && side_is_one(*e.rhs));
}

// ── The integrator for one term ───────────────────────────────────────────────
auto integrate_term(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    TermOutcome o;

    if (e.is_zero()) {
        o.primitive = number_zero();
        o.completion = C::Complete;
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.fired = true;
        return o;
    }
    if (!has_free_var(e, var)) {
        o.primitive = mul2(e.clone(), var_node(var));
        o.completion = C::Complete; o.fired = true;
        bool has_param = false;
        std::function<void(const E&)> scan = [&](const E& n) {
            if (n.op == E::Op::Variable && !is_math_constant(n.name)) {
                has_param = true; return;
            }
            if (n.lhs) scan(*n.lhs);
            if (n.rhs) scan(*n.rhs);
            for (const auto& a : n.args) scan(*a);
        };
        scan(e);
        if (has_param) {
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"(parameters of the integrand kept constant)"};
        } else {
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
        }
        return o;
    }

    Rational a = 0, b = 0;

    // c * var^n
    {
        Rational c = 1; std::int64_t n = 0;
        if (as_cvar_pow(e, var, c, n)) {
            if (n == -1) {
                UExpr core = apply1("log", apply1("abs", var_node(var)));
                o.primitive = (c == Rational{1}) ? std::move(core)
                                                 : mul2(number_rat(c), std::move(core));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
            } else if (n >= 0) {
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1}) top = mul2(number_rat(c), std::move(top));
                o.primitive = div2(std::move(top), number_int(n + 1));
                o.coverage = IntegrationCoverage::OriginalDomainCovered;
            } else {
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1}) top = mul2(number_rat(c), std::move(top));
                o.primitive = div2(std::move(top), number_int(n + 1));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
            }
            o.completion = C::Complete; o.fired = true;
            return o;
        }
    }

    // 1/(1 + var^2) -> atan(var)
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
        && is_one_plus_var_sq(*e.rhs, var)) {
        o.primitive = apply1("atan", var_node(var));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    // log(var)
    if (e.op == E::Op::Apply && e.name == "log" && e.args.size() == 1
        && e.args[0]->is_var(var)) {
        o.primitive = sub2(mul2(e.args[0]->clone(),
                               apply1("log", e.args[0]->clone())),
                           e.args[0]->clone());
        o.conditions = {std::string(var) + " > 0"};
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    // ── Substitution patterns ─────────────────────────────────────────
    {
        auto qs = try_quotient_sub(e, var);
        if (qs.fired) { o = std::move(qs); return o; }
    }
    {
        auto ps = try_product_sub(e, var);
        if (ps.fired) { o = std::move(ps); return o; }
    }
    {
        auto ts = try_trig(e, var);
        if (ts.fired) { o = std::move(ts); return o; }
    }

    // exp(var^2) rejection (scope control)
    if (e.op == E::Op::Apply && e.args.size() == 1
        && e.args[0]->op == E::Op::Pow && e.args[0]->lhs
        && e.args[0]->lhs->is_var(var)) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "non-affine argument of " + e.name;
        return o;
    }

    // Affine table: (a*var+b)^n, 1/(a*var+b), exp/sin/cos(a*var+b)
    {
        Rational aa = 0, ab = 0;
        const E* base = nullptr;
        if (e.op == E::Op::Pow && e.lhs) base = e.lhs.get();
        else if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
                 && e.rhs) base = e.rhs.get();
        else if (e.op == E::Op::Apply && e.args.size() == 1)
            base = e.args[0].get();
        if (base && as_affine(*base, var, aa, ab) && aa != Rational{0}) {
            a = aa;
            if (e.op == E::Op::Pow && e.rhs) {
                if (auto n = is_int_number(*e.rhs)) {
                    if (*n != -1) {
                        o.primitive = div2(pow2(UExpr(base->clone()),
                                                 number_int(*n + 1)),
                                           number_rat(a * Rational(*n + 1)));
                        o.conditions = {std::string(var) + " != 0"};
                        o.coverage = IntegrationCoverage::ConditionalRegion;
                        o.completion = C::Complete; o.fired = true;
                        return o;
                    }
                }
            } else if (e.op == E::Op::Div) {
                o.primitive = div2(apply1("log",
                    apply1("abs", UExpr(base->clone()))), number_rat(a));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
                o.completion = C::Complete; o.fired = true;
                return o;
            } else if (e.op == E::Op::Apply) {
                if (e.name == "exp") {
                    o.primitive = div2(apply1("exp", UExpr(base->clone())),
                                        number_rat(a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
                if (e.name == "sin") {
                    o.primitive = div2(apply1("cos", UExpr(base->clone())),
                                        number_rat(-a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
                if (e.name == "cos") {
                    o.primitive = div2(apply1("sin", UExpr(base->clone())),
                                        number_rat(a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
            }
        }
    }

    // Plain affine a*var+b
    if (as_affine(e, var, a, b) && a != Rational{0}) {
        o.primitive = add2(div2(mul2(number_rat(a),
                                     pow2(var_node(var), number_int(2))),
                                number_int(2)),
                           mul2(number_rat(b), var_node(var)));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    o.completion = C::Unevaluated;
    o.stop_reason = S::UnsupportedExpression;
    o.diagnostic = "integrand outside the supported fragment";
    return o;
}

// ── Validation ───────────────────────────────────────────────────────────────
auto validate(const E& primitive, const E& integrand, std::string_view var,
               IntegrationValidation start) -> IntegrationValidation {
    auto df = derivative(UExpr(primitive.clone()), var);
    auto eq = equals(*df, integrand);
    if (eq.status == EqualityStatus::Equal) return IntegrationValidation::DerivativeChecked;
    return start;
}

} // namespace

// ── Top-level driver ─────────────────────────────────────────────────────────

auto integrate(const Expr& integrand, std::string_view variable,
               const IntegrationContext& context,
               const IntegrationOptions& options) -> IntegrationResult {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    IntegrationResult res;

    if (context.contradictory) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::InvalidContext;
        res.coverage = IntegrationCoverage::Unresolved;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "contradictory context; refusing a vacuous Complete";
        return res;
    }
    if (tree_size(integrand) > options.max_nodes
        || tree_depth(integrand) > 200) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::ResourceLimit;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "tree beyond the preflight bound; query preserved";
        return res;
    }
    if (has_real_leaf(integrand)) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::UnsupportedSemantics;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "Real leaf present; the first stage keeps exact inputs only";
        return res;
    }
    res.usage.nodes_generated = tree_size(integrand);

    auto signed_terms = [](const E& e)
        -> std::vector<std::pair<bool, UExpr>> {
        std::vector<std::pair<bool, UExpr>> out;
        std::function<void(const E&, bool)> rec = [&](const E& n, bool pos) {
            if (n.op == E::Op::Add && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, pos); return;
            }
            if (n.op == E::Op::Sub && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, !pos); return;
            }
            if (n.op == E::Op::Neg && n.lhs) { rec(*n.lhs, !pos); return; }
            out.push_back({pos, n.clone()});
        };
        rec(e, true);
        return out;
    };

    std::vector<UExpr> primitives;
    std::vector<ResidualTerm> residuals;
    std::vector<std::string> conditions;
    bool any_complete = false;
    bool any_unresolved = false;
    IntegrationStopReason worst = S::Finished;
    std::string diagnostic;

    auto fold_stop = [&](S s) {
        if (s == S::UnsupportedExpression || s == S::UnsupportedSemantics)
            worst = s;
    };

    for (auto& [pos, term] : signed_terms(integrand)) {
        auto t = integrate_term(*term, variable);
        if (t.fired && t.completion == C::Complete) {
            any_complete = true;
            UExpr p = std::move(t.primitive);
            if (!pos) p = E::neg(std::move(p));
            primitives.push_back(std::move(p));
            for (auto& c : t.conditions) conditions.push_back(std::move(c));
        } else {
            any_unresolved = true;
            fold_stop(t.stop_reason);
            if (diagnostic.empty()) diagnostic = t.diagnostic;
            ResidualTerm rt;
            rt.expression = std::move(term);
            rt.variable = std::string(variable);
            rt.conditions = std::move(t.conditions);
            residuals.push_back(std::move(rt));
        }
    }

    if (!primitives.empty()) {
        UExpr sum = std::move(primitives.front());
        for (size_t i = 1; i < primitives.size(); ++i)
            sum = E::add(std::move(sum), std::move(primitives[i]));
        res.primitive = simplify(std::move(sum));
    }

    if (any_complete && !any_unresolved) {
        res.completion = C::Complete;
        res.coverage = conditions.empty()
            ? IntegrationCoverage::OriginalDomainCovered
            : IntegrationCoverage::ConditionalRegion;
        res.validity_conditions = std::move(conditions);
        res.validation = validate(*res.primitive, integrand, variable,
                                  IntegrationValidation::RuleChecked);
        res.stop_reason = S::Finished;
    } else if (any_complete && any_unresolved) {
        res.completion = C::Partial;
        res.coverage = IntegrationCoverage::ConditionalRegion;
        for (auto& r : residuals) res.residual_terms.push_back(std::move(r));
        res.validation = res.primitive
            ? validate(*res.primitive, integrand, variable,
                        IntegrationValidation::RuleChecked)
            : IntegrationValidation::Unverified;
        res.stop_reason = worst == S::Finished ? S::Finished : worst;
        for (auto& c : conditions)
            res.validity_conditions.push_back(std::move(c));
    } else {
        res.completion = C::Unevaluated;
        res.stop_reason = worst == S::Finished ? S::Finished : worst;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = diagnostic.empty()
            ? "integrand outside the supported fragment"
            : std::move(diagnostic);
    }
    return res;
}

} // namespace algebra
