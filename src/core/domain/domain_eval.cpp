// ── Definitions for <algebra/domain_eval.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <domain.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/domain/domain.hpp>
#include <algebra/domain/domain_eval.hpp>

#include <cmath>
#include <limits>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::domain {
namespace fl = algebra::funclib;


auto try_eval(const Expr& e, const Valuation& vals)
    -> std::optional<Rational> {
    using E = Expr;
    switch (e.op) {
        case E::Op::Number: {
            // Real leaves are inexact (IEEE-754): no exact verdict.
            if (e.num().is_real()) return std::nullopt;
            return e.num().to_rational();
        }
        case E::Op::Variable: {
            auto it = vals.find(e.sym_id());
            if (it == vals.end()) return std::nullopt;
            return it->second;
        }
        case E::Op::Neg: {
            auto x = try_eval(*e.lhs, vals);
            return x ? std::optional{-(*x)} : std::nullopt;
        }
        case E::Op::Add: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x + *y} : std::nullopt;
        }
        case E::Op::Sub: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x - *y} : std::nullopt;
        }
        case E::Op::Mul: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            return x && y ? std::optional{*x * *y} : std::nullopt;
        }
        case E::Op::Div: {
            auto x = try_eval(*e.lhs, vals), y = try_eval(*e.rhs, vals);
            if (!x || !y || *y == Rational{0}) return std::nullopt;
            return *x / *y;
        }
        case E::Op::Pow: {
            auto ex = try_eval(*e.rhs, vals);
            if (!ex || ex->denominator() != 1) return std::nullopt;
            auto k = static_cast<std::int64_t>(*ex);
            if (k < 0 || k > 32) return std::nullopt;
            auto b = try_eval(*e.lhs, vals);
            if (!b) return std::nullopt;
            Rational r{1};
            for (std::int64_t i = 0; i < k; ++i) r *= *b;
            return r;
        }
        case E::Op::Apply: {
            // Exact values only. Generally transcendental arguments have no
            // exact rational value and yield nullopt (conservative).
            if (e.args().size() != 1) return std::nullopt;
            auto a = try_eval(*e.args()[0], vals);
            if (fl::kind_of(e.sym_id()) == fl::Kind::Abs && a)
                return std::optional{(*a) < Rational{0} ? -(*a) : *a};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Sign && a)
                return std::optional{(*a) < Rational{0} ? Rational{-1}
                                    : (*a) == Rational{0} ? Rational{0} : Rational{1}};
            if (a && fl::kind_of(e.sym_id()) == fl::Kind::Sqrt) {
                if (*a < Rational{0}) return std::nullopt;
                auto isqrt = [](std::int64_t x) -> std::optional<std::int64_t> {
                    if (x < 0) return std::nullopt;
                    std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
                    while (r * r < x) ++r;
                    while (r > 0 && r * r > x) --r;
                    if (r * r == x) return r;
                    return std::nullopt;
                };
                auto sn = isqrt(a->numerator()), sd = isqrt(a->denominator());
                if (sn && sd) return std::optional{Rational{*sn, *sd}};
                return std::nullopt;
            }
            if (!a) return std::nullopt;
            if (a->denominator() != 1) return std::nullopt;   // non-integer input
            const Rational v = *a;
            if (fl::kind_of(e.sym_id()) == fl::Kind::Fact) {
                auto n = static_cast<int64_t>(v);
                if (n < 0) return std::nullopt;
                Rational r{1};
                for (int64_t i = 2; i <= n; ++i) {
                    // Cap DERIVED from the int64 range (H2): Rational multiplication
                    // is unchecked, so the bound comes from the arithmetic itself,
                    // not from a hardcoded 20.
                    const auto lim = std::numeric_limits<std::int64_t>::max();
                    if (r.numerator() > lim / i) return std::nullopt;
                    r *= Rational{i};
                }
                return r;
            }
            if (const auto fk = fl::kind_of(e.sym_id());
                fk == fl::Kind::Floor || fk == fl::Kind::Ceil)
                return v;  // integer input
            // Exact special values at 0 / 1.
            if (fl::kind_of(e.sym_id()) == fl::Kind::Sin && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Tan && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Cos && v == Rational{0}) return Rational{1};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Exp && v == Rational{0}) return Rational{1};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Sinh && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Cosh && v == Rational{0}) return Rational{1};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Tanh && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Asin && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Atan && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Asinh && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Acosh && v == Rational{1}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Atanh && v == Rational{0}) return Rational{0};
            if (fl::kind_of(e.sym_id()) == fl::Kind::Log && v == Rational{1}) return Rational{0};
            return std::nullopt;
        }
    }
    return std::nullopt;
}
}  // namespace algebra::detail::domain
