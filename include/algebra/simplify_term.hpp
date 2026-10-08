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
#include <type_traits>

namespace algebra {
namespace detail {

// Exact integer square root (perfect squares only); nullopt otherwise.
template <Numeric N>
auto sqrt_fold(N v) -> std::optional<N> {
    if constexpr (std::same_as<N, int>) {
        if (v < 0) return std::nullopt;
        int r = static_cast<int>(std::sqrt(static_cast<double>(v)));
        while (r * r < v) ++r;
        while (r > 0 && r * r > v) --r;
        if (r * r == v) return r;
        return std::nullopt;
    } else if constexpr (std::same_as<N, Rational>) {
        if (v < Rational{0}) return std::nullopt;
        auto num = v.numerator();
        auto den = v.denominator();
        auto isqrt = [](std::int64_t x) -> std::optional<std::int64_t> {
            if (x < 0) return std::nullopt;
            std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
            while (r * r < x) ++r;
            while (r > 0 && r * r > x) --r;
            if (r * r == x) return r;
            return std::nullopt;
        };
        auto sn = isqrt(num);
        auto sd = isqrt(den);
        if (sn && sd) return Rational{*sn, *sd};
        return std::nullopt;
    } else {
        if (v < N{0}) return std::nullopt;
        return static_cast<N>(std::sqrt(static_cast<double>(v)));
    }
}

// A single term in a flattened sum.
template <Numeric N>
struct Term {
    std::unique_ptr<Expr<N>> expr;
};

// ── Term analysis ─────────────────────────────────────────────────────────────

// Degree of a single term (Number → 0, Variable → 1, Pow → exponent,
// Mul → sum of operand degrees).
template <Numeric N>
int degree_of(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return 0;
        case E::Op::Variable: return 1;
        case E::Op::Neg:      return degree_of(*t.lhs);
        case E::Op::Pow:
            if (t.rhs->op == E::Op::Number) return static_cast<int>(t.rhs->value);
            return 0;
        case E::Op::Mul:
            return degree_of(*t.lhs) + degree_of(*t.rhs);
        default: return 0;
    }
}

// Render a number as a string (full precision for floating point).
template <Numeric N>
std::string to_key_str(const N& v) {
    std::ostringstream os;
    if constexpr (std::is_floating_point_v<N>)
        os.precision(std::numeric_limits<N>::max_digits10);
    os << v;
    return os.str();
}

// Canonical key for like-term matching (sorted var:power pairs).
// "x:1|y:2" for x * y^2. Empty string for pure numbers. Non-monomial terms
// (functions, powers of non-variables) key by full S-expression, so only
// structurally identical terms combine.
template <Numeric N>
std::string skey(const Expr<N>& t);

template <Numeric N>
std::string term_key(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return {};
        case E::Op::Variable: return t.name + ":1";
        case E::Op::Neg:      return term_key(*t.lhs);
        case E::Op::Pow:
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number)
                return t.lhs->name + ":" + to_key_str(t.rhs->value);
            return "pow:" + skey(t);
        case E::Op::Mul: {
            std::string a = term_key(*t.lhs);
            std::string b = term_key(*t.rhs);
            if (a.empty()) return b;
            if (b.empty()) return a;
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
        default: return {};
    }
}

// Injective structural key (S-expression) for like-term matching of
// non-monomial terms: like terms are exactly those with identical keys.
template <Numeric N>
std::string skey(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return "n" + to_key_str(t.value);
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
template <Numeric N>
N term_coeff(const Expr<N>& t) {
    using E = Expr<N>;
    switch (t.op) {
        case E::Op::Number:   return t.value;
        case E::Op::Variable: return N{1};
        case E::Op::Neg:      return -term_coeff(*t.lhs);
        case E::Op::Pow:      return N{1};
        case E::Op::Mul:
            if (t.lhs->op == E::Op::Number) return t.lhs->value * term_coeff(*t.rhs);
            if (t.rhs->op == E::Op::Number) return t.rhs->value * term_coeff(*t.lhs);
            return term_coeff(*t.lhs) * term_coeff(*t.rhs);
        default: return N{1};
    }
}

} // namespace detail
} // namespace algebra
