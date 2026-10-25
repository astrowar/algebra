// ── Symbolic integration: tree/number helpers + recognition ──────────────────
// Part of the integration_*.cpp split (see integration_detail.hpp).
#include <algebra/integration/integration_detail.hpp>

#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// ── Tree preflight ────────────────────────────────────────────────────────────

auto tree_size(const E& e) -> long long {
    long long n = 1;
    if (e.lhs) n += tree_size(*e.lhs);
    if (e.rhs) n += tree_size(*e.rhs);
    for (const auto& a : e.args()) n += tree_size(*a);
    return n;
}

auto tree_depth(const E& e) -> int {
    int d = 1;
    if (e.lhs) d = std::max(d, 1 + tree_depth(*e.lhs));
    if (e.rhs) d = std::max(d, 1 + tree_depth(*e.rhs));
    for (const auto& a : e.args()) d = std::max(d, 1 + tree_depth(*a));
    return d;
}

auto has_real_leaf(const E& e) -> bool {
    if (e.op == E::Op::Number) return e.num().is_real();
    if (e.lhs && has_real_leaf(*e.lhs)) return true;
    if (e.rhs && has_real_leaf(*e.rhs)) return true;
    for (const auto& a : e.args())
        if (has_real_leaf(*a)) return true;
    return false;
}

auto has_free_var(const E& e, std::string_view var) -> bool {
    for (const auto& n : e.free_variables())
        if (n == var && !is_math_constant(n)) return true;
    return false;
}

// ── Exact-number / rational helpers ──────────────────────────────────────────

auto is_int_number(const E& e) -> std::optional<std::int64_t> {
    if (e.op == E::Op::Number) return e.num().as_int();
    if (e.op == E::Op::Neg && e.lhs && e.lhs->op == E::Op::Number)
        if (auto k = e.lhs->num().as_int()) return -*k;
    return std::nullopt;
}

auto is_rational_number(const E& e) -> std::optional<Rational> {
    if (e.op == E::Op::Number) return e.num().to_rational();
    if (e.op == E::Op::Neg && e.lhs && e.lhs->op == E::Op::Number)
        return -e.lhs->num().to_rational();
    return std::nullopt;
}

auto number_zero() -> UExpr { return E::number_int(0); }
auto number_int(std::int64_t v) -> UExpr { return E::number_int(v); }
auto number_rat(const Rational& r) -> UExpr {
    return E::number(NumValue{r});
}
auto var_node(std::string_view v) -> UExpr { return E::variable(v); }
auto add2(UExpr l, UExpr r) -> UExpr { return E::add(std::move(l), std::move(r)); }
auto sub2(UExpr l, UExpr r) -> UExpr { return E::sub(std::move(l), std::move(r)); }
auto mul2(UExpr l, UExpr r) -> UExpr { return E::mul(std::move(l), std::move(r)); }
auto div2(UExpr l, UExpr r) -> UExpr { return E::div(std::move(l), std::move(r)); }
auto pow2(UExpr b, UExpr e) -> UExpr { return E::pow(std::move(b), std::move(e)); }
auto apply1(std::string_view name, UExpr a) -> UExpr {
    std::vector<UExpr> args;
    args.push_back(std::move(a));
    return E::apply(name, std::move(args));
}

// ── Affine recognition (rational coefficients only) ─────────────────────────
auto as_affine(const E& e, std::string_view var, Rational& a, Rational& b)
    -> bool {
    switch (e.op) {
        case E::Op::Number:
            a = 0; b = e.num().to_rational(); return true;
        case E::Op::Variable:
            if (e.name() == var) { a = 1; b = 0; return true; }
            return false;
        case E::Op::Neg: {
            Rational aa, bb;
            if (!as_affine(*e.lhs, var, aa, bb)) return false;
            a = -aa; b = -bb; return true;
        }
        case E::Op::Mul: {
            if (e.lhs) {
                if (auto c = is_rational_number(*e.lhs)) {
                    Rational aa, bb;
                    if (!as_affine(*e.rhs, var, aa, bb)) return false;
                    a = *c * aa; b = *c * bb; return true;
                }
            }
            if (e.rhs) {
                if (auto c = is_rational_number(*e.rhs)) {
                    Rational aa, bb;
                    if (!as_affine(*e.lhs, var, aa, bb)) return false;
                    a = *c * aa; b = *c * bb; return true;
                }
            }
            return false;
        }
        case E::Op::Add: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la + ra; b = lb + rb; return true;
        }
        case E::Op::Sub: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la - ra; b = lb - rb; return true;
        }
        default:
            return false;
    }
}

// ── Constant ratio: is A a rational multiple of B? ─────────────────────────
auto constant_ratio(const E& A, const E& B) -> std::optional<Rational> {
    if (algebra::structurally_equal(A, B)) return Rational{1};
    auto ratio = algebra::simplify(E::div(UExpr(A.clone()), UExpr(B.clone())));
    if (auto r = is_rational_number(*ratio)) return *r;
    if (algebra::structurally_equal(A, *E::neg(UExpr(B.clone())))) return Rational{-1};
    return std::nullopt;
}

} // namespace integration
} // namespace detail
} // namespace algebra
