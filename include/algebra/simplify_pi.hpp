#pragma once
// ── Simplification — pi-multiple matching + exact tables (Phase 5, internal) ──
// Expresses sub-trees in the linear basis {1, pi} and evaluates
// sin/cos/tan(k·pi) exactly. Part of the split of the former
// simplify_detail.hpp.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <cmath>
#include <functional>
#include <optional>
#include <type_traits>

namespace algebra {
namespace detail {

// Express e in the linear basis {1, pi}, i.e. e = a + b·pi, returning b when
// a == 0 (a pure multiple k·pi). Linear arithmetic is done in Rational for
// exact N so halves (pi/2) survive; in N itself for Real. nullopt when e
// involves another variable, pi^2, a function, or division by a non-constant.
template <Numeric N>
std::optional<std::conditional_t<std::is_floating_point_v<N>, N, Rational>>
match_pi_multiple(const Expr<N>& e) {
    using E = Expr<N>;
    using T  = std::conditional_t<std::is_floating_point_v<N>, N, Rational>;
    auto to_T = [](N v) -> T {
        if constexpr (std::is_floating_point_v<N>) return v;
        else if constexpr (std::same_as<N, int>)   return T{static_cast<std::int64_t>(v)};
        else                                       return T{v};
    };
    struct Lin { T a{}; T b{}; };
    std::optional<Lin> lin;
    std::function<bool(const E&)> ev = [&](const E& t) -> bool {
        using E = Expr<N>;
        switch (t.op) {
            case E::Op::Number:   lin = Lin{to_T(t.value), T{0}}; return true;
            case E::Op::Variable:
                if (t.name == "pi") { lin = Lin{T{0}, T{1}}; return true; }
                return false;
            case E::Op::Neg: {
                if (!ev(*t.lhs)) return false;
                auto l = *lin;
                lin = Lin{-l.a, -l.b};
                return true;
            }
            case E::Op::Add:
            case E::Op::Sub: {
                if (!ev(*t.lhs)) return false;
                auto l = *lin;
                if (!ev(*t.rhs)) return false;
                auto r = *lin;
                lin = (t.op == E::Op::Add)
                          ? Lin{l.a + r.a, l.b + r.b}
                          : Lin{l.a - r.a, l.b - r.b};
                return true;
            }
            case E::Op::Mul: {
                if (!ev(*t.lhs)) return false;
                auto l = *lin;
                if (!ev(*t.rhs)) return false;
                auto r = *lin;
                if (l.b != T{0} && r.b != T{0}) return false;   // pi^2
                lin = Lin{l.a * r.a, l.a * r.b + l.b * r.a};
                return true;
            }
            case E::Op::Div: {
                if (!ev(*t.rhs)) return false;
                auto d = *lin;
                if (d.b != T{0} || d.a == T{0}) return false;  // 1 / (pure constant)
                if (!ev(*t.lhs)) return false;
                auto n = *lin;
                lin = Lin{n.a / d.a, n.b / d.a};
                return true;
            }
            default: return false;
        }
    };
    if (!ev(e)) return std::nullopt;
    if ((*lin).a != T{0}) return std::nullopt;
    return (*lin).b;
}

// Exact value of t interpreted as an integer (out param iv), or false.
template <typename T>
bool is_int_val(T t, T& iv) {
    if constexpr (std::is_floating_point_v<T>) {
        double d = static_cast<double>(t);
        if (d != std::floor(d)) return false;
        iv = t;
        return true;
    } else {
        if (t.denominator() != 1) return false;
        iv = t;
        return true;
    }
}

// iv mod m for integer iv, result in [0, m).
template <typename T>
int mod_small(T iv, int m) {
    if constexpr (std::is_floating_point_v<T>) {
        long long n = static_cast<long long>(static_cast<double>(iv));
        return static_cast<int>(((n % m) + m) % m);
    } else {
        auto n = iv.numerator();
        return static_cast<int>(((n % m) + m) % m);
    }
}

// Exact tables for sin(k·pi), cos(k·pi), tan(k·pi). k may be any rational;
// only the values where the function is exactly representable are returned
// (always one of -1, 0, +1).
template <typename T>
std::optional<int> sin_pi_multiple(T k) {
    T iv;
    if (!is_int_val(k * T{2}, iv)) return std::nullopt;  // k must be int or half-int
    int r2 = mod_small(iv, 4);                           // 2k mod 4
    if (r2 == 0 || r2 == 2) return 0;                    // k integer
    return r2 == 1 ? 1 : -1;                             // k = (4n+1)/2, (4n+3)/2
}

template <typename T>
std::optional<int> cos_pi_multiple(T k) {
    T iv;
    if (!is_int_val(k * T{2}, iv)) return std::nullopt;
    int r2 = mod_small(iv, 4);
    if (r2 == 1 || r2 == 3) return 0;                    // k = odd/2
    return r2 == 0 ? 1 : -1;                             // k even, k odd
}

template <typename T>
std::optional<int> tan_pi_multiple(T k) {
    T iv;
    if (!is_int_val(k, iv)) return std::nullopt;         // tan(n·pi) = 0; odd·pi/2 undefined
    return 0;
}

} // namespace detail
} // namespace algebra
