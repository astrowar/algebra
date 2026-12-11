// ── Symbolic integration: finite parts families (Gate 4) ─────────────────────
// P-family (021-030). Four terminating sub-families, each driven by a strictly
// decreasing measure so no rule ever recurses on an unchanged integrand:
//   7.1  polynomial * exp / * sin / * cos   (degree decreases)
//   7.2  polynomial * log / * atan         (parts -> rational remainder)
//        + the negative-monomial log extension
//   7.3  powers of log                       (log exponent decreases)
//   7.4  cyclic exp * trig                   (finite closed form)
// The recognition is deliberately narrow: it fires only on the exact shapes
// above, so a non-matching integrand falls through to the later rules.
#include "integration/integration_detail.hpp"

#include <algebra/integration/integration.hpp>  // public integrate() for the
                                                 // validated recursive sub-integrals
#include <algebra/simplify/simplify.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/rational/rational_extract.hpp>

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;
using CM = polynomial::CoefficientMap;
using Mon = polynomial::Monomial;

// ── Univariate-polynomial helpers over a CoefficientMap ──────────────────────
auto poly_degree(const CM& m, const std::string& var) -> std::int64_t {
    std::int64_t d = -1;
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        auto it = mon.find(var);
        if (it != mon.end()) d = std::max(d, it->second);
        else if (mon.empty()) d = std::max(d, std::int64_t{0});
    }
    return d;
}
auto poly_deriv(const CM& m, const std::string& var) -> std::optional<CM> {
    CM out;
    for (const auto& [mon, c] : m) {
        auto it = mon.find(var);
        if (it == mon.end() || it->second == 0) continue;
        Mon nmon = mon; nmon[var] = it->second - 1;
        if (nmon[var] == 0) nmon.erase(var);
        if (!polynomial::add_term(out, nmon, c * Rational{it->second}))
            return std::nullopt;
    }
    return out;
}
auto poly_integ(const CM& m, const std::string& var) -> std::optional<CM> {
    CM out;
    for (const auto& [mon, c] : m) {
        auto it = mon.find(var);
        if (it == mon.end()) {
            // Constant term c integrates to c*var.
            Mon cm{{var, 1}};
            if (!polynomial::add_term(out, cm, c)) return std::nullopt;
            continue;
        }
        Mon nmon = mon; nmon[var] = it->second + 1;
        if (!polynomial::add_term(out, nmon, c / Rational{it->second + 1}))
            return std::nullopt;
    }
    return out;
}
auto poly_scaled(const CM& m, const Rational& f) -> std::optional<CM> {
    CM out;
    for (const auto& [mon, c] : m)
        if (c != Rational{0} &&
            !polynomial::add_term(out, mon, c * f))
            return std::nullopt;
    return out;
}
auto poly_sum(CM a, const CM& b) -> std::optional<CM> {
    for (const auto& [mon, c] : b)
        if (!polynomial::add_term(a, mon, c)) return std::nullopt;
    return std::optional<CM>(std::move(a));
}
auto poly_is_zero(const CM& m) -> bool {
    for (const auto& [mon, c] : m)
        if (c != Rational{0}) return false;
    return true;
}
// True when every monomial is var-free (i.e. P is a constant in `var`).
auto poly_is_constant(const CM& m, const std::string& var) -> bool {
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        if (mon.find(var) != mon.end()) return false;
    }
    return true;
}

// a*var + b as a fresh tree (a, b exact rationals).
auto affine_expr(const Rational& a, const Rational& b,
                 const std::string& var) -> UExpr {
    UExpr ax = (a == Rational{1}) ? var_node(var)
        : (a == Rational{0}) ? UExpr()
                             : mul2(number_rat(a), var_node(var));
    if (b == Rational{0}) return ax ? std::move(ax) : number_zero();
    if (!ax) return number_rat(b);
    return add2(std::move(ax), number_rat(b));
}

// ── 7.1 polynomial * exp(a*x+b) ─────────────────────────────────────────────
// S = sum_k sign_k * D_k / a^(k+1);  result = exp(a*x+b) * S.
auto poly_exp_parts(const CM& P, const Rational& a, const Rational& b,
                    const std::string& var) -> std::optional<UExpr> {
    if (a == Rational{0}) return std::nullopt;
    CM S;
    CM D = P;
    bool sign = true;
    Rational aipow = a;
    for (std::int64_t k = 0; k <= poly_degree(P, var); ++k) {
        Rational s = sign ? aipow : -aipow;
        auto sc = poly_scaled(D, Rational{1} / s);
        if (!sc) return std::nullopt;
        auto ns = poly_sum(std::move(S), std::move(*sc));
        if (!ns) return std::nullopt;
        S = std::move(*ns);
        auto nd = poly_deriv(D, var);
        if (!nd) return std::nullopt;
        D = std::move(*nd);
        sign = !sign;
        aipow = aipow * a;
        if (poly_is_zero(D)) break;
    }
    auto core = UExpr(from_polynomial(std::move(S))->clone());
    auto ex = apply1("exp", affine_expr(a, b, var));
    return mul2(std::move(ex), std::move(core));
}

// ── 7.1b polynomial * sin / * cos (mutual degree-decreasing recurrence) ──────
auto poly_trig_parts(const CM& P, const Rational& a, const Rational& b,
                     bool sine, const std::string& var)
    -> std::optional<UExpr> {
    if (a == Rational{0} || poly_is_zero(P)) return std::nullopt;
    const std::function<UExpr(CM, bool)> rec =
        [&](CM p, bool s) -> UExpr {
        if (poly_is_zero(p)) return number_zero();
        auto pprime = poly_deriv(p, var);
        UExpr other = pprime ? rec(std::move(*pprime), !s) : number_zero();
        // I_s pairs P with cos ; I_c pairs P with sin.
        auto trig = s ? apply1("cos", affine_expr(a, b, var))
                      : apply1("sin", affine_expr(a, b, var));
        UExpr first = div2(from_polynomial(p), number_rat(a));
        first = mul2(std::move(first), std::move(trig));
        UExpr second = div2(std::move(other), number_rat(a));
        // I_s = -P*cos/a + I_c(P')/a ;  I_c = P*sin/a - I_s(P')/a
        return s ? add2(E::neg(std::move(first)), std::move(second))
                 : sub2(std::move(first), std::move(second));
    };
    auto res = rec(P, sine);
    return algebra::simplify(std::move(res));
}

// ── 7.2 polynomial * log / * atan -> parts then rational remainder ──────────
auto poly_fn_parts(const CM& P, const UExpr& H, const std::string& var,
                   std::string condition) -> TermOutcome {
    auto Vi = poly_integ(P, var);
    if (!Vi) return TermOutcome{};
    auto V = from_polynomial(std::move(*Vi));
    auto dH = algebra::derivative(UExpr(H->clone()), var);
    if (!dH) return TermOutcome{};
    UExpr remainder = mul2(UExpr(V->clone()), std::move(dH));
    auto R = integrate_rational(*remainder, var);
    if (!R.fired || R.completion != IntegrationCompletion::Complete)
        return TermOutcome{};
    auto core = sub2(mul2(UExpr(V->clone()), UExpr(H->clone())),
                      std::move(R.primitive));
    TermOutcome o;
    o.primitive = algebra::simplify(std::move(core));
    o.completion = IntegrationCompletion::Complete;
    o.fired = true;
    o.coverage = IntegrationCoverage::ConditionalRegion;
    if (!condition.empty()) o.conditions.push_back(std::move(condition));
    return o;
}

// 7.2b  x^m * log(a*x+b),  m a literal negative integer (m != -1).
auto monomial_log_parts(const CM& P, const UExpr& H, const std::string& var,
                        std::string condition) -> TermOutcome {
    Rational c{0}; std::int64_t m = 0; bool ok = false;
    for (const auto& [mon, cc] : P) {
        auto it = mon.find(var);
        if (it != mon.end()) { c = cc; m = it->second; ok = true; }
    }
    if (!ok || m >= 0 || m == -1) return TermOutcome{};
    Rational mp1 = Rational{m + 1};
    auto term1 = div2(UExpr(H->clone()), number_rat(mp1));
    auto xterm = pow2(var_node(var), number_int(m + 1));
    auto inner = sub2(std::move(term1),
                      number_rat(Rational{1} / (mp1 * mp1)));
    auto body = mul2(std::move(xterm), std::move(inner));
    TermOutcome o;
    o.primitive = algebra::simplify(std::move(body));
    o.completion = IntegrationCompletion::Complete;
    o.fired = true;
    o.coverage = IntegrationCoverage::ConditionalRegion;
    if (!condition.empty()) o.conditions.push_back(std::move(condition));
    return o;
}

// ── 7.3 powers of log: L_0 = x ; L_k = x*log(x)^k - k*L_{k-1} ───────────────
auto log_power_parts(const UExpr& base, std::int64_t k,
                    const std::string& var, std::string condition)
    -> TermOutcome {
    UExpr L = var_node(var);  // L_0
    for (std::int64_t i = 1; i <= k; ++i) {
        auto xk = (i == 1) ? UExpr(base->clone())
                          : pow2(UExpr(base->clone()), number_int(i));
        auto xl = mul2(var_node(var), std::move(xk));
        auto prev = UExpr(L->clone());
        if (i != 1) prev = mul2(number_int(i), std::move(prev));
        L = sub2(std::move(xl), std::move(prev));
    }
    TermOutcome o;
    o.primitive = algebra::simplify(std::move(L));
    o.completion = IntegrationCompletion::Complete;
    o.fired = true;
    o.coverage = IntegrationCoverage::ConditionalRegion;
    if (!condition.empty()) o.conditions.push_back(std::move(condition));
    return o;
}

// ── 7.4 cyclic exp(a*x) * sin/cos(b*x) ──────────────────────────────────────
auto cyclic_exp_trig(const Rational& a, const Rational& b, bool sine,
                     const std::string& var) -> TermOutcome {
    auto den = number_rat(a * a + b * b);
    auto ex = apply1("exp", mul2(number_rat(a), var_node(var)));
    UExpr core;
    if (sine) {
        auto s = apply1("sin", mul2(number_rat(b), var_node(var)));
        auto c = apply1("cos", mul2(number_rat(b), var_node(var)));
        core = sub2(mul2(number_rat(a), std::move(s)),
                    mul2(number_rat(b), std::move(c)));
    } else {
        auto c = apply1("cos", mul2(number_rat(b), var_node(var)));
        auto s = apply1("sin", mul2(number_rat(b), var_node(var)));
        core = add2(mul2(number_rat(a), std::move(c)),
                    mul2(number_rat(b), std::move(s)));
    }
    TermOutcome o;
    o.primitive = div2(mul2(std::move(ex), std::move(core)), std::move(den));
    o.completion = IntegrationCompletion::Complete;
    o.fired = true;
    o.coverage = IntegrationCoverage::OriginalDomainCovered;
    return o;
}

// ── Product factor scan ──────────────────────────────────────────────────────
auto flatten_factors(const E& e, std::vector<const E*>& out) -> void {
    std::function<void(const E&)> rec = [&](const E& n) {
        if (n.op == E::Op::Mul && n.lhs && n.rhs) { rec(*n.lhs); rec(*n.rhs); }
        else out.push_back(&n);
    };
    rec(e);
}

auto try_parts(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};
    auto lim = PolyLimits::defaults();

    // 7.3: (log(affine))^k, k a positive integer.
    if (f.op == E::Op::Pow && f.lhs && f.rhs
        && f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "log")
        && f.lhs->args().size() == 1) {
        if (auto k = is_int_number(*f.rhs)) {
            if (*k >= 1) {
                Rational aa, bb;
                if (as_affine(*f.lhs->args()[0], var, aa, bb))
                    return log_power_parts(UExpr(f.lhs->clone()),
                                           *k, var,
                                           f.lhs->args()[0]->print() + " > 0");
            }
        }
    }

    // 7.2b over a monomial denominator: log(affine) / x^m  (m > 0).
    if (f.op == E::Op::Div && f.lhs && f.rhs
        && f.lhs->op == E::Op::Apply
        && (name_eq(f.lhs->name(), "log") || name_eq(f.lhs->name(), "atan"))
        && f.lhs->args().size() == 1) {
        int kind = name_eq(f.lhs->name(), "log") ? 4 : 5;
        Rational aa, bb;
        if (as_affine(*f.lhs->args()[0], var, aa, bb)) {
            const E& rhs = *f.rhs;
            std::int64_t m = 0; bool mono = false;
            if (rhs.op == E::Op::Pow && rhs.lhs && rhs.lhs->is_var(var)
                && rhs.rhs) {
                if (auto e = is_int_number(*rhs.rhs)) { m = *e; mono = *e > 0; }
            } else if (rhs.is_var(var)) { m = 1; mono = true; }
            if (mono && m > 0) {
                CM PM;
                Mon mm{{var, -m}};
                bool pmbuilt = polynomial::add_term(PM, mm, Rational{1});
                if (!pmbuilt) return o;
                UExpr H = (kind == 4)
                    ? apply1("log", affine_expr(aa, bb, var))
                    : apply1("atan", affine_expr(aa, bb, var));
                std::string cond = (kind == 4)
                    ? affine_expr(aa, bb, var)->print() + " > 0" : std::string{};
                auto out = monomial_log_parts(PM, H, var, std::move(cond));
                if (out.fired) return out;
            }
        }
    }

    std::vector<const E*> factors;
    if (f.op == E::Op::Mul) flatten_factors(f, factors);
    else factors.push_back(&f);
    // kind: 1=exp 2=sin 3=cos 4=log 5=atan.
    int kinds[6] = {0, 0, 0, 0, 0, 0};
    std::pair<Rational, Rational> aff[6] = {};
    UExpr poly;
    for (const E* g : factors) {
        if (g->op == E::Op::Apply && g->args().size() == 1) {
            Rational a, b;
            int kind = 0;
            if (name_eq(g->name(), "exp")) kind = 1;
            else if (name_eq(g->name(), "sin")) kind = 2;
            else if (name_eq(g->name(), "cos")) kind = 3;
            else if (name_eq(g->name(), "log")) kind = 4;
            else if (name_eq(g->name(), "atan")) kind = 5;
            if (kind && as_affine(*g->args()[0], var, a, b)) {
                kinds[kind]++; aff[kind] = {a, b}; continue;
            }
        }
        auto pe = UExpr(g->clone());
        poly = poly ? mul2(std::move(poly), std::move(pe)) : std::move(pe);
    }
    int n_special = kinds[1] + kinds[2] + kinds[3] + kinds[4] + kinds[5];
    if (n_special == 0) return o;  // no special factor: not a parts shape.

    // The remainder must be a polynomial in `var`.
    CM PM;
    UExpr cand = poly ? std::move(poly) : UExpr(number_int(1));
    if (!polynomial::try_to_polynomial(*cand, PM, lim)) return o;

    // 7.4 cyclic: an exp and a sin/cos, remainder a pure constant.
    if (kinds[1] >= 1 && (kinds[2] >= 1 || kinds[3] >= 1)
        && poly_is_constant(PM, var)) {
        bool sine = kinds[2] >= 1;
        auto& e = aff[1]; auto& t = aff[sine ? 2 : 3];
        if (e.second == Rational{0} && t.second == Rational{0}
            && e.first * e.first + t.first * t.first > Rational{0})
            return cyclic_exp_trig(e.first, t.first, sine, var);
    }

    int special = 0;
    for (int k = 1; k <= 5; ++k) if (kinds[k]) { special = k; break; }
    if (n_special != 1) return o;  // mixed kinds beyond the cyclic case.

    // 7.1 polynomial * exp.
    if (special == 1) {
        auto r = poly_exp_parts(PM, aff[1].first, aff[1].second, var);
        if (r) {
            o.primitive = std::move(*r);
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
            return o;
        }
    }
    // 7.1b polynomial * sin / cos.
    if (special == 2 || special == 3) {
        auto r = poly_trig_parts(PM, aff[special].first, aff[special].second,
                                 special == 2, var);
        if (r) {
            o.primitive = std::move(*r);
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
            return o;
        }
    }

    // 7.2 / 7.2b polynomial (or x^m) * log / atan.
    if (special == 4 || special == 5) {
        UExpr H = (special == 4)
            ? apply1("log", affine_expr(aff[4].first, aff[4].second, var))
            : apply1("atan", affine_expr(aff[5].first, aff[5].second, var));
        std::string cond = (special == 4)
            ? affine_expr(aff[4].first, aff[4].second, var)->print() + " > 0"
            : std::string{};
        if (poly_degree(PM, var) >= 0)
            return poly_fn_parts(PM, H, var, std::move(cond));
        if (special == 4)
            return monomial_log_parts(PM, H, var, std::move(cond));
    }
    return o;
}

// ── Transcendental × algebraic parts (T·A) ───────────────────────────────
// ∫T·A dx = T·V − ∫V·T′ dx with V = ∫A and T a single inverse-trig factor
// (asin/acos/atan). V and the residual are integrated by RECURSING into the
// public pipeline (preflight + differentiate-back validation included). The
// recursion is structurally bounded: A and V·T′ carry no transcendental
// factor, so this rule never re-fires on them (depth ≤ 2). If the residual
// does not integrate, the strategy DECLINES (TermOutcome cannot carry a
// custom residual), leaving an honest Unevaluated — never a fabricated
// primitive. This is the family behind ∫x·asin(x)/(1-x²)^(3/2)dx.

auto is_invtrig_factor(const E& n) -> bool {
    return n.op == E::Op::Apply && n.args().size() == 1
        && (name_eq(n.name(), "asin") || name_eq(n.name(), "acos") || name_eq(n.name(), "atan"));
}

// Rational value of a numeric exponent expression: the parser writes a
// fractional exponent as Div(int,int) (3/2) or Neg(Div(...)), not a Rational
// literal, so is_rational_number alone misses those.
auto exp_rat(const E& e) -> std::optional<Rational> {
    if (auto q = is_rational_number(e)) return q;
    if (e.op == E::Op::Div && e.lhs && e.rhs) {
        const auto a = is_int_number(*e.lhs);
        const auto b = is_int_number(*e.rhs);
        if (a && b && *b != 0) return Rational{*a, *b};
        return std::nullopt;
    }
    if (e.op == E::Op::Neg && e.lhs)
        if (auto q = exp_rat(*e.lhs))
            return Rational{-q->numerator(), q->denominator()};
    return std::nullopt;
}

// Normalize a product into coeff · Π base_i^e_i · (num_others/den_others):
// fold sqrt(w) into w^(1/2), turn Div into negative exponents, and merge
// powers of STRUCTURALLY EQUAL bases. This is what lets the residual V·T′
// (mixing the power rule's Pow form with the derivative engine's sqrt form)
// reach a shape the recursive integrator recognises — e.g.
// (1-x²)^(-1/2)·(1/sqrt(1-x²)) -> (1-x²)^(-1). A sum operand aborts (a sum
// is not a power product); the caller then best-effort simplifies the raw
// product and lets the recursive integrator's signed-term split handle it.
auto normalize_power_product(UExpr e) -> UExpr {
    Rational coeff{1};
    std::vector<UExpr> num_o, den_o;
    std::vector<std::pair<UExpr, Rational>> powers;   // (base, exp), unmerged
    bool abort = false;

    std::function<void(const E&, int)> walk = [&](const E& n, int sign) {
        if (abort) return;
        if (n.op == E::Op::Mul && n.lhs && n.rhs) {
            walk(*n.lhs, sign); walk(*n.rhs, sign); return;
        }
        if (n.op == E::Op::Div && n.lhs && n.rhs) {
            walk(*n.lhs, sign); walk(*n.rhs, -sign); return;
        }
        if (n.op == E::Op::Neg && n.lhs) {           // a factor of -1
            coeff = -coeff; walk(*n.lhs, sign); return;
        }
        if (n.op == E::Op::Add || n.op == E::Op::Sub) { abort = true; return; }
        if (auto q = is_rational_number(n)) {        // numeric coefficient
            coeff = coeff * Rational{q->numerator(), q->denominator()};
            return;
        }
        if (n.op == E::Op::Apply && name_eq(n.name(), "sqrt") && n.args().size() == 1) {
            powers.emplace_back(UExpr(n.args()[0]->clone()),
                                Rational{sign < 0 ? -1 : 1, 2});
            return;
        }
        if (n.op == E::Op::Pow && n.lhs && n.rhs) {
            if (auto q = exp_rat(*n.rhs)) {
                Rational ex = *q;
                if (sign < 0) ex = -ex;
                powers.emplace_back(UExpr(n.lhs->clone()), ex);
                return;
            }
        }
        (sign > 0 ? num_o : den_o).push_back(UExpr(n.clone()));
    };
    walk(*e, 1);
    if (abort) return algebra::simplify(std::move(e));   // best effort

    // Merge powers of structurally equal bases.
    std::vector<std::pair<UExpr, Rational>> merged;
    for (auto& [b, ex] : powers) {
        bool found = false;
        for (auto& [mb, me] : merged)
            if (algebra::structurally_equal(*mb, *b)) { me = me + ex; found = true; break; }
        if (!found) merged.emplace_back(std::move(b), ex);
    }

    UExpr acc = number_rat(coeff);
    for (auto& [b, ex] : merged) {
        if (ex == Rational{0}) continue;             // w^0 = 1
        acc = mul2(std::move(acc), pow2(UExpr(b->clone()), number_rat(ex)));
    }
    for (auto& o : num_o) acc = mul2(std::move(acc), std::move(o));
    for (auto& o : den_o) acc = div2(std::move(acc), std::move(o));
    return algebra::simplify(std::move(acc));
}

auto try_trans_parts(const E& f, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    // 1. Decompose f; require exactly one inverse-trig factor T.
    std::vector<UExpr> num_f, den_f;
    const E* T = nullptr;
    bool abort = false;
    std::function<void(const E&, int)> collect = [&](const E& n, int sign) {
        if (abort) return;
        if (n.op == E::Op::Mul && n.lhs && n.rhs) {
            collect(*n.lhs, sign); collect(*n.rhs, sign); return;
        }
        if (n.op == E::Op::Div && n.lhs && n.rhs) {
            collect(*n.lhs, sign); collect(*n.rhs, -sign); return;
        }
        if (n.op == E::Op::Neg && n.lhs) { collect(*n.lhs, sign); return; }
        if (n.op == E::Op::Add || n.op == E::Op::Sub) { abort = true; return; }
        if (is_invtrig_factor(n)) {
            if (T) { abort = true; return; }        // >1 transcendental: decline
            T = &n;
            return;
        }
        (sign > 0 ? num_f : den_f).push_back(UExpr(n.clone()));
    };
    collect(f, 1);
    if (abort || !T) return {};

    auto prod = [](std::vector<UExpr> v) -> UExpr {
        if (v.empty()) return number_int(1);
        UExpr a = std::move(v.front());
        for (size_t i = 1; i < v.size(); ++i)
            a = mul2(std::move(a), std::move(v[i]));
        return a;
    };
    UExpr A = den_f.empty()
        ? prod(std::move(num_f))
        : (num_f.empty() ? div2(number_int(1), prod(std::move(den_f)))
                         : div2(prod(std::move(num_f)), prod(std::move(den_f))));

    // 2. V = ∫A (recursive, validated). Require Complete — never fabricate.
    auto Vres = ::algebra::integrate(*A, var, IntegrationContext{},
                                     IntegrationOptions{});
    if (Vres.completion != C::Complete || !Vres.primitive) return {};

    // 3. T′ = derivative(T).
    auto Tp = algebra::derivative(UExpr(T->clone()), var);
    if (!Tp || Tp->is_zero()) return {};

    // 4. Residual = normalize(V · T′); integrate it recursively.
    UExpr VT = Expr::mul(UExpr(Vres.primitive->clone()), UExpr(Tp->clone()));
    UExpr res_expr = normalize_power_product(std::move(VT));
    auto Rres = ::algebra::integrate(*res_expr, var, IntegrationContext{},
                                     IntegrationOptions{});
    if (Rres.completion != C::Complete || !Rres.primitive) return {};  // decline

    // 5. Result = T·V − R (Complete). Merge the sub-results' conditions.
    TermOutcome o;
    UExpr TV = Expr::mul(UExpr(T->clone()), UExpr(Vres.primitive->clone()));
    o.primitive = algebra::simplify(
        Expr::sub(UExpr(TV->clone()), UExpr(Rres.primitive->clone())));
    o.completion = C::Complete;
    o.fired = true;
    for (auto& c : Vres.validity_conditions) o.conditions.push_back(c);
    for (auto& c : Rres.validity_conditions) o.conditions.push_back(c);
    o.coverage = o.conditions.empty()
        ? IntegrationCoverage::OriginalDomainCovered
        : IntegrationCoverage::ConditionalRegion;
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
