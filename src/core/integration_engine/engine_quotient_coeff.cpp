// ── Integration Engine v2 — §2.02 #11 by undetermined coefficients ──────────────────────────────────────────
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
auto quotient_coeff_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    CoefficientMap P;
    if (!detail::polynomial::try_to_polynomial(*e.lhs, P))
        return nullptr;                     // numerator outside the polynomial grammar
    if (P.empty())
        return nullptr;

    // φ comes either straight off the denominator (…/φ²) or as the exact square
    // root of an already-expanded denominator — the matrix rows are generated in
    // expanded form, and that shape is just as valid (§2.02 #11).
    std::unique_ptr<Expr> phi_own;
    const Expr* phi = nullptr;
    CoefficientMap Q;
    if (e.rhs->op == Expr::Op::Pow && e.rhs->lhs && e.rhs->rhs) {
        const auto two = exponent_num(*e.rhs->rhs);
        if (two && *two == num2()) {
            phi = e.rhs->lhs.get();
            if (!detail::polynomial::try_to_polynomial(*phi, Q))
                return nullptr;
        }
    }
    if (!phi) {
        if (!detail::polynomial::try_to_polynomial(*e.rhs, Q))
            return nullptr;
        auto rt = poly_square_root(Q, ctx.var_sym());
        if (!rt)
            return nullptr;
        phi_own = detail::polynomial::from_polynomial(*rt);
        phi = phi_own.get();
    }
    if (!phi || Q.empty())
        return nullptr;

    auto phip_e = derivative(UExpr(phi->clone()), ctx.var);
    if (!phip_e)
        return nullptr;
    CoefficientMap Qp;
    if (!detail::polynomial::try_to_polynomial(*phip_e, Qp))
        return nullptr;

    const int deg_p = poly_degree(P, ctx.var_sym());
    if (deg_p < 0)
        return nullptr;
    // deg(f'φ − φ'f) ≤ deg f + deg φ − 1 must cover deg P, and anything past this
    // bound is search, not algebra (§12 keeps the size fixed, not open-ended).
    const int k_max = std::min(deg_p, 24);
    // The system must be the polynomial IDENTITY f'φ − φ'f = P, so every degree the
    // left side can reach has to be an equation: stopping at deg P silently drops
    // the top constraints and lets a spurious solution through (observed on
    // (77x⁴+…)/(49x⁴+…), where a 5th-degree residual went unchecked).
    const int deg_phi = poly_degree(Q, ctx.var_sym());
    const int rows = std::max(deg_p, (k_max < 0 ? 0 : k_max) + std::max(deg_phi, 0) - 1) + 1;
    if (rows > 64)
        return nullptr;                     // keep the linear algebra bounded (§12)
    std::vector<std::vector<Rational>> A(static_cast<std::size_t>(rows),
                                         std::vector<Rational>(static_cast<std::size_t>(k_max + 1),
                                                              Rational{0}));
    for (int i = 0; i <= k_max; ++i) {
        CoefficientMap x_i;
        if (!detail::polynomial::add_term(x_i, mono_pow(ctx.var_sym(), i), Rational{1}))
            return nullptr;
        CoefficientMap dx_i;
        if (i > 0 && !detail::polynomial::add_term(dx_i, mono_pow(ctx.var_sym(), i - 1), Rational{i}))
            return nullptr;
        auto t1 = detail::polynomial::mul_map(dx_i, Q);
        auto t2 = detail::polynomial::mul_map(Qp, x_i);
        if (!t1 || !t2)
            return nullptr;
        for (int r = 0; r < rows; ++r)
            A[static_cast<std::size_t>(r)][static_cast<std::size_t>(i)]
                = coeff_at(*t1, r, ctx.var_sym()) - coeff_at(*t2, r, ctx.var_sym());
    }
    std::vector<Rational> b(static_cast<std::size_t>(rows), Rational{0});
    for (const auto& [mon, c] : P) {
        const auto r = static_cast<int>(detail::polynomial::degree_of_var(mon, ctx.var_sym()));
        if (r >= 0 && r < rows)
            b[static_cast<std::size_t>(r)] = b[static_cast<std::size_t>(r)] + c;
    }
    auto sol = solve_particular(std::move(A), std::move(b));
    if (!sol)
        return nullptr;
    CoefficientMap f;
    bool any = false;
    for (std::size_t i = 0; i < sol->size(); ++i) {
        if ((*sol)[i] == Rational{0})
            continue;
        if (!detail::polynomial::add_term(
                f, mono_pow(ctx.var_sym(), static_cast<std::int64_t>(i)), (*sol)[i]))
            return nullptr;
        any = true;
    }
    if (!any)
        return nullptr;
    auto F = Expr::div(detail::polynomial::from_polynomial(f), UExpr(phi->clone()));
    if (confirmed(F, e, ctx.var))
        return F;
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
