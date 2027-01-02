// Phase D: polynomial kernel over a field K (coefficients are
// symmath::algebraic::Element) and partial factorisation over K[x].
//
// divrem / gcd / xgcd are the Euclidean algorithm over the Phase A field
// arithmetic only — no second field implementation. `factor` is honest
// by construction: square-free decomposition (Yun) plus recovery of
// linear factors (roots in K, found by an exact coefficient system over
// Q solved by resultant elimination and verified by evaluation). A
// square-free component that does not split into linears is returned as
// a residual factor with proven_irreducible == false and status
// Partial; `Complete` is claimed only when every component split
// entirely into linear factors and the exact reconstruction was
// verified. Trager's full algorithm is out of scope.
#include "algebra/algebraic_internal.hpp"
#include "algebra/algebraic_kpoly_kernel.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {
using namespace symmath::algebraic::kpoly_detail;



// Validate and trim an input polynomial: every coefficient must belong
// to a valid field, and all coefficients must share that field.



Result<KPoly> k_neg(const KPoly& a);  // defined below, used by k_sub
Result<KPoly> k_sub(const KPoly& a, const KPoly& b) {
  if (b.empty()) return Result<KPoly>::make_ok(a);
  if (a.empty()) {
    const auto n = k_neg(b);
    if (!n.ok) return n;
    return n;
  }
  KPoly out(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (i >= b.size()) {
      out[i] = a[i];
    } else if (i >= a.size()) {
      const auto n = neg(b[i]);
      if (!n.ok) return Result<KPoly>::make_err(n.error.code, n.error.message);
      out[i] = n.value;
    } else {
      const auto s = sub(a[i], b[i]);
      if (!s.ok) return Result<KPoly>::make_err(s.error.code, s.error.message);
      out[i] = s.value;
    }
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}
Result<KPoly> k_neg(const KPoly& a) {
  KPoly out = a;
  for (Element& c : out) {
    const auto n = neg(c);
    if (!n.ok) return Result<KPoly>::make_err(n.error.code, n.error.message);
    c = n.value;
  }
  return Result<KPoly>::make_ok(std::move(out));
}
Result<KPoly> k_pow(const KPoly& a, std::uint32_t exponent) {
  if (a.empty()) return Result<KPoly>::make_ok(exponent == 0 ? KPoly{} : KPoly{});
  const auto one_r = one(a[0].field());
  if (!one_r.ok) return Result<KPoly>::make_err(one_r.error.code, one_r.error.message);
  KPoly result{KPoly{one_r.value}.front()};
  for (std::uint32_t i = 0; i < exponent; ++i) {
    const auto p = k_mul(result, a);
    if (!p.ok) return p;
    result = p.value;
  }
  return Result<KPoly>::make_ok(std::move(result));
}
Result<KPoly> k_monic(const KPoly& a) {
  if (a.empty())
    return Result<KPoly>::make_err(ErrorCode::InvalidPolynomial, "monic of the zero polynomial");
  const auto inv_lc = inv(a.back());
  if (!inv_lc.ok) return Result<KPoly>::make_err(inv_lc.error.code, inv_lc.error.message);
  return k_scale_elem(a, inv_lc.value);
}

// ------------------------------------------------------- square-free (Yun)
// Input: monic, degree >= 1. Output: (monic square-free component,
// multiplicity) pairs in Yun order (multiplicity ascending).

// ------------------------------------------------- rational roots over Q --
// All rational roots of a QPoly, by complete square-free factorisation
// over Q (detail::factor_squarefree_int) with a bounded divisor
// enumeration as fallback when the proof engine refuses.
std::vector<Integer> integer_divisors_bounded(const Integer& n_abs) {
  std::vector<Integer> divisors{Integer{1}};
  if (n_abs == Integer{1}) return divisors;
  divisors.push_back(n_abs);
  const Integer limit = Integer{1}.pow(22);
  for (Integer d{2}; d * d <= n_abs && d <= limit; d = d + Integer{1}) {
    if ((n_abs % d).is_zero()) {
      divisors.push_back(d);
      const Integer other = n_abs / d;
      if (other != d) divisors.push_back(other);
    }
  }
  return divisors;
}
std::vector<Rational> rational_roots_divisor_fallback(const ZPoly& zp) {
  std::vector<Rational> roots;
  std::size_t shift = 0;
  while (shift < zp.size() && zp[shift].is_zero()) ++shift;
  if (shift > 0) roots.push_back(Rational{});
  if (shift >= zp.size()) return roots;
  const ZPoly shifted(zp.begin() + static_cast<std::ptrdiff_t>(shift), zp.end());
  if (shifted.size() < 2) return roots;
  const QPoly pq = detail::qpoly_from_integer(zp);
  for (const Integer& d1 : integer_divisors_bounded(shifted.front().abs()))
    for (const Integer& d2 : integer_divisors_bounded(shifted.back().abs())) {
      for (const Integer& num : {d1, -d1}) {
        const Rational cand{num, d2};
        if (detail::p_eval(pq, cand).is_zero() &&
            std::find(roots.begin(), roots.end(), cand) == roots.end())
          roots.push_back(cand);
      }
    }
  return roots;
}
std::vector<Rational> rational_roots(const QPoly& p_in, const Limits& limits) {
  QPoly p = p_in;
  detail::trim(p);
  std::vector<Rational> roots;
  if (detail::degree_of_poly(p) < 1) return roots;
  for (const auto& [sq, mult] : detail::squarefree_decomp(p)) {
    (void)mult;
    if (detail::degree_of_poly(sq) < 1) continue;
    const ZPoly zp = detail::z_from_rational(sq);
    detail::WorkGuard guard{limits};
    const auto facs = detail::factor_squarefree_int(zp, limits, &guard);
    if (facs) {
      for (const ZPoly& factor : *facs) {
        if (factor.size() == 2 && !factor[1].is_zero()) {
          const Rational root{-factor[0], factor[1]};
          if (std::find(roots.begin(), roots.end(), root) == roots.end()) roots.push_back(root);
        }
      }
    } else {
      for (const Rational& root : rational_roots_divisor_fallback(zp))
        if (std::find(roots.begin(), roots.end(), root) == roots.end()) roots.push_back(root);
    }
  }
  std::sort(roots.begin(), roots.end());
  roots.erase(std::unique(roots.begin(), roots.end()), roots.end());
  return roots;
}

// ------------------------------------------- multivariate polys over Q --
// Coefficient system for "alpha in K is a root of f": alpha = sum u_i
// theta^i, equations E_k(u) = coefficient of theta^k in f(alpha) (reduced
// mod the field modulus). Solved by resultant elimination over Q; every
// candidate is verified by exact evaluation in K before being trusted.

MultiPoly mp_sub(const MultiPoly& a, const MultiPoly& b) { return mp_add(a, mp_scale(b, Rational{-1})); }
// Coefficients of p as a polynomial in variable v: coeff[k] is a poly in
// the remaining variables (v-exponent forced to 0).
bool qpoly_is_zero(const QPoly& p) {
  for (const Rational& c : p)
    if (!c.is_zero()) return false;
  return true;
}
// Substitute all variables except v (assignment holds every other var).

// Convert a coefficient poly to a QPoly in a single variable `var`
// (-1: constant). False when another variable occurs.
// Exact univariate polynomial division, or nullopt when the remainder
// is non-zero (Bareiss divisions are exact by construction).
// Bareiss fraction-free determinant over Q[w] (univariate polynomials,
// where exact division is ordinary long division). Handles Sylvester
// matrices far larger than the permutation-expansion cap.
// Resultant of A and B with respect to variable v (Sylvester determinant
// over the multivariate ring in the remaining variables). Sign is
// irrelevant: only vanishing matters. When the coefficients depend on
// at most one remaining variable, the determinant is computed by
// Bareiss over Q[w]; otherwise by permutation expansion (BudgetExceeded
// when the Sylvester matrix is too large, so the caller reports no
// certified roots and factor stays Partial).
Result<MultiPoly> resultant_in(const MultiPoly& A, const MultiPoly& B, int v, int d,
                               const Limits& limits) {
  (void)limits;
  const int da = mp_degree_in(A, v);
  const int db = mp_degree_in(B, v);
  if (da < 1 || db < 1 || mp_is_zero(A) || mp_is_zero(B))
    return Result<MultiPoly>::make_err(ErrorCode::InvalidPolynomial, "resultant needs degree >= 1");
  const auto ca = mp_coeffs_in(A, v);
  const auto cb = mp_coeffs_in(B, v);
  // Univariate path: coefficients live in at most one other variable.
  int other_var = -1;
  bool univariate = true;
  for (const MultiPoly* cp : {&A, &B}) {
    for (const auto& [exp, c] : *cp) {
      (void)c;
      for (std::size_t i = 0; i < exp.size(); ++i) {
        if (exp[i] == 0 || static_cast<int>(i) == v) continue;
        if (other_var < 0) other_var = static_cast<int>(i);
        else if (other_var != static_cast<int>(i)) univariate = false;
      }
    }
  }
  if (univariate) {
    std::vector<QPoly> ca_q, cb_q;
    bool ok = true;
    for (const MultiPoly& c : ca) { QPoly q; if (!coeff_to_qpoly(c, other_var, q)) ok = false; ca_q.push_back(std::move(q)); }
    for (const MultiPoly& c : cb) { QPoly q; if (!coeff_to_qpoly(c, other_var, q)) ok = false; cb_q.push_back(std::move(q)); }
    if (ok) {
      const int n = da + db;
      std::vector<std::vector<QPoly>> mat(static_cast<std::size_t>(n),
                                          std::vector<QPoly>(static_cast<std::size_t>(n)));
      const auto place = [&](std::size_t row, std::size_t offset, const std::vector<QPoly>& coeffs) {
        for (std::size_t t = 0; t < coeffs.size(); ++t) mat[row][offset + t] = coeffs[coeffs.size() - 1 - t];
      };
      for (int i = 0; i < db; ++i) place(static_cast<std::size_t>(i), static_cast<std::size_t>(db - 1 - i), ca_q);
      for (int i = 0; i < da; ++i) place(static_cast<std::size_t>(db + i), static_cast<std::size_t>(da - 1 - i), cb_q);
      const auto det = det_bareiss_qpoly(std::move(mat));
      if (!det.ok) return Result<MultiPoly>::make_err(det.error.code, det.error.message);
      MultiPoly out;
      if (other_var < 0) {
        if (!det.value.empty()) out[std::vector<int>(static_cast<std::size_t>(d), 0)] = det.value[0];
      } else {
        for (std::size_t k = 0; k < det.value.size(); ++k) {
          if (det.value[k].is_zero()) continue;
          std::vector<int> exp(static_cast<std::size_t>(d), 0);
          exp[static_cast<std::size_t>(other_var)] = static_cast<int>(k);
          out[exp] = det.value[k];
        }
      }
      return Result<MultiPoly>::make_ok(std::move(out));
    }
  }
  const int n = da + db;
  if (n > 9)
    return Result<MultiPoly>::make_err(ErrorCode::BudgetExceeded, "resultant Sylvester matrix too large");
  std::vector<std::vector<MultiPoly>> mat(static_cast<std::size_t>(n),
                                          std::vector<MultiPoly>(static_cast<std::size_t>(n)));
  const auto place_desc = [&](std::size_t row, std::size_t offset, const std::vector<MultiPoly>& coeffs) {
    // coeffs[0] is the constant term; place coeffs[deg] first.
    for (std::size_t t = 0; t < coeffs.size(); ++t)
      mat[row][offset + t] = coeffs[coeffs.size() - 1 - t];
  };
  for (int i = 0; i < db; ++i) place_desc(static_cast<std::size_t>(i), static_cast<std::size_t>(db - 1 - i), ca);
  for (int i = 0; i < da; ++i) place_desc(static_cast<std::size_t>(db + i), static_cast<std::size_t>(da - 1 - i), cb);
  MultiPoly determinant;
  std::vector<int> perm(static_cast<std::size_t>(n));
  std::iota(perm.begin(), perm.end(), 0);
  do {
    MultiPoly term;
    bool first = true;
    bool zero_term = false;
    for (int i = 0; i < n; ++i) {
      const MultiPoly& entry = mat[static_cast<std::size_t>(i)][static_cast<std::size_t>(perm[static_cast<std::size_t>(i)])];
      if (mp_is_zero(entry)) {
        zero_term = true;
        break;
      }
      if (first) {
        term = entry;
        first = false;
      } else {
        term = mp_mul(term, entry);
      }
    }
    if (zero_term) continue;
    int inversions = 0;
    for (int i = 0; i < n; ++i)
      for (int j = i + 1; j < n; ++j)
        if (perm[static_cast<std::size_t>(i)] > perm[static_cast<std::size_t>(j)]) ++inversions;
    determinant = (inversions % 2 == 0) ? mp_add(determinant, term) : mp_sub(determinant, term);
  } while (std::next_permutation(perm.begin(), perm.end()));
  (void)d;
  return Result<MultiPoly>::make_ok(std::move(determinant));
}

struct SolveOutcome {
  bool failed = false;
  std::vector<std::vector<std::optional<Rational>>> solutions;
};
SolveOutcome solve_system(std::vector<MultiPoly> eqs, const std::vector<int>& vars, int d,
                          const Limits& limits) {
  std::vector<MultiPoly> filtered;
  for (const MultiPoly& e : eqs)
    if (!mp_is_zero(e)) filtered.push_back(e);
  eqs = std::move(filtered);
  if (eqs.empty()) {
    if (vars.empty())
      return SolveOutcome{false, {std::vector<std::optional<Rational>>(static_cast<std::size_t>(d))}};
    return SolveOutcome{true, {}};  // unconstrained: not a certifiable finite set
  }
  if (vars.empty()) return SolveOutcome{false, {}};
  if (vars.size() == 1) {
    const int v = vars[0];
    const std::vector<std::optional<Rational>> none(static_cast<std::size_t>(d));
    const QPoly qp = mp_substitute_except(eqs[0], none, v);
    SolveOutcome out;
    for (const Rational& root : rational_roots(qp, limits)) {
      std::vector<std::optional<Rational>> sol(static_cast<std::size_t>(d));
      sol[static_cast<std::size_t>(v)] = root;
      out.solutions.push_back(std::move(sol));
    }
    return out;
  }
  const int v = vars.back();
  std::vector<int> remaining(vars.begin(), vars.end() - 1);
  std::vector<std::size_t> involving, non_involving;
  for (std::size_t i = 0; i < eqs.size(); ++i)
    (mp_degree_in(eqs[i], v) >= 1 ? involving : non_involving).push_back(i);
  if (involving.empty()) {
    SolveOutcome sub = solve_system(eqs, remaining, d, limits);
    if (sub.failed) return sub;
    for (auto& sol : sub.solutions) sol[static_cast<std::size_t>(v)] = Rational{0};
    return sub;
  }
  if (involving.size() == 1) {
    std::vector<MultiPoly> others;
    for (std::size_t i : non_involving) others.push_back(eqs[i]);
    SolveOutcome sub = solve_system(std::move(others), remaining, d, limits);
    if (sub.failed) return sub;
    SolveOutcome out;
    for (const auto& sol : sub.solutions) {
      const QPoly qp = mp_substitute_except(eqs[involving[0]], sol, v);
      std::vector<Rational> candidates;
      if (qpoly_is_zero(qp)) {
        candidates = {Rational{0}};
      } else {
        candidates = rational_roots(qp, limits);
      }
      for (const Rational& cand : candidates) {
        std::vector<std::optional<Rational>> full = sol;
        full[static_cast<std::size_t>(v)] = cand;
        if (assignment_satisfies(eqs, full, d)) out.solutions.push_back(std::move(full));
      }
    }
    return out;
  }
  // Eliminate v: resultants of every pair involving v, plus equations
  // not involving v, form a system in the remaining variables.
  std::vector<MultiPoly> reduced;
  for (std::size_t i : non_involving) reduced.push_back(eqs[i]);
  for (std::size_t a = 0; a < involving.size(); ++a)
    for (std::size_t b = a + 1; b < involving.size(); ++b) {
      const auto res = resultant_in(eqs[involving[a]], eqs[involving[b]], v, d, limits);
      if (!res.ok) return SolveOutcome{true, {}};
      if (!mp_is_zero(res.value)) reduced.push_back(res.value);
    }
  if (reduced.empty()) return SolveOutcome{true, {}};
  SolveOutcome sub = solve_system(std::move(reduced), remaining, d, limits);
  if (sub.failed) return sub;
  SolveOutcome out;
  for (const auto& sol : sub.solutions) {
    std::vector<Rational> candidates;
    bool found = false;
    for (std::size_t idx : involving) {
      const QPoly qp = mp_substitute_except(eqs[idx], sol, v);
      if (qpoly_is_zero(qp)) continue;
      candidates = rational_roots(qp, limits);
      found = true;
      break;
    }
    if (!found) candidates = {Rational{0}};  // every equation in v vanished
    for (const Rational& cand : candidates) {
      std::vector<std::optional<Rational>> full = sol;
      full[static_cast<std::size_t>(v)] = cand;
      if (assignment_satisfies(eqs, full, d)) out.solutions.push_back(std::move(full));
    }
  }
  return out;
}

// Element of K as coefficients (in theta) whose entries are MultiPolys
// in the unknown coefficients u_i.

// Roots of monic `f` in K, verified by exact evaluation. Empty when the
// coefficient system has no (certified) solution — never an error for
// "no root found".
Result<std::vector<Element>> find_k_roots(const KPoly& f, const Field& field,
                                          const Limits& limits) {
  const int d = static_cast<int>(field.degree());
  const QPoly& modulus = field.modulus();
  ThetaElem alpha(static_cast<std::size_t>(d));
  for (int i = 0; i < d; ++i) {
    std::vector<int> exp(static_cast<std::size_t>(d), 0);
    exp[static_cast<std::size_t>(i)] = 1;
    alpha[static_cast<std::size_t>(i)] = MultiPoly{{exp, Rational{1}}};
  }
  ThetaElem cur = theta_zero_elem(d);
  cur[0] = MultiPoly{{std::vector<int>(static_cast<std::size_t>(d), 0), Rational{1}}};
  ThetaElem result = theta_zero_elem(d);
  for (const Element& coeff : f) {
    const ThetaElem term = theta_scale_const(cur, coeff.coefficients(), modulus);
    for (std::size_t k = 0; k < result.size(); ++k) result[k] = mp_add(result[k], term[k]);
    cur = theta_mul_elem(cur, alpha, modulus);
  }
  std::vector<int> vars(static_cast<std::size_t>(d));
  std::iota(vars.begin(), vars.end(), 0);
  const SolveOutcome outcome = solve_system(result, vars, d, limits);
  std::vector<Element> roots;
  if (outcome.failed) return Result<std::vector<Element>>::make_ok(std::move(roots));
  for (const auto& sol : outcome.solutions) {
    QPoly coeffs;
    bool complete = true;
    for (const auto& entry : sol) {
      if (!entry) {
        complete = false;
        break;
      }
      coeffs.push_back(*entry);
    }
    if (!complete) continue;
    detail::trim(coeffs);
    const auto elem = from_coefficients(field, coeffs);
    if (!elem.ok) return Result<std::vector<Element>>::make_err(elem.error.code, elem.error.message);
    const auto ev = k_eval(f, elem.value);
    if (!ev.ok) return Result<std::vector<Element>>::make_err(ev.error.code, ev.error.message);
    if (ev.value.is_zero() &&
        std::find_if(roots.begin(), roots.end(),
                     [&](const Element& r) { return r.coefficients() == elem.value.coefficients(); }) == roots.end())
      roots.push_back(elem.value);
  }
  return Result<std::vector<Element>>::make_ok(std::move(roots));
}

// Extract linear factors from one square-free monic component.
// `fully` is true only when the component became 1 after dividing out
// linears; otherwise a residual factor (proven_irreducible == false)
// is appended and `fully` stays false.
Result<std::vector<Factor>> extract_from_squarefree(const KPoly& sq, std::uint32_t mult,
                                                    const Field& field, const Limits& limits,
                                                    bool& fully) {
  fully = false;
  std::vector<Factor> out;
  const auto one_r = one(field);
  if (!one_r.ok) return Result<std::vector<Factor>>::make_err(one_r.error.code, one_r.error.message);
  KPoly residual = sq;
  if (k_degree(residual) == 1) {
    const auto root = div(neg(residual[0]).value, residual[1]);
    if (!root.ok) return Result<std::vector<Factor>>::make_err(root.error.code, root.error.message);
    const auto neg_root = neg(root.value);
    if (!neg_root.ok) return Result<std::vector<Factor>>::make_err(neg_root.error.code, neg_root.error.message);
    out.push_back(Factor{KPoly{neg_root.value, one_r.value}, mult, true});
    fully = true;
    return Result<std::vector<Factor>>::make_ok(std::move(out));
  }
  int guard = 0;
  while (k_degree(residual) >= 2 && guard++ <= k_degree(sq) + 2) {
    const auto roots = find_k_roots(residual, field, limits);
    if (!roots.ok) return Result<std::vector<Factor>>::make_err(roots.error.code, roots.error.message);
    bool progress = false;
    for (const Element& root : roots.value) {
      const auto neg_root = neg(root);
      if (!neg_root.ok) continue;
      const KPoly linear{neg_root.value, one_r.value};
      const auto dr = divrem(residual, linear, limits);
      if (!dr.ok || !dr.value.remainder.empty()) continue;
      out.push_back(Factor{linear, mult, true});
      residual = dr.value.quotient;
      progress = true;
      break;
    }
    if (!progress) break;
  }
  if (k_degree(residual) == 1) {
    const auto root = div(neg(residual[0]).value, residual[1]);
    if (!root.ok) return Result<std::vector<Factor>>::make_err(root.error.code, root.error.message);
    const auto neg_root = neg(root.value);
    if (!neg_root.ok) return Result<std::vector<Factor>>::make_err(neg_root.error.code, neg_root.error.message);
    out.push_back(Factor{KPoly{neg_root.value, one_r.value}, mult, true});
    fully = true;
    return Result<std::vector<Factor>>::make_ok(std::move(out));
  }
  if (residual.empty() || (residual.size() == 1 && residual[0].coefficients() == QPoly{Rational{1}})) {
    fully = true;
    return Result<std::vector<Factor>>::make_ok(std::move(out));
  }
  out.push_back(Factor{residual, mult, false});
  return Result<std::vector<Factor>>::make_ok(std::move(out));
}

}  // namespace

Result<DivRem> divrem(const KPoly& a, const KPoly& b, const Limits& limits) {
  const auto na = normalize_poly(a);
  if (!na.ok) return Result<DivRem>::make_err(na.error.code, na.error.message);
  const auto nb = normalize_poly(b);
  if (!nb.ok) return Result<DivRem>::make_err(nb.error.code, nb.error.message);
  if (nb.value.first.empty())
    return Result<DivRem>::make_err(ErrorCode::DivisionByZero, "divrem by the zero polynomial");
  if (!degree_within(na.value.first, limits) || !degree_within(nb.value.first, limits))
    return Result<DivRem>::make_err(ErrorCode::BudgetExceeded, "divrem degree exceeds max_degree");
  if (na.value.second && nb.value.second && !fields_equal(*na.value.second, *nb.value.second))
    return Result<DivRem>::make_err(ErrorCode::DomainMismatch, "divrem operands in different fields");
  if (na.value.first.empty()) return Result<DivRem>::make_ok(DivRem{KPoly{}, KPoly{}});
  if (k_degree(na.value.first) < k_degree(nb.value.first))
    return Result<DivRem>::make_ok(DivRem{KPoly{}, na.value.first});
  const Field& field = na.value.second ? *na.value.second : *nb.value.second;
  const auto inv_lc = inv(nb.value.first.back());
  if (!inv_lc.ok) return Result<DivRem>::make_err(inv_lc.error.code, inv_lc.error.message);
  const auto zero_r = zero(field);
  if (!zero_r.ok) return Result<DivRem>::make_err(zero_r.error.code, zero_r.error.message);
  KPoly quotient(static_cast<std::size_t>(k_degree(na.value.first) - k_degree(nb.value.first) + 1),
                 zero_r.value);
  KPoly remainder = na.value.first;
  const KPoly& divisor = nb.value.first;
  while (!remainder.empty() && k_degree(remainder) >= k_degree(divisor)) {
    const std::size_t k = static_cast<std::size_t>(k_degree(remainder) - k_degree(divisor));
    const auto coeff = mul(remainder.back(), inv_lc.value);
    if (!coeff.ok) return Result<DivRem>::make_err(coeff.error.code, coeff.error.message);
    quotient[k] = coeff.value;
    KPoly term(divisor.size() + k, zero_r.value);
    for (std::size_t j = 0; j < divisor.size(); ++j) {
      const auto p = mul(coeff.value, divisor[j]);
      if (!p.ok) return Result<DivRem>::make_err(p.error.code, p.error.message);
      term[k + j] = p.value;
    }
    const auto next = k_sub(remainder, term);
    if (!next.ok) return Result<DivRem>::make_err(next.error.code, next.error.message);
    remainder = next.value;
  }
  trim_k(quotient);
  trim_k(remainder);
  return Result<DivRem>::make_ok(DivRem{std::move(quotient), std::move(remainder)});
}

Result<KPoly> gcd(const KPoly& a, const KPoly& b, const Limits& limits) {
  const auto na = normalize_poly(a);
  if (!na.ok) return Result<KPoly>::make_err(na.error.code, na.error.message);
  const auto nb = normalize_poly(b);
  if (!nb.ok) return Result<KPoly>::make_err(nb.error.code, nb.error.message);
  if (na.value.first.empty() && nb.value.first.empty())
    return Result<KPoly>::make_err(ErrorCode::InvalidPolynomial, "gcd(0, 0) is undefined");
  if (!degree_within(na.value.first, limits) || !degree_within(nb.value.first, limits))
    return Result<KPoly>::make_err(ErrorCode::BudgetExceeded, "gcd degree exceeds max_degree");
  if (na.value.second && nb.value.second && !fields_equal(*na.value.second, *nb.value.second))
    return Result<KPoly>::make_err(ErrorCode::DomainMismatch, "gcd operands in different fields");
  if (na.value.first.empty()) return k_monic(nb.value.first);
  if (nb.value.first.empty()) return k_monic(na.value.first);
  KPoly x = na.value.first;
  KPoly y = nb.value.first;
  while (!y.empty()) {
    const auto dr = divrem(x, y, limits);
    if (!dr.ok) return Result<KPoly>::make_err(dr.error.code, dr.error.message);
    x = y;
    y = dr.value.remainder;
  }
  return k_monic(x);
}

Result<Xgcd> xgcd(const KPoly& a, const KPoly& b, const Limits& limits) {
  const auto na = normalize_poly(a);
  if (!na.ok) return Result<Xgcd>::make_err(na.error.code, na.error.message);
  const auto nb = normalize_poly(b);
  if (!nb.ok) return Result<Xgcd>::make_err(nb.error.code, nb.error.message);
  if (na.value.first.empty() && nb.value.first.empty())
    return Result<Xgcd>::make_err(ErrorCode::InvalidPolynomial, "xgcd(0, 0) is undefined");
  if (!degree_within(na.value.first, limits) || !degree_within(nb.value.first, limits))
    return Result<Xgcd>::make_err(ErrorCode::BudgetExceeded, "xgcd degree exceeds max_degree");
  if (na.value.second && nb.value.second && !fields_equal(*na.value.second, *nb.value.second))
    return Result<Xgcd>::make_err(ErrorCode::DomainMismatch, "xgcd operands in different fields");
  const Field& field = na.value.second ? *na.value.second : *nb.value.second;
  const auto zero_r = zero(field);
  const auto one_r = one(field);
  if (!zero_r.ok || !one_r.ok)
    return Result<Xgcd>::make_err(ErrorCode::InvalidPolynomial, "invalid field");
  if (na.value.first.empty()) {
    const auto g = k_monic(nb.value.first);
    if (!g.ok) return Result<Xgcd>::make_err(g.error.code, g.error.message);
    const auto inv_lc = inv(nb.value.first.back());
    if (!inv_lc.ok) return Result<Xgcd>::make_err(inv_lc.error.code, inv_lc.error.message);
    return Result<Xgcd>::make_ok(Xgcd{g.value, KPoly{}, KPoly{inv_lc.value}});
  }
  if (nb.value.first.empty()) {
    const auto g = k_monic(na.value.first);
    if (!g.ok) return Result<Xgcd>::make_err(g.error.code, g.error.message);
    const auto inv_lc = inv(na.value.first.back());
    if (!inv_lc.ok) return Result<Xgcd>::make_err(inv_lc.error.code, inv_lc.error.message);
    return Result<Xgcd>::make_ok(Xgcd{g.value, KPoly{inv_lc.value}, KPoly{}});
  }
  KPoly r0 = na.value.first, r1 = nb.value.first;
  KPoly s0{KPoly{one_r.value}.front()}, s1{KPoly{zero_r.value}.front()};
  KPoly t0{KPoly{zero_r.value}.front()}, t1{KPoly{one_r.value}.front()};
  while (!r1.empty()) {
    const auto dr = divrem(r0, r1, limits);
    if (!dr.ok) return Result<Xgcd>::make_err(dr.error.code, dr.error.message);
    const auto qs1 = k_mul(dr.value.quotient, s1);
    if (!qs1.ok) return Result<Xgcd>::make_err(qs1.error.code, qs1.error.message);
    const auto s_next = k_sub(s0, qs1.value);
    if (!s_next.ok) return Result<Xgcd>::make_err(s_next.error.code, s_next.error.message);
    const auto qt1 = k_mul(dr.value.quotient, t1);
    if (!qt1.ok) return Result<Xgcd>::make_err(qt1.error.code, qt1.error.message);
    const auto t_next = k_sub(t0, qt1.value);
    if (!t_next.ok) return Result<Xgcd>::make_err(t_next.error.code, t_next.error.message);
    r0 = r1;
    r1 = dr.value.remainder;
    s0 = s1;
    s1 = s_next.value;
    t0 = t1;
    t1 = t_next.value;
  }
  const auto inv_lc = inv(r0.back());
  if (!inv_lc.ok) return Result<Xgcd>::make_err(inv_lc.error.code, inv_lc.error.message);
  const auto g = k_scale_elem(r0, inv_lc.value);
  const auto s = k_scale_elem(s0, inv_lc.value);
  const auto t = k_scale_elem(t0, inv_lc.value);
  if (!g.ok || !s.ok || !t.ok) {
    const auto& bad = !g.ok ? g : !s.ok ? s : t;
    return Result<Xgcd>::make_err(bad.error.code, bad.error.message);
  }
  return Result<Xgcd>::make_ok(Xgcd{g.value, s.value, t.value});
}

Result<Factorization> factor(const KPoly& a, const Limits& limits) {
  const auto norm = normalize_poly(a);
  if (!norm.ok) return Result<Factorization>::make_err(norm.error.code, norm.error.message);
  if (norm.value.first.empty())
    return Result<Factorization>::make_err(ErrorCode::InvalidPolynomial, "factor of the zero polynomial");
  if (!degree_within(norm.value.first, limits))
    return Result<Factorization>::make_err(ErrorCode::BudgetExceeded, "factor degree exceeds max_degree");
  if (!norm.value.second)
    return Result<Factorization>::make_err(ErrorCode::InvalidPolynomial, "factor: no field");
  const Field& field = *norm.value.second;
  if (k_degree(norm.value.first) == 0)
    return Result<Factorization>::make_ok(Factorization{norm.value.first[0], {}, FactorStatus::Complete});
  const Element unit = norm.value.first.back();
  const auto inv_unit = inv(unit);
  if (!inv_unit.ok) return Result<Factorization>::make_err(inv_unit.error.code, inv_unit.error.message);
  const auto monic = k_scale_elem(norm.value.first, inv_unit.value);
  if (!monic.ok) return Result<Factorization>::make_err(monic.error.code, monic.error.message);
  const auto decomp = squarefree_decomp_k(monic.value, limits);
  if (!decomp.ok) return Result<Factorization>::make_err(decomp.error.code, decomp.error.message);
  std::vector<Factor> factors;
  bool all_fully = true;
  for (const auto& [sq, mult] : decomp.value) {
    bool fully = false;
    const auto extracted = extract_from_squarefree(sq, mult, field, limits, fully);
    if (!extracted.ok) return Result<Factorization>::make_err(extracted.error.code, extracted.error.message);
    if (!fully) all_fully = false;
    factors.insert(factors.end(), extracted.value.begin(), extracted.value.end());
  }
  // Exact reconstruction check before publishing anything.
  KPoly recon{KPoly{unit}.front()};
  for (const Factor& f : factors) {
    const auto pw = k_pow(f.poly, f.multiplicity);
    if (!pw.ok) return Result<Factorization>::make_err(pw.error.code, pw.error.message);
    const auto next = k_mul(recon, pw.value);
    if (!next.ok) return Result<Factorization>::make_err(next.error.code, next.error.message);
    recon = next.value;
  }
  if (!k_poly_equal(recon, norm.value.first))
    return Result<Factorization>::make_err(ErrorCode::InternalInvariant,
                                           "factor reconstruction does not match input");
  return Result<Factorization>::make_ok(
      Factorization{unit, std::move(factors), all_fully ? FactorStatus::Complete : FactorStatus::Partial});
}

}  // namespace symmath::algebraic
