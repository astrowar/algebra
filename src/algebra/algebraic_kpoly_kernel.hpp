// Shared K[x] / MultiPoly kernel for algebraic_kpoly.cpp (Phase D factor)
// and algebraic_trager.cpp (Priority 4 Trager norm). These 30 functions
// were byte-identical in both TUs (verified); differing variants
// (k_pow, find_k_roots, solve_system, resultant_in, ...) stay local.
// Include after algebraic_internal.hpp. Functions are inline so both
// TUs can include this header without a separate compilation unit.
#pragma once

#include <algorithm>
#include <cstdint>
#include <map>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic::kpoly_detail {

using MultiPoly = std::map<std::vector<int>, Rational>;
using ThetaElem = std::vector<MultiPoly>;

inline bool fields_equal(const Field& a, const Field& b) { return a.modulus() == b.modulus(); }

inline void trim_k(KPoly& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}

inline int k_degree(const KPoly& p) { return p.empty() ? -1 : static_cast<int>(p.size()) - 1; }

inline bool elem_equal(const Element& a, const Element& b) {
  return fields_equal(a.field(), b.field()) && a.coefficients() == b.coefficients();
}

inline bool k_poly_equal(const KPoly& a, const KPoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (!elem_equal(a[i], b[i])) return false;
  return true;
}

inline Result<std::pair<KPoly, std::optional<Field>>> normalize_poly(const KPoly& in) {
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

inline bool degree_within(const KPoly& p, const Limits& limits) {
  return static_cast<std::uint32_t>(std::max(k_degree(p), 0)) <= limits.max_degree;
}

inline Result<Element> e_scale_rat(const Element& e, const Rational& r) {
  if (r.is_zero()) return zero(e.field());
  const auto scalar = from_rational(e.field(), r);
  if (!scalar.ok) return scalar;
  return mul(e, scalar.value);
}

inline Result<KPoly> k_mul(const KPoly& a, const KPoly& b) {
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

inline Result<KPoly> k_scale_elem(const KPoly& a, const Element& scalar) {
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

inline Result<KPoly> k_deriv(const KPoly& a) {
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

inline Result<Element> k_eval(const KPoly& a, const Element& x) {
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

inline Result<std::vector<std::pair<KPoly, std::uint32_t>>> squarefree_decomp_k(const KPoly& monic,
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

inline MultiPoly mp_scale(const MultiPoly& p, const Rational& s) {
  if (s.is_zero()) return {};
  MultiPoly out;
  for (const auto& [exp, c] : p) {
    const Rational v = detail::r_mul(c, s);
    if (!v.is_zero()) out[exp] = v;
  }
  return out;
}

inline MultiPoly mp_add(const MultiPoly& a, const MultiPoly& b) {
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

inline MultiPoly mp_mul(const MultiPoly& a, const MultiPoly& b) {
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

inline bool mp_is_zero(const MultiPoly& p) { return p.empty(); }

inline int mp_degree_in(const MultiPoly& p, int v) {
  int best = -1;
  for (const auto& [exp, c] : p)
    if (!c.is_zero()) best = std::max(best, exp[static_cast<std::size_t>(v)]);
  return best;
}

inline std::vector<MultiPoly> mp_coeffs_in(const MultiPoly& p, int v) {
  std::vector<MultiPoly> coeffs(static_cast<std::size_t>(mp_degree_in(p, v)) + 1);
  for (const auto& [exp, c] : p) {
    std::vector<int> e = exp;
    e[static_cast<std::size_t>(v)] = 0;
    coeffs[static_cast<std::size_t>(exp[static_cast<std::size_t>(v)])][e] = c;
  }
  return coeffs;
}

inline Rational rat_pow(Rational base, int exp) {
  Rational result{1};
  for (int i = 0; i < exp; ++i) result = detail::r_mul(result, base);
  return result;
}

inline QPoly mp_substitute_except(const MultiPoly& p, const std::vector<std::optional<Rational>>& assign,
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

inline Rational mp_evaluate(const MultiPoly& p, const std::vector<Rational>& assign) {
  Rational total{};
  for (const auto& [exp, c] : p) {
    Rational factor = c;
    for (std::size_t i = 0; i < exp.size(); ++i) factor = detail::r_mul(factor, rat_pow(assign[i], exp[i]));
    total = detail::r_add(total, factor);
  }
  return total;
}

inline bool coeff_to_qpoly(const MultiPoly& p, int var, QPoly& out) {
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

inline std::optional<QPoly> div_exact_qpoly(const QPoly& a, const QPoly& b) {
  if (b.empty()) return std::nullopt;
  const auto [q, r] = detail::p_divrem(a, b);
  if (!r.empty()) return std::nullopt;
  return q;
}

inline Result<QPoly> det_bareiss_qpoly(std::vector<std::vector<QPoly>> a) {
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
        if (!divided) return Result<QPoly>::make_err(ErrorCode::InternalInvariant, "Bareiss division not exact");
        a[i][j] = *divided;
      }
    }
    prev = a[k][k];
  }
  if (sign < 0) return Result<QPoly>::make_ok(detail::p_neg(a[n - 1][n - 1]));
  return Result<QPoly>::make_ok(a[n - 1][n - 1]);
}

inline bool assignment_satisfies(const std::vector<MultiPoly>& eqs,
                          const std::vector<std::optional<Rational>>& partial, int d) {
  std::vector<Rational> full(static_cast<std::size_t>(d), Rational{});
  for (std::size_t i = 0; i < full.size(); ++i)
    if (partial[i]) full[i] = *partial[i];
  for (const MultiPoly& e : eqs)
    if (!mp_evaluate(e, full).is_zero()) return false;
  return true;
}

inline ThetaElem theta_zero_elem(int d) { return ThetaElem(static_cast<std::size_t>(d)); }

inline ThetaElem theta_reduce(ThetaElem conv, const QPoly& modulus) {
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

inline ThetaElem theta_mul_elem(const ThetaElem& X, const ThetaElem& Y, const QPoly& modulus) {
  ThetaElem conv(X.size() + Y.size() - 1);
  for (std::size_t i = 0; i < X.size(); ++i)
    for (std::size_t j = 0; j < Y.size(); ++j)
      conv[i + j] = mp_add(conv[i + j], mp_mul(X[i], Y[j]));
  return theta_reduce(std::move(conv), modulus);
}

inline ThetaElem theta_scale_const(const ThetaElem& X, const QPoly& c, const QPoly& modulus) {
  if (c.empty()) return theta_zero_elem(static_cast<int>(X.size()));
  ThetaElem conv(X.size() + c.size() - 1);
  for (std::size_t i = 0; i < X.size(); ++i)
    for (std::size_t j = 0; j < c.size(); ++j)
      conv[i + j] = mp_add(conv[i + j], mp_scale(X[i], c[j]));
  return theta_reduce(std::move(conv), modulus);
}

}  // namespace symmath::algebraic::kpoly_detail
