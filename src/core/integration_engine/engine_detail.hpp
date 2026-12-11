#pragma once
// ── Integration Engine v2 — internal split-TU declarations ─────────────────────
// INTERNAL header (house precedent: equality/equality_detail.hpp): declares the
// helpers and strategy callbacks shared across the engine translation units.
// Not public API — never include it from outside this module. Public surface is
// <algebra/integration_engine/engine.hpp>.
#include <algebra/integration_engine/engine.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
namespace algebra::engine::detail {
namespace fl = ::algebra::funclib;
namespace polynomial = ::algebra::detail::polynomial;
using CoefficientMap = ::algebra::detail::polynomial::CoefficientMap;
using Monomial = ::algebra::detail::polynomial::Monomial;

auto num0() -> NumValue;
auto num1() -> NumValue;
auto num2() -> NumValue;
auto num3() -> NumValue;
auto affine_slope(const Expr& g, std::string_view var) -> std::optional<NumValue>;
auto div_slope(UExpr r, const NumValue& a) -> UExpr;
auto app1(std::string_view fn, const Expr& arg) -> UExpr;
auto app_var(std::string_view fn, std::string_view var) -> UExpr;
auto exponent_num(const Expr& e) -> std::optional<NumValue>;
auto is_app_kind(const Expr& e, fl::Kind k, std::string_view var) -> bool;
auto is_var_square(const Expr& e, std::string_view var) -> bool;
auto is_polynomial(const Expr& e, std::string_view var) -> bool;
auto flatten_mul(const Expr& e, std::vector<const Expr*>& out) -> void;
auto fold_factors(std::vector<const Expr*> factors) -> UExpr;
auto same_up_to_factors(const Expr& a, const Expr& b) -> bool;
auto scale_match(const Expr& a, const Expr& b) -> std::optional<NumValue>;
auto constant_ratio(UExpr eff, UExpr gp, std::string_view var) -> std::optional<NumValue>;
auto merge_exp_argument(const std::vector<const Expr*>& factors) -> std::optional<UExpr>;
auto same_expr(const Expr& a, const Expr& b) -> bool;
auto collect_f_candidates(const Expr& root, std::vector<const Expr*>& out) -> void;
auto f_candidate_set(const Expr& num, std::vector<UExpr>& storage) -> std::vector<const Expr*>;
auto poly_degree(const CoefficientMap& p, std::string_view var) -> int;
auto coeff_at(const CoefficientMap& p, int r, std::string_view var) -> Rational;
auto mono_pow(std::string_view var, std::int64_t e) -> Monomial;
auto solve_particular(std::vector<std::vector<Rational>> A, std::vector<Rational> b)
    -> std::optional<std::vector<Rational>>;
auto exact_rational_sqrt(Rational r) -> std::optional<Rational>;

// Exact polynomial square root: φ with φ² = Q, or nullopt when Q is not a perfect
// square over ℚ (odd degree, non-square leading coefficient, or a non-exact step).
// Written out because the recognisers need φ itself, not just its existence.
auto poly_square_root(const CoefficientMap& q, std::string_view var) -> std::optional<CoefficientMap>;
auto poly_square_root(const CoefficientMap& q, std::string_view var) -> std::optional<CoefficientMap>;
auto solve(const Expr& e, Context& ctx) -> UExpr;
// Forward declaration: recognisers gate their candidates through it (defined
// below with the public entry point).
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool;

// ── small helpers ─────────────────────────────────────────────────────────────

auto num1() -> NumValue;
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool;

// ── small helpers ─────────────────────────────────────────────────────────────

auto num1() -> NumValue;
auto const_rule(const Expr& e, Context& ctx) -> UExpr;
auto power_rule(const Expr& e, Context& ctx) -> UExpr;
auto reciprocal_power(const Expr& e, Context& ctx) -> UExpr;
auto self_rule(const Expr& e, Context& ctx) -> UExpr;
auto neg_rule(const Expr& e, Context& ctx) -> UExpr;
auto linearity_sum(const Expr& e, Context& ctx) -> UExpr;
auto linearity_scale(const Expr& e, Context& ctx) -> UExpr;
auto scale_div(const Expr& e, Context& ctx) -> UExpr;
auto inv_affine(const Expr& e, Context& ctx) -> UExpr;
auto affine_exp(const Expr& e, Context& ctx) -> UExpr;
auto affine_trig(const Expr& e, Context& ctx) -> UExpr;
auto affine_pow(const Expr& e, Context& ctx) -> UExpr;
auto atan_rule(const Expr& e, Context& ctx) -> UExpr;
auto asin_rule(const Expr& e, Context& ctx) -> UExpr;
auto trig_sq(const Expr& e, Context& ctx) -> UExpr;
auto trig_prod(const Expr& e, Context& ctx) -> UExpr;
auto trig_half_angle(const Expr& e, Context& ctx) -> UExpr;
auto trig_sin_cos(const Expr& e, Context& ctx) -> UExpr;
auto recip_sq_reduction(const Expr& e, Context& ctx) -> UExpr;
auto trig_pow_reduce(const Expr& e, Context& ctx) -> UExpr;
auto by_parts(const Expr& e, Context& ctx) -> UExpr;
auto chain_reversal(const Expr& fnode, const Expr& gfac, Context& ctx) -> UExpr;
auto u_subst(const Expr& e, Context& ctx) -> UExpr;
auto u_subst_groups(const Expr& e, Context& ctx) -> UExpr;
auto u_quotient(const Expr& e, Context& ctx) -> UExpr;
auto quotient_rule(const Expr& e, Context& ctx) -> UExpr;
auto quotient_coeff_rule(const Expr& e, Context& ctx) -> UExpr;
auto log_quotient_rule(const Expr& e, Context& ctx) -> UExpr;
auto atan_general_rule(const Expr& e, Context& ctx) -> UExpr;
auto rational_split_rule(const Expr& e, Context& ctx) -> UExpr;
auto simplified_retry(const Expr& e, Context& ctx) -> UExpr;
auto log_affine_rule(const Expr& e, Context& ctx) -> UExpr;
auto poly_exp_rule(const Expr& e, Context& ctx) -> UExpr;
auto scaled_chain_rule(const Expr& e, Context& ctx) -> UExpr;

} // namespace algebra::engine::detail
