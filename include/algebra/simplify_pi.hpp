#pragma once
// ── Simplification — pi-multiple matching + exact tables (Phase 5, internal) ──
// Expresses sub-trees in the linear basis {1, pi} and evaluates
// sin/cos/tan(k·pi) exactly. Part of the split of the former
// simplify_detail.hpp. Linear arithmetic runs in NumValue: exact (Int/
// Rational) while every coefficient is exact, promoting to Real when a
// floating-point literal appears — so halves (pi/2) always survive.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <optional>

namespace algebra {
namespace detail {
namespace simplify {

// Express e in the linear basis {1, pi}, i.e. e = a + b·pi, returning b when
// a == 0 (a pure multiple k·pi). nullopt when e involves another variable,
// pi^2, a function, or division by a non-constant.
[[nodiscard]] inline auto match_pi_multiple(const Expr& e) -> std::optional<NumValue> {
    using E = Expr;
    struct Lin { NumValue a{std::int64_t{0}}; NumValue b{std::int64_t{0}}; };
    std::optional<Lin> lin;
    std::function<bool(const E&)> ev = [&](const E& t) -> bool {
        switch (t.op) {
            case E::Op::Number:
                lin = Lin{t.num, NumValue{std::int64_t{0}}};
                return true;
            case E::Op::Variable:
                if (t.name == "pi") {
                    lin = Lin{NumValue{std::int64_t{0}}, NumValue{std::int64_t{1}}};
                    return true;
                }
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
                if (l.b != NumValue{std::int64_t{0}} && r.b != NumValue{std::int64_t{0}})
                    return false;   // pi^2
                lin = Lin{l.a * r.a, l.a * r.b + l.b * r.a};
                return true;
            }
            case E::Op::Div: {
                if (!ev(*t.rhs)) return false;
                auto d = *lin;
                if (d.b != NumValue{std::int64_t{0}} || d.a == NumValue{std::int64_t{0}})
                    return false;  // 1 / (pure constant)
                if (!ev(*t.lhs)) return false;
                auto n = *lin;
                lin = Lin{n.a / d.a, n.b / d.a};
                return true;
            }
            default: return false;
        }
    };
    if (!ev(e)) return std::nullopt;
    if ((*lin).a != NumValue{std::int64_t{0}}) return std::nullopt;
    return (*lin).b;
}

// Exact tables for sin(k·pi), cos(k·pi), tan(k·pi). k may be any (rational)
// multiple; only the values where the function is exactly representable are
// returned (always one of -1, 0, +1).
[[nodiscard]] inline auto sin_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = (k * NumValue{std::int64_t{2}}).as_int();   // k must be int or half-int
    if (!iv) return std::nullopt;
    int r2 = static_cast<int>((*iv % 4 + 4) % 4);         // 2k mod 4
    if (r2 == 0 || r2 == 2) return 0;                     // k integer
    return r2 == 1 ? 1 : -1;                              // k = (4n+1)/2, (4n+3)/2
}

[[nodiscard]] inline auto cos_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = (k * NumValue{std::int64_t{2}}).as_int();
    if (!iv) return std::nullopt;
    int r2 = static_cast<int>((*iv % 4 + 4) % 4);
    if (r2 == 1 || r2 == 3) return 0;                     // k = odd/2
    return r2 == 0 ? 1 : -1;                              // k even, k odd
}

[[nodiscard]] inline auto tan_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = k.as_int();                                  // tan(n·pi) = 0
    if (!iv) return std::nullopt;                          // odd·pi/2 undefined
    return 0;
}

}  // namespace simplify
}  // namespace detail
} // namespace algebra
