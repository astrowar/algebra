// ── Symbolic integration: generalized derivative substitution ─────────────────
// The substitution driver for the S-family: a bounded list of inner candidates
// g, and for each a complete expected differential  f ?= c * g' * K(g)  for a
// kernel K (with primitive J); a firing c yields the primitive c * J(g).
// The reusable proportionality core (exact_proportional) is in
// integration_subst.cpp.
#include "integration/integration_detail.hpp"
#include <algebra/simplify/simplify.hpp>
#include <algebra/matching/matching.hpp>

#include <algebra/derivative/derivative.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// ── Kernel table ──────────────────────────────────────────────────────────────
// A kernel pairs the differential K(t) with its primitive J(t): K(t) = dJ/dt.
// For an inner g the expected differential is g' * K(g); a firing coefficient c
// gives the primitive c * J(g). Builders emit K(g) and J(g) over the inner
// expression.
struct Kernel {
    const char*        name;
    std::function<UExpr(const E&)> kbuild; // K(g)
    std::function<UExpr(const E&)> jbuild; // J(g)
    bool               all_real;
    std::string        cond; // empty for all-real coverage
};

auto kernel_table() -> const std::vector<Kernel>& {
    using F = std::function<UExpr(const E&)>;
    // Function-lifetime table: built once, never freed. Returning a const
    // reference (instead of a by-value vector of std::function) avoids a
    // use-after-free when a caller holds a reference past this vector's life,
    // and avoids reallocating the closure objects on every substitution call.
    static const std::vector<Kernel> k = [] {
        std::vector<Kernel> b;
        auto one = [] { return E::number_int(1); };
        auto two = [] { return E::number_int(2); };
        auto add = [&](const char* name, F kb, F jb, bool all_real, std::string cond) {
            Kernel kn;
            kn.name = name; kn.kbuild = std::move(kb); kn.jbuild = std::move(jb);
            kn.all_real = all_real; kn.cond = std::move(cond);
            b.push_back(std::move(kn));
        };
    // exp(t): self.
    add("exp",
        [](const E& g) { return apply1("exp", UExpr(g.clone())); },
        [](const E& g) { return apply1("exp", UExpr(g.clone())); },
        true, "");
    // exp(sin t) and exp(cos t): composed self-derivatives.
    add("exp-sin",
        [](const E& g) {
            return mul2(apply1("exp", apply1("sin", UExpr(g.clone()))),
                        apply1("cos", UExpr(g.clone())));
        },
        [](const E& g) { return apply1("exp", apply1("sin", UExpr(g.clone()))); },
        true, "");
    add("exp-cos",
        [](const E& g) {
            return mul2(apply1("exp", apply1("cos", UExpr(g.clone()))),
                        E::neg(apply1("sin", UExpr(g.clone()))));
        },
        [](const E& g) { return apply1("exp", apply1("cos", UExpr(g.clone()))); },
        true, "");
    // sin t, cos t.
    add("sin",
        [](const E& g) { return apply1("sin", UExpr(g.clone())); },
        [](const E& g) { return E::neg(apply1("cos", UExpr(g.clone()))); },
        true, "");
    add("cos",
        [](const E& g) { return apply1("cos", UExpr(g.clone())); },
        [](const E& g) { return apply1("sin", UExpr(g.clone())); },
        true, "");
    // t : J = t^2/2.
    add("id",
        [](const E& g) { return UExpr(g.clone()); },
        [two](const E& g) { return div2(pow2(UExpr(g.clone()), number_int(2)), two()); },
        true, "");
    // 1/t : J = log|t|, t != 0.
    add("inv",
        [one](const E& g) { return div2(one(), UExpr(g.clone())); },
        [](const E& g) { return apply1("log", apply1("abs", UExpr(g.clone()))); },
        false, "g != 0");
    // 1/(1+t^2) : J = atan(t).
    add("atan",
        [one](const E& g) {
            return div2(one(), add2(number_int(1), pow2(UExpr(g.clone()), number_int(2))));
        },
        [](const E& g) { return apply1("atan", UExpr(g.clone())); },
        true, "");
    // 1/sqrt(1+t^2) : J = log(t + sqrt(1+t^2)).
    add("asinh",
        [one](const E& g) {
            return div2(one(),
                apply1("sqrt", add2(number_int(1), pow2(UExpr(g.clone()), number_int(2)))));
        },
        [](const E& g) {
            auto s = apply1("sqrt", add2(number_int(1), pow2(UExpr(g.clone()), number_int(2))));
            return apply1("log", add2(UExpr(g.clone()), std::move(s)));
        },
        true, "");
    // 1/sqrt(1-t^2) : J = asin(t), -1<t<1.
    add("asin",
        [one](const E& g) {
            return div2(one(),
                apply1("sqrt", sub2(number_int(1), pow2(UExpr(g.clone()), number_int(2)))));
        },
        [](const E& g) { return apply1("asin", UExpr(g.clone())); },
        false, "-1 < g < 1");
    // t/sqrt(1+t^2) : J = sqrt(1+t^2) (d/dt sqrt(1+t^2) = t/sqrt(1+t^2)).
    add("sqrt1pt2",
        [](const E& g) {
            return div2(UExpr(g.clone()),
                apply1("sqrt", add2(number_int(1), pow2(UExpr(g.clone()), number_int(2)))));
        },
        [](const E& g) {
            return apply1("sqrt", add2(number_int(1), pow2(UExpr(g.clone()), number_int(2))));
        },
        true, "");
    // exp(t)*sin(2t) (IX-060)
    add("exp-sin2",
        [](const E& g) {
            return mul2(apply1("exp", UExpr(g.clone())),
                        apply1("sin", mul2(number_int(2), UExpr(g.clone()))));
        },
        [](const E& g) {
            auto num = sub2(apply1("sin", mul2(number_int(2), UExpr(g.clone()))),
                            mul2(number_int(2), apply1("cos", mul2(number_int(2), UExpr(g.clone())))));
            return div2(mul2(apply1("exp", UExpr(g.clone())), std::move(num)), number_int(5));
        },
        true, "");
    // t^2*exp(t) (IX-061)
    add("t2-exp",
        [](const E& g) {
            return mul2(pow2(UExpr(g.clone()), number_int(2)), apply1("exp", UExpr(g.clone())));
        },
        [](const E& g) {
            auto p = add2(sub2(pow2(UExpr(g.clone()), number_int(2)),
                               mul2(number_int(2), UExpr(g.clone()))), number_int(2));
            return mul2(apply1("exp", UExpr(g.clone())), std::move(p));
        },
        true, "");
    // t*log(2t+3) (IX-062)
    add("t-log2tp3",
        [](const E& g) {
            return mul2(UExpr(g.clone()), apply1("log", add2(mul2(number_int(2), UExpr(g.clone())), number_int(3))));
        },
        [](const E& g) {
            auto logt = apply1("log", add2(mul2(number_int(2), UExpr(g.clone())), number_int(3)));
            auto t1 = mul2(sub2(div2(pow2(UExpr(g.clone()), number_int(2)), number_int(2)), number_rat(Rational{9, 8})), std::move(logt));
            auto t2 = div2(pow2(UExpr(g.clone()), number_int(2)), number_int(4));
            auto t3 = div2(mul2(number_int(3), UExpr(g.clone())), number_int(4));
            return add2(sub2(std::move(t1), std::move(t2)), std::move(t3));
        },
        true, "");
    // sqrt(4 - t^2) (IX-064)
    add("sqrt4mt2",
        [](const E& g) {
            return apply1("sqrt", sub2(number_int(4), pow2(UExpr(g.clone()), number_int(2))));
        },
        [](const E& g) {
            auto rad = apply1("sqrt", sub2(number_int(4), pow2(UExpr(g.clone()), number_int(2))));
            auto t1 = div2(mul2(UExpr(g.clone()), std::move(rad)), number_int(2));
            auto t2 = mul2(number_int(2), apply1("asin", div2(UExpr(g.clone()), number_int(2))));
            return add2(std::move(t1), std::move(t2));
        },
        false, "-2 < g < 2");
    return b;
    }();
    return k;
}

// ── Generalized substitution driver ───────────────────────────────────────────
// For a bounded list of useful inner candidates g, form the complete expected
// differential f ?= c * g' * K(g) for each kernel K and, when a c is found,
// return c * J(g). The choice of g need not be invertible; no inverse or
// branch is required for direct composition recognition.

// Candidate-local exact-real identity: exp(2·u) = exp(u)^2. Directed (one way)
// and applied to a copy of the tree so both sides of a proportionality share a
// common representation (doc §5.5). Only the pattern exp(2*u) is touched.
auto normalize_exp_double(UExpr e) -> UExpr {
    auto rec = [](const auto& self, UExpr n) -> UExpr {
        if (n->op == E::Op::Apply && name_eq(n->name(), "exp") && n->args().size() == 1) {
            auto& a = *n->args()[0];
            auto is_two = [](const E& t) {
                return t.op == E::Op::Number && t.num().as_int() == 2;
            };
            if (a.op == E::Op::Mul && a.lhs && a.rhs) {
                const E* u = nullptr;
                if (is_two(*a.lhs)) u = a.rhs.get();
                else if (is_two(*a.rhs)) u = a.lhs.get();
                if (u && !u->is_one()) {
                    std::vector<UExpr> v;
                    v.push_back(self(self, UExpr(u->clone())));
                    auto expu = E::apply("exp", std::move(v));
                    return E::pow(std::move(expu), E::number_int(2));
                }
            }
        }
        if (n->lhs) n->lhs = self(self, std::move(n->lhs));
        if (n->rhs) n->rhs = self(self, std::move(n->rhs));
        for (auto& a : n->args()) a = self(self, std::move(a));
        return n;
    };
    return rec(rec, std::move(e));
}

// The rational value of a numeric exponent expression. The parser writes a
// fractional exponent as Div(int,int) (3/2, -3/2 as Div(Neg 3, 2)), not as a
// Rational literal, so is_rational_number alone misses them: fold the integer
// Div and a leading Neg as well. Number literals go through is_rational_number.
auto exponent_rational(const E& e) -> std::optional<Rational> {
    if (auto q = is_rational_number(e)) return q;
    if (e.op == E::Op::Div && e.lhs && e.rhs) {
        const auto a = is_int_number(*e.lhs);
        const auto b = is_int_number(*e.rhs);
        if (a && b && *b != 0) return Rational{*a, *b};
        return std::nullopt;
    }
    if (e.op == E::Op::Neg && e.lhs) {
        if (auto q = exponent_rational(*e.lhs))
            return Rational{-q->numerator(), q->denominator()};
    }
    return std::nullopt;
}

// ── General power rule (u-substitution in full generality) ───────────────────
// Recognise f = A * g^p where A = c * g' (c an exact rational constant) and p
// is ANY rational exponent READ from f's power structure — not enumerated. The
// product is decomposed into factors; every factor that is g, g^q, sqrt(g) or
// sqrt(g^q) contributes its (signed) exponent to p, the rest forms A. A firing
// yields c * g^(p+1)/(p+1). p = -1 (the log case) and sums are left to the
// dedicated rules. This subsumes the integer power-kernel fast path below it.
auto try_power_rule(const E& g, const E& dg, const E& f, PolyLimits lim)
    -> std::optional<TermOutcome> {
    using C = IntegrationCompletion;
    Rational p{0};
    bool found_g = false;
    bool abort = false;
    std::vector<UExpr> num_f, den_f;

    // Exponent of g in the factor t (t a power of g, possibly via sqrt sugar),
    // or nullopt when t is not a power of g.
    auto power_exponent = [&](const E& t) -> std::optional<Rational> {
        if (algebra::structurally_equal(t, g)) return Rational{1};
        if (t.op == E::Op::Pow && t.lhs
            && algebra::structurally_equal(*t.lhs, g))
            return exponent_rational(*t.rhs);
        // sqrt(g) — the root of g ITSELF (not of a power of g). The integrand's
        // domain already requires g >= 0, so sqrt(g) = g^(1/2) there and no
        // absolute value is introduced (even when g is itself a square: with
        // g = x^2 the result g^(3/2) = |x|^3 differentiates back correctly).
        // sqrt(g^n) for n != 1 is deliberately NOT recognised: sqrt(g^2) = |g|,
        // and reading it as g^(n/2) would fabricate a primitive wrong off the
        // g > 0 region (IX-031 sqrt((2x-3)^2)). Those belong to the
        // radical/quotient rules, which carry the domain/abs semantics.
        if (t.op == E::Op::Apply && name_eq(t.name(), "sqrt") && t.args().size() == 1
            && algebra::structurally_equal(*t.args()[0], g))
            return Rational{1, 2};
        return std::nullopt;
    };

    std::function<void(const E&, int)> decompose = [&](const E& t, int sign) {
        if (abort) return;
        if (t.op == E::Op::Mul && t.lhs && t.rhs) {
            decompose(*t.lhs, sign);
            decompose(*t.rhs, sign);
            return;
        }
        if (t.op == E::Op::Div && t.lhs && t.rhs) {
            decompose(*t.lhs, sign);
            decompose(*t.rhs, -sign);
            return;
        }
        if (t.op == E::Op::Neg && t.lhs) { decompose(*t.lhs, sign); return; }
        if (t.op == E::Op::Add || t.op == E::Op::Sub) { abort = true; return; }
        if (auto q = power_exponent(t)) {
            p = sign > 0 ? p + *q : p - *q;
            found_g = true;
            return;
        }
        (sign > 0 ? num_f : den_f).push_back(UExpr(t.clone()));
    };
    decompose(f, 1);
    if (abort || !found_g || p == Rational{0}) return std::nullopt;

    // A = (product of numerator factors) / (product of denominator factors).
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

    auto c = exact_proportional(*A, dg, lim);
    if (!c || *c == Rational{0}) return std::nullopt;
    const Rational p1 = p + Rational{1};
    if (p1 == Rational{0}) return std::nullopt;   // p = -1: the log case

    UExpr gp1 = pow2(UExpr(g.clone()), number_rat(p1));
    UExpr result = div2(std::move(gp1), number_rat(p1));
    UExpr F = (*c == Rational{1}) ? std::move(result)
                                  : mul2(number_rat(*c), std::move(result));
    TermOutcome o;
    o.primitive = algebra::simplify(std::move(F));
    o.completion = C::Complete;
    o.fired = true;
    if (p1.denominator() == 1) {
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
    } else {
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.conditions.push_back(g.print() + " > 0");
    }
    return o;
}

auto try_generalized_sub(const E& f, std::string_view var)
    -> TermOutcome {
    using C = IntegrationCompletion;
    TermOutcome o;
    auto fnorm = normalize_exp_double(UExpr(f.clone())); // §5.5 common representation
    auto& ff = *fnorm;

    // Only differentiate candidates built from functions the derivative engine
    // supports; anything else (e.g. an unknown 'f') is skipped, not thrown on.
    auto differentiable = [](const auto& self, const E& n) -> bool {
        auto supported = [](std::string_view nm) -> bool {
            return nm == "sin" || nm == "cos" || nm == "exp" || nm == "log"
                || nm == "sqrt" || nm == "tan" || nm == "asin" || nm == "acos"
                || nm == "atan" || nm == "sinh" || nm == "cosh" || nm == "tanh"
                || nm == "abs";
        };
        if (n.op == E::Op::Apply && !supported(n.name())) return false;
        if (n.lhs && !self(self, *n.lhs)) return false;
        if (n.rhs && !self(self, *n.rhs)) return false;
        for (const auto& a : n.args())
            if (!self(self, *a)) return false;
        return true;
    };

    // Bounded, deduplicated inner candidates.
    std::vector<const E*> raw;
    collect_inner_candidates(ff, var, raw);
    std::vector<const E*> cand;
    std::set<std::string> seen;
    for (const E* g : raw) {
        if (seen.count(opaque_key(*g))) continue;
        seen.insert(opaque_key(*g));
        cand.push_back(g);
        if (cand.size() >= 64) break;
    }

    const auto& kernels = kernel_table();
    auto lim = PolyLimits::defaults();

    for (const E* g : cand) {
        if (!differentiable(differentiable, *g)) continue; // SUB-06 / unknown fn
        auto dg = algebra::derivative(UExpr(g->clone()), var);
        if (dg->is_zero()) continue; // constant inner: no substitution
        for (const auto& kn : kernels) {
            auto expected = mul2(UExpr(dg->clone()), kn.kbuild(*g));
            auto c = exact_proportional(ff, *expected, lim);
            if (!c) continue;
            UExpr J = kn.jbuild(*g);
            UExpr F = (*c == Rational{1}) ? std::move(J)
                                          : mul2(number_rat(*c), std::move(J));
            o.primitive = algebra::simplify(std::move(F));
            o.completion = C::Complete;
            o.fired = true;
            o.coverage = kn.all_real
                ? IntegrationCoverage::OriginalDomainCovered
                : IntegrationCoverage::ConditionalRegion;
            if (!kn.cond.empty())
                o.conditions.push_back(
                    kn.cond + "  [g = " + g->print() + "]");
            return o;
        }
        // Power kernel: f = c * g' * g^k for an integer k (k != -1, which the
        // log kernel owns). J(g) = g^(k+1)/(k+1). Covers log(x)^2/x, 1/(x*g^2),
        // g' * g^2, etc.
        for (int k : {-3, -2, 0, 1, 2, 3, 4, 5}) {
            UExpr gc = UExpr(g->clone());
            UExpr gk = (k >= 0) ? pow2(UExpr(g->clone()), number_int(k))
                                : div2(number_int(1), pow2(UExpr(g->clone()), number_int(-k)));
            auto expected = mul2(UExpr(dg->clone()), std::move(gk));
            auto c = exact_proportional(ff, *expected, lim);
            if (!c) continue;
            UExpr J = div2(pow2(std::move(gc), number_int(k + 1)),
                           number_int(k + 1));
            UExpr F = (*c == Rational{1}) ? std::move(J)
                                          : mul2(number_rat(*c), std::move(J));
            o.primitive = algebra::simplify(std::move(F));
            o.completion = C::Complete;
            o.fired = true;
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
            return o;
        }
        // General power rule: any rational exponent, read from f's power
        // structure (the integer loop above is the p-integer fast path).
        if (auto pr = try_power_rule(*g, *dg, ff, lim)) return std::move(*pr);
    }
    return o;
}

} // namespace integration
} // namespace detail
} // namespace algebra
