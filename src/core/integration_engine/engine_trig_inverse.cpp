// ── Integration Engine v2 — inverse-trig and sec/csc pair identities ──────────────────────────────────────────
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
// ── inverse-trig rules ────────────────────────────────────────────────────────

// ∫ 1/(1+x²) dx = atan(x)   (denominator 1 + x², in either addend order)
auto atan_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (e.lhs->op != Expr::Op::Number || e.lhs->num() != num1())
        return nullptr;
    const Expr& h = *e.rhs;
    if (h.op != Expr::Op::Add || !h.lhs || !h.rhs)
        return nullptr;
    auto is_sq = [&](const Expr& p) {
        return p.op == Expr::Op::Pow && p.lhs && p.lhs->op == Expr::Op::Variable
               && std::string_view(p.lhs->name()) == ctx.var && p.rhs
               && p.rhs->op == Expr::Op::Number && p.rhs->num() == NumValue{std::int64_t{2}};
    };
    auto is_one = [&](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    if (!((is_sq(*h.lhs) && is_one(*h.rhs)) || (is_one(*h.lhs) && is_sq(*h.rhs))))
        return nullptr;
    return app_var(fl::name_of(fl::Kind::Atan), ctx.var);
}

// ∫ 1/sqrt(1-x²) dx = asin(x)
auto asin_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (e.lhs->op != Expr::Op::Number || e.lhs->num() != num1())
        return nullptr;
    const Expr& s = *e.rhs;
    if (s.op != Expr::Op::Apply || fl::kind_of(s.sym_id()) != fl::Kind::Sqrt)
        return nullptr;
    const auto& sargs = s.args();
    if (sargs.size() != 1 || !sargs[0])
        return nullptr;
    const Expr& h = *sargs[0];
    // h must be 1 - x²
    if (h.op != Expr::Op::Sub || !h.lhs || !h.rhs)
        return nullptr;
    const bool one_minus =
        h.lhs->op == Expr::Op::Number && h.lhs->num() == num1() && h.rhs->op == Expr::Op::Pow
        && h.rhs->lhs && h.rhs->lhs->op == Expr::Op::Variable
        && std::string_view(h.rhs->lhs->name()) == ctx.var && h.rhs->rhs
        && h.rhs->rhs->op == Expr::Op::Number && h.rhs->rhs->num() == NumValue{std::int64_t{2}};
    if (!one_minus)
        return nullptr;
    return app_var(fl::name_of(fl::Kind::Asin), ctx.var);
}

// ∫ sec(x)² dx = tan(x) ;  ∫ csc(x)² dx = −cot(x)
auto trig_sq(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number || e.rhs->num() != NumValue{std::int64_t{2}})
        return nullptr;
    if (is_app_kind(*e.lhs, fl::Kind::Sec, ctx.var))
        return app_var(fl::name_of(fl::Kind::Tan), ctx.var);
    if (is_app_kind(*e.lhs, fl::Kind::Csc, ctx.var))
        return Expr::neg(app_var(fl::name_of(fl::Kind::Cot), ctx.var));
    return nullptr;
}

// ∫ sec(x)·tan(x) dx = sec(x) ;  ∫ csc(x)·cot(x) dx = −csc(x)  (factor order free)
auto trig_prod(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& a = *e.lhs;
    const Expr& b = *e.rhs;
    auto both = [&](fl::Kind k1, fl::Kind k2) {
        return (is_app_kind(a, k1, ctx.var) && is_app_kind(b, k2, ctx.var))
               || (is_app_kind(a, k2, ctx.var) && is_app_kind(b, k1, ctx.var));
    };
    if (both(fl::Kind::Sec, fl::Kind::Tan))
        return app_var(fl::name_of(fl::Kind::Sec), ctx.var);
    if (both(fl::Kind::Csc, fl::Kind::Cot))
        return Expr::neg(app_var(fl::name_of(fl::Kind::Csc), ctx.var));
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
