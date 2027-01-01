// integrate_rows_detail.hpp — declaracoes de todas as linhas de primitiva
// (integrate_rows_*.cpp) e helpers compartilhados entre familias.
#pragma once

#include "symmath/calculus/integrate.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "integrate_internal.hpp"  // IntegRun, VerifiedPrimitiveOutcome
#include "calc_detail.hpp"
#include "integ_detail.hpp"
#include "internal/poly_canon.hpp"
#include "solver/dense_coeffs_detail.hpp"  // DensePoly

namespace symmath {

using solver_detail::DensePoly;

inline constexpr int kMaxDepth = 16;  // teto de profundidade de integrate_node

struct SymbolicSquareDen {
  Rational root_lead;   // k = √A > 0 racional exato (lead quadrado perfeito)
  Expression affine;    // u = base afim em x (o que está ao quadrado)
  Rational slope;       // coeficiente linear de u em x
  Expression square;    // b = base do termo quadrado simbólico, livre de x
};

struct SymbolicRadicalDen {
  Rational root_lead;     // k = √A > 0 (racional exato)
  Expression affine;      // u afim em x
  Rational slope;         // m ≠ 0
  Expression radical_base;// p livre de x (o que vai sob a raiz)
};

struct LogDifferenceDen {
  Expression base;    /* u afim/quadrático ao quadrado (coeficiente 1 nesta fatia) */
  Expression root_base;  /* q > 0 conhecido: a raiz é sqrt(q) */
};

struct CompositeKernel {
  Expression inner;            // g(x)
  Expression antiderivative;   // A(g) tratando g como variável
};

struct PartsPick {
  Expression u;
  Expression v;
};

struct ReductionFrame {
  Expression f;
  Expression partner;
  long long power;
  Rational first_sign;
  Rational tail_sign;
};

Rational one_over(const Rational& value);


std::optional<Expression> elementary_primitive(FnKind kind, const Expression& arg, const Assumptions& assumptions);


bool carries_div_zero_pow_atom(const Expression& e);


bool collapses_to_zero_base(const Expression& base);


bool has_zero_value_after_folding(const Expression& value);


bool carries_duplicate_literal_invalid_fn_log(const Expression& e, int budget_remaining);


bool carries_pow_zero_zero(const Expression& e);


std::optional<Expression> row_constant(const Expression& e, const Expression& x);


std::optional<Expression> row_add_sum(const Expression& e, const Expression& x, int depth,
                                  const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> row_scaled(const Expression& e, const Expression& x, int depth,
                                     const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> row_power(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_sech_squared(const Expression& e);


std::optional<Expression> row_sech(const Expression& e, const Expression& x);


std::optional<Expression> monomial_ratio_scale(const MonoKey& left_key, const Rational& left_coeff,
                                              const MonoKey& right_key, const Rational& right_coeff,
                                              const CanonAtoms& atoms, const Expression& var);


std::optional<Expression> proportional_scale_expr(const Expression& numer,
                                                 const Expression& den_prime,
                                                 const Expression& var);


std::optional<std::pair<Expression, Rational>> quadratic_term_shape(const Expression& term);


std::optional<Rational> rational_square_root(const Rational& value);


std::optional<SymbolicSquareDen> read_symbolic_square_den(const Expression& den,
                                                          const Expression& x);


std::optional<Expression> row_atan_symbolic(const Expression& e, const Expression& x,
                                            const IntegRun& options);


Expression canonical_half_inverse_root(const Expression& q);


std::optional<std::pair<Expression, Rational>> squared_mul_term(const Expression& term);


std::optional<SymbolicRadicalDen> read_symbolic_radical_den(const Expression& den,
                                                            const Expression& x);


std::optional<Expression> row_atan_radical(const Expression& e, const Expression& x,
                                           const IntegRun& options);


std::optional<LogDifferenceDen> read_log_difference_den(const Expression& den, const Expression& x,
                                                        const Assumptions& assumptions);


std::optional<Expression> row_log_difference(const Expression& e, const Expression& x,
                                             const IntegRun& options);


std::optional<Expression> row_atan(const Expression& e, const Expression& x,
                                   const IntegRun& options);


std::optional<Expression> row_atan_declared_square(const Expression& e, const Expression& x,
                                                  const IntegRun& options);


int proven_sign(const Expression& e, const Assumptions& assumptions);


std::optional<Expression> quadratic_coeff_in_x(const Expression& term, const Expression& x);


std::optional<Expression> row_atan_transcendental_coeff(const Expression& e, const Expression& x,
                                                        const IntegRun& options);


/**
 * @details [SQ-CIRCLE] Quarto-de-círculo clássico: ∫√(1−x²) dx = (x·√(1−x²) + arcsin x)/2.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note MEDIDO antes de escrever a linha (evidence/di_integ/probe5): o provador de radicais PROVA
 * d/dx[F] == √(1−x²) para esta forma; a generalização p-arbitrary (raiz embutida em arcsin(x/√p))
 * NÃO é provável hoje — bases radicais distintas — logo a fatia é MÔNICA e fail-closed:
 * só sae quando o denominador-base é EXATAMENTE p − x² com p racional positivo E termo linear zero.
 * Escalares c·√(1−x²) já são cobertos pela linha row_scaled pré-existente. Gate: domínio Real
 * (mesma disciplina das linhas radicais — branches de arcsen em C ficam fora desta fatia).
 * A proposta é confirmada pelo oráculo no topo (verified_primitive) — nunca confiança própria.
 */
std::optional<Expression> row_pow_sqrt_circle(const Expression& e, const Expression& x,
                                          const IntegRun& options);


std::optional<Expression> row_erf_gauss(const Expression& e, const Expression& x);


std::optional<Expression> row_erfi_fn_primitive(const Expression& e, const Expression& x);


std::optional<Expression> row_erf_fn_primitive(const Expression& e, const Expression& x);


std::optional<Expression> row_trig_exp(const Expression& e, const Expression& x);


std::optional<Expression> row_fn_lambert(const Expression& e, const Expression& x);


std::optional<CompositeKernel> composite_kernel(const Expression& factor, const Assumptions& assumptions);


std::optional<Expression> composite_proposal(const std::vector<Expression>& factors,
                                             std::size_t kernel_index, const CompositeKernel& kernel,
                                             const Expression& x);


std::optional<Expression> row_mul_composite(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_pow_fn_parametric(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_derivative_mul_pair(const Expression& e, const Expression& x);


std::optional<Expression> multiply_powers_combined(const Expression& left,
                                                   const Expression& right);


std::optional<Expression> expand_power_of_sum(const Expression& e);


std::optional<Expression> row_expand_fallback(const Expression& e, const Expression& x, int depth,
                                              const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> improper_primitive(const Expression& integrand,
                                             const calc_integ::ImproperSplit& split,
                                             const Expression& den, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> proper_primitive(const calc_integ::ProperPlan& plan, const Expression& x,
                                           int depth, const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> expand_reciprocal_power(const Expression& e, const Expression& x,
                                                  int depth, const calc_integ::IntegrationTrail& trail,
                                                  const IntegRun& options);


std::optional<Expression> row_rational(const Expression& e, const Expression& x, int depth,
                                       const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<PartsPick> pick_liate(const Expression& e, const Expression& x);


std::optional<Expression> row_parts(const Expression& e, const Expression& x, int depth,
                                    const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> ibp_seed_node(const Expression& e);


std::optional<Expression> row_reciprocal_split(const Expression& e, const Expression& x, int depth,
                                              const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> ibp_alone_row(const Expression& e, const Expression& x, int depth,
                                        const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> row_identity_candidate(const Expression& e, const Expression& x, int depth,
                                                const calc_integ::IntegrationTrail& trail, const IntegRun& options);


Expression param_canon(const Expression& value);


std::optional<Expression> share_of(const Expression& m, const Expression& n,
                                   const Expression& root, const Expression& other,
                                   const Expression& lead);


std::optional<Expression> log_of_shift(const Expression& var, const Expression& root,
                                        const Assumptions& assumptions);


std::optional<Expression> row_param_quadratic(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_pow_base_a(const Expression& e, const Expression& x,
                                         const IntegRun& options);


std::optional<Expression> row_pow_param_affine(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_sqrt_reciprocal_linear(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_sincos_over_u(const Expression& e, const Expression& x);


std::optional<Expression> row_ei_log_exp(const Expression& e, const Expression& x);


std::optional<Expression> row_gauss_odd_moment(const Expression& e, const Expression& x);


std::optional<Expression> row_gauss_moment(const Expression& e, const Expression& x);


/**
 * @details Tenta as cinco linhas de precedência comum a Mul e Pow (atan, racional,
 * coeficiente transcendente, quadrática paramétrica e split de recíprocas), nesta ordem.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_common_prefix(const Expression& e, const Expression& x,
                                                  int depth, const calc_integ::IntegrationTrail& trail,
                                                  const IntegRun& options);


std::optional<Expression> row_arcsin_power(const Expression& e, const Expression& x, int depth,
                                           const calc_integ::IntegrationTrail& trail);


std::optional<Expression> row_xn_sqrt_quadratic(const Expression& e, const Expression& x, int depth,
                                                const calc_integ::IntegrationTrail& trail,
                                                const IntegRun& options);


std::optional<Expression> row_xn_arcsin(const Expression& e, const Expression& x, int depth,
                                        const calc_integ::IntegrationTrail& trail,
                                        const IntegRun& options);


std::optional<Expression> row_arctan_scaled(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_arctan_over_square(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_arctan_sqrt_one_minus(const Expression& e, const Expression& x);


std::optional<Expression> row_arctan_x2_over_one_plus(const Expression& e, const Expression& x, const Assumptions& assumptions);


std::optional<Expression> row_arctan_over_sqrt_cubed(const Expression& e, const Expression& x);


/**
 * @details Tenta as linhas específicas de identity_of(AlgebraicNodeType::Mul) após o prefixo comum, na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_mul_row(const Expression& e, const Expression& x, int depth,
                                            const calc_integ::IntegrationTrail& trail,
                                            const IntegRun& options);


std::optional<Expression> row_sec_csc(const Expression& e, const Expression& x,
                                      const Assumptions& assumptions);


/**
 * @details Tenta as linhas específicas de identity_of(AlgebraicNodeType::Pow) após o prefixo comum, na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_pow_row(const Expression& e, const Expression& x, int depth,
                                           const calc_integ::IntegrationTrail& trail,
                                           const IntegRun& options);


std::optional<Expression> row_arcsinh_xn(const Expression& e, const Expression& x, int depth,
                                          const calc_integ::IntegrationTrail& trail,
                                          const IntegRun& options);


/**
 * @details Tenta as linhas específicas de identity_of(FunctionalNodeType::Fn) (erf gaussiano, Lambert, primitivas elementares
 * e substituição afim), na ordem histórica.
 * @return Primitiva da primeira linha que fecha, ou nullopt quando nenhuma fecha.
 */
std::optional<Expression> integrate_fn_row(const Expression& e, const Expression& x, int depth,
                                          const calc_integ::IntegrationTrail& trail,
                                          const IntegRun& options);


std::optional<Expression> integrate_node(const Expression& e_in, const Expression& x, int depth,
                                         const calc_integ::IntegrationTrail& trail, const IntegRun& options);


Expression collapse_tower(const Expression& node);


std::optional<Expression> combine_exp_factors(const Expression& e, const Expression& x);


std::optional<Expression> row_exponent_mul_combine(const Expression& e, const Expression& x, int depth,
                                               const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<Expression> row_affine_power_mul_reduce(const Expression& e, const Expression& x, int depth,
                                                 const calc_integ::IntegrationTrail& trail, const IntegRun& options);


std::optional<ReductionFrame> reduction_frame(const Expression& e);


std::optional<Expression> row_power_reduction(const Expression& e, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options);


Expression quadratic_from_coeffs(const DensePoly& q, const Expression& var);


std::optional<Expression> sqrt_log_form(const DensePoly& q, const Expression& var,
                                        const Rational& k, const Expression& root_expression,
                                        const Assumptions& assumptions);


bool perfect_square_degenerate(const DensePoly& q);


std::optional<Expression> sqrt_standard_form(const DensePoly& q, const Expression& var, const Assumptions& assumptions);


std::optional<Expression> row_sqrt_quadratic(const Expression& e, const Expression& x, int depth,
                                             const calc_integ::IntegrationTrail& trail, const IntegRun& options);


}  // namespace symmath
