#pragma once
// ── Equality engine — sign provers (§4d, Phase 5, internal) ──────────────────
// Provable subset of {-, 0, +} as a bitmask (1 = can be negative, 2 = can be
// zero, 4 = can be positive): the smaller the set, the stronger the proof.
// Sound and deliberately incomplete; recursion is depth-bounded.
// Split out of elementary.hpp.
#include <algebra/domain.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

namespace algebra {
// ── 4d. Sign provers ─────────────────────────────────────────────────────────
// Provable subset of {-, 0, +} as a bitmask (1 = can be negative, 2 = can be
// zero, 4 = can be positive): the smaller the set, the stronger the proof.
// Sound and deliberately incomplete; recursion is depth-bounded.

namespace detail {
namespace elementary {

[[nodiscard]] inline auto sign_of(const Expr& e,
                                  const EqualityContext& ctx, int depth = 8)
    -> unsigned {
    constexpr unsigned NEG = 1u, ZERO = 2u, POS = 4u, ALL = 7u;
    using E = Expr;

    // 1. Exact constant value.
    if (auto c = domain::try_eval(e, {})) {
        if (*c > Rational{0}) return POS;
        if (*c < Rational{0}) return NEG;
        return ZERO;
    }
    if (depth <= 0) return ALL;

    const auto bit = [](int s) { return s < 0 ? NEG : s == 0 ? ZERO : POS; };
    const auto sign_product = [&](unsigned a, unsigned b) -> unsigned {
        if (a == 0u || b == 0u) return 0u;
        unsigned out = 0u;
        for (int ai = -1; ai <= 1; ++ai)
            if (a & bit(ai))
                for (int bi = -1; bi <= 1; ++bi)
                    if (b & bit(bi)) out |= bit(ai * bi);
        return out;
    };
    const auto sign_sum = [&](unsigned a, unsigned b) -> unsigned {
        if (a == 0u || b == 0u) return 0u;
        unsigned out = 0u;
        for (int ai = -1; ai <= 1; ++ai)
            if (a & bit(ai))
                for (int bi = -1; bi <= 1; ++bi)
                    if (b & bit(bi)) out |= bit(ai + bi);
        return out;
    };
    const auto sign_negate = [&](unsigned a) -> unsigned {
        if (a == 0u) return 0u;
        return (a & POS ? NEG : 0u) | (a & NEG ? POS : 0u) | (a & ZERO);
    };

    switch (e.op) {
        case E::Op::Variable: {
            auto it = ctx.symbols.find(e.name);
            if (it == ctx.symbols.end()) return ALL;
            unsigned r = ALL;
            for (auto c : it->second) r &= EqualityContext::sign_regions(c);
            return r == 0u ? ALL : r;   // contradiction: prove nothing
        }
        case E::Op::Neg:
            return sign_negate(sign_of(*e.lhs, ctx, depth - 1));
        case E::Op::Add:
            return sign_sum(sign_of(*e.lhs, ctx, depth - 1),
                            sign_of(*e.rhs, ctx, depth - 1));
        case E::Op::Sub:
            return sign_sum(sign_of(*e.lhs, ctx, depth - 1),
                            sign_negate(sign_of(*e.rhs, ctx, depth - 1)));
        case E::Op::Mul:
            return sign_product(sign_of(*e.lhs, ctx, depth - 1),
                                sign_of(*e.rhs, ctx, depth - 1));
        case E::Op::Div: {
            const unsigned d = sign_of(*e.rhs, ctx, depth - 1);
            if (d == 0u) return 0u;
            const unsigned inv = (d & NEG) | (d & POS);   // 1/u, u ≠ 0
            if (inv == 0u) return ALL;                    // u can only be 0
            return sign_product(sign_of(*e.lhs, ctx, depth - 1), inv);
        }
        case E::Op::Pow: {
            const auto k = domain::try_eval(*e.rhs, {});
            if (!k || k->denominator() != 1) return ALL;
            const auto kn = k->numerator();
            if (kn == 0)  return POS;                     // u^0 = 1
            if (kn == 1)  return sign_of(*e.lhs, ctx, depth - 1);
            if (kn >= 2 && (kn % 2) == 0) {
                // u^(2n) = (u^2)^n: SQUARE the base sign. Unlike Mul, both
                // factors are the same value, so cross-sign products like
                // (−)·(+) are impossible — x ∈ {−, +} proves x^2 > 0.
                // sign_product would treat the factors as independent sets
                // and keep the (sound but useless) NEG | POS.
                const unsigned s = sign_of(*e.lhs, ctx, depth - 1);
                if (s == 0u) return 0u;
                unsigned out = 0u;
                if ((s & NEG) || (s & POS)) out |= POS;   // (±)² = +
                if (s & ZERO) out |= ZERO;                // 0² = 0
                return out;
            }
            return ALL;                                   // other exponents: no
        }
        case E::Op::Apply:
            if (e.args.size() != 1) return ALL;
            if (e.name == "exp")  return POS;             // exp(u) > 0
            if (e.name == "cosh") return POS;             // cosh(u) ≥ 1
            if (e.name == "abs" || e.name == "sqrt")
                return ZERO | POS;                        // ≥ 0
            return ALL;
        default:
            return ALL;
    }
}

[[nodiscard]] inline auto prove_positive(const Expr& e,
                                         const EqualityContext& ctx) -> bool {
    return sign_of(e, ctx) == 4u;
}

[[nodiscard]] inline auto prove_nonnegative(const Expr& e,
                                            const EqualityContext& ctx) -> bool {
    const unsigned s = sign_of(e, ctx);
    return s == 2u || s == 4u || s == 6u;
}

[[nodiscard]] inline auto prove_nonpositive(const Expr& e,
                                            const EqualityContext& ctx) -> bool {
    const unsigned s = sign_of(e, ctx);
    return s == 2u || s == 1u || s == 3u;
}

}  // namespace elementary
}  // namespace detail
}  // namespace algebra
