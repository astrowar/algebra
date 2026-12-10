// ── Definitions for <algebra/simplify_term.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_term.hpp>
#include "expr/expr_shape.hpp"
#include <algebra/expr/expr_eval.hpp>

#include <algebra/polynomial/polynomial_detail.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::simplify {
namespace fl = algebra::funclib;


auto sqrt_fold(const NumValue& v) -> std::optional<NumValue> {
    if (v.is_real()) {
        if (v.d < 0) return std::nullopt;
        return NumValue{std::sqrt(v.d)};
    }
    if (v.is_rational()) {
        if (v.q < Rational{0}) return std::nullopt;
        auto sn = expr::isqrt(v.q.numerator());
        auto sd = expr::isqrt(v.q.denominator());
        if (sn && sd) return NumValue{Rational{*sn, *sd}};
        return std::nullopt;
    }
    if (v.i < 0) return std::nullopt;
    auto r = expr::isqrt(v.i);
    if (r) return NumValue{*r};
    return std::nullopt;
}

auto sqrt_extract(const NumValue& v) -> std::optional<UExpr> {
    using E = Expr;
    using NV = NumValue;
    // n = c²·r with r square-free (trial division).
    auto pull = [](std::int64_t n) -> std::pair<std::int64_t, std::int64_t> {
        std::int64_t c = 1, r = n;
        for (std::int64_t p = 2; p * p <= r; ++p) {
            int e = 0;
            while (r % p == 0) { r /= p; ++e; }
            if (e == 0) continue;
            for (int i = 0; i < e / 2; ++i) c *= p;
            if (e % 2) r *= p;
        }
        return {c, r};
    };
    if (v.is_rational()) {
        auto n = v.q.numerator();
        auto d = v.q.denominator();
        if (d < 0) return std::nullopt;
        // sqrt(n/d) = sqrt(n·d)/d
        auto [c, r] = pull(n * d);
        if (r == 1) return E::number(NV{Rational{c, d}});
        if (c == 1) return std::nullopt;
        std::vector<UExpr> a;
        a.push_back(E::number(NV{r}));
        return E::div(E::mul(E::number(NV{c}), E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a))),
                       E::number(NV{d}));
    }
    if (v.is_real()) return std::nullopt;  // already folded numerically
    if (v.i < 0) return std::nullopt;
    auto [c, r] = pull(v.i);
    if (r == 1) return E::number(NV{c});
    if (c == 1) return std::nullopt;
    std::vector<UExpr> a;
    a.push_back(E::number(NV{r}));
    return E::mul(E::number(NV{c}), E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a)));
}

std::int64_t degree_of(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return 0;
        case E::Op::Variable: return 1;
        case E::Op::Neg:      return degree_of(*t.lhs);
        case E::Op::Pow: {
            // The exponent as the int64 the tree stores; a non-integral
            // exponent (x^(1/2)) is not a degree. It used to come back through
            // static_cast<int>, which wrapped x^2147483649 into a negative
            // degree and sorted the largest term last (R24 shape).
            if (auto e = detail::expr::as_int_power(t)) return *e;
            return 0;
        }
        case E::Op::Mul: {
            const auto dl = degree_of(*t.lhs);
            const auto dr = degree_of(*t.rhs);
            // Saturates instead of wrapping: this value orders terms, it is
            // never an index, so a ceiling is the honest refusal here.
            if (!detail::polynomial::fits_add(dl, dr))
                return dr > 0 ? std::numeric_limits<std::int64_t>::max()
                              : std::numeric_limits<std::int64_t>::min();
            return dl + dr;
        }
        default: return 0;
    }
}

std::string skey(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return "n" + detail::expr::num_key(t.num());
        case E::Op::Variable: return t.name();
        case E::Op::Neg:      return "-(" + skey(*t.lhs) + ")";
        case E::Op::Add:
            return "+(" + skey(*t.lhs) + "," + skey(*t.rhs) + ")";
        case E::Op::Sub:
            return "-(" + skey(*t.lhs) + "," + skey(*t.rhs) + ")";
        case E::Op::Mul:
            return "*(" + skey(*t.lhs) + "," + skey(*t.rhs) + ")";
        case E::Op::Div:
            return "/(" + skey(*t.lhs) + "," + skey(*t.rhs) + ")";
        case E::Op::Pow:
            return "^(" + skey(*t.lhs) + "," + skey(*t.rhs) + ")";
        case E::Op::Apply: {
            std::string s = "f" + t.name();
            for (const auto& a : t.args()) s += skey(*a);
            return s;
        }
    }
    return "?";
}

namespace {
// Fold one node into the running split. A Number scales the coefficient and
// contributes nothing else; a Neg negates the coefficient and contributes
// nothing else (the sign lives in the coefficient, never in `rest` or `key`);
// a Variable or Pow(variable, number) adds its monomial key piece and itself as
// a part; any other node is opaque — one part and a structural key piece, so it
// can never pool with a plain monomial. This single descent is where a nested
// Neg is decided: once into `coeff`, the other two projections can't re-see it.
void fold(const Expr& t, TermSplit& acc, std::vector<std::string>& key_parts) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:
            acc.coeff = acc.coeff * t.num();
            break;
        case E::Op::Neg:
            acc.coeff = -acc.coeff;
            fold(*t.lhs, acc, key_parts);
            break;
        case E::Op::Mul:
            fold(*t.lhs, acc, key_parts);
            fold(*t.rhs, acc, key_parts);
            break;
        case E::Op::Variable:
            key_parts.push_back(t.name() + ":1");
            acc.rest.push_back(&t);
            break;
        case E::Op::Pow:
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number) {
                key_parts.push_back(t.lhs->name() + ":" + detail::expr::num_key(t.rhs->num()));
                acc.rest.push_back(&t);
                break;
            }
            key_parts.push_back("s:" + skey(t));
            acc.rest.push_back(&t);
            break;
        case E::Op::Apply:
            key_parts.push_back("func:" + skey(t));
            acc.rest.push_back(&t);
            break;
        default:
            key_parts.push_back("s:" + skey(t));
            acc.rest.push_back(&t);
            break;
    }
}
}  // namespace

auto split_term(const Expr& t) -> TermSplit {
    TermSplit acc;
    std::vector<std::string> key_parts;
    fold(t, acc, key_parts);
    std::sort(key_parts.begin(), key_parts.end());
    std::string key;
    for (std::size_t i = 0; i < key_parts.size(); ++i) {
        if (i) key += '|';
        key += key_parts[i];
    }
    acc.key = std::move(key);
    return acc;
}

// Thin projections of the one traversal above (TODO_DUPRICAO §1 lot 5): the
// three used to be three independent walkers, and R27/R29/R30 were them
// disagreeing about a nested Neg. Now there is one, and each reads its part.
std::string term_key(const Expr& t) { return split_term(t).key; }

NumValue term_coeff(const Expr& t) { return split_term(t).coeff; }
}  // namespace algebra::detail::simplify
