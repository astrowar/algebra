// Priority 3 (algebraic part): assumptions integration at QPoly level.
//
// Scope (see the Priority 3 region of include/symmath/algebra/algebraic.hpp):
//   * Quotient-ring reduction modulo a NONZERO relation of degree >= 1.
//     Polynomial remainder is unique in Q[t]/(relation) whether or not
//     the relation is irreducible -- irreducibility is needed for a
//     FIELD (`make_field`), not for a remainder. Inverses / negative
//     powers are computed by the extended gcd and refused exactly when
//     `gcd(t, relation) != 1` (e.g. `1/a` under `a^2 == 0`).
//   * Sign-determined root selection from the certified, complete
//     enumeration of `roots_real` + exact `sign()`. Non-uniqueness is
//     `Truth::Unknown` with an exact `matching_count`, never a guess.
//   * Two-variable composition in two separable forms: elimination of
//     `b = q(a)` into `relation_second(b)`, and reduction modulo
//     `<relation_first(a), relation_second(b)>` (also for reducible
//     relations, since reduction is per-variable polynomial remainder).
//   * Minimal three-valued assumption queries over QPoly / BiPoly:
//     univariate consistency (gcd + sign), chain elimination and
//     power/equality consequences, and a bounded set of bivariate
//     zero/nonzero deductions. General bivariate consistency and any
//     Expression-level wiring are documented gaps returning
//     `Truth::Unknown`, never guesses.
// Everything reuses the existing kernels: `roots_real`/`sign`, and the
// dense `detail` QPoly helpers. No floating point anywhere.
#include "algebra/algebraic_internal.hpp"

#include <cstdint>
#include <optional>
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

// Normalize a relation to monic form after validating it. Returns an
// error for zero / constant relations and for degree over the budget.
// Irreducibility is deliberately NOT checked here.
Result<QPoly> normalize_relation(const QPoly& relation, const Limits& limits) {
  QPoly p = relation;
  detail::trim(p);
  if (p.empty())
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial,
                                   "relation must be nonzero");
  if (p.size() < 2)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial,
                                   "relation must have degree >= 1");
  if (static_cast<std::uint32_t>(p.size() - 1) > limits.max_degree)
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "relation degree over limit");
  return Result<QPoly>::make_ok(detail::p_monic(p));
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

// Extended gcd over Q: s*a + t*b == gcd(a, b) (monic), with s, t
// reduced modulo the other input implicitly by the Euclidean steps.
struct XgcdOut {
  QPoly gcd;
  QPoly s;
  QPoly t;
};

XgcdOut xgcd_qpoly(const QPoly& a_in, const QPoly& b_in) {
  QPoly r0 = a_in;
  detail::trim(r0);
  QPoly r1 = b_in;
  detail::trim(r1);
  QPoly s0{Rational{1}};
  QPoly s1;
  QPoly t0;
  QPoly t1{Rational{1}};
  while (!r1.empty()) {
    auto [q, r] = detail::p_divrem(r0, r1);
    QPoly s_next = detail::p_sub(s0, detail::p_mul(q, s1));
    QPoly t_next = detail::p_sub(t0, detail::p_mul(q, t1));
    r0 = std::move(r1);
    r1 = std::move(r);
    s0 = std::move(s1);
    s1 = std::move(s_next);
    t0 = std::move(t1);
    t1 = std::move(t_next);
  }
  if (r0.empty()) return XgcdOut{};  // both inputs zero
  const auto inv = detail::r_div(Rational{1}, r0.back());
  if (!inv) return XgcdOut{};
  return XgcdOut{detail::p_scale(r0, *inv), detail::p_scale(s0, *inv),
                 detail::p_scale(t0, *inv)};
}

// Inverse of t modulo a monic relation, via the extended gcd.
// `monic` must already be normalized. gcd degree > 0 means t is not a
// unit in Q[t]/(monic); the caller maps the special case monic == t
// to DivisionByZero (generator is the zero element).
Result<QPoly> inverse_from_monic(const QPoly& monic, const Limits& limits) {
  const QPoly t{Rational{0}, Rational{1}};
  const XgcdOut x = xgcd_qpoly(t, monic);
  if (x.gcd.size() != 1)  // gcd degree >= 1 (or both-zero, impossible here)
    return Result<QPoly>::make_err(ErrorCode::NonInvertible,
                                   "t is not invertible modulo the relation "
                                   "(gcd(t, relation) != 1)");
  QPoly inv = detail::p_rem(x.s, monic);
  detail::trim(inv);
  if (!coeff_bits_ok(inv, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "inverse coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(inv));
}

// Inverse of an arbitrary element modulo a monic relation, via
// the extended gcd. `monic` must already be normalized. The
// element is reduced first: a zero reduction is DivisionByZero
// (the zero element has no inverse, distinct from a zero divisor).
// gcd degree > 0 means the element is not a unit modulo `monic`.
Result<QPoly> inverse_element_from_monic(const QPoly& element_in,
                                         const QPoly& monic,
                                         const Limits& limits) {
  QPoly reduced = detail::p_rem(element_in, monic);
  detail::trim(reduced);
  if (reduced.empty())
    return Result<QPoly>::make_err(ErrorCode::DivisionByZero,
                                   "element is zero modulo the relation");
  const XgcdOut x = xgcd_qpoly(reduced, monic);
  if (x.gcd.size() != 1)
    return Result<QPoly>::make_err(ErrorCode::NonInvertible,
                                   "element is not invertible modulo the relation "
                                   "(gcd(element, relation) != 1)");
  QPoly inv = detail::p_rem(x.s, monic);
  detail::trim(inv);
  if (!coeff_bits_ok(inv, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "inverse coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(inv));
}

// Positive power of `base` (already reduced) modulo monic relation.
QPoly pow_positive_mod(const QPoly& base, const QPoly& monic,
                       std::uint64_t exponent) {
  QPoly result{Rational{1}};
  QPoly cur = detail::p_rem(base, monic);
  detail::trim(cur);
  while (exponent > 0) {
    if (exponent & 1ull) {
      result = detail::p_rem(detail::p_mul(result, cur), monic);
      detail::trim(result);
    }
    exponent >>= 1;
    if (exponent > 0) {
      cur = detail::p_rem(detail::p_mul(cur, cur), monic);
      detail::trim(cur);
    }
  }
  return result;
}

// ---- univariate assumption helpers ---------------------------------------

// Prepared form of a set of univariate relations: gcd of all
// nonconstant relations (monic), plus whether a nonzero constant
// relation (immediately inconsistent) was present. Zero relations
// are ignored. Errors only for degree over budget.
struct UnivariatePrepared {
  bool has_nonconstant = false;
  bool has_constant = false;
  QPoly gcd;
};

Result<UnivariatePrepared> prepare_univariate(const std::vector<QPoly>& relations,
                                              const Limits& limits) {
  UnivariatePrepared out;
  for (const QPoly& raw : relations) {
    QPoly p = raw;
    detail::trim(p);
    if (p.empty()) continue;
    if (p.size() == 1) {
      out.has_constant = true;  // nonzero constant: cannot be 0
      continue;
    }
    if (static_cast<std::uint32_t>(p.size() - 1) > limits.max_degree)
      return Result<UnivariatePrepared>::make_err(ErrorCode::BudgetExceeded,
                                                  "relation degree over limit");
    if (!out.has_nonconstant) {
      out.gcd = detail::p_monic(p);
      out.has_nonconstant = true;
    } else {
      out.gcd = detail::p_gcd_monic(out.gcd, p);
    }
  }
  return Result<UnivariatePrepared>::make_ok(std::move(out));
}

bool has_sign(const UnivariateAssumptions& a, SignCondition c) {
  for (SignCondition s : a.signs)
    if (s == c) return true;
  return false;
}

bool is_power_of_t(const QPoly& g) {
  if (g.empty()) return false;
  for (std::size_t i = 0; i + 1 < g.size(); ++i)
    if (!g[i].is_zero()) return false;
  return true;
}

bool is_power_of_shift(const QPoly& g, const Rational& c) {
  if (g.empty()) return false;
  QPoly power{Rational{1}};
  const QPoly factor{detail::r_neg(c), Rational{1}};
  for (std::size_t i = 0; i + 1 < g.size(); ++i) power = detail::p_mul(power, factor);
  return power == g;
}

bool sign_matches(SignCondition condition, int s) {
  return condition == SignCondition::None || (condition == SignCondition::Positive && s > 0) ||
         (condition == SignCondition::Negative && s < 0);
}

// Consistency of univariate assumptions (also used internally by the
// implication queries, which return Unknown under inconsistency
// rather than exploding).
Result<Truth> univariate_consistency(const UnivariateAssumptions& a,
                                     const Limits& limits) {
  const auto prep = prepare_univariate(a.relations, limits);
  if (!prep.ok) return err_as<Truth>(prep);
  const bool pos = has_sign(a, SignCondition::Positive);
  const bool neg = has_sign(a, SignCondition::Negative);
  if (prep.value.has_constant) return Result<Truth>::make_ok(Truth::False);
  if (pos && neg) return Result<Truth>::make_ok(Truth::False);
  if (prep.value.has_nonconstant && prep.value.gcd.size() <= 1)
    return Result<Truth>::make_ok(Truth::False);  // no common root in C
  if (prep.value.has_nonconstant && a.assume_nonzero && is_power_of_t(prep.value.gcd))
    return Result<Truth>::make_ok(Truth::False);  // t forced to 0, but t != 0
  if ((pos || neg) && prep.value.has_nonconstant) {
    const auto roots = roots_real(prep.value.gcd, limits);
    if (!roots.ok) return err_as<Truth>(roots);
    int matching = 0;
    for (const RealRoot& rr : roots.value) {
      const auto s = sign(rr.number);
      if (!s.ok) return err_as<Truth>(s);
      if (sign_matches(pos ? SignCondition::Positive : SignCondition::Negative, s.value))
        ++matching;
    }
    if (matching == 0) return Result<Truth>::make_ok(Truth::False);
  }
  return Result<Truth>::make_ok(Truth::True);
}

// ---- chain helpers --------------------------------------------------------

// Composition of a chain; `inconsistent` when some intermediate
// composition is a nonzero constant. A zero composition stays zero
// under further composition, so it short-circuits.
struct ChainOutcome {
  QPoly composed;  // monic, or empty (no restriction on first variable)
  bool inconsistent = false;
};

Result<ChainOutcome> compose_chain(const std::vector<QPoly>& steps,
                                   const QPoly& final_relation,
                                   const Limits& limits) {
  QPoly current = final_relation;
  detail::trim(current);
  if (current.empty() || current.size() < 2)
    return Result<ChainOutcome>::make_err(ErrorCode::InvalidPolynomial,
                                          "final relation must have degree >= 1");
  if (static_cast<std::uint32_t>(current.size() - 1) > limits.max_degree)
    return Result<ChainOutcome>::make_err(ErrorCode::BudgetExceeded,
                                          "final relation degree over limit");
  current = detail::p_monic(current);
  for (std::size_t idx = steps.size(); idx-- > 0;) {
    QPoly composed = compose(current, steps[idx]);
    detail::trim(composed);
    if (composed.empty()) return Result<ChainOutcome>::make_ok(ChainOutcome{});
    if (composed.size() == 1)
      return Result<ChainOutcome>::make_ok(ChainOutcome{std::move(composed), true});
    if (static_cast<std::uint32_t>(composed.size() - 1) > limits.max_degree)
      return Result<ChainOutcome>::make_err(ErrorCode::BudgetExceeded,
                                            "composed relation degree over limit");
    current = detail::p_monic(composed);
  }
  return Result<ChainOutcome>::make_ok(ChainOutcome{std::move(current), false});
}

// ---- bivariate helpers ----------------------------------------------------

bool bipoly_is_zero(const BiPoly& p) {
  for (const QPoly& row : p)
    if (!row.empty()) return false;
  return true;
}

// Nonzero constant relation (single constant in row 0, nothing else).
bool bipoly_is_nonzero_constant(const BiPoly& p) {
  if (p.empty() || p[0].size() != 1 || p[0][0].is_zero()) return false;
  for (std::size_t i = 1; i < p.size(); ++i)
    if (!p[i].empty()) return false;
  return true;
}

bool bipoly_is_single_var_first(const BiPoly& p) {
  for (const QPoly& row : p)
    if (row.size() > 1) return false;
  return true;
}

bool bipoly_is_single_var_second(const BiPoly& p) {
  for (std::size_t i = 1; i < p.size(); ++i)
    if (!p[i].empty()) return false;
  return true;
}

QPoly bipoly_extract_first(const BiPoly& p) {
  QPoly out;
  for (const QPoly& row : p) out.push_back(row.empty() ? Rational{} : row[0]);
  detail::trim(out);
  return out;
}

QPoly bipoly_extract_second(const BiPoly& p) {
  if (p.empty()) return QPoly{};
  QPoly out = p[0];
  detail::trim(out);
  return out;
}

// Extracted univariate relations when every nonzero relation is
// univariate in `var`; nullopt when some relation is genuinely
// mixed (or when there are no nonzero relations).
std::optional<std::vector<QPoly>> collect_single_var(const std::vector<BiPoly>& relations,
                                                     BiVariable var) {
  std::vector<QPoly> out;
  for (const BiPoly& rel : relations) {
    if (bipoly_is_zero(rel)) continue;
    if (var == BiVariable::First) {
      if (!bipoly_is_single_var_first(rel)) return std::nullopt;
      out.push_back(bipoly_extract_first(rel));
    } else {
      if (!bipoly_is_single_var_second(rel)) return std::nullopt;
      out.push_back(bipoly_extract_second(rel));
    }
  }
  if (out.empty()) return std::nullopt;
  return out;
}

}  // namespace

Result<QPoly> reduce_mod_relation(const QPoly& p, const QPoly& relation,
                                  const Limits& limits) {
  const auto monic = normalize_relation(relation, limits);
  if (!monic.ok) return err_as<QPoly>(monic);
  if (p.empty()) return Result<QPoly>::make_ok(QPoly{});
  QPoly rem = detail::p_rem(p, monic.value);
  detail::trim(rem);
  if (!coeff_bits_ok(rem, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "remainder coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(rem));
}

Result<QPoly> inverse_mod_relation(const QPoly& relation, const Limits& limits) {
  const auto monic = normalize_relation(relation, limits);
  if (!monic.ok) return err_as<QPoly>(monic);
  if (monic.value == QPoly{Rational{0}, Rational{1}})
    return Result<QPoly>::make_err(ErrorCode::DivisionByZero,
                                   "generator is zero modulo (t)");
  return inverse_from_monic(monic.value, limits);
}

Result<QPoly> inverse_element_mod_relation(const QPoly& element,
                                           const QPoly& relation,
                                           const Limits& limits) {
  const auto monic = normalize_relation(relation, limits);
  if (!monic.ok) return err_as<QPoly>(monic);
  return inverse_element_from_monic(element, monic.value, limits);
}

Result<QPoly> pow_mod_relation(const QPoly& relation, std::int64_t exponent,
                               const Limits& limits) {
  const auto monic = normalize_relation(relation, limits);
  if (!monic.ok) return err_as<QPoly>(monic);
  if (exponent == 0) return Result<QPoly>::make_ok(QPoly{Rational{1}});
  const QPoly t{Rational{0}, Rational{1}};
  if (exponent > 0) {
    QPoly result = pow_positive_mod(t, monic.value,
                                   static_cast<std::uint64_t>(exponent));
    if (!coeff_bits_ok(result, limits))
      return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                     "power coefficient bits over limit");
    return Result<QPoly>::make_ok(std::move(result));
  }
  if (monic.value == QPoly{Rational{0}, Rational{1}})
    return Result<QPoly>::make_err(ErrorCode::DivisionByZero,
                                   "generator is zero modulo (t)");
  const auto inv = inverse_from_monic(monic.value, limits);
  if (!inv.ok) return err_as<QPoly>(inv);
  QPoly result = pow_positive_mod(inv.value, monic.value,
                                 detail::exponent_magnitude(exponent));
  if (!coeff_bits_ok(result, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "power coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(result));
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
  QPoly source = relation_second;
  detail::trim(source);
  if (source.size() < 2)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial,
                                   "relation_second must have degree >= 1");
  if (static_cast<std::uint32_t>(source.size() - 1) > limits.max_degree)
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  QPoly composed = compose(source, second_as_poly_in_first);
  detail::trim(composed);
  if (composed.empty() || composed.size() == 1)
    return Result<QPoly>::make_err(
        ErrorCode::InvalidPolynomial,
        composed.empty() ? "composition is the zero polynomial"
                         : "composition is a nonzero constant (inconsistent)");
  if (static_cast<std::uint32_t>(composed.size() - 1) > limits.max_degree)
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "degree over limit");
  return Result<QPoly>::make_ok(detail::p_monic(composed));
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
  const auto monic_a = normalize_relation(relation_first, limits);
  if (!monic_a.ok) return err_as<BiPoly>(monic_a);
  const auto monic_b = normalize_relation(relation_second, limits);
  if (!monic_b.ok) return err_as<BiPoly>(monic_b);
  const QPoly& rel_a = monic_a.value;
  const QPoly& rel_b = monic_b.value;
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

Result<Truth> check_consistency(const UnivariateAssumptions& assumptions,
                                const Limits& limits) {
  return univariate_consistency(assumptions, limits);
}

Result<Truth> implies_nonzero(const UnivariateAssumptions& assumptions,
                              const Limits& limits) {
  const auto cons = univariate_consistency(assumptions, limits);
  if (!cons.ok) return err_as<Truth>(cons);
  if (cons.value == Truth::False) return Result<Truth>::make_ok(Truth::Unknown);
  if (assumptions.assume_nonzero ||
      has_sign(assumptions, SignCondition::Positive) ||
      has_sign(assumptions, SignCondition::Negative))
    return Result<Truth>::make_ok(Truth::True);
  const auto prep = prepare_univariate(assumptions.relations, limits);
  if (!prep.ok) return err_as<Truth>(prep);
  if (!prep.value.has_nonconstant) return Result<Truth>::make_ok(Truth::Unknown);
  if (is_power_of_t(prep.value.gcd)) return Result<Truth>::make_ok(Truth::False);
  if (detail::p_gcd_monic(QPoly{Rational{0}, Rational{1}}, prep.value.gcd).size() <= 1)
    return Result<Truth>::make_ok(Truth::True);
  return Result<Truth>::make_ok(Truth::Unknown);
}

Result<Truth> implies_equals_constant(const UnivariateAssumptions& assumptions,
                                      const Rational& c, const Limits& limits) {
  const auto cons = univariate_consistency(assumptions, limits);
  if (!cons.ok) return err_as<Truth>(cons);
  if (cons.value == Truth::False) return Result<Truth>::make_ok(Truth::Unknown);
  const bool pos = has_sign(assumptions, SignCondition::Positive);
  const bool neg = has_sign(assumptions, SignCondition::Negative);
  if (pos && c.sign() <= 0) return Result<Truth>::make_ok(Truth::False);
  if (neg && c.sign() >= 0) return Result<Truth>::make_ok(Truth::False);
  const auto prep = prepare_univariate(assumptions.relations, limits);
  if (!prep.ok) return err_as<Truth>(prep);
  if (!prep.value.has_nonconstant) return Result<Truth>::make_ok(Truth::Unknown);
  if (!pos && !neg) {
    if (is_power_of_shift(prep.value.gcd, c)) return Result<Truth>::make_ok(Truth::True);
    if (!detail::p_eval(prep.value.gcd, c).is_zero())
      return Result<Truth>::make_ok(Truth::False);
    return Result<Truth>::make_ok(Truth::Unknown);
  }
  const auto roots = roots_real(prep.value.gcd, limits);
  if (!roots.ok) return err_as<Truth>(roots);
  const Number target = from_rational_number(c);
  std::uint32_t matching = 0;
  bool any_eq = false;
  for (const RealRoot& rr : roots.value) {
    const auto s = sign(rr.number);
    if (!s.ok) return err_as<Truth>(s);
    if (!sign_matches(pos ? SignCondition::Positive : SignCondition::Negative, s.value))
      continue;
    ++matching;
    const auto eq = equal(rr.number, target);
    if (!eq.ok) return err_as<Truth>(eq);
    if (eq.value == Truth::True) any_eq = true;
  }
  if (matching == 0 || !any_eq) return Result<Truth>::make_ok(Truth::False);
  if (matching == 1) return Result<Truth>::make_ok(Truth::True);
  return Result<Truth>::make_ok(Truth::Unknown);
}

Result<SignRootResult> determine_root(const UnivariateAssumptions& assumptions,
                                      const Limits& limits) {
  const auto prep = prepare_univariate(assumptions.relations, limits);
  if (!prep.ok) return err_as<SignRootResult>(prep);
  const bool pos = has_sign(assumptions, SignCondition::Positive);
  const bool neg = has_sign(assumptions, SignCondition::Negative);
  SignRootResult out;
  if (!prep.value.has_nonconstant || prep.value.gcd.size() <= 1 || (pos && neg))
    return Result<SignRootResult>::make_ok(std::move(out));
  const SignCondition effective =
      pos ? SignCondition::Positive
          : (neg ? SignCondition::Negative : SignCondition::None);
  const auto roots = roots_real(prep.value.gcd, limits);
  if (!roots.ok) return err_as<SignRootResult>(roots);
  Number selected;
  for (const RealRoot& rr : roots.value) {
    const auto s = sign(rr.number);
    if (!s.ok) return err_as<SignRootResult>(s);
    if (!sign_matches(effective, s.value)) continue;
    if (assumptions.assume_nonzero && s.value == 0) continue;
    if (out.matching_count == 0) selected = rr.number;
    ++out.matching_count;
  }
  if (out.matching_count == 1) {
    out.determination = Truth::True;
    out.root = std::move(selected);
  }
  return Result<SignRootResult>::make_ok(std::move(out));
}

Result<QPoly> eliminate_chain(const std::vector<QPoly>& steps,
                              const QPoly& final_relation, const Limits& limits) {
  const auto outcome = compose_chain(steps, final_relation, limits);
  if (!outcome.ok) return err_as<QPoly>(outcome);
  if (outcome.value.inconsistent)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial,
                                   "chain composition is a nonzero constant "
                                   "(inconsistent)");
  return Result<QPoly>::make_ok(outcome.value.composed);
}

Result<Truth> check_chain_consistency(const std::vector<QPoly>& steps,
                                      const QPoly& final_relation,
                                      const Limits& limits) {
  const auto outcome = compose_chain(steps, final_relation, limits);
  if (!outcome.ok) return err_as<Truth>(outcome);
  return Result<Truth>::make_ok(outcome.value.inconsistent ? Truth::False : Truth::True);
}

Result<Truth> chain_implies_equals_constant(const std::vector<QPoly>& steps,
                                            const QPoly& final_relation,
                                            const Rational& c, const Limits& limits) {
  const auto outcome = compose_chain(steps, final_relation, limits);
  if (!outcome.ok) return err_as<Truth>(outcome);
  if (outcome.value.inconsistent || outcome.value.composed.empty())
    return Result<Truth>::make_ok(Truth::Unknown);
  UnivariateAssumptions ua;
  ua.relations = {outcome.value.composed};
  return implies_equals_constant(ua, c, limits);
}

Result<Truth> chain_implies_power_equals(const std::vector<QPoly>& steps,
                                         const QPoly& final_relation,
                                         std::uint32_t exponent, const Rational& c,
                                         const Limits& limits) {
  const auto outcome = compose_chain(steps, final_relation, limits);
  if (!outcome.ok) return err_as<Truth>(outcome);
  if (outcome.value.inconsistent || outcome.value.composed.empty())
    return Result<Truth>::make_ok(Truth::Unknown);
  const auto reduced = pow_mod_relation(
      outcome.value.composed, static_cast<std::int64_t>(exponent), limits);
  if (!reduced.ok) return err_as<Truth>(reduced);
  if (reduced.value.empty())  // remainder 0 is the constant 0
    return Result<Truth>::make_ok(c.is_zero() ? Truth::True : Truth::False);
  if (reduced.value.size() == 1)
    return Result<Truth>::make_ok(reduced.value[0] == c ? Truth::True : Truth::False);
  return Result<Truth>::make_ok(Truth::Unknown);
}

Result<Truth> check_consistency(const BivariateAssumptions& assumptions,
                                const Limits& limits) {
  bool any_nonzero = false;
  for (const BiPoly& rel : assumptions.relations) {
    if (bipoly_is_zero(rel)) continue;
    any_nonzero = true;
    if (bipoly_is_nonzero_constant(rel)) return Result<Truth>::make_ok(Truth::False);
  }
  if (!any_nonzero) return Result<Truth>::make_ok(Truth::True);
  // Single-variable (or separated) systems are decided by the
  // univariate gcd test; genuinely mixed systems are a gap.
  std::vector<QPoly> first_polys;
  std::vector<QPoly> second_polys;
  bool all_first = true;
  bool all_second = true;
  bool mixed = false;
  for (const BiPoly& rel : assumptions.relations) {
    if (bipoly_is_zero(rel)) continue;
    const bool is_first = bipoly_is_single_var_first(rel);
    const bool is_second = bipoly_is_single_var_second(rel);
    if (!is_first) all_first = false;
    if (!is_second) all_second = false;
    if (is_first && is_second) {
      // Constant in both variables: handled above if nonzero.
      continue;
    }
    if (is_first)
      first_polys.push_back(bipoly_extract_first(rel));
    else if (is_second)
      second_polys.push_back(bipoly_extract_second(rel));
    else
      mixed = true;
  }
  if (mixed && !all_first && !all_second) {
    // Genuinely mixed systems have no general decision in this
    // fragment (e.g. a lone a*b == 1 is consistent but unproved
    // here, so Unknown). One bounded contradiction IS decidable
    // exactly: a variable forced to 0 by a single-variable relation
    // (gcd a power of t) or by a monomial relation with the other
    // variable assumed nonzero, while also forced nonzero by a
    // product-minus-nonzero-constant relation, a single-variable
    // relation coprime to t, or its *_nonzero flag. E.g. a*b == 1
    // together with a == 0 is inconsistent. (The helpers above
    // this function are used; the evidence scan below is for the
    // implication queries, which return Unknown under False.)
    for (const BiVariable var : {BiVariable::First, BiVariable::Second}) {
      bool zero_forced = false;
      bool nonzero_forced = (var == BiVariable::First ? assumptions.first_nonzero
                                                      : assumptions.second_nonzero);
      const bool other_nonzero =
          var == BiVariable::First ? assumptions.second_nonzero : assumptions.first_nonzero;
      std::vector<QPoly> single_var;
      for (const BiPoly& rel : assumptions.relations) {
        if (bipoly_is_zero(rel)) continue;
        if (var == BiVariable::First && bipoly_is_single_var_first(rel))
          single_var.push_back(bipoly_extract_first(rel));
        else if (var == BiVariable::Second && bipoly_is_single_var_second(rel))
          single_var.push_back(bipoly_extract_second(rel));
      }
      if (!single_var.empty()) {
        const auto prep = prepare_univariate(single_var, limits);
        if (!prep.ok) return err_as<Truth>(prep);
        if (prep.value.has_nonconstant && is_power_of_t(prep.value.gcd))
          zero_forced = true;
        if (prep.value.has_nonconstant &&
            detail::p_gcd_monic(QPoly{Rational{0}, Rational{1}}, prep.value.gcd).size() <= 1)
          nonzero_forced = true;
      }
      for (const BiPoly& rel : assumptions.relations) {
        std::vector<std::tuple<std::size_t, std::size_t, Rational>> entries;
        for (std::size_t i = 0; i < rel.size(); ++i)
          for (std::size_t j = 0; j < rel[i].size(); ++j)
            if (!rel[i][j].is_zero()) entries.emplace_back(i, j, rel[i][j]);
        if (entries.size() == 1 && other_nonzero) {
          const auto& [i, j, c] = entries.front();
          if (i > 0 && j > 0 && !c.is_zero()) zero_forced = true;
        }
        if (entries.size() == 2) {
          const auto* constant = &entries[0];
          const auto* other = &entries[1];
          if (std::get<0>(*constant) == 0 && std::get<1>(*constant) == 0 &&
              !std::get<2>(*constant).is_zero()) {
            if (var == BiVariable::First && std::get<0>(*other) > 0) nonzero_forced = true;
            if (var == BiVariable::Second && std::get<1>(*other) > 0) nonzero_forced = true;
          }
        }
      }
      if (zero_forced && nonzero_forced) return Result<Truth>::make_ok(Truth::False);
    }
    return Result<Truth>::make_ok(Truth::Unknown);
  }
  if (all_first || all_second) {
    const auto prep = prepare_univariate(all_first ? first_polys : second_polys, limits);
    if (!prep.ok) return err_as<Truth>(prep);
    if (prep.value.has_constant) return Result<Truth>::make_ok(Truth::False);
    if (prep.value.has_nonconstant && prep.value.gcd.size() <= 1)
      return Result<Truth>::make_ok(Truth::False);
    return Result<Truth>::make_ok(Truth::True);
  }
  // Separated system: every relation is a-only or b-only.
  for (const std::vector<QPoly>* group : {&first_polys, &second_polys}) {
    if (group->empty()) continue;
    const auto prep = prepare_univariate(*group, limits);
    if (!prep.ok) return err_as<Truth>(prep);
    if (prep.value.has_constant) return Result<Truth>::make_ok(Truth::False);
    if (prep.value.has_nonconstant && prep.value.gcd.size() <= 1)
      return Result<Truth>::make_ok(Truth::False);
  }
  return Result<Truth>::make_ok(Truth::True);
}

namespace {
// Nonzero decision for `var` (True: var != 0, False: var == 0 forced,
// Unknown: undecided) when every nonzero relation is univariate in
// `var`; nullopt when some relation is mixed.
std::optional<Result<Truth>> bivariate_single_var_nonzero(
    const BivariateAssumptions& assumptions, BiVariable var, const Limits& limits) {
  const auto extracted = collect_single_var(assumptions.relations, var);
  if (!extracted) return std::nullopt;
  UnivariateAssumptions ua;
  ua.relations = *extracted;
  ua.assume_nonzero = var == BiVariable::First ? assumptions.first_nonzero
                                               : assumptions.second_nonzero;
  return implies_nonzero(ua, limits);
}

struct Evidence {
  bool zero_forced = false;
  bool nonzero_forced = false;
};

// Real-only sum-of-squares rule: every term is a single-variable
// even power with a positive coefficient, at least one term in
// `var`, and each variable appearing is marked real. Over R every
// term is >= 0, so the sum being 0 forces each term (hence `var`)
// to 0. Over C this fails (e.g. a^2 + b^2 == 0 has (i, -i)), so
// the real flags are part of the soundness condition.
bool positive_even_single_var_sum(const BiPoly& rel, BiVariable var, bool var_real,
                                  bool other_real) {
  bool has_var_term = false;
  for (std::size_t i = 0; i < rel.size(); ++i) {
    for (std::size_t j = 0; j < rel[i].size(); ++j) {
      const Rational& c = rel[i][j];
      if (c.is_zero()) continue;
      if (c.sign() <= 0) return false;
      if (i == 0 && j == 0) return false;  // constant term
      if (i > 0 && j > 0) return false;    // cross term
      if (i > 0) {
        if (i % 2 != 0) return false;
        if (var == BiVariable::First) {
          has_var_term = true;
          if (!var_real) return false;
        } else if (!other_real) {
          return false;
        }
      } else {
        if (j % 2 != 0) return false;
        if (var == BiVariable::Second) {
          has_var_term = true;
          if (!var_real) return false;
        } else if (!other_real) {
          return false;
        }
      }
    }
  }
  return has_var_term;
}

// Exact monomial / product-minus-constant / single-variable rules
// for one relation. Sets evidence for `var` only.
void scan_relation_evidence(const BiPoly& rel, BiVariable var, bool other_nonzero,
                            bool var_real, bool other_real, Evidence& ev) {
  struct Entry {
    std::size_t i;
    std::size_t j;
    Rational c;
  };
  std::vector<Entry> entries;
  for (std::size_t i = 0; i < rel.size(); ++i)
    for (std::size_t j = 0; j < rel[i].size(); ++j)
      if (!rel[i][j].is_zero()) entries.push_back(Entry{i, j, rel[i][j]});
  if (!entries.empty() && positive_even_single_var_sum(rel, var, var_real, other_real)) {
    ev.zero_forced = true;
    return;
  }
  if (entries.size() == 1) {
    const Entry& e = entries[0];
    const bool var_is_first = var == BiVariable::First;
    if (var_is_first && e.i > 0 && e.j == 0) ev.zero_forced = true;
    if (!var_is_first && e.j > 0 && e.i == 0) ev.zero_forced = true;
    if (e.i > 0 && e.j > 0 && other_nonzero) ev.zero_forced = true;
    return;
  }
  if (entries.size() == 2) {
    const Entry* constant = nullptr;
    const Entry* other = nullptr;
    for (const Entry& e : entries) {
      if (e.i == 0 && e.j == 0)
        constant = &e;
      else
        other = &e;
    }
    if (constant && other && constant->c.is_zero() == false) {
      // var^i * other^j == nonzero constant.
      if (var == BiVariable::First && other->i > 0) ev.nonzero_forced = true;
      if (var == BiVariable::Second && other->j > 0) ev.nonzero_forced = true;
    }
    return;
  }
  // Single-variable-in-var relations are decided by gcd, even when
  // other relations in the set are mixed.
  if (var == BiVariable::First && bipoly_is_single_var_first(rel)) {
    const QPoly extracted = bipoly_extract_first(rel);
    if (extracted.size() >= 2) {
      if (is_power_of_t(extracted))
        ev.zero_forced = true;
      else if (detail::p_gcd_monic(QPoly{Rational{0}, Rational{1}}, extracted).size() <= 1)
        ev.nonzero_forced = true;
    }
  } else if (var == BiVariable::Second && bipoly_is_single_var_second(rel)) {
    const QPoly extracted = bipoly_extract_second(rel);
    if (extracted.size() >= 2) {
      if (is_power_of_t(extracted))
        ev.zero_forced = true;
      else if (detail::p_gcd_monic(QPoly{Rational{0}, Rational{1}}, extracted).size() <= 1)
        ev.nonzero_forced = true;
    }
  }
}

Result<Truth> bivariate_evidence_query(const BivariateAssumptions& assumptions,
                                       BiVariable var, const Limits& limits, bool want_zero) {
  const auto cons = check_consistency(assumptions, limits);
  if (!cons.ok) return err_as<Truth>(cons);
  if (cons.value == Truth::False) return Result<Truth>::make_ok(Truth::Unknown);
  if (const auto single = bivariate_single_var_nonzero(assumptions, var, limits)) {
    if (!single->ok) return err_as<Truth>(*single);
    if (want_zero)
      return Result<Truth>::make_ok(single->value == Truth::True ? Truth::False
                                          : (single->value == Truth::False ? Truth::True
                                                                           : Truth::Unknown));
    return *single;
  }
  Evidence ev;
  const bool other_nonzero =
      var == BiVariable::First ? assumptions.second_nonzero : assumptions.first_nonzero;
  const bool var_nonzero =
      var == BiVariable::First ? assumptions.first_nonzero : assumptions.second_nonzero;
  if (var_nonzero) ev.nonzero_forced = true;
  const bool var_real = var == BiVariable::First ? assumptions.first_real : assumptions.second_real;
  const bool other_real =
      var == BiVariable::First ? assumptions.second_real : assumptions.first_real;
  for (const BiPoly& rel : assumptions.relations) {
    if (bipoly_is_zero(rel)) continue;
    scan_relation_evidence(rel, var, other_nonzero, var_real, other_real, ev);
  }
  if (ev.zero_forced && ev.nonzero_forced)
    return Result<Truth>::make_ok(Truth::Unknown);  // conflicting evidence: undecided here
  if (want_zero)
    return Result<Truth>::make_ok(
        ev.zero_forced ? Truth::True : (ev.nonzero_forced ? Truth::False : Truth::Unknown));
  return Result<Truth>::make_ok(
      ev.nonzero_forced ? Truth::True : (ev.zero_forced ? Truth::False : Truth::Unknown));
}
}  // namespace

Result<Truth> implies_zero(const BivariateAssumptions& assumptions, BiVariable var,
                           const Limits& limits) {
  return bivariate_evidence_query(assumptions, var, limits, true);
}

Result<Truth> implies_nonzero(const BivariateAssumptions& assumptions, BiVariable var,
                              const Limits& limits) {
  return bivariate_evidence_query(assumptions, var, limits, false);
}

}  // namespace symmath::algebraic
