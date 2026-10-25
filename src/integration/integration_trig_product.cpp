// ── Symbolic integration: distinct-frequency trigonometric products ───────────
// TBL-067: sin(ax)^2 * cos(bx)
// TBL-069: cos(ax)^2 * sin(bx)
// TBL-071: sin(ax)^2 * cos(bx)^2  (a != b)
// TBL-072: sin(ax)^2 * cos(ax)^2  (a == b)
#include <algebra/integration/integration_detail.hpp>
#include <cstdlib>
#include <string>
#include <string_view>
#include <utility>

namespace algebra::detail::integration {

using E = Expr;

namespace {
// Integral of cos(w*x): sin(w*x)/w if w != 0, else x
auto int_cos(int w, std::string_view var) -> UExpr {
    if (w == 0) return var_node(var);
    if (w < 0) {
        // cos(-w*x) = cos(|w|*x)
        return int_cos(-w, var);
    }
    return div2(apply1("sin", mul2(var_node(var), number_int(w))), number_int(w));
}

// Integral of sin(w*x): -cos(w*x)/w if w != 0, else 0
auto int_sin(int w, std::string_view var) -> UExpr {
    if (w == 0) return number_zero();
    if (w < 0) {
        // sin(-w*x) = -sin(|w|*x) -> primitive is cos(|w|*x)/|w|
        return div2(apply1("cos", mul2(var_node(var), number_int(-w))), number_int(-w));
    }
    return div2(E::neg(apply1("cos", mul2(var_node(var), number_int(w)))), number_int(w));
}
} // namespace

auto try_trig_product(const E& e, std::string_view var) -> TermOutcome {
    if (e.op != E::Op::Mul || !e.lhs || !e.rhs) return TermOutcome{};

    int a = 0, b = 0;

    // Helper: matches sin(a*x)^2
    auto is_sin_sq = [&](const E& n, int& k) -> bool {
        return n.op == E::Op::Pow && n.lhs && n.rhs && is_int_number(*n.rhs) == 2
            && match_scaled_fn(*n.lhs, "sin", var, k);
    };
    // Helper: matches cos(a*x)^2
    auto is_cos_sq = [&](const E& n, int& k) -> bool {
        return n.op == E::Op::Pow && n.lhs && n.rhs && is_int_number(*n.rhs) == 2
            && match_scaled_fn(*n.lhs, "cos", var, k);
    };

    // 1. TBL-072: sin(ax)^2 * cos(ax)^2  (a == b)
    //    TBL-071: sin(ax)^2 * cos(bx)^2  (a != b)
    if ((is_sin_sq(*e.lhs, a) && is_cos_sq(*e.rhs, b)) ||
        (is_sin_sq(*e.rhs, a) && is_cos_sq(*e.lhs, b))) {
        if (a == b) {
            // sin(ax)^2*cos(ax)^2 = (1 - cos(4ax)) / 8
            // Primitive: x/8 - sin(4ax)/(32a)
            auto t1 = div2(var_node(var), number_int(8));
            auto t2 = div2(apply1("sin", mul2(var_node(var), number_int(4 * a))), number_int(32 * a));
            return make_outcome(sub2(std::move(t1), std::move(t2)));
        } else {
            // (1 - cos(2ax))/2 * (1 + cos(2bx))/2
            // = 1/4 - cos(2ax)/4 + cos(2bx)/4 - cos(2(a+b)x)/8 - cos(2(a-b)x)/8
            auto p1 = div2(var_node(var), number_int(4));
            auto p2 = div2(int_cos(2 * a, var), number_int(4));
            auto p3 = div2(int_cos(2 * b, var), number_int(4));
            auto p4 = div2(int_cos(2 * (a + b), var), number_int(8));
            auto p5 = div2(int_cos(2 * (a - b), var), number_int(8));
            auto res = sub2(std::move(p1), std::move(p2));
            res = add2(std::move(res), std::move(p3));
            res = sub2(std::move(res), std::move(p4));
            res = sub2(std::move(res), std::move(p5));
            return make_outcome(std::move(res));
        }
    }

    // 2. TBL-067: sin(ax)^2 * cos(bx)
    //    Integrand: cos(bx)/2 - cos((2a+b)x)/4 - cos((2a-b)x)/4
    //    Primitive: int_cos(b)/2 - int_cos(2a+b)/4 - int_cos(2a-b)/4
    auto try_sin_sq_cos = [&](const E& s2, const E& c) -> std::optional<TermOutcome> {
        if (is_sin_sq(s2, a) && match_scaled_fn(c, "cos", var, b)) {
            auto t1 = div2(int_cos(b, var), number_int(2));
            auto t2 = div2(int_cos(2 * a + b, var), number_int(4));
            auto t3 = div2(int_cos(2 * a - b, var), number_int(4));
            auto res = sub2(sub2(std::move(t1), std::move(t2)), std::move(t3));
            return make_outcome(std::move(res));
        }
        return std::nullopt;
    };
    if (auto r = try_sin_sq_cos(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_sin_sq_cos(*e.rhs, *e.lhs)) return std::move(*r);

    // 3. TBL-069: cos(ax)^2 * sin(bx)
    //    Integrand: sin(bx)/2 + sin((2a+b)x)/4 - sin((2a-b)x)/4
    //    Primitive: int_sin(b)/2 + int_sin(2a+b)/4 - int_sin(2a-b)/4
    auto try_cos_sq_sin = [&](const E& c2, const E& s) -> std::optional<TermOutcome> {
        if (is_cos_sq(c2, a) && match_scaled_fn(s, "sin", var, b)) {
            auto t1 = div2(int_sin(b, var), number_int(2));
            auto t2 = div2(int_sin(2 * a + b, var), number_int(4));
            auto t3 = div2(int_sin(2 * a - b, var), number_int(4));
            auto res = sub2(add2(std::move(t1), std::move(t2)), std::move(t3));
            return make_outcome(std::move(res));
        }
        return std::nullopt;
    };
    if (auto r = try_cos_sq_sin(*e.lhs, *e.rhs)) return std::move(*r);
    if (auto r = try_cos_sq_sin(*e.rhs, *e.lhs)) return std::move(*r);

    return TermOutcome{};
}

} // namespace algebra::detail::integration
