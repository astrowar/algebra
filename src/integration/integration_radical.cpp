// ── Symbolic integration: real radical kernels (Gate 5) ───────────────────────
// K-family (051, 053, 056-058) plus the x^2-c^2 order (IN-50). A narrow lookup
// of the real radical-kernel shapes of the doc's table 8.1, each matched on its
// exact tree form and dispatched to its closed primitive with the correct
// region condition. The operand ORDER of a Sub selects the primitive — this is
// what classify_quad reports, and collapsing the two Sub orders was the
// fabrication bug IN-50 pins (asin sent to x^2-c^2, whose domain is disjoint):
//   1/sqrt(c^2 - x^2)         -> asin(x/c)                 |x|<c
//   1/sqrt(x^2 + c^2)         -> log(x + sqrt(x^2+c^2))   all real
//   1/sqrt(x^2 - c^2)         -> acosh(x/c)                x>c      (IN-50)
//   1/(x*sqrt(x^2-1))         -> acos(1/x)                 x>1
//   sqrt(1 - x^2)            -> (x*sqrt(1-x^2)+asin(x))/2 |x|<1
//   sqrt(x^2 - 1)            -> (x*sqrt(x^2-1)-acosh(x))/2 x>1      (IN-50c)
//   x^2/sqrt(1 - x^2)         -> (asin(x)-x*sqrt(1-x^2))/2 |x|<1
//   x^2/sqrt(x^2 - 1)         -> (x*sqrt(x^2-1)+acosh(x))/2 x>1     (IN-50d)
// The 1-x^2 order of 1/(x*sqrt(.)) declines honestly (acos(1/x) is wrong there).
// The sqrt(x) substitution for 054/055 is a dedicated variable change handled
// by try_sqrt_sub (below).
#include "integration/integration_detail.hpp"

#include <algebra/rational/rational_extract.hpp>
#include <algebra/simplify/simplify.hpp>

#include <cctype>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// e is Apply("sqrt", single-argument); return the argument as a fresh tree.
auto sqrt_arg(const E& e) -> std::optional<UExpr> {
    if (e.op != E::Op::Apply || !name_eq(e.name(), "sqrt") || e.args().size() != 1)
        return std::nullopt;
    return UExpr(e.args()[0]->clone());
}
auto is_var_sq(const E& e, const std::string& var) -> bool {
    auto k = is_int_number(e);
    return e.op == E::Op::Pow && e.lhs && e.rhs
        && e.lhs->is_var(var) && k && *k == 2;
}
auto is_var_sq_node(const E& e, const std::string& var) -> bool {
    if (e.op != E::Op::Pow || !e.lhs || !e.rhs) return false;
    auto k = is_int_number(*e.rhs);
    return e.lhs->is_var(var) && k && *k == 2;
}
// e is a positive integer/constant leaf; return its value.
auto const_val(const E& e) -> std::optional<Rational> {
    if (e.op != E::Op::Number) return std::nullopt;
    auto iv = e.num().as_int();
    if (iv && *iv > 0) return Rational{*iv};
    return std::nullopt;
}
// How a sqrt argument's quadratic decomposes. The operand ORDER of a Sub is
// what separates the first two shapes: c - x^2 integrates to asin, x^2 - c to
// acosh/log. The old const_and_varsq matched {const, x^2} in either order and
// collapsed them, sending x^2 - c down the asin branch — the fabrication bug
// pinned by IN-50 (asin(x/2) for 1/sqrt(x^2-4): disjoint domains).
enum class QuadForm { None, ConstMinusSq, SqMinusConst, SqPlusConst };

// Classify s as exactly c - x^2, x^2 - c, or x^2 + c (c > 0 an integer
// constant), reporting which form and the constant. nullopt for any other shape.
auto classify_quad(const E& s, const std::string& var)
    -> std::optional<std::pair<QuadForm, Rational>> {
    if (!s.lhs || !s.rhs) return std::nullopt;
    if (s.op == E::Op::Add) {
        if (is_var_sq_node(*s.rhs, var)) {
            if (auto c = const_val(*s.lhs)) return std::make_pair(QuadForm::SqPlusConst, *c);
        } else if (is_var_sq_node(*s.lhs, var)) {
            if (auto c = const_val(*s.rhs)) return std::make_pair(QuadForm::SqPlusConst, *c);
        }
    } else if (s.op == E::Op::Sub) {
        if (is_var_sq_node(*s.rhs, var)) {                    // c - x^2
            if (auto c = const_val(*s.lhs)) return std::make_pair(QuadForm::ConstMinusSq, *c);
        }
        if (is_var_sq_node(*s.lhs, var)) {                    // x^2 - c
            if (auto c = const_val(*s.rhs)) return std::make_pair(QuadForm::SqMinusConst, *c);
        }
    }
    return std::nullopt;
}
auto cnode(const Rational& c2) -> UExpr {
    return apply1("sqrt", number_rat(c2));
}

auto try_radical(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};
    auto finish_cond = [&](std::string c) {
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions.push_back(std::move(c));
    };

    // 1/sqrt(quadratic): three distinct primitives, chosen by operand order.
    //   c - x^2  ->  asin(x/sqrt(c))          |x| < sqrt(c)
    //   x^2 + c  ->  log(x + sqrt(x^2 + c))   all real
    //   x^2 - c  ->  acosh(x/sqrt(c))         x > sqrt(c)   (IN-50)
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs) {
        if (auto arg = sqrt_arg(*f.rhs)) {
            if (auto q = classify_quad(**arg, var)) {
                auto [form, c2] = *q;
                if (form == QuadForm::ConstMinusSq) {
                    o.primitive = apply1("asin",
                        div2(var_node(var), cnode(c2)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::ConditionalRegion;
                    o.conditions.push_back((*arg)->print() + " > 0   [-c < " +
                                          var + " < c]");
                    return o;
                }
                if (form == QuadForm::SqPlusConst) {
                    auto sq = apply1("sqrt", std::move(*arg));
                    o.primitive = apply1("log",
                        add2(var_node(var), std::move(sq)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    return o;
                }
                if (form == QuadForm::SqMinusConst) {
                    o.primitive = apply1("acosh",
                        div2(var_node(var), cnode(c2)));
                    o.completion = C::Complete; o.fired = true;
                    o.coverage = IntegrationCoverage::ConditionalRegion;
                    o.conditions.push_back((*arg)->print() + " > 0   and   " +
                                          var + " > 0   [acosh branch]");
                    return o;
                }
            }
        }
    }

    // 1/(x*sqrt(x^2 - 1))  ->  acos(1/x),  x > 1.
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Mul && f.rhs->lhs && f.rhs->rhs) {
        const E* xnode = nullptr; UExpr sqarg;
        auto scan = [&](const E& a, const E& b) {
            if (a.is_var(var) && b.op == E::Op::Apply && name_eq(b.name(), "sqrt")
                && b.args().size() == 1) { xnode = &a; sqarg = UExpr(b.args()[0]->clone()); }
            else if (b.is_var(var) && a.op == E::Op::Apply && name_eq(a.name(), "sqrt")
                     && a.args().size() == 1) { xnode = &b; sqarg = UExpr(a.args()[0]->clone()); }
        };
        scan(*f.rhs->lhs, *f.rhs->rhs);
        if (xnode && sqarg) {
            if (auto q = classify_quad(*sqarg, var)) {
                auto [form, c2] = *q;
                // Only the x^2-1 order has acos(1/x) as its primitive; the
                // 1-x^2 order declines honestly instead of fabricating (IN-50e).
                if (form == QuadForm::SqMinusConst && c2 == Rational{1}) {
                    o.primitive = apply1("acos",
                        div2(number_int(1), var_node(var)));
                    finish_cond(var + " > 1");
                    return o;
                }
            }
        }
    }

    // sqrt(1 - x^2)  ->  (x*sqrt(1-x^2) + asin(x))/2,   |x| < 1.
    // sqrt(x^2 - 1)  ->  (x*sqrt(x^2-1) - acosh(x))/2,   x > 1.   (IN-50c)
    if (auto arg = sqrt_arg(f)) {
        if (auto q = classify_quad(**arg, var)) {
            auto [form, c2] = *q;
            if (c2 == Rational{1}) {
                if (form == QuadForm::ConstMinusSq) {
                    auto s = apply1("sqrt", std::move(*arg));
                    auto num = add2(mul2(var_node(var), std::move(s)),
                                    apply1("asin", var_node(var)));
                    o.primitive = div2(std::move(num), number_int(2));
                    finish_cond("-1 < " + var + " < 1");
                    return o;
                }
                if (form == QuadForm::SqMinusConst) {
                    auto s = apply1("sqrt", std::move(*arg));
                    auto num = sub2(mul2(var_node(var), std::move(s)),
                                    apply1("acosh", var_node(var)));
                    o.primitive = div2(std::move(num), number_int(2));
                    finish_cond(var + " > 1");
                    return o;
                }
            }
        }
    }

    // x^2/sqrt(1 - x^2)  ->  (asin(x) - x*sqrt(1-x^2))/2,   |x| < 1.
    // x^2/sqrt(x^2 - 1)  ->  (x*sqrt(x^2-1) + acosh(x))/2,   x > 1.   (IN-50d)
    if (f.op == E::Op::Div && f.lhs && f.rhs && is_var_sq_node(*f.lhs, var)) {
        if (auto arg = sqrt_arg(*f.rhs)) {
            if (auto q = classify_quad(**arg, var)) {
                auto [form, c2] = *q;
                if (c2 == Rational{1}) {
                    if (form == QuadForm::ConstMinusSq) {
                        auto s = apply1("sqrt", std::move(*arg));
                        auto num = sub2(apply1("asin", var_node(var)),
                                        mul2(var_node(var), std::move(s)));
                        o.primitive = div2(std::move(num), number_int(2));
                        finish_cond("-1 < " + var + " < 1");
                        return o;
                    }
                    if (form == QuadForm::SqMinusConst) {
                        auto s = apply1("sqrt", std::move(*arg));
                        auto num = add2(mul2(var_node(var), std::move(s)),
                                        apply1("acosh", var_node(var)));
                        o.primitive = div2(std::move(num), number_int(2));
                        finish_cond(var + " > 1");
                        return o;
                    }
                }
            }
        }
    }
    return o;
}

// ── 8.2  the sqrt(x) substitution (u = sqrt(x), x = u^2, dx = 2u du) ─────────
// Applied only where the integrand is a rational function of x and sqrt(x)
// with x>0, so the change of variable is exact on the declared region.
//   sqrt(x)/(1+x)     -> u: 2u^2/(1+u^2) -> 2u - 2atan(u) -> 2(sqrt(x)-atan(sqrt(x)))
//   1/(sqrt(x)(1+x))  -> u: 2/(1+u^2)    -> 2atan(u)      -> 2*atan(sqrt(x))
auto try_sqrt_sub(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};

    // A denominator of the form (1 + x) in the x-domain (becomes 1 + u^2
    // after u = sqrt(x)).
    auto denom_is_one_plus_x = [&](const E& d) -> bool {
        if (d.op != E::Op::Add || !d.lhs || !d.rhs) return false;
        auto one = [](const E& s) { return s.is_one(); };
        auto xv  = [&](const E& s) { return s.is_var(var); };
        return (one(*d.lhs) && xv(*d.rhs)) || (xv(*d.lhs) && one(*d.rhs));
    };

    UExpr u = apply1("sqrt", var_node(var));  // u = sqrt(x)
    auto u2 = UExpr(u->clone());

    // 054: sqrt(x)/(1+x)  --  numerator is sqrt(x), denom (1 + x).
    if (f.op == E::Op::Div && f.lhs && f.rhs
        && f.lhs->op == E::Op::Apply && name_eq(f.lhs->name(), "sqrt")
        && f.lhs->args().size() == 1 && f.lhs->args()[0]->is_var(var)
        && denom_is_one_plus_x(*f.rhs)) {
        // 2u^2/(1+u^2)  ->  2u - 2atan(u)
        auto num = sub2(mul2(number_int(2), std::move(u2)),
                        mul2(number_int(2), apply1("atan", UExpr(u->clone()))));
        o.primitive = std::move(num);
        o.completion = C::Complete; o.fired = true;
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions.push_back(var + " > 0");
        return o;
    }

    // 055: 1/(sqrt(x)*(1+x))  --  2/(1+u^2)  ->  2atan(u)
    if (f.op == E::Op::Div && f.lhs && f.lhs->is_one() && f.rhs
        && f.rhs->op == E::Op::Mul && f.rhs->lhs && f.rhs->rhs) {
        const E* sq = nullptr; const E* den = nullptr;
        auto scan = [&](const E& a, const E& b) {
            bool a_is_sqrt_x = a.op == E::Op::Apply && name_eq(a.name(), "sqrt")
                && a.args().size() == 1 && a.args()[0]->is_var(var);
            bool b_is_sqrt_x = b.op == E::Op::Apply && name_eq(b.name(), "sqrt")
                && b.args().size() == 1 && b.args()[0]->is_var(var);
            if (a_is_sqrt_x && denom_is_one_plus_x(b)) { sq = &a; den = &b; }
            else if (b_is_sqrt_x && denom_is_one_plus_x(a)) { sq = &b; den = &a; }
        };
        scan(*f.rhs->lhs, *f.rhs->rhs);
        if (sq && den) {
            o.primitive = mul2(number_int(2),
                               apply1("atan", UExpr(u->clone())));
            o.completion = C::Complete; o.fired = true;
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions.push_back(var + " > 0");
            return o;
        }
    }
    return o;
}

// ── 8.2b Euler-style rationalizing substitution (stage 9, IN-49) ─────────────
// ∫ R(x, sqrt(x)) dx with x = u^2, sqrt(x) = u, dx = 2u du becomes a rational
// integral in u; integrate_rational finishes it and u = sqrt(x) goes back.
// Narrow on purpose: the integrand must be built from numbers, x, sqrt(x),
// the four arithmetic operations and powers — anything else (other kernels,
// sqrt of a non-x argument) declines honestly. The narrow 054/055 shapes keep
// their dedicated rule above; this is the general fallback for the family.
auto try_euler_sub(const E& f, std::string_view var_sv) -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    const std::string var{var_sv};

    // The rule only owns integrands that actually contain sqrt(x); plain
    // rational functions belong to integrate_rational (earlier in dispatch).
    std::function<bool(const E&)> has_sqrt_var = [&](const E& n) -> bool {
        if (n.op == E::Op::Apply && name_eq(n.name(), "sqrt") && n.args().size() == 1
            && n.args()[0]->is_var(var))
            return true;
        if (n.lhs && has_sqrt_var(*n.lhs)) return true;
        if (n.rhs && has_sqrt_var(*n.rhs)) return true;
        for (const auto& a : n.args())
            if (has_sqrt_var(*a)) return true;
        return false;
    };
    if (!has_sqrt_var(f)) return o;

    // Fresh internal name for u that cannot collide with a free variable
    // (never substitute over a user symbol — Plano §substitution guidance).
    std::string uname = "u";
    for (int i = 1; i < 64; ++i) {
        bool clash = false;
        for (const auto& v : f.free_variables())
            if (v == uname) { clash = true; break; }
        if (!clash) break;
        uname = "u" + std::to_string(i + 1);
    }
    auto u_node = [&]() { return var_node(uname); };

    // Rewrite the integrand into the u-world; a null result declines.
    std::function<UExpr(const E&)> to_u = [&](const E& n) -> UExpr {
        if (n.op == E::Op::Number) return UExpr(n.clone());
        if (n.op == E::Op::Variable) {
            if (name_eq(n.name(), var)) return pow2(u_node(), number_int(2)); // x = u^2
            return UExpr(n.clone());                                   // parameter: keep
        }
        if (n.op == E::Op::Apply && name_eq(n.name(), "sqrt") && n.args().size() == 1) {
            if (n.args()[0]->is_var(var)) return u_node();  // sqrt(x) = u
            return UExpr();                                 // sqrt(g(x)): decline
        }
        if (n.op == E::Op::Neg && n.lhs) {
            auto l = to_u(*n.lhs);
            return l ? E::neg(std::move(l)) : UExpr();
        }
        if (n.lhs && n.rhs) {
            auto l = to_u(*n.lhs), r = to_u(*n.rhs);
            if (!l || !r) return UExpr();
            switch (n.op) {
                case E::Op::Add: return add2(std::move(l), std::move(r));
                case E::Op::Sub: return sub2(std::move(l), std::move(r));
                case E::Op::Mul: return mul2(std::move(l), std::move(r));
                case E::Op::Div: return div2(std::move(l), std::move(r));
                case E::Op::Pow: return pow2(std::move(l), std::move(r));
                default: return UExpr();
            }
        }
        return UExpr();   // unknown shape (other kernels): decline
    };

    auto g = to_u(f);
    if (!g) return o;
    // dx = 2u du
    auto hu = mul2(std::move(g), mul2(number_int(2), u_node()));

    auto ri = integrate_rational(*hu, uname);
    if (!ri.fired || ri.completion != C::Complete || !ri.primitive) return o;

    // Back-substitute u = sqrt(x) and carry the pole conditions across.
    // NOTE: algebra::replace only walks lhs/rhs (it never descends into
    // Apply args), so the substitution is done here with a full walk.
    std::function<UExpr(const E&)> back = [&](const E& n) -> UExpr {
        if (n.op == E::Op::Variable && name_eq(n.name(), uname))
            return apply1("sqrt", var_node(var));
        if (n.lhs || n.rhs || !n.args().empty()) {
            UExpr out;
            if (n.op == E::Op::Neg && n.lhs) {
                out = E::neg(back(*n.lhs));
            } else if (n.lhs && n.rhs) {
                auto l = back(*n.lhs), r = back(*n.rhs);
                switch (n.op) {
                    case E::Op::Add: out = add2(std::move(l), std::move(r)); break;
                    case E::Op::Sub: out = sub2(std::move(l), std::move(r)); break;
                    case E::Op::Mul: out = mul2(std::move(l), std::move(r)); break;
                    case E::Op::Div: out = div2(std::move(l), std::move(r)); break;
                    case E::Op::Pow: out = pow2(std::move(l), std::move(r)); break;
                    default: out = UExpr(n.clone()); break;
                }
            } else {
                std::vector<UExpr> args;
                bool ok = true;
                for (const auto& a : n.args()) {
                    auto na = back(*a);
                    if (!na) { ok = false; break; }
                    args.push_back(std::move(na));
                }
                if (ok)
                    out = E::apply(n.name(), std::move(args));
                else
                    out = UExpr(n.clone());
            }
            if (out) return out;
        }
        return UExpr(n.clone());
    };
    auto prim = back(*ri.primitive);
    o.primitive = algebra::simplify(std::move(prim));
    o.completion = C::Complete; o.fired = true;
    o.coverage = IntegrationCoverage::ConditionalRegion;
    o.conditions.push_back(var + " > 0");
    // The backend's condition strings speak in u; rewrite the token to
    // sqrt(x) so the reported region is about the original variable.
    for (const auto& c : ri.conditions) {
        std::string out;
        std::size_t i = 0;
        while (i < c.size()) {
            if (std::isalnum(static_cast<unsigned char>(c[i])) || c[i] == '_') {
                std::size_t j = i;
                while (j < c.size() &&
                       (std::isalnum(static_cast<unsigned char>(c[j])) || c[j] == '_'))
                    ++j;
                if (c.compare(i, j - i, uname) == 0)
                    out += "sqrt(" + var + ")";
                else
                    out.append(c, i, j - i);
                i = j;
            } else {
                out += c[i];
                ++i;
            }
        }
        o.conditions.push_back(std::move(out));
    }
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
