// Priority 4: complete factorisation over an algebraic extension K = Q(theta)
// by Trager's norm method.
//
// Design (no case tables; everything is computed from the input):
//   * `trager_norm` computes N(f)(x) = Res_theta(m(theta), f(x, theta))
//     in Q[x] by a Bareiss fraction-free determinant of the Sylvester
//     matrix over Q[x]. It does not use `factor` at all: the norm is a
//     resultant, independent of any linear-factor recovery.
//   * `factor_trager` square-free decomposes the (monic) input with the
//     Phase D gcd/divrem kernel, then, for a square-free monic component:
//       1. factor N(component) over Q with the existing proof engine
//          (`detail::factor_squarefree_q`, i.e. `factor_squarefree_int`)
//          and extract factors as gcd(component, g) in K[x] for each
//          irreducible Q-factor g, recursing on the two proper parts;
//       2. if the unshifted norm does not split, retry after the shift
//          x -> x + theta. Inputs with Q coefficients have a norm that is
//          a power of the input itself, so step 1 can never split them;
//          the shift destroys that degeneracy and the norm of the shifted
//          polynomial separates into distinct irreducible factors;
//       3. search for roots in K with an exact resultant-elimination
//          solver (below). A found root yields a linear factor and the
//          recursion continues on the quotient. Absence of a root, when
//          the solver ran exhaustively, proves irreducibility for
//          degree 2 and 3 components (any factorisation of a cubic has
//          a linear factor). For degree >= 4, absence of a root alone
//          does not prove irreducibility, so the component is returned
//          as an unproven residual (honest Partial).
//   * `Complete` is published only when every factor is proven
//     irreducible AND `unit * prod(factor^multiplicity)` is verified
//     exactly against the input. Any doubt (solver budget, norm
//     factorisation proof failure, unsplit degree >= 4 component) keeps
//     the status `Partial` with `proven_irreducible == false` residuals.
//   * Only the single field K is used; no compositum is ever built.
//
// The root solver mirrors the elimination strategy already proven in
// algebraic_kpoly.cpp (resultants of pairs of coefficient equations),
// but is kept local and conservative here: whenever a step would have
// to guess a free variable and the guess fails verification, the solver
// reports failure instead of claiming "no root".
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

// ------------------------------------------------------------ KPoly core ---
bool fields_equal(const Field& a, const Field& b) { return a.modulus() == b.modulus(); }

void trim_k(KPoly& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}
int k_degree(const KPoly& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }
bool elem_equal(const Element& a, const Element& b) {
  return fields_equal(a.field(), b.field()) && a.coefficients() == b.coefficients();
}
bool k_poly_equal(const KPoly& a, const KPoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!elem_equal(a[i], b[i])) return false;
  return true;
}

Result<std::pair<KPoly, std::optional<Field>>> normalize_poly(const KPoly& in) {
  KPoly out = in;
  std::optional<Field> field;
  for (const Element& c : out) {
    if (!c.field().valid())
      return Result<std::pair<KPoly, std::optional<Field>>>::make_err(
          ErrorCode::InvalidPolynomial, "KPoly coefficient has an invalid field");
    if (field && !fields_equal(*field, c.field()))
      return Result<std::pair<KPoly, std::optional<Field>>>::make_err(
          ErrorCode::DomainMismatch, "KPoly coefficients belong to different fields");
    if (!field) field = c.field();
  }
  trim_k(out);
  return Result<std::pair<KPoly, std::optional<Field>>>::make_ok(
      std::make_pair(std::move(out), std::move(field)));
}
bool degree_within(const KPoly& p, const Limits& limits) {
  return static_cast<std::uint32_t>(std::max(k_degree(p), 0)) <= limits.max_degree;
}
Result<Element> e_scale_rat(const Element& e, const Rational& r) {
  if (r.is_zero()) return zero(e.field());
  const auto scalar = from_rational(e.field(), r);
  if (!scalar.ok) return scalar;
  return mul(e, scalar.value);
}
Result<KPoly> k_add(const KPoly& a, const KPoly& b) {
  KPoly out(std::max(a.size(), b.size()));
  for (std::size_t i = 0; i < out.size(); ++i) {
    if (i >= b.size()) {
      out[i] = a[i];
    } else if (i >= a.size()) {
      out[i] = b[i];
    } else {
      const auto s = add(a[i], b[i]);
      if (!s.ok) return Result<KPoly>::make_err(s.error.code, s.error.message);
      out[i] = s.value;
    }
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}
Result<KPoly> k_mul(const KPoly& a, const KPoly& b) {
  if (a.empty() || b.empty()) return Result<KPoly>::make_ok(KPoly{});
  const auto zero_r = zero(a[0].field());
  if (!zero_r.ok) return Result<KPoly>::make_err(zero_r.error.code, zero_r.error.message);
  KPoly out(a.size() + b.size() - 1, zero_r.value);
  for (std::size_t i = 0; i < a.size(); ++i) {
    for (std::size_t j = 0; j < b.size(); ++j) {
      const auto prod = mul(a[i], b[j]);
      if (!prod.ok) return Result<KPoly>::make_err(prod.error.code, prod.error.message);
      const auto s = add(out[i + j], prod.value);
      if (!s.ok) return Result<KPoly>::make_err(s.error.code, s.error.message);
      out[i + j] = s.value;
    }
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}
Result<KPoly> k_scale_elem(const KPoly& a, const Element& scalar) {
  if (a.empty()) return Result<KPoly>::make_ok(KPoly{});
  if (scalar.is_zero()) return Result<KPoly>::make_ok(KPoly{});
  KPoly out = a;
  for (Element& c : out) {
    const auto p = mul(c, scalar);
    if (!p.ok) return Result<KPoly>::make_err(p.error.code, p.error.message);
    c = p.value;
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}
Result<KPoly> k_pow(const KPoly& a, std::uint32_t exponent) {
  if (a.empty()) return Result<KPoly>::make_ok(KPoly{});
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
Result<KPoly> k_deriv(const KPoly& a) {
  if (a.size() <= 1) return Result<KPoly>::make_ok(KPoly{});
  KPoly out(a.size() - 1);
  for (std::size_t i = 1; i < a.size(); ++i) {
    const auto s = e_scale_rat(a[i], Rational{static_cast<long long>(i)});
    if (!s.ok) return Result<KPoly>::make_err(s.error.code, s.error.message);
    out[i - 1] = s.value;
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}
Result<Element> k_eval(const KPoly& a, const Element& x) {
  const auto zero_r = zero(x.field());
  if (!zero_r.ok) return Result<Element>::make_err(zero_r.error.code, zero_r.error.message);
  Element result = zero_r.value;
  for (std::size_t i = a.size(); i-- > 0;) {
    const auto p = mul(result, x);
    if (!p.ok) return p;
    const auto s = add(p.value, a[i]);
    if (!s.ok) return s;
    result = s.value;
  }
  return Result<Element>::make_ok(std::move(result));
}
// f(x + c) by Horner-free power expansion: sum_i coeff_i * (x + c)^i.
Result<KPoly> shift_kpoly(const KPoly& f, const Element& c) {
  if (f.empty()) return Result<KPoly>::make_ok(KPoly{});
  const auto one_r = one(c.field());
  if (!one_r.ok) return Result<KPoly>::make_err(one_r.error.code, one_r.error.message);
  const KPoly lin{c, one_r.value};
  KPoly result;
  KPoly power{one_r.value};
  for (const Element& coeff : f) {
    const auto term = k_scale_elem(power, coeff);
    if (!term.ok) return term;
    const auto next = k_add(result, term.value);
    if (!next.ok) return next;
    result = next.value;
    const auto np = k_mul(power, lin);
    if (!np.ok) return np;
    power = np.value;
  }
  return Result<KPoly>::make_ok(std::move(result));
}
// Yun square-free decomposition of a monic polynomial: (component, mult).
Result<std::vector<std::pair<KPoly, std::uint32_t>>> squarefree_decomp_k(const KPoly& monic,
                                                                          const Limits& limits) {
  using Decomp = std::vector<std::pair<KPoly, std::uint32_t>>;
  const auto deriv = k_deriv(monic);
  if (!deriv.ok) return Result<Decomp>::make_err(deriv.error.code, deriv.error.message);
  if (deriv.value.empty()) return Result<Decomp>::make_ok(Decomp{{monic, 1}});
  const auto g = gcd(monic, deriv.value, limits);
  if (!g.ok) return Result<Decomp>::make_err(g.error.code, g.error.message);
  const auto first = divrem(monic, g.value, limits);
  if (!first.ok || !first.value.remainder.empty())
    return Result<Decomp>::make_err(ErrorCode::InternalInvariant,
                                    "square-free: monic not divisible by gcd(f,f')");
  KPoly w = first.value.quotient;
  KPoly gg = g.value;
  Decomp out;
  std::uint32_t mult = 1;
  while (k_degree(w) >= 1) {
    if (mult > static_cast<std::uint32_t>(k_degree(monic)) + 1)
      return Result<Decomp>::make_err(ErrorCode::InternalInvariant, "square-free descent runaway");
    const auto y = gcd(w, gg, limits);
    if (!y.ok) return Result<Decomp>::make_err(y.error.code, y.error.message);
    const auto zw = divrem(w, y.value, limits);
    if (!zw.ok || !zw.value.remainder.empty())
      return Result<Decomp>::make_err(ErrorCode::InternalInvariant, "square-free: w not divisible by y");
    if (k_degree(zw.value.quotient) >= 1) out.emplace_back(zw.value.quotient, mult);
    const auto gg_next = divrem(gg, y.value, limits);
    if (!gg_next.ok || !gg_next.value.remainder.empty())
      return Result<Decomp>::make_err(ErrorCode::InternalInvariant, "square-free: g not divisible by y");
    gg = gg_next.value.quotient;
    w = y.value;
    ++mult;
  }
  return Result<Decomp>::make_ok(std::move(out));
}

// ------------------------------------------------------- Bareiss over Q[x] --
// Exact division in Q[x] (divisor non-zero, remainder must vanish).
std::optional<QPoly> div_exact_qpoly(const QPoly& a, const QPoly& b) {
  if (b.empty()) return std::nullopt;
  const auto [q, r] = detail::p_divrem(a, b);
  if (!r.empty()) return std::nullopt;
  return q;
}
Result<QPoly> det_bareiss_qpoly(std::vector<std::vector<QPoly>> a) {
  const std::size_t n = a.size();
  if (n == 0) return Result<QPoly>::make_ok(QPoly{Rational{1}});
  if (n == 1) return Result<QPoly>::make_ok(a[0][0]);
  int sign = 1;
  QPoly prev{Rational{1}};
  for (std::size_t k = 0; k + 1 < n; ++k) {
    if (a[k][k].empty()) {
      std::size_t piv = n;
      for (std::size_t r = k + 1; r < n; ++r)
        if (!a[r][k].empty()) { piv = r; break; }
      if (piv == n) return Result<QPoly>::make_ok(QPoly{});
      std::swap(a[piv], a[k]);
      sign = -sign;
    }
    for (std::size_t i = k + 1; i < n; ++i) {
      for (std::size_t j = k + 1; j < n; ++j) {
        const QPoly num = detail::p_sub(detail::p_mul(a[i][j], a[k][k]),
                                        detail::p_mul(a[i][k], a[k][j]));
        const auto divided = div_exact_qpoly(num, prev);
        if (!divided)
          return Result<QPoly>::make_err(ErrorCode::InternalInvariant, "Bareiss division not exact");
        a[i][j] = *divided;
      }
    }
    prev = a[k][k];
  }
  if (sign < 0) return Result<QPoly>::make_ok(detail::p_neg(a[n - 1][n - 1]));
  return Result<QPoly>::make_ok(a[n - 1][n - 1]);
}

// ------------------------------------------------------------- trager_norm ---
// Norm of an already-normalized, non-empty polynomial in its field.
Result<QPoly> norm_of_normalized(const KPoly& p, const Field& field, const Limits& limits) {
  const std::uint32_t n = field.degree();
  const int deg_f = k_degree(p);
  // coeff_x[j] is the QPoly in x of the t^j coefficients over all x^i.
  std::vector<QPoly> coeff_x(static_cast<std::size_t>(n),
                             QPoly(static_cast<std::size_t>(deg_f) + 1));
  for (std::size_t i = 0; i < p.size(); ++i) {
    const QPoly& cs = p[i].coefficients();
    for (std::size_t j = 0; j < cs.size() && j < coeff_x.size(); ++j)
      coeff_x[j][i] = cs[j];
  }
  for (QPoly& q : coeff_x) detail::trim(q);
  int d_t = -1;
  for (std::size_t j = 0; j < coeff_x.size(); ++j)
    if (!coeff_x[j].empty()) d_t = static_cast<int>(j);
  if (d_t < 0)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "norm of the zero polynomial");
  if (d_t == 0) {
    // f has Q coefficients: N(f) = f^n.
    QPoly result{Rational{1}};
    for (std::uint32_t i = 0; i < n; ++i) result = detail::p_mul(result, coeff_x[0]);
    detail::trim(result);
    return Result<QPoly>::make_ok(std::move(result));
  }
  const std::size_t sz = static_cast<std::size_t>(n) + static_cast<std::size_t>(d_t);
  std::vector<std::vector<QPoly>> mat(sz, std::vector<QPoly>(sz));
  const auto place = [&](std::size_t row, std::size_t offset, const std::vector<QPoly>& coeffs) {
    for (std::size_t t = 0; t < coeffs.size(); ++t)
      mat[row][offset + t] = coeffs[coeffs.size() - 1 - t];
  };
  std::vector<QPoly> modulus_q;
  for (const Rational& c : field.modulus()) modulus_q.push_back(c.is_zero() ? QPoly{} : QPoly{c});
  // Sylvester rows shift right with i (first row unshifted), so the
  // determinant is Res_theta(m, F) = prod_i F(x, theta_i), not its
  // negative: reversing the row order would flip the sign.
  for (std::size_t i = 0; i < static_cast<std::size_t>(d_t); ++i)
    place(i, i, modulus_q);
  for (std::size_t i = 0; i < static_cast<std::size_t>(n); ++i)
    place(static_cast<std::size_t>(d_t) + i, i,
          std::vector<QPoly>(coeff_x.begin(),
                             coeff_x.begin() + static_cast<std::ptrdiff_t>(d_t + 1)));
  const auto det = det_bareiss_qpoly(std::move(mat));
  if (!det.ok) return det;
  QPoly result = det.value;
  detail::trim(result);
  if (detail::max_coeff_bits(result) > limits.max_coeff_bits)
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "norm coefficient bits over limit");
  return Result<QPoly>::make_ok(std::move(result));
}

// ------------------------------------------- Q-factorisation of the norm ---
// Distinct monic irreducible factors over Q of a non-constant polynomial.
Result<std::vector<QPoly>> distinct_irreducible_factors_q(const QPoly& p, const Limits& limits) {
  QPoly q = p;
  detail::trim(q);
  if (detail::degree_of_poly(q) < 1) return Result<std::vector<QPoly>>::make_ok({});
  const QPoly sf = detail::p_squarefree_part(q);
  if (detail::degree_of_poly(sf) < 1)
    return Result<std::vector<QPoly>>::make_ok({});
  const auto facs = detail::factor_squarefree_q(sf, limits);
  if (!facs)
    return Result<std::vector<QPoly>>::make_err(
        ErrorCode::UnknownIrreducibility, "norm factorisation proof failed");
  std::vector<QPoly> out;
  for (const QPoly& f : *facs) {
    QPoly monic = detail::p_monic(f);
    detail::trim(monic);
    if (detail::degree_of_poly(monic) >= 1 &&
        std::find(out.begin(), out.end(), monic) == out.end())
      out.push_back(std::move(monic));
  }
  return Result<std::vector<QPoly>>::make_ok(std::move(out));
}
Result<KPoly> lift_qpoly_to_k(const QPoly& g, const Field& field) {
  KPoly out;
  for (const Rational& c : g) {
    const auto e = from_rational(field, c);
    if (!e.ok) return Result<KPoly>::make_err(e.error.code, e.error.message);
    out.push_back(e.value);
  }
  trim_k(out);
  return Result<KPoly>::make_ok(std::move(out));
}

struct NormSplit {
  enum class Kind { Split, NoSplit, Failed } kind = Kind::Failed;
  KPoly first;
  KPoly second;
};
// gcd(p, g) for irreducible Q-factors g of N(p); Split when some gcd is
// a proper non-trivial divisor. Failed means the norm or its Q-
// factorisation could not be certified (caller falls back honestly).
NormSplit try_norm_split(const KPoly& p, const Field& field, const Limits& limits) {
  NormSplit out;
  const auto norm = norm_of_normalized(p, field, limits);
  if (!norm.ok) return out;
  const auto facs = distinct_irreducible_factors_q(norm.value, limits);
  if (!facs.ok) return out;
  for (const QPoly& g : facs.value) {
    const auto lifted = lift_qpoly_to_k(g, field);
    if (!lifted.ok) return out;
    const auto h = gcd(p, lifted.value, limits);
    if (!h.ok) return out;
    const int dh = k_degree(h.value);
    if (dh >= 1 && dh < k_degree(p)) {
      const auto dr = divrem(p, h.value, limits);
      if (!dr.ok || !dr.value.remainder.empty()) return out;
      out.kind = NormSplit::Kind::Split;
      out.first = h.value;
      out.second = dr.value.quotient;
      return out;
    }
  }
  out.kind = NormSplit::Kind::NoSplit;
  return out;
}

// --------------------------------------- rational roots over Q (univariate) --
std::vector<Integer> integer_divisors_bounded(const Integer& n_abs, bool& truncated) {
  truncated = false;
  std::vector<Integer> divisors{Integer{1}};
  if (n_abs == Integer{1}) return divisors;
  divisors.push_back(n_abs);
  const Integer limit = Integer{1}.pow(22);
  Integer d{2};
  for (; d * d <= n_abs && d <= limit; d = d + Integer{1}) {
    if ((n_abs % d).is_zero()) {
      divisors.push_back(d);
      const Integer other = n_abs / d;
      if (other != d) divisors.push_back(other);
    }
  }
  // Loop stopped on the bound while more divisors could remain.
  if (d > limit && d * d <= n_abs) truncated = true;
  return divisors;
}
std::vector<Rational> rational_roots_divisor_fallback(const ZPoly& zp, bool& truncated) {
  truncated = false;
  std::vector<Rational> roots;
  std::size_t shift = 0;
  while (shift < zp.size() && zp[shift].is_zero()) ++shift;
  if (shift > 0) roots.push_back(Rational{});
  if (shift >= zp.size()) return roots;
  const ZPoly shifted(zp.begin() + static_cast<std::ptrdiff_t>(shift), zp.end());
  if (shifted.size() < 2) return roots;
  const QPoly pq = detail::qpoly_from_integer(zp);
  bool t1 = false, t2 = false;
  const std::vector<Integer> d1 = integer_divisors_bounded(shifted.front().abs(), t1);
  const std::vector<Integer> d2 = integer_divisors_bounded(shifted.back().abs(), t2);
  truncated = t1 || t2;
  for (const Integer& a : d1)
    for (const Integer& b : d2) {
      for (const Integer& num : {a, -a}) {
        const Rational cand{num, b};
        if (detail::p_eval(pq, cand).is_zero() &&
            std::find(roots.begin(), roots.end(), cand) == roots.end())
          roots.push_back(cand);
      }
    }
  return roots;
}
// Exhaustive when the proof engine succeeds; `failed` flags a fallback
// whose divisor enumeration may have been truncated.
std::vector<Rational> rational_roots_qpoly(const QPoly& p_in, const Limits& limits, bool& failed) {
  failed = false;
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
      bool truncated = false;
      for (const Rational& root : rational_roots_divisor_fallback(zp, truncated))
        if (std::find(roots.begin(), roots.end(), root) == roots.end()) roots.push_back(root);
      if (truncated) failed = true;
    }
  }
  std::sort(roots.begin(), roots.end());
  roots.erase(std::unique(roots.begin(), roots.end()), roots.end());
  return roots;
}

// --------------------------------------------------- multivariate solver ---
// Polynomials in d rational unknowns (coefficients of a root in K),
// represented sparsely as exponent vector -> Rational.
using MultiPoly = std::map<std::vector<int>, Rational>;
MultiPoly mp_scale(const MultiPoly& p, const Rational& s) {
  if (s.is_zero()) return {};
  MultiPoly out;
  for (const auto& [exp, c] : p) {
    const Rational v = detail::r_mul(c, s);
    if (!v.is_zero()) out[exp] = v;
  }
  return out;
}
MultiPoly mp_add(const MultiPoly& a, const MultiPoly& b) {
  MultiPoly out = a;
  for (const auto& [exp, c] : b) {
    auto it = out.find(exp);
    if (it == out.end()) {
      out[exp] = c;
    } else {
      const Rational v = detail::r_add(it->second, c);
      if (v.is_zero())
        out.erase(it);
      else
        it->second = v;
    }
  }
  return out;
}
MultiPoly mp_mul(const MultiPoly& a, const MultiPoly& b) {
  if (a.empty() || b.empty()) return {};
  MultiPoly out;
  for (const auto& [ea, ca] : a)
    for (const auto& [eb, cb] : b) {
      std::vector<int> e(ea.size());
      for (std::size_t i = 0; i < e.size(); ++i) e[i] = ea[i] + eb[i];
      auto it = out.find(e);
      const Rational v = detail::r_mul(ca, cb);
      if (it == out.end()) {
        out[e] = v;
      } else {
        const Rational s = detail::r_add(it->second, v);
        if (s.is_zero())
          out.erase(it);
        else
          it->second = s;
      }
    }
  return out;
}
bool mp_is_zero(const MultiPoly& p) { return p.empty(); }
int mp_degree_in(const MultiPoly& p, int v) {
  int best = -1;
  for (const auto& [exp, c] : p)
    if (!c.is_zero()) best = std::max(best, exp[static_cast<std::size_t>(v)]);
  return best;
}
std::vector<MultiPoly> mp_coeffs_in(const MultiPoly& p, int v) {
  std::vector<MultiPoly> coeffs(static_cast<std::size_t>(mp_degree_in(p, v)) + 1);
  for (const auto& [exp, c] : p) {
    std::vector<int> e = exp;
    e[static_cast<std::size_t>(v)] = 0;
    coeffs[static_cast<std::size_t>(exp[static_cast<std::size_t>(v)])][e] = c;
  }
  return coeffs;
}
Rational rat_pow(Rational base, int exp) {
  Rational result{1};
  for (int i = 0; i < exp; ++i) result = detail::r_mul(result, base);
  return result;
}
bool qpoly_is_zero(const QPoly& p) {
  for (const Rational& c : p)
    if (!c.is_zero()) return false;
  return true;
}
bool coeff_to_qpoly(const MultiPoly& p, int var, QPoly& out) {
  out.clear();
  for (const auto& [exp, c] : p) {
    for (std::size_t i = 0; i < exp.size(); ++i) {
      if (exp[i] == 0) continue;
      if (static_cast<int>(i) != var) return false;
    }
    if (var < 0) {
      if (!out.empty()) out[0] = detail::r_add(out[0], c);
      else out = QPoly{c};
    } else {
      if (out.size() <= static_cast<std::size_t>(exp[static_cast<std::size_t>(var)]))
        out.resize(static_cast<std::size_t>(exp[static_cast<std::size_t>(var)]) + 1);
      out[static_cast<std::size_t>(exp[static_cast<std::size_t>(var)])] =
          detail::r_add(out[static_cast<std::size_t>(exp[static_cast<std::size_t>(var)])], c);
    }
  }
  detail::trim(out);
  return true;
}
QPoly mp_substitute_except(const MultiPoly& p, const std::vector<std::optional<Rational>>& assign,
                           int v) {
  QPoly result(static_cast<std::size_t>(std::max(mp_degree_in(p, v), 0)) + 1);
  for (const auto& [exp, c] : p) {
    Rational factor{1};
    for (std::size_t i = 0; i < exp.size(); ++i) {
      if (static_cast<int>(i) == v || exp[i] == 0) continue;
      if (!assign[i]) continue;
      factor = detail::r_mul(factor, rat_pow(*assign[i], exp[i]));
    }
    const std::size_t k = static_cast<std::size_t>(exp[static_cast<std::size_t>(v)]);
    result[k] = detail::r_add(result[k], detail::r_mul(c, factor));
  }
  detail::trim(result);
  return result;
}
Rational mp_evaluate(const MultiPoly& p, const std::vector<Rational>& assign) {
  Rational total{};
  for (const auto& [exp, c] : p) {
    Rational factor = c;
    for (std::size_t i = 0; i < exp.size(); ++i) factor = detail::r_mul(factor, rat_pow(assign[i], exp[i]));
    total = detail::r_add(total, factor);
  }
  return total;
}
// Resultant of A and B in variable v; sign is irrelevant (only vanishing).
Result<MultiPoly> resultant_in(const MultiPoly& A, const MultiPoly& B, int v, int d,
                               const Limits& limits) {
  (void)limits;
  const int da = mp_degree_in(A, v);
  const int db = mp_degree_in(B, v);
  if (da < 1 || db < 1 || mp_is_zero(A) || mp_is_zero(B))
    return Result<MultiPoly>::make_err(ErrorCode::InvalidPolynomial, "resultant needs degree >= 1");
  const auto ca = mp_coeffs_in(A, v);
  const auto cb = mp_coeffs_in(B, v);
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
  // Multivariate case: evaluation-interpolation. The resultant in v
  // is a polynomial in the remaining variables whose degree in each
  // variable u is at most the maximum, over permutations of the
  // Sylvester matrix, of the sum of the entry degrees in u (a tight
  // bound: leading coefficients in v are often constant, unlike the
  // textbook da*deg_u(B)+db*deg_u(A) bound). It is therefore uniquely
  // determined by its values on the tensor grid {0..bound_u}. At each
  // grid point the value is the fixed-degree Sylvester determinant
  // (degrees da, db, leading coefficients allowed to vanish), which
  // is exactly the determinant polynomial evaluated at that point.
  std::vector<int> other_vars;
  for (int u = 0; u < d; ++u)
    if (u != v && (mp_degree_in(A, u) >= 0 || mp_degree_in(B, u) >= 0)) other_vars.push_back(u);
  const int sz = da + db;
  std::vector<int> bounds;
  std::size_t grid_size = 1;
  for (int u : other_vars) {
    std::vector<std::vector<int>> degm(static_cast<std::size_t>(sz),
                                       std::vector<int>(static_cast<std::size_t>(sz), -1));
    for (int i = 0; i < db; ++i)
      for (int t = 0; t <= da; ++t) degm[static_cast<std::size_t>(i)][static_cast<std::size_t>(i + t)] =
          mp_degree_in(ca[static_cast<std::size_t>(da - t)], u);
    for (int i = 0; i < da; ++i)
      for (int t = 0; t <= db; ++t)
        degm[static_cast<std::size_t>(db + i)][static_cast<std::size_t>(i + t)] =
            mp_degree_in(cb[static_cast<std::size_t>(db - t)], u);
    int best = 0;
    std::vector<int> perm(static_cast<std::size_t>(sz));
    std::iota(perm.begin(), perm.end(), 0);
    do {
      int sum = 0;
      bool ok = true;
      for (int i = 0; i < sz; ++i) {
        const int dg = degm[static_cast<std::size_t>(i)][static_cast<std::size_t>(perm[static_cast<std::size_t>(i)])];
        if (dg < 0) { ok = false; break; }
        sum += dg;
      }
      if (ok) best = std::max(best, sum);
    } while (std::next_permutation(perm.begin(), perm.end()));
    bounds.push_back(best);
    grid_size *= static_cast<std::size_t>(best) + 1;
    if (grid_size > 5000)
      return Result<MultiPoly>::make_err(ErrorCode::BudgetExceeded,
                                         "resultant interpolation grid too large");
  }
  // Lagrange bases L_j(x) = prod_{m != j} (x-m)/(j-m) on {0..D}.
  const auto lagrange_bases = [](int D) {
    std::vector<QPoly> bases;
    for (int j = 0; j <= D; ++j) {
      QPoly p{Rational{1}};
      Rational denom{1};
      for (int m = 0; m <= D; ++m) {
        if (m == j) continue;
        p = detail::p_mul(p, QPoly{Rational{-static_cast<long long>(m)}, Rational{1}});
        denom = detail::r_mul(denom, Rational{static_cast<long long>(j - m)});
      }
      const auto inv = detail::r_div(Rational{1}, denom);
      if (inv) p = detail::p_scale(p, *inv);
      detail::trim(p);
      bases.push_back(std::move(p));
    }
    return bases;
  };
  const auto to_multipoly = [&](const QPoly& q, int u) {
    MultiPoly out;
    for (std::size_t k = 0; k < q.size(); ++k) {
      if (q[k].is_zero()) continue;
      std::vector<int> exp(static_cast<std::size_t>(d), 0);
      exp[static_cast<std::size_t>(u)] = static_cast<int>(k);
      out[exp] = q[k];
    }
    return out;
  };
  std::vector<std::vector<MultiPoly>> var_bases;
  for (std::size_t vi = 0; vi < other_vars.size(); ++vi) {
    std::vector<MultiPoly> vb;
    for (const QPoly& b : lagrange_bases(bounds[vi])) vb.push_back(to_multipoly(b, other_vars[vi]));
    var_bases.push_back(std::move(vb));
  }
  const auto eval_at = [&](const std::vector<std::optional<Rational>>& assign, bool& failed) {
    QPoly aq = mp_substitute_except(A, assign, v);
    QPoly bq = mp_substitute_except(B, assign, v);
    aq.resize(static_cast<std::size_t>(da) + 1);
    bq.resize(static_cast<std::size_t>(db) + 1);
    std::vector<QPoly> ca_q, cb_q;
    for (const Rational& c : aq) ca_q.push_back(c.is_zero() ? QPoly{} : QPoly{c});
    for (const Rational& c : bq) cb_q.push_back(c.is_zero() ? QPoly{} : QPoly{c});
    const std::size_t sz = static_cast<std::size_t>(da) + static_cast<std::size_t>(db);
    std::vector<std::vector<QPoly>> mat(sz, std::vector<QPoly>(sz));
    const auto place = [&](std::size_t row, std::size_t offset, const std::vector<QPoly>& coeffs) {
      for (std::size_t t = 0; t < coeffs.size(); ++t) mat[row][offset + t] = coeffs[coeffs.size() - 1 - t];
    };
    for (std::size_t i = 0; i < static_cast<std::size_t>(db); ++i) place(i, i, ca_q);
    for (std::size_t i = 0; i < static_cast<std::size_t>(da); ++i) place(static_cast<std::size_t>(db) + i, i, cb_q);
    const auto det = det_bareiss_qpoly(std::move(mat));
    if (!det.ok || det.value.size() > 1) { failed = true; return Rational{}; }
    return det.value.empty() ? Rational{} : det.value[0];
  };
  MultiPoly result;
  for (std::size_t iter = 0; iter < grid_size; ++iter) {
    std::vector<int> idx(other_vars.size(), 0);
    std::size_t rem = iter;
    for (std::size_t vi = other_vars.size(); vi-- > 0;) {
      const std::size_t radix = static_cast<std::size_t>(bounds[vi]) + 1;
      idx[vi] = static_cast<int>(rem % radix);
      rem /= radix;
    }
    std::vector<std::optional<Rational>> assign(static_cast<std::size_t>(d));
    for (std::size_t vi = 0; vi < other_vars.size(); ++vi)
      assign[static_cast<std::size_t>(other_vars[vi])] = Rational{static_cast<long long>(idx[vi])};
    bool failed = false;
    const Rational value = eval_at(assign, failed);
    if (failed)
      return Result<MultiPoly>::make_err(ErrorCode::InternalInvariant, "resultant grid evaluation failed");
    if (!value.is_zero()) {
      MultiPoly term;
      term[std::vector<int>(static_cast<std::size_t>(d), 0)] = value;
      for (std::size_t vi = 0; vi < other_vars.size(); ++vi)
        term = mp_mul(term, var_bases[vi][static_cast<std::size_t>(idx[vi])]);
      result = mp_add(result, term);
    }
  }
  return Result<MultiPoly>::make_ok(std::move(result));
}

struct SolveOutcome {
  bool failed = false;
  std::vector<std::vector<std::optional<Rational>>> solutions;
};
bool assignment_satisfies(const std::vector<MultiPoly>& eqs,
                          const std::vector<std::optional<Rational>>& partial, int d) {
  std::vector<Rational> full(static_cast<std::size_t>(d), Rational{});
  for (std::size_t i = 0; i < full.size(); ++i)
    if (partial[i]) full[i] = *partial[i];
  for (const MultiPoly& e : eqs)
    if (!mp_evaluate(e, full).is_zero()) return false;
  return true;
}
// Conservative resultant-elimination solver for rational points. When it
// reports `failed == false` and no solutions, the system has no rational
// solution (free-variable guesses are verified, and a failed guess is
// reported as `failed` rather than as absence of solutions).
SolveOutcome solve_system(std::vector<MultiPoly> eqs, const std::vector<int>& vars, int d,
                          const Limits& limits) {
  std::vector<MultiPoly> filtered;
  for (const MultiPoly& e : eqs)
    if (!mp_is_zero(e)) filtered.push_back(e);
  eqs = std::move(filtered);
  if (vars.empty()) {
    if (eqs.empty())
      return SolveOutcome{false, {std::vector<std::optional<Rational>>(static_cast<std::size_t>(d))}};
    return SolveOutcome{false, {}};
  }
  if (vars.size() == 1) {
    const int v = vars[0];
    const std::vector<std::optional<Rational>> none(static_cast<std::size_t>(d));
    QPoly qp;
    bool found = false;
    for (const MultiPoly& e : eqs) {
      const QPoly cand = mp_substitute_except(e, none, v);
      if (!qpoly_is_zero(cand)) { qp = cand; found = true; break; }
    }
    SolveOutcome out;
    if (!found) {
      // Every equation is identically zero in v: v is free. 0 is a
      // solution only if it verifies against all equations.
      std::vector<std::optional<Rational>> sol(static_cast<std::size_t>(d));
      sol[static_cast<std::size_t>(v)] = Rational{};
      if (!assignment_satisfies(eqs, sol, d)) out.failed = true;
      else out.solutions.push_back(std::move(sol));
      return out;
    }
    bool failed = false;
    for (const Rational& root : rational_roots_qpoly(qp, limits, failed)) {
      std::vector<std::optional<Rational>> sol(static_cast<std::size_t>(d));
      sol[static_cast<std::size_t>(v)] = root;
      if (assignment_satisfies(eqs, sol, d)) out.solutions.push_back(std::move(sol));
    }
    out.failed = failed;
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
    SolveOutcome out;
    for (auto& sol : sub.solutions) {
      sol[static_cast<std::size_t>(v)] = Rational{};
      if (!assignment_satisfies(eqs, sol, d)) {
        out.failed = true;  // a free-variable guess failed: be conservative
        return out;
      }
      out.solutions.push_back(sol);
    }
    return out;
  }
  if (involving.size() == 1) {
    std::vector<MultiPoly> others;
    for (std::size_t i : non_involving) others.push_back(eqs[i]);
    SolveOutcome sub = solve_system(std::move(others), remaining, d, limits);
    if (sub.failed) return sub;
    SolveOutcome out;
    for (const auto& sol : sub.solutions) {
      const QPoly qp = mp_substitute_except(eqs[involving[0]], sol, v);
      if (qpoly_is_zero(qp)) {
        std::vector<std::optional<Rational>> full = sol;
        full[static_cast<std::size_t>(v)] = Rational{};
        if (!assignment_satisfies(eqs, full, d)) { out.failed = true; return out; }
        out.solutions.push_back(std::move(full));
        continue;
      }
      bool failed = false;
      for (const Rational& cand : rational_roots_qpoly(qp, limits, failed)) {
        std::vector<std::optional<Rational>> full = sol;
        full[static_cast<std::size_t>(v)] = cand;
        if (assignment_satisfies(eqs, full, d)) out.solutions.push_back(std::move(full));
      }
      if (failed) { out.failed = true; return out; }
    }
    return out;
  }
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
    bool have_candidates = false;
    std::vector<Rational> candidates;
    bool failed = false;
    for (std::size_t idx : involving) {
      const QPoly qp = mp_substitute_except(eqs[idx], sol, v);
      if (!qpoly_is_zero(qp)) {
        candidates = rational_roots_qpoly(qp, limits, failed);
        have_candidates = true;
        break;
      }
    }
    if (!have_candidates) {
      std::vector<std::optional<Rational>> full = sol;
      full[static_cast<std::size_t>(v)] = Rational{};
      if (!assignment_satisfies(eqs, full, d)) { out.failed = true; return out; }
      out.solutions.push_back(std::move(full));
      continue;
    }
    if (failed) { out.failed = true; return out; }
    for (const Rational& cand : candidates) {
      std::vector<std::optional<Rational>> full = sol;
      full[static_cast<std::size_t>(v)] = cand;
      if (assignment_satisfies(eqs, full, d)) out.solutions.push_back(std::move(full));
    }
  }
  return out;
}

// Element of K as coefficients (in theta) whose entries are MultiPolys
// in the unknown coefficients u_i of a root alpha = sum u_i theta^i.
using ThetaElem = std::vector<MultiPoly>;
ThetaElem theta_zero_elem(int d) { return ThetaElem(static_cast<std::size_t>(d)); }
ThetaElem theta_reduce(ThetaElem conv, const QPoly& modulus) {
  const int d = static_cast<int>(modulus.size()) - 1;
  for (int t = static_cast<int>(conv.size()) - 1; t >= d; --t) {
    if (mp_is_zero(conv[static_cast<std::size_t>(t)])) continue;
    const MultiPoly ct = conv[static_cast<std::size_t>(t)];
    for (int j = 0; j < d; ++j)
      conv[static_cast<std::size_t>(t - d + j)] =
          mp_add(conv[static_cast<std::size_t>(t - d + j)], mp_scale(ct, detail::r_neg(modulus[static_cast<std::size_t>(j)])));
    conv[static_cast<std::size_t>(t)] = {};
  }
  conv.resize(static_cast<std::size_t>(d));
  return conv;
}
ThetaElem theta_mul_elem(const ThetaElem& X, const ThetaElem& Y, const QPoly& modulus) {
  ThetaElem conv(X.size() + Y.size() - 1);
  for (std::size_t i = 0; i < X.size(); ++i)
    for (std::size_t j = 0; j < Y.size(); ++j)
      conv[i + j] = mp_add(conv[i + j], mp_mul(X[i], Y[j]));
  return theta_reduce(std::move(conv), modulus);
}
ThetaElem theta_scale_const(const ThetaElem& X, const QPoly& c, const QPoly& modulus) {
  if (c.empty()) return theta_zero_elem(static_cast<int>(X.size()));
  ThetaElem conv(X.size() + c.size() - 1);
  for (std::size_t i = 0; i < X.size(); ++i)
    for (std::size_t j = 0; j < c.size(); ++j)
      conv[i + j] = mp_add(conv[i + j], mp_scale(X[i], c[j]));
  return theta_reduce(std::move(conv), modulus);
}

struct RootSearchResult {
  bool failed = false;  // solver budget / ambiguity: absence is NOT proven
  std::vector<Element> roots;
};
// Roots of monic `f` in K, verified by exact evaluation. `failed` is
// set whenever exhaustiveness is not certified.
RootSearchResult find_k_roots(const KPoly& f, const Field& field, const Limits& limits) {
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
  if (outcome.failed) return RootSearchResult{true, {}};
  RootSearchResult out;
  for (const auto& sol : outcome.solutions) {
    QPoly coeffs;
    bool complete = true;
    for (const auto& entry : sol) {
      if (!entry) { complete = false; break; }
      coeffs.push_back(*entry);
    }
    if (!complete) { out.failed = true; return out; }
    detail::trim(coeffs);
    const auto elem = from_coefficients(field, coeffs);
    if (!elem.ok) { out.failed = true; return out; }
    const auto ev = k_eval(f, elem.value);
    if (!ev.ok) { out.failed = true; return out; }
    if (ev.value.is_zero() &&
        std::find_if(out.roots.begin(), out.roots.end(),
                     [&](const Element& r) { return r.coefficients() == elem.value.coefficients(); }) ==
            out.roots.end())
      out.roots.push_back(elem.value);
  }
  return out;
}

// --------------------------- modular proof that D is not a square ---
// True only when a prime p (odd, not dividing disc(m) nor the common
// denominator of D and of m) and a root r of m modulo p are found with
// D(r) a quadratic non-residue modulo p. Then D is not a square in K:
// p not dividing disc(m) makes the prime ideal above p corresponding
// to r unramified, so its localisation in Q[t]/(m) is a discrete
// valuation ring with residue field F_p; D is integral at p (p not
// dividing its denominator), hence a square in K would reduce to a
// square in F_p, contradicting the non-residue. Inconclusive (false)
// is not a claim of squareness; callers fall back to the root search.
Integer int_lcm(Integer a, Integer b) {
  if (a.is_zero() || b.is_zero()) return Integer{0};
  return (a.abs() * b.abs()) / igcd(a, b);
}
std::vector<Integer> int_poly_from_rational(const QPoly& q, Integer& denom_out) {
  Integer denom{1};
  for (const Rational& c : q) denom = int_lcm(denom, c.denominator());
  std::vector<Integer> out;
  for (const Rational& c : q) out.push_back(c.numerator() * (denom / c.denominator()));
  denom_out = denom;
  return out;
}
Integer int_eval_mod(const std::vector<Integer>& coeff, long long x, long long p) {
  const Integer mod{p};
  Integer res{0};
  for (std::size_t i = coeff.size(); i-- > 0;) res = res * Integer{x} + coeff[i];
  res = res % mod;
  if (res.is_negative()) res = res + mod;
  return res;
}
bool is_prime_ll(long long n) {
  if (n < 2) return false;
  for (long long d = 2; d * d <= n; ++d)
    if (n % d == 0) return false;
  return true;
}
std::optional<Integer> discriminant_integer(const QPoly& m) {
  const int n = detail::degree_of_poly(m);
  if (n <= 1) return Integer{1};
  const QPoly d = detail::p_deriv(m);
  const int sz = n + (n - 1);
  std::vector<std::vector<QPoly>> mat(static_cast<std::size_t>(sz),
                                      std::vector<QPoly>(static_cast<std::size_t>(sz)));
  const auto place = [&](std::size_t row, std::size_t offset, const QPoly& coeffs) {
    for (std::size_t t = 0; t < coeffs.size(); ++t) {
      const Rational& c = coeffs[coeffs.size() - 1 - t];
      mat[row][offset + t] = c.is_zero() ? QPoly{} : QPoly{c};
    }
  };
  for (std::size_t i = 0; i < static_cast<std::size_t>(n - 1); ++i) place(i, i, m);
  for (std::size_t i = 0; i < static_cast<std::size_t>(n); ++i) place(static_cast<std::size_t>(n - 1) + i, i, d);
  const auto det = det_bareiss_qpoly(std::move(mat));
  if (!det.ok || det.value.size() != 1 || det.value[0].denominator() != Integer{1})
    return std::nullopt;
  return det.value[0].numerator().abs();
}
bool discriminant_is_non_square_modular(const Element& disc, const Field& field, const Limits& limits) {
  (void)limits;
  if (disc.is_zero()) return false;
  Integer denom_d{1};
  const std::vector<Integer> d_int = int_poly_from_rational(disc.coefficients(), denom_d);
  Integer denom_m{1};
  const std::vector<Integer> m_int = int_poly_from_rational(field.modulus(), denom_m);
  const auto disc_abs = discriminant_integer(field.modulus());
  if (!disc_abs) return false;
  for (long long p = 3; p <= 200; ++p) {
    if (!is_prime_ll(p)) continue;
    const Integer pi{p};
    if ((*disc_abs % pi).is_zero() || (denom_d % pi).is_zero() || (denom_m % pi).is_zero()) continue;
    for (long long r = 0; r < p; ++r) {
      if (!int_eval_mod(m_int, r, p).is_zero()) continue;
      // Residue of D = D_int / L modulo the prime ideal above p:
      // D_int(r) * L^{-1} (mod p), NOT D_int(r) alone.
      Integer v = int_eval_mod(d_int, r, p);
      if (v.is_zero()) continue;
      Integer inv_l{1};
      Integer l_mod = denom_d % pi;
      if (l_mod.is_negative()) l_mod = l_mod + pi;
      long long exp_inv = p - 2;
      Integer base_inv = l_mod;
      while (exp_inv > 0) {
        if (exp_inv & 1) inv_l = (inv_l * base_inv) % pi;
        base_inv = (base_inv * base_inv) % pi;
        exp_inv >>= 1;
      }
      v = (v * inv_l) % pi;
      // Legendre symbol (v | p) by Euler criterion.
      Integer base = v;
      Integer result{1};
      long long exp = (p - 1) / 2;
      while (exp > 0) {
        if (exp & 1) result = (result * base) % pi;
        base = (base * base) % pi;
        exp >>= 1;
      }
      if (result == pi - Integer{1}) return true;  // non-residue: D not a square
    }
  }
  return false;
}

// ------------------------------------------- square-free Trager recursion ---
struct SFResult {
  std::vector<Factor> factors;
  bool all_proven = false;
};
SFResult unproven_residual(const KPoly& p) { return SFResult{{Factor{p, 1, false}}, false}; }
SFResult proven_factor(const KPoly& p) { return SFResult{{Factor{p, 1, true}}, true}; }

Result<SFResult> factor_squarefree_trager(const KPoly& p_in, const Field& field,
                                          const Limits& limits, int depth) {
  KPoly p = p_in;
  trim_k(p);
  if (k_degree(p) < 1)
    return Result<SFResult>::make_err(ErrorCode::InvalidPolynomial, "square-free component of degree < 1");
  if (k_degree(p) == 1) return Result<SFResult>::make_ok(proven_factor(p));
  if (depth > 10) return Result<SFResult>::make_ok(unproven_residual(p));
  if (k_degree(p) == 2) {
    // Monic quadratic: irreducible iff its discriminant is not a
    // square in K. The modular prime-ideal test proves most such
    // cases without the (expensive) general root search; failure
    // falls through to norm / root-search below.
    const auto b2 = mul(p[1], p[1]);
    const auto four_c = e_scale_rat(p[0], Rational{4});
    if (b2.ok && four_c.ok) {
      const auto disc = sub(b2.value, four_c.value);
      if (disc.ok && discriminant_is_non_square_modular(disc.value, field, limits))
        return Result<SFResult>::make_ok(proven_factor(p));
    }
  }
  // (1) Unshifted norm extraction.
  const NormSplit split = try_norm_split(p, field, limits);
  if (split.kind == NormSplit::Kind::Split) {
    const auto left = factor_squarefree_trager(split.first, field, limits, depth + 1);
    if (!left.ok) return left;
    const auto right = factor_squarefree_trager(split.second, field, limits, depth + 1);
    if (!right.ok) return right;
    SFResult out;
    out.factors = left.value.factors;
    out.factors.insert(out.factors.end(), right.value.factors.begin(), right.value.factors.end());
    out.all_proven = left.value.all_proven && right.value.all_proven;
    return Result<SFResult>::make_ok(std::move(out));
  }
  // (2) Shifted norm extraction: x -> x + theta.
  if (field.degree() >= 2) {
    const auto gen = generator(field);
    if (gen.ok) {
      const auto shifted = shift_kpoly(p, gen.value);
      if (shifted.ok) {
        const NormSplit ssplit = try_norm_split(shifted.value, field, limits);
        if (ssplit.kind == NormSplit::Kind::Split) {
          const auto left = factor_squarefree_trager(ssplit.first, field, limits, depth + 1);
          if (!left.ok) return left;
          const auto right = factor_squarefree_trager(ssplit.second, field, limits, depth + 1);
          if (!right.ok) return right;
          const auto neg_gen = neg(gen.value);
          if (!neg_gen.ok)
            return Result<SFResult>::make_err(neg_gen.error.code, neg_gen.error.message);
          SFResult out;
          out.all_proven = left.value.all_proven && right.value.all_proven;
          for (const auto* part : {&left.value, &right.value}) {
            for (const Factor& fct : part->factors) {
              const auto back = shift_kpoly(fct.poly, neg_gen.value);
              if (!back.ok) return Result<SFResult>::make_err(back.error.code, back.error.message);
              out.factors.push_back(Factor{back.value, fct.multiplicity, fct.proven_irreducible});
            }
          }
          return Result<SFResult>::make_ok(std::move(out));
        }
      }
    }
  }
  // (3) Exact root search in K.
  const RootSearchResult roots = find_k_roots(p, field, limits);
  if (roots.failed) return Result<SFResult>::make_ok(unproven_residual(p));
  if (!roots.roots.empty()) {
    const auto neg_root = neg(roots.roots.front());
    if (!neg_root.ok)
      return Result<SFResult>::make_err(neg_root.error.code, neg_root.error.message);
    const auto one_r = one(field);
    if (!one_r.ok) return Result<SFResult>::make_err(one_r.error.code, one_r.error.message);
    const KPoly linear{neg_root.value, one_r.value};
    const auto dr = divrem(p, linear, limits);
    if (dr.ok && dr.value.remainder.empty() && k_degree(dr.value.quotient) >= 1) {
      const auto rest = factor_squarefree_trager(dr.value.quotient, field, limits, depth + 1);
      if (!rest.ok) return rest;
      SFResult out;
      out.factors.push_back(Factor{linear, 1, true});
      out.factors.insert(out.factors.end(), rest.value.factors.begin(), rest.value.factors.end());
      out.all_proven = rest.value.all_proven;
      return Result<SFResult>::make_ok(std::move(out));
    }
    return Result<SFResult>::make_ok(unproven_residual(p));
  }
  // No root, exhaustively searched: degree 2 or 3 is then irreducible
  // (a factorisation of a cubic necessarily has a linear factor).
  if (k_degree(p) == 2 || k_degree(p) == 3)
    return Result<SFResult>::make_ok(proven_factor(p));
  return Result<SFResult>::make_ok(unproven_residual(p));
}

}  // namespace

Result<QPoly> trager_norm(const KPoly& a, const Limits& limits) {
  const auto norm = normalize_poly(a);
  if (!norm.ok) return Result<QPoly>::make_err(norm.error.code, norm.error.message);
  if (norm.value.first.empty())
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "trager_norm of the zero polynomial");
  if (!degree_within(norm.value.first, limits))
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "trager_norm degree exceeds max_degree");
  if (!norm.value.second)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "trager_norm: no field");
  return norm_of_normalized(norm.value.first, *norm.value.second, limits);
}

Result<Factorization> factor_trager(const KPoly& a, const Limits& limits) {
  const auto norm = normalize_poly(a);
  if (!norm.ok) return Result<Factorization>::make_err(norm.error.code, norm.error.message);
  if (norm.value.first.empty())
    return Result<Factorization>::make_err(ErrorCode::InvalidPolynomial, "factor_trager of the zero polynomial");
  if (!degree_within(norm.value.first, limits))
    return Result<Factorization>::make_err(ErrorCode::BudgetExceeded, "factor_trager degree exceeds max_degree");
  if (!norm.value.second)
    return Result<Factorization>::make_err(ErrorCode::InvalidPolynomial, "factor_trager: no field");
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
  bool all_proven = true;
  for (const auto& [sq, mult] : decomp.value) {
    const auto extracted = factor_squarefree_trager(sq, field, limits, 0);
    if (!extracted.ok) return Result<Factorization>::make_err(extracted.error.code, extracted.error.message);
    if (!extracted.value.all_proven) all_proven = false;
    for (Factor f : extracted.value.factors) {
      f.multiplicity = mult;
      factors.push_back(std::move(f));
    }
  }
  // Exact reconstruction check before publishing anything.
  KPoly recon{unit};
  for (const Factor& f : factors) {
    const auto pw = k_pow(f.poly, f.multiplicity);
    if (!pw.ok) return Result<Factorization>::make_err(pw.error.code, pw.error.message);
    const auto next = k_mul(recon, pw.value);
    if (!next.ok) return Result<Factorization>::make_err(next.error.code, next.error.message);
    recon = next.value;
  }
  if (!k_poly_equal(recon, norm.value.first))
    return Result<Factorization>::make_err(ErrorCode::InternalInvariant,
                                           "factor_trager reconstruction does not match input");
  return Result<Factorization>::make_ok(
      Factorization{unit, std::move(factors), all_proven ? FactorStatus::Complete : FactorStatus::Partial});
}

}  // namespace symmath::algebraic
