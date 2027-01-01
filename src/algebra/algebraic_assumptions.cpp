// Priority 3 (algebraic part): assumptions integration at QPoly level.
//
// Minimal, honest scope (see the Priority 3 region of
// include/symmath/algebra/algebraic.hpp):
//   * Univariate reduction modulo a relation, only after `make_field`
//     proves the relation irreducible -- the same proof discipline as
//     Phase A. No quotient-ring arithmetic is ever simulated.
//   * Sign-determined root selection from the certified, complete
//     enumeration of `roots_real` + exact `sign()`. Non-uniqueness is
//     `Truth::Unknown` with an exact `matching_count`, never a guess.
//   * Two-variable composition in two separable forms: elimination of
//     `b = q(a)` into `relation_second(b)`, and reduction modulo
//     `<relation_first(a), relation_second(b)>`.
// Everything reuses the existing kernels: `make_field`, `Field`/`Element`
// arithmetic, `roots_real`/`sign`, and the dense `detail` QPoly helpers.
// No floating point anywhere.
#include "algebra/algebraic_internal.hpp"

#include <cstdint>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

template <typename U, typename T>
Result<U> err_as(const Result<T>& r) {
  return Result<U>::make_err(r.error.code, r.error.message);
}

bool coeff_bits_ok(const QPoly& p, const Limits& limits) {
  return detail::max_coeff_bits(p) <= limits.max_coeff_bits;
}

// Horner composition relation_second(q(t)): result = (((c_n) q + c_{n-1}) q
// + ...) -- exact, in ascending-coefficient form.
QPoly compose(const QPoly& relation, const QPoly& q_in) {
  QPoly q = q_in;
  if (q.empty()) q = QPoly{Rational{0}};  // zero polynomial is b == 0
  QPoly result;
  for (std::size_t i = relation.size(); i-- > 0;) {
    if (!result.empty()) result = detail::p_mul(result, q);
    result = detail::p_add(result, QPoly{relation[i]});
  }
  return result;
}

}  // namespace

Result<QPoly> reduce_mod_relation(const QPoly& p, const QPoly& relation,
                                  const Limits& limits) {
  const auto field = make_field(relation, limits);
  if (!field.ok) return err_as<QPoly>(field);
  if (p.empty()) return Result<QPoly>::make_ok(QPoly{});
  QPoly rem = detail::p_rem(p, field.value.modulus());
  detail::trim(rem);
  if (!coeff_bits_ok(rem, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "remainder coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(rem));
}

Result<QPoly> inverse_mod_relation(const QPoly& relation, const Limits& limits) {
  const auto field = make_field(relation, limits);
  if (!field.ok) return err_as<QPoly>(field);
  const auto gen = generator(field.value);
  if (!gen.ok) return err_as<QPoly>(gen);
  const auto inv_result = inv(gen.value);
  if (!inv_result.ok) return err_as<QPoly>(inv_result);
  QPoly coeffs = inv_result.value.coefficients();
  detail::trim(coeffs);
  if (!coeff_bits_ok(coeffs, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "inverse coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(coeffs));
}

Result<QPoly> pow_mod_relation(const QPoly& relation, std::int64_t exponent,
                               const Limits& limits) {
  const auto field = make_field(relation, limits);
  if (!field.ok) return err_as<QPoly>(field);
  const auto gen = generator(field.value);
  if (!gen.ok) return err_as<QPoly>(gen);
  const auto power = pow(gen.value, exponent);
  if (!power.ok) return err_as<QPoly>(power);
  QPoly coeffs = power.value.coefficients();
  detail::trim(coeffs);
  if (!coeff_bits_ok(coeffs, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "power coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(coeffs));
}

Result<SignRootResult> select_root_by_sign(const QPoly& relation,
                                           SignCondition condition,
                                           const Limits& limits) {
  QPoly poly = relation;
  detail::trim(poly);
  if (poly.size() < 2)
    return Result<SignRootResult>::make_err(ErrorCode::InvalidPolynomial,
                                            "relation must have degree >= 1");
  if (static_cast<std::uint32_t>(poly.size() - 1) > limits.max_degree)
    return Result<SignRootResult>::make_err(ErrorCode::BudgetExceeded,
                                            "degree over limit");
  // Completeness of this enumeration is certified (Sturm over a proved
  // factorization); a failure here is an error, not `Unknown`.
  const auto roots = roots_real(poly, limits);
  if (!roots.ok) return err_as<SignRootResult>(roots);
  SignRootResult out;
  Number selected;
  for (const RealRoot& rr : roots.value) {
    const auto s = sign(rr.number);
    if (!s.ok) return err_as<SignRootResult>(s);
    const bool matches = condition == SignCondition::None ||
                         (condition == SignCondition::Positive && s.value > 0) ||
                         (condition == SignCondition::Negative && s.value < 0);
    if (!matches) continue;
    if (out.matching_count == 0) selected = rr.number;
    ++out.matching_count;
  }
  if (out.matching_count == 1) {
    out.determination = Truth::True;
    out.root = std::move(selected);
  }
  // matching_count == 0 or >= 2: determination stays Unknown and root
  // stays the default invalid Number -- never a guessed root.
  return Result<SignRootResult>::make_ok(std::move(out));
}

Result<QPoly> eliminate_second(const QPoly& relation_second,
                               const QPoly& second_as_poly_in_first,
                               const Limits& limits) {
  // Both the source relation and the composed relation must be proved
  // irreducible; a reducible composition (e.g. b - 1 with b = a^2 gives
  // a^2 - 1) is refused by the second make_field call.
  const auto source = make_field(relation_second, limits);
  if (!source.ok) return err_as<QPoly>(source);
  QPoly composed = compose(relation_second, second_as_poly_in_first);
  detail::trim(composed);
  if (composed.empty())
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial,
                                   "composition is the zero polynomial");
  const auto field = make_field(detail::p_monic(composed), limits);
  if (!field.ok) return err_as<QPoly>(field);
  return Result<QPoly>::make_ok(field.value.modulus());
}

Result<QPoly> reduce_with_chain(const QPoly& relation_second,
                                const QPoly& second_as_poly_in_first,
                                const QPoly& p_first, const Limits& limits) {
  const auto derived = eliminate_second(relation_second, second_as_poly_in_first, limits);
  if (!derived.ok) return err_as<QPoly>(derived);
  return reduce_mod_relation(p_first, derived.value, limits);
}

Result<BiPoly> reduce_bivariate(const BiPoly& p, const QPoly& relation_first,
                                const QPoly& relation_second, const Limits& limits) {
  const auto field_a = make_field(relation_first, limits);
  if (!field_a.ok) return err_as<BiPoly>(field_a);
  const auto field_b = make_field(relation_second, limits);
  if (!field_b.ok) return err_as<BiPoly>(field_b);
  const QPoly& rel_a = field_a.value.modulus();
  const QPoly& rel_b = field_b.value.modulus();
  const std::size_t deg_a = rel_a.size() - 1;

  BiPoly rows = p;
  // Phase 1: reduce every row (a polynomial in b) modulo relation_second.
  for (QPoly& row : rows) {
    if (row.empty()) continue;
    row = detail::p_rem(row, rel_b);
    detail::trim(row);
  }
  // Phase 2: reduce in a. Leading coefficient of rel_a is 1, so
  // subtracting lead * a^(d-deg_a) * rel_a(a) cancels the top row exactly
  // and only touches rows <= d. Scalar multiples keep b-degrees < deg_b.
  while (true) {
    std::size_t top = rows.size();
    while (top > 0 && rows[top - 1].empty()) --top;
    if (top == 0 || top - 1 < deg_a) break;
    const std::size_t d = top - 1;
    const QPoly lead = rows[d];
    const std::size_t shift = d - deg_a;
    for (std::size_t k = 0; k <= deg_a; ++k) {
      rows[shift + k] = detail::p_sub(rows[shift + k], detail::p_scale(lead, rel_a[k]));
    }
  }
  while (!rows.empty() && rows.back().empty()) rows.pop_back();
  for (const QPoly& row : rows)
    if (!coeff_bits_ok(row, limits))
      return Result<BiPoly>::make_err(ErrorCode::BudgetExceeded,
                                      "remainder coefficient bits over limit");
  return Result<BiPoly>::make_ok(std::move(rows));
}

}  // namespace symmath::algebraic
