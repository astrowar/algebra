// Phase C: certified complex root isolation over Q.
//
// Method (rigorous; no floating point anywhere in a proof):
//   * Root count in a rational rectangle by the ARGUMENT PRINCIPLE:
//         N = (1 / 2*pi*i) * contour integral of p'(z)/p(z) dz
//     computed with exact rational interval arithmetic over the four
//     boundary edges. Each edge is adaptively subdivided; the interval
//     for p'/p over a sub-segment is obtained by Horner evaluation with
//     complex intervals (a square interval, not a generic mul, is used
//     for |p|^2 so the denominator enclosure is tight). A sub-segment
//     whose p-interval may contain 0 is refined, never guessed. The
//     accumulated interval proves N when it lies strictly between two
//     half-multiples of 2*pi (with rational bounds
//     3.1415926535 < pi < 3.1415926536). If no integer is proved the
//     count is Unknown -- subdivision, not approximation, continues.
//   * Boundary-root detection is exact: on an edge y = y0 (or x = x0)
//     p(x + i*y0) = U(x) + i*V(x) with real rational polynomials U, V;
//     a boundary root exists iff gcd(U, V) has a root in the edge
//     interval, decided by Sturm counting of the gcd.
//   * Isolation: recursive rectangle subdivision from a Cauchy box
//     (count == 0 prune, count == 1 leaf, count >= 2 split). Split
//     positions are tried in a fixed fraction list, skipping any split
//     whose children have a boundary root. No Durand-Kerner / Newton
//     iteration is used at all in this file, let alone for certification.
//   * Multiplicities come from the squarefree decomposition; distinct
//     roots are exactly the degree of the squarefree part. Ordering of
//     roots_complex is certified by interval disjointness in Re, or
//     (when Re intervals touch) in Im -- never by floating point.
//   * The irreducible factor (minpoly) of a root in a box is found by
//     counting each factor of the squarefree part in the box; exactly
//     one factor must have count 1.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <deque>
#include <cstdio>
#include <cstdlib>
#if !defined(NDEBUG)
#include <iostream>  // só dumps de debug (env-gated); Release não puxa iostream
#endif
#include <cstdint>
#include <utility>
#include <vector>

namespace symmath::algebraic::detail {
namespace {

// ------------------------------------------------------------ intervals ---
RationalInterval ri(const Rational& lo, const Rational& hi) {
  const auto built = RationalInterval::build(lo, hi);
  return built ? *built : RationalInterval{};
}
Rational mid_rat(const Rational& a, const Rational& b) {
  return *r_div(r_add(a, b), Rational{2});
}

struct CInterval {
  RationalInterval re;
  RationalInterval im;
};
CInterval c_zero() { return CInterval{ri(Rational{}, Rational{}), ri(Rational{}, Rational{})}; }
CInterval c_add(const CInterval& a, const CInterval& b) {
  return CInterval{a.re.add(b.re), a.im.add(b.im)};
}
CInterval c_mul(const CInterval& a, const CInterval& b) {
  return CInterval{a.re.mul(b.re).sub(a.im.mul(b.im)),
                   a.re.mul(b.im).add(a.im.mul(b.re))};
}
RationalInterval square_interval(const RationalInterval& a) {
  if (a.lower() >= Rational{})
    return ri(r_mul(a.lower(), a.lower()), r_mul(a.upper(), a.upper()));
  if (a.upper() <= Rational{})
    return ri(r_mul(a.upper(), a.upper()), r_mul(a.lower(), a.lower()));
  const Rational m = r_abs(a.lower()) > r_abs(a.upper()) ? r_abs(a.lower()) : r_abs(a.upper());
  return ri(Rational{}, r_mul(m, m));
}
// Horner evaluation of a real polynomial over a complex interval box.
CInterval eval_cinterval(const QPoly& p, const RationalInterval& xr, const RationalInterval& yi) {
  CInterval z{xr, yi};
  CInterval result = c_zero();
  for (std::size_t k = p.size(); k-- > 0;) {
    result = c_mul(result, z);
    result.re = result.re.add(ri(p[k], p[k]));
  }
  return result;
}

// Division of complex intervals, sound: denominator is |B|^2 with tight
// square enclosures; nullopt when the enclosure may contain 0.
std::optional<CInterval> c_div(const CInterval& a, const CInterval& b) {
  const RationalInterval denom = square_interval(b.re).add(square_interval(b.im));
  if (denom.lower() <= Rational{}) return std::nullopt;
  const auto inv_lo = r_div(Rational{1}, denom.upper());
  const auto inv_hi = r_div(Rational{1}, denom.lower());
  if (!inv_lo || !inv_hi) return std::nullopt;
  const RationalInterval invd = ri(*inv_lo, *inv_hi);
  return CInterval{a.re.mul(b.re).add(a.im.mul(b.im)).mul(invd),
                   a.im.mul(b.re).sub(a.re.mul(b.im)).mul(invd)};
}

// --------------------------------------------------- exact complex eval ---
struct CRat {
  Rational re;
  Rational im;
};
CRat cr_add(const CRat& a, const CRat& b) { return CRat{r_add(a.re, b.re), r_add(a.im, b.im)}; }
CRat cr_mul(const CRat& a, const CRat& b) {
  return CRat{r_sub(r_mul(a.re, b.re), r_mul(a.im, b.im)),
              r_add(r_mul(a.re, b.im), r_mul(a.im, b.re))};
}
CRat cr_scale(const CRat& a, const Rational& s) { return CRat{r_mul(a.re, s), r_mul(a.im, s)}; }
bool cr_is_zero(const CRat& a) { return a.re.is_zero() && a.im.is_zero(); }
CRat eval_exact(const QPoly& p, const Rational& x, const Rational& y) {
  CRat z{x, y}, result{Rational{}, Rational{}};
  for (std::size_t k = p.size(); k-- > 0;) {
    result = cr_mul(result, z);
    result = cr_add(result, CRat{p[k], Rational{}});
  }
  return result;
}

CInterval c_mul_point(const CInterval& a, const CRat& c) {
  return CInterval{a.re.scale(c.re).sub(a.im.scale(c.im)),
                   a.re.scale(c.im).add(a.im.scale(c.re))};
}
// Centered (Taylor) interval evaluation: expand p about the exact
// midpoint of the box. The displacement interval is centred at 0, so
// interval powers stay tight even for higher degrees where plain Horner
// over the whole box overestimates p'/p by orders of magnitude.
CInterval eval_centered(const QPoly& poly, const RationalInterval& xr, const RationalInterval& yi) {
  const int degree = degree_of_poly(poly);
  if (degree < 0) return c_zero();
  const Rational xm = mid_rat(xr.lower(), xr.upper());
  const Rational ym = mid_rat(yi.lower(), yi.upper());
  std::vector<CRat> vals;
  QPoly cur = poly;
  for (int k = 0; k <= degree; ++k) {
    vals.push_back(cur.empty() ? CRat{Rational{}, Rational{}} : eval_exact(cur, xm, ym));
    cur = p_deriv(cur);
  }
  const Rational dx = *r_div(r_sub(xr.upper(), xr.lower()), Rational{2});
  const Rational dy = *r_div(r_sub(yi.upper(), yi.lower()), Rational{2});
  const CInterval w{ri(r_neg(dx), dx), ri(r_neg(dy), dy)};
  CInterval result = c_zero();
  CInterval power{ri(Rational{1}, Rational{1}), ri(Rational{}, Rational{})};
  Integer fact{1};
  for (int k = 0; k <= degree; ++k) {
    const auto cr = r_div(vals[k].re, Rational{fact});
    const auto ci = r_div(vals[k].im, Rational{fact});
    if (cr && ci) result = c_add(result, c_mul_point(power, CRat{*cr, *ci}));
    power = c_mul(power, w);
    fact = fact * Integer{k + 1};
  }
  return result;
}

// U + i*V for p(base + t*step) as polynomials in t (ascending).
std::pair<QPoly, QPoly> uv_for_edge(const QPoly& p, const CRat& base, const CRat& step) {
  QPoly u, v;
  std::vector<CRat> power{CRat{Rational{1}, Rational{}}};  // (base + t*step)^k
  for (std::size_t k = 0; k < p.size(); ++k) {
    if (u.size() < power.size()) u.resize(power.size(), Rational{});
    if (v.size() < power.size()) v.resize(power.size(), Rational{});
    for (std::size_t j = 0; j < power.size(); ++j) {
      u[j] = r_add(u[j], r_mul(p[k], power[j].re));
      v[j] = r_add(v[j], r_mul(p[k], power[j].im));
    }
    std::vector<CRat> next(power.size() + 1, CRat{Rational{}, Rational{}});
    for (std::size_t j = 0; j < power.size(); ++j) {
      next[j] = cr_add(next[j], cr_mul(power[j], base));
      next[j + 1] = cr_add(next[j + 1], cr_mul(power[j], step));
    }
    power = std::move(next);
  }
  trim(u);
  trim(v);
  return {std::move(u), std::move(v)};
}

bool gcd_has_root_closed(const QPoly& g, const Rational& lo, const Rational& hi,
                         const Limits& limits) {
  if (g.size() <= 1) return false;
  if (lo == hi) return p_eval(g, lo).is_zero();
  const auto chain_opt = build_sturm(g);
  if (!chain_opt) return true;  // conservative: refuse to certify absence
  const auto cnt = count_open(*chain_opt, lo, hi, limits);
  if (!cnt) return true;  // conservative
  const int total = *cnt + (p_eval(g, lo).is_zero() ? 1 : 0) +
                    (p_eval(g, hi).is_zero() ? 1 : 0);
  return total > 0;
}

bool boundary_root_exists(const QPoly& p, const RationalInterval& re,
                          const RationalInterval& im, const Limits& limits) {
  if (p.empty()) return false;
  struct Edge {
    CRat base;
    CRat step;
    Rational lo, hi;
  };
  const std::vector<Edge> edges = {
      {CRat{Rational{}, im.lower()}, CRat{Rational{1}, Rational{}}, re.lower(), re.upper()},  // bottom
      {CRat{Rational{}, im.upper()}, CRat{Rational{1}, Rational{}}, re.lower(), re.upper()},  // top
      {CRat{re.lower(), Rational{}}, CRat{Rational{}, Rational{1}}, im.lower(), im.upper()},  // left
      {CRat{re.upper(), Rational{}}, CRat{Rational{}, Rational{1}}, im.lower(), im.upper()},  // right
  };
  for (const Edge& e : edges) {
    const auto [u, v] = uv_for_edge(p, e.base, e.step);
    if (u.empty() && v.empty()) return true;  // identically zero on the edge
    const QPoly g = p_gcd_monic(u, v);
    #if !defined(NDEBUG)
    if (std::getenv("BOUND_DEBUG2") && e.base.im == Rational{-1} && e.step.re == Rational{1}) {
      auto dump = [](const char* nm, const QPoly& q){ std::cerr << nm << " size=" << q.size() << ": "; for (auto &c: q) std::cerr << c.numerator().to_decimal() << "/" << c.denominator().to_decimal() << " "; std::cerr << "\n"; };
      dump("U", u); dump("V", v); dump("G", g);
    }
    #endif
    #if !defined(NDEBUG)
    if (std::getenv("BOUND_DEBUG")) {
      std::cerr << "edge base(" << e.base.re.numerator().to_decimal() << "/" << e.base.re.denominator().to_decimal() << "," << e.base.im.numerator().to_decimal() << "/" << e.base.im.denominator().to_decimal() << ") step(" << e.step.re.numerator().to_decimal() << "," << e.step.im.numerator().to_decimal() << ") lo=" << e.lo.numerator().to_decimal() << "/" << e.lo.denominator().to_decimal() << " hi=" << e.hi.numerator().to_decimal() << "/" << e.hi.denominator().to_decimal() << " Udeg=" << (int)u.size() << " Vdeg=" << (int)v.size() << " gdeg=" << (int)g.size() << "\n";
    }
    #endif
    if (g.size() <= 1) continue;
    if (gcd_has_root_closed(g, e.lo, e.hi, limits)) return true;
  }
  return false;
}

// ------------------------------------------------------- argument count ---
struct EdgePiece {
  bool horizontal = true;
  Rational a, b;     // traversal order along the edge
  Rational fixed;    // y (horizontal) or x (vertical)
  bool computed = false;
  bool bad = false;
  CInterval integral{};
};

void compute_piece(const QPoly& p, const QPoly& dp, EdgePiece& piece) {
  piece.computed = true;
  piece.bad = false;  // split children inherit the parent's flag; recompute it
  #if !defined(NDEBUG)
  if (std::getenv("COMPLEX_DEBUG2")) {
    const RationalInterval xr0 = piece.horizontal ? ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b)) : ri(piece.fixed, piece.fixed);
    const RationalInterval yi0 = piece.horizontal ? ri(piece.fixed, piece.fixed) : ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b));
    const CInterval wp = eval_centered(p, xr0, yi0);
    std::cerr << "piece h=" << piece.horizontal << " a=" << piece.a.numerator().to_decimal() << "/" << piece.a.denominator().to_decimal() << " b=" << piece.b.numerator().to_decimal() << "/" << piece.b.denominator().to_decimal() << " fix=" << piece.fixed.numerator().to_decimal() << "/" << piece.fixed.denominator().to_decimal() << " p_re [" << wp.re.lower().numerator().to_decimal() << "/" << wp.re.lower().denominator().to_decimal() << "," << wp.re.upper().numerator().to_decimal() << "/" << wp.re.upper().denominator().to_decimal() << "] p_im [" << wp.im.lower().numerator().to_decimal() << "/" << wp.im.lower().denominator().to_decimal() << "," << wp.im.upper().numerator().to_decimal() << "/" << wp.im.upper().denominator().to_decimal() << "]\n";
  }
  #endif
  RationalInterval xr, yi;
  if (piece.horizontal) {
    xr = ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b));
    yi = ri(piece.fixed, piece.fixed);
  } else {
    xr = ri(piece.fixed, piece.fixed);
    yi = ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b));
  }
  const auto f = c_div(eval_centered(dp, xr, yi), eval_centered(p, xr, yi));
  if (!f) {
    piece.bad = true;
    #if !defined(NDEBUG)
    if (std::getenv("COMPLEX_DEBUG3")) {
      const CInterval wp = eval_centered(p, xr, yi);
      std::cerr << "BAD h=" << piece.horizontal << " a=" << piece.a.numerator().to_decimal() << "/" << piece.a.denominator().to_decimal() << " b=" << piece.b.numerator().to_decimal() << "/" << piece.b.denominator().to_decimal() << " fix=" << piece.fixed.numerator().to_decimal() << "/" << piece.fixed.denominator().to_decimal() << " p_re [" << wp.re.lower().numerator().to_decimal() << "/" << wp.re.lower().denominator().to_decimal() << "," << wp.re.upper().numerator().to_decimal() << "/" << wp.re.upper().denominator().to_decimal() << "] p_im [" << wp.im.lower().numerator().to_decimal() << "/" << wp.im.lower().denominator().to_decimal() << "," << wp.im.upper().numerator().to_decimal() << "/" << wp.im.upper().denominator().to_decimal() << "]\n";
    }
    #endif
    return;
  }
  const Rational delta = r_sub(piece.b, piece.a);
  if (piece.horizontal) {
    piece.integral = CInterval{f->re.scale(delta), f->im.scale(delta)};
  } else {
    piece.integral = CInterval{f->im.scale(r_neg(delta)), f->re.scale(delta)};
  }
}

std::optional<int> identify_count(const CInterval& total, int degree) {
  if (total.re.lower() > Rational{} || total.re.upper() < Rational{}) return std::nullopt;
  const Rational pi_lo{31415926535LL, 10000000000LL};
  const Rational pi_hi{31415926536LL, 10000000000LL};
  auto two_pi_times = [&](const Rational& t) {
    // Returns [lo, hi] enclosing 2*pi*t.
    if (!t.is_negative())
      return std::pair<Rational, Rational>{r_mul(Rational{2}, r_mul(pi_lo, t)),
                                            r_mul(Rational{2}, r_mul(pi_hi, t))};
    return std::pair<Rational, Rational>{r_mul(Rational{2}, r_mul(pi_hi, t)),
                                          r_mul(Rational{2}, r_mul(pi_lo, t))};
  };
  for (int n = 0; n <= degree; ++n) {
    const Rational t_minus{static_cast<long long>(2 * n - 1), 2LL};
    const Rational t_plus{static_cast<long long>(2 * n + 1), 2LL};
    const auto [lo_m, hi_m] = two_pi_times(t_minus);
    const auto [lo_p, hi_p] = two_pi_times(t_plus);
    (void)lo_m;
    (void)hi_p;
    if (total.im.lower() > hi_m && total.im.upper() < lo_p) return n;
  }
  return std::nullopt;
}

// Primary count: crossings of the positive real axis by p(boundary),
// processed in traversal order. A segment whose p-interval (centered
// evaluation) lies in the right half-plane (re > 0) can cross the ray
// at most once once monotonicity of arg(p) along the segment is proved
// by an interval for Im(p'/p * dz/dt) excluding 0. Segments not
// straddling the ray contribute 0. An endpoint on the ray is counted
// exactly once, by the segment starting at it, from the signs of Im(p)
// at points just before and just after it (not from a one-sided
// derivative: at a corner the argument can arrive along the ray and
// then leave it without crossing). Subdivision is in thirds. Falls
// back to the integral method below when monotonicity cannot be
// proved (e.g. a tangential ray crossing).
std::optional<int> count_roots_ray(const QPoly& p, const RationalInterval& re,
                                   const RationalInterval& im, const Limits& limits) {
  if (degree_of_poly(p) < 1) return std::nullopt;
  const QPoly dp = p_deriv(p);
  std::deque<EdgePiece> queue;
  const auto add_edge = [&](bool horizontal, const Rational& from, const Rational& to,
                            const Rational& fixed) {
    for (int k = 0; k < 3; ++k) {
      const Rational a = r_add(from, r_mul(r_sub(to, from), Rational{k, 3}));
      const Rational b = r_add(from, r_mul(r_sub(to, from), Rational{k + 1, 3}));
      queue.push_back(EdgePiece{horizontal, a, b, fixed, false, false, c_zero()});
    }
  };
  add_edge(true, re.lower(), re.upper(), im.lower());
  add_edge(false, im.lower(), im.upper(), re.upper());
  add_edge(true, re.upper(), re.lower(), im.upper());
  add_edge(false, im.upper(), im.lower(), re.lower());
  int total = 0;
  std::uint64_t processed = 0;
  EdgePiece last_processed;
  bool have_last = false;
  auto sign_of_im = [&](const Rational& x, const Rational& y) {
    return eval_exact(p, x, y).im.sign();
  };
  auto sign_before = [&](const EdgePiece& piece) {
    if (!have_last) {
      // First piece: predecessor is the last piece of the left edge,
      // approaching (re.lower(), im.lower()) from above.
      const Rational eps = *r_div(r_sub(im.upper(), im.lower()), Rational{12});
      return sign_of_im(re.lower(), r_add(im.lower(), eps));
    }
    const Rational prev_delta = r_sub(last_processed.b, last_processed.a);
    const Rational quarter = *r_div(prev_delta, Rational{4});
    Rational x, y;
    if (last_processed.horizontal) {
      x = r_sub(last_processed.b, quarter);
      y = last_processed.fixed;
    } else {
      x = last_processed.fixed;
      y = r_sub(last_processed.b, quarter);
    }
    (void)piece;
    return sign_of_im(x, y);
  };
  while (!queue.empty()) {
    #if !defined(NDEBUG)
    if (++processed > 20000) { if (std::getenv("RAY_DEBUG")) std::cerr << "ray TIMEOUT re[" << re.lower().numerator().to_decimal() << "/" << re.lower().denominator().to_decimal() << "," << re.upper().numerator().to_decimal() << "/" << re.upper().denominator().to_decimal() << "] im[" << im.lower().numerator().to_decimal() << "/" << im.lower().denominator().to_decimal() << "," << im.upper().numerator().to_decimal() << "/" << im.upper().denominator().to_decimal() << "]\n"; return std::nullopt; }
    #endif
    const EdgePiece piece = queue.front();
    queue.pop_front();
    RationalInterval xr, yi;
    if (piece.horizontal) {
      xr = ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b));
      yi = ri(piece.fixed, piece.fixed);
    } else {
      xr = ri(piece.fixed, piece.fixed);
      yi = ri(std::min(piece.a, piece.b), std::max(piece.a, piece.b));
    }
    const CInterval wp = eval_centered(p, xr, yi);
    if (wp.im.is_point() && wp.im.lower().is_zero()) {
      last_processed = piece;
      have_last = true;
      continue;  // p real on the whole piece: argument constant, no crossing here
    }
    const bool re_has_zero = wp.re.lower() <= Rational{} && Rational{} <= wp.re.upper();
    const bool im_has_zero = wp.im.lower() <= Rational{} && Rational{} <= wp.im.upper();
    if (re_has_zero && im_has_zero) {
      // p-interval may contain 0: subdivide (no claim yet).
    } else if (!im_has_zero || wp.re.upper() <= Rational{}) {
      last_processed = piece;
      have_last = true;
      continue;  // no positive-ray crossing in this piece
    } else if (wp.re.lower() > Rational{} && im_has_zero) {
      const auto f = c_div(eval_centered(dp, xr, yi), eval_centered(p, xr, yi));
      if (f) {
        const Rational delta = r_sub(piece.b, piece.a);
        const RationalInterval darg =
            piece.horizontal ? f->im.scale(delta) : f->re.scale(delta);
        if (darg.lower() > Rational{} || darg.upper() < Rational{}) {
          const Rational ax = piece.horizontal ? piece.a : piece.fixed;
          const Rational ay = piece.horizontal ? piece.fixed : piece.a;
          const Rational bx = piece.horizontal ? piece.b : piece.fixed;
          const Rational by = piece.horizontal ? piece.fixed : piece.b;
          const CRat wa = eval_exact(p, ax, ay);
          const CRat wb = eval_exact(p, bx, by);
          if (wa.im.is_zero() && wa.re.sign() > 0) {
            const Rational step = *r_div(delta, Rational{4});
            const Rational after_x = piece.horizontal ? r_add(ax, step) : ax;
            const Rational after_y = piece.horizontal ? ay : r_add(ay, step);
            const int before = sign_before(piece);
            const int after = sign_of_im(after_x, after_y);
            if (before < 0 && after > 0) ++total;
            else if (before > 0 && after < 0) --total;
          } else if (!wb.im.is_zero() && wa.im.is_negative() != wb.im.is_negative()) {
            total += darg.lower() > Rational{} ? 1 : -1;
          }
          last_processed = piece;
          have_last = true;
          continue;
        }
      }
      // not monotone enough: subdivide below
    } else {
      last_processed = piece;
      have_last = true;
      continue;
    }
    const auto third_opt = r_div(r_sub(piece.b, piece.a), Rational{3});
    if (!third_opt) return std::nullopt;
    const Rational third = *third_opt;
    if (third.is_zero()) return std::nullopt;
    for (int k = 0; k < 3; ++k) {
      EdgePiece child = piece;
      child.a = r_add(piece.a, r_mul(third, Rational{k}));
      child.b = r_add(piece.a, r_mul(third, Rational{k + 1}));
      child.computed = false;
      child.bad = false;
      queue.push_front(child);
      // Re-insert in order: push_front reversed, fix by rotating.
      // Simpler: rebuild order by moving the three to the front in order.
      // (Handled below by rebuilding the queue front segment.)
      break;
    }
    // Rebuild front three in traversal order.
    {
      std::vector<EdgePiece> front3;
      for (int k = 0; k < 3; ++k) {
        EdgePiece child = piece;
        child.a = r_add(piece.a, r_mul(third, Rational{k}));
        child.b = r_add(piece.a, r_mul(third, Rational{k + 1}));
        child.computed = false;
        child.bad = false;
        front3.push_back(child);
      }
      // The loop above pushed one child; remove it and push all three in order.
      queue.pop_front();
      for (int k = front3.size() - 1; k >= 0; --k) queue.push_front(front3[k]);
    }
  }
  #if !defined(NDEBUG)
  if (std::getenv("RAY_DEBUG")) std::cerr << "ray done re[" << re.lower().numerator().to_decimal() << "/" << re.lower().denominator().to_decimal() << "," << re.upper().numerator().to_decimal() << "/" << re.upper().denominator().to_decimal() << "] im[" << im.lower().numerator().to_decimal() << "/" << im.lower().denominator().to_decimal() << "," << im.upper().numerator().to_decimal() << "/" << im.upper().denominator().to_decimal() << "] -> " << total << "\n";
  #endif
  return total;
}

// Number of roots (with multiplicity) of p in the open rectangle, or
// nullopt when the argument-principle enclosure does not yet prove an
// integer (boundary root, or budget exhausted -- never a guess).
std::optional<int> count_roots_integral(const QPoly& p, const RationalInterval& re,
                                      const RationalInterval& im, const Limits& limits) {
  const int degree = degree_of_poly(p);
  if (degree < 1) return std::nullopt;
  const QPoly dp = p_deriv(p);
  std::vector<EdgePiece> pieces;
  const auto add_edge = [&](bool horizontal, const Rational& from, const Rational& to,
                            const Rational& fixed) {
    for (int k = 0; k < 4; ++k) {
      const Rational a = r_add(from, r_mul(r_sub(to, from), Rational{k, 4}));
      const Rational b = r_add(from, r_mul(r_sub(to, from), Rational{k + 1, 4}));
      pieces.push_back(EdgePiece{horizontal, a, b, fixed, false, false, c_zero()});
    }
  };
  add_edge(true, re.lower(), re.upper(), im.lower());   // bottom, L->R
  add_edge(false, im.lower(), im.upper(), re.upper());  // right, B->T
  add_edge(true, re.upper(), re.lower(), im.upper());   // top, R->L
  add_edge(false, im.upper(), im.lower(), re.lower());  // left, T->B

  std::uint64_t evaluations = 0;
  constexpr std::size_t kMaxPieces = 4096;
  constexpr int kMaxIterations = 600;
  for (int iter = 0; iter <= kMaxIterations; ++iter) {
    bool any_bad = false;
    for (EdgePiece& piece : pieces) {
      if (!piece.computed) {
        compute_piece(p, dp, piece);
        if (++evaluations > limits.max_work) return std::nullopt;
      }
      if (piece.bad) any_bad = true;
    }
    if (pieces.size() > kMaxPieces) return std::nullopt;
    if (!any_bad) {
      CInterval total = c_zero();
      for (const EdgePiece& piece : pieces) total = c_add(total, piece.integral);
      #if !defined(NDEBUG)
      if (std::getenv("COMPLEX_DEBUG")) {
        std::cerr << "iter " << iter << " pieces " << pieces.size() << " re [" << total.re.lower().numerator().to_decimal() << "/" << total.re.lower().denominator().to_decimal() << "," << total.re.upper().numerator().to_decimal() << "/" << total.re.upper().denominator().to_decimal() << "] im [" << total.im.lower().numerator().to_decimal() << "/" << total.im.lower().denominator().to_decimal() << "," << total.im.upper().numerator().to_decimal() << "/" << total.im.upper().denominator().to_decimal() << "] deg " << degree << "\n";
      }
      if (const auto n = identify_count(total, degree)) return n;
    } else if (std::getenv("COMPLEX_DEBUG")) {
      std::cerr << "iter " << iter << " pieces " << pieces.size() << " any_bad\n";
      #endif
    }
    if (iter == kMaxIterations) return std::nullopt;
    // Split the pieces that contribute most uncertainty (largest Im
    // width), plus every bad piece. This refines near a root approach
    // without refining the whole boundary uniformly.
    std::vector<std::size_t> to_split;
    for (std::size_t i = 0; i < pieces.size(); ++i)
      if (pieces[i].bad) to_split.push_back(i);
    if (!any_bad && pieces.size() <= 512) {
      // Uniform doubling while the boundary is coarse: splitting every
      // piece quarters the integral width, which identifies the count
      // in a few rounds for boxes whose boundary stays away from roots.
      for (std::size_t i = 0; i < pieces.size(); ++i) to_split.push_back(i);
    } else if (!any_bad) {
      // Past 512 pieces, refine only the largest contributors, so a
      // box whose boundary approaches a root does not refine the
      // whole boundary to the root's distance.
      std::vector<std::size_t> idx(pieces.size());
      for (std::size_t i = 0; i < idx.size(); ++i) idx[i] = i;
      std::sort(idx.begin(), idx.end(), [&](std::size_t x, std::size_t y) {
        const Rational wx = r_sub(pieces[x].integral.im.upper(), pieces[x].integral.im.lower());
        const Rational wy = r_sub(pieces[y].integral.im.upper(), pieces[y].integral.im.lower());
        return wx > wy;
      });
      const std::size_t k = std::max<std::size_t>(4, pieces.size() / 4);
      for (std::size_t t = 0; t < k && t < idx.size(); ++t) to_split.push_back(idx[t]);
    }
    std::sort(to_split.begin(), to_split.end(), std::greater<std::size_t>());
    to_split.erase(std::unique(to_split.begin(), to_split.end()), to_split.end());
    bool split_any = false;
    for (const std::size_t i : to_split) {
      const Rational mid = mid_rat(pieces[i].a, pieces[i].b);
      if (mid == pieces[i].a || mid == pieces[i].b) continue;
      EdgePiece first = pieces[i];
      first.b = mid;
      first.computed = false;
      EdgePiece second = pieces[i];
      second.a = mid;
      second.computed = false;
      pieces[i] = first;
      pieces.insert(pieces.begin() + static_cast<std::ptrdiff_t>(i) + 1, second);
      split_any = true;
    }
    if (!split_any) return std::nullopt;
  }
  return std::nullopt;
}

std::optional<int> count_roots_in_box(const QPoly& p, const RationalInterval& re,
                                      const RationalInterval& im, const Limits& limits) {
  if (const auto n = count_roots_ray(p, re, im, limits)) return n;
  return count_roots_integral(p, re, im, limits);
}

Result<QPoly> factor_for_box(const QPoly& poly, const RationalInterval& re,
                             const RationalInterval& im, const Limits& limits) {
  const QPoly sf = p_squarefree_part(poly);
  if (sf.size() <= 1)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "no squarefree part");
  const auto facs = factor_squarefree_q(sf, limits);
  if (!facs)
    return Result<QPoly>::make_err(ErrorCode::UnknownIrreducibility, "factor proof failed");
  QPoly found;
  int matches = 0;
  for (const QPoly& f : *facs) {
    if (f.size() <= 1) continue;
    const auto cnt = count_roots_in_box(f, re, im, limits);
    if (!cnt)
      return Result<QPoly>::make_err(ErrorCode::BudgetExceeded, "factor count budget");
    if (*cnt == 1) {
      found = f;
      ++matches;
    }
  }
  if (matches != 1)
    return Result<QPoly>::make_err(ErrorCode::InvalidCertificate,
                                   "box does not isolate a unique irreducible factor");
  return Result<QPoly>::make_ok(std::move(found));
}

std::optional<QPoly> factor_for_point(const QPoly& poly, const Rational& x, const Rational& y) {
  const QPoly sf = p_squarefree_part(poly);
  if (sf.size() <= 1) return std::nullopt;
  // factor_squarefree_q needs Limits; use defaults here (point case is
  // checked exactly, factoring only selects the factor).
  const auto facs = factor_squarefree_q(sf, Limits{});
  if (!facs) return std::nullopt;
  std::optional<QPoly> found;
  int matches = 0;
  for (const QPoly& f : *facs) {
    if (f.size() <= 1) continue;
    if (cr_is_zero(eval_exact(f, x, y))) {
      found = f;
      ++matches;
    }
  }
  return matches == 1 ? found : std::nullopt;
}

std::optional<std::uint32_t> multiplicity_for_point(const QPoly& poly, const Rational& x,
                                                    const Rational& y) {
  for (const auto& [sq, mult] : squarefree_decomp(poly)) {
    if (cr_is_zero(eval_exact(sq, x, y))) return mult;
  }
  return std::nullopt;
}

Number make_complex_number(const QPoly& minpoly, const RationalInterval& re,
                           const RationalInterval& im, std::uint32_t mult,
                           bool point_exact) {
  Number n;
  n.minpoly_ = minpoly;
  n.interval_ = re;  // Re projection for backward-compatible interval()
  n.point_exact_ = point_exact;
  n.coeffs_ = {Rational{}, Rational{1}};
  n.re_interval_ = re;
  n.im_interval_ = im;
  n.has_box_ = true;
  n.multiplicity_ = mult;
  return n;
}

std::optional<Rational> cauchy_bound_local(const QPoly& p) {
  if (p.empty() || p.back().is_zero()) return std::nullopt;
  Rational worst{Rational{}};
  for (std::size_t i = 0; i + 1 < p.size(); ++i) {
    const auto r = r_div(r_abs(p[i]), r_abs(p.back()));
    if (!r) return std::nullopt;
    if (*r > worst) worst = *r;
  }
  return r_add(Rational{1}, worst);
}

struct CBox {
  RationalInterval re;
  RationalInterval im;
  int count = 0;
};
struct LeafInfo {
  CBox box;
  QPoly squarefree;
  std::uint32_t multiplicity = 1;
};

std::vector<Rational> split_fractions() {
  return {Rational{1, 2}, Rational{1, 3}, Rational{2, 3}, Rational{1, 4}, Rational{3, 4},
          Rational{1, 5}, Rational{2, 5}, Rational{3, 5}, Rational{4, 5}, Rational{1, 6},
          Rational{5, 6}, Rational{1, 7}, Rational{2, 7}, Rational{3, 7}, Rational{4, 7},
          Rational{5, 7}, Rational{6, 7}, Rational{1, 8}, Rational{3, 8}, Rational{5, 8},
          Rational{7, 8}};
}

std::optional<std::pair<CBox, CBox>> split_box(const CBox& parent, const QPoly& q,
                                               const Limits& limits, bool keep_one) {
  const Rational re_w = r_sub(parent.re.upper(), parent.re.lower());
  const Rational im_w = r_sub(parent.im.upper(), parent.im.lower());
  std::vector<bool> axes;
  if (re_w >= im_w) axes = {true, false};
  else axes = {false, true};
  for (const bool horizontal : axes) {
    for (const Rational& frac : split_fractions()) {
      #if !defined(NDEBUG)
      if (std::getenv("SPLIT_DEBUG")) std::cerr << "split try h=" << horizontal << " frac=" << frac.numerator().to_decimal() << "/" << frac.denominator().to_decimal() << " parent re[" << parent.re.lower().numerator().to_decimal() << "/" << parent.re.lower().denominator().to_decimal() << "," << parent.re.upper().numerator().to_decimal() << "/" << parent.re.upper().denominator().to_decimal() << "] im[" << parent.im.lower().numerator().to_decimal() << "/" << parent.im.lower().denominator().to_decimal() << "," << parent.im.upper().numerator().to_decimal() << "/" << parent.im.upper().denominator().to_decimal() << "] cnt=" << parent.count << "\n";
      #endif
      CBox first = parent, second = parent;
      if (horizontal) {
        const Rational s = r_add(parent.re.lower(), r_mul(frac, re_w));
        first.re = ri(parent.re.lower(), s);
        second.re = ri(s, parent.re.upper());
      } else {
        const Rational s = r_add(parent.im.lower(), r_mul(frac, im_w));
        first.im = ri(parent.im.lower(), s);
        second.im = ri(s, parent.im.upper());
      }
      if (first.re.lower() >= first.re.upper() || first.im.lower() >= first.im.upper() ||
          second.re.lower() >= second.re.upper() || second.im.lower() >= second.im.upper())
        continue;
      if (boundary_root_exists(q, first.re, first.im, limits) ||
          boundary_root_exists(q, second.re, second.im, limits))
        continue;
      const auto c1 = count_roots_in_box(q, first.re, first.im, limits);
      const auto c2 = count_roots_in_box(q, second.re, second.im, limits);
      if (!c1 || !c2) continue;
      if (*c1 + *c2 != parent.count) continue;
      if (keep_one && !( (*c1 == 1 && *c2 == 0) || (*c1 == 0 && *c2 == 1) )) continue;
      first.count = *c1;
      second.count = *c2;
      return std::pair{CBox{first}, CBox{second}};
    }
  }
  return std::nullopt;
}

// Isolate all distinct roots of a squarefree polynomial as count-1 boxes.
Result<std::vector<CBox>> isolate_boxes(const QPoly& q, const Limits& limits) {
  if (q.size() <= 1) return Result<std::vector<CBox>>::make_ok({});
  if (q.size() == 2) {
    const auto root = r_div(r_neg(q[0]), q[1]);
    if (!root)
      return Result<std::vector<CBox>>::make_err(ErrorCode::InvalidPolynomial, "bad linear factor");
    CBox leaf{ri(*root, *root), ri(Rational{}, Rational{}), 1};
    return Result<std::vector<CBox>>::make_ok({leaf});
  }
  const auto bound_opt = cauchy_bound_local(q);
  if (!bound_opt)
    return Result<std::vector<CBox>>::make_err(ErrorCode::BudgetExceeded, "no Cauchy bound");
  Rational bound = *bound_opt;
  CBox initial;
  bool have_initial = false;
  for (int attempt = 0; attempt < 8; ++attempt) {
    initial = CBox{ri(r_neg(bound), bound), ri(r_neg(bound), bound), 0};
    if (!boundary_root_exists(q, initial.re, initial.im, limits)) {
      have_initial = true;
      break;
    }
    bound = r_add(bound, Rational{1});
  }
  if (!have_initial)
    return Result<std::vector<CBox>>::make_err(ErrorCode::BudgetExceeded, "Cauchy box boundary");
  const auto cnt0 = count_roots_in_box(q, initial.re, initial.im, limits);
  if (!cnt0)
    return Result<std::vector<CBox>>::make_err(ErrorCode::BudgetExceeded, "initial count failed");
  initial.count = *cnt0;
  std::vector<CBox> stack{initial};
  std::vector<CBox> leaves;
  std::uint32_t processed = 0;
  while (!stack.empty()) {
    if (++processed > 20000)
      return Result<std::vector<CBox>>::make_err(ErrorCode::BudgetExceeded, "isolation budget");
    const CBox box = stack.back();
    stack.pop_back();
    if (box.count == 0) continue;
    if (box.count == 1) {
      leaves.push_back(box);
      continue;
    }
    const auto split = split_box(box, q, limits, false);
    if (!split)
      return Result<std::vector<CBox>>::make_err(ErrorCode::BudgetExceeded, "split failed");
    stack.push_back(split->first);
    stack.push_back(split->second);
  }
  return Result<std::vector<CBox>>::make_ok(std::move(leaves));
}

bool boxes_overlap_interior(const CBox& a, const CBox& b) {
  return a.re.upper() > b.re.lower() && b.re.upper() > a.re.lower() &&
         a.im.upper() > b.im.lower() && b.im.upper() > a.im.lower();
}
bool intervals_separated(const RationalInterval& a, const RationalInterval& b) {
  return a.upper() <= b.lower() || b.upper() <= a.lower();
}

}  // namespace

// ------------------------------------------------------- public (detail) ---
std::optional<bool> is_real_box(const QPoly& minpoly, const RationalInterval& re,
                                const RationalInterval& im, const Limits& limits) {
  if (im.is_point()) return im.lower().is_zero();
  if (im.upper() < Rational{} || im.lower() > Rational{}) return false;
  // The minpoly is a real polynomial: a real root of minpoly in the open
  // Re interval lies on Im = 0, inside the certified box (Im contains 0).
  // The box is certified to contain exactly one root of minpoly, so a
  // Sturm count of 1 there proves the box root is real, and 0 proves it
  // is not. (count_roots_in_box bisection would hit the root on the
  // Im = 0 cut line and refuse, so Sturm on the real polynomial is the
  // right tool here.)
  const QPoly sf = p_squarefree_part(minpoly);
  if (sf.size() <= 1) return std::nullopt;
  if (re.is_point()) return p_eval(sf, re.lower()).is_zero();
  if (p_eval(sf, re.lower()).is_zero() || p_eval(sf, re.upper()).is_zero())
    return std::nullopt;
  const auto chain = build_sturm(sf);
  if (!chain) return std::nullopt;
  const auto cnt = count_open(*chain, re.lower(), re.upper(), limits);
  if (!cnt) return std::nullopt;
  if (*cnt == 1) return true;
  if (*cnt == 0) return false;
  return std::nullopt;
}

Result<Number> root_in_box_impl(const QPoly& p, const RationalInterval& re,
                                const RationalInterval& im, const Limits& limits) {
  QPoly poly = p;
  trim(poly);
  if (poly.empty())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "zero polynomial");
  if (poly.size() == 1)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "constant has no roots");
  if (re.lower() > re.upper() || im.lower() > im.upper())
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "bad box interval");
  const bool re_point = re.is_point();
  const bool im_point = im.is_point();
  if (re_point || im_point) {
    if (!re_point || !im_point)
      return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                      "degenerate open box (one coordinate a point)");
    const Rational x = re.lower(), y = im.lower();
    if (!cr_is_zero(eval_exact(poly, x, y)))
      return Result<Number>::make_err(ErrorCode::InvalidCertificate, "point is not a root");
    const auto factor = factor_for_point(poly, x, y);
    const auto mult = multiplicity_for_point(poly, x, y);
    if (!factor || !mult)
      return Result<Number>::make_err(ErrorCode::UnknownIrreducibility,
                                      "point factor/multiplicity proof failed");
    return Result<Number>::make_ok(make_complex_number(*factor, re, im, *mult, true));
  }
  if (boundary_root_exists(poly, re, im, limits))
    return Result<Number>::make_err(ErrorCode::InvalidCertificate, "root on box boundary");
  const QPoly sf = p_squarefree_part(poly);
  const auto cnt = count_roots_in_box(sf, re, im, limits);
  if (!cnt)
    return Result<Number>::make_err(ErrorCode::BudgetExceeded, "box count failed");
  if (*cnt != 1)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                    "box does not contain exactly one distinct root");
  const auto factor = factor_for_box(poly, re, im, limits);
  if (!factor.ok)
    return Result<Number>::make_err(factor.error.code, factor.error.message);
  // Multiplicity in the original polynomial: exactly one squarefree
  // component must contain the root.
  std::uint32_t mult = 1;
  int matches = 0;
  for (const auto& [sq, m] : squarefree_decomp(poly)) {
    const auto c = count_roots_in_box(sq, re, im, limits);
    if (!c)
      return Result<Number>::make_err(ErrorCode::BudgetExceeded, "multiplicity count failed");
    if (*c == 1) {
      mult = m;
      ++matches;
    }
  }
  if (matches != 1)
    return Result<Number>::make_err(ErrorCode::InvalidCertificate,
                                    "multiplicity determination failed");
  return Result<Number>::make_ok(make_complex_number(factor.value, re, im, mult, false));
}

Result<std::vector<Number>> roots_complex_impl(const QPoly& p, const Limits& limits) {
  QPoly poly = p;
  trim(poly);
  if (poly.empty())
    return Result<std::vector<Number>>::make_err(ErrorCode::InvalidPolynomial, "zero polynomial");
  if (poly.size() == 1) return Result<std::vector<Number>>::make_ok({});
  const auto decomp = squarefree_decomp(poly);
  if (decomp.empty())
    return Result<std::vector<Number>>::make_err(ErrorCode::InvalidPolynomial, "no squarefree part");
  std::vector<LeafInfo> all;
  std::uint32_t expected_distinct = 0;
  for (const auto& [sq, mult] : decomp) {
    if (sq.size() <= 1) continue;
    expected_distinct += static_cast<std::uint32_t>(sq.size() - 1);
    const auto leaves = isolate_boxes(sq, limits);
    if (!leaves.ok) return Result<std::vector<Number>>::make_err(leaves.error.code, leaves.error.message);
    if (leaves.value.size() != static_cast<std::size_t>(sq.size() - 1))
      return Result<std::vector<Number>>::make_err(ErrorCode::BudgetExceeded,
                                                   "distinct count != squarefree degree");
    for (const CBox& leaf : leaves.value)
      all.push_back(LeafInfo{leaf, sq, mult});
  }
  if (all.size() != expected_distinct)
    return Result<std::vector<Number>>::make_err(ErrorCode::InternalInvariant,
                                                 "total distinct count mismatch");
  // Refine leaves until pairwise boxes are separated in Re or in Im,
  // so ordering below is certified by interval disjointness only.
  for (std::uint32_t guard = 0; guard < 20000; ++guard) {
    std::size_t oi = all.size(), oj = all.size();
    for (std::size_t i = 0; i < all.size() && oi == all.size(); ++i)
      for (std::size_t j = i + 1; j < all.size(); ++j)
        if (boxes_overlap_interior(all[i].box, all[j].box)) {
          oi = i;
          oj = j;
          break;
        }
    if (oi == all.size()) break;
    bool shrunk = false;
    const Rational wi = r_add(r_sub(all[oi].box.re.upper(), all[oi].box.re.lower()),
                          r_sub(all[oi].box.im.upper(), all[oi].box.im.lower()));
    const Rational wj = r_add(r_sub(all[oj].box.re.upper(), all[oj].box.re.lower()),
                          r_sub(all[oj].box.im.upper(), all[oj].box.im.lower()));
    const std::size_t order[2] = {wi >= wj ? oi : oj, wi >= wj ? oj : oi};
    for (const std::size_t idx : order) {
      const auto split = split_box(all[idx].box, all[idx].squarefree, limits, true);
      if (split) {
        all[idx].box = split->first.count == 1 ? split->first : split->second;
        shrunk = true;
        break;
      }
    }
    if (!shrunk)
      return Result<std::vector<Number>>::make_err(ErrorCode::BudgetExceeded,
                                                   "cannot disjoint complex boxes");
  }
  std::sort(all.begin(), all.end(), [](const LeafInfo& a, const LeafInfo& b) {
    if (a.box.re.upper() <= b.box.re.lower()) return true;
    if (b.box.re.upper() <= a.box.re.lower()) return false;
    if (a.box.im.upper() <= b.box.im.lower()) return true;
    if (b.box.im.upper() <= a.box.im.lower()) return false;
    // Both intervals overlap (should have been refined away): fall back
    // to lower endpoints only as a deterministic order; the post-check
    // below rejects the result instead of trusting this order.
    if (a.box.re.lower() != b.box.re.lower()) return a.box.re.lower() < b.box.re.lower();
    return a.box.im.lower() < b.box.im.lower();
  });
  for (std::size_t i = 0; i < all.size(); ++i)
    for (std::size_t j = i + 1; j < all.size(); ++j)
      if (!intervals_separated(all[i].box.re, all[j].box.re) &&
          !intervals_separated(all[i].box.im, all[j].box.im))
        return Result<std::vector<Number>>::make_err(ErrorCode::BudgetExceeded,
                                                     "roots not certifiably ordered");
  std::vector<Number> out;
  out.reserve(all.size());
  for (const LeafInfo& leaf : all) {
    const auto factor = factor_for_box(leaf.squarefree, leaf.box.re, leaf.box.im, limits);
    if (!factor.ok) return Result<std::vector<Number>>::make_err(factor.error.code, factor.error.message);
    const bool point = leaf.box.re.is_point() && leaf.box.im.is_point();
    out.push_back(make_complex_number(factor.value, leaf.box.re, leaf.box.im,
                                      leaf.multiplicity, point));
  }
  return Result<std::vector<Number>>::make_ok(std::move(out));
}

}  // namespace symmath::algebraic::detail
