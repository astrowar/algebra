// ── Definitions for <algebra/elementary_sign.hpp> (compiled once, not per TU)─────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::elementary {
namespace fl = algebra::funclib;


auto sign_of(const Expr& e,
             const EqualityContext& ctx, int depth )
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
            unsigned cs[kMaxConstraintProbe] = {};
            const std::size_t n = ctx.symbols.find(e.name(), cs, kMaxConstraintProbe);
            if (n == detail::ConstraintMap::kNotFound) return ALL;
            unsigned r = ALL;
            for (std::size_t i = 0; i < n && i < kMaxConstraintProbe; ++i)
                r &= EqualityContext::sign_regions(static_cast<Constraint>(cs[i]));
            return r == 0u ? ALL : r;   // contradiction: prove nothing
        }
        case E::Op::Neg:
            return sign_negate(sign_of(*e.lhs, ctx, depth - 1));
        case E::Op::Add: {
            // Shifted linear fact: (variable + constant) constrained via
            // ctx.shifted (e.g. x >= -1 proves x + 1 ≥ 0).
            const Expr* var  = nullptr;
            const Expr* cnum = nullptr;
            if (e.lhs->op == E::Op::Variable && e.rhs->op == E::Op::Number) {
                var  = e.lhs.get();
                cnum = e.rhs.get();
            } else if (e.rhs->op == E::Op::Variable && e.lhs->op == E::Op::Number) {
                var  = e.rhs.get();
                cnum = e.lhs.get();
            }
            if (var) {
                auto it = ctx.shifted.find(std::string(var->name()));
                if (it != ctx.shifted.end()) {
                    if (auto k = cnum->num().as_int())
                        for (auto& f : it->second)
                            if (f.offset == *k)
                                return EqualityContext::sign_regions(f.sign);
                }
            }
            return sign_sum(sign_of(*e.lhs, ctx, depth - 1),
                            sign_of(*e.rhs, ctx, depth - 1));
        }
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
            if (e.args().size() != 1) return ALL;
            if (fl::kind_of(e.sym_id()) == fl::Kind::Exp)  return POS;   // exp(u) > 0
            if (fl::kind_of(e.sym_id()) == fl::Kind::Cosh) return POS;   // cosh(u) ≥ 1
            if (fl::kind_of(e.sym_id()) == fl::Kind::Abs || fl::kind_of(e.sym_id()) == fl::Kind::Sqrt)
                return ZERO | POS;                        // ≥ 0
            return ALL;
        default:
            return ALL;
    }
}

auto prove_positive(const Expr& e,
                    const EqualityContext& ctx) -> bool {
    return sign_of(e, ctx) == 4u;
}

auto prove_nonnegative(const Expr& e,
                       const EqualityContext& ctx) -> bool {
    const unsigned s = sign_of(e, ctx);
    return s == 2u || s == 4u || s == 6u;
}

auto prove_nonpositive(const Expr& e,
                       const EqualityContext& ctx) -> bool {
    const unsigned s = sign_of(e, ctx);
    return s == 2u || s == 1u || s == 3u;
}
}  // namespace algebra::detail::elementary
