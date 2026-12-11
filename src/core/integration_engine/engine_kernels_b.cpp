// ── Integration Engine v2 — §2.02 #6 kernel: poly×exp by undetermined coefficients + affine log ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include "core/polynomial/polynomial_detail.hpp"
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
// ── §2.02 extra kernels: affine log, poly×exp chain, constant-scaled chain ─────
// Three families the hub declined although the formula table covers them. Each
// builds its candidate and hands it to confirmed(), so none of them can ship a
// primitive that does not differentiate back.

// ∫ log(a·x + b) dx = ((a·x + b)/a)·log(a·x + b) − x        (§2.02 #5 by parts)
auto log_affine_rule(const Expr& e, Context& ctx) -> UExpr {
    if (fl::kind_of(e.sym_id()) != fl::Kind::Log)
        return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0])
        return nullptr;
    const auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0())
        return nullptr;
    auto inner = div_slope(UExpr(args[0]->clone()), *a);      // (a·x+b)/a
    auto term = Expr::mul(std::move(inner), app1(fl::name_of(fl::Kind::Log), *args[0]));
    auto F = Expr::sub(std::move(term), Expr::variable(ctx.var));
    if (confirmed(F, e, ctx.var))
        return F;
    return nullptr;
}

// ∫ P(x)·e^(a·x+b) dx = Q(x)·e^(a·x+b) with Q by undetermined coefficients:
// d/dx[Q·e^u] = (Q' + a·Q)·e^u, so the coefficient of x^r in Q' + aQ is
// (r+1)·q_{r+1} + a·q_r — a triangular rational system, no recursion, no search.
auto poly_exp_rule(const Expr& e, Context& ctx) -> UExpr {
    using detail::polynomial::CoefficientMap;
    std::vector<const Expr*> factors;
    flatten_mul(e, factors);
    const Expr* exp_node = nullptr;
    std::vector<const Expr*> rest;
    for (const Expr* f : factors) {
        if (!exp_node && fl::kind_of(f->sym_id()) == fl::Kind::Exp && f->args().size() == 1
            && f->args()[0]) {
            exp_node = f;
            continue;
        }
        rest.push_back(f);
    }
    if (!exp_node)
        return nullptr;
    const auto a = affine_slope(*exp_node->args()[0], ctx.var);
    if (!a || *a == num0())
        return nullptr;                       // plain e^x is self_rule's job
    auto p_expr = fold_factors(std::move(rest));
    if (!p_expr)
        return nullptr;
    CoefficientMap P;
    if (!detail::polynomial::try_to_polynomial(*p_expr, P))
        return nullptr;
    const int deg_p = poly_degree(P, ctx.var_sym());
    if (deg_p < 0 || deg_p > 24)
        return nullptr;

    // Unknowns q_0..q_n; row r reads (r+1)·q_{r+1} + a·q_r = p_r.
    const int n = deg_p;
    std::vector<std::vector<Rational>> A(static_cast<std::size_t>(n + 1),
                                         std::vector<Rational>(static_cast<std::size_t>(n + 1),
                                                              Rational{0}));
    for (int r = 0; r <= n; ++r) {
        if (r + 1 <= n)
            A[static_cast<std::size_t>(r)][static_cast<std::size_t>(r + 1)]
                = Rational{static_cast<std::int64_t>(r + 1)};
        A[static_cast<std::size_t>(r)][static_cast<std::size_t>(r)]
            = A[static_cast<std::size_t>(r)][static_cast<std::size_t>(r)]
                  + a->to_rational();
    }
    std::vector<Rational> b(static_cast<std::size_t>(n + 1), Rational{0});
    for (const auto& [mon, c] : P) {
        const auto r = static_cast<int>(detail::polynomial::degree_of_var(mon, ctx.var_sym()));
        if (r >= 0 && r <= n)
            b[static_cast<std::size_t>(r)] = b[static_cast<std::size_t>(r)] + c;
    }
    auto sol = solve_particular(std::move(A), std::move(b));
    if (!sol)
        return nullptr;
    CoefficientMap q;
    bool any = false;
    for (std::size_t i = 0; i < sol->size(); ++i) {
        if ((*sol)[i] == Rational{0})
            continue;
        if (!detail::polynomial::add_term(q, mono_pow(ctx.var_sym(), static_cast<std::int64_t>(i)),
                                          (*sol)[i]))
            return nullptr;
        any = true;
    }
    if (!any)
        return nullptr;
    auto F = Expr::mul(detail::polynomial::from_polynomial(q), UExpr(exp_node->clone()));
    if (confirmed(F, e, ctx.var))
        return F;
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
