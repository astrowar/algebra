// ── Integration Engine v2 — affine-substitution strategies (inner = a·x+b) ──────────────────────────────────────────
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
// ── affine-substitution strategies (inner == a·x + b, a ≠ 0) ──────────────────
// ∫ f(a·x+b) dx = F(a·x+b)/a — the chain-rule reversal, shared decomposition.

// ∫ n/(a·x+b) dx = n·log(a·x+b)/a   (n a numeric leaf; covers ∫1/x, ∫1/(ax+b))
auto inv_affine(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (e.lhs->op != Expr::Op::Number)
        return nullptr; // numeric numerator only
    auto a = affine_slope(*e.rhs, ctx.var);
    if (!a || *a == num0())
        return nullptr;
    auto log_g = app1(fl::name_of(fl::Kind::Log), *e.rhs);
    UExpr num_log = (e.lhs->num() == num1())
                        ? std::move(log_g)
                        : Expr::mul(Expr::number(e.lhs->num()), std::move(log_g));
    return div_slope(std::move(num_log), *a);
}

// ∫ e^(a·x+b) dx = e^(a·x+b)/a
auto affine_exp(const Expr& e, Context& ctx) -> UExpr {
    if (fl::kind_of(e.sym_id()) != fl::Kind::Exp)
        return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0])
        return nullptr;
    auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0())
        return nullptr;
    return div_slope(app1(fl::name_of(fl::Kind::Exp), *args[0]), *a);
}

// ∫ sin(a·x+b) dx = -cos(a·x+b)/a ;  ∫ cos(a·x+b) dx = sin(a·x+b)/a
// The primitive comes from the SAME function's registry row — its chain-reversal
// hook IS ∫sin(u)du = −cos(u) / ∫cos(u)du = sin(u) applied to the inner.
auto affine_trig(const Expr& e, Context& ctx) -> UExpr {
    const auto k = fl::kind_of(e.sym_id());
    if (k != fl::Kind::Sin && k != fl::Kind::Cos)
        return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0])
        return nullptr;
    auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0())
        return nullptr;
    const auto* ent = fl::lookup(e.name());
    if (!ent || !ent->anti_composed)
        return nullptr;
    return div_slope(ent->anti_composed(*args[0]), *a);
}

// ∫ (a·x+b)^n dx = (a·x+b)^(n+1) / (a·(n+1))   (n exact, n ≠ -1)
auto affine_pow(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number)
        return nullptr;
    auto a = affine_slope(*e.lhs, ctx.var);
    if (!a || *a == num0())
        return nullptr;
    const NumValue n = e.rhs->num();
    if (!n.is_exact())
        return nullptr;
    const NumValue n1 = n + num1();
    if (n1 == num0())
        return nullptr; // n = -1: inv_affine
    const NumValue den = *a * n1;
    return Expr::div(Expr::pow(e.lhs->clone(), Expr::number(n1)), Expr::number(den));
}

} // namespace detail
} // namespace algebra::engine
