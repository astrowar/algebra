// Phase B: real root isolation (exact Sturm sequence over the squarefree
// part, Cauchy bound, rational bisection) and embedded algebraic numbers
// (irreducible factor + isolating interval).
//
// No floating point anywhere in a proof: counts, signs and separations are
// exact rational evaluations. Approximation appears only as a returned
// RationalInterval whose containment is certified by Sturm.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>

namespace symmath::algebraic {

template <typename U, typename T>
Result<U> err_as(const Result<T>& r) {
  return Result<U>::make_err(r.error.code, r.error.message);
}

namespace detail {

// A Number backed by a degree-1 minpoly with an exact point interval:
// a rational value (used by resolve_common and Number::pow).
bool is_rational_number(const Number& a) {
  return a.minpoly().size() == 2 && a.point_exact();
}

// ------------------------------------------------------------ Sturm ----
/**
 * @details Cadeia de Sturm exata de um polinômio square-free:
 *        `s0 = p`, `s1 = p'`, `s(i+1) = -rem(s(i-1), s(i))` (sinais
 *        preservados: inverter sinais quebraria o teorema).
 */
std::optional<std::vector<QPoly>> build_sturm(const QPoly& squarefree) {
  std::vector<QPoly> chain;
  chain.push_back(p_monic(squarefree));
  if (chain[0].size() <= 1) return chain;  // constant: no roots
  chain.push_back(p_deriv(chain[0]));
  while (true) {
    const auto [q, r] = p_divrem(chain[chain.size() - 2], chain[chain.size() - 1]);
    (void)q;
    if (r.empty()) break;
    chain.push_back(p_neg(r));
  }
  return chain;
}

/**
 * @details Número de variações de sinal da cadeia de Sturm em `x`
 *        (zeros ignorados).
 */
int variations(const std::vector<QPoly>& chain, const Rational& x) {
  int prev_sign = 0, count = 0;
  for (const QPoly& s : chain) {
    const int sg = p_eval(s, x).sign();
    if (sg == 0) continue;
    if (prev_sign != 0 && sg != prev_sign) ++count;
    prev_sign = sg;
  }
  return count;
}

// Sign of a polynomial just left / just right of x, via the derivative
// tower: if the first non-vanishing derivative at x is of order j, then
// s(t) ~ c*(t-x)^j, so sign just right = sign(c) and just left = (-1)^j*sign(c).
int sign_left(const QPoly& s, const Rational& x) {
  QPoly cur = s;
  for (int j = 0; j <= static_cast<int>(s.size()); ++j) {
    const int sg = p_eval(cur, x).sign();
    if (sg != 0) return (j % 2 == 0) ? sg : -sg;
    cur = p_deriv(cur);
  }
  return 0;
}
int sign_right(const QPoly& s, const Rational& x) {
  QPoly cur = s;
  for (int j = 0; j <= static_cast<int>(s.size()); ++j) {
    const int sg = p_eval(cur, x).sign();
    if (sg != 0) return sg;
    cur = p_deriv(cur);
  }
  return 0;
}
int variations_one_sided(const std::vector<QPoly>& chain, const Rational& x, bool from_left) {
  int prev_sign = 0, count = 0;
  for (const QPoly& s : chain) {
    const int sg = from_left ? sign_left(s, x) : sign_right(s, x);
    if (sg == 0) continue;
    if (prev_sign != 0 && sg != prev_sign) ++count;
    prev_sign = sg;
  }
  return count;
}

// Number of distinct roots of the squarefree polynomial in the OPEN
// interval (lo, hi), with exact one-sided variation signs at root
// endpoints (no perturbation heuristics, no floating point).
/**
 * @details Número de raízes distintas no intervalo aberto `(lo, hi)`
 *        por `V(lo) - V(hi)`; `nullopt` quando um endpoint é raiz ou o
 *        orçamento de avaliação estoura.
 */
std::optional<int> count_open(const std::vector<QPoly>& chain, const Rational& lo,
                              const Rational& hi, const Limits& limits) {
  (void)limits;
  if (!(lo < hi)) return 0;
  const QPoly& sf = chain[0];
  const bool lo_root = p_eval(sf, lo).is_zero();
  const bool hi_root = p_eval(sf, hi).is_zero();
  const int v_lo = lo_root ? variations_one_sided(chain, lo, false)
                           : variations(chain, lo);
  const int v_hi = hi_root ? variations_one_sided(chain, hi, true)
                           : variations(chain, hi);
  return v_lo - v_hi;
}

/**
 * @details Limite racional de Cauchy para as raízes de `p`
 *        (`1 + max|a_i / a_n|`).
 */
std::optional<Rational> cauchy_bound(const QPoly& p) {
  if (p.empty() || p.back().is_zero()) return std::nullopt;
  Rational worst{0};
  for (std::size_t i = 0; i + 1 < p.size(); ++i) {
    const auto r = r_div(r_abs(p[i]), r_abs(p.back()));
    if (!r) return std::nullopt;
    if (*r > worst) worst = *r;
  }
  return r_add(Rational{1}, worst);
}

struct IsolatedLeaf {
  RationalInterval interval;
  bool point_exact = false;
};

// Isolate distinct real roots of a squarefree (or arbitrary) polynomial:
// leaves are open intervals with Sturm count 1, or exact rational
// singletons discovered at bisection midpoints. Leaves are refined to
// width <= 1 (open intervals) so common cases get tight certificates.
/**
 * @details Isola todas as raízes reais distintas de `p` (parte
 *        square-free) por bisseção dyádica com contagem de Sturm, a partir
 *        da cota de Cauchy. Completeness é certificada pela contagem total
 *        igual ao grau square-free.
 */
Result<std::vector<IsolatedLeaf>> isolate_roots(const QPoly& p, const Limits& limits) {
  QPoly sf = p_squarefree_part(p);
  if (sf.empty()) return Result<std::vector<IsolatedLeaf>>::make_err(
      ErrorCode::InvalidPolynomial, "zero polynomial");
  if (sf.size() <= 1) return Result<std::vector<IsolatedLeaf>>::make_ok({});
  if (sf.size() == 2) {
    // Linear factor: the exact rational root, no isolation needed.
    const auto root = r_div(r_neg(sf[0]), sf[1]);
    if (root) {
      const auto built = RationalInterval::build(*root, *root);
      if (built) return Result<std::vector<IsolatedLeaf>>::make_ok({IsolatedLeaf{*built, true}});
    }
  }
  const auto bound_opt = cauchy_bound(sf);
  if (!bound_opt) return Result<std::vector<IsolatedLeaf>>::make_err(
      ErrorCode::BudgetExceeded, "no Cauchy bound");
  Rational bound = *bound_opt;
  for (int i = 0; i < 8 && (!p_eval(sf, bound).is_zero() || !p_eval(sf, r_neg(bound)).is_zero()); ++i)
    bound = r_add(bound, Rational{1});
  const auto chain_opt = build_sturm(sf);
  if (!chain_opt) return Result<std::vector<IsolatedLeaf>>::make_err(
      ErrorCode::BudgetExceeded, "Sturm chain failed");
  const std::vector<QPoly>& chain = *chain_opt;
  // Integer endpoints of the Cauchy window: every integer root is found
  // exactly here; open unit intervals (i, i+1) then isolate the rest.
  // Integer endpoints are computed from the rational bound by floor/ceil
  // via exact division of numerator by denominator.
  // floor/ceil of a rational via exact Integer divmod (any magnitude).
  auto floor_int = [](const Rational& r) -> Integer {
    const auto dq = r.numerator().divmod(r.denominator());
    if (dq.remainder.is_zero() || !r.is_negative()) return dq.quotient;
    return dq.quotient - Integer{1};
  };
  auto ceil_int = [&](const Rational& r) -> Integer { return -floor_int(r_neg(r)); };
  std::vector<IsolatedLeaf> leaves;
  struct Node { Rational lo, hi; };
  std::vector<Node> stack;
  {
    const Integer lo_i = floor_int(r_neg(bound));
    const Integer hi_i = ceil_int(bound);
    // Guard against pathological windows (bound astronomically large):
    // fall back to a single bisection interval when the window is huge.
    if (hi_i - lo_i <= Integer{1000000}) {
      for (Integer i = lo_i; i <= hi_i; i = i + Integer{1}) {
        if (p_eval(sf, Rational{i}).is_zero()) {
          const auto built = RationalInterval::build(Rational{i}, Rational{i});
          if (!built) return Result<std::vector<IsolatedLeaf>>::make_err(
              ErrorCode::InternalInvariant, "singleton build");
          leaves.push_back(IsolatedLeaf{*built, true});
        }
      }
      for (Integer i = lo_i; i < hi_i; i = i + Integer{1})
        stack.push_back({Rational{i}, Rational{i + Integer{1}}});
    } else {
      stack.push_back({r_neg(bound), bound});
    }
  }
  std::uint32_t steps = 0;
  while (!stack.empty()) {
    if (++steps > limits.max_refine_steps)
      return Result<std::vector<IsolatedLeaf>>::make_err(ErrorCode::BudgetExceeded,
                                                         "isolation step budget");
    const Node node = stack.back();
    stack.pop_back();
    const auto cnt = count_open(chain, node.lo, node.hi, limits);
    if (!cnt) return Result<std::vector<IsolatedLeaf>>::make_err(ErrorCode::BudgetExceeded,
                                                                 "count budget");
    if (*cnt == 0) continue;
    if (*cnt == 1) {
      // Refine to width <= 1, keeping the count-1 half.
      Rational lo = node.lo, hi = node.hi;
      while (!(r_sub(hi, lo) <= Rational{1})) {
        if (++steps > limits.max_refine_steps)
          return Result<std::vector<IsolatedLeaf>>::make_err(ErrorCode::BudgetExceeded,
                                                             "refine budget");
        const Rational m = r_div(r_add(lo, hi), Rational{2}).value_or(Rational{});
        if (p_eval(sf, m).is_zero()) {
          const auto built = RationalInterval::build(m, m);
          if (!built) return Result<std::vector<IsolatedLeaf>>::make_err(
              ErrorCode::InternalInvariant, "singleton build");
          leaves.push_back(IsolatedLeaf{*built, true});
          lo = hi;
          break;
        }
        const auto left = count_open(chain, lo, m, limits);
        if (!left) return Result<std::vector<IsolatedLeaf>>::make_err(ErrorCode::BudgetExceeded,
                                                                      "refine count budget");
        if (*left == 1) hi = m; else lo = m;
      }
      if (lo < hi) {
        const auto built = RationalInterval::build(lo, hi);
        if (!built) return Result<std::vector<IsolatedLeaf>>::make_err(
            ErrorCode::InternalInvariant, "leaf build");
        leaves.push_back(IsolatedLeaf{*built, false});
      }
      continue;
    }
    const Rational mid = r_div(r_add(node.lo, node.hi), Rational{2}).value_or(Rational{});
    if (p_eval(sf, mid).is_zero()) {
      const auto built = RationalInterval::build(mid, mid);
      if (!built) return Result<std::vector<IsolatedLeaf>>::make_err(
          ErrorCode::InternalInvariant, "singleton build");
      leaves.push_back(IsolatedLeaf{*built, true});
      stack.push_back({node.lo, mid});
      stack.push_back({mid, node.hi});
      continue;
    }
    stack.push_back({node.lo, mid});
    stack.push_back({mid, node.hi});
  }
  std::sort(leaves.begin(), leaves.end(),
            [](const IsolatedLeaf& a, const IsolatedLeaf& b) {
              if (a.interval.lower() != b.interval.lower())
                return a.interval.lower() < b.interval.lower();
              return a.interval.upper() < b.interval.upper();
            });
  return Result<std::vector<IsolatedLeaf>>::make_ok(std::move(leaves));
}

// Refine an interval isolating a root of `poly` (count 1) until width <=
// target. Returns singleton when a midpoint is the root.
/**
 * @details Refina um intervalo isolante até a largura alvo `target`
 *        por bisseção certificada (nunca retorna intervalo não certificado).
 */
std::optional<RationalInterval> refine_interval(const QPoly& poly, RationalInterval iv,
                                                const Rational& target, const Limits& limits,
                                                bool& point_out) {
  point_out = false;
  if (iv.is_point()) {
    point_out = true;
    return iv;
  }
  const auto chain_opt = build_sturm(p_squarefree_part(poly));
  if (!chain_opt) return std::nullopt;
  Rational lo = iv.lower(), hi = iv.upper();
  for (std::uint32_t step = 0; step < limits.max_refine_steps; ++step) {
    if (r_sub(hi, lo) <= target) break;
    const Rational mid = r_div(r_add(lo, hi), Rational{2}).value_or(Rational{});
    if (p_eval(poly, mid).is_zero()) {
      const auto built = RationalInterval::build(mid, mid);
      if (!built) return std::nullopt;
      point_out = true;
      return *built;
    }
    const auto left = count_open(*chain_opt, lo, mid, limits);
    if (!left) return std::nullopt;
    if (*left == 1) hi = mid; else lo = mid;
  }
  if (r_sub(hi, lo) > target) return std::nullopt;
  return RationalInterval::build(lo, hi);
}

// Factor a squarefree rational polynomial into monic irreducible factors
// (via the integer proof engine). Returns nullopt when proof budget fails.
/**
 * @details Fatora um polinômio racional square-free em fatores mônicos
 *        irredutíveis via o motor de prova de inteiros (`factor_squarefree_int`).
 */
std::optional<std::vector<QPoly>> factor_squarefree_q(const QPoly& sf,
                                                      const Limits& limits) {
  if (sf.empty() || sf.size() <= 2) {
    if (sf.size() == 2) return std::vector<QPoly>{p_monic(sf)};
    return std::nullopt;
  }
  const ZPoly primitive = z_from_rational(sf);
  WorkGuard guard{limits};
  const auto facs = factor_squarefree_int(primitive, limits, &guard);
  if (!facs) return std::nullopt;
  std::vector<QPoly> out;
  for (const ZPoly& f : *facs) {
    QPoly q = qpoly_from_integer(f);
    out.push_back(p_monic(q));
  }
  return out;
}

// Irreducible factor of `poly` (squarefree part) containing a root in the
// open interval (lo, hi) or the singleton root lo == hi.
/**
 * @details Fator irredutível da parte square-free de `p` que contém a
 *        raiz isolada em `(lo, hi)` (ou o singleton `lo == hi`). Exige
 *        exatamente um fator com contagem de Sturm 1.
 */
Result<QPoly> factor_for_interval(const QPoly& p, const Rational& lo, const Rational& hi,
                                  const Limits& limits) {
  const QPoly sf = p_squarefree_part(p);
  if (sf.empty() || sf.size() <= 1)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "no squarefree part");
  const auto facs = factor_squarefree_q(sf, limits);
  if (!facs)
    return Result<QPoly>::make_err(ErrorCode::UnknownIrreducibility, "factor proof failed");
  QPoly found;
  int matches = 0;
  for (const QPoly& f : *facs) {
    if (f.size() <= 1) continue;
    if (lo == hi) {
      if (p_eval(f, lo).is_zero()) { found = f; ++matches; }
      continue;
    }
    const auto chain_opt = build_sturm(f);
    if (!chain_opt) continue;
    const auto cnt = count_open(*chain_opt, lo, hi, limits);
    if (cnt && *cnt == 1) { found = f; ++matches; }
  }
  if (matches != 1)
    return Result<QPoly>::make_err(ErrorCode::InvalidCertificate,
                                   "interval does not isolate a unique irreducible factor");
  return Result<QPoly>::make_ok(std::move(found));
}

/**
 * @details Constrói um `Number` canônico (coeficientes `[0, 1]`: o
 *        valor é a própria raiz isolada).
 */
Number make_number(const QPoly& minpoly, const RationalInterval& iv, bool point_exact) {
  Number n;
  n.minpoly_ = minpoly;
  n.interval_ = iv;
  n.point_exact_ = point_exact;
  n.coeffs_ = {Rational{}, Rational{1}};
  return n;
}

}  // namespace detail

// ------------------------------------------------------------ construction --
Number from_rational_number(const Rational& r) {
  QPoly mp{detail::r_neg(r), Rational{1}};
  const auto built = RationalInterval::build(r, r);
  Number n;
  n.minpoly_ = std::move(mp);
  n.interval_ = *built;
  n.point_exact_ = true;
  n.coeffs_ = {Rational{}, Rational{1}};
  return n;
}

Result<Number> rootof(const QPoly& p, std::uint32_t distinct_index, const Limits& limits) {
  QPoly poly = p;
  detail::trim(poly);
  if (poly.empty())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "zero polynomial");
  if (poly.size() == 1)
    return Result<Number>::make_err(ErrorCode::InvalidIndex, "constant polynomial has no roots");
  const auto leaves = detail::isolate_roots(poly, limits);
  if (!leaves.ok) return err_as<Number>(leaves);
  if (distinct_index >= leaves.value.size())
    return Result<Number>::make_err(ErrorCode::InvalidIndex, "distinct index out of range");
  const auto& leaf = leaves.value[distinct_index];
  if (leaf.point_exact) {
    return Result<Number>::make_ok(from_rational_number(leaf.interval.lower()));
  }
  const auto factor = detail::factor_for_interval(poly, leaf.interval.lower(),
                                                  leaf.interval.upper(), limits);
  if (!factor.ok) return err_as<Number>(factor);
  return Result<Number>::make_ok(
      detail::make_number(factor.value, leaf.interval, false));
}

Result<Number> root_in_interval(const QPoly& p, const Rational& lo, const Rational& hi,
                                const Limits& limits) {
  QPoly poly = p;
  detail::trim(poly);
  if (poly.empty())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "zero polynomial");
  if (poly.size() == 1)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "constant has no roots");
  if (hi < lo)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "lo > hi");
  if (lo == hi) {
    if (!detail::p_eval(poly, lo).is_zero())
      return Result<Number>::make_err(ErrorCode::InvalidCertificate, "singleton is not a root");
    const auto factor = detail::factor_for_interval(poly, lo, lo, limits);
    if (!factor.ok) return err_as<Number>(factor);
    return Result<Number>::make_ok(from_rational_number(lo));
  }
  if (!detail::p_eval(poly, lo).is_zero() && !detail::p_eval(poly, hi).is_zero()) {
    const QPoly sf = detail::p_squarefree_part(poly);
    const auto chain_opt = detail::build_sturm(sf);
    if (!chain_opt)
      return Result<Number>::make_err(ErrorCode::BudgetExceeded, "Sturm chain failed");
    const auto cnt = detail::count_open(*chain_opt, lo, hi, limits);
    if (!cnt)
      return Result<Number>::make_err(ErrorCode::BudgetExceeded, "count budget");
    if (*cnt != 1)
      return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                      "interval does not contain exactly one distinct root");
  } else {
    return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                    "endpoint is a root (open interval required)");
  }
  const auto factor = detail::factor_for_interval(poly, lo, hi, limits);
  if (!factor.ok) return err_as<Number>(factor);
  const auto built = RationalInterval::build(lo, hi);
  if (!built)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad interval");
  return Result<Number>::make_ok(detail::make_number(factor.value, *built, false));
}

Result<QPoly> minpoly(const Number& a) {
  if (!a.valid()) return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  return Result<QPoly>::make_ok(a.minpoly());
}
Result<bool> is_real(const Number& a) {
  if (!a.valid()) return Result<bool>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (!a.has_complex_box()) return Result<bool>::make_ok(true);  // Phase B: real-isolated.
  // Phase C: decide from the certified complex box, refining only Im.
  const auto decided = detail::is_real_box(a.minpoly(), a.re_interval(), a.im_interval(), Limits{});
  if (!decided) return Result<bool>::make_err(ErrorCode::BudgetExceeded, "is_real: box refinement budget");
  return Result<bool>::make_ok(*decided);
}

// ------------------------------------------------------- canonicalization --
namespace {
// Evaluate an element (coefficients in the root of `field_modulus`) as an
// interval, given an interval for that root.
/**
 * @details Intervalo certificante de `g(alpha)` avaliando `g`
 *        intervalarmente sobre o intervalo isolante de `alpha`.
 */
std::optional<RationalInterval> element_interval(const QPoly& coeffs,
                                                 const RationalInterval& root_iv) {
  RationalInterval result;
  result = *RationalInterval::build(Rational{}, Rational{});
  for (std::size_t i = coeffs.size(); i-- > 0;) {
    result = result.mul(root_iv);
    const auto built = RationalInterval::build(coeffs[i], coeffs[i]);
    if (!built) return std::nullopt;
    result = result.add(*built);
  }
  return result;
}

// Convert a field element (in field of `field_modulus`) back to a Number
// whose minpoly is the element's own minpoly, isolating the embedding
// corresponding to `alpha_interval`.
/**
 * @details Recanonicaliza um resultado de aritmética no corpo para a
 *        forma canônica de `Number` (mínimo do elemento + intervalo da
 *        raiz isolada), via isolamento do novo mínimo.
 */
Result<Number> canonicalize(const Field& field, const Element& e,
                            const RationalInterval& alpha_interval,
                            const Limits& limits) {
  const auto rat = as_rational(e);
  if (!rat.ok) return err_as<Number>(rat);
  if (rat.value) return Result<Number>::make_ok(from_rational_number(*rat.value));
  const auto mp = minpoly(e);
  if (!mp.ok) return err_as<Number>(mp);
  RationalInterval alpha_iv = alpha_interval;
  for (std::uint32_t attempt = 0; attempt < limits.max_refine_steps; ++attempt) {
    const auto bound = element_interval(e.coefficients(), alpha_iv);
    if (!bound) break;
    const auto chain_opt = detail::build_sturm(mp.value);
    if (!chain_opt) break;
    const auto cnt = detail::count_open(*chain_opt, bound->lower(), bound->upper(), limits);
    if (cnt && *cnt == 1) {
      const auto leaves = detail::isolate_roots(mp.value, limits);
      if (!leaves.ok) return err_as<Number>(leaves);
      for (const auto& leaf : leaves.value) {
        // Overlap with the bound interval identifies the same root.
        if (leaf.interval.lower() < bound->upper() && bound->lower() < leaf.interval.upper()) {
          if (leaf.point_exact) return Result<Number>::make_ok(from_rational_number(leaf.interval.lower()));
          return Result<Number>::make_ok(
              detail::make_number(mp.value, leaf.interval, false));
        }
      }
      break;
    }
    // Refine alpha by one bisection keeping the count-1 half for the field.
    const auto field_chain = detail::build_sturm(field.modulus());
    if (!field_chain) break;
    if (alpha_iv.is_point()) break;
    const Rational mid = detail::r_div(detail::r_add(alpha_iv.lower(), alpha_iv.upper()),
                                       Rational{2}).value_or(Rational{});
    if (detail::p_eval(field.modulus(), mid).is_zero()) break;
    const auto left = detail::count_open(*field_chain, alpha_iv.lower(), mid, limits);
    if (!left) break;
    if (*left == 1) alpha_iv = *RationalInterval::build(alpha_iv.lower(), mid);
    else alpha_iv = *RationalInterval::build(mid, alpha_iv.upper());
  }
  return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                  "canonicalization isolation budget");
}

enum class SameRoot { Same, Different, Unknown };
SameRoot decide_same_root(const Number& a, const Number& b, const Limits& limits) {
  if (a.has_complex_box() || b.has_complex_box()) {
    // Complex-box numbers: interval() is only the Re projection, so two
    // distinct conjugates (e.g. i and -i) share it. Decide from the
    // certified complex boxes only: disjoint in Re or Im => different;
    // identical boxes (each certified count 1) => same; else unknown.
    const auto ca = a.complex_box(), cb = b.complex_box();
    // Roots lie strictly inside their certified boxes (boundary roots
    // are rejected), so touching endpoints still separate the roots.
    if (ca.re.upper() <= cb.re.lower() || cb.re.upper() <= ca.re.lower() ||
        ca.im.upper() <= cb.im.lower() || cb.im.upper() <= ca.im.lower())
      return SameRoot::Different;
    if (ca.re.lower() == cb.re.lower() && ca.re.upper() == cb.re.upper() &&
        ca.im.lower() == cb.im.lower() && ca.im.upper() == cb.im.upper())
      return SameRoot::Same;
    return SameRoot::Unknown;
  }
  if (a.interval().disjoint(b.interval())) return SameRoot::Different;
  if (a.interval().lower() == b.interval().lower() && a.interval().upper() == b.interval().upper()) return SameRoot::Same;
  const auto inter = a.interval().intersection(b.interval());
  if (!inter) return SameRoot::Different;
  const auto chain_opt = detail::build_sturm(a.minpoly());
  if (!chain_opt) return SameRoot::Unknown;
  const auto cnt = detail::count_open(*chain_opt, inter->lower(), inter->upper(), limits);
  if (!cnt) return SameRoot::Unknown;
  if (*cnt == 1) return SameRoot::Same;
  if (*cnt == 0) return SameRoot::Different;
  return SameRoot::Unknown;
}

struct Common {
  Field field;
  Element ea, eb;
};
// Refine one interval by one bisection (copy, do not mutate the input
// Number): halving via the Sturm chain. Returns false when the interval
// is a point or the count cannot be certified.
// One Sturm-certified bisection of a non-point interval: returns the
// singleton {mid} when mid is an exact root, else the half containing the
// unique root, or nullopt when the count cannot be certified.
std::optional<RationalInterval> halve_interval_once(const QPoly& minpoly,
                                                    const RationalInterval& iv,
                                                    const Limits& limits) {
  if (iv.is_point()) return std::nullopt;
  const auto chain_opt = detail::build_sturm(minpoly);
  if (!chain_opt) return std::nullopt;
  // Halving is only sound when the interval isolates exactly one root:
  // otherwise "take the right half when the left count is not 1" could
  // discard the root (e.g. the Re projection of a complex root, whose
  // Sturm count is 0). Refuse instead of guessing.
  const auto total = detail::count_open(*chain_opt, iv.lower(), iv.upper(), limits);
  if (!total || *total != 1) return std::nullopt;
  const Rational mid = detail::r_div(detail::r_add(iv.lower(), iv.upper()),
                                     Rational{2}).value_or(Rational{});
  if (detail::p_eval(minpoly, mid).is_zero())
    return RationalInterval::build(mid, mid);
  const auto left = detail::count_open(*chain_opt, iv.lower(), mid, limits);
  if (!left) return std::nullopt;
  return *left == 1 ? RationalInterval::build(iv.lower(), mid)
                    : RationalInterval::build(mid, iv.upper());
}

bool refine_wider_once(Number& n, const Limits& limits) {
  if (n.interval().is_point()) return false;
  const auto halved = halve_interval_once(n.minpoly(), n.interval(), limits);
  if (!halved) return false;
  n.interval_ = *halved;
  n.point_exact_ = halved->is_point();
  return true;
}

// Assemble a Common from a field and two Element results, converting any
// construction failure into the "coercion" InternalInvariant error.
Result<Common> common_from_field(const Field& f, Result<Element> ea, Result<Element> eb) {
  if (!ea.ok || !eb.ok) return Result<Common>::make_err(ErrorCode::InternalInvariant, "coercion");
  return Result<Common>::make_ok(Common{f, std::move(ea.value), std::move(eb.value)});
}

/**
 * @details Embute dois `Number` no mesmo corpo: coercão de racionais,
 *        mesmo mínimo com mesmo isolamento (refinando intervalos até
 *        decidir), ou `Unsupported` quando exige compositum/diferente
 *        embedding (Fase C).
 */
Result<Common> resolve_common(const Number& a, const Number& b, const Limits& limits) {
  if (!a.valid() || !b.valid())
    return Result<Common>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  const bool a_rat = detail::is_rational_number(a);
  const bool b_rat = detail::is_rational_number(b);
  if (a_rat && b_rat) {
    const auto fa = make_field(a.minpoly(), limits);
    if (!fa.ok) return err_as<Common>(fa);
    return common_from_field(fa.value, from_rational(fa.value, a.interval().lower()),
                             from_rational(fa.value, b.interval().lower()));
  }
  if (a_rat || b_rat) {
    const Number& gen = a_rat ? b : a;
    const Number& rat = a_rat ? a : b;
    const auto f = make_field(gen.minpoly(), limits);
    if (!f.ok) return err_as<Common>(f);
    const auto ge = from_coefficients(f.value, gen.coefficients(), limits);
    const auto re = from_rational(f.value, rat.interval().lower());
    return a_rat ? common_from_field(f.value, std::move(re), std::move(ge))
                 : common_from_field(f.value, std::move(ge), std::move(re));
  }
  if (a.minpoly() != b.minpoly())
    return Result<Common>::make_err(ErrorCode::Unsupported,
                                    "different minpolys: compositum (Phase C) required");
  // Same minpoly: must isolate the SAME root.
  Number aa = a, bb = b;
  for (std::uint32_t i = 0; i < limits.max_refine_steps; ++i) {
    switch (decide_same_root(aa, bb, limits)) {
      case SameRoot::Same: {
        const auto f = make_field(a.minpoly(), limits);
        if (!f.ok) return err_as<Common>(f);
        return common_from_field(f.value,
                                 from_coefficients(f.value, a.coefficients(), limits),
                                 from_coefficients(f.value, b.coefficients(), limits));
      }
      case SameRoot::Different:
        return Result<Common>::make_err(ErrorCode::Unsupported,
                                        "different embeddings: compositum (Phase C) required");
      case SameRoot::Unknown: break;
    }
    const bool a_wider =
        detail::r_sub(aa.interval().upper(), aa.interval().lower()) >
        detail::r_sub(bb.interval().upper(), bb.interval().lower());
    if (!refine_wider_once(a_wider ? aa : bb, limits)) break;
  }
  return Result<Common>::make_err(ErrorCode::BudgetExceeded, "same-root decision budget");
}
}  // namespace

// Open intervals exclude endpoints: (1,2) and {1} are disjoint as sets,
// even though RationalInterval::disjoint (inclusive semantics) says otherwise.
bool intervals_disjoint_open(const RationalInterval& a, bool a_point,
                             const RationalInterval& b, bool b_point) {
  if (a.upper() < b.lower() || b.upper() < a.lower()) return true;
  if (a.upper() == b.lower() && (!a_point || b_point)) return true;
  if (b.upper() == a.lower() && (!b_point || a_point)) return true;
  return false;
}

Result<Number> eval_at(const Number& a, const QPoly& p) {
  if (!a.valid()) return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  const QPoly rem = detail::p_rem(p, a.minpoly());
  if (rem.empty()) return Result<Number>::make_ok(from_rational_number(Rational{}));
  const auto f = make_field(a.minpoly());
  if (!f.ok) return err_as<Number>(f);
  const auto e = from_coefficients(f.value, rem, Limits{});
  if (!e.ok) return err_as<Number>(e);
  return canonicalize(f.value, e.value, a.interval(), Limits{});
}
Result<bool> is_zero_at(const Number& a, const QPoly& p) {
  if (!a.valid()) return Result<bool>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  return Result<bool>::make_ok(detail::p_rem(p, a.minpoly()).empty());
}

Result<Truth> equal(const Number& a, const Number& b) {
  if (!a.valid() || !b.valid())
    return Result<Truth>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (a.minpoly() != b.minpoly()) return Result<Truth>::make_ok(Truth::False);
  switch (decide_same_root(a, b, Limits{})) {
    case SameRoot::Same: return Result<Truth>::make_ok(Truth::True);
    case SameRoot::Different: return Result<Truth>::make_ok(Truth::False);
    case SameRoot::Unknown: return Result<Truth>::make_ok(Truth::Unknown);
  }
  return Result<Truth>::make_ok(Truth::Unknown);
}
Result<Ordering> compare_real(const Number& a, const Number& b, const Limits& limits) {
  if (!a.valid() || !b.valid())
    return Result<Ordering>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (a.has_complex_box() || b.has_complex_box()) {
    // Ordering is only defined for real numbers; decide reality first
    // (the Re projection alone cannot order conjugates).
    for (const Number* n : {&a, &b}) {
      if (!n->has_complex_box()) continue;
      const auto real = is_real(*n);
      if (!real.ok) return Result<Ordering>::make_ok(Ordering::Unknown);
      if (!real.value)
        return Result<Ordering>::make_err(ErrorCode::NotReal, "compare_real of a non-real number");
    }
  }
  if (a.minpoly() == b.minpoly()) {
    switch (decide_same_root(a, b, limits)) {
      case SameRoot::Same: return Result<Ordering>::make_ok(Ordering::Equal);
      case SameRoot::Different: break;  // fall through to interval refinement
      case SameRoot::Unknown: break;
    }
  }
  // Refine both intervals until disjoint (or a singleton coincidence).
  Number aa = a, bb = b;
  for (std::uint32_t i = 0; i < limits.max_refine_steps; ++i) {
    if (intervals_disjoint_open(aa.interval(), aa.point_exact(), bb.interval(), bb.point_exact()))
      return Result<Ordering>::make_ok(aa.interval().upper() < bb.interval().lower() ||
                                           (aa.interval().upper() == bb.interval().lower() && !aa.point_exact())
                                               ? Ordering::Less
                                               : Ordering::Greater);
    if (aa.interval().is_point() && bb.interval().is_point())
      return Result<Ordering>::make_ok(aa.interval().lower() == bb.interval().lower()
                                           ? Ordering::Equal
                                           : (aa.interval().lower() < bb.interval().lower()
                                                  ? Ordering::Less
                                                  : Ordering::Greater));
    if (aa.minpoly() == bb.minpoly() &&
        decide_same_root(aa, bb, limits) == SameRoot::Same)
      return Result<Ordering>::make_ok(Ordering::Equal);
    const bool a_wider =
        detail::r_sub(aa.interval().upper(), aa.interval().lower()) >
        detail::r_sub(bb.interval().upper(), bb.interval().lower());
    if (!refine_wider_once(a_wider ? aa : bb, limits)) return Result<Ordering>::make_ok(Ordering::Unknown);
  }
  return Result<Ordering>::make_ok(Ordering::Unknown);
}
Result<int> sign(const Number& a) {
  if (!a.valid()) return Result<int>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (a.has_complex_box()) {
    // Sign is only defined for real numbers; the Re projection alone
    // would give the sign of Re, not of the number.
    const auto real = is_real(a);
    if (!real.ok) return err_as<int>(real);
    if (!real.value)
      return Result<int>::make_err(ErrorCode::NotReal, "sign of a non-real number");
  }
  if (a.point_exact()) return Result<int>::make_ok(a.interval().lower().sign());
  RationalInterval iv = a.interval();
  for (std::uint32_t i = 0; i < 10000; ++i) {  // sign refinement budget
    if (iv.upper() < Rational{}) return Result<int>::make_ok(-1);
    if (iv.lower() > Rational{}) return Result<int>::make_ok(1);
    if (iv.is_point()) return Result<int>::make_ok(iv.lower().sign());
    const auto halved = halve_interval_once(a.minpoly(), iv, Limits{});
    if (!halved) break;
    iv = *halved;
  }
  return Result<int>::make_err(ErrorCode::BudgetExceeded, "sign refinement budget");
}
Result<RationalInterval> isolate_real(const Number& a, std::uint32_t bits,
                                     const Limits& limits) {
  if (!a.valid()) return Result<RationalInterval>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  const Rational target( Integer{1}, Integer{2}.pow(bits) );
  bool pt = false;
  const auto r = detail::refine_interval(a.minpoly(), a.interval(), target, limits, pt);
  if (!r) return Result<RationalInterval>::make_err(ErrorCode::BudgetExceeded, "refine budget");
  return Result<RationalInterval>::make_ok(*r);
}

Result<std::vector<RealRoot>> roots_real(const QPoly& p, const Limits& limits) {
  QPoly poly = p;
  detail::trim(poly);
  if (poly.empty())
    return Result<std::vector<RealRoot>>::make_err(ErrorCode::InvalidPolynomial, "zero polynomial");
  if (poly.size() == 1)
    return Result<std::vector<RealRoot>>::make_ok({});
  std::vector<RealRoot> out;
  for (const auto& [sq, mult] : detail::squarefree_decomp(poly)) {
    const auto facs = detail::factor_squarefree_q(sq, limits);
    if (!facs)
      return Result<std::vector<RealRoot>>::make_err(ErrorCode::UnknownIrreducibility,
                                                     "factor proof failed");
    for (const QPoly& f : *facs) {
      const auto leaves = detail::isolate_roots(f, limits);
      if (!leaves.ok) return err_as<std::vector<RealRoot>>(leaves);
      for (const auto& leaf : leaves.value) {
        RealRoot rr;
        rr.multiplicity = mult;
        if (leaf.point_exact) {
          rr.number = from_rational_number(leaf.interval.lower());
        } else {
          rr.number = detail::make_number(f, leaf.interval, false);
        }
        out.push_back(std::move(rr));
      }
    }
  }
  // Make intervals pairwise disjoint (close roots across factors).
  for (std::uint32_t guard_i = 0; guard_i < limits.max_refine_steps; ++guard_i) {
    bool overlap = false;
    for (std::size_t i = 0; i < out.size() && !overlap; ++i)
      for (std::size_t j = i + 1; j < out.size(); ++j)
        if (!intervals_disjoint_open(out[i].number.interval(), out[i].number.point_exact(),
                                     out[j].number.interval(), out[j].number.point_exact()))
          overlap = true;
    if (!overlap) break;
    // Refine the wider of the first overlapping pair.
    bool refined = false;
    for (std::size_t i = 0; i < out.size() && !refined; ++i)
      for (std::size_t j = i + 1; j < out.size() && !refined; ++j) {
        if (intervals_disjoint_open(out[i].number.interval(), out[i].number.point_exact(),
                                    out[j].number.interval(), out[j].number.point_exact())) continue;
        RealRoot& tgt = (detail::r_sub(out[i].number.interval().upper(), out[i].number.interval().lower()) >
                         detail::r_sub(out[j].number.interval().upper(), out[j].number.interval().lower()))
                            ? out[i] : out[j];
        if (tgt.number.interval().is_point()) continue;
        const auto chain_opt = detail::build_sturm(tgt.number.minpoly());
        if (!chain_opt) return Result<std::vector<RealRoot>>::make_err(ErrorCode::BudgetExceeded,
                                                                       "disjoint refine");
        const Rational mid = detail::r_div(detail::r_add(tgt.number.interval().lower(),
                                                         tgt.number.interval().upper()),
                                           Rational{2}).value_or(Rational{});
        if (detail::p_eval(tgt.number.minpoly(), mid).is_zero()) {
          tgt.number = from_rational_number(mid);
          refined = true;
          break;
        }
        const auto left = detail::count_open(*chain_opt, tgt.number.interval().lower(), mid, limits);
        if (!left) return Result<std::vector<RealRoot>>::make_err(ErrorCode::BudgetExceeded,
                                                                  "disjoint refine count");
        const auto built = *left == 1 ? RationalInterval::build(tgt.number.interval().lower(), mid)
                                      : RationalInterval::build(mid, tgt.number.interval().upper());
        if (built) {
          tgt.number.interval_ = *built;
          tgt.number.point_exact_ = false;
          refined = true;
        }
      }
    if (!refined)
      return Result<std::vector<RealRoot>>::make_err(ErrorCode::BudgetExceeded,
                                                     "cannot disjoint intervals");
  }
  std::sort(out.begin(), out.end(), [](const RealRoot& a, const RealRoot& b) {
    return a.number.interval().lower() < b.number.interval().lower();
  });
  return Result<std::vector<RealRoot>>::make_ok(std::move(out));
}

// ------------------------------------------------------------ Number ops --
namespace {
Result<Number> finish_common(const Common& c, const Element& result,
                             const RationalInterval& alpha_interval, const Limits& limits) {
  return canonicalize(c.field, result, alpha_interval, limits);
}
// Binary Number op on a shared embedding: resolve once, apply the Element
// op, finish once (previously duplicated verbatim in add/sub/mul/div).
template <typename Op>
Result<Number> number_binary_op(const Number& a, const Number& b, Op op) {
  const auto c = resolve_common(a, b, Limits{});
  if (!c.ok) return err_as<Number>(c);
  const auto r = op(c.value.ea, c.value.eb);
  if (!r.ok) return err_as<Number>(r);
  return finish_common(c.value, r.value, a.interval(), Limits{});
}
// Unary Number op: lift to the field of the minpoly, apply, canonicalize.
template <typename Op>
Result<Number> number_unary_op(const Number& a, Op op) {
  if (!a.valid()) return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  const auto f = make_field(a.minpoly());
  if (!f.ok) return err_as<Number>(f);
  const auto e = from_coefficients(f.value, a.coefficients());
  if (!e.ok) return err_as<Number>(e);
  const auto r = op(e.value);
  if (!r.ok) return err_as<Number>(r);
  return canonicalize(f.value, r.value, a.interval(), Limits{});
}
}  // namespace

Result<Number> add(const Number& a, const Number& b) {
  return number_binary_op(a, b, [](const Element& x, const Element& y) { return algebraic::add(x, y); });
}
Result<Number> sub(const Number& a, const Number& b) {
  return number_binary_op(a, b, [](const Element& x, const Element& y) { return algebraic::sub(x, y); });
}
Result<Number> neg(const Number& a) {
  return number_unary_op(a, [](const Element& x) { return algebraic::neg(x); });
}
Result<Number> mul(const Number& a, const Number& b) {
  return number_binary_op(a, b, [](const Element& x, const Element& y) { return algebraic::mul(x, y); });
}
Result<Number> inv(const Number& a) {
  return number_unary_op(a, [](const Element& x) { return algebraic::inv(x); });
}
Result<Number> div(const Number& a, const Number& b) {
  return number_binary_op(a, b, [](const Element& x, const Element& y) { return algebraic::div(x, y); });
}
Result<Number> pow(const Number& a, std::int64_t exponent) {
  if (!a.valid()) return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "invalid number");
  if (detail::is_rational_number(a)) {
    // Rational base: exact rational power, safe INT64_MIN magnitude.
    const Rational base = a.interval().lower();
    if (exponent < 0 && base.is_zero())
      return Result<Number>::make_err(ErrorCode::DivisionByZero, "zero to negative power");
    const std::uint64_t mag = detail::exponent_magnitude(exponent);
    Rational result{1};
    Rational b = base;
    if (exponent < 0) {
      const auto inv_r = detail::r_div(Rational{1}, base);
      if (!inv_r) return Result<Number>::make_err(ErrorCode::DivisionByZero, "inverse of zero");
      b = *inv_r;
    }
    std::uint64_t e = mag;
    while (e > 0) {
      if (e & 1ull) result = detail::r_mul(result, b);
      e >>= 1;
      if (e > 0) b = detail::r_mul(b, b);
    }
    return Result<Number>::make_ok(from_rational_number(result));
  }
  const auto f = make_field(a.minpoly());
  if (!f.ok) return err_as<Number>(f);
  const auto e = from_coefficients(f.value, a.coefficients());
  if (!e.ok) return err_as<Number>(e);
  const auto r = algebraic::pow(e.value, exponent);
  if (!r.ok) return err_as<Number>(r);
  return canonicalize(f.value, r.value, a.interval(), Limits{});
}

// ----------------------------------------------------------- serialization --
namespace {
std::string rational_to_text(const Rational& r) {
  if (r.denominator() == Integer{1}) return r.numerator().to_decimal();
  return r.numerator().to_decimal() + "/" + r.denominator().to_decimal();
}
bool valid_integer_token(const std::string& s) {
  if (s.empty()) return false;
  std::size_t i = (s[0] == '-') ? 1 : 0;
  if (i >= s.size()) return false;
  for (; i < s.size(); ++i)
    if (s[i] < '0' || s[i] > '9') return false;
  return true;
}
bool parse_rational_token(const std::string& s, Rational& out) {
  const std::size_t slash = s.find('/');
  if (slash == std::string::npos) {
    if (!valid_integer_token(s)) return false;
    out = Rational{Integer::from_decimal(s)};
    return true;
  }
  const std::string num = s.substr(0, slash), den = s.substr(slash + 1);
  if (!valid_integer_token(num) || !valid_integer_token(den)) return false;
  const Integer d = Integer::from_decimal(den);
  if (d.is_zero() || d.is_negative()) return false;
  out = Rational{Integer::from_decimal(num), d};
  return true;
}
std::vector<std::string> split_char(const std::string& s, char sep) {
  std::vector<std::string> out;
  std::string cur;
  for (char c : s) {
    if (c == sep) { out.push_back(cur); cur.clear(); }
    else cur += c;
  }
  out.push_back(cur);
  return out;
}
}  // namespace

/**
 * @details Serializa em formato versionado "ALG1" (mínimo, intervalo,
 *        flag de ponto). Ver `deserialize_number` para a validação.
 */
std::string serialize_number(const Number& a) {
  std::string out = "ALG1;minpoly=";
  for (std::size_t i = 0; i < a.minpoly().size(); ++i) {
    if (i) out += ",";
    out += rational_to_text(a.minpoly()[i]);
  }
  out += ";interval=" + rational_to_text(a.interval().lower()) + "," +
         rational_to_text(a.interval().upper());
  out += ";point=";
  out += (a.point_exact() ? "1" : "0");
  return out;
}
/**
 * @details Reconstrói um `Number` de `serialize_number`, revalidando
 *        formato, irredutibilidade e certificado de isolamento (contagem
 *        de Sturm 1, endpoints não-raízes).
 */
Result<Number> deserialize_number(const std::string& text, const Limits& limits) {
  const auto parts = split_char(text, ';');
  if (parts.size() != 4 || parts[0] != "ALG1")
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad version/header");
  if (parts[1].rfind("minpoly=", 0) != 0 || parts[2].rfind("interval=", 0) != 0 ||
      parts[3].rfind("point=", 0) != 0)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad field order");
  QPoly mp;
  for (const std::string& tok : split_char(parts[1].substr(8), ',')) {
    Rational r;
    if (!parse_rational_token(tok, r))
      return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad minpoly coefficient");
    mp.push_back(r);
  }
  if (mp.size() < 2 || mp.back() != Rational{1})
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "minpoly not monic degree>=1");
  const auto iv_toks = split_char(parts[2].substr(9), ',');
  if (iv_toks.size() != 2)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad interval");
  Rational lo, hi;
  if (!parse_rational_token(iv_toks[0], lo) || !parse_rational_token(iv_toks[1], hi))
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad interval endpoint");
  if (parts[3] != "point=0" && parts[3] != "point=1")
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad point flag");
  const bool point = parts[3] == "point=1";
  if (hi < lo || (point != (lo == hi)))
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "point flag inconsistent");
  const auto f = make_field(mp, limits);
  if (!f.ok) return err_as<Number>(f);
  if (point) {
    if (!detail::p_eval(mp, lo).is_zero())
      return Result<Number>::make_err(ErrorCode::InvalidCertificate, "singleton is not a root");
    return Result<Number>::make_ok(from_rational_number(lo));
  }
  if (!detail::p_eval(mp, lo).is_zero() && !detail::p_eval(mp, hi).is_zero()) {
    const auto chain_opt = detail::build_sturm(mp);
    if (!chain_opt)
      return Result<Number>::make_err(ErrorCode::BudgetExceeded, "Sturm chain failed");
    const auto cnt = detail::count_open(*chain_opt, lo, hi, limits);
    if (!cnt || *cnt != 1)
      return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                      "interval does not isolate exactly one root");
  } else {
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "endpoint is a root");
  }
  const auto built = RationalInterval::build(lo, hi);
  if (!built)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad interval");
  return Result<Number>::make_ok(detail::make_number(mp, *built, false));
}

// ---------------------------------------------------------- Phase C/D/E ----
// Uniform stub for phases not implemented yet (explicit Unsupported, never
// simulated support).
template <typename T>
Result<T> unsupported_result(const char* message) {
  return Result<T>::make_err(ErrorCode::Unsupported, message);
}
Result<Number> root_in_box(const QPoly& p, const RationalInterval& re,
                          const RationalInterval& im, const Limits& limits) {
  return detail::root_in_box_impl(p, re, im, limits);
}
Result<std::vector<Number>> roots_complex(const QPoly& p, const Limits& limits) {
  return detail::roots_complex_impl(p, limits);
}
// cyclotomic / root_of_unity are implemented in algebraic_cyclotomic.cpp
// (Phase D); only the Phase C/E stubs below remain here.
Result<Compositum> compose_fields(const Field&, const Field&) {
  return unsupported_result<Compositum>("compositum (Phase C)");
}
Result<Field> make_prime_field(std::uint64_t) {
  return unsupported_result<Field>("finite fields (Phase E)");
}

}  // namespace symmath::algebraic
