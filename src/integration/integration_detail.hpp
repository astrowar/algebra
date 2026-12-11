#pragma once
// ── OBSOLETE: legacy symbolic integration (superseded by Integration Engine v2) ─
// Use <algebra/integration_engine/engine.hpp>; see the note in integration.hpp.
#if !defined(ALGEBRA_ACCEPT_OBSOLETE_INTEGRATION)
#error "algebra/integration/* is obsolete: use <algebra/integration_engine/engine.hpp> (algebra::engine::integrate)."
#endif
// ── Symbolic integration: internal detail (split TU declarations) ─────────────
// The public API is in <algebra/integration/integration.hpp>. This header
// declares the internal helpers shared across the integration_*.cpp split.
// Functions live in algebra::detail::integration; no external code should
// include this header.
#include <algebra/integration/integration_types.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

// ── TermOutcome ─────────────────────────────────────────────────────────────
struct TermOutcome {
    UExpr                       primitive;
    IntegrationCompletion        completion = IntegrationCompletion::Unevaluated;
    IntegrationStopReason        stop_reason = IntegrationStopReason::Finished;
    IntegrationCoverage         coverage    = IntegrationCoverage::Unresolved;
    std::vector<std::string>    conditions;
    std::string                 diagnostic;
    bool                        fired       = false;
};

// ── Tree / number helpers ────────────────────────────────────────────────────
auto tree_size(const Expr& e) -> long long;
auto tree_depth(const Expr& e) -> int;
auto has_real_leaf(const Expr& e) -> bool;
auto has_free_var(const Expr& e, std::string_view var) -> bool;
auto is_int_number(const Expr& e) -> std::optional<std::int64_t>;
auto is_rational_number(const Expr& e) -> std::optional<Rational>;
// True if the tree is a (flattened) product with a literal-0 factor; such a
// term is identically zero and integrates to 0 without any rule.
auto mul_has_zero_factor(const Expr& e) -> bool;

auto number_zero() -> UExpr;
auto number_int(std::int64_t v) -> UExpr;
auto number_rat(const Rational& r) -> UExpr;
auto var_node(std::string_view v) -> UExpr;
auto add2(UExpr l, UExpr r) -> UExpr;
auto sub2(UExpr l, UExpr r) -> UExpr;
auto mul2(UExpr l, UExpr r) -> UExpr;
auto div2(UExpr l, UExpr r) -> UExpr;
auto pow2(UExpr b, UExpr e) -> UExpr;
auto apply1(std::string_view name, UExpr a) -> UExpr;

auto as_affine(const Expr& e, std::string_view var,
               Rational& a, Rational& b) -> bool;
// AC-canonical structural key for an opaque subexpression (shared by the
// proportionality core and the substitution candidate deduplication).
auto opaque_key(const Expr& e) -> std::string;
auto constant_ratio(const Expr& A, const Expr& B)
    -> std::optional<Rational>;

// Is A an exact rational multiple c*B (c independent of every variable)?
// Atomizes the shared functional subexpressions and tests, in the polynomial
// layer, that the ratio A/B is a rational constant. Strictly stronger than a
// simplify(A/B) numeric test; the substitution path's proportionality core.
auto exact_proportional(const Expr& A, const Expr& B,
                        PolyLimits lim)
    -> std::optional<Rational>;

// ── Substitution ─────────────────────────────────────────────────────────────
auto try_half_power(const Expr& pw) -> std::optional<UExpr>;
auto collect_inner_candidates(const Expr& e, std::string_view var,
                              std::vector<const Expr*>& out) -> void;
auto try_quotient_sub(const Expr& e, std::string_view var) -> TermOutcome;
auto try_product_sub(const Expr& e, std::string_view var) -> TermOutcome;
// Generalized derivative substitution: f ?= c * g' * K(g) for a kernel K.
auto try_generalized_sub(const Expr& e, std::string_view var) -> TermOutcome;
// Rational functions over Q(x) (Gate 3)
auto integrate_rational(const Expr& e, std::string_view var) -> TermOutcome;

// Finite parts families (Gate 4): poly * exp/sin/cos, poly * log/atan, powers of log, cyclic exp * trig.
auto try_parts(const Expr& e, std::string_view var) -> TermOutcome;

// Transcendental × algebraic parts: ∫T·A = T·V − ∫V·T′ with T an inverse-trig
// factor (asin/acos/atan) and V = ∫A by validated recursion. Declines unless
// both the cofactor and the residual integrate (never fabricates).
auto try_trans_parts(const Expr& e, std::string_view var) -> TermOutcome;

// Real radical kernels (Gate 5)
auto try_radical(const Expr& e, std::string_view var) -> TermOutcome;
auto sqrt_arg(const Expr& e) -> std::optional<UExpr>;
auto try_sqrt_sub(const Expr& e, std::string_view var) -> TermOutcome;
// Euler-style rationalizing substitution (stage 9): integrands rational in
// x and sqrt(x) become rational in u via x = u^2, sqrt(x) = u, dx = 2u du;
// integrate_rational finishes them and u = sqrt(x) goes back (IN-49).
auto try_euler_sub(const Expr& e, std::string_view var) -> TermOutcome;
auto try_radical_affine(const Expr& e, std::string_view var) -> TermOutcome;
auto try_radical_quad(const Expr& e, std::string_view var) -> TermOutcome;
auto try_radical_special(const Expr& e, std::string_view var) -> TermOutcome;
// Parameterized affine & quad families (Gate 6)
auto try_param_affine(const Expr& e, std::string_view var) -> TermOutcome;
auto try_param_quad(const Expr& e, std::string_view var) -> TermOutcome;
// Domain-preserving reductions (Gate 7)
auto try_domain(const Expr& e, std::string_view var) -> TermOutcome;

// ── Trig ────────────────────────────────────────────────────────────────────
auto try_trig(const Expr& e, std::string_view var) -> TermOutcome;

// ── Hyperbolic ──────────────────────────────────────────────────────────────
auto try_hyperbolic(const Expr& e, std::string_view var) -> TermOutcome;

// ── Log Quadratic / Polynomial by parts ─────────────────────────────────────
auto try_poly_log(const Expr& f, std::string_view var) -> TermOutcome;

// ── Classical Reduction & Extended Products ────────────────────────────────
auto try_reduction(const Expr& e, std::string_view var) -> TermOutcome;
auto try_trig_product(const Expr& e, std::string_view var) -> TermOutcome;
auto try_poly_exp_trig(const Expr& e, std::string_view var) -> TermOutcome;

// ── Shared outcome and pattern matching helpers ────────────────────────────
inline auto make_outcome(UExpr prim,
                         IntegrationCoverage cov = IntegrationCoverage::OriginalDomainCovered,
                         std::vector<std::string> conds = {}) -> TermOutcome {
    TermOutcome r;
    r.primitive = std::move(prim);
    r.completion = IntegrationCompletion::Complete;
    r.fired = true;
    r.coverage = cov;
    r.conditions = std::move(conds);
    return r;
}

inline auto match_scaled_fn(const Expr& t, std::string_view fn,
                            std::string_view var, int& k) -> bool {
    if (t.op != Expr::Op::Apply || !name_eq(t.name(), fn) || t.args().size() != 1) return false;
    const auto& a = *t.args()[0];
    if (a.is_var(var)) { k = 1; return true; }
    if (a.op == Expr::Op::Mul && a.lhs && a.rhs) {
        if (a.rhs->is_var(var) && a.lhs->op == Expr::Op::Number) {
            if (auto kn = a.lhs->num().as_int()) { k = static_cast<int>(*kn); return k > 0; }
        }
        if (a.lhs->is_var(var) && a.rhs->op == Expr::Op::Number) {
            if (auto kn = a.rhs->num().as_int()) { k = static_cast<int>(*kn); return k > 0; }
        }
    }
    return false;
}

// ── Driver helpers (inline: small, single-use) ─────────────────────────────
inline auto as_cvar_pow(const Expr& e, std::string_view var,
                         Rational& c, std::int64_t& n) -> bool {
    auto read_exp = [](const Expr& rhs) -> std::optional<std::int64_t> {
        if (rhs.op == Expr::Op::Number)
            return rhs.num().as_int();
        if (rhs.op == Expr::Op::Neg && rhs.lhs
            && rhs.lhs->op == Expr::Op::Number) {
            if (auto k = rhs.lhs->num().as_int())
                return -(*k);
        }
        return std::nullopt;
    };
    if (e.op == Expr::Op::Pow && e.lhs && e.rhs
        && e.lhs->is_var(var)) {
        if (auto k = read_exp(*e.rhs))
            { c = 1; n = *k; return true; }
        return false;
    }
    if (e.op == Expr::Op::Mul && e.lhs && e.rhs) {
        auto one_side = [&](const Expr& num, const Expr& pw) -> bool {
            if (num.op != Expr::Op::Number) return false;
            if (pw.op != Expr::Op::Pow || !pw.lhs || !pw.rhs)
                return false;
            if (!pw.lhs->is_var(var)) return false;
            auto k = read_exp(*pw.rhs);
            if (!k) return false;
            c = num.num().to_rational(); n = *k; return true;
        };
        if (one_side(*e.lhs, *e.rhs)) return true;
        if (one_side(*e.rhs, *e.lhs)) return true;
    }
    return false;
}

inline auto is_one_plus_var_sq(const Expr& e, std::string_view var) -> bool {
    if (e.op != Expr::Op::Add || !e.lhs || !e.rhs) return false;
    auto is_one  = [](const Expr& s) {
        return s.op == Expr::Op::Number && s.num().as_int() == 1;
    };
    auto is_vsq  = [&](const Expr& s) {
        return s.op == Expr::Op::Pow && s.lhs && s.rhs
            && s.lhs->is_var(var)
            && s.rhs->num().as_int() == 2;
    };
    return (is_one(*e.lhs) && is_vsq(*e.rhs))
        || (is_vsq(*e.lhs) && is_one(*e.rhs));
}

// ── Driver ──────────────────────────────────────────────────────────────────
auto integrate_term(const Expr& e, std::string_view var) -> TermOutcome;
auto integrate_term_ext(const Expr& e, std::string_view var) -> TermOutcome;
auto validate(const Expr& primitive, const Expr& integrand,
              std::string_view var, IntegrationValidation start)
    -> IntegrationValidation;

} // namespace integration
} // namespace detail
} // namespace algebra
