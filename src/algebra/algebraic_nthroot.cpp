// Rational powers with branch policies (Number level).
//
// Algorithm (see the header region in algebraic.hpp): for `a` with minpoly
// `m_a`, an `n`-th root `b` satisfies `m_a(b^n) == 0`, so `m_a(t^n)` is an
// annihilator. It is factored with the existing rational factorization
// machinery (`detail::factor_squarefree_q` via the square-free
// decomposition), and for each irreducible factor a root is selected by
// policy. Certification of `b^n == a` is exact, never by proximity: the
// complex interval/box enclosure of `b^n` is refined until it fits inside
// a certified isolating box of the specific root `a` of `m_a` (from
// `roots_complex(m_a)`), which together with the exact identity
// `f | m_a(t^n)` proves `b^n` is that root. Budget exhaustion returns
// `BudgetExceeded`. No floating point is used in any decision: principal
// sector membership is decided by rational interval determinant signs
// against the cyclotomic ray `exp(i*pi/n)` (obtained as a certified
// root of `Phi_{2n}`), with an exact resultant fallback that decides
// `Im(b/exp(i*pi/n))` through a certified root of a resultant polynomial
// and `is_real` (Sturm), never by `atan2(double)`.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

template <typename U, typename T>
Result<U> err_as(const Result<T>& r) {
  return Result<U>::make_err(r.error.code, r.error.message);
}

bool is_rational_number(const Number& a) {
  return a.minpoly().size() == 2 && a.point_exact();
}
bool is_zero_number(const Number& a) {
  return a.valid() && a.point_exact() && a.interval().lower().is_zero();
}

Rational Rr(long long n, long long d = 1) { return Rational{Integer{n}, Integer{d}}; }
std::optional<RationalInterval> build_iv(const Rational& lo, const Rational& hi) {
  return RationalInterval::build(lo, hi);
}
RationalInterval point_iv(const Rational& v) {
  auto b = RationalInterval::build(v, v);
  return b ? *b : RationalInterval{};
}

struct Box {
  RationalInterval re;
  RationalInterval im;
};
Box box_of(const Number& n) {
  if (n.has_complex_box()) return Box{n.re_interval(), n.im_interval()};
  return Box{n.interval(), point_iv(Rational{})};
}
bool interval_subset(const RationalInterval& a, const RationalInterval& b) {
  return b.lower() <= a.lower() && a.upper() <= b.upper();
}
bool intervals_disjoint_le(const RationalInterval& a, const RationalInterval& b) {
  return a.upper() <= b.lower() || b.upper() <= a.lower();
}
bool box_subset(const Box& a, const Box& b) {
  return interval_subset(a.re, b.re) && interval_subset(a.im, b.im);
}
bool box_disjoint(const Box& a, const Box& b) {
  return intervals_disjoint_le(a.re, b.re) || intervals_disjoint_le(a.im, b.im);
}

struct CInterval {
  RationalInterval re;
  RationalInterval im;
};
CInterval c_mul(const CInterval& a, const CInterval& b) {
  return CInterval{a.re.mul(b.re).sub(a.im.mul(b.im)),
                   a.re.mul(b.im).add(a.im.mul(b.re))};
}
CInterval power_enclosure(const Box& box, std::uint32_t n) {
  CInterval result{point_iv(Rational{1}), point_iv(Rational{})};
  const CInterval base{box.re, box.im};
  for (std::uint32_t i = 0; i < n; ++i) result = c_mul(result, base);
  return result;
}
CInterval eval_poly_box(const QPoly& coeffs, const Box& box) {
  CInterval result{point_iv(Rational{}), point_iv(Rational{})};
  const CInterval z{box.re, box.im};
  for (std::size_t k = coeffs.size(); k-- > 0;) {
    result = c_mul(result, z);
    result.re = result.re.add(point_iv(coeffs[k]));
  }
  return result;
}

// Refine an isolating interval/box by one bisection-ish step, trying
// several fractions until root_in_interval / root_in_box certifies the
// half containing the root. Returns false when no refinement is possible.
bool refine_candidate_once(Number& b, const Limits& limits) {
  static const std::vector<Rational> fracs{Rr(1,2), Rr(1,3), Rr(2,3), Rr(1,4),
                                           Rr(3,4), Rr(1,5), Rr(2,5), Rr(3,5), Rr(4,5)};
  if (b.has_complex_box()) {
    if (b.re_interval().is_point() && b.im_interval().is_point()) return false;
    if (b.re_interval().is_point() != b.im_interval().is_point()) return false;
    // Split the Re coordinate first.
    for (const Rational& fr : fracs) {
      const Rational mid = detail::r_add(b.re_interval().lower(),
                                         detail::r_mul(fr, detail::r_sub(b.re_interval().upper(),
                                                                         b.re_interval().lower())));
      if (mid == b.re_interval().lower() || mid == b.re_interval().upper()) continue;
      auto built = build_iv(b.re_interval().lower(), mid);
      if (built) {
        auto r = root_in_box(b.minpoly(), *built, b.im_interval(), limits);
        if (r.ok) {
          b = r.value;
          // Also halve Im in the same step, so power enclosures shrink
          // in both coordinates (otherwise only one axis ever refines).
          for (const Rational& fr2 : fracs) {
            const Rational mid2 = detail::r_add(b.im_interval().lower(),
                                                detail::r_mul(fr2, detail::r_sub(b.im_interval().upper(),
                                                                                 b.im_interval().lower())));
            if (mid2 == b.im_interval().lower() || mid2 == b.im_interval().upper()) continue;
            auto b2 = build_iv(b.im_interval().lower(), mid2);
            if (b2) {
              auto r2 = root_in_box(b.minpoly(), b.re_interval(), *b2, limits);
              if (r2.ok) { b = r2.value; break; }
            }
            b2 = build_iv(mid2, b.im_interval().upper());
            if (b2) {
              auto r2 = root_in_box(b.minpoly(), b.re_interval(), *b2, limits);
              if (r2.ok) { b = r2.value; break; }
            }
          }
          return true;
        }
      }
      built = build_iv(mid, b.re_interval().upper());
      if (built) {
        auto r = root_in_box(b.minpoly(), *built, b.im_interval(), limits);
        if (r.ok) {
          b = r.value;
          for (const Rational& fr2 : fracs) {
            const Rational mid2 = detail::r_add(b.im_interval().lower(),
                                                detail::r_mul(fr2, detail::r_sub(b.im_interval().upper(),
                                                                                 b.im_interval().lower())));
            if (mid2 == b.im_interval().lower() || mid2 == b.im_interval().upper()) continue;
            auto b2 = build_iv(b.im_interval().lower(), mid2);
            if (b2) {
              auto r2 = root_in_box(b.minpoly(), b.re_interval(), *b2, limits);
              if (r2.ok) { b = r2.value; break; }
            }
            b2 = build_iv(mid2, b.im_interval().upper());
            if (b2) {
              auto r2 = root_in_box(b.minpoly(), b.re_interval(), *b2, limits);
              if (r2.ok) { b = r2.value; break; }
            }
          }
          return true;
        }
      }
    }
    // Fall through: try splitting Im only.
    for (const Rational& fr : fracs) {
      const Rational mid = detail::r_add(b.im_interval().lower(),
                                         detail::r_mul(fr, detail::r_sub(b.im_interval().upper(),
                                                                         b.im_interval().lower())));
      if (mid == b.im_interval().lower() || mid == b.im_interval().upper()) continue;
      auto built = build_iv(b.im_interval().lower(), mid);
      if (built) {
        auto r = root_in_box(b.minpoly(), b.re_interval(), *built, limits);
        if (r.ok) { b = r.value; return true; }
      }
      built = build_iv(mid, b.im_interval().upper());
      if (built) {
        auto r = root_in_box(b.minpoly(), b.re_interval(), *built, limits);
        if (r.ok) { b = r.value; return true; }
      }
    }
    return false;
  }
  if (b.interval().is_point()) return false;
  for (const Rational& fr : fracs) {
    const Rational mid = detail::r_add(b.interval().lower(),
                                       detail::r_mul(fr, detail::r_sub(b.interval().upper(),
                                                                       b.interval().lower())));
    if (mid == b.interval().lower() || mid == b.interval().upper()) continue;
    auto r = root_in_interval(b.minpoly(), b.interval().lower(), mid, limits);
    if (r.ok) { b = r.value; return true; }
    r = root_in_interval(b.minpoly(), mid, b.interval().upper(), limits);
    if (r.ok) { b = r.value; return true; }
  }
  return false;
}

bool refine_until_im_sign(Number& b, const Limits& limits) {
  for (int i = 0; i < 200; ++i) {
    if (b.has_complex_box()) {
      if (b.im_interval().lower() > Rational{}) return true;
      if (b.im_interval().upper() < Rational{}) return true;
      if (b.im_interval().is_point()) return true;
    }
    if (!refine_candidate_once(b, limits)) return false;
  }
  return false;
}


// Enumerate distinct complex roots of p, factoring first so that
// degree-1 factors (rational roots) are handled directly: the
// existing roots_complex is unreliable on polynomials with rational
// roots (its factor_for_box step rejects point boxes).
Result<std::vector<Number>> enumerate_roots(const QPoly& p, const Limits& limits) {
  QPoly poly = p;
  detail::trim(poly);
  if (poly.empty() || poly.size() <= 1) return Result<std::vector<Number>>::make_ok({});
  std::vector<Number> out;
  for (const auto& [sf, mult] : detail::squarefree_decomp(poly)) {
    (void)mult;
    if (sf.size() <= 1) continue;
    auto facs = detail::factor_squarefree_q(sf, limits);
    if (!facs)
      return Result<std::vector<Number>>::make_err(ErrorCode::UnknownIrreducibility,
                                                   "nth_root: factor proof failed");
    for (const QPoly& f : *facs) {
      if (f.size() == 2) {
        auto root = detail::r_div(detail::r_neg(f[0]), f[1]);
        if (!root)
          return Result<std::vector<Number>>::make_err(ErrorCode::InternalInvariant,
                                                       "nth_root: bad linear factor");
        out.push_back(from_rational_number(*root));
      } else {
        auto rc = roots_complex(f, limits);
        if (!rc.ok) return err_as<std::vector<Number>>(rc);
        for (auto& n : rc.value) out.push_back(std::move(n));
      }
    }
  }
  return Result<std::vector<Number>>::make_ok(std::move(out));
}

// Certified isolating box of the specific root `a` of its own minpoly:
// find a leaf of roots_complex(m_a) whose box intersects `a`'s box in a
// way that root_in_box / root_in_interval certifies, and return that leaf.
Result<Box> identify_target_box(const Number& a, const Limits& limits) {
  const auto leaves = enumerate_roots(a.minpoly(), limits);
  if (!leaves.ok) return err_as<Box>(leaves);
  for (const Number& leaf : leaves.value) {
    if (a.has_complex_box()) {
      const Rational lo_re = std::max(a.re_interval().lower(), leaf.re_interval().lower());
      const Rational hi_re = std::min(a.re_interval().upper(), leaf.re_interval().upper());
      const Rational lo_im = std::max(a.im_interval().lower(), leaf.im_interval().lower());
      const Rational hi_im = std::min(a.im_interval().upper(), leaf.im_interval().upper());
      if (!(lo_re < hi_re) || !(lo_im < hi_im)) continue;
      auto built_re = build_iv(lo_re, hi_re);
      auto built_im = build_iv(lo_im, hi_im);
      if (!built_re || !built_im) continue;
      auto check = root_in_box(a.minpoly(), *built_re, *built_im, limits);
      if (check.ok) return Result<Box>::make_ok(Box{leaf.re_interval(), leaf.im_interval()});
    } else {
      const auto real = is_real(leaf);
      if (!real.ok || !real.value) continue;
      const Rational lo = std::max(a.interval().lower(), leaf.re_interval().lower());
      const Rational hi = std::min(a.interval().upper(), leaf.re_interval().upper());
      if (!(lo < hi)) continue;
      auto check = root_in_interval(a.minpoly(), lo, hi, limits);
      if (check.ok) return Result<Box>::make_ok(Box{leaf.re_interval(), leaf.im_interval()});
    }
  }
  return Result<Box>::make_err(ErrorCode::BudgetExceeded,
                               "nth_root: cannot identify isolating box of target root");
}

struct CertState {
  bool have_target = false;
  Box target;
};
enum class CertOutcome { Certified, Disjoint, BudgetExceeded };

CertOutcome certify_power(Number& b, const Number& a, std::uint32_t n,
                          CertState& state, const Limits& limits) {
  if (is_rational_number(a)) return CertOutcome::Certified;  // unique root of t-a0
  if (!state.have_target) {
    auto t = identify_target_box(a, limits);
    if (!t.ok) return CertOutcome::BudgetExceeded;
    state.target = t.value;
    state.have_target = true;
  }
  constexpr int kMaxIter = 200;
  for (int iter = 0; iter < kMaxIter; ++iter) {
    const Box bb = box_of(b);
    const CInterval enc = power_enclosure(bb, n);
    if (interval_subset(enc.re, state.target.re) && interval_subset(enc.im, state.target.im))
      return CertOutcome::Certified;
    if (intervals_disjoint_le(enc.re, state.target.re) ||
        intervals_disjoint_le(enc.im, state.target.im))
      return CertOutcome::Disjoint;
    if (!refine_candidate_once(b, limits)) return CertOutcome::BudgetExceeded;
  }
  return CertOutcome::BudgetExceeded;
}

// Factor m_a(t^n) into certified irreducible factors.
Result<std::vector<QPoly>> factor_annihilator(const QPoly& ma, std::uint32_t n,
                                              const Limits& limits) {
  const std::uint32_t deg = static_cast<std::uint32_t>(ma.size() - 1);
  if (static_cast<std::uint64_t>(deg) * n > limits.max_degree)
    return Result<std::vector<QPoly>>::make_err(ErrorCode::BudgetExceeded,
                                                "nth_root: degree of m_a(t^n) exceeds budget");
  QPoly q(static_cast<std::size_t>(deg) * n + 1, Rational{});
  for (std::size_t k = 0; k < ma.size(); ++k) q[k * n] = ma[k];
  detail::trim(q);
  if (q.empty() || q.size() <= 1)
    return Result<std::vector<QPoly>>::make_err(ErrorCode::InvalidPolynomial,
                                                "nth_root: degenerate annihilator");
  detail::WorkGuard guard{limits};
  if (!guard.coeff_bits_ok(q))
    return Result<std::vector<QPoly>>::make_err(ErrorCode::BudgetExceeded,
                                                "nth_root: coefficient bits exceed budget");
  std::vector<QPoly> out;
  for (const auto& [sf, mult] : detail::squarefree_decomp(q)) {
    (void)mult;
    if (sf.size() <= 1) continue;
    auto facs = detail::factor_squarefree_q(sf, limits);
    if (!facs)
      return Result<std::vector<QPoly>>::make_err(ErrorCode::UnknownIrreducibility,
                                                  "nth_root: factorization proof failed");
    for (const QPoly& f : *facs) {
      if (std::find(out.begin(), out.end(), f) == out.end()) out.push_back(f);
    }
  }
  if (out.empty())
    return Result<std::vector<QPoly>>::make_err(ErrorCode::InvalidPolynomial,
                                                "nth_root: no factors found");
  return Result<std::vector<QPoly>>::make_ok(std::move(out));
}

// Determinant (Gaussian elimination over Q; determinant is unchanged by
// row_r -= factor * row_pivot, so it is the product of pivots up to sign).
Rational determinant_q(std::vector<std::vector<Rational>> m) {
  const std::size_t n = m.empty() ? 0 : m[0].size();
  if (n == 0) return Rational{1};
  Rational det{1};
  int sign = 1;
  for (std::size_t col = 0, row = 0; col < n && row < n; ++col, ++row) {
    std::size_t piv = row;
    while (piv < n && m[piv][col].is_zero()) ++piv;
    if (piv >= n) return Rational{};
    if (piv != row) { std::swap(m[piv], m[row]); sign = -sign; }
    det = detail::r_mul(det, m[row][col]);
    const Rational piv_val = m[row][col];
    for (std::size_t r = row + 1; r < n; ++r) {
      if (m[r][col].is_zero()) continue;
      auto factor = detail::r_div(m[r][col], piv_val);
      if (!factor) return Rational{};
      for (std::size_t c = col; c < n; ++c)
        m[r][c] = detail::r_sub(m[r][c], detail::r_mul(*factor, m[row][c]));
    }
  }
  return sign > 0 ? det : detail::r_neg(det);
}

// Solve a square rational linear system (Gaussian elimination with row
// pivoting); nullopt when singular.
std::optional<std::vector<Rational>> solve_linear(
    std::vector<std::vector<Rational>> a, std::vector<Rational> rhs) {
  const std::size_t n = a.size();
  if (n == 0 || rhs.size() != n) return std::nullopt;
  std::vector<std::vector<Rational>> m(n, std::vector<Rational>(n + 1));
  for (std::size_t i = 0; i < n; ++i) {
    for (std::size_t j = 0; j < n; ++j) m[i][j] = a[i][j];
    m[i][n] = rhs[i];
  }
  for (std::size_t col = 0, row = 0; col < n && row < n; ++col, ++row) {
    std::size_t piv = row;
    while (piv < n && m[piv][col].is_zero()) ++piv;
    if (piv >= n) return std::nullopt;
    std::swap(m[piv], m[row]);
    const Rational piv_val = m[row][col];
    for (std::size_t c = col; c <= n; ++c) m[row][c] = detail::r_div(m[row][c], piv_val).value_or(Rational{});
    for (std::size_t r = 0; r < n; ++r) {
      if (r == row || m[r][col].is_zero()) continue;
      const Rational factor = m[r][col];
      for (std::size_t c = col; c <= n; ++c)
        m[r][c] = detail::r_sub(m[r][c], detail::r_mul(factor, m[row][c]));
    }
  }
  std::vector<Rational> x(n);
  for (std::size_t i = 0; i < n; ++i) x[i] = m[i][n];
  return x;
}

Rational sylvester_resultant(const QPoly& A, const QPoly& B) {
  const std::size_t da = A.size() - 1;
  const std::size_t db = B.size() - 1;
  std::vector<Rational> Adesc(A.rbegin(), A.rend());
  std::vector<Rational> Bdesc(B.rbegin(), B.rend());
  const std::size_t sz = da + db;
  std::vector<std::vector<Rational>> m(sz, std::vector<Rational>(sz, Rational{}));
  for (std::size_t i = 0; i < db; ++i) {
    const std::size_t shift = db - 1 - i;
    for (std::size_t j = 0; j <= da; ++j) m[i][shift + j] = Adesc[j];
  }
  for (std::size_t i = 0; i < da; ++i) {
    const std::size_t shift = da - 1 - i;
    for (std::size_t j = 0; j <= db; ++j) m[db + i][shift + j] = Bdesc[j];
  }
  return determinant_q(std::move(m));
}

// Polynomial P(w) whose roots include w = b/zeta (up) or w = b*zeta
// (low), by resultant interpolation: evaluate the Sylvester resultant
// of Phi_{2n}(zeta) and f(w*zeta) (up) resp. zeta^d f(w/zeta) (low) at
// enough nonzero rational w, then interpolate over Q. Exact.
std::optional<QPoly> resultant_w_poly(const QPoly& phi, const QPoly& f, bool up) {
  const std::size_t da = phi.size() - 1;
  const std::size_t d = f.size() - 1;
  if (da == 0 || d == 0) return std::nullopt;
  const std::size_t M = da * d + 1;
  std::vector<std::vector<Rational>> vand(M, std::vector<Rational>(M));
  std::vector<Rational> rhs(M);
  for (std::size_t i = 0; i < M; ++i) {
    const Rational x(static_cast<long long>(i + 1));
    Rational power{1};
    for (std::size_t j = 0; j < M; ++j) {
      vand[i][j] = power;
      power = detail::r_mul(power, x);
    }
    QPoly B(d + 1, Rational{});
    if (up) {
      for (std::size_t k = 0; k <= d; ++k) {
        Rational xpow{1};
        for (std::size_t e = 0; e < k; ++e) xpow = detail::r_mul(xpow, x);
        B[k] = detail::r_mul(f[k], xpow);
      }
    } else {
      for (std::size_t k = 0; k <= d; ++k) {
        Rational xpow{1};
        for (std::size_t e = 0; e < k; ++e) xpow = detail::r_mul(xpow, x);
        B[d - k] = detail::r_mul(f[k], xpow);
      }
    }
    detail::trim(B);
    if (B.size() != d + 1) return std::nullopt;  // degree drop: should not happen for x != 0
    rhs[i] = sylvester_resultant(phi, B);
  }
  auto sol = solve_linear(std::move(vand), std::move(rhs));
  if (!sol) return std::nullopt;
  QPoly P = std::move(*sol);
  detail::trim(P);
  if (P.empty()) return std::nullopt;
  return P;
}

// Exact sign of Im(w), w = b/zeta (up) or b*zeta (low), via a certified
// root of the resultant polynomial P. Returns 0/+-1; sets budget_fail.
int decide_im_sign_w(Number& b, Number& zeta, bool up, const Limits& limits,
                     bool& budget_fail) {
  budget_fail = false;
  auto P = resultant_w_poly(zeta.minpoly(), b.minpoly(), up);
  if (!P) { budget_fail = true; return 0; }
  auto leaves = enumerate_roots(*P, limits);
  if (!leaves.ok) { budget_fail = true; return 0; }
  for (int iter = 0; iter < 80; ++iter) {
    CInterval enc;
    if (up) {
      const Box zb = box_of(zeta);
      const CInterval conj_z{zb.re, zb.im.neg()};
      enc = c_mul(CInterval{box_of(b).re, box_of(b).im}, conj_z);
    } else {
      enc = c_mul(CInterval{box_of(b).re, box_of(b).im}, CInterval{box_of(zeta).re, box_of(zeta).im});
    }
    for (const Number& leaf : leaves.value) {
      if (leaf.point_exact() && !leaf.has_complex_box()) {
        // Rational root of P: w is this point only if the enclosure
        // contains it and is disjoint from every other leaf's box.
        const Rational v = leaf.interval().lower();
        if (!(enc.re.lower() <= v && v <= enc.re.upper() && enc.im.lower() <= Rational{} &&
              Rational{} <= enc.im.upper()))
          continue;
        bool others_disjoint = true;
        for (const Number& other : leaves.value) {
          if (&other == &leaf) continue;
          const Box ob = box_of(other);
          if (!intervals_disjoint_le(enc.re, ob.re) && !intervals_disjoint_le(enc.im, ob.im))
            others_disjoint = false;
        }
        if (!others_disjoint) continue;
        return 0;  // w is real (a rational point)
      }
      const Rational lo_re = std::max(enc.re.lower(), leaf.re_interval().lower());
      const Rational hi_re = std::min(enc.re.upper(), leaf.re_interval().upper());
      const Rational lo_im = std::max(enc.im.lower(), leaf.im_interval().lower());
      const Rational hi_im = std::min(enc.im.upper(), leaf.im_interval().upper());
      if (!(lo_re < hi_re) || !(lo_im < hi_im)) continue;
      auto br = build_iv(lo_re, hi_re);
      auto bi = build_iv(lo_im, hi_im);
      if (!br || !bi) continue;
      auto w = root_in_box(*P, *br, *bi, limits);
      if (!w.ok) continue;
      Number wn = w.value;
      auto real = is_real(wn);
      if (!real.ok) { budget_fail = true; return 0; }
      if (real.value) return 0;
      if (!refine_until_im_sign(wn, limits)) { budget_fail = true; return 0; }
      if (wn.im_interval().lower() > Rational{}) return 1;
      if (wn.im_interval().upper() < Rational{}) return -1;
      budget_fail = true;
      return 0;
    }
    if (!refine_candidate_once(b, limits) && !refine_candidate_once(zeta, limits)) {
      budget_fail = true;
      return 0;
    }
  }
  budget_fail = true;
  return 0;
}

enum class SectorOutcome { Pass, Fail, BudgetExceeded };

SectorOutcome sector_check(Number& b, Number& zeta, std::uint32_t n, const Limits& limits) {
  if (n == 2) {
    // d- == -d+: cross_low == -cross_up. The sector is Re > 0, plus
    // the positive imaginary axis (cross_up == 0 and Im(b) > 0).
    for (int iter = 0; iter < 8; ++iter) {
      const Box bb = box_of(b);
      const Box zb = box_of(zeta);
      const RationalInterval cross_up = zb.re.mul(bb.im).sub(zb.im.mul(bb.re));
      if (cross_up.upper() < Rational{}) return SectorOutcome::Pass;
      if (cross_up.lower() > Rational{}) return SectorOutcome::Fail;
      if (!refine_candidate_once(b, limits)) break;
    }
    bool fail_b = false;
    const int up_sign = decide_im_sign_w(b, zeta, true, limits, fail_b);
    if (fail_b) return SectorOutcome::BudgetExceeded;
    if (up_sign < 0) return SectorOutcome::Pass;
    if (up_sign > 0) return SectorOutcome::Fail;
    if (!refine_until_im_sign(b, limits)) return SectorOutcome::BudgetExceeded;
    return b.im_interval().lower() > Rational{} ? SectorOutcome::Pass : SectorOutcome::Fail;
  }
  for (int iter = 0; iter < 10; ++iter) {
    const Box bb = box_of(b);
    const Box zb = box_of(zeta);
    const RationalInterval cross_up_re = zb.re.mul(bb.im);
    const RationalInterval cross_up_im = zb.im.mul(bb.re);
    const RationalInterval cross_up = cross_up_re.sub(cross_up_im);
    const RationalInterval cross_low = zb.re.mul(bb.im).add(zb.im.mul(bb.re));
    if (cross_up.upper() <= Rational{} && cross_low.lower() > Rational{})
      return SectorOutcome::Pass;
    if (cross_up.lower() > Rational{} || cross_low.upper() <= Rational{})
      return SectorOutcome::Fail;
    const bool refined_b = refine_candidate_once(b, limits);
    const bool refined_z = refine_candidate_once(zeta, limits);
    if (!refined_b && !refined_z) break;
  }
  // Exact fallback: decide both Im signs through resultant roots.
  bool fail_b = false;
  const int up_sign = decide_im_sign_w(b, zeta, true, limits, fail_b);
  if (fail_b) return SectorOutcome::BudgetExceeded;
  fail_b = false;
  const int low_sign = decide_im_sign_w(b, zeta, false, limits, fail_b);
  if (fail_b) return SectorOutcome::BudgetExceeded;
  return (up_sign <= 0 && low_sign > 0) ? SectorOutcome::Pass : SectorOutcome::Fail;
}

// zeta = exp(i*pi/n): primitive 2n-th root of smallest positive angle.
Result<Number> zeta_ray(std::uint32_t n, const Limits& limits) {
  if (n == 1) return Result<Number>::make_ok(from_rational_number(Rational{-1}));
  auto phi = cyclotomic(2 * n, limits);
  if (!phi.ok) return err_as<Number>(phi);
  auto roots = enumerate_roots(phi.value, limits);
  if (!roots.ok) return err_as<Number>(roots);
  std::vector<Number> positive;
  for (Number leaf : roots.value) {
    for (int i = 0; i < 60 && leaf.im_interval().lower() <= Rational{} &&
         leaf.im_interval().upper() >= Rational{}; ++i) {
      if (!refine_candidate_once(leaf, limits)) break;
    }
    if (leaf.im_interval().lower() > Rational{}) positive.push_back(leaf);
  }
  if (positive.empty())
    return Result<Number>::make_err(ErrorCode::BudgetExceeded, "nth_root: zeta ray selection failed");
  // Smallest positive angle has the largest Re among Im>0 roots.
  for (int round = 0; round < 60; ++round) {
    Number* best = nullptr;
    bool separated = true;
    for (auto& cand : positive) {
      bool above_all = true;
      for (auto& other : positive) {
        if (&other == &cand) continue;
        if (cand.re_interval().lower() > other.re_interval().upper()) continue;
        above_all = false;
      }
      if (above_all) { best = &cand; break; }
    }
    if (best) return Result<Number>::make_ok(*best);
    (void)separated;
    bool any = false;
    for (auto& cand : positive) any = refine_candidate_once(cand, limits) || any;
    if (!any) break;
  }
  return Result<Number>::make_err(ErrorCode::BudgetExceeded, "nth_root: zeta ray separation failed");
}

bool selector_compatible(Number& b, const Number& selector, const Limits& limits) {
  if (b.minpoly() != selector.minpoly()) return false;
  if (selector.has_complex_box()) {
    for (int iter = 0; iter < 80; ++iter) {
      const Box bb = box_of(b);
      const Box sb{selector.re_interval(), selector.im_interval()};
      if (box_disjoint(bb, sb)) return false;
      if (box_subset(bb, sb)) return true;
      if (!refine_candidate_once(b, limits)) return false;
    }
    return false;
  }
  const auto real = is_real(b);
  if (!real.ok || !real.value) return false;
  for (int iter = 0; iter < 80; ++iter) {
    const RationalInterval bre = box_of(b).re;
    if (intervals_disjoint_le(bre, selector.interval())) return false;
    if (interval_subset(bre, selector.interval())) return true;
    if (!refine_candidate_once(b, limits)) return false;
  }
  return false;
}

Result<Number> nth_root_impl(const Number& a, std::uint32_t n, BranchPolicy policy,
                             const std::optional<Number>& selector, const Limits& limits) {
  if (!a.valid())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "nth_root: invalid number");
  if (n == 0)
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "nth_root: n must be >= 1");
  if (is_zero_number(a)) {
    if (policy == BranchPolicy::ExplicitRoot && selector && !is_zero_number(*selector))
      return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                      "nth_root: selector is not zero for a == 0");
    return Result<Number>::make_ok(from_rational_number(Rational{}));
  }
  if (policy == BranchPolicy::RealRoot) {
    if (a.has_complex_box()) {
      auto real = is_real(a);
      if (!real.ok) return err_as<Number>(real);
      if (!real.value)
        return Result<Number>::make_err(ErrorCode::NotReal, "nth_root: no real root (a is non-real)");
    }
    auto sg = sign(a);
    if (!sg.ok) return err_as<Number>(sg);
    if ((n % 2u) == 0 && sg.value < 0)
      return Result<Number>::make_err(ErrorCode::NotReal, "nth_root: no real root (even root of negative)");
  }
  auto factors = factor_annihilator(a.minpoly(), n, limits);
  if (!factors.ok) return err_as<Number>(factors);
  CertState state;
  std::optional<Number> zeta;
  for (const QPoly& f : factors.value) {
    std::vector<Number> candidates;
    if (policy == BranchPolicy::RealRoot) {
      auto rr = roots_real(f, limits);
      if (!rr.ok) return err_as<Number>(rr);
      for (const auto& r : rr.value) candidates.push_back(r.number);
    } else if (f.size() == 2) {
      // Degree-1 factor: rational root. (roots_complex is not reliable
      // for linear factors in the existing library.)
      auto root = detail::r_div(detail::r_neg(f[0]), f[1]);
      if (!root)
        return Result<Number>::make_err(ErrorCode::InternalInvariant, "nth_root: bad linear factor");
      candidates.push_back(from_rational_number(*root));
    } else {
      auto rc = roots_complex(f, limits);
      if (!rc.ok) return err_as<Number>(rc);
      candidates = std::move(rc.value);
    }
    for (Number& cand : candidates) {
      if (policy == BranchPolicy::RealRoot) {
        auto sg = sign(cand);
        if (!sg.ok) return err_as<Number>(sg);
        if ((n % 2u) == 0 && sg.value < 0) continue;
        if ((n % 2u) == 1) {
          auto sga = sign(a);
          if (!sga.ok) return err_as<Number>(sga);
          if (sg.value != sga.value) continue;
        }
      }
      const CertOutcome cert = certify_power(cand, a, n, state, limits);
      if (cert == CertOutcome::BudgetExceeded)
        return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                        "nth_root: power certification budget exhausted");
      if (cert == CertOutcome::Disjoint) continue;
      if (policy == BranchPolicy::RealRoot) return Result<Number>::make_ok(cand);
      if (policy == BranchPolicy::PrincipalComplex) {
        if (n == 1) return Result<Number>::make_ok(cand);
        if (!zeta) {
          auto z = zeta_ray(n, limits);
          if (!z.ok) return err_as<Number>(z);
          zeta = z.value;
        }
        Number zb = *zeta;
        switch (sector_check(cand, zb, n, limits)) {
          case SectorOutcome::Pass: return Result<Number>::make_ok(cand);
          case SectorOutcome::Fail: break;
          case SectorOutcome::BudgetExceeded:
            return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                            "nth_root: sector certification budget exhausted");
        }
      } else {  // ExplicitRoot
        if (selector && selector_compatible(cand, *selector, limits))
          return Result<Number>::make_ok(cand);
      }
    }
  }
  if (policy == BranchPolicy::RealRoot)
    return Result<Number>::make_err(ErrorCode::NotReal, "nth_root: no real root certified");
  if (policy == BranchPolicy::ExplicitRoot)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                    "nth_root: no root compatible with selector");
  return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                  "nth_root: no principal root certified");
}

// Integer power of a complex-box Number via Element arithmetic and
// box identification of the result's minpoly (the existing
// pow(Number, int64_t) canonicalization does not handle complex boxes).
Result<Number> pow_int_complex_number(const Number& a, std::int64_t exponent,
                                      const Limits& limits) {
  auto f = make_field(a.minpoly(), limits);
  if (!f.ok) return err_as<Number>(f);
  auto e0 = from_coefficients(f.value, a.coefficients(), limits);
  if (!e0.ok) return err_as<Number>(e0);
  auto e = algebraic::pow(e0.value, exponent);
  if (!e.ok) return err_as<Number>(e);
  auto rat = as_rational(e.value);
  if (!rat.ok) return err_as<Number>(rat);
  if (rat.value) return Result<Number>::make_ok(from_rational_number(*rat.value));
  auto mp = minpoly(e.value);
  if (!mp.ok) return err_as<Number>(mp);
  auto leaves = enumerate_roots(mp.value, limits);
  if (!leaves.ok) return err_as<Number>(leaves);
  Number cur = a;
  for (int iter = 0; iter < 120; ++iter) {
    const CInterval enc = eval_poly_box(e.value.coefficients(), box_of(cur));
    for (const Number& leaf : leaves.value) {
      if (leaf.point_exact() && !leaf.has_complex_box()) {
        // Rational root of P: w is this point only if the enclosure
        // contains it and is disjoint from every other leaf's box.
        const Rational v = leaf.interval().lower();
        if (!(enc.re.lower() <= v && v <= enc.re.upper() && enc.im.lower() <= Rational{} &&
              Rational{} <= enc.im.upper()))
          continue;
        bool others_disjoint = true;
        for (const Number& other : leaves.value) {
          if (&other == &leaf) continue;
          const Box ob = box_of(other);
          if (!intervals_disjoint_le(enc.re, ob.re) && !intervals_disjoint_le(enc.im, ob.im))
            others_disjoint = false;
        }
        if (!others_disjoint) continue;
        return Result<Number>::make_ok(from_rational_number(v));
      }
      const Rational lo_re = std::max(enc.re.lower(), leaf.re_interval().lower());
      const Rational hi_re = std::min(enc.re.upper(), leaf.re_interval().upper());
      const Rational lo_im = std::max(enc.im.lower(), leaf.im_interval().lower());
      const Rational hi_im = std::min(enc.im.upper(), leaf.im_interval().upper());
      if (!(lo_re < hi_re) || !(lo_im < hi_im)) continue;
      auto br = build_iv(lo_re, hi_re);
      auto bi = build_iv(lo_im, hi_im);
      if (!br || !bi) continue;
      auto r = root_in_box(mp.value, *br, *bi, limits);
      if (r.ok) return Result<Number>::make_ok(r.value);
    }
    if (!refine_candidate_once(cur, limits)) break;
  }
  return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                  "pow: complex integer power identification budget exhausted");
}

Result<Number> pow_int_number(const Number& a, const Integer& exponent, const Limits& limits) {
  if (!exponent.fits_long_long())
    return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                    "pow: exponent does not fit int64_t");
  const std::int64_t exp = exponent.to_long_long();
  if (a.has_complex_box()) return pow_int_complex_number(a, exp, limits);
  return pow(a, exp);
}

bool integer_to_uint64(const Integer& v, std::uint64_t& out) {
  const std::string digits = v.to_decimal();
  std::uint64_t acc = 0;
  for (char c : digits) {
    if (c < '0' || c > '9') return false;
    const std::uint64_t d = static_cast<std::uint64_t>(c - '0');
    if (acc > (std::numeric_limits<std::uint64_t>::max() - d) / 10) return false;
    acc = acc * 10 + d;
  }
  out = acc;
  return true;
}

}  // namespace

Result<Number> nth_root(const Number& a, std::uint32_t n, BranchPolicy policy,
                        const Limits& limits) {
  return nth_root_impl(a, n, policy, std::nullopt, limits);
}

Result<Number> nth_root(const Number& a, std::uint32_t n, const Number& selector,
                        const Limits& limits) {
  return nth_root_impl(a, n, BranchPolicy::ExplicitRoot, selector, limits);
}

Result<Number> pow(const Number& a, const Rational& exponent, BranchPolicy policy,
                   const Limits& limits) {
  if (!a.valid())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "pow: invalid number");
  if (exponent.is_zero()) {
    if (is_zero_number(a))
      return Result<Number>::make_err(ErrorCode::DivisionByZero, "pow: 0^0 in rational pow");
    return Result<Number>::make_ok(from_rational_number(Rational{1}));
  }
  if (is_zero_number(a)) {
    if (exponent.is_negative())
      return Result<Number>::make_err(ErrorCode::DivisionByZero, "pow: zero to negative power");
    return Result<Number>::make_ok(from_rational_number(Rational{}));
  }
  std::uint64_t q64 = 0;
  if (!integer_to_uint64(exponent.denominator(), q64) || q64 == 0 ||
      q64 > std::numeric_limits<std::uint32_t>::max())
    return Result<Number>::make_err(ErrorCode::BudgetExceeded, "pow: denominator exceeds uint32_t");
  const std::uint32_t q = static_cast<std::uint32_t>(q64);
  if (q == 1) return pow_int_number(a, exponent.numerator(), limits);
  auto root = nth_root(a, q, policy, limits);
  if (!root.ok) return err_as<Number>(root);
  return pow_int_number(root.value, exponent.numerator(), limits);
}

}  // namespace symmath::algebraic
