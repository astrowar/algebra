// ── Definitions for <algebra/simplify_pi.hpp> (compiled once, not per TU)─────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_pi.hpp>

#include <cmath>
#include <cstdint>
#include <optional>

namespace algebra::detail::simplify {

namespace {

// The linear form a + b·pi that the walker accumulates. It used to live inside a
// `std::function<bool(const Expr&)>` lambda: type erasure bought nothing here —
// the recursion is self-referential and the state is one optional — and it cost an
// invoker, a thunk and a heap allocation per node visited. Passing the state by
// reference says the same thing and lets the recursion inline.
struct PiLin { NumValue a{std::int64_t{0}}; NumValue b{std::int64_t{0}}; };

auto eval_linear(const Expr& t, std::optional<PiLin>& lin) -> bool {
    using E = Expr;
    switch (t.op) {
        case E::Op::Number:
            lin = PiLin{t.num(), NumValue{std::int64_t{0}}};
            return true;
        case E::Op::Variable:
            if (math_const_of(t.sym_id()) == MathConst::Pi) {
                lin = PiLin{NumValue{std::int64_t{0}}, NumValue{std::int64_t{1}}};
                return true;
            }
            return false;
        case E::Op::Neg: {
            if (!eval_linear(*t.lhs, lin)) return false;
            auto l = *lin;
            lin = PiLin{-l.a, -l.b};
            return true;
        }
        case E::Op::Add:
        case E::Op::Sub: {
            if (!eval_linear(*t.lhs, lin)) return false;
            auto l = *lin;
            if (!eval_linear(*t.rhs, lin)) return false;
            auto r = *lin;
            lin = (t.op == E::Op::Add)
                        ? PiLin{l.a + r.a, l.b + r.b}
                        : PiLin{l.a - r.a, l.b - r.b};
            return true;
        }
        case E::Op::Mul: {
            if (!eval_linear(*t.lhs, lin)) return false;
            auto l = *lin;
            if (!eval_linear(*t.rhs, lin)) return false;
            auto r = *lin;
            if (l.b != NumValue{std::int64_t{0}} && r.b != NumValue{std::int64_t{0}})
                return false;   // pi^2
            lin = PiLin{l.a * r.a, l.a * r.b + l.b * r.a};
            return true;
        }
        case E::Op::Div: {
            if (!eval_linear(*t.rhs, lin)) return false;
            auto d = *lin;
            if (d.b != NumValue{std::int64_t{0}} || d.a == NumValue{std::int64_t{0}})
                return false;  // 1 / (pure constant)
            if (!eval_linear(*t.lhs, lin)) return false;
            auto n = *lin;
            lin = PiLin{n.a / d.a, n.b / d.a};
            return true;
        }
        default: return false;
    }
}

}  // namespace

auto match_pi_multiple(const Expr& e) -> std::optional<NumValue> {
    std::optional<PiLin> lin;
    if (!eval_linear(e, lin)) return std::nullopt;
    if ((*lin).a != NumValue{std::int64_t{0}}) return std::nullopt;
    return (*lin).b;
}

auto sin_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = (k * NumValue{std::int64_t{2}}).as_int();   // k must be int or half-int
    if (!iv) return std::nullopt;
    int r2 = static_cast<int>((*iv % 4 + 4) % 4);         // 2k mod 4
    if (r2 == 0 || r2 == 2) return 0;                     // k integer
    return r2 == 1 ? 1 : -1;                              // k = (4n+1)/2, (4n+3)/2
}

auto cos_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = (k * NumValue{std::int64_t{2}}).as_int();
    if (!iv) return std::nullopt;
    int r2 = static_cast<int>((*iv % 4 + 4) % 4);
    if (r2 == 1 || r2 == 3) return 0;                     // k = odd/2
    return r2 == 0 ? 1 : -1;                              // k even, k odd
}

auto tan_pi_multiple(const NumValue& k) -> std::optional<std::int64_t> {
    auto iv = k.as_int();                                  // tan(n·pi) = 0
    if (!iv) return std::nullopt;                          // odd·pi/2 undefined
    return 0;
}
}  // namespace algebra::detail::simplify
