// ── Integration Engine v2 — core + direct/recursive/affine strategies ─────────
// See engine.hpp for the design rationale (function-pointer strategies instead
// of the doc's virtual IntegrationStrategy, for binary size).
//
// The engine is three ideas stacked:
//   * a CALLBACK table — each strategy is a plain function pointer (Strategy),
//     tried in order by the first_of combinator;
//   * RECURSION — the linear strategies split f+g / c·f and call solve() back on
//     the parts, so families integrate, not just isolated monomials;
//   * a BUDGET (§12) — a firing counter bounds the combinatorial search, and an
//     exhausted budget is ResourceLimit, never a non-elementary claim.
//
// Strategy families, cheapest/most-specific first:
//   direct (inner == x)  ->  affine substitution (inner == a·x+b)  ->  inverse
//   trig  ->  hyperbolic. Each is one callback; the affine ones share the
//   affine_slope decomposition so the chain-rule reversal is written once.
//
#include <algebra/integration_engine/engine.hpp>

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/together.hpp>
#include <algebra/cancel.hpp>
#include <algebra/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace fl = algebra::funclib; // the function registry (U_SUBSTITUTION.md §6)
namespace {

// Forward declaration: the recursive strategies call back into the engine.
auto solve(const Expr& e, Context& ctx) -> UExpr;
// Forward declaration: recognisers gate their candidates through it (defined
// below with the public entry point).
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool;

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

// ── direct rules (inner function is exactly the variable) ─────────────────────

// ∫ c dx = c·x
auto const_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Number)
        return nullptr;
    return Expr::mul(Expr::number(e.num()), Expr::variable(ctx.var));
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

// ∫ x^n dx = x^(n+1)/(n+1) for exact rational n; ∫ x dx is n = 1; ∫ sqrt(x) dx
// is n = 1/2; the n = -1 case is log(x) (matching inv_affine's 1/x -> log(x)).
auto power_rule(const Expr& e, Context& ctx) -> UExpr {
    std::optional<NumValue> n_opt;
    if (e.op == Expr::Op::Pow && e.lhs && e.lhs->op == Expr::Op::Variable
        && std::string_view(e.lhs->name()) == ctx.var && e.rhs) {
        n_opt = exponent_num(*e.rhs);
    } else if (e.op == Expr::Op::Variable && std::string_view(e.name()) == ctx.var) {
        n_opt = num1();
    } else if (e.op == Expr::Op::Apply && fl::kind_of(e.name()) == fl::Kind::Sqrt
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
    if (fl::kind_of(e.name()) != fl::Kind::Exp)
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
    const auto k = fl::kind_of(e.name());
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
    if (s.op != Expr::Op::Apply || fl::kind_of(s.name()) != fl::Kind::Sqrt)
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

// ── single-factor transcendental identities ─────────────────────────────────
// The direct rules for exp/sin/cos/sinh/cosh/tanh/log/atan/asin/acos/tan/cot
// are registry-driven (self_rule above — one row per function in funclib). What
// remains here is the PAIR facts: identities relating two functions at once that
// no per-function row can carry.

// Is `e` the application kind(var)? (var is the integration variable)
auto is_app_kind(const Expr& e, fl::Kind k, std::string_view var) -> bool {
    return e.op == Expr::Op::Apply && fl::kind_of(e.name()) == k && e.args().size() == 1
           && e.args()[0] && e.args()[0]->op == Expr::Op::Variable
           && std::string_view(e.args()[0]->name()) == var;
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

// ── trig identities (power reduction & product) ──────────────────────────────
// ∫ sin²(x) dx = x/2 − sin(2x)/4 ;  ∫ cos²(x) dx = x/2 + sin(2x)/4
// (half-angle: sin² = (1−cos2x)/2, cos² = (1+cos2x)/2). The oracle reports
// these Unknown — the equality engine does not apply half-angle — which its
// criterion (!= NotEqual) accepts; the identities are standard, hand-checked.
auto trig_half_angle(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number || e.rhs->num() != NumValue{std::int64_t{2}})
        return nullptr;
    const bool is_sin = is_app_kind(*e.lhs, fl::Kind::Sin, ctx.var);
    if (!is_sin && !is_app_kind(*e.lhs, fl::Kind::Cos, ctx.var))
        return nullptr;
    auto two_x = Expr::mul(Expr::number(NumValue{std::int64_t{2}}),
                           Expr::variable(ctx.var));          // 2x
    auto sin_term = app1(fl::name_of(fl::Kind::Sin), *two_x); // sin(2x)
    auto sin2x_over4 =
        Expr::div(std::move(sin_term), Expr::number(NumValue{std::int64_t{4}})); // sin(2x)/4
    auto x_over2 =
        Expr::div(Expr::variable(ctx.var), Expr::number(NumValue{std::int64_t{2}})); // x/2
    return is_sin ? Expr::sub(std::move(x_over2), std::move(sin2x_over4))            // sin²
                  : Expr::add(std::move(x_over2), std::move(sin2x_over4));           // cos²
}

// ∫ sin(x)·cos(x) dx = sin²(x)/2   (u = sin(x); factor order free)
auto trig_sin_cos(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& a = *e.lhs;
    const Expr& b = *e.rhs;
    if (!((is_app_kind(a, fl::Kind::Sin, ctx.var) && is_app_kind(b, fl::Kind::Cos, ctx.var))
          || (is_app_kind(a, fl::Kind::Cos, ctx.var) && is_app_kind(b, fl::Kind::Sin, ctx.var))))
        return nullptr;
    auto xv = Expr::variable(ctx.var);
    auto sin_x = app1(fl::name_of(fl::Kind::Sin), *xv);
    auto sq = Expr::pow(std::move(sin_x), Expr::number(NumValue{std::int64_t{2}}));
    return Expr::div(std::move(sq), Expr::number(NumValue{std::int64_t{2}}));
}

// ── reduction formulas (§10): families reducing to themselves at n−1 ─────────

// Is `e` the square of var? (the x² inside the 1+x² shapes)
auto is_var_square(const Expr& e, std::string_view var) -> bool {
    return e.op == Expr::Op::Pow && e.lhs && e.lhs->op == Expr::Op::Variable
           && std::string_view(e.lhs->name()) == var && e.rhs && e.rhs->op == Expr::Op::Number
           && e.rhs->num() == num2();
}

// ∫ dx/(1+x²)^n for integer n ≥ 2, via the recursion of §10.2:
//   I_n = x/(2(n−1)·(1+x²)^{n−1}) + (2n−3)/(2n−2)·I_{n−1}
// The base arrives intact: n = 2 recurses on the PLAIN 1/(1+x²), which is
// atan_rule's input — the recursion bottoms out there honestly, never looping.
auto recip_sq_reduction(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    if (!(e.lhs->op == Expr::Op::Number && e.lhs->num() == num1()))
        return nullptr;
    if (e.rhs->op != Expr::Op::Pow || !e.rhs->lhs || !e.rhs->rhs)
        return nullptr;
    auto ni = e.rhs->rhs->num().as_int();
    if (!ni || *ni < 2)
        return nullptr; // n ≥ 2 (n=1 is atan_rule)
    const int n = static_cast<int>(*ni);
    const Expr& base = *e.rhs->lhs; // must be 1 + x² (both orders)
    if (base.op != Expr::Op::Add || !base.lhs || !base.rhs)
        return nullptr;
    auto is_one = [](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    if (!((is_var_square(*base.lhs, ctx.var) && is_one(*base.rhs))
          || (is_one(*base.lhs) && is_var_square(*base.rhs, ctx.var))))
        return nullptr;

    const NumValue n1_expr = num1();
    // I_{n−1}: n = 2 recurses on plain 1/(1+x²); higher n on the (n−1)-power.
    UExpr sub_den = (n == 2)
                        ? UExpr(base.clone())
                        : Expr::pow(base.clone(),
                                    Expr::number(num2() * (e.rhs->rhs->num() - n1_expr) / num2()));
    auto sub_integrand = Expr::div(Expr::number(num1()), std::move(sub_den));
    auto inner = solve(*sub_integrand, ctx);
    if (!inner)
        return nullptr;
    // x / (2(n−1)·(1+x²)^{n−1})
    const NumValue two_n_m1 = num2() * (e.rhs->rhs->num() - n1_expr);
    UExpr denpow =
        (n == 2) ? UExpr(base.clone()) : Expr::pow(base.clone(), Expr::number(two_n_m1 / num2()));
    auto t1 =
        Expr::div(Expr::variable(ctx.var), Expr::mul(Expr::number(two_n_m1), std::move(denpow)));
    // (2n−3)/(2n−2) · I_{n−1}
    const NumValue two_n = num2() * e.rhs->rhs->num();
    auto coef = Expr::number((two_n - num3()) / (two_n - num2()));
    return Expr::add(std::move(t1), Expr::mul(std::move(coef), std::move(inner)));
}

// ── trigonometric power reduction (§2.3) ─────────────────────────────────────
//   I_n = ∫ sin^n = −sin^{n−1}(x)·cos(x)/n + (n−1)/n·I_{n−2}
//   J_n = ∫ cos^n =  cos^{n−1}(x)·sin(x)/n + (n−1)/n·J_{n−2}
// Bottoms out honestly: I_0/J_0 recurse on the number 1 (const_rule), I_1/J_1
// on the bare application (direct rules). n = 2 works here too and agrees with
// the half-angle identities below.
auto trig_pow_reduce(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Pow || !e.lhs || !e.rhs)
        return nullptr;
    if (e.rhs->op != Expr::Op::Number)
        return nullptr;
    auto ni = e.rhs->num().as_int();
    if (!ni || *ni < 2)
        return nullptr; // n ≥ 2
    const bool is_sin = is_app_kind(*e.lhs, fl::Kind::Sin, ctx.var);
    if (!is_sin && !is_app_kind(*e.lhs, fl::Kind::Cos, ctx.var))
        return nullptr;

    const NumValue n = e.rhs->num();
    const NumValue nm1 = n - num1();
    auto x = Expr::variable(ctx.var);
    auto app_x = [&](fl::Kind k) { return app1(fl::name_of(k), *x); };
    // sin^{n−1}(x) · (the other function)
    auto high = [&](fl::Kind k) {
        return Expr::mul(Expr::pow(app_x(k), Expr::number(nm1)),
                         app_x(is_sin ? fl::Kind::Cos : fl::Kind::Sin));
    };
    // I_n = −sin^{n−1}·cos/n + (n−1)/n·I_{n−2} ; J_n = +cos^{n−1}·sin/n + …
    // The MINUS applies to the WHOLE sum for sin, not to its first term only.
    auto t1 = Expr::div(high(is_sin ? fl::Kind::Sin : fl::Kind::Cos), Expr::number(n));
    if (is_sin)
        t1 = Expr::neg(std::move(t1));
    // I_{n−2}, emitted so the base cases HIT existing rules instead of needing
    // new ones: n = 2 recurses on the number 1 (const_rule), n = 3 on the BARE
    // application (direct rules — a Pow(f,1) node would match nothing), and only
    // higher powers get a Pow node (n−2 ≥ 2 reaches half-angle/reduction).
    const auto kind = is_sin ? fl::Kind::Sin : fl::Kind::Cos;
    UExpr sub;
    if (nm1 == num1())
        sub = UExpr(Expr::number(num1()));
    else if (nm1 - num1() == num1())
        sub = app_x(kind);
    else
        sub = Expr::pow(app_x(kind), Expr::number(nm1 - num1()));
    auto inner = solve(*sub, ctx);
    if (!inner)
        return nullptr;
    auto scaled = Expr::mul(Expr::number(nm1 / n), std::move(inner));
    // t1 carries the sign for sin; both families then simply ADD the scaled tail.
    return Expr::add(std::move(t1), std::move(scaled));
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

// ∫ u·v' dx = u·v − ∫ u'·v dx, with u the polynomial factor (it differentiates
// to something simpler) and v' the transcendental factor (a known rule integrates
// it). Fires only on the clean polynomial × transcendental product; both-polynomial
// and both-transcendental products decline. The sub-integrals v and ∫u'·v recurse
// through solve(), bounded by the budget; a failure anywhere declines honestly.
auto by_parts(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const bool lp = is_polynomial(*e.lhs, ctx.var);
    const bool rp = is_polynomial(*e.rhs, ctx.var);
    if (lp == rp)
        return nullptr; // both or neither: decline
    const Expr* poly = lp ? e.lhs.get() : e.rhs.get();
    const Expr* tran = lp ? e.rhs.get() : e.lhs.get();
    // LIATE (doc §3.2) decides WHICH factor is u. Log and inverse-trig outrank
    // the algebraic factor: their derivative rationalises (log' = 1/x,
    // atan' = 1/(1+x²)), so the residual simplifies AND — decisively — the
    // polynomial keeps growing as v instead of vanishing as u'. Keeping the
    // polynomial as u when u' degenerates to a constant maps I onto an expression
    // containing I itself (∫x·log recursed forever until the budget caught it).
    // sin/cos/exp keep poly-as-u: their derivatives do not simplify, and
    // LIATE ranks them BELOW the algebraic factor anyway.
    auto k = fl::kind_of(tran->op == Expr::Op::Apply ? tran->name() : std::string_view{});
    const bool swap =
        (k == fl::Kind::Log || k == fl::Kind::Atan || k == fl::Kind::Asin || k == fl::Kind::Acos);
    const Expr* u = swap ? tran : poly;
    const Expr* vp = swap ? poly : tran;

    auto v = solve(*vp, ctx); // v = ∫ v'
    if (!v)
        return nullptr;
    auto up = derivative(UExpr(u->clone()), ctx.var); // u'
    if (!up)
        return nullptr;

    auto prod = Expr::mul(std::move(up), v->clone()); // u' · v
    // Normalise the residual BEFORE re-integrating: after a LIATE swap the
    // product is (x²/2)·(1/x) — unsimplified, no strategy matches it; folded,
    // it is x/2 and the power rule closes the recursion. Same discipline the
    // textbook reduction assumes ("then integrate the simpler integral").
    // `together` first: it is the pass that folds (x²/2)·(1/x) into x/2;
    // simplify/full_simplify leave that shape alone. Together passes through
    // non-rational expressions unchanged, so transcendental residuals are safe.
    auto prod_n = simplify(together(std::move(prod)));
    if (!prod_n)
        return nullptr;
    auto residual = solve(*prod_n, ctx); // ∫ u'·v
    if (!residual)
        return nullptr;

    auto u_v = Expr::mul(UExpr(u->clone()), std::move(v)); // u · v
    return Expr::sub(std::move(u_v), std::move(residual));
}

// ── u-substitution (sketch): a SEARCH over candidate inner functions ─────────
// Recognizes  integral C·g'(x)·f(g(x)) dx = C·F(g(x))  (F' = f) — the
// chain-rule reversal, with a constant factor C. Candidates come from the
// composite / power nodes of a product integrand; each is tested by checking
// the other factor is C·g' for some constant C (the quotient gfac/g' must
// simplify to a Number), and F(g) is built directly for the families we can
// antidifferentiate. Try/fail/next over the candidates, bounded by the budget —
// "ate esgotar as opcoes de u".

// The core test for ONE candidate pair: `fnode` must be a recognisable composite
// f(g) (a registry row with anti_composed, or a Pow with an exact numeric
// exponent); `gfac` must be a constant multiple C·g'. Returns C·F(g(x)) on
// success, nullptr when this candidate does not fit. Extracted so the direct
// two-side scan and the grouped fallback below share one implementation.
auto chain_reversal(const Expr& fnode, const Expr& gfac, Context& ctx) -> UExpr {
    const Expr* g = nullptr;
    const fl::Entry* ent = nullptr; // registry row when f(g) is a function
    NumValue n;                     // exponent when f(g) is a power
    bool is_pow = false;
    if (fnode.op == Expr::Op::Apply) {
        const auto& a = fnode.args();
        if (a.size() != 1 || !a[0])
            return nullptr;
        ent = fl::lookup(fnode.name());
        if (!ent || !ent->anti_composed)
            return nullptr; // unknown or no chain-reversal rule
        g = a[0].get();
    } else if (fnode.op == Expr::Op::Pow && fnode.lhs && fnode.rhs) {
        // exponent_num folds the parser's unfolded forms (Neg, Number/Number
        // Div), so x^(-1) and x^(3/2) are readable too — the -1 case feeds
        // the log family below.
        auto nv = exponent_num(*fnode.rhs);
        if (!nv || !nv->ok() || !nv->is_exact())
            return nullptr;
        is_pow = true;
        g = fnode.lhs.get();
        n = *nv;
    } else {
        return nullptr;
    }
    auto gp = derivative(UExpr(g->clone()), ctx.var); // g'
    if (!gp)
        return nullptr;
    // The other factor must be a constant multiple of g': gfac = C·g'.
    auto C_opt = constant_ratio(UExpr(gfac.clone()), std::move(gp), ctx.var);
    if (!C_opt)
        return nullptr; // not a constant ratio
    const NumValue C = *C_opt;
    UExpr F;
    if (is_pow) {
        const NumValue e1 = n + num1();
        if (e1 == num0()) {
            // n = -1 → log(g): the registry's log row supplies the rule.
            const auto* log_ent = fl::lookup("log");
            if (!log_ent || !log_ent->anti_composed)
                return nullptr;
            F = log_ent->anti_composed(*g);
        } else {
            F = Expr::div(Expr::pow(g->clone(), Expr::number(e1)), Expr::number(e1));
        }
    } else {
        F = ent->anti_composed(*g);
    }
    if (!F)
        return nullptr;
    if (C == NumValue{std::int64_t{1}})
        return F;
    return Expr::mul(Expr::number(C), std::move(F));
}

auto u_subst(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    // Search: try each factor as the composite f(g); the other must be C·g'.
    for (int side = 0; side < 2; ++side) {
        const Expr& fnode = side == 0 ? *e.rhs : *e.lhs; // candidate f(g)
        const Expr& gfac = side == 0 ? *e.lhs : *e.rhs;  // must be C·g'
        if (auto r = chain_reversal(fnode, gfac, ctx))
            return r;
    }
    return nullptr;
}

// ── grouped u-substitution: structural groupings via product_pairs ───────────
// The hub's tier-3 fallback behind the direct kernels: when the canonical pair
// (f(g), C·g') is NOT a direct side of the binary Mul — the parser associated
// differently (cos(x²)*2*x parses as (cos(x²)·2)·x, burying cos under a Mul)
// — product_pairs enumerates every grouping the tree suggests and each grouping
// re-runs the SAME direct test. Deliberately after u_subst/u_quotient and before
// by_parts: cheap exact kernels first, enumeration only where they decline; the
// shared budget bounds the whole search and confirmed() still vets the result.
auto u_subst_groups(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    for (const auto& p : product_pairs(e)) {
        // Both orientations: either side may be the composite f(g).
        if (auto r = chain_reversal(*p.g, *p.h, ctx))
            return r;
        if (auto r = chain_reversal(*p.h, *p.g, ctx))
            return r;
    }
    return nullptr;
}

// ── u-substitution over quotients (Phases 1+2: division, products, powers) ───
// integral C·g'(x)/d(g(x)) dx = C·G(g(x)), where d is one of the denominator
// shapes we can antidifferentiate directly:
//
//   g              -> log(g)      (d(u) = u; the whole denominator IS g)
//   A·g            -> log(g)      with num/A playing the role of the numerator
//                                  (e.g. 2x/((x²+1)·log(x²+1)): A = x²+1 and
//                                   2x/(x²+1) is exactly (log(x²+1))')
//   1 + g²         -> atan(g)
//   sqrt(1−g²)     -> asin(g)
//   sqrt(1+g²)     -> asinh(g)
//   g^r  (r≠1)     -> g^(1−r)/(1−r)·C   (power rule on the exponent, e.g.
//                                   8x³/(x⁴+1)^(3/2) → −4/sqrt(x⁴+1))
//
// The effective numerator must be a constant multiple of g' (the same quotient
// test u_subst uses on products); a non-constant ratio is an honest refusal.
auto u_quotient(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& num = *e.lhs;
    const Expr& den = *e.rhs;

    auto is_one = [](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    // A Pow(p, 2) node contributes its base as the inner function g.
    auto square_base = [](const Expr& p) -> const Expr* {
        if (p.op == Expr::Op::Pow && p.lhs && p.rhs && p.rhs->op == Expr::Op::Number
            && p.rhs->num() == NumValue{std::int64_t{2}})
            return p.lhs.get();
        return nullptr;
    };

    // The shape-to-function mapping: which registry row answers each denominator
    // shape. These lookup KEYS are the only function names this module holds —
    // the knowledge of what each function IS lives in funclib.
    auto cand_for = [](std::string_view fn) { return fl::lookup(fn); };

    // One candidate substitution: antiderivative family (ent), inner function g,
    // and — for the product-denominator mode — the OTHER factor A of the
    // denominator (the effective numerator is then num/A). Mode 5 (power) ignores
    // ent and integrates g^r by the power rule instead.
    struct QCand {
        const fl::Entry* ent;
        const Expr* g;
        const Expr* rest; // null unless the denominator is a product A·g
        bool power;       // denominator is g^r; integrate by the power rule
        NumValue r;       // the exponent (power mode only)
    };
    std::vector<QCand> cands;
    cands.push_back({cand_for("log"), &den, nullptr, false, NumValue{}});
    if (den.op == Expr::Op::Add && den.lhs && den.rhs) {
        if (is_one(*den.lhs))
            if (auto b = square_base(*den.rhs))
                if (auto ent = cand_for("atan"))
                    cands.push_back({ent, b, nullptr, false, {}});
        if (is_one(*den.rhs))
            if (auto b = square_base(*den.lhs))
                if (auto ent = cand_for("atan"))
                    cands.push_back({ent, b, nullptr, false, {}});
    }
    if (den.op == Expr::Op::Apply && fl::kind_of(den.name()) == fl::Kind::Sqrt
        && den.args().size() == 1 && den.args()[0]) {
        const Expr& h = *den.args()[0];
        if (h.op == Expr::Op::Sub && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs))
                if (auto ent = cand_for("asin"))
                    cands.push_back({ent, b, nullptr, false, {}}); // sqrt(1−g²)
        if (h.op == Expr::Op::Add && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs))
                if (auto ent = cand_for("asinh"))
                    cands.push_back({ent, b, nullptr, false, {}}); // sqrt(1+g²)
    }
    // Product denominator A·g: try each side as g, the other as A. The effective
    // numerator becomes num/A; if that is C·g', the answer is C·log(g).
    if (auto* log_ent = cand_for("log"); den.op == Expr::Op::Mul && den.lhs && den.rhs) {
        cands.push_back({log_ent, den.rhs.get(), den.lhs.get(), false, {}});
        cands.push_back({log_ent, den.lhs.get(), den.rhs.get(), false, {}});
    }
    // Generic reciprocal root: den = sqrt(g) for ANY g — integral C·g'/√g is
    // 2C·√g (the power rule at r = 1/2). Tried LAST: the structured asin/asinh
    // shapes above are the more specific answers and keep precedence.
    if (den.op == Expr::Op::Apply && fl::kind_of(den.name()) == fl::Kind::Sqrt
        && den.args().size() == 1 && den.args()[0]) {
        cands.push_back(
            {nullptr, den.args()[0].get(), nullptr, true, NumValue{std::int64_t{1}} / num2()});
    }
    // Power denominator g^r: the power rule applies to the exponent.
    if (den.op == Expr::Op::Pow && den.lhs && den.rhs) {
        if (auto r_opt = exponent_num(*den.rhs); r_opt && r_opt->ok()) {
            const NumValue one_minus_r = num1() - *r_opt;
            if (one_minus_r != num0()) // r = 1 declines here; LogWhole handles it
                cands.push_back({nullptr, den.lhs.get(), nullptr, true, *r_opt});
        }
    }

    for (const auto& c : cands) {
        auto gp = derivative(UExpr(c.g->clone()), ctx.var); // g'
        if (!gp)
            continue;
        if (gp->op == Expr::Op::Number && gp->num() == num0())
            continue; // g constant
        // Effective numerator: num itself, or num/A for the product denominator.
        UExpr eff =
            c.rest ? Expr::div(UExpr(num.clone()), UExpr(c.rest->clone())) : UExpr(num.clone());
        // Fold both sides into one fraction BEFORE comparing: the chain rule can
        // emit g' as an unfurled product of fractions (log(x²+1)' prints as
        // 1/(x²+1)·(2x)), which only matches the numerator once normalized —
        // and only `together` collapses nested quotients like (2x/(x²+1))/(…).
        // The effective numerator must be a constant multiple of g'.
        auto C_opt = constant_ratio(std::move(eff), std::move(gp), ctx.var);
        if (!C_opt)
            continue; // not a constant ratio
        const NumValue C = *C_opt;
        UExpr prim;
        if (c.power) {
            const NumValue e1 = num1() - c.r; // ∫ g^-r · g' = g^(1-r)/(1-r)
            if (e1 == num0())
                continue;
            prim = Expr::div(Expr::pow(c.g->clone(), Expr::number(e1)), Expr::number(e1));
        } else {
            if (!c.ent)
                continue; // defensive: family row must exist
            std::vector<UExpr> arg;
            arg.push_back(c.g->clone());
            prim = Expr::apply(c.ent->name, std::move(arg));
        }
        if (C == NumValue{std::int64_t{1}})
            return prim;
        return Expr::mul(Expr::number(C), std::move(prim));
    }
    return nullptr;
}

// ── §2.02 general formulas: exact-differential quotient recognisers ─────────
// Formula #11: ∫ (f'φ − φ'f)/φ² dx = f/φ        — the reversed QUOTIENT rule
// Formula #12: ∫ (f'φ − φ'f)/(fφ) dx = ln(f/φ)  — the reversed LOG-quotient
// Both are recognised by an exact differential condition, searched over the
// expression's own structure; whatever candidate is found still goes through
// confirmed(), so a false positive can never ship a wrong primitive.

// Same-expression probe for CANDIDATE SELECTION — deliberately STRICTER than
// the suite's deriv_ok oracle: only DECISIVE verdicts pass, never bare Unknown.
// Rationale measured on (x·cos x ± sin x)/x²: the equality engine answers
// Unknown on inequalities this plain (it cannot refute them), so "!= NotEqual"
// admits WRONG candidates whose built primitive then rides Unknown past
// confirmed() as well. Missing a genuine match is an honest refusal; shipping
// a fabricated primitive is not. Three decisive gates, cheapest first:
//   1. structural equality;
//   2. algebraic zero difference — simplify(expand(a-b)) folds to the number 0
//      (recovers genuinely-equal conditions needing distribution,
//      e^x·x − e^x ≟ (x−1)·e^x, while the wrong variant stays -2·sin(x));
//   3. the engine's decisive Equal.
auto same_expr(const Expr& a, const Expr& b) -> bool {
    if (structurally_equal(a, b))
        return true;
    auto diff = Expr::sub(UExpr(a.clone()), UExpr(b.clone()));
    auto folded = simplify(expand(std::move(diff)));
    if (folded && folded->op == Expr::Op::Number && folded->num().ok()
        && folded->num() == NumValue{std::int64_t{0}})
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    auto ea = UExpr(a.clone());
    auto eb = UExpr(b.clone());
    return equals(*ea, *eb, opts).status == EqualityStatus::Equal;
}

// Borrowed pointers of every Variable/Apply node under root (capped).
auto collect_f_candidates(const Expr& root, std::vector<const Expr*>& out) -> void {
    std::vector<const Expr*> stack{&root};
    while (!stack.empty()) {
        const Expr* p = stack.back();
        stack.pop_back();
        if ((p->op == Expr::Op::Apply || p->op == Expr::Op::Variable) && out.size() < 64)
            out.push_back(p);
        if (p->lhs)
            stack.push_back(p->lhs.get());
        if (p->rhs)
            stack.push_back(p->rhs.get());
        for (const auto& a : p->args())
            if (a)
                stack.push_back(a.get());
    }
}

// Candidate set = collected nodes plus their negations (the sign flip matters:
// (sin x − x·cos x)/x² has f = −sin(x)). Negations are stored first, then the
// pointer list is assembled, so no .get() ever dangles across a reallocation.
auto f_candidate_set(const Expr& num, std::vector<UExpr>& storage) -> std::vector<const Expr*> {
    std::vector<const Expr*> borrowed;
    collect_f_candidates(num, borrowed);
    storage.reserve(storage.size() + borrowed.size());
    for (const Expr* b : borrowed)
        storage.push_back(Expr::neg(UExpr(b->clone())));
    std::vector<const Expr*> out = borrowed;
    for (const auto& s : storage)
        out.push_back(s.get());
    return out;
}

auto quotient_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    // The denominator must present itself as φ² — φ is read straight off the base.
    if (e.rhs->op != Expr::Op::Pow || !e.rhs->lhs || !e.rhs->rhs)
        return nullptr;
    auto two = exponent_num(*e.rhs->rhs);
    if (!two || *two != num2())
        return nullptr;
    const Expr* phi = e.rhs->lhs.get();
    auto phip = derivative(UExpr(phi->clone()), ctx.var);
    if (!phip)
        return nullptr;

    std::vector<UExpr> storage;
    for (const Expr* fc : f_candidate_set(*e.lhs, storage)) {
        auto fp = derivative(UExpr(fc->clone()), ctx.var);
        if (!fp)
            continue;
        // Exact differential condition: f'·φ − φ'·f ≟ numerator.
        auto t1 = Expr::mul(std::move(fp), UExpr(phi->clone()));
        auto t2 = Expr::mul(UExpr(fc->clone()), UExpr(phip->clone()));
        auto cond = Expr::sub(std::move(t1), std::move(t2));
        if (!same_expr(*cond, *e.lhs))
            continue;
        auto F = Expr::div(UExpr(fc->clone()), UExpr(phi->clone()));
        if (confirmed(F, e, ctx.var))
            return F;
    }
    return nullptr;
}

// ── §2.02 formula #11 by undetermined coefficients ───────────────────────────
// quotient_rule above only tries f taken VERBATIM out of the numerator tree, so
// it sees nothing when the antiderivative is (x²+1)/(x+1): x²+1 appears nowhere
// in (−x² + 2x(x+1) − 1). The condition itself is linear in the unknown f, so
// write f = Σ cᵢxⁱ and solve
//     f'·φ − φ'·f ≟ P          (P = numerator, denominator = φ²)
// as a rational linear system — no candidate guessing, no search. Every solution
// still passes confirmed(), so a mis-fit cannot ship.
namespace {

using CoefficientMap = detail::polynomial::CoefficientMap;
using Monomial = detail::polynomial::Monomial;

auto poly_degree(const CoefficientMap& p, std::string_view var) -> int {
    int best = -1;
    for (const auto& [mon, c] : p) {
        (void)c;
        const auto d = static_cast<int>(detail::polynomial::degree_of_var(mon, var));
        if (d > best)
            best = d;
    }
    return best;
}

// Coefficient of var^r in a univariate map (0 when absent).
auto coeff_at(const CoefficientMap& p, int r, std::string_view var) -> Rational {
    for (const auto& [mon, c] : p) {
        if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == r
            && mon.size() == (r == 0 ? 0u : 1u))
            return c;
    }
    return Rational{0};
}

// The monomial var^e — the CONSTANT is the empty map, never {var:0}: a map keyed
// {x:0} has degree 0 but size 1, so every coefficient lookup keyed on size misses
// it and the column silently comes back all-zero.
auto mono_pow(std::string_view var, std::int64_t e) -> Monomial {
    return (e == 0) ? Monomial{} : Monomial{{std::string(var), e}};
}

// Rank-revealing Gauss-Jordan returning ONE solution of A·x = b (free columns stay
// zero), or nullopt on inconsistency. The #11 condition is singular BY CONSTRUCTION:
// f = c·φ is always in the kernel (f'φ − φ'f = 0 there), because adding c·φ to any
// solution only shifts F = f/φ by a constant — an antiderivative ambiguity, not an
// error. A plain "refuse when singular" solver therefore rejects every true case.
auto solve_particular(std::vector<std::vector<Rational>> A, std::vector<Rational> b)
    -> std::optional<std::vector<Rational>> {
    if (A.empty() || A.size() != b.size())
        return std::nullopt;
    const auto cols = A[0].size();
    if (cols == 0)
        return std::nullopt;
    for (const auto& row : A)
        if (row.size() != cols)
            return std::nullopt;

    std::vector<int> pivot_of(A.size(), -1);
    int pivot_row = 0;
    for (std::size_t col = 0; col < cols && pivot_row < static_cast<int>(A.size()); ++col) {
        int pick = -1;
        for (int r = pivot_row; r < static_cast<int>(A.size()); ++r)
            if (A[static_cast<std::size_t>(r)][col] != Rational{0}) {
                pick = r;
                break;
            }
        if (pick < 0)
            continue;                                   // this column is free
        std::swap(A[static_cast<std::size_t>(pick)], A[static_cast<std::size_t>(pivot_row)]);
        std::swap(b[static_cast<std::size_t>(pick)], b[static_cast<std::size_t>(pivot_row)]);
        auto& pr = A[static_cast<std::size_t>(pivot_row)];
        const auto inv = Rational{1} / pr[col];
        for (std::size_t j = col; j < cols; ++j)
            pr[j] = pr[j] * inv;
        b[static_cast<std::size_t>(pivot_row)] = b[static_cast<std::size_t>(pivot_row)] * inv;
        for (std::size_t r = 0; r < A.size(); ++r) {
            if (static_cast<int>(r) == pivot_row)
                continue;
            const auto factor = A[r][col];
            if (factor == Rational{0})
                continue;
            for (std::size_t j = col; j < cols; ++j)
                A[r][j] = A[r][j] - factor * pr[j];
            b[r] = b[r] - factor * b[static_cast<std::size_t>(pivot_row)];
        }
        pivot_of[static_cast<std::size_t>(pivot_row)] = static_cast<int>(col);
        ++pivot_row;
    }
    // Every eliminated-away row must read 0 = 0; anything else is inconsistent.
    for (int r = pivot_row; r < static_cast<int>(A.size()); ++r)
        if (b[static_cast<std::size_t>(r)] != Rational{0})
            return std::nullopt;
    std::vector<Rational> x(cols, Rational{0});
    for (int r = 0; r < pivot_row; ++r)
        x[static_cast<std::size_t>(pivot_of[static_cast<std::size_t>(r)])]
            = b[static_cast<std::size_t>(r)];
    // Residual check: elimination can only be trusted if the chosen particular
    // solution actually satisfies A·x = b. Free columns were set to zero by fiat,
    // so this is what turns "some solution" into "THE equation holds".
    for (std::size_t r = 0; r < A.size(); ++r) {
        Rational acc{0};
        for (std::size_t c = 0; c < cols; ++c)
            acc = acc + A[r][c] * x[c];
        if (acc != b[r])
            return std::nullopt;
    }
    return x;
}

} // namespace

// Formula #17's helper, declared here so the square-root detector below can use
// it (same anonymous namespace, defined further down).
auto exact_rational_sqrt(Rational r) -> std::optional<Rational>;

// Exact polynomial square root: φ with φ² = Q, or nullopt when Q is not a perfect
// square over ℚ (odd degree, non-square leading coefficient, or a non-exact step).
// Written out because the recognisers need φ itself, not just its existence.
auto poly_square_root(const CoefficientMap& q, std::string_view var) -> std::optional<CoefficientMap> {
    const int deg = poly_degree(q, var);
    if (deg < 0 || (deg % 2) != 0)
        return std::nullopt;
    const int half = deg / 2;
    // Leading coefficient of φ: an exact rational square root of q's leading one.
    Rational lead{0};
    for (const auto& [mon, c] : q) {
        if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == deg)
            lead = c;
    }
    const auto sl = exact_rational_sqrt(lead);
    if (!sl || *sl == Rational{0})
        return std::nullopt;

    CoefficientMap phi;
    if (!detail::polynomial::add_term(phi, mono_pow(var, half), *sl))
        return std::nullopt;
    // Match coefficients from the top down: q_{half+k} = 2·φ_half·φ_k + (known terms).
    for (int k = half - 1; k >= 0; --k) {
        Rational target{0};
        for (const auto& [mon, c] : q) {
            if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == half + k)
                target = c;
        }
        Rational acc{0};
        for (int i = k + 1; i < half; ++i) {
            Rational ci{0}, cj{0};
            for (const auto& [mon, c] : phi)
                if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == i)
                    ci = c;
            for (const auto& [mon, c] : phi)
                if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == half + k - i)
                    cj = c;
            acc = acc + ci * cj;
        }
        const auto ck = (target - acc) / (Rational{2} * (*sl));
        if (!detail::polynomial::add_term(phi, mono_pow(var, k), ck))
            return std::nullopt;
    }
    // Verify by multiplication: a wrong φ must never reach confirmed().
    auto sq = detail::polynomial::mul_map(phi, phi);
    if (!sq || *sq != q)
        return std::nullopt;
    return phi;
}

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
        auto rt = poly_square_root(Q, ctx.var);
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

    const int deg_p = poly_degree(P, ctx.var);
    if (deg_p < 0)
        return nullptr;
    // deg(f'φ − φ'f) ≤ deg f + deg φ − 1 must cover deg P, and anything past this
    // bound is search, not algebra (§12 keeps the size fixed, not open-ended).
    const int k_max = std::min(deg_p, 24);
    // The system must be the polynomial IDENTITY f'φ − φ'f = P, so every degree the
    // left side can reach has to be an equation: stopping at deg P silently drops
    // the top constraints and lets a spurious solution through (observed on
    // (77x⁴+…)/(49x⁴+…), where a 5th-degree residual went unchecked).
    const int deg_phi = poly_degree(Q, ctx.var);
    const int rows = std::max(deg_p, (k_max < 0 ? 0 : k_max) + std::max(deg_phi, 0) - 1) + 1;
    if (rows > 64)
        return nullptr;                     // keep the linear algebra bounded (§12)
    std::vector<std::vector<Rational>> A(static_cast<std::size_t>(rows),
                                         std::vector<Rational>(static_cast<std::size_t>(k_max + 1),
                                                              Rational{0}));
    for (int i = 0; i <= k_max; ++i) {
        CoefficientMap x_i;
        if (!detail::polynomial::add_term(x_i, mono_pow(ctx.var, i), Rational{1}))
            return nullptr;
        CoefficientMap dx_i;
        if (i > 0 && !detail::polynomial::add_term(dx_i, mono_pow(ctx.var, i - 1), Rational{i}))
            return nullptr;
        auto t1 = detail::polynomial::mul_map(dx_i, Q);
        auto t2 = detail::polynomial::mul_map(Qp, x_i);
        if (!t1 || !t2)
            return nullptr;
        for (int r = 0; r < rows; ++r)
            A[static_cast<std::size_t>(r)][static_cast<std::size_t>(i)]
                = coeff_at(*t1, r, ctx.var) - coeff_at(*t2, r, ctx.var);
    }
    std::vector<Rational> b(static_cast<std::size_t>(rows), Rational{0});
    for (const auto& [mon, c] : P) {
        const auto r = static_cast<int>(detail::polynomial::degree_of_var(mon, ctx.var));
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
                f, mono_pow(ctx.var, static_cast<std::int64_t>(i)), (*sol)[i]))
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

auto log_quotient_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    // Every structural pair (A,B) of the denominator is a candidate factorisation
    // f·φ; both orientations feed the condition A'B − A'B ... see formula #12:
    // d/dx ln(A/B) = (A'B − AB')/(AB), so the numerator must BE that difference.
    for (const auto& p : product_pairs(*e.rhs)) {
        for (int flip = 0; flip < 2; ++flip) {
            const Expr* A = flip ? p.h.get() : p.g.get();
            const Expr* B = flip ? p.g.get() : p.h.get();
            auto Ap = derivative(UExpr(A->clone()), ctx.var);
            auto Bp = derivative(UExpr(B->clone()), ctx.var);
            if (!Ap || !Bp)
                continue;
            auto t1 = Expr::mul(std::move(Ap), UExpr(B->clone()));
            auto t2 = Expr::mul(UExpr(A->clone()), std::move(Bp));
            auto cond = Expr::sub(std::move(t1), std::move(t2));
            if (!same_expr(*cond, *e.lhs))
                continue;
            std::vector<UExpr> arg;
            arg.push_back(Expr::div(UExpr(A->clone()), UExpr(B->clone())));
            auto F = Expr::apply("log", std::move(arg));
            if (confirmed(F, e, ctx.var))
                return F;
        }
    }
    return nullptr;
}

// ── §2.02 formula #17, general coefficients ────────────────────────────────
// ∫ f'/(p² + q²f²) dx = (1/pq)·arctan(qf/p).  The unit case (1/(1+x²)) already
// lives in atan_rule; this generalises to exact rational p, q with integrand
// C·f': den = p² + k·f², num = C·f'. p and q are demanded EXACT (perfect-square
// rationals up to 10¹²); an irrational scale declines honestly rather than
// smuggling a Real coefficient into an exact pipeline.

// Exact rational square root, bounded trial search; nullopt when not a perfect
// square within the bound or when negative.
auto exact_rational_sqrt(Rational r) -> std::optional<Rational> {
    auto n = r.numerator();
    auto d = r.denominator();
    if (n < 0 || d <= 0)
        return std::nullopt;
    auto isqrt_bounded = [](std::int64_t v, std::optional<std::int64_t>& out) -> bool {
        if (v > 1'000'000'000'000LL)
            return false; // beyond the search bound: honest refusal
        std::int64_t a = static_cast<std::int64_t>(std::sqrt(static_cast<double>(v)));
        while (a > 0 && a * a > v)
            --a;
        while ((a + 1) * (a + 1) <= v && (a + 1) <= 1'000'000)
            ++a;
        if (a * a == v) {
            out = a;
            return true;
        }
        return false;
    };
    std::optional<std::int64_t> sn, sd;
    if (!isqrt_bounded(n, sn) || !isqrt_bounded(d, sd))
        return std::nullopt;
    return Rational{*sn, *sd};
}

auto atan_general_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& den = *e.rhs;
    if (den.op != Expr::Op::Add || !den.lhs || !den.rhs)
        return nullptr;
    // den = p² + k·f² — one side constant, the other a scaled square (either order).
    const Expr* konst = nullptr;
    const Expr* sq = nullptr;
    if (den.lhs->op == Expr::Op::Number) {
        konst = den.lhs.get();
        sq = den.rhs.get();
    } else if (den.rhs->op == Expr::Op::Number) {
        konst = den.rhs.get();
        sq = den.lhs.get();
    } else {
        return nullptr;
    }
    NumValue k{std::int64_t{1}};
    const Expr* fnode = sq;
    if (sq->op == Expr::Op::Mul && sq->lhs && sq->rhs && sq->lhs->op == Expr::Op::Number
        && sq->lhs->num().ok()) {
        k = sq->lhs->num();
        fnode = sq->rhs.get();
    } else if (sq->op == Expr::Op::Mul && sq->lhs && sq->rhs && sq->rhs->op == Expr::Op::Number
               && sq->rhs->num().ok()) {
        k = sq->rhs->num();
        fnode = sq->lhs.get();
    }
    if (fnode->op != Expr::Op::Pow || !fnode->lhs || !fnode->rhs)
        return nullptr;
    if (!(fnode->rhs->op == Expr::Op::Number && fnode->rhs->num() == num2()))
        return nullptr;
    if (!konst->num().ok() || !konst->num().is_exact())
        return nullptr;
    const Expr& f = *fnode->lhs;
    auto fp = derivative(UExpr(f.clone()), ctx.var);
    if (!fp)
        return nullptr;
    auto r_opt = constant_ratio(UExpr(e.lhs->clone()), std::move(fp), ctx.var);
    if (!r_opt)
        return nullptr;
    auto p = exact_rational_sqrt(konst->num().to_rational());
    auto q = exact_rational_sqrt(k.to_rational());
    if (!p || !q)
        return nullptr; // irrational p or q: decline honestly
    // F = r/(p·q) · atan((q/p)·f)
    const NumValue pq{static_cast<Rational>(*p * *q)};
    const NumValue qp{static_cast<Rational>(*q / *p)};
    auto arg = Expr::mul(Expr::number(qp), UExpr(f.clone()));
    std::vector<UExpr> a;
    a.push_back(std::move(arg));
    return Expr::mul(Expr::number(*r_opt / pq), Expr::apply("atan", std::move(a)));
}

// ── §2.02 formula #15 (and the #13 splitting family): the partial-fraction bridge ──
// ∫ f/((f+a)(f+b)) reduces through apart(): the library already decomposes a
// univariate rational function into simple terms; integrating each term is then
// linearity + the reciprocal/log rows this hub already holds. This rule ONLY
// bridges — it fires when apart changes the shape into a Sum, and recursion on
// each simple term declines immediately (apart leaves those unchanged), so the
// round trip terminates; the budget bounds anything unforeseen.
auto rational_split_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    auto ap = apart(UExpr(e.clone()));
    if (!ap || ap->op != Expr::Op::Add)
        return nullptr; // nothing split: single fraction stays
    if (structurally_equal(*ap, e))
        return nullptr;     // apart refused: unchanged
    return solve(*ap, ctx); // linearity closes each simple term
}

// ── tier 10: identity retry — recognise AFTER the relation folds ────────────
// Some integrands are integrable only once a relation fires: cosh²(u)−sinh²(u)
// IS the constant 1, but no rule reads the unfolded difference. This last-resort
// tactic re-enters the hub on simplify(e) — and ONLY when that changes the tree,
// so an unchanged shape cannot loop (the budget bounds anything unforeseen).
// It sits at the END of the hub: every specialised technique keeps its turn
// first; this one merely gives the relations a second audience.
auto simplified_retry(const Expr& e, Context& ctx) -> UExpr {
    auto s = simplify(UExpr(e.clone()));
    if (!s || structurally_equal(*s, e))
        return nullptr;
    return solve(*s, ctx);
}

// ── §2.02 extra kernels: affine log, poly×exp chain, constant-scaled chain ─────
// Three families the hub declined although the formula table covers them. Each
// builds its candidate and hands it to confirmed(), so none of them can ship a
// primitive that does not differentiate back.

// ∫ log(a·x + b) dx = ((a·x + b)/a)·log(a·x + b) − x        (§2.02 #5 by parts)
auto log_affine_rule(const Expr& e, Context& ctx) -> UExpr {
    if (fl::kind_of(e.name()) != fl::Kind::Log)
        return nullptr;
    const auto& args = e.args();
    if (args.size() != 1 || !args[0])
        return nullptr;
    const auto a = affine_slope(*args[0], ctx.var);
    if (!a || *a == num0())
        return nullptr;
    auto inner = div_slope(UExpr(args[0]->clone()), *a);      // (a·x+b)/a
    auto term = Expr::mul(std::move(inner), app1("log", *args[0]));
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
        if (!exp_node && fl::kind_of(f->name()) == fl::Kind::Exp && f->args().size() == 1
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
    const int deg_p = poly_degree(P, ctx.var);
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
        const auto r = static_cast<int>(detail::polynomial::degree_of_var(mon, ctx.var));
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
        if (!detail::polynomial::add_term(q, mono_pow(ctx.var, static_cast<std::int64_t>(i)),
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

// ∫ c·u'·g(u) dx = c·G(u): the chain reversal whose derivative factor arrives only
// up to a CONSTANT multiple, and expanded — the matrix rows hand over
// (121x/5 + 11)·cos(11x²+10x+6), where u' = 22x+10 is nowhere visible.
auto scaled_chain_rule(const Expr& e, Context& ctx) -> UExpr {
    UExpr scratch;                      // keeps a merged exponential alive
    std::vector<const Expr*> factors;
    flatten_mul(e, factors);
    // Extra exponentials fold into ONE exponential first: exp(a)*exp(b) = exp(a+b),
    // and the chain reversal needs to see exactly one outer function.
    if (auto merged = merge_exp_argument(factors)) {
        std::vector<const Expr*> kept;
        for (const Expr* f : factors) {
            const bool is_exp = fl::kind_of(f->name()) == fl::Kind::Exp && f->args().size() == 1
                                && f->args()[0];
            if (!is_exp)
                kept.push_back(f);
        }
        kept.push_back(merged->get());   // owned by `merged`, alive for this scope
        factors = std::move(kept);
        scratch = std::move(*merged);
    }
    const Expr* gnode = nullptr;
    std::vector<const Expr*> rest;
    for (const Expr* f : factors) {
        if (!gnode && f->op == Expr::Op::Apply && f->args().size() == 1 && f->args()[0]
            && fl::lookup(f->name())) {
            gnode = f;
            continue;
        }
        rest.push_back(f);
    }
    if (!gnode)
        return nullptr;
    const auto* ent = fl::lookup(gnode->name());
    if (!ent || !ent->anti_composed)
        return nullptr;
    auto up = derivative(UExpr(gnode->args()[0]->clone()), ctx.var);
    if (!up)
        return nullptr;
    auto eff = fold_factors(std::move(rest));
    if (!eff)
        return nullptr;
    const auto c = constant_ratio(UExpr(eff->clone()), UExpr(up->clone()), ctx.var);
    if (!c || *c == num0())
        return nullptr;
    auto F = Expr::mul(Expr::number(*c), ent->anti_composed(*gnode->args()[0]));
    if (confirmed(F, e, ctx.var))
        return F;
    return nullptr;
}

// ── the first_of combinator: a fold over the callback table ──────────────────
// THE TECHNIQUE HUB — ordered simplest → most complex (hub discipline):
// every tier may decline, and each recursive call re-enters this SAME hub, so
// no deeper technique can outrank a shallower one inside sub-integrals either.
//   Tier 1  identities & linearity — algebraic, zero search
//   Tier 2  direct chain-reversal kernels — O(tree), registry-backed, exact
//   Tier 3  grouped u-sub + exact-differential quotients — enumeration fallback
//            (product_pairs) and reversed quotient rules (§2.02 #11/#12)
//   Tier 4  by-parts — LIATE-guided recursion (the only polynomial×transcendental rule)
//   Tier 5  shape rules — powers, reciprocals, affine composites
//   Tier 6  registry direct rows — per-function primitives
//   Tier 7  reduction formulas — families reducing to themselves at n−1
//   Tier 8  trigonometric machinery — identities, squares, power reductions
//   Tier 9  rational decomposition bridge — apart() feeding linearity (§2.02 #15)
//   Tier 10 identity retry — re-enter the hub on simplify(e), for integrands
//            whose shape only exists after a relation folds (cosh²−sinh²)
// The shared budget bounds every tier (including all nested recursion); an
// exhausted budget is ResourceLimit, never a non-elementary claim (§12).
auto solve(const Expr& e, Context& ctx) -> UExpr {
    static const Strategy table[] = {
        // Tier 1 — identities & linearity.
        &const_rule,
        &neg_rule,
        &linearity_sum,
        &linearity_scale,
        &scale_div,
        // Tier 2 — direct chain reversal. u_subst before by_parts: a product
        // that is exactly g'(x)·f(g(x)) is handled here; by_parts would only
        // fail on it (the transcendental factor alone is not integrable) and
        // waste firings.
        &u_subst,
        &u_quotient,
        // Tier 3 — grouped u-sub: the same direct test over EVERY structural
        // grouping (cos(x²)*2*x parses as (cos·2)·x, whose canonical pair is
        // no direct side). After the kernels, before by_parts: enumeration is
        // more expensive than any kernel but cheaper than by-parts recursion.
        &u_subst_groups,
        // Tier 3b — reversed quotient recognisers (§2.02 formulas #11/#12):
        // exact-differential conditions over structural candidates, gated by
        // confirmed() so no false positive can ship.
        &quotient_rule,
        &quotient_coeff_rule,
        &log_quotient_rule,
        // §2.02 #6 kernel: ∫P(x)e^(ax+b) by undetermined coefficients. Ahead of
        // by_parts on purpose — the recursive tabular route spends the entire
        // firing budget on these and never returns, so the cheap triangular
        // system has to be offered first.
        &poly_exp_rule,
        // Tier 4 — by_parts sits right after the u-sub family: putting it early
        // keeps the recursive by-parts firing count low instead of paying the
        // whole table per level.
        &by_parts,
        // Tier 5 — shape rules.
        &power_rule,
        // Tier 6 — registry-driven direct rules (one callback per known function
        // with a direct-antiderivative row; replaces the old exp/hyperbolic/
        // log/inverse-trig/tan/cot strategies).
        &self_rule,
        &inv_affine,
        &reciprocal_power,
        &affine_exp,
        &affine_trig,
        &affine_pow,
        &atan_rule,
        &asin_rule,
        // §2.02 #17 with general exact-rational coefficients (unit case above).
        &atan_general_rule,
        // §2.02 extra kernels: affine log and constant-scaled chain reversal
        // (both gated by confirmed()).
        &log_affine_rule,
        &scaled_chain_rule,
        // Tier 7 — reduction formulas (§10): families reducing to themselves.
        &recip_sq_reduction,
        // Tier 8 — trigonometric machinery (§2.3).
        &trig_sq,
        &trig_prod,
        &trig_pow_reduce,
        &trig_half_angle,
        &trig_sin_cos,
        // Tier 9 — partial-fraction bridge: last, because it hands work back to
        // the shallow tiers (linearity + reciprocal rows) rather than solving it.
        &rational_split_rule,
        // Tier 10 — identity retry: recognising integrands that only become
        // visible after the relation folds (cosh²−sinh² → const).
        &simplified_retry,
    };
    for (Strategy s : table) {
        if (ctx.budget <= 0) {
            ctx.ran_out = true;
            return nullptr;
        }
        --ctx.budget;
        if (auto r = s(e, ctx))
            return r; // callback
    }
    return nullptr;
}

// ── verification (§14): the project's derivative oracle ───────────────────────
// Differentiate the candidate, simplify both sides, and compare. Equal is a
// proof; Unknown (the equality engine could not decide) is accepted — the same
// criterion the integration test-suite uses (deriv_matches) — and only NotEqual
// (a proven mismatch) fails. A failed check leaves verified=false; it never
// fabricates a confirmation.
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool {
    auto df = derivative(UExpr(F->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (!sd || !si)
        return false;
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

} // namespace

auto integrate(const Expr& integrand, std::string_view variable, int budget) -> Result {
    Result res;
    Context ctx{variable, budget, false};
    auto F = solve(integrand, ctx);
    res.firings = budget - ctx.budget;
    if (!F) {
        res.status = ctx.ran_out ? Status::ResourceLimit : Status::Unevaluated;
        return res;
    }
    res.status = Status::Success;
    res.verified = confirmed(F, integrand, variable);
    res.antiderivative = std::move(F);
    return res;
}

} // namespace algebra::engine