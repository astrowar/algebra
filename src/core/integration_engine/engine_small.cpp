// ── Integration Engine v2 — number/affine/app builders — shared micro-helpers ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace detail {
// ── small helpers ─────────────────────────────────────────────────────────────

auto num1() -> NumValue {
    return NumValue{std::int64_t{1}};
}

auto num0() -> NumValue {
    return NumValue{std::int64_t{0}};
}

auto num2() -> NumValue {
    return NumValue{std::int64_t{2}};
}

auto num3() -> NumValue {
    return NumValue{std::int64_t{3}};
}

// The slope `a` of an affine inner function g = a·var + b, or nullopt when g is
// not affine in var (x^2, sin(x), a product of two variables, …). Written once
// and shared by every affine-substitution strategy: the chain-rule reversal
// ∫ f(a·x+b) dx = F(a·x+b)/a is only valid when g' = a is a nonzero constant.
auto affine_slope(const Expr& g, std::string_view var) -> std::optional<NumValue> {
    switch (g.op) {
    case Expr::Op::Variable:
        return std::string_view(g.name()) == var ? std::optional<NumValue>{num1()} : std::nullopt;
    case Expr::Op::Number:
        return std::optional<NumValue>{num0()}; // constant: slope 0
    case Expr::Op::Neg:
        if (!g.lhs)
            return std::nullopt;
        if (auto s = affine_slope(*g.lhs, var))
            return num0() - *s;
        return std::nullopt;
    case Expr::Op::Mul: {
        if (!g.lhs || !g.rhs)
            return std::nullopt;
        // c · h  (c numeric): slope(c·h) = c · slope(h). Covers c·x and
        // c·(affine); a product of two variables falls through to nullopt.
        if (g.lhs->op == Expr::Op::Number) {
            if (auto s = affine_slope(*g.rhs, var))
                return g.lhs->num() * *s;
            return std::nullopt;
        }
        if (g.rhs->op == Expr::Op::Number) {
            if (auto s = affine_slope(*g.lhs, var))
                return *s * g.rhs->num();
            return std::nullopt;
        }
        return std::nullopt;
    }
    case Expr::Op::Add:
    case Expr::Op::Sub: {
        if (!g.lhs || !g.rhs)
            return std::nullopt;
        auto ls = affine_slope(*g.lhs, var);
        auto rs = affine_slope(*g.rhs, var);
        if (!ls || !rs)
            return std::nullopt;
        return g.op == Expr::Op::Add ? std::optional<NumValue>{*ls + *rs}
                                     : std::optional<NumValue>{*ls - *rs};
    }
    default:
        return std::nullopt; // Pow(n≠1), Apply, Div…
    }
}

// r / a, but r unchanged when a == 1 (keeps ∫e^x = e^x rather than e^x/1).
auto div_slope(UExpr r, const NumValue& a) -> UExpr {
    if (a == num1())
        return r;
    return Expr::div(std::move(r), Expr::number(a));
}

// Build a single-argument application node (UExpr is move-only, so no
// initializer_list): f(clone_of_arg).
auto app1(std::string_view fn, const Expr& arg) -> UExpr {
    std::vector<UExpr> a;
    a.push_back(arg.clone());
    return Expr::apply(fn, std::move(a));
}

// f(var) applied to a freshly built variable leaf (UExpr is move-only, so the
// vector is built with push_back rather than an initializer_list).
auto app_var(std::string_view fn, std::string_view var) -> UExpr {
    std::vector<UExpr> a;
    a.push_back(Expr::variable(var));
    return Expr::apply(fn, std::move(a));
}

// Read an exponent as a NumValue, folding the parser's unfolded forms: a bare
// Number, a Neg(...) (so x^-2 works), or a Div(Number, Number) (so the exponent
// 1/2 — which the parser keeps as a Div node, not a folded Rational leaf — works).
auto exponent_num(const Expr& e) -> std::optional<NumValue> {
    switch (e.op) {
    case Expr::Op::Number:
        return e.num();
    case Expr::Op::Neg:
        if (e.lhs) {
            if (auto inner = exponent_num(*e.lhs))
                return num0() - *inner;
        }
        return std::nullopt;
    case Expr::Op::Div:
        if (e.lhs && e.rhs && e.lhs->op == Expr::Op::Number && e.rhs->op == Expr::Op::Number)
            return e.lhs->num() / e.rhs->num();
        return std::nullopt;
    default:
        return std::nullopt;
    }
}

// ── single-factor transcendental identities ─────────────────────────────────
// The direct rules for exp/sin/cos/sinh/cosh/tanh/log/atan/asin/acos/tan/cot
// are registry-driven (self_rule above — one row per function in funclib). What
// remains here is the PAIR facts: identities relating two functions at once that
// no per-function row can carry.

// Is `e` the application kind(var)? (var is the integration variable)
auto is_app_kind(const Expr& e, fl::Kind k, std::string_view var) -> bool {
    return e.op == Expr::Op::Apply && fl::kind_of(e.sym_id()) == k && e.args().size() == 1
           && e.args()[0] && e.args()[0]->op == Expr::Op::Variable
           && std::string_view(e.args()[0]->name()) == var;
}

// ── reduction formulas (§10): families reducing to themselves at n−1 ─────────

// Is `e` the square of var? (the x² inside the 1+x² shapes)
auto is_var_square(const Expr& e, std::string_view var) -> bool {
    return e.op == Expr::Op::Pow && e.lhs && e.lhs->op == Expr::Op::Variable
           && std::string_view(e.lhs->name()) == var && e.rhs && e.rhs->op == Expr::Op::Number
           && e.rhs->num() == num2();
}

// ── integration by parts (§3) ───────────────────────────────────────────────

// Is `e` a polynomial in var (built from var, numbers, +, -, *, and non-negative
// integer powers, with no transcendental function)? A polynomial factor is the
// `u` of by-parts: differentiating it yields something simpler, and the degree
// drops each round, so the recursion terminates.
auto is_polynomial(const Expr& e, std::string_view var) -> bool {
    switch (e.op) {
    case Expr::Op::Number:
    case Expr::Op::Variable:
        return true;
    case Expr::Op::Neg:
        return e.lhs && is_polynomial(*e.lhs, var);
    case Expr::Op::Add:
    case Expr::Op::Sub:
    case Expr::Op::Mul:
        return e.lhs && e.rhs && is_polynomial(*e.lhs, var) && is_polynomial(*e.rhs, var);
    case Expr::Op::Pow: {
        if (!e.lhs || !is_polynomial(*e.lhs, var))
            return false;
        if (!e.rhs || e.rhs->op != Expr::Op::Number)
            return false;
        const auto n = e.rhs->num().as_int();
        return n && *n >= 0;
    }
    default:
        return false; // Apply (exp/sin/…), Div, … are not polynomial
    }
}

} // namespace detail
} // namespace algebra::engine
