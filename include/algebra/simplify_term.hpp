#pragma once
// ── Simplification — term machinery (internal) ────────────────────────────────
// Exact square-root folding and term analysis (degree / key / coefficient) used
// by the combine strategies. Part of the split of the former
// simplify_detail.hpp; include <algebra/simplify.hpp> from user code.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {

// Exact square-root folding (perfect squares for Int/Rational; std::sqrt for
// Real); nullopt otherwise.
[[nodiscard]] inline auto sqrt_fold(const NumValue& v) -> std::optional<NumValue> {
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

// A single term in a flattened sum.
struct Term {
    std::unique_ptr<Expr> expr;
};

// ── Term analysis ─────────────────────────────────────────────────────────────

// Degree of a single term (Number → 0, Variable → 1, Pow → exponent,
// Mul → sum of operand degrees).
inline int degree_of(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return 0;
        case E::Op::Variable: return 1;
        case E::Op::Neg:      return degree_of(*t.lhs);
        case E::Op::Pow: {
            if (t.rhs->op == E::Op::Number) {
                auto e = t.rhs->num.as_int();
                if (e) return static_cast<int>(*e);
            }
            return 0;
        }
        case E::Op::Mul:
            return degree_of(*t.lhs) + degree_of(*t.rhs);
        default: return 0;
    }
}

// Render a number as a string (full precision for floating point).
inline std::string to_key_str(const NumValue& v) {
    std::ostringstream os;
    if (v.is_real())
        os.precision(std::numeric_limits<double>::max_digits10);
    os << v;
    return os.str();
}

// Canonical key for like-term matching (sorted var:power pairs).
// "x:1|y:2" for x * y^2. The empty string means "pure number" — ONLY
// Number leaves key to it. Non-monomial terms (Add, Sub, Div, functions,
// powers of non-variables, products or negations containing one) key by
// full S-expression, so only structurally identical terms combine and
// composites are never pooled with constants.
inline std::string skey(const Expr& t);

inline std::string term_key(const Expr& t) {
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
                return t.lhs->name + ":" + to_key_str(t.rhs->num);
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

// Injective structural key (S-expression) for like-term matching of
// non-monomial terms: like terms are exactly those with identical keys.
inline std::string skey(const Expr& t) {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:   return "n" + to_key_str(t.num);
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

// Extract numeric coefficient from a term (sign-aware).
inline NumValue term_coeff(const Expr& t) {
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

}  // namespace simplify
}  // namespace detail
} // namespace algebra
