// ── Integration Engine v2 — equality up to factor order & numeric scale ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include <algebra/integration_engine/engine.hpp>
#include "integration_engine/engine_detail.hpp"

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
// ── equality up to factor order ───────────────────────────────────────────────
// The chain rule emits products with their factors in whatever order the
// differentiation rules fired (2x·e^(x²) vs e^(x²)·(2x)). Comparing the FLATTENED
// factor multisets accepts exactly the commutative identity — no simplification,
// no cost model, O(n²) over a handful of factors.
auto flatten_mul(const Expr& e, std::vector<const Expr*>& out) -> void {
    if (e.op == Expr::Op::Mul && e.lhs && e.rhs) {
        flatten_mul(*e.lhs, out);
        flatten_mul(*e.rhs, out);
    } else {
        out.push_back(&e);
    }
}

// Multiply borrowed factors into one owned expression (the unit when empty).
auto fold_factors(std::vector<const Expr*> factors) -> UExpr {
    UExpr acc = Expr::number(NumValue{std::int64_t{1}});
    for (const Expr* f : factors)
        acc = Expr::mul(std::move(acc), UExpr(f->clone()));
    return acc;
}

auto same_up_to_factors(const Expr& a, const Expr& b) -> bool {
    std::vector<const Expr*> fa, fb;
    flatten_mul(a, fa);
    flatten_mul(b, fb);
    if (fa.size() != fb.size())
        return false;
    std::vector<bool> used(fb.size(), false);
    for (const Expr* x : fa) {
        bool found = false;
        for (std::size_t i = 0; i < fb.size(); ++i) {
            if (!used[i] && structurally_equal(*x, *fb[i])) {
                used[i] = true;
                found = true;
                break;
            }
        }
        if (!found)
            return false;
    }
    return true;
}

// Equality up to an exact numeric scale: flatten both products into
// (numeric product, remaining factors); when the remainders match up to order,
// the scale is a/b. The chain rule emits g' with the constant scattered inside
// nested products ((2x)·exp(x²)), so the textual quotient stalls on a ratio no
// polynomial GCD can reach even though the factors match perfectly.
auto scale_match(const Expr& a, const Expr& b) -> std::optional<NumValue> {
    std::vector<const Expr*> fa, fb;
    flatten_mul(a, fa);
    flatten_mul(b, fb);
    NumValue ca{std::int64_t{1}}, cb{std::int64_t{1}};
    std::vector<const Expr*> ra, rb;
    for (const Expr* p : fa) {
        if (p->op == Expr::Op::Number && p->num().ok() && p->num().is_exact())
            ca = ca * p->num();
        else
            ra.push_back(p);
    }
    for (const Expr* p : fb) {
        if (p->op == Expr::Op::Number && p->num().ok() && p->num().is_exact())
            cb = cb * p->num();
        else
            rb.push_back(p);
    }
    if (ra.size() != rb.size())
        return std::nullopt;
    std::vector<bool> used(rb.size(), false);
    for (const Expr* x : ra) {
        bool found = false;
        for (std::size_t i = 0; i < rb.size(); ++i) {
            if (!used[i] && structurally_equal(*x, *rb[i])) {
                used[i] = true;
                found = true;
                break;
            }
        }
        if (!found)
            return std::nullopt;
    }
    auto c = ca / cb;
    if (!c.ok() || !c.is_exact())
        return std::nullopt;
    return c;
}

// Constant-ratio probe: is `eff` == C·gp for some exact rational C? Returns
// nullopt when the ratio is not a constant (an honest refusal input). Both sides
// are folded with `together` first — the chain rule emits g' unfurled
// (1/(x²+1)·(2x)), which only matches once normalized — and when simplify stalls
// on a nested quotient, cancel_checked runs the polynomial GCD. The value is a
// PROBE only: whatever primitive gets built still goes through confirmed()'s
// derivative check, so an honest refusal stays intact.
auto constant_ratio(UExpr eff, UExpr gp, std::string_view var) -> std::optional<NumValue> {
    (void)var;
    auto eff_t = together(std::move(eff));
    auto gp_t = together(std::move(gp));
    if (!eff_t || !gp_t)
        return std::nullopt;
    if (structurally_equal(*gp_t, *eff_t) || same_up_to_factors(*gp_t, *eff_t))
        return NumValue{std::int64_t{1}};
    // Factors matching up to a scattered numeric scale: the quotient below may
    // stall on transcendental atoms, but the multiset comparison does not care.
    if (auto s = scale_match(*eff_t, *gp_t))
        return s;
    UExpr ratio = Expr::div(UExpr(eff_t->clone()), UExpr(gp_t->clone()));
    if (auto q = simplify(UExpr(ratio->clone()));
        q && q->op == Expr::Op::Number && q->num().ok() && q->num().is_exact())
        return q->num();
    if (auto cc = cancel_checked(UExpr(ratio->clone()));
        cc.value && cc.value->op == Expr::Op::Number && cc.value->num().ok()
        && cc.value->num().is_exact())
        return cc.value->num();
    return std::nullopt;
}

// Fold every exp() factor of a product into ONE exponential: exp(a)·exp(b) =
// exp(a+b). Returns nullopt when fewer than two exponentials are present.
// Without it a hand-expanded integrand such as
//   -4*(12x^2+11)*exp(-10)*exp(-11x)*exp(-4x^3)/11
// presents three exponentials where the chain reversal needs exactly one.
auto merge_exp_argument(const std::vector<const Expr*>& factors) -> std::optional<UExpr> {
    UExpr acc;
    int count = 0;
    for (const Expr* f : factors) {
        if (fl::kind_of(f->name()) != fl::Kind::Exp || f->args().size() != 1 || !f->args()[0])
            continue;
        UExpr arg = UExpr(f->args()[0]->clone());
        acc = acc ? Expr::add(std::move(acc), std::move(arg)) : std::move(arg);
        ++count;
    }
    if (count < 2 || !acc)
        return std::nullopt;
    auto e = std::make_unique<Expr>();
    e->op = Expr::Op::Apply;
    e->extra = std::make_unique<Expr::Extra>();
    e->name() = fl::name_of(fl::Kind::Exp);
    e->args().push_back(std::move(acc));
    return e;
}

} // namespace detail
} // namespace algebra::engine
