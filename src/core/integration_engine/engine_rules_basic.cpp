// ── Integration Engine v2 — tier 1 — constants, powers, registry row, linearity ──────────────────────────────────────────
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
// ── direct rules (inner function is exactly the variable) ─────────────────────

// ∫ c dx = c·x
auto const_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Number)
        return nullptr;
    return Expr::mul(Expr::number(e.num()), Expr::variable(ctx.var));
}

// ∫ x^n dx = x^(n+1)/(n+1) for exact rational n; ∫ x dx is n = 1; ∫ sqrt(x) dx
// is n = 1/2; the n = -1 case is log(x) (matching inv_affine's 1/x -> log(x)).
auto power_rule(const Expr& e, Context& ctx) -> UExpr {
    std::optional<NumValue> n_opt;
    if (e.op == Expr::Op::Pow && e.lhs && e.lhs->op == Expr::Op::Variable
        && std::string_view(e.lhs->name()) == ctx.var && e.rhs) {
        n_opt = exponent_num(*e.rhs);
    } else if (e.op == Expr::Op::Variable && std::string_view(e.name()) == ctx.var) {
        n_opt = num1();
    } else if (e.op == Expr::Op::Apply && fl::kind_of(e.sym_id()) == fl::Kind::Sqrt
               && e.args().size() == 1 && e.args()[0] && e.args()[0]->op == Expr::Op::Variable
               && std::string_view(e.args()[0]->name()) == ctx.var) {
        n_opt = NumValue{std::int64_t{1}} / NumValue{std::int64_t{2}}; // sqrt = x^(1/2)
    } else {
        return nullptr;
    }
    if (!n_opt || !n_opt->ok() || !n_opt->is_exact())
        return nullptr;
    const NumValue n = *n_opt;
    const NumValue n1 = n + num1();
    if (n1 == num0())
        return app_var(fl::name_of(fl::Kind::Log), ctx.var); // n = -1 → log(x)
    return Expr::div(Expr::pow(Expr::variable(ctx.var), Expr::number(n1)), Expr::number(n1));
}

// ∫ num/x^n dx: the denominator x^n makes this num · x^(-n), so the power rule
// applies at exponent -n. n = 1 is refused (1/x is the log family, inv_affine).
auto reciprocal_power(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (e.lhs->op != Expr::Op::Number)
        return nullptr;
    const Expr& d = *e.rhs;
    if (d.op != Expr::Op::Pow || !d.lhs || !d.rhs)
        return nullptr;
    if (d.lhs->op != Expr::Op::Variable || std::string_view(d.lhs->name()) != ctx.var)
        return nullptr;
    auto n_opt = exponent_num(*d.rhs);
    if (!n_opt || !n_opt->ok() || !n_opt->is_exact())
        return nullptr;
    const NumValue m = (num0() - *n_opt) + num1(); // -n + 1
    if (m == num0())
        return nullptr; // n = 1 → 1/x → log
    auto pw = Expr::div(Expr::pow(Expr::variable(ctx.var), Expr::number(m)), Expr::number(m));
    if (e.lhs->num() == num1())
        return pw;
    return Expr::mul(Expr::number(e.lhs->num()), std::move(pw));
}

// ── direct-family rules (inner == the variable) — REGISTRY-DRIVEN ───────────
// One callback over the funclib table replaces what used to be six separate
// strategies (exp/sin/cos, sinh/cosh/tanh, log, atan/asin/acos, tan, cot): each
// function's row carries its own direct antiderivative hook. Adding a function
// with a direct rule is one row in the registry, not a new strategy here.
// Known functions without a hook decline honestly.
auto self_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Apply)
        return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0])
        return nullptr;
    const Expr& f = *args[0];
    if (f.op != Expr::Op::Variable || std::string_view(f.name()) != ctx.var)
        return nullptr;
    const auto* ent = fl::lookup(e.name());
    if (!ent || !ent->integrate_self)
        return nullptr;
    return ent->integrate_self(f);
}

// ── recursive (linear) strategies — family expansion ──────────────────────────

// ∫ (-f) dx = -∫ f dx   (peel a unary minus so the inner family still fires;
// without this the residual of by-parts on x·sin(x) hits a bare Neg and dies)
auto neg_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Neg || !e.lhs)
        return nullptr;
    auto F = solve(*e.lhs, ctx);
    if (!F)
        return nullptr;
    return Expr::neg(std::move(F));
}

// ∫ (f ± g) dx = ∫f ± ∫g
auto linearity_sum(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Add && e.op != Expr::Op::Sub)
        return nullptr;
    if (!e.lhs || !e.rhs)
        return nullptr;
    auto F = solve(*e.lhs, ctx);
    auto G = solve(*e.rhs, ctx);
    if (!F || !G)
        return nullptr;
    return e.op == Expr::Op::Add ? Expr::add(std::move(F), std::move(G))
                                 : Expr::sub(std::move(F), std::move(G));
}

// ∫ c·f dx = c·∫f dx
auto linearity_scale(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const Expr* num_leaf = nullptr;
    const Expr* other = nullptr;
    if (e.lhs->op == Expr::Op::Number) {
        num_leaf = e.lhs.get();
        other = e.rhs.get();
    } else if (e.rhs->op == Expr::Op::Number) {
        num_leaf = e.rhs.get();
        other = e.lhs.get();
    } else
        return nullptr;
    if (other->op == Expr::Op::Number)
        return nullptr;
    auto F = solve(*other, ctx);
    if (!F)
        return nullptr;
    return Expr::mul(Expr::number(num_leaf->num()), std::move(F));
}

// ∫ f/c dx = (∫ f dx)/c — the quotient twin of linearity_scale. Together folds
// by-parts residuals into the Div(var, number) shape (x/2), which no other rule
// matches; without this the recursion stalls one node short of closing.
auto scale_div(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number)
        return nullptr;
    auto F = solve(*e.lhs, ctx);
    if (!F)
        return nullptr;
    return Expr::div(std::move(F), UExpr(e.rhs->clone()));
}

} // namespace detail
} // namespace algebra::engine
