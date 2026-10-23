// ── Definitions for <algebra/simplify_term.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_term.hpp>

#include <algebra/polynomial/polynomial_detail.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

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
        return E::div(E::mul(E::number(NV{c}), E::apply("sqrt", std::move(a))),
                       E::number(NV{d}));
    }
    if (v.is_real()) return std::nullopt;  // already folded numerically
    if (v.i < 0) return std::nullopt;
    auto [c, r] = pull(v.i);
    if (r == 1) return E::number(NV{c});
    if (c == 1) return std::nullopt;
    std::vector<UExpr> a;
    a.push_back(E::number(NV{r}));
    return E::mul(E::number(NV{c}), E::apply("sqrt", std::move(a)));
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

std::string term_key(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return {};
        case E::Op::Variable: return t.name + ":1";
        case E::Op::Neg: {
            auto k = term_key(*t.lhs);
            if (!k.empty()) return k;
            break;  // Neg of a non-monomial → structural key below
        }
        case E::Op::Pow:
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number)
                return t.lhs->name + ":" + detail::expr::num_key(t.rhs->num);
            break;  // non-variable base → structural key below
        case E::Op::Mul: {
            // A numeric factor contributes no key of its own.
            if (t.lhs->op == E::Op::Number) return term_key(*t.rhs);
            if (t.rhs->op == E::Op::Number) return term_key(*t.lhs);
            std::string a = term_key(*t.lhs);
            std::string b = term_key(*t.rhs);
            if (a.empty() || b.empty()) break;  // non-monomial factor → structural
            // Split on '|', merge, sort
            auto split = [](std::string s) -> std::vector<std::string> {
                std::vector<std::string> parts;
                std::size_t start = 0;
                while (true) {
                    auto pos = s.find('|', start);
                    if (pos == std::string::npos) { parts.push_back(s.substr(start)); break; }
                    parts.push_back(s.substr(start, pos - start));
                    start = pos + 1;
                }
                return parts;
            };
            auto merged = split(a);
            for (auto& p : split(b)) merged.push_back(std::move(p));
            std::sort(merged.begin(), merged.end());
            std::string key;
            for (std::size_t i = 0; i < merged.size(); ++i) {
                if (i) key += '|';
                key += merged[i];
            }
            return key;
        }
        case E::Op::Apply:
            return "func:" + skey(t);
        default: break;
    }
    // Add, Sub, Div and any other non-monomial composite: key by the full
    // S-expression so distinct composites never combine with each other —
    // let alone with plain constants.
    return "s:" + skey(t);
}

std::string skey(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return "n" + detail::expr::num_key(t.num);
        case E::Op::Variable: return t.name;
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
            std::string s = "f" + t.name;
            for (const auto& a : t.args) s += skey(*a);
            return s;
        }
    }
    return "?";
}

NumValue term_coeff(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return t.num;
        case E::Op::Variable: return NumValue{std::int64_t{1}};
        case E::Op::Neg:      return -term_coeff(*t.lhs);
        case E::Op::Pow:      return NumValue{std::int64_t{1}};
        case E::Op::Mul:
            if (t.lhs->op == E::Op::Number) return t.lhs->num * term_coeff(*t.rhs);
            if (t.rhs->op == E::Op::Number) return t.rhs->num * term_coeff(*t.lhs);
            return term_coeff(*t.lhs) * term_coeff(*t.rhs);
        default: return NumValue{std::int64_t{1}};
    }
}
}  // namespace algebra::detail::simplify
