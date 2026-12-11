// ── Definitions for <algebra/expr_eval.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <expr.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/expr/expr.hpp>
#include <algebra/expr/expr_eval.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <string>
#include <string_view>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::expr {
namespace fl = algebra::funclib;


// Exact integer q-th root (checked) or nullopt. q >= 1, x >= 0. q == 2 reuses
// isqrt; larger q verifies an estimate and its neighbours, so a false positive
// is impossible and mul_overflow keeps the trial power bounded.
auto iroot(std::int64_t x, std::int64_t q) -> std::optional<std::int64_t> {
    if (x < 0) return std::nullopt;
    if (q <= 1) return x;
    if (x <= 1) return x;                 // 0^q = 0, 1^q = 1
    if (q == 2) return isqrt(x);
    const double est =
        std::pow(static_cast<double>(x), 1.0 / static_cast<double>(q));
    const std::int64_t lo =
        std::max<std::int64_t>(1, static_cast<std::int64_t>(est) - 2);
    const std::int64_t hi = static_cast<std::int64_t>(est) + 2;
    for (std::int64_t r = lo; r <= hi; ++r) {
        std::int64_t pw = 1;
        bool over = false;
        for (std::int64_t k = 0; k < q; ++k) {
            if (mul_overflow(pw, r)) { over = true; break; }
            pw *= r;
            if (pw > x) { over = true; break; }
        }
        if (!over && pw == x) return r;
    }
    return std::nullopt;
}

// b^(p/q) for a positive base and a reduced rational exponent p/q (q > 0).
// Follows the sqrt contract (the Apply/sqrt case below): an exact Int/Rational
// base that is a perfect q-th power stays exact; any other exact base is a Real
// approximation under N() and a poison under evaluate(); a Real base is a
// floating-point power. A non-positive or complex base is refused — bounded on
// purpose: no branch-cut selection, never a fabricated value.
auto pow_rational(const NumValue& b, const Rational& ex, bool numeric_mode,
                  std::string* err) -> NumValue {
    auto bad = [&](std::string m) -> NumValue {
        if (err) *err = std::move(m);
        return NumValue::invalid();
    };
    const std::int64_t p = ex.numerator();
    const std::int64_t q = ex.denominator();          // > 0, reduced
    if (b.is_complex())
        return bad("evaluate: rational power of a complex base");
    const double bd = b.to_real();
    if (!(bd > 0.0) || !std::isfinite(bd))
        return bad("evaluate: rational power requires a positive finite base");
    // Exact path for Int/Rational bases that are perfect q-th powers (bounded
    // exponent: a huge p would make root^p overflow the exact representation).
    if (b.is_exact() && p <= 64 && p >= -64) {
        const Rational base = b.to_rational();
        const auto rn = iroot(base.numerator(), q);
        const auto rd = iroot(base.denominator(), q);
        if (rn && rd && *rd != 0) {
            const Rational root{*rn, *rd};
            NumValue r{1};
            const std::int64_t e = p < 0 ? -p : p;
            for (std::int64_t k = 0; k < e; ++k) r = r * NumValue{root};
            if (p < 0) r = NumValue{1} / r;
            if (r.ok()) return r;
        }
        // Not a perfect power (or the power poisoned): N() promotes to a Real
        // approximation, evaluate() refuses — exactly like a non-square sqrt.
        if (numeric_mode)
            return NumValue{std::pow(bd,
                                     static_cast<double>(p) /
                                     static_cast<double>(q))};
        return bad("evaluate: rational power of a non-perfect-power exact base");
    }
    // Real base (or an exact base with a huge exponent): floating-point power.
    const double res =
        std::pow(bd, static_cast<double>(p) / static_cast<double>(q));
    if (!std::isfinite(res))
        return bad("evaluate: rational power overflow");
    return NumValue{res};
}

auto evaluate_impl(const Expr& n, std::string* err, bool numeric_mode) -> NumValue {
    using E = Expr;
    using NV = NumValue;
    // No-exceptions: a domain error records *err (when given) and yields a
    // poison value the caller can detect with .ok().
    auto bad = [&](std::string m) -> NV { if (err) *err = std::move(m); return NV::invalid(); };

    switch (n.op) {
        case E::Op::Number:   return n.num();
        case E::Op::Variable:
            // Reserved constants by IDENTITY: this TU never repeats their names.
            switch (math_const_of(n.sym_id())) {
            case MathConst::I:
                // i is the imaginary unit — exact (Int parts), not an approximation.
                return make_complex(NV{std::int64_t{0}}, NV{std::int64_t{1}});
            case MathConst::Pi:
                return NV{std::numbers::pi_v<double>};
            case MathConst::E:
                return NV{std::numbers::e_v<double>};
            default:
                break;
            }
            return bad("cannot evaluate: " + n.print());
        case E::Op::Neg:      return -evaluate_impl(*n.lhs, err, numeric_mode);
        case E::Op::Add:      return evaluate_impl(*n.lhs, err, numeric_mode) + evaluate_impl(*n.rhs, err, numeric_mode);
        case E::Op::Sub:      return evaluate_impl(*n.lhs, err, numeric_mode) - evaluate_impl(*n.rhs, err, numeric_mode);
        case E::Op::Mul:      return evaluate_impl(*n.lhs, err, numeric_mode) * evaluate_impl(*n.rhs, err, numeric_mode);
        case E::Op::Div:      return evaluate_impl(*n.lhs, err, numeric_mode) / evaluate_impl(*n.rhs, err, numeric_mode);
        case E::Op::Pow: {
            auto b = evaluate_impl(*n.lhs, err, numeric_mode);
            auto e = evaluate_impl(*n.rhs, err, numeric_mode);
            auto ei = e.as_int();
            if (!ei) {
                // Non-integer exponent: only an exact Rational is supported, and
                // only for a positive base (no branch-cut selection). Real and
                // complex exponents stay refused.
                if (!e.is_rational())
                    return bad("exponent must be an integer or rational");
                return pow_rational(b, e.q, numeric_mode, err);
            }
            std::int64_t pw = *ei;
            // i has period 4: reduce the exponent of the exact imaginary unit
            // BEFORE the range check, so i^1000000000 folds instantly and
            // exactly (simplify folds structurally; this is the eval path).
            if (b.is_complex() && b.complex_re() == NV{std::int64_t{0}} &&
                b.complex_im() == NV{std::int64_t{1}})
                pw = ((pw % 4) + 4) % 4;
            if (pw > 100 || pw < -100)
                return bad("exponent must be an integer within [-100, 100]");
            // z^-n = 1/(z^n): power FIRST (intermediates stay bounded by the
            // result's magnitude), then ONE reciprocal. The naive divide-loop
            // overflows intermediate rationals even when the result is small
            // ((1+i)^-100 poisoned at step 64 while -1/2^50 is exact).
            const bool neg = pw < 0;
            const std::int64_t mag = neg ? -pw : pw;
            NV r{std::int64_t{1}};
            if (b.is_complex()) {
                // Integer power by repeated component-wise multiplication:
                // exact parts stay exact (i^10 == -1 exactly).
                for (std::int64_t k = 0; k < mag; ++k) r = r * b;
            } else if (b.is_real()) {
                r = NV{std::pow(b.to_real(), static_cast<double>(mag))};
            } else if (b.is_rational()) {
                for (std::int64_t k = 0; k < mag; ++k) r = r * b;
            } else {
                for (std::int64_t k = 0; k < mag; ++k) {   // Int: overflow-checked
                    if (mul_overflow(r.i, b.i))
                        return bad("evaluate: integer overflow in Pow");
                    r = r * b;
                }
            }
            if (!r.ok()) return r;                    // poison propagates (0^n etc.)
            if (neg) return NV{std::int64_t{1}} / r;  // 0^negative poisons via the guard
            return r;
        }
        case E::Op::Apply: {
            if (n.args().size() != 1)
                return bad("evaluate: unsupported arity for " + std::string(n.name()));
            const NV a = evaluate_impl(*n.args()[0], err, numeric_mode);

            // kind-dispatch (H1): the registry owns name→kind; no string
            // literals in this evaluator. The factorial cap is DERIVED from the
            // checked Int64 arithmetic below — overflow poisons honestly,
            // replacing the hardcoded `> 20` magic.
            if (fl::kind_of(n.sym_id()) == fl::Kind::Fact) {
                auto ni = a.as_int();
                if (!ni || *ni < 0)
                    return bad("evaluate: factorial requires non-negative integer");
                NV r{std::int64_t{1}};
                for (std::int64_t k = 2; k <= *ni; ++k) r = r * NV{k};
                return r;
            }
            // sqrt of a Rational, exact when both parts are perfect squares.
            const auto sqrt_rat = [](const Rational& x) -> std::optional<Rational> {
                if (x < Rational{0}) return std::nullopt;
                auto sn = isqrt(x.numerator());
                auto sd = isqrt(x.denominator());
                if (!sn || !sd) return std::nullopt;
                return Rational{*sn, *sd};
            };
            if (fl::kind_of(n.sym_id()) == fl::Kind::Sqrt) {
                if (a.is_complex()) {
                    // Principal square root. Exact when |z| and (|z|±Re)/2 are
                    // perfect-square rationals (sqrt(3+4i) = 2+i exactly);
                    // otherwise the Real approximation (honest: the parts are
                    // Real, never a fabricated exact form).
                    const NV re = a.re_value(), im = a.im_value();
                    const NV r2 = re * re + im * im;
                    if (r2.ok() && r2.is_exact()) {
                        if (const auto rr = sqrt_rat(r2.to_rational())) {
                            const NV r{*rr};
                            const auto u = sqrt_rat(((r + re) / NV{std::int64_t{2}}).to_rational());
                            const auto v = sqrt_rat(((r - re) / NV{std::int64_t{2}}).to_rational());
                            if (u && v) {
                                const NV sv{*v};
                                return make_complex(NV{*u}, im < NV{std::int64_t{0}} ? -sv : sv);
                            }
                        }
                    }
                    const double rr = std::sqrt(re.to_real() * re.to_real() +
                                                im.to_real() * im.to_real());
                    const double u = std::sqrt(std::max(0.0, (rr + re.to_real()) / 2.0));
                    const double v = std::sqrt(std::max(0.0, (rr - re.to_real()) / 2.0));
                    return make_complex(NV{u}, im.to_real() < 0.0 ? NV{-v} : NV{v});
                }
                if (a.is_real()) {
                    if (a.d < 0) {
                        // N() contract: sqrt(-x) is the pure imaginary
                        // 0 + sqrt(x) i. evaluate() keeps refusing.
                        if (numeric_mode)
                            return make_complex(NV{std::int64_t{0}},
                                                NV{std::sqrt(-a.d)});
                        return bad("evaluate: sqrt of negative");
                    }
                    return NV{std::sqrt(a.d)};
                }
                if (a.is_rational()) {
                    if (a.q < Rational{0}) {
                        if (numeric_mode)
                            return make_complex(NV{std::int64_t{0}},
                                                NV{std::sqrt(-a.to_real())});
                        return bad("evaluate: sqrt of negative");
                    }
                    auto sn = isqrt(a.q.numerator());
                    auto sd = isqrt(a.q.denominator());
                    if (sn && sd)
                        return NV{Rational{*sn, *sd}};
                    // N() contract: an irrational sqrt is a Real approximation,
                    // never a refusal. evaluate() keeps refusing (exact-only).
                    if (numeric_mode)
                        return NV{std::sqrt(a.to_real())};
                    return bad("evaluate: sqrt of non-perfect-square Rational");
                }
                if (a.i < 0) {
                    if (numeric_mode)
                        return make_complex(NV{std::int64_t{0}},
                                            NV{std::sqrt(-static_cast<double>(a.i))});
                    return bad("evaluate: sqrt of negative");
                }
                auto r = isqrt(a.i);
                if (r)
                    return NV{*r};
                if (numeric_mode)
                    return NV{std::sqrt(a.to_real())};
                return bad("evaluate: sqrt of non-perfect-square int");
            }
            if (fl::kind_of(n.sym_id()) == fl::Kind::Abs) {
                if (a.is_complex()) {
                    // |z| = sqrt(re^2 + im^2) — a Real result (the modulus is
                    // generally irrational even for exact parts).
                    const NV re = a.re_value(), im = a.im_value();
                    return NV{std::sqrt(re.to_real() * re.to_real() +
                                        im.to_real() * im.to_real())};
                }
                return a < NV{std::int64_t{0}} ? -a : a;
            }
            if (a.is_complex() &&
                (fl::kind_of(n.sym_id()) == fl::Kind::Sign ||
                 fl::kind_of(n.sym_id()) == fl::Kind::Floor ||
                 fl::kind_of(n.sym_id()) == fl::Kind::Ceil))
                return bad("evaluate: " + std::string(n.name()) + " of a complex argument (level B)");
            if (fl::kind_of(n.sym_id()) == fl::Kind::Sign) {
                auto mk = [&](std::int64_t v) -> NV {
                    switch (a.kind) {
                        case NV::Kind::Int:      return NV{v};
                        case NV::Kind::Rational: return NV{Rational{v}};
                        case NV::Kind::RealValue:     return NV{static_cast<double>(v)};
                        case NV::Kind::ComplexValue: break;   // refused above; exhaustive switch
                    }
                    return NV{v};
                };
                return a < NV{std::int64_t{0}} ? mk(-1) : (a == NV{std::int64_t{0}} ? mk(0) : mk(1));
            }
            if (const auto fk = fl::kind_of(n.sym_id());
                fk == fl::Kind::Floor || fk == fl::Kind::Ceil) {
                if (a.is_real())
                    return NV{fk == fl::Kind::Floor ? std::floor(a.d) : std::ceil(a.d)};
                if (a.is_rational()) {
                    if (a.q.denominator() != 1)
                        return bad("evaluate: " + std::string(n.name()) + " of non-integer");
                    return a;
                }
                return a;   // Int: integral by construction
            }
            // Transcendentals evaluate only for Real arguments — except in
            // N() mode, where an exact argument promotes to its Real value
            // (the closest representation; sin(1) is irrational, 0.841... is
            // its NumValue).
            // Level B: conjugate and part extraction. conj of a real/rational
            // is itself; re/im of a scalar are the scalar and 0. Operator identity.
            const auto cop = core_op_of(n.sym_id());
            if (cop == CoreOp::Conj) {
                if (a.is_complex()) return make_complex(a.re_value(), -a.im_value());
                return a;
            }
            if (cop == CoreOp::Re) return a.is_complex() ? a.re_value() : a;
            if (cop == CoreOp::Im)
                return a.is_complex() ? a.im_value() : NV{std::int64_t{0}};
            if (a.is_complex()) {
                // Complex transcendentals under N() (numeric_mode) only: the
                // principal-branch formulas over the Real parts, giving a Real
                // approximation (honest — never a fabricated exact form).
                // evaluate() (exact-only) keeps refusing: a complex transcendental
                // is generally irrational. log is the keystone for the complex
                // inverse-trig family (asin(z) = -i*log(iz+sqrt(1-z^2))).
                if (!numeric_mode)
                    return bad("evaluate: transcendental of a complex argument "
                               "(exact-only; use N())");
                const double ar = a.re_value().to_real();
                const double ai = a.im_value().to_real();
                const auto nm = n.name();
                if (fl::kind_of(nm) == fl::Kind::Exp) {           // e^(a+bi) = e^a (cos b + i sin b)
                    const double ea = std::exp(ar);
                    return make_complex(NV{ea * std::cos(ai)},
                                        NV{ea * std::sin(ai)});
                }
                if (fl::kind_of(nm) == fl::Kind::Log) {           // ln|z| + i·arg(z), principal arg
                    const double mod = std::sqrt(ar * ar + ai * ai);
                    if (mod == 0.0) return bad("evaluate: log(0)");
                    return make_complex(NV{std::log(mod)}, NV{std::atan2(ai, ar)});
                }
                if (fl::kind_of(nm) == fl::Kind::Sin)             // sin a cosh b + i cos a sinh b
                    return make_complex(NV{std::sin(ar) * std::cosh(ai)},
                                        NV{std::cos(ar) * std::sinh(ai)});
                if (fl::kind_of(nm) == fl::Kind::Cos)             // cos a cosh b - i sin a sinh b
                    return make_complex(NV{std::cos(ar) * std::cosh(ai)},
                                        NV{-std::sin(ar) * std::sinh(ai)});
                if (fl::kind_of(nm) == fl::Kind::Tan) {           // sin/cos via NV complex division
                    const NV sn = make_complex(NV{std::sin(ar) * std::cosh(ai)},
                                               NV{std::cos(ar) * std::sinh(ai)});
                    const NV cs = make_complex(NV{std::cos(ar) * std::cosh(ai)},
                                               NV{-std::sin(ar) * std::sinh(ai)});
                    return sn / cs;
                }
                if (fl::kind_of(nm) == fl::Kind::Sinh)            // sinh a cos b + i cosh a sin b
                    return make_complex(NV{std::sinh(ar) * std::cos(ai)},
                                        NV{std::cosh(ar) * std::sin(ai)});
                if (fl::kind_of(nm) == fl::Kind::Cosh)            // cosh a cos b + i sinh a sin b
                    return make_complex(NV{std::cosh(ar) * std::cos(ai)},
                                        NV{std::sinh(ar) * std::sin(ai)});
                if (fl::kind_of(nm) == fl::Kind::Tanh) {          // sinh/cosh via NV complex division
                    const NV sh = make_complex(NV{std::sinh(ar) * std::cos(ai)},
                                               NV{std::cosh(ar) * std::sin(ai)});
                    const NV ch = make_complex(NV{std::cosh(ar) * std::cos(ai)},
                                               NV{std::sinh(ar) * std::sin(ai)});
                    return sh / ch;
                }
                return bad("evaluate: " + std::string(nm) +
                           " of a complex argument (not supported in N())");
            }
            const bool transcend_ok = a.is_real() || numeric_mode;
            if (transcend_ok) {
                const double x = a.is_real() ? a.d : a.to_real();
                if (fl::kind_of(n.sym_id()) == fl::Kind::Sin)  return NV{std::sin(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Cos)  return NV{std::cos(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Tan)  return NV{std::tan(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Sec) {
                    auto c = std::cos(x);
                    if (c == 0.0)
                        return bad("evaluate: sec undefined (cos = 0)");
                    return NV{1.0 / c};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Csc) {
                    auto s = std::sin(x);
                    if (s == 0.0)
                        return bad("evaluate: csc undefined (sin = 0)");
                    return NV{1.0 / s};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Cot) {
                    auto s = std::sin(x);
                    if (s == 0.0)
                        return bad("evaluate: cot undefined (sin = 0)");
                    return NV{std::cos(x) / s};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Exp)  return NV{std::exp(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Log) {
                    if (x < 0) {
                        // N() contract: log of a negative promotes to the
                        // principal complex log (log|x| + i·pi), mirroring
                        // sqrt(-x) -> i·sqrt(x). evaluate() (exact-only) keeps
                        // refusing — the result is not a Real.
                        if (numeric_mode)
                            return make_complex(NV{std::log(-x)},
                                                NV{std::numbers::pi_v<double>});
                        return bad("evaluate: log of non-positive (exact-only; use N())");
                    }
                    if (x == 0)
                        return bad("evaluate: log(0)");
                    return NV{std::log(x)};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Asin) {
                    if (x < -1 || x > 1)
                        return bad("evaluate: asin out of domain");
                    return NV{std::asin(x)};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Acos) {
                    if (x < -1 || x > 1)
                        return bad("evaluate: acos out of domain");
                    return NV{std::acos(x)};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Atan) return NV{std::atan(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Sinh) return NV{std::sinh(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Cosh) return NV{std::cosh(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Tanh) return NV{std::tanh(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Asinh) return NV{std::asinh(x)};
                if (fl::kind_of(n.sym_id()) == fl::Kind::Acosh) {
                    if (x < 1) return bad("evaluate: acosh out of domain (x >= 1)");
                    return NV{std::acosh(x)};
                }
                if (fl::kind_of(n.sym_id()) == fl::Kind::Atanh) {
                    if (x <= -1 || x >= 1) return bad("evaluate: atanh out of domain (-1 < x < 1)");
                    return NV{std::atanh(x)};
                }
            }
            return bad("evaluate: unknown function '" + std::string(n.name()) + "'"
                       + (a.is_real() ? "" : " (not exactly representable)"));
        }
    }
    return bad("cannot evaluate: " + n.print());
}
}  // namespace algebra::detail::expr
