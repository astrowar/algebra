// integrate_pv.cpp — fatia PV transcendente (extraida de integrate.cpp).
// Bloco PV autocontido: depende apenas de missing() (integrate_internal.hpp)
// e dos headers publicos/internos. transcendental_pole_gate() e a unica
// funcao consumida por integrate.cpp (face definida).

#include <climits>

#include "algebra/arith_fold.hpp"   // fold_exact (dono único)
#include "integ_detail.hpp"
#include "internal/trace.hpp"
#include "solver/dense_coeffs_detail.hpp"

#include "symmath/core/equivalence.hpp"     // equivalent (verificacao por integral em laplace_transform)


#include "integrate_internal.hpp"

namespace symmath {

using calc_detail::fold_exact;
using solver_detail::DensePoly;


namespace {

// [L-DEC-FUT-05] PV slice for a SINGLE catalog face of ODD pole order (1, or >= 3 capped at 255;
// raised 31 -> 127 -> 255, with the runtime budget guard in
// pv_transcendental_product below bounding the product-recursion work)
// with affine-rational argument u = a*x+b (a != 0), optionally times a rational scale.
// Laurent proof (generalised): each face is an ODD function of t = u-c at every lattice pole
// (tan(c+t)=-cot t; sec(c+t)=-csc t; csc/cot analogously), so an odd power is odd in t and
// its Laurent expansion contains only odd powers of 1/t. Under symmetric exclusion every
// singular term cancels, and the antiderivative built below (reduction recurrences, log|.| base)
// is EVEN in t at the pole, hence F(c-eps)-F(c+eps)=0 and PV = (scale/a)*(F(hi)-F(lo)).
// Order 1: F = -log|cos u| / log|(1+sin u)/cos u| / log|(1-cos u)/sin u| / log|sin u|
// (d/du of each is the face). Orders >= 3 use the recurrences
//   tan:  I_n = tan^(n-1)/(n-1) - I_(n-2)                 (tan^(n-2)*(sec^2-1))
//   sec:  J_n = sec^(n-2)*tan/(n-1) + (n-2)/(n-1)*J_(n-2)
//   csc:  K_n = -csc^(n-2)*cot/(n-1) + (n-2)/(n-1)*K_(n-2)
//   cot:  L_n = -cot^(n-1)/(n-1) - L_(n-2)                (cot^(n-2)*(csc^2-1))
// with the order-1 bases above; unrolling by 2 preserves oddness/evenness at every step.
// Even orders / non-affine arguments stay outside (EvenOrderPole or the named refusal,
// handled by the caller). Products of >= 2 faces sharing the same affine argument
// are handled by pv_transcendental_product below (net sin^p*cos^q reduction via the
// Pythagorean identities, then the same reduction recurrences). Endpoint poles on the
// {k*pi} lattice (argument 0 at a rational bound; the {pi/2+k*pi} lattice never meets Q)
// are one-sided divergences: EdgePole -> Divergent, never a PV.
struct PvTransOutcome { enum class Kind { Unsupported, EdgePole, Value } kind; Expression value; };

enum class PvTransFaceKind { Tan, Sec, Csc, Cot };
struct ParsedPvFace { PvTransFaceKind kind = PvTransFaceKind::Tan; long long order = 1; };
// Documented cap for every PV face/product exponent (single faces and the
// net sin^p*cos^q exponents of pv_transcendental_product, and the matching
// parity gate in integ_detail.cpp). Above it the PV slice declines with the
// named NotSupported refusal; even orders below the cap still publish the
// true Divergent verdict, and non-affine arguments keep their named refusal.
constexpr long long kMaxPvTransOrder = 255;
// Intermediate sin^p*cos^q exponents in the product recursion never exceed
// the sum of the two input exponents (each step lowers one exponent by 2
// and raises the other by at most 2), so |pp|,|qq| <= 2*255 bounds every
// reachable state; beyond that the state is unreachable and refused.
constexpr long long kPvTransExponentBound = 2 * kMaxPvTransOrder;
// Runtime budget guard for pv_transcendental_product: maximum number of
// DISTINCT (pp,qq) expansions per endpoint evaluation. Memoisation makes
// the distinct-state count polynomial (~(cap/2)^2), so this budget only
// refuses pathological expansions instead of ever running unbounded; an
// exhausted budget returns nullopt -> Unsupported -> named NotSupported
// refusal, never a value built from a truncated recursion.
constexpr long long kPvTransCallBudget = 32768;
// Cumulative work budget (Expression node visits) per endpoint evaluation.
// Distinct-state memoisation alone does not bound the SIZE of the built
// antiderivative: a state combines two subexpressions, so sizes can double
// per recursion level (e.g. sin^33*cos^-33). This budget makes such
// expansions refuse (Unsupported) after bounded work instead of growing
// without bound; linear-recursion products (tan/sec/csc powers and
// order-33 both-lattice products) stay far below it.
constexpr long long kPvTransWorkBudget = 131072;
// Per-state size limit, checked BEFORE combining two subexpressions: a
// combination whose inputs already exceed this is refused without running
// fold_exact on it (fold_exact cost is superlinear in term count, so
// bounding the cumulative work alone still lets one huge combination
// dominate the runtime).
constexpr long long kPvTransMaxStateNodes = 16384;

// [L-DEC-FUT-05 residual] Product of >= 2 faces: tan^a*sec^b (a+b odd),
// cot^a*csc^b, or a sin/cos power pair, all sharing one affine argument
// u = slope*x + shift. Returns nullopt when the expression is not a Mul of
// >= 2 trig faces plus a rational scale (caller falls through to the
// single-face logic); otherwise decides Value / EdgePole / Unsupported.
// >2 faces are reduced by factoring EVERY face into sin^p*cos^q
// (tan^e -> (e,-e), sec/cos^e -> (0,e), sin^e -> (e,0)) and summing the net
// exponents -- exactly the two-face reduction, applied to the net (p,q)
// instead of a pair -- then sin^2 = 1-cos^2 / cos^2 = 1-sin^2 steps lower
// the exponents until a single-face (sec/csc) recurrence, a sin*cos^q or
// cos*sin^p closed form, or an entire sin^p/cos^q recurrence applies.
// Publishing happens only when every face parses, shares the argument, the
// net exponents are within cap and odd on every hitting lattice, and the
// reduction closes at both endpoints; any miss is Unsupported (named
// refusal upstream), never a partial value. Single-lattice products: p>=0, q<0 with -q odd (cos poles)
// or p<0, q>=0 with -p odd (sin poles). Both-lattice products [L-DEC-FUT-05
// residual]: p<0 and q<0 with BOTH -p and -q odd, via sin^2+cos^2=1 lifting
// (p,q)->(p+2,q)+(p,q+2) until a mixed or single-face case; the base (-1,-1)
// is log|tan u| (csc*sec). An even exponent on either lattice is refused here
// (its pole order is even there; the parity gate decides Divergent vs refusal
// depending on whether that lattice is hit). Sums and non-affine arguments
// stay outside. The antiderivative
// F(u) is odd-in-t at the pole in every step, so F is even in t and the PV is
// (scale/slope)*(F(hi)-F(lo)) exactly as for a single face.
// Forward declaration: the p == -q collapse below delegates to the
// single-face machinery defined after this function.
PvTransOutcome pv_transcendental_odd_order(const Expression& expression, const Expression& var,
                                            const Rational& lower, const Rational& upper);
std::optional<PvTransOutcome> pv_transcendental_product(const Expression& expression,
                                                        const Expression& var,
                                                        const Rational& lower,
                                                        const Rational& upper) {
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  struct ProductFace { long long p = 0; long long q = 0; Expression arg; };
  Rational scale{1};
  std::vector<ProductFace> faces;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) {
      scale = canon_rat_mul(scale, *literal);
      continue;
    }
    ProductFace face;
    bool parsed = false;
    const auto parse_pow = [&](const Expression& base, const Expression& exponent_expr) {
      const auto exponent = exponent_expr.try_rational();
      if (!exponent || !exponent->is_integer() || exponent->is_zero() ||
          !exponent->numerator().fits_long_long()) return;
      const long long e = exponent->numerator().to_long_long();
      if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return;
      face.arg = ast_arg_at(base, 0);
      switch (base.fn_kind()) {
        case FnKind::Tan: face.p = e; face.q = -e; break;
        case FnKind::Cos: face.p = 0; face.q = e; break;
        case FnKind::Sin: face.p = e; face.q = 0; break;
        default: return;
      }
      parsed = true;
    };
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1) {
      face.arg = ast_arg_at(factor, 0);
      switch (factor.fn_kind()) {
        case FnKind::Tan: face.p = 1; face.q = -1; parsed = true; break;
        case FnKind::Cos: face.p = 0; face.q = 1; parsed = true; break;
        case FnKind::Sin: face.p = 1; face.q = 0; parsed = true; break;
        default: break;
      }
    } else if (factor.type() == identity_of(AlgebraicNodeType::Pow) &&
               ast_arg_count(factor) == 2) {
      const Expression base = ast_arg_at(factor, 0);
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1)
        parse_pow(base, ast_arg_at(factor, 1));
    }
    if (!parsed) return std::nullopt;
    faces.push_back(face);
  }
  if (faces.size() < 2u) return std::nullopt;
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return unsupported;
  long long p = 0;
  long long q = 0;
  for (const ProductFace& face : faces) { p += face.p; q += face.q; }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return unsupported;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return unsupported;
  const Expression arg = faces[0].arg;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 2u) return unsupported;
  const Rational slope = (*dense)[1];
  const Rational shift = (*dense)[0];
  if (slope.is_zero()) return unsupported;
  const Rational arg_lo = canon_rat_add(canon_rat_mul(slope, lower), shift);
  const Rational arg_hi = canon_rat_add(canon_rat_mul(slope, upper), shift);
  if ((sin_lattice || both_lattice) && (arg_lo.is_zero() || arg_hi.is_zero()))
    return PvTransOutcome{PvTransOutcome::Kind::EdgePole, Expression()};
  // Closed-form collapse: sin^p * cos^-p == tan^p and cos^p * sin^-p == tan^-p
  // (= cot^p) when p == -q. The generic sin^p*cos^q lifting below doubles the
  // antiderivative size per step, so sin^33*cos^-33 hit the work budget
  // instead of publishing; rewriting to the single tan/cot face (odd order,
  // affine argument already validated, edge check above preserved) avoids
  // the explosion entirely. The rewritten expression is a bare Pow (or a
  // rational-scaled Mul of one Pow), so pv_transcendental_odd_order falls
  // through to the single-face recurrences and cannot recurse back here.
  if (p == -q) {
    const Expression rewritten_pow = make_pow(make_fn(FnKind::Tan, {arg}), number(p));
    const Expression rewritten = scale == Rational{1}
        ? rewritten_pow
        : make_mul({canon_rat_expr(scale), rewritten_pow});
    return pv_transcendental_odd_order(rewritten, var, lower, upper);
  }
  const auto fn_at = [&](FnKind kind, const Rational& at) { return make_fn(kind, {canon_rat_expr(at)}); };
  const auto pow_at = [&](FnKind kind, long long exp, const Rational& at) {
    return make_pow(fn_at(kind, at), number(exp));
  };
  const auto log_abs = [](const Expression& e) {
    if (const auto v = e.try_rational(); v && *v == Rational{1}) return number(0);
    return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {e})});
  };
  const auto body_at = [&](bool is_sec, const Rational& at) -> Expression {
    if (at.is_zero() && is_sec) return number(1);
    Expression raw;
    if (is_sec)
      raw = make_mul({make_add({number(1), fn_at(FnKind::Sin, at)}),
                      make_pow(fn_at(FnKind::Cos, at), number(-1))});
    else
      raw = make_mul({make_add({number(1), make_mul({number(-1), fn_at(FnKind::Cos, at)})}),
                      make_pow(fn_at(FnKind::Sin, at), number(-1))});
    return fold_exact(raw);
  };
  const auto single_face_f = [&](bool is_sec, long long order, const Rational& at) -> std::optional<Expression> {
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    Rational ratio{1};
    for (long long m = order; m >= 3; m -= 2) {
      const auto coeff = canon_rat_div(ratio, Rational{m - 1});
      if (!coeff) return std::nullopt;
      if (is_sec)
        add_coeff_term(*coeff, make_mul({pow_at(FnKind::Cos, -(m - 2), at), fn_at(FnKind::Tan, at)}));
      else
        add_coeff_term(canon_rat_neg(*coeff),
                       make_mul({pow_at(FnKind::Sin, -(m - 2), at), pow_at(FnKind::Tan, -1, at)}));
      const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
      if (!next) return std::nullopt;
      ratio = *next;
    }
    add_coeff_term(ratio, log_abs(body_at(is_sec, at)));
    const Expression folded = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return folded.is_null() ? std::nullopt : std::optional<Expression>{folded};
  };
  // --- Linear reduction for single-lattice sin^p*cos^q (p,q>0) ---
  // [L-DEC-FUT-05 residual] The branching f_at recursion below doubles
  // the antiderivative size per step for pp>=2, qq<0 (sin^33*cos^-31 hit
  // the work budget). Instead, reduce by 2 in ONE exponent, linearly:
  //   d/du[sin^(m-1) cos^(q+1)] = (m-1) sin^(m-2) cos^(q+2) - (q+1) sin^m cos^q
  // and cos^2 = 1 - sin^2 gives, with q_signed = -q_abs,
  //   I(m,q) = [(m-1) I(m-2,q) - sin^(m-1) cos^(q+1)] / (m+q)   (m+q != 0)
  //   I(p,q) = [(q-1) I(p,q-2) + sin^(p+1) cos^(q-1)] / (p+q)   (p+q != 0, symmetric)
  // Each step adds ONE boundary term and scales the previous F, so F grows
  // linearly in the exponent. The denominator vanishes exactly at the
  // tan/cot single-face case (m == -q, resp. q == -p), which is delegated
  // to the tan/cot recurrences; the chain resumes from there. Bases are
  // the single faces sec/csc and the m=1 / q=1 closed forms below.
  const auto scale_expr = [](const Rational& coeff, const Expression& factor) -> Expression {
    if (coeff == Rational{1}) return factor;
    if (coeff == Rational{-1}) return make_mul({number(-1), factor});
    return make_mul({canon_rat_expr(coeff), factor});
  };
  // Distribute scaling over an Add so fold_exact can combine like terms
  // (make_mul(-1, Add) alone is not distributed by fold_exact).
  const auto scale_distributed = [&](const Rational& coeff, const Expression& expr) -> Expression {
    if (expr.type() != identity_of(AlgebraicNodeType::Add)) return scale_expr(coeff, expr);
    std::vector<Expression> scaled;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      scaled.push_back(scale_expr(coeff, ast_arg_at(expr, i)));
    return scaled.size() == 1u ? scaled[0] : make_add(scaled);
  };
  const auto pow_factor = [&](FnKind kind, long long exp, const Rational& at) -> Expression {
    if (exp == 0) return number(1);
    return pow_at(kind, exp, at);
  };
  const auto tan_f = [&](long long order, const Rational& at) -> std::optional<Expression> {
    if (at.is_zero()) return std::optional<Expression>{number(0)};  // F_tan(0)=0 (cos 0 = 1)
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    for (long long m = order; m >= 3; m -= 2) {
      const bool first = ((order - m) / 2) % 2 == 0;
      add_coeff_term(Rational{first ? 1LL : -1LL, m - 1}, pow_at(FnKind::Tan, m - 1, at));
    }
    add_coeff_term(Rational{((order - 1) / 2) % 2 == 1 ? 1LL : -1LL, 1LL},
                   log_abs(fn_at(FnKind::Cos, at)));
    const Expression f = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return f.is_null() ? std::nullopt : std::optional<Expression>{f};
  };
  const auto cot_f = [&](long long order, const Rational& at) -> std::optional<Expression> {
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    for (long long m = order; m >= 3; m -= 2) {
      const bool first = ((order - m) / 2) % 2 == 0;
      add_coeff_term(Rational{first ? -1LL : 1LL, m - 1}, pow_at(FnKind::Tan, -(m - 1), at));
    }
    add_coeff_term(Rational{((order - 1) / 2) % 2 == 0 ? 1LL : -1LL, 1LL},
                   log_abs(fn_at(FnKind::Sin, at)));
    const Expression f = fold_exact(terms.size() == 1u ? terms[0] : make_add(terms));
    return f.is_null() ? std::nullopt : std::optional<Expression>{f};
  };
  const auto lattice_f = [&](long long pp, long long qq, const Rational& at)
      -> std::optional<Expression> {
    if (pp >= 0 && qq < 0 && ((-qq) % 2 != 0)) {  // sin^p * cos^-q, q odd
      const long long base = pp % 2;
      std::optional<Expression> current;
      if (base == -qq) {
        current = tan_f(base, at);  // sin*cos^-1 = tan (only when -qq == 1)
      } else if (base == 0) {
        current = single_face_f(true, -qq, at);
      } else {
        const auto coeff = canon_rat_div(Rational{-1}, Rational{qq + 1});
        if (!coeff) return std::nullopt;
        current = scale_expr(*coeff, pow_factor(FnKind::Cos, qq + 1, at));
      }
      if (!current) return std::nullopt;
      for (long long m = base + 2; m <= pp; m += 2) {
        if (m == -qq) {
          current = tan_f(m, at);
          if (!current) return std::nullopt;
          continue;
        }
        const long long denom = m + qq;  // m - q_abs, non-zero here
        const auto coeff_prev = canon_rat_div(Rational{m - 1}, Rational{denom});
        const auto coeff_bound = canon_rat_div(Rational{-1}, Rational{denom});
        if (!coeff_prev || !coeff_bound) return std::nullopt;
        // Boundary sin^(m-1) cos^(qq+1). When denom == -1 this is
        // sec*tan (same factor order as single_face_f) so fold_exact
        // combines it with the sec*tan term of the sec^q base, e.g.
        // tan^2*sec -> (1/2)sec*tan - (1/2)log|...|; other denoms keep
        // the sin/cos form (cos*tan would not fold back to sin).
        const Expression boundary =
            denom == -1
                ? make_mul({pow_factor(FnKind::Cos, denom, at), pow_factor(FnKind::Tan, m - 1, at)})
                : make_mul({pow_factor(FnKind::Sin, m - 1, at), pow_factor(FnKind::Cos, qq + 1, at)});
        const Expression next = fold_exact(make_add({scale_distributed(*coeff_prev, *current),
                                                     scale_distributed(*coeff_bound, boundary)}));
        if (next.is_null()) return std::nullopt;
        current = next;
      }
      return current;
    }
    if (pp < 0 && qq >= 0 && ((-pp) % 2 != 0)) {  // cos^q * sin^-p, -p odd
      const long long base = qq % 2;
      std::optional<Expression> current;
      if (base == -pp) {
        current = cot_f(base, at);  // cos*sin^-1 = cot (only when -pp == 1)
      } else if (base == 0) {
        current = single_face_f(false, -pp, at);
      } else {
        const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
        if (!coeff) return std::nullopt;
        current = scale_expr(*coeff, pow_factor(FnKind::Sin, pp + 1, at));
      }
      if (!current) return std::nullopt;
      for (long long n = base + 2; n <= qq; n += 2) {
        if (n == -pp) {
          current = cot_f(n, at);
          if (!current) return std::nullopt;
          continue;
        }
        const long long denom = pp + n;  // n - (-pp), non-zero here
        const auto coeff_prev = canon_rat_div(Rational{n - 1}, Rational{denom});
        const auto coeff_bound = canon_rat_div(Rational{1}, Rational{denom});
        if (!coeff_prev || !coeff_bound) return std::nullopt;
        const Expression boundary = make_mul({pow_factor(FnKind::Sin, pp + 1, at),
                                              pow_factor(FnKind::Cos, n - 1, at)});
        const Expression next = fold_exact(make_add({scale_distributed(*coeff_prev, *current),
                                                     scale_distributed(*coeff_bound, boundary)}));
        if (next.is_null()) return std::nullopt;
        current = next;
      }
      return current;
    }
    return std::nullopt;
  };
  // Memoisation + runtime budget guard (see kPvTransCallBudget): the
  // memo is keyed only by (pp,qq) and reset by the f_at_endpoint wrapper
  // before each endpoint (the endpoint value `at` is fixed per evaluation);
  // the budget counts distinct expansions per endpoint and exhaustion
  // fails the whole evaluation (Unsupported).
  std::map<std::pair<long long, long long>, std::optional<Expression>> f_memo;
  long long f_budget = kPvTransCallBudget;
  long long f_work = 0;
  bool f_exhausted = false;
  std::function<std::optional<Expression>(long long, long long, const Rational&)> f_at;
  f_at = [&](long long pp, long long qq, const Rational& at) -> std::optional<Expression> {
    if (f_exhausted) return std::nullopt;
    const auto memo_key = std::make_pair(pp, qq);
    if (const auto hit = f_memo.find(memo_key); hit != f_memo.end()) return hit->second;
    if (--f_budget < 0) { f_exhausted = true; return std::nullopt; }
    const auto compute = [&]() -> std::optional<Expression> {
    if (pp < -kPvTransExponentBound || pp > kPvTransExponentBound ||
        qq < -kPvTransExponentBound || qq > kPvTransExponentBound)
      return std::nullopt;
    const auto subtract = [&](const Expression& a, const Expression& b) -> std::optional<Expression> {
      if (a.is_null() || b.is_null()) return std::nullopt;
      if (static_cast<long long>(count_nodes(a)) + static_cast<long long>(count_nodes(b)) >
          kPvTransMaxStateNodes)
        return std::nullopt;
      const Expression combined = fold_exact(make_add({a, make_mul({number(-1), b})}));
      return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
    };
    const auto scaled_pow = [&](const Rational& coeff, const Expression& factor) -> Expression {
      if (coeff == Rational{1}) return factor;
      if (coeff == Rational{-1}) return make_mul({number(-1), factor});
      return make_mul({canon_rat_expr(coeff), factor});
    };
    if (pp == 0 && qq < 0) {
      return single_face_f(true, -qq, at);
    }
    if (qq == 0 && pp < 0) {
      return single_face_f(false, -pp, at);
    }
    if (pp == 1 && qq == -1) return make_mul({number(-1), log_abs(fn_at(FnKind::Cos, at))});
    if (qq == 1 && pp == -1) return log_abs(fn_at(FnKind::Sin, at));
    if (pp == 1 && qq < 0) {
      const auto coeff = canon_rat_div(Rational{-1}, Rational{qq + 1});
      return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Cos, qq + 1, at))}
                   : std::nullopt;
    }
    if (qq == 1 && pp < 0) {
      const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
      return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Sin, pp + 1, at))}
                   : std::nullopt;
    }
    if (pp < 0 && qq < 0) {
      // Both-lattice: odd order on each lattice only. Lift by sin^2+cos^2=1:
      // sin^pp*cos^qq = sin^(pp+2)*cos^qq + sin^pp*cos^(qq+2); each branch
      // raises one exponent by 2, so recursion reaches the mixed cases or
      // the (-1,-1) base. Even exponent on either lattice: no PV there.
      if ((-pp) % 2 == 0 || (-qq) % 2 == 0) return std::nullopt;
      if (pp == -1 && qq == -1) return log_abs(fn_at(FnKind::Tan, at));
      const auto first = f_at(pp + 2, qq, at);
      const auto second = f_at(pp, qq + 2, at);
      if (!first || !second) return std::nullopt;
      if (static_cast<long long>(count_nodes(*first)) + static_cast<long long>(count_nodes(*second)) >
          kPvTransMaxStateNodes)
        return std::nullopt;
      const Expression combined = fold_exact(make_add({*first, *second}));
      return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
    }
    if (pp >= 0 && qq < 0 && pp >= 2) {
      const auto first = f_at(pp - 2, qq, at);
      const auto second = f_at(pp - 2, qq + 2, at);
      return first && second ? subtract(*first, *second) : std::nullopt;
    }
    if (pp < 0 && qq >= 0 && qq >= 2) {
      const auto first = f_at(pp, qq - 2, at);
      const auto second = f_at(pp + 2, qq - 2, at);
      return first && second ? subtract(*first, *second) : std::nullopt;
    }
    if (pp >= 0 && qq >= 0) {
      if (qq >= 2) {
        const auto first = f_at(pp, qq - 2, at);
        const auto second = f_at(pp + 2, qq - 2, at);
        return first && second ? subtract(*first, *second) : std::nullopt;
      }
      if (qq == 1) {
        const auto coeff = canon_rat_div(Rational{1}, Rational{pp + 1});
        return coeff ? std::optional<Expression>{scaled_pow(*coeff, pow_at(FnKind::Sin, pp + 1, at))}
                     : std::nullopt;
      }
      if (qq == 0) {
        if (pp == 0) return canon_rat_expr(at);
        if (pp == 1) return make_mul({number(-1), fn_at(FnKind::Cos, at)});
        const auto rest = f_at(pp - 2, 0, at);
        if (!rest) return std::nullopt;
        const auto first_coeff = canon_rat_div(Rational{-1}, Rational{pp});
        const auto second_coeff = canon_rat_div(Rational{pp - 1}, Rational{pp});
        if (!first_coeff || !second_coeff) return std::nullopt;
        const Expression combined = fold_exact(make_add({
            scaled_pow(*first_coeff, make_mul({fn_at(FnKind::Cos, at), pow_at(FnKind::Sin, pp - 1, at)})),
            scaled_pow(*second_coeff, *rest)}));
        return combined.is_null() ? std::nullopt : std::optional<Expression>{combined};
      }
    }
    return std::nullopt;
    }();
    if (compute) {
      f_work += static_cast<long long>(count_nodes(*compute));
      if (f_work > kPvTransWorkBudget) { f_exhausted = true; return std::nullopt; }
    }
    f_memo[memo_key] = compute;
    return compute;
  };
  const auto f_at_endpoint = [&](long long pp, long long qq, const Rational& at) {
    f_memo.clear();
    f_budget = kPvTransCallBudget;
    f_work = 0;
    f_exhausted = false;
    return f_at(pp, qq, at);
  };
  // Single-lattice cases first: the linear lattice_f reduction (above)
  // publishes sin^33*cos^-31 etc. without the branching work budget.
  // Both-lattice products (pp<0 && qq<0) keep the lifting recursion below.
  if ((cos_lattice || sin_lattice)) {
    const auto lattice_hi = lattice_f(p, q, arg_hi);
    const auto lattice_lo = lattice_f(p, q, arg_lo);
    if (lattice_hi && lattice_lo) {
      const Expression lattice_diff =
          fold_exact(make_add({*lattice_hi, make_mul({number(-1), *lattice_lo})}));
      if (!lattice_diff.is_null()) {
        const auto lattice_scale = canon_rat_div(scale, slope);
        if (lattice_scale) {
          Expression lattice_value =
              *lattice_scale == Rational{1}
                  ? lattice_diff
                  : fold_exact(make_mul({canon_rat_expr(*lattice_scale), lattice_diff}));
          if (!lattice_value.is_null())
            return PvTransOutcome{PvTransOutcome::Kind::Value, lattice_value};
        }
      }
    }
  }
  const auto f_hi = f_at_endpoint(p, q, arg_hi);
  const auto f_lo = f_at_endpoint(p, q, arg_lo);
  if (!f_hi || !f_lo) return unsupported;
  const Expression diff = fold_exact(make_add({*f_hi, make_mul({number(-1), *f_lo})}));
  if (diff.is_null()) return unsupported;
  const auto total_scale = canon_rat_div(scale, slope);
  if (!total_scale) return unsupported;
  Expression value = *total_scale == Rational{1} ? diff
                                                 : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
  return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
}

/// Valor principal de integral de face transcendental (tan/sec/csc/cot) em ordem ímpar.
PvTransOutcome pv_transcendental_odd_order(const Expression& expression, const Expression& var,
                                        const Rational& lower, const Rational& upper) {
  if (const auto product = pv_transcendental_product(expression, var, lower, upper))
    return *product;   // >=2-face product slice (decided above); else single-face below
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  // Match: optional rational scale x (bare Tan | Pow(trig, integer exponent)) — division
  // 1/cos canonicalizes to Mul(1, Pow(cos,-1)), so a Mul of rationals + exactly one
  // trig face is unwrapped. Positive powers of sin/cos are entire: not a pole face.
  ParsedPvFace parsed;
  Expression arg;
  Rational scale{1};
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  if (match_face(expression, parsed, arg)) {
    // single face, scale 1
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    bool saw_face = false;
    for (const Expression& factor : factors) {
      if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || saw_face) return unsupported;
      parsed = f; arg = a; saw_face = true;
    }
    if (!saw_face) return unsupported;
  } else return unsupported;
  // Defensive: caller routes only OddOrderPole here; even / over-cap orders stay refusals.
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return unsupported;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != 2) return unsupported;   // affine rational only
  const Rational slope = (*dense)[1]; const Rational shift = (*dense)[0];
  if (slope.is_zero()) return unsupported;
  const Rational arg_lo = canon_rat_add(canon_rat_mul(slope, lower), shift);
  const Rational arg_hi = canon_rat_add(canon_rat_mul(slope, upper), shift);
  // Lattice: tan/sec live on {pi/2+k*pi}; csc/cot on {k*pi}.
  const bool on_even_lattice = parsed.kind == PvTransFaceKind::Csc || parsed.kind == PvTransFaceKind::Cot;
  if (on_even_lattice && (arg_lo.is_zero() || arg_hi.is_zero()))
    return PvTransOutcome{PvTransOutcome::Kind::EdgePole, Expression()};
  const auto fn_at = [&](FnKind kind, const Rational& at) {
    return make_fn(kind, {canon_rat_expr(at)});
  };
  const auto body_at = [&](const Rational& at) -> Expression {
    if (at.is_zero() && !on_even_lattice) return number(1);   // cos(0)=1 / sec body (1+0)/1=1 (odd lattice only)
    Expression raw;
    if (parsed.kind == PvTransFaceKind::Tan) raw = fn_at(FnKind::Cos, at);  // tan: F = -(1/a) log|cos u|
    else if (parsed.kind == PvTransFaceKind::Sec)                                           // sec: F = (1/a) log|(1+sin u)/cos u|
      raw = make_mul({make_add({number(1), fn_at(FnKind::Sin, at)}), make_pow(fn_at(FnKind::Cos, at), number(-1))});
    else if (parsed.kind == PvTransFaceKind::Csc)                                           // csc: F = (1/a) log|(1-cos u)/sin u|
      raw = make_mul({make_add({number(1), make_mul({number(-1), fn_at(FnKind::Cos, at)})}), make_pow(fn_at(FnKind::Sin, at), number(-1))});
    else raw = fn_at(FnKind::Sin, at);                                      // cot: F = (1/a) log|sin u|
    return fold_exact(raw);   // cos(0)->1, sin(0)->0 etc. at rational bounds
  };
  const auto log_abs = [](const Expression& e) {
    if (const auto v = e.try_rational(); v && *v == Rational{1}) return number(0);   // log|1| = 0 (fold_exact leaves it)
    return make_fn(FnKind::Log, {make_fn(FnKind::Abs, {e})});
  };
  const auto total_scale = canon_rat_div(scale, slope);
  if (!total_scale) return unsupported;
  if (parsed.order == 1) {
    // PV = (sign/a) * (log|body(hi)| - log|body(lo)|), sign=-1 for tan only.
    Expression diff = make_add({log_abs(body_at(arg_hi)), make_mul({number(-1), log_abs(body_at(arg_lo))})});
    if (parsed.kind == PvTransFaceKind::Tan) diff = make_mul({number(-1), diff});
    Expression value = *total_scale == Rational{1} ? fold_exact(diff)
                                                    : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
    return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
  }
  // Orders >= 3 (odd): unroll the reduction recurrences into F(u) = algebraic + c*log|body(u)|.
  const auto build_f = [&](const Rational& at) -> std::optional<Expression> {
    const auto pow_at = [&](FnKind kind, long long exp) { return make_pow(fn_at(kind, at), number(exp)); };
    std::vector<Expression> terms;
    const auto add_coeff_term = [&](const Rational& coeff, const Expression& factor) {
      if (coeff == Rational{1}) terms.push_back(factor);
      else if (coeff == Rational{-1}) terms.push_back(make_mul({number(-1), factor}));
      else terms.push_back(make_mul({canon_rat_expr(coeff), factor}));
    };
    if (parsed.kind == PvTransFaceKind::Tan) {
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const bool first = ((parsed.order - m) / 2) % 2 == 0;
        add_coeff_term(Rational{first ? 1LL : -1LL, m - 1}, pow_at(FnKind::Tan, m - 1));
      }
      add_coeff_term(Rational{((parsed.order - 1) / 2) % 2 == 1 ? 1LL : -1LL, 1LL}, log_abs(body_at(at)));
    } else if (parsed.kind == PvTransFaceKind::Sec) {
      Rational ratio{1};
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const auto coeff = canon_rat_div(ratio, Rational{m - 1});
        if (!coeff) return std::nullopt;
        add_coeff_term(*coeff, make_mul({pow_at(FnKind::Cos, -(m - 2)), fn_at(FnKind::Tan, at)}));
        const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
        if (!next) return std::nullopt;
        ratio = *next;
      }
      add_coeff_term(ratio, log_abs(body_at(at)));
    } else if (parsed.kind == PvTransFaceKind::Csc) {
      Rational ratio{1};
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const auto coeff = canon_rat_div(ratio, Rational{m - 1});
        if (!coeff) return std::nullopt;
        add_coeff_term(canon_rat_neg(*coeff),
                       make_mul({pow_at(FnKind::Sin, -(m - 2)), pow_at(FnKind::Tan, -1)}));
        const auto next = canon_rat_div(canon_rat_mul(ratio, Rational{m - 2}), Rational{m - 1});
        if (!next) return std::nullopt;
        ratio = *next;
      }
      add_coeff_term(ratio, log_abs(body_at(at)));
    } else {  // Cot
      for (long long m = parsed.order; m >= 3; m -= 2) {
        const bool first = ((parsed.order - m) / 2) % 2 == 0;
        add_coeff_term(Rational{first ? -1LL : 1LL, m - 1}, pow_at(FnKind::Tan, m - 1));
      }
      add_coeff_term(Rational{((parsed.order - 1) / 2) % 2 == 0 ? 1LL : -1LL, 1LL}, log_abs(body_at(at)));
    }
    const Expression folded = fold_exact(terms.size() == 1 ? terms[0] : make_add(terms));
    return folded.is_null() ? std::nullopt : std::optional<Expression>{folded};
  };
  const auto f_hi = build_f(arg_hi);
  const auto f_lo = build_f(arg_lo);
  if (!f_hi || !f_lo) return unsupported;
  const Expression diff = make_add({*f_hi, make_mul({number(-1), *f_lo})});
  Expression value = *total_scale == Rational{1} ? fold_exact(diff)
                                                  : fold_exact(make_mul({canon_rat_expr(*total_scale), diff}));
  return value.is_null() ? unsupported : PvTransOutcome{PvTransOutcome::Kind::Value, value};
}

// [L-DEC-FUT-05 x-factor cancellation] x * face1(a*x^2+b) * face2(a*x^2+b)
// * ... (>= 1 catalog faces, all on the SAME pure-quadratic argument
// a*x^2+b, a != 0, no linear term) DOES close, unlike the bare quadratic
// face above: with u = a*x^2+b, du = 2a*x*dx, so the prefactor x
// cancels the Jacobian exactly (x*dx = du/(2a)) and the integral is
// (scale/(2a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (u(x) is then monotone and the substitution is a
// diffeomorphism away from x = 0, so the PV in x and the PV in u
// agree: F is even in u-u0 at each pole, and the O(eps^2) asymmetry of
// the u-exclusion vanishes as eps -> 0). A linear term (du/dx =
// 2a*x+c) breaks the cancellation and falls through to the quadratic
// refusal below. Delegation: rebuild every face in a dummy variable u
// with endpoints u(lo)/u(hi) and total scale scale/(2a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(2a))*(F(u_hi)-F(u_lo)), including the
// {k*pi} endpoint (EdgePole) check on the u endpoints. Publishing
// happens only when the u-space net exponents are odd on every hitting
// lattice (the same parity gate as pv_transcendental_product); even /
// over-cap nets fall through (nullopt) so the generic gate decides.
// Faces on DIFFERENT pure-quadratic arguments are decided Unsupported
// here (no common u, no delegation) -- the caller refuses by name.
// Returns nullopt when the shape does not match (caller falls
// through); otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x_factor(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct XFactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, XFactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = XFactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = XFactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<XFactorFace> faces;
  int x_factors = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_factors; continue; }
    XFactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_factors != 1) return std::nullopt;
  // Every face must sit on a pure quadratic a*x^2+b (ascending [b, c, a]).
  std::optional<DensePoly> first_dense;
  for (const XFactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 3u || (*dense)[2].is_zero() || !(*dense)[1].is_zero())
      return std::nullopt;   // non-quadratic argument or linear term: du/dx != 2a*x
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // u(x) not monotone across 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[2];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const XFactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    return canon_rat_add(canon_rat_mul(a, canon_rat_mul(x, x)), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{2}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const XFactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quartic x^3-factor cancellation] x^3 * face1(a*x^4+b) *
// face2(a*x^4+b) * ... (>= 1 catalog faces, all on the SAME pure-quartic
// argument a*x^4+b, a != 0, no x^3/x^2/x term) DOES close, unlike
// x*face(a*x^4+b): with u = a*x^4+b, du = 4a*x^3*dx, so the prefactor
// x^3 cancels the Jacobian exactly (x^3*dx = du/(4a)) and the integral
// is (scale/(4a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (u(x) is then monotone and the substitution is a
// diffeomorphism away from x = 0, so the PV in x and the PV in u
// agree, as for the quadratic x-factor slice). Any lower-degree term
// breaks the cancellation: du/dx = 4a*x^3 + 3c*x^2 + 2d*x + e is not
// a constant multiple of x^3, and x^3*dx/du is non-constant in u.
// Delegation: rebuild every face in a dummy variable u with endpoints
// u(lo)/u(hi) and total scale scale/(4a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(4a))*(F(u_hi)-F(u_lo)), including the
// {k*pi} endpoint (EdgePole) check on the u endpoints. Publishing
// happens only when the u-space net exponents are odd on every
// hitting lattice (the same parity gate as pv_transcendental_product);
// even / over-cap nets fall through (nullopt) so the generic gate
// decides. Faces on DIFFERENT pure-quartic arguments are decided
// Unsupported here (no common u, no delegation) -- the caller
// refuses by name. Returns nullopt when the shape does not match
// (caller falls through); otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x3_quartic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X3FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X3FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X3FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X3FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X3FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X3FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 3) return std::nullopt;
  // Every face must sit on a pure quartic a*x^4+b (ascending [b, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X3FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 5u || (*dense)[4].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero())
      return std::nullopt;   // non-quartic argument or lower term: du/dx != 4a*x^3
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // u(x) not monotone across 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[4];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X3FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    return canon_rat_add(canon_rat_mul(a, canon_rat_mul(x2, x2)), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{4}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X3FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quintic x^4-factor cancellation] x^4 * face1(a*x^5+b) *
// face2(a*x^5+b) * ... (>= 1 catalog faces, all on the SAME pure-quintic
// argument a*x^5+b, a != 0, no x^4/x^3/x^2/x term) DOES close, unlike
// the bare quintic face above: with u = a*x^5+b, du = 5a*x^4*dx, so
// the prefactor x^4 cancels the Jacobian exactly (x^4*dx = du/(5a))
// and the integral is (scale/(5a)) * F(u) evaluated at u(lo), u(hi),
// where F is the ordinary antiderivative of the face PRODUCT in u --
// the single-face recurrences for one face, or the >2-face /
// net-exponent machinery (pv_transcendental_product) for >= 2 faces.
// The interval must not straddle x = 0 (the Jacobian vanishes there,
// so the substitution is not a diffeomorphism at that point;
// mirroring the quartic x^3 slice, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 5a*x^4 + 4c*x^3 + ... is not a constant multiple of x^4, and
// x^4*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(5a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly (scale/(5a))*(F(u_hi)-
// F(u_lo)), including the {k*pi} endpoint (EdgePole) check on the u
// endpoints. Publishing happens only when the u-space net exponents
// are odd on every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-quintic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt
// when the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x4_quintic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X4FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X4FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X4FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X4FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X4FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X4FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 4) return std::nullopt;
  // Every face must sit on a pure quintic a*x^5+b (ascending [b, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X4FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 6u || (*dense)[5].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero())
      return std::nullopt;   // non-quintic argument or lower term: du/dx != 5a*x^4
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[5];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X4FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x5 = canon_rat_mul(canon_rat_mul(x2, x2), x);
    return canon_rat_add(canon_rat_mul(a, x5), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{5}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X4FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 sextic x^5-factor cancellation] x^5 * face1(a*x^6+b) *
// face2(a*x^6+b) * ... (>= 1 catalog faces, all on the SAME pure-sextic
// argument a*x^6+b, a != 0, no x^5/x^4/x^3/x^2/x term) DOES close, unlike
// the bare sextic face above: with u = a*x^6+b, du = 6a*x^5*dx, so the
// prefactor x^5 cancels the Jacobian exactly (x^5*dx = du/(6a)) and the
// integral is (scale/(6a)) * F(u) evaluated at u(lo), u(hi), where F is
// the ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (the Jacobian vanishes there, so the substitution is
// not a diffeomorphism at that point; mirroring the quartic x^3 and
// quintic x^4 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 6a*x^5 + 5c*x^4 +
// ... is not a constant multiple of x^5, and x^5*dx/du is non-constant
// in u. Delegation: rebuild every face in a dummy variable u with
// endpoints u(lo)/u(hi) and total scale scale/(6a) and call
// pv_transcendental_odd_order there -- its affine slope is 1, so it
// returns exactly (scale/(6a))*(F(u_hi)-F(u_lo)), including the {k*pi}
// endpoint (EdgePole) check on the u endpoints. Publishing happens only
// when the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap nets
// fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-sextic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x5_sextic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X5FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X5FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X5FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X5FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X5FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X5FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 5) return std::nullopt;
  // Every face must sit on a pure sextic a*x^6+b (ascending [b, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X5FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 7u || (*dense)[6].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero())
      return std::nullopt;   // non-sextic argument or lower term: du/dx != 6a*x^5
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[6];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X5FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x3 = canon_rat_mul(x2, x);
    const Rational x6 = canon_rat_mul(x3, x3);
    return canon_rat_add(canon_rat_mul(a, x6), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{6}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X5FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 septic x^6-factor cancellation] x^6 * face1(a*x^7+b) *
// face2(a*x^7+b) * ... (>= 1 catalog faces, all on the SAME pure-septic
// argument a*x^7+b, a != 0, no x^6/x^5/x^4/x^3/x^2/x term) DOES close, unlike
// the bare septic face below: with u = a*x^7+b, du = 7a*x^6*dx, so the
// prefactor x^6 cancels the Jacobian exactly (x^6*dx = du/(7a)) and the
// integral is (scale/(7a)) * F(u) evaluated at u(lo), u(hi), where F is
// the ordinary antiderivative of the face PRODUCT in u -- the single-face
// recurrences for one face, or the >2-face / net-exponent machinery
// (pv_transcendental_product) for >= 2 faces. The interval must not
// straddle x = 0 (the Jacobian vanishes there, so the substitution is
// not a diffeomorphism at that point; mirroring the quartic x^3,
// quintic x^4 and sextic x^5 slices, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 7a*x^6 + 6c*x^5 + ... is not a constant multiple of x^6, and
// x^6*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(7a) and call pv_transcendental_odd_order there -- its affine
// slope is 1, so it returns exactly (scale/(7a))*(F(u_hi)-F(u_lo)),
// including the {k*pi} endpoint (EdgePole) check on the u endpoints.
// Publishing happens only when the u-space net exponents are odd on
// every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-septic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt when
// the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x6_septic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X6FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X6FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X6FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X6FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X6FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X6FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 6) return std::nullopt;
  // Every face must sit on a pure septic a*x^7+b (ascending [b, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X6FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 8u || (*dense)[7].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero())
      return std::nullopt;   // non-septic argument or lower term: du/dx != 7a*x^6
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[7];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X6FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x7 = canon_rat_mul(canon_rat_mul(x4, x2), x);
    return canon_rat_add(canon_rat_mul(a, x7), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{7}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X6FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 octic x^7-factor cancellation] x^7 * face1(a*x^8+b) *
// face2(a*x^8+b) * ... (>= 1 catalog faces, all on the SAME pure-octic
// argument a*x^8+b, a != 0, no x^7/x^6/x^5/x^4/x^3/x^2/x term) DOES close,
// unlike the bare octic face below: with u = a*x^8+b, du = 8a*x^7*dx, so
// the prefactor x^7 cancels the Jacobian exactly (x^7*dx = du/(8a)) and
// the integral is (scale/(8a)) * F(u) evaluated at u(lo), u(hi), where F
// is the ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5 and septic x^6 slices,
// straddling intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 8a*x^7 + 7c*x^6 + ... is not a constant
// multiple of x^7, and x^7*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(8a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(8a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-octic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x7_octic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X7FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X7FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X7FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X7FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X7FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X7FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 7) return std::nullopt;
  // Every face must sit on a pure octic a*x^8+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X7FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 9u || (*dense)[8].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero())
      return std::nullopt;   // non-octic argument or lower term: du/dx != 8a*x^7
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[8];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X7FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    return canon_rat_add(canon_rat_mul(a, x8), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{8}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X7FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 nonic x^8-factor cancellation] x^8 * face1(a*x^9+b) *
// face2(a*x^9+b) * ... (>= 1 catalog faces, all on the SAME pure-nonic
// (degree-9) argument a*x^9+b, a != 0, no x^8/x^7/x^6/x^5/x^4/x^3/x^2/x
// term) DOES close, unlike the bare nonic face below: with u = a*x^9+b,
// du = 9a*x^8*dx, so the prefactor x^8 cancels the Jacobian exactly
// (x^8*dx = du/(9a)) and the integral is (scale/(9a)) * F(u) evaluated
// at u(lo), u(hi), where F is the ordinary antiderivative of the face
// PRODUCT in u -- the single-face recurrences for one face, or the
// >2-face / net-exponent machinery (pv_transcendental_product) for >= 2
// faces. The interval must not straddle x = 0 (the Jacobian vanishes
// there, so the substitution is not a diffeomorphism at that point;
// mirroring the quartic x^3, quintic x^4, sextic x^5, septic x^6 and
// octic x^7 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 9a*x^8 + 8c*x^7
// + ... is not a constant multiple of x^8, and x^8*dx/du is
// non-constant in u. Delegation: rebuild every face in a dummy
// variable u with endpoints u(lo)/u(hi) and total scale scale/(9a)
// and call pv_transcendental_odd_order there -- its affine slope is
// 1, so it returns exactly (scale/(9a))*(F(u_hi)-F(u_lo)), including
// the {k*pi} endpoint (EdgePole) check on the u endpoints.
// Publishing happens only when the u-space net exponents are odd on
// every hitting lattice (the same parity gate as
// pv_transcendental_product); even / over-cap nets fall through
// (nullopt) so the generic gate decides. Faces on DIFFERENT
// pure-nonic arguments are decided Unsupported here (no common u,
// no delegation) -- the caller refuses by name. Returns nullopt when
// the shape does not match (caller falls through); otherwise a
// decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x8_nonic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X8FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X8FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X8FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X8FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X8FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X8FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 8) return std::nullopt;
  // Every face must sit on a pure nonic a*x^9+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X8FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 10u || (*dense)[9].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero())
      return std::nullopt;   // non-nonic argument or lower term: du/dx != 9a*x^8
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[9];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X8FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x9 = canon_rat_mul(x8, x);
    return canon_rat_add(canon_rat_mul(a, x9), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{9}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X8FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 decic x^9-factor cancellation] x^9 * face1(a*x^10+b) *
// face2(a*x^10+b) * ... (>= 1 catalog faces, all on the SAME pure-decic
// (degree-10) argument a*x^10+b, a != 0, no x^9/x^8/x^7/x^6/x^5/x^4/
// x^3/x^2/x term) DOES close, unlike the bare decic face below: with
// u = a*x^10+b, du = 10a*x^9*dx, so the prefactor x^9 cancels the
// Jacobian exactly (x^9*dx = du/(10a)) and the integral is
// (scale/(10a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7 and
// nonic x^8 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 10a*x^9 +
// 9c*x^8 + ... is not a constant multiple of x^9, and
// x^9*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(10a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(10a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-decic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x9_decic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X9FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X9FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X9FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X9FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X9FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X9FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 9) return std::nullopt;
  // Every face must sit on a pure decic a*x^10+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X9FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 11u || (*dense)[10].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero())
      return std::nullopt;   // non-decic argument or lower term: du/dx != 10a*x^9
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[10];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X9FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x10 = canon_rat_mul(x8, x2);
    return canon_rat_add(canon_rat_mul(a, x10), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{10}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X9FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 undecic x^10-factor cancellation] x^10 * face1(a*x^11+b) *
// face2(a*x^11+b) * ... (>= 1 catalog faces, all on the SAME pure-undecic
// (degree-11) argument a*x^11+b, a != 0, no x^10/x^9/x^8/x^7/x^6/x^5/x^4/
// x^3/x^2/x term) DOES close, unlike the bare undecic face above: with
// u = a*x^11+b, du = 11a*x^10*dx, so the prefactor x^10 cancels the
// Jacobian exactly (x^10*dx = du/(11a)) and the integral is
// (scale/(11a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8 and decic x^9 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 11a*x^10 +
// 10c*x^9 + ... is not a constant multiple of x^10, and
// x^10*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(11a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(11a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-undecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x10_undecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X10FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X10FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X10FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X10FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X10FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X10FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 10) return std::nullopt;
  // Every face must sit on a pure undecic a*x^11+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X10FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 12u || (*dense)[11].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero())
      return std::nullopt;   // non-undecic argument or lower term: du/dx != 11a*x^10
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[11];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X10FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x10 = canon_rat_mul(x8, x2);
    const Rational x11 = canon_rat_mul(x10, x);
    return canon_rat_add(canon_rat_mul(a, x11), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{11}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X10FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 dodecic x^11-factor cancellation] x^11 * face1(a*x^12+b) *
// face2(a*x^12+b) * ... (>= 1 catalog faces, all on the SAME pure-dodecic
// (degree-12) argument a*x^12+b, a != 0, no x^11/x^10/x^9/x^8/x^7/x^6/x^5/
// x^4/x^3/x^2/x term) DOES close, unlike the bare dodecic face below: with
// u = a*x^12+b, du = 12a*x^11*dx, so the prefactor x^11 cancels the
// Jacobian exactly (x^11*dx = du/(12a)) and the integral is
// (scale/(12a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9 and undecic x^10 slices, straddling intervals fall
// through). Any lower-degree term breaks the cancellation: du/dx =
// 12a*x^11 + 11c*x^10 + ... is not a constant multiple of x^11, and
// x^11*dx/du is non-constant in u. Delegation: rebuild every face in
// a dummy variable u with endpoints u(lo)/u(hi) and total scale
// scale/(12a) and call pv_transcendental_odd_order there -- its
// affine slope is 1, so it returns exactly
// (scale/(12a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-dodecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x11_dodecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X11FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X11FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X11FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X11FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X11FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X11FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 11) return std::nullopt;
  // Every face must sit on a pure dodecic a*x^12+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X11FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 13u || (*dense)[12].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero())
      return std::nullopt;   // non-dodecic argument or lower term: du/dx != 12a*x^11
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[12];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X11FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    return canon_rat_add(canon_rat_mul(a, x12), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{12}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X11FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tridecic x^12-factor cancellation] x^12 * face1(a*x^13+b) *
// face2(a*x^13+b) * ... (>= 1 catalog faces, all on the SAME pure-tridecic
// (degree-13) argument a*x^13+b, a != 0, no x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tridecic face below: with
// u = a*x^13+b, du = 13a*x^12*dx, so the prefactor x^12 cancels the
// Jacobian exactly (x^12*dx = du/(13a)) and the integral is
// (scale/(13a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10 and dodecic x^11 slices, straddling
// intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 13a*x^12 + 12c*x^11 + ... is not a constant
// multiple of x^12, and x^12*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(13a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(13a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tridecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x12_tridecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X12FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X12FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X12FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X12FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X12FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X12FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 12) return std::nullopt;
  // Every face must sit on a pure tridecic a*x^13+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X12FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 14u || (*dense)[13].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero())
      return std::nullopt;   // non-tridecic argument or lower term: du/dx != 13a*x^12
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[13];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X12FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x13 = canon_rat_mul(x12, x);
    return canon_rat_add(canon_rat_mul(a, x13), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{13}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X12FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tetradecic x^13-factor cancellation] x^13 * face1(a*x^14+b) *
// face2(a*x^14+b) * ... (>= 1 catalog faces, all on the SAME pure-tetradecic
// (degree-14) argument a*x^14+b, a != 0, no x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tetradecic face below: with
// u = a*x^14+b, du = 14a*x^13*dx, so the prefactor x^13 cancels the
// Jacobian exactly (x^13*dx = du/(14a)) and the integral is
// (scale/(14a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11 and tridecic x^12 slices, straddling
// intervals fall through). Any lower-degree term breaks the
// cancellation: du/dx = 14a*x^13 + 13c*x^12 + ... is not a constant
// multiple of x^13, and x^13*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(14a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(14a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tetradecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x13_tetradecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X13FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X13FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X13FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X13FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X13FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X13FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 13) return std::nullopt;
  // Every face must sit on a pure tetradecic a*x^14+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X13FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 15u || (*dense)[14].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero())
      return std::nullopt;   // non-tetradecic argument or lower term: du/dx != 14a*x^13
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[14];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X13FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x14 = canon_rat_mul(x12, x2);
    return canon_rat_add(canon_rat_mul(a, x14), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{14}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X13FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 pentadecic x^14-factor cancellation] x^14 * face1(a*x^15+b) *
// face2(a*x^15+b) * ... (>= 1 catalog faces, all on the SAME pure-pentadecic
// (degree-15) argument a*x^15+b, a != 0, no x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare pentadecic face below: with
// u = a*x^15+b, du = 15a*x^14*dx, so the prefactor x^14 cancels the
// Jacobian exactly (x^14*dx = du/(15a)) and the integral is
// (scale/(15a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12 and
// tetradecic x^13 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 15a*x^14 + 14c*x^13 + ... is not a constant
// multiple of x^14, and x^14*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(15a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(15a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-pentadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x14_pentadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X14FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X14FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X14FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X14FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X14FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X14FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 14) return std::nullopt;
  // Every face must sit on a pure pentadecic a*x^15+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X14FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 16u || (*dense)[15].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero())
      return std::nullopt;   // non-pentadecic argument or lower term: du/dx != 15a*x^14
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[15];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X14FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x12 = canon_rat_mul(x8, x4);
    const Rational x15 = canon_rat_mul(canon_rat_mul(x12, x2), x);
    return canon_rat_add(canon_rat_mul(a, x15), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{15}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X14FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 hexadecic x^15-factor cancellation] x^15 * face1(a*x^16+b) *
// face2(a*x^16+b) * ... (>= 1 catalog faces, all on the SAME pure-hexadecic
// (degree-16) argument a*x^16+b, a != 0, no x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare hexadecic face below: with
// u = a*x^16+b, du = 16a*x^15*dx, so the prefactor x^15 cancels the
// Jacobian exactly (x^15*dx = du/(16a)) and the integral is
// (scale/(16a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13 and pentadecic x^14 slices, straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 16a*x^15 + 15c*x^14 + ... is not a constant
// multiple of x^15, and x^15*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(16a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(16a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-hexadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x15_hexadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X15FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X15FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X15FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X15FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X15FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X15FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 15) return std::nullopt;
  // Every face must sit on a pure hexadecic a*x^16+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X15FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 17u || (*dense)[16].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero())
      return std::nullopt;   // non-hexadecic argument or lower term: du/dx != 16a*x^15
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[16];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X15FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    return canon_rat_add(canon_rat_mul(a, x16), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{16}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X15FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 heptadecic x^16-factor cancellation] x^16 * face1(a*x^17+b) *
// face2(a*x^17+b) * ... (>= 1 catalog faces, all on the SAME pure-heptadecic
// (degree-17) argument a*x^17+b, a != 0, no x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare heptadecic face below: with
// u = a*x^17+b, du = 17a*x^16*dx, so the prefactor x^16 cancels the
// Jacobian exactly (x^16*dx = du/(17a)) and the integral is
// (scale/(17a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 17a*x^16 + 16c*x^15 + ... is not a constant
// multiple of x^16, and x^16*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(17a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(17a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-heptadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x16_heptadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X16FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X16FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X16FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X16FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X16FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X16FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 16) return std::nullopt;
  // Every face must sit on a pure heptadecic a*x^17+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X16FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 18u || (*dense)[17].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero())
      return std::nullopt;   // non-heptadecic argument or lower term: du/dx != 17a*x^16
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[17];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X16FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x17 = canon_rat_mul(x16, x);
    return canon_rat_add(canon_rat_mul(a, x17), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{17}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X16FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 octodecic x^17-factor cancellation] x^17 * face1(a*x^18+b) *
// face2(a*x^18+b) * ... (>= 1 catalog faces, all on the SAME pure-octodecic
// (degree-18) argument a*x^18+b, a != 0, no x^18/x^17/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare octodecic face below: with
// u = a*x^18+b, du = 18a*x^17*dx, so the prefactor x^17 cancels the
// Jacobian exactly (x^17*dx = du/(18a)) and the integral is
// (scale/(18a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 18a*x^17 + 16c*x^15 + ... is not a constant
// multiple of x^17, and x^17*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(18a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(18a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-octodecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x17_octodecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X17FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X17FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X17FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X17FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X17FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X17FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 17) return std::nullopt;
  // Every face must sit on a pure octodecic a*x^18+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X17FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 19u || (*dense)[18].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero())
      return std::nullopt;   // non-octodecic argument or lower term: du/dx != 18a*x^17
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[18];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X17FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    return canon_rat_add(canon_rat_mul(a, x18), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{18}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X17FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 enneadecic x^18-factor cancellation] x^18 * face1(a*x^19+b) *
// face2(a*x^19+b) * ... (>= 1 catalog faces, all on the SAME pure-enneadecic
// (degree-19) argument a*x^19+b, a != 0, no x^19/x^18/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare enneadecic face below: with
// u = a*x^19+b, du = 19a*x^18*dx, so the prefactor x^18 cancels the
// Jacobian exactly (x^18*dx = du/(19a)) and the integral is
// (scale/(19a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 19a*x^18 + 16c*x^15 + ... is not a constant
// multiple of x^18, and x^18*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(19a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(19a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-enneadecic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x18_enneadecic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X18FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X18FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X18FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X18FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X18FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X18FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 18) return std::nullopt;
  // Every face must sit on a pure enneadecic a*x^19+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X18FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 20u || (*dense)[19].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero())
      return std::nullopt;   // non-enneadecic argument or lower term: du/dx != 19a*x^18
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[19];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X18FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    return canon_rat_add(canon_rat_mul(a, x19), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{19}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X18FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 icosaedic x^19-factor cancellation] x^19 * face1(a*x^20+b) *
// face2(a*x^20+b) * ... (>= 1 catalog faces, all on the SAME pure-icosaedic
// (degree-20) argument a*x^20+b, a != 0, no x^20/x^19/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare icosaedic face below: with
// u = a*x^20+b, du = 20a*x^19*dx, so the prefactor x^19 cancels the
// Jacobian exactly (x^19*dx = du/(20a)) and the integral is
// (scale/(20a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 20a*x^19 + 16c*x^15 + ... is not a constant
// multiple of x^19, and x^19*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(20a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(20a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-icosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x19_icosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X19FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X19FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X19FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X19FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X19FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X19FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 19) return std::nullopt;
  // Every face must sit on a pure icosaedic a*x^20+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X19FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 21u || (*dense)[20].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero())
      return std::nullopt;   // non-icosaedic argument or lower term: du/dx != 20a*x^19
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[20];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X19FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    return canon_rat_add(canon_rat_mul(a, x20), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{20}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X19FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 unicosaedic x^20-factor cancellation] x^20 * face1(a*x^21+b) *
// face2(a*x^21+b) * ... (>= 1 catalog faces, all on the SAME pure-unicosaedic
// (degree-21) argument a*x^21+b, a != 0, no x^20/x^19/x^18/x^17/x^16/
// x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare unicosaedic face below: with
// u = a*x^21+b, du = 21a*x^20*dx, so the prefactor x^20 cancels the
// Jacobian exactly (x^20*dx = du/(21a)) and the integral is
// (scale/(21a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 21a*x^20 + 16c*x^15 + ... is not a constant
// multiple of x^20, and x^20*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(21a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(21a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-unicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x20_unicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X20FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X20FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X20FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X20FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X20FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X20FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 20) return std::nullopt;
  // Every face must sit on a pure unicosaedic a*x^21+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X20FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 22u || (*dense)[21].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero())
      return std::nullopt;   // non-unicosaedic argument or lower term: du/dx != 21a*x^20
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[21];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X20FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    return canon_rat_add(canon_rat_mul(a, x21), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{21}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X20FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 vicosaedic x^21-factor cancellation] x^21 * face1(a*x^22+b) *
// face2(a*x^22+b) * ... (>= 1 catalog faces, all on the SAME pure-vicosaedic
// (degree-22) argument a*x^22+b, a != 0, no x^21/x^20/x^19/x^18/
// x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare vicosaedic face below: with
// u = a*x^22+b, du = 22a*x^21*dx, so the prefactor x^21 cancels the
// Jacobian exactly (x^21*dx = du/(22a)) and the integral is
// (scale/(22a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 22a*x^21 + 16c*x^15 + ... is not a constant
// multiple of x^21, and x^21*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(22a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(22a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-vicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x21_vicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X21FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X21FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X21FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X21FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X21FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X21FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 21) return std::nullopt;
  // Every face must sit on a pure vicosaedic a*x^22+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X21FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 23u || (*dense)[22].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero())
      return std::nullopt;   // non-vicosaedic argument or lower term: du/dx != 22a*x^21
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[22];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X21FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    return canon_rat_add(canon_rat_mul(a, x22), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{22}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X21FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 unvicosaedic x^22-factor cancellation] x^22 * face1(a*x^23+b) *
// face2(a*x^23+b) * ... (>= 1 catalog faces, all on the SAME pure-unvicosaedic
// (degree-23) argument a*x^23+b, a != 0, no x^22/x^21/x^20/x^19/
// x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare unvicosaedic face below: with
// u = a*x^23+b, du = 23a*x^22*dx, so the prefactor x^22 cancels the
// Jacobian exactly (x^22*dx = du/(23a)) and the integral is
// (scale/(23a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 23a*x^22 + 16c*x^15 + ... is not a constant
// multiple of x^22, and x^22*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(23a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(23a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-unvicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x22_unvicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X22FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X22FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X22FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X22FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X22FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X22FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 22) return std::nullopt;
  // Every face must sit on a pure unvicosaedic a*x^23+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X22FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 24u || (*dense)[23].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero())
      return std::nullopt;   // non-unvicosaedic argument or lower term: du/dx != 23a*x^22
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[23];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X22FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    return canon_rat_add(canon_rat_mul(a, x23), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{23}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X22FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 tetravicosaedic x^23-factor cancellation] x^23 * face1(a*x^24+b) *
// face2(a*x^24+b) * ... (>= 1 catalog faces, all on the SAME pure-tetravicosaedic
// (degree-24) argument a*x^24+b, a != 0, no x^23/x^22/x^21/x^20/
// x^19/x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare tetravicosaedic face below: with
// u = a*x^24+b, du = 24a*x^23*dx, so the prefactor x^23 cancels the
// Jacobian exactly (x^23*dx = du/(24a)) and the integral is
// (scale/(24a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 24a*x^23 + 16c*x^15 + ... is not a constant
// multiple of x^23, and x^23*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(24a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(24a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-tetravicosaedic arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x23_tetravicosaedic_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X23FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X23FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X23FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X23FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X23FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X23FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 23) return std::nullopt;
  // Every face must sit on a pure tetravicosaedic a*x^24+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X23FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 25u || (*dense)[24].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero() || !(*dense)[23].is_zero())
      return std::nullopt;   // non-tetravicosaedic argument or lower term: du/dx != 24a*x^23
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[24];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X23FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    const Rational x24 = canon_rat_mul(x23, x);
    return canon_rat_add(canon_rat_mul(a, x24), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{24}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X23FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 pentavigesimal x^24-factor cancellation] x^24 * face1(a*x^25+b) *
// face2(a*x^25+b) * ... (>= 1 catalog faces, all on the SAME pure-pentavigesimal
// (degree-25) argument a*x^25+b, a != 0, no x^24/x^23/x^22/x^21/
// x^20/x^19/x^18/x^17/x^16/x^15/x^14/x^13/x^12/x^11/x^10/x^9/x^8/x^7/x^6/
// x^5/x^4/x^3/x^2/x term) DOES close, unlike the bare pentavigesimal face below: with
// u = a*x^25+b, du = 25a*x^24*dx, so the prefactor x^24 cancels the
// Jacobian exactly (x^24*dx = du/(25a)) and the integral is
// (scale/(25a)) * F(u) evaluated at u(lo), u(hi), where F is the
// ordinary antiderivative of the face PRODUCT in u -- the
// single-face recurrences for one face, or the >2-face / net-exponent
// machinery (pv_transcendental_product) for >= 2 faces. The interval
// must not straddle x = 0 (the Jacobian vanishes there, so the
// substitution is not a diffeomorphism at that point; mirroring the
// quartic x^3, quintic x^4, sextic x^5, septic x^6, octic x^7, nonic
// x^8, decic x^9, undecic x^10, dodecic x^11, tridecic x^12,
// tetradecic x^13, pentadecic x^14 and hexadecic x^15 slices,
// straddling intervals fall through). Any
// lower-degree term breaks the cancellation: du/dx = 25a*x^24 + 16c*x^15 + ... is not a constant
// multiple of x^24, and x^24*dx/du is non-constant in u. Delegation:
// rebuild every face in a dummy variable u with endpoints u(lo)/u(hi)
// and total scale scale/(25a) and call pv_transcendental_odd_order
// there -- its affine slope is 1, so it returns exactly
// (scale/(25a))*(F(u_hi)-F(u_lo)), including the {k*pi} endpoint
// (EdgePole) check on the u endpoints. Publishing happens only when
// the u-space net exponents are odd on every hitting lattice (the
// same parity gate as pv_transcendental_product); even / over-cap
// nets fall through (nullopt) so the generic gate decides. Faces on
// DIFFERENT pure-pentavigesimal arguments are decided Unsupported here (no
// common u, no delegation) -- the caller refuses by name. Returns
// nullopt when the shape does not match (caller falls through);
// otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_x24_pentavigesimal_factor(
    const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct X24FactorFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, X24FactorFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = X24FactorFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = X24FactorFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<X24FactorFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    X24FactorFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != 24) return std::nullopt;
  // Every face must sit on a pure pentavigesimal a*x^25+b (ascending [b, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, a]).
  std::optional<DensePoly> first_dense;
  for (const X24FactorFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != 26u || (*dense)[25].is_zero() || !(*dense)[1].is_zero() ||
        !(*dense)[2].is_zero() || !(*dense)[3].is_zero() || !(*dense)[4].is_zero() ||
        !(*dense)[5].is_zero() || !(*dense)[6].is_zero() || !(*dense)[7].is_zero() ||
        !(*dense)[8].is_zero() || !(*dense)[9].is_zero() || !(*dense)[10].is_zero() ||
        !(*dense)[11].is_zero() || !(*dense)[12].is_zero() || !(*dense)[13].is_zero() ||
        !(*dense)[14].is_zero() || !(*dense)[15].is_zero() || !(*dense)[16].is_zero() || !(*dense)[17].is_zero() || !(*dense)[18].is_zero() || !(*dense)[19].is_zero() || !(*dense)[20].is_zero() || !(*dense)[21].is_zero() || !(*dense)[22].is_zero() || !(*dense)[23].is_zero() || !(*dense)[24].is_zero())
      return std::nullopt;   // non-pentavigesimal argument or lower term: du/dx != 25a*x^24
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[25];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const X24FactorFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return std::nullopt;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return std::nullopt;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  if (!cos_lattice && !sin_lattice && !both_lattice) return std::nullopt;
  const auto u_at = [&](const Rational& x) {
    const Rational x2 = canon_rat_mul(x, x);
    const Rational x4 = canon_rat_mul(x2, x2);
    const Rational x8 = canon_rat_mul(x4, x4);
    const Rational x16 = canon_rat_mul(x8, x8);
    const Rational x18 = canon_rat_mul(x16, x2);
    const Rational x19 = canon_rat_mul(x18, x);
    const Rational x20 = canon_rat_mul(x19, x);
    const Rational x21 = canon_rat_mul(x20, x);
    const Rational x22 = canon_rat_mul(x21, x);
    const Rational x23 = canon_rat_mul(x22, x);
    const Rational x24 = canon_rat_mul(x23, x);
    const Rational x25 = canon_rat_mul(x24, x);
    return canon_rat_add(canon_rat_mul(a, x25), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{25}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const X24FactorFace& face : faces) {
    const Expression base = make_fn(face.kind, {u_var});
    rewritten_faces.push_back(face.exponent == 1 ? base : make_pow(base, number(face.exponent)));
  }
  const Expression rewritten_product = rewritten_faces.size() == 1u ? rewritten_faces[0]
                                                                     : make_mul(rewritten_faces);
  const Expression rewritten = *total_scale == Rational{1}
      ? rewritten_product
      : make_mul({canon_rat_expr(*total_scale), rewritten_product});
  return std::optional<PvTransOutcome>{pv_transcendental_odd_order(rewritten, u_var, u_lo, u_hi)};
}

// [L-DEC-FUT-05 quadratic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a GENERAL quadratic argument
// u = a*x^2 + c*x + b (a != 0; c and b arbitrary rationals), optionally
// times a rational scale. Completing the square reduces it to the pure
// case: u = a*(x + c/(2a))^2 + (b - c^2/(4a)). With the shifted variable
// y = x + c/(2a) this is u = a*y^2 + b', so du/dx = du/dy = 2a*y and the
// Jacobian correction dx/du = 1/(2a*y) = (1/(2a))*(u-b')^(-1/2) (up to
// the branch sign of y) is NON-CONSTANT in u -- the linear term only
// shifts the vertex, it does not restore a constant Jacobian. The affine
// reduction recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u)*(u-b')^(-1/2), and
// differentiating any F(u)*(u-b')^(-1/2) candidate introduces a
// (u-b')^(-3/2) term the recurrences cannot absorb. Hence the
// substitution NEVER closes for a != 0 (the Jacobian would be constant
// only for a == 0, i.e. the affine slice above): no F(hi)-F(lo) value in
// x is licensed. Returning true therefore means "attempted and did not
// close"; the caller refuses with a named NotSupported, never a value.
// Products and even/over-cap orders are outside this slice and fall
// through to the generic gate.
// Roteador parametrizado: um unico corpo para os 24 graus (2..25).
// Reconhece uma face impar de ordem limitada em argumento polinomial
// de grau `degree` (dense ascending de tamanho degree+1, coeficiente
// lider nao-nulo): a substituicao provadamente nao fecha (Jacobian
// nao-constante), logo a recusa nomeada do roteador acima.
bool single_face_no_close_attempt(const Expression& expression, const Expression& var,
                                  long long degree) {
  ParsedPvFace parsed;
  Expression arg;
  const auto match_face = [&](const Expression& cand, ParsedPvFace& out, Expression& out_arg) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && cand.fn_kind() == FnKind::Tan &&
        ast_arg_count(cand) == 1) { out = {PvTransFaceKind::Tan, 1}; out_arg = ast_arg_at(cand, 0); return true; }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() && exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        switch (base.fn_kind()) {
          case FnKind::Tan: out = e > 0 ? ParsedPvFace{PvTransFaceKind::Tan, e}
                                        : ParsedPvFace{PvTransFaceKind::Cot, -e}; break;
          case FnKind::Cos: if (e < 0) { out = {PvTransFaceKind::Sec, -e}; break; } return false;
          case FnKind::Sin: if (e < 0) { out = {PvTransFaceKind::Csc, -e}; break; } return false;
          default: return false;
        }
        out_arg = ast_arg_at(base, 0);
        return true;
      }
    }
    return false;
  };
  bool have_face = false;
  if (match_face(expression, parsed, arg)) {
    have_face = true;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors; canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.try_rational()) continue;  // rational scale only
      ParsedPvFace f; Expression a;
      if (!match_face(factor, f, a) || have_face) return false;
      parsed = f; arg = a; have_face = true;
    }
  } else {
    return false;
  }
  if (!have_face) return false;
  if (parsed.order < 1 || parsed.order % 2 == 0 || parsed.order > kMaxPvTransOrder) return false;
  const auto dense = solver_detail::univariate_coeffs(arg, var, Assumptions{});
  if (!dense || dense->size() != static_cast<std::size_t>(degree + 1)) return false;
  return !(*dense)[static_cast<std::size_t>(degree)].is_zero();
}

// [L-DEC-FUT-05 cubic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a cubic argument
// u = a*x^3 + c2*x^2 + c1*x + b (a != 0; the pure a*x^3+b case is
// c2 = c1 = 0), optionally times a rational scale. Completing the
// cube -- the shift y = x + c2/(3a) that depresses the cubic --
// reduces it to u = a*y^3 + p*y + q with p, q rational, so
// du/dy = 3a*y^2 + p is NON-CONSTANT for every a != 0 (for pure
// a*x^3+b, p = 0 and dx/du = (1/(3a))*((u-b)/a)^(-2/3), a fractional
// power; for p != 0, y is a root of a*y^3+p*y+q-u = 0, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * (3a*y^2+p)^(-1), and differentiating any F(u)-candidate
// introduces (3a*y^2+p)^(-2) terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 quintic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a quintic argument
// u = a*x^5 + c*x^4 + d*x^3 + e*x^2 + f*x + b (a != 0; the pure
// a*x^5+b case is c = d = e = f = 0), optionally times a rational
// scale. Completing the fifth power -- the shift y = x + c/(5a) that
// depresses the quintic -- removes the x^4 term, reducing it to
// u = a*y^5 + p*y^3 + q*y^2 + r*y + s, so du/dy = 5a*y^4 + 3p*y^2 +
// 2q*y + r is NON-CONSTANT for every a != 0 (for pure a*x^5+b,
// dx/du = (1/(5a))*((u-b)/a)^(-4/5), a fractional power of u; for
// the general case y is a root of a degree-5 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-9/5)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 sextic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a sextic argument
// u = a*x^6 + c*x^5 + d*x^4 + e*x^3 + f*x^2 + g*x + b (a != 0; the pure
// a*x^6+b case is c = d = e = f = g = 0), optionally times a rational
// scale. Completing the sixth power -- the shift y = x + c/(6a) that
// depresses the sextic -- removes the x^5 term, reducing it to
// u = a*y^6 + p*y^4 + q*y^3 + r*y^2 + s*y + t, so du/dy = 6a*y^5 +
// 4p*y^3 + 3q*y^2 + 2r*y + s is NON-CONSTANT for every a != 0 (for
// pure a*x^6+b, dx/du = (1/(6a))*((u-b)/a)^(-5/6), a fractional power
// of u; for the general case y is a root of a degree-6 equation in u,
// not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-11/6)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 septic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a septic argument
// u = a*x^7 + c*x^6 + d*x^5 + e*x^4 + f*x^3 + g*x^2 + h*x + b (a != 0;
// the pure a*x^7+b case is c = d = e = f = g = h = 0), optionally times
// a rational scale. Completing the seventh power -- the shift
// y = x + c/(7a) that depresses the septic -- removes the x^6 term,
// reducing it to u = a*y^7 + p*y^5 + q*y^4 + r*y^3 + s*y^2 + t*y + v,
// so du/dy = 7a*y^6 + 5p*y^4 + 4q*y^3 + 3r*y^2 + 2s*y + t is
// NON-CONSTANT for every a != 0 (for pure a*x^7+b,
// dx/du = (1/(7a))*((u-b)/a)^(-6/7), a fractional power of u; for the
// general case y is a root of a degree-7 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-13/7)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 octic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an octic argument
// u = a*x^8 + c*x^7 + d*x^6 + e*x^5 + f*x^4 + g*x^3 + h*x^2 + k*x + b
// (a != 0; the pure a*x^8+b case is c = d = e = f = g = h = k = 0),
// optionally times a rational scale. Completing the eighth power --
// the shift y = x + c/(8a) that depresses the octic -- removes the
// x^7 term, reducing it to
// u = a*y^8 + p*y^6 + q*y^5 + r*y^4 + s*y^3 + t*y^2 + v*y + w, so
// du/dy = 8a*y^7 + 6p*y^5 + 5q*y^4 + 4r*y^3 + 3s*y^2 + 2t*y + v is
// NON-CONSTANT for every a != 0 (for pure a*x^8+b,
// dx/du = (1/(8a))*((u-b)/a)^(-7/8), a fractional power of u; for the
// general case y is a root of a degree-8 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-15/8)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 nonic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a nonic (degree-9) argument
// u = a*x^9 + c*x^8 + d*x^7 + e*x^6 + f*x^5 + g*x^4 + h*x^3 + k*x^2 +
// m*x + b (a != 0; the pure a*x^9+b case is c = d = e = f = g = h =
// k = m = 0), optionally times a rational scale. Completing the ninth
// power -- the shift y = x + c/(9a) that depresses the nonic --
// removes the x^8 term, reducing it to
// u = a*y^9 + p*y^7 + q*y^6 + r*y^5 + s*y^4 + t*y^3 + v*y^2 + w*y + z,
// so du/dy = 9a*y^8 + 7p*y^6 + 6q*y^5 + 5r*y^4 + 4s*y^3 + 3t*y^2 +
// 2v*y + w is NON-CONSTANT for every a != 0 (for pure a*x^9+b,
// dx/du = (1/(9a))*((u-b)/a)^(-8/9), a fractional power of u; for the
// general case y is a root of a degree-9 equation in u, not a rational
// function of u). The affine recurrences integrate face^n(u)
// (F'(u) = face^n(u)); after substitution the integrand is instead
// face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-17/9)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 decic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a decic (degree-10) argument
// u = a*x^10 + c*x^9 + d*x^8 + e*x^7 + f*x^6 + g*x^5 + h*x^4 + k*x^3 +
// m*x^2 + n*x + b (a != 0; the pure a*x^10+b case is c = d = e = f =
// g = h = k = m = n = 0), optionally times a rational scale.
// Completing the tenth power -- the shift y = x + c/(10a) that
// depresses the decic -- removes the x^9 term, reducing it to
// u = a*y^10 + p*y^8 + q*y^7 + r*y^6 + s*y^5 + t*y^4 + v*y^3 +
// w*y^2 + z*y + d0, so du/dy = 10a*y^9 + 8p*y^7 + 7q*y^6 +
// 6r*y^5 + 5s*y^4 + 4t*y^3 + 3v*y^2 + 2w*y + z is NON-CONSTANT
// for every a != 0 (for pure a*x^10+b,
// dx/du = (1/(10a))*((u-b)/a)^(-9/10), a fractional power of u;
// for the general case y is a root of a degree-10 equation in u,
// not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand
// is instead face^n(u) * dx/du, and differentiating any
// F(u)-candidate introduces (u-b)^(-19/10)-type terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and
// did not close"; the caller refuses with a named NotSupported,
// never a value. Products and even/over-cap orders are outside
// this slice and fall through to the generic gate.

// [L-DEC-FUT-05 undecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an undecic (degree-11) argument
// u = a*x^11 + c*x^10 + d*x^9 + e*x^8 + f*x^7 + g*x^6 + h*x^5 + k*x^4 +
// m*x^3 + n*x^2 + p*x + b (a != 0; the pure a*x^11+b case is
// c = d = e = f = g = h = k = m = n = p = 0), optionally times a
// rational scale. Completing the eleventh power -- the shift
// y = x + c/(11a) that depresses the undecic -- removes the x^10
// term, reducing it to u = a*y^11 + q*y^9 + r*y^8 + s*y^7 + t*y^6 +
// v*y^5 + w*y^4 + z*y^3 + d0*y^2 + e0*y + d1, so du/dy =
// 11a*y^10 + 9q*y^8 + 8r*y^7 + 7s*y^6 + 6t*y^5 + 5v*y^4 + 4w*y^3 +
// 3z*y^2 + 2d0*y + e0 is NON-CONSTANT for every a != 0 (for pure
// a*x^11+b, dx/du = (1/(11a))*((u-b)/a)^(-10/11), a fractional
// power of u; for the general case y is a root of a degree-11
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-21/11)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER
// closes for a != 0: no F(hi)-F(lo) value in x is licensed.
// Returning true therefore means "attempted and did not close";
// the caller refuses with a named NotSupported, never a value.
// Products and even/over-cap orders are outside this slice and
// fall through to the generic gate.

// [L-DEC-FUT-05 dodecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a dodecic (degree-12) argument
// u = a*x^12 + c*x^11 + d*x^10 + e*x^9 + f*x^8 + g*x^7 + h*x^6 +
// k*x^5 + m*x^4 + n*x^3 + p*x^2 + q0*x + b (a != 0; the pure
// a*x^12+b case is c = d = e = f = g = h = k = m = n = p = q0 = 0),
// optionally times a rational scale. Completing the twelfth power --
// the shift y = x + c/(12a) that depresses the dodecic -- removes the
// x^11 term, reducing it to u = a*y^12 + q*y^10 + r*y^9 + s*y^8 +
// t*y^7 + v*y^6 + w*y^5 + z*y^4 + d0*y^3 + e0*y^2 + f0*y + d1, so
// du/dy = 12a*y^11 + 10q*y^9 + 9r*y^8 + 8s*y^7 + 7t*y^6 + 6v*y^5 +
// 5w*y^4 + 4z*y^3 + 3d0*y^2 + 2e0*y + f0 is NON-CONSTANT for every
// a != 0 (for pure a*x^12+b, dx/du = (1/(12a))*((u-b)/a)^(-11/12), a
// fractional power of u; for the general case y is a root of a
// degree-12 equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces (u-b)^(-23/12)-type
// terms the recurrences -- rational in sin/cos of u -- cannot absorb.
// Hence the substitution NEVER closes for a != 0: no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. Products and even/over-cap orders are
// outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 tridecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a tridecic (degree-13) argument
// u = a*x^13 + c*x^12 + d*x^11 + e*x^10 + f*x^9 + g*x^8 + h*x^7 +
// k*x^6 + m*x^5 + n*x^4 + p*x^3 + q0*x^2 + r0*x + b (a != 0; the pure
// a*x^13+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = 0),
// optionally times a rational scale. Completing the thirteenth power --
// the shift y = x + c/(13a) that depresses the tridecic -- removes the
// x^12 term, reducing it to u = a*y^13 + q*y^11 + r*y^10 + s*y^9 +
// t*y^8 + v*y^7 + w*y^6 + z*y^5 + d0*y^4 + e0*y^3 + f0*y^2 + g0*y + d1,
// so du/dy = 13a*y^12 + 11q*y^10 + 10r*y^9 + 9s*y^8 + 8t*y^7 + 7v*y^6 +
// 6w*y^5 + 5z*y^4 + 4d0*y^3 + 3e0*y^2 + 2f0*y + g0 is NON-CONSTANT for
// every a != 0 (for pure a*x^13+b, dx/du = (1/(13a))*((u-b)/a)^(-12/13),
// a fractional power of u; for the general case y is a root of a
// degree-13 equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces (u-b)^(-25/13)-type
// terms the recurrences -- rational in sin/cos of u -- cannot absorb.
// Hence the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and did
// not close"; the caller refuses with a named NotSupported, never a
// value. Products and even/over-cap orders are outside this slice and
// fall through to the generic gate.

// [L-DEC-FUT-05 tetradecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a tetradecic (degree-14) argument
// u = a*x^14 + c*x^13 + d*x^12 + e*x^11 + f*x^10 + g*x^9 + h*x^8 +
// k*x^7 + m*x^6 + n*x^5 + p*x^4 + q0*x^3 + r0*x^2 + s0*x + b (a != 0; the pure
// a*x^14+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = s0 = 0),
// optionally times a rational scale. Completing the fourteenth power --
// the shift y = x + c/(14a) that depresses the tetradecic -- removes the
// x^13 term, reducing it to u = a*y^14 + q*y^12 + r*y^11 + s*y^10 +
// t*y^9 + v*y^8 + w*y^7 + z*y^6 + d0*y^5 + e0*y^4 + f0*y^3 + g0*y^2 +
// h0*y + d1, so du/dy = 14a*y^13 + 12q*y^11 + 11r*y^10 + 10s*y^9 +
// 9t*y^8 + 8v*y^7 + 7w*y^6 + 6z*y^5 + 5d0*y^4 + 4e0*y^3 + 3f0*y^2 +
// 2g0*y + h0 is NON-CONSTANT for every a != 0 (for pure a*x^14+b,
// dx/du = (1/(14a))*((u-b)/a)^(-13/14), a fractional power of u; for
// the general case y is a root of a degree-14 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-27/14)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 pentadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a pentadecic (degree-15) argument
// u = a*x^15 + c*x^14 + d*x^13 + e*x^12 + f*x^11 + g*x^10 + h*x^9 + k*x^8 +
// m*x^7 + n*x^6 + p*x^5 + q0*x^4 + r0*x^3 + s0*x^2 + t0*x + b (a != 0; the pure
// a*x^15+b case is c = d = e = f = g = h = k = m = n = p = q0 = r0 = s0 = t0 = 0),
// optionally times a rational scale. Completing the fifteenth power --
// the shift y = x + c/(15a) that depresses the pentadecic -- removes the
// x^14 term, reducing it to u = a*y^15 + q*y^13 + r*y^12 + s*y^11 +
// t*y^10 + v*y^9 + w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 +
// h0*y^2 + i0*y + d1, so du/dy = 15a*y^14 + 13q*y^12 + 12r*y^11 +
// 11s*y^10 + 10t*y^9 + 9v*y^8 + 8w*y^7 + 7z*y^6 + 6d0*y^5 + 5e0*y^4 +
// 4f0*y^3 + 3g0*y^2 + 2h0*y + i0 is NON-CONSTANT for every a != 0 (for pure
// a*x^15+b, dx/du = (1/(15a))*((u-b)/a)^(-14/15), a fractional power of u;
// for the general case y is a root of a degree-15 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-29/15)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 hexadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a hexadecic (degree-16) argument
// u = a*x^16 + c*x^15 + d*x^14 + e*x^13 + f*x^12 + g*x^11 + h*x^10 + k*x^9 +
// m*x^8 + n*x^7 + p*x^6 + q0*x^5 + r0*x^4 + s0*x^3 + t0*x^2 + v0*x + b
// (a != 0; the pure a*x^16+b case is c = d = e = f = g = h = k = m = n = p =
// q0 = r0 = s0 = t0 = v0 = 0), optionally times a rational scale.
// Completing the sixteenth power -- the shift y = x + c/(16a) that
// depresses the hexadecic -- removes the x^15 term, reducing it to
// u = a*y^16 + p*y^14 + q*y^13 + r*y^12 + s*y^11 + t*y^10 + v*y^9 +
// w*y^8 + z*y^7 + d0*y^6 + e0*y^5 + f0*y^4 + g0*y^3 + h0*y^2 + i0*y + j0,
// so du/dy = 16a*y^15 + 14p*y^13 + 13q*y^12 + 12r*y^11 + 11s*y^10 +
// 10t*y^9 + 9v*y^8 + 8w*y^7 + 7z*y^6 + 6d0*y^5 + 5e0*y^4 + 4f0*y^3 +
// 3g0*y^2 + 2h0*y + i0 is NON-CONSTANT for every a != 0 (for pure
// a*x^16+b, dx/du = (1/(16a))*((u-b)/a)^(-15/16), a fractional power
// of u; for the general case y is a root of a degree-16 equation in
// u, not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-31/16)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 heptadecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with a heptadecic (degree-17) argument
// u = a*x^17 + c*x^16 + d*x^15 + e*x^14 + f*x^13 + g*x^12 + h*x^11 + k*x^10 +
// m*x^9 + n*x^8 + p*x^7 + q0*x^6 + r0*x^5 + s0*x^4 + t0*x^3 + v0*x^2 + w0*x + b
// (a != 0; the pure a*x^17+b case is c = d = e = f = g = h = k = m = n = p =
// q0 = r0 = s0 = t0 = v0 = w0 = 0), optionally times a rational scale.
// Completing the seventeenth power -- the shift y = x + c/(17a) that
// depresses the heptadecic -- removes the x^16 term, reducing it to
// u = a*y^17 + p*y^15 + q*y^14 + r*y^13 + s*y^12 + t*y^11 + v*y^10 +
// w*y^9 + z*y^8 + d0*y^7 + e0*y^6 + f0*y^5 + g0*y^4 + h0*y^3 + i0*y^2 +
// j0*y + k0, so du/dy = 17a*y^16 + 15p*y^14 + 14q*y^13 + 13r*y^12 +
// 12s*y^11 + 11t*y^10 + 10v*y^9 + 9w*y^8 + 8z*y^7 + 7d0*y^6 + 6e0*y^5 +
// 5f0*y^4 + 4g0*y^3 + 3h0*y^2 + 2i0*y + j0 is NON-CONSTANT for every a != 0 (for pure
// a*x^17+b, dx/du = (1/(17a))*((u-b)/a)^(-16/17), a fractional power
// of u; for the general case y is a root of a degree-17 equation in
// u, not a rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-33/17)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 octodecic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an octodecic (degree-18) argument
// u = a*x^18 + c*x^17 + d*x^16 + e*x^15 + f*x^14 + g*x^13 + h*x^12 +
// k*x^11 + m*x^10 + n*x^9 + p*x^8 + q0*x^7 + r0*x^6 + s0*x^5 +
// t0*x^4 + v0*x^3 + w0*x^2 + z0*x + b
// (a != 0; the pure a*x^18+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = 0), optionally times a
// rational scale. Completing the eighteenth power -- the shift
// y = x + c/(18a) that depresses the octodecic -- removes the x^17
// term, reducing it to u = a*y^18 + p*y^16 + q*y^15 + r*y^14 +
// s*y^13 + t*y^12 + v*y^11 + w*y^10 + z*y^9 + d0*y^8 + e0*y^7 +
// f0*y^6 + g0*y^5 + h0*y^4 + i0*y^3 + j0*y^2 + k0*y + l0, so
// du/dy = 18a*y^17 + 16p*y^15 + 15q*y^14 + 14r*y^13 + 13s*y^12 +
// 12t*y^11 + 11v*y^10 + 10w*y^9 + 9z*y^8 + 8d0*y^7 + 7e0*y^6 +
// 6f0*y^5 + 5g0*y^4 + 4h0*y^3 + 3i0*y^2 + 2j0*y + k0 is
// NON-CONSTANT for every a != 0 (for pure a*x^18+b, dx/du =
// (1/(18a))*((u-b)/a)^(-17/18), a fractional power of u; for the
// general case y is a root of a degree-18 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-35/18)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 enneadecic] Attempt (recognition only) for a SINGLE
// catalog face of odd order <= cap with an enneadecic (degree-19)
// argument
// u = a*x^19 + c*x^18 + d*x^17 + e*x^16 + f*x^15 + g*x^14 + h*x^13 +
// k*x^12 + m*x^11 + n*x^10 + p*x^9 + q0*x^8 + r0*x^7 + s0*x^6 +
// t0*x^5 + v0*x^4 + w0*x^3 + z0*x^2 + a0*x + b
// (a != 0; the pure a*x^19+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = 0), optionally times a
// rational scale. Completing the nineteenth power -- the shift
// y = x + c/(19a) that depresses the enneadecic -- removes the x^18
// term, reducing it to u = a*y^19 + p*y^17 + q*y^16 + r*y^15 +
// s*y^14 + t*y^13 + v*y^12 + w*y^11 + z*y^10 + d0*y^9 + e0*y^8 +
// f0*y^7 + g0*y^6 + h0*y^5 + i0*y^4 + j0*y^3 + k0*y^2 + l0*y + m0, so
// du/dy = 19a*y^18 + 17p*y^16 + 16q*y^15 + 15r*y^14 + 14s*y^13 +
// 13t*y^12 + 12v*y^11 + 11w*y^10 + 10z*y^9 + 9d0*y^8 + 8e0*y^7 +
// 7f0*y^6 + 6g0*y^5 + 5h0*y^4 + 4i0*y^3 + 3j0*y^2 + 2k0*y + l0 is
// NON-CONSTANT for every a != 0 (for pure a*x^19+b, dx/du =
// (1/(19a))*((u-b)/a)^(-18/19), a fractional power of u; for the
// general case y is a root of a degree-19 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand is
// instead face^n(u) * dx/du, and differentiating any F(u)-candidate
// introduces (u-b)^(-37/19)-type terms the recurrences -- rational in
// sin/cos of u -- cannot absorb. Hence the substitution NEVER closes
// for a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 icosaedic] Attempt (recognition only) for a SINGLE
// catalog face of odd order <= cap with an icosaedic (degree-20)
// argument
// u = a*x^20 + c*x^19 + d*x^18 + e*x^17 + f*x^16 + g*x^15 + h*x^14 +
// k*x^13 + m*x^12 + n*x^11 + p*x^10 + q0*x^9 + r0*x^8 + s0*x^7 +
// t0*x^6 + v0*x^5 + w0*x^4 + z0*x^3 + a0*x^2 + b0*x + b
// (a != 0; the pure a*x^20+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = 0), optionally
// times a rational scale. Completing the twentieth power -- the
// shift y = x + c/(20a) that depresses the icosaedic -- removes the
// x^19 term, reducing it to u = a*y^20 + p*y^18 + q*y^17 + r*y^16 +
// s*y^15 + t*y^14 + v*y^13 + w*y^12 + z*y^11 + d0*y^10 + e0*y^9 +
// f0*y^8 + g0*y^7 + h0*y^6 + i0*y^5 + j0*y^4 + k0*y^3 + l0*y^2 +
// m0*y + n0, so du/dy = 20a*y^19 + 18p*y^17 + 17q*y^16 + 16r*y^15 +
// 15s*y^14 + 14t*y^13 + 13v*y^12 + 12w*y^11 + 11z*y^10 + 10d0*y^9 +
// 9e0*y^8 + 8f0*y^7 + 7g0*y^6 + 6h0*y^5 + 5i0*y^4 + 4j0*y^3 +
// 3k0*y^2 + 2l0*y + m0 is NON-CONSTANT for every a != 0 (for pure
// a*x^20+b, dx/du = (1/(20a))*((u-b)/a)^(-19/20), a fractional
// power of u; for the general case y is a root of a degree-20
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-39/20)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller refuses
// with a named NotSupported, never a value. Products and even/over-cap
// orders are outside this slice and fall through to the generic gate.

// [L-DEC-FUT-05 unicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a unicosaedic
// (degree-21) argument
// u = a*x^21 + c*x^20 + d*x^19 + e*x^18 + f*x^17 + g*x^16 + h*x^15 +
// k*x^14 + m*x^13 + n*x^12 + p*x^11 + q0*x^10 + r0*x^9 + s0*x^8 +
// t0*x^7 + v0*x^6 + w0*x^5 + z0*x^4 + a0*x^3 + b0*x^2 + c0*x + b
// (a != 0; the pure a*x^21+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = 0),
// optionally times a rational scale. Completing the twenty-first
// power -- the shift y = x + c/(21a) that depresses the
// unicosaedic -- removes the x^20 term, reducing it to u =
// a*y^21 + p*y^19 + q*y^18 + r*y^17 + s*y^16 + t*y^15 + v*y^14 +
// w*y^13 + z*y^12 + d0*y^11 + e0*y^10 + f0*y^9 + g0*y^8 + h0*y^7 +
// i0*y^6 + j0*y^5 + k0*y^4 + l0*y^3 + m0*y^2 + n0*y + p0, so
// du/dy = 21a*y^20 + 19p*y^18 + 18q*y^17 + 17r*y^16 + 16s*y^15 +
// 15t*y^14 + 14v*y^13 + 13w*y^12 + 12z*y^11 + 11d0*y^10 +
// 10e0*y^9 + 9f0*y^8 + 8g0*y^7 + 7h0*y^6 + 6i0*y^5 + 5j0*y^4 +
// 4k0*y^3 + 3l0*y^2 + 2m0*y + n0 is NON-CONSTANT for every a != 0
// (for pure a*x^21+b, dx/du = (1/(21a))*((u-b)/a)^(-20/21), a
// fractional power of u; for the general case y is a root of a
// degree-21 equation in u, not a rational function of u). The
// affine recurrences integrate face^n(u) (F'(u) = face^n(u));
// after substitution the integrand is instead face^n(u) * dx/du,
// and differentiating any F(u)-candidate introduces
// (u-b)^(-41/21)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 vicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a vicosaedic
// (degree-22) argument
// u = a*x^22 + c*x^21 + d*x^20 + e*x^19 + f*x^18 + g*x^17 + h*x^16 +
// k*x^15 + m*x^14 + n*x^13 + p*x^12 + q0*x^11 + r0*x^10 + s0*x^9 +
// t0*x^8 + v0*x^7 + w0*x^6 + z0*x^5 + a0*x^4 + b0*x^3 + c0*x^2 + d0*x + b
// (a != 0; the pure a*x^22+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = 0),
// optionally times a rational scale. Completing the twenty-second
// power -- the shift y = x + c/(22a) that depresses the
// vicosaedic -- removes the x^21 term, reducing it to u =
// a*y^22 + p*y^20 + q*y^19 + r*y^18 + s*y^17 + t*y^16 + v*y^15 +
// w*y^14 + z*y^13 + d1*y^12 + e1*y^11 + f1*y^10 + g1*y^9 +
// h1*y^8 + i1*y^7 + j1*y^6 + k1*y^5 + l1*y^4 + m1*y^3 + n1*y^2 +
// p1*y + q1, so du/dy = 22a*y^21 + 20p*y^19 + 19q*y^18 + 18r*y^17 +
// 17s*y^16 + 16t*y^15 + 15v*y^14 + 14w*y^13 + 13z*y^12 +
// 12d1*y^11 + 11e1*y^10 + 10f1*y^9 + 9g1*y^8 + 8h1*y^7 +
// 7i1*y^6 + 6j1*y^5 + 5k1*y^4 + 4l1*y^3 + 3m1*y^2 + 2n1*y + p1 is
// NON-CONSTANT for every a != 0 (for pure a*x^22+b, dx/du =
// (1/(22a))*((u-b)/a)^(-21/22), a fractional power of u; for the
// general case y is a root of a degree-22 equation in u, not a
// rational function of u). The affine recurrences integrate
// face^n(u) (F'(u) = face^n(u)); after substitution the integrand
// is instead face^n(u) * dx/du, and differentiating any
// F(u)-candidate introduces (u-b)^(-43/22)-type terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0: no F(hi)-F(lo) value
// in x is licensed. Returning true therefore means "attempted and
// did not close"; the caller refuses with a named NotSupported,
// never a value. Products and even/over-cap orders are outside
// this slice and fall through to the generic gate.

// [L-DEC-FUT-05 unvicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with an unvicosaedic
// (degree-23) argument
// u = a*x^23 + c*x^22 + d*x^21 + e*x^20 + f*x^19 + g*x^18 + h*x^17 +
// k*x^16 + m*x^15 + n*x^14 + p*x^13 + q0*x^12 + r0*x^11 + s0*x^10 +
// t0*x^9 + v0*x^8 + w0*x^7 + z0*x^6 + a0*x^5 + b0*x^4 + c0*x^3 +
// d0*x^2 + e0*x + b
// (a != 0; the pure a*x^23+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = 0),
// optionally times a rational scale. Completing the twenty-third
// power -- the shift y = x + c/(23a) that depresses the
// unvicosaedic -- removes the x^22 term, reducing it to u =
// a*y^23 + p*y^21 + q*y^20 + r*y^19 + s*y^18 + t*y^17 + v*y^16 +
// w*y^15 + z*y^14 + d1*y^13 + e1*y^12 + f1*y^11 + g1*y^10 +
// h1*y^9 + i1*y^8 + j1*y^7 + k1*y^6 + l1*y^5 + m1*y^4 + n1*y^3 +
// p1*y^2 + q1*y + r1, so du/dy = 23a*y^22 + 21p*y^20 + 20q*y^19 +
// 19r*y^18 + 18s*y^17 + 17t*y^16 + 16v*y^15 + 15w*y^14 + 14z*y^13 +
// 13d1*y^12 + 12e1*y^11 + 11f1*y^10 + 10g1*y^9 + 9h1*y^8 +
// 8i1*y^7 + 7j1*y^6 + 6k1*y^5 + 5l1*y^4 + 4m1*y^3 + 3n1*y^2 +
// 2p1*y + q1 is NON-CONSTANT for every a != 0 (for pure
// a*x^23+b, dx/du = (1/(23a))*((u-b)/a)^(-22/23), a fractional
// power of u; for the general case y is a root of a degree-23
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-45/23)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 tetravicosaedic] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a tetravicosaedic
// (degree-24) argument
// u = a*x^24 + c*x^23 + d*x^22 + e*x^21 + f*x^20 + g*x^19 + h*x^18 +
// k*x^17 + m*x^16 + n*x^15 + p*x^14 + q0*x^13 + r0*x^12 + s0*x^11 +
// t0*x^10 + v0*x^9 + w0*x^8 + z0*x^7 + a0*x^6 + b0*x^5 + c0*x^4 +
// d0*x^3 + e0*x^2 + f0*x + b
// (a != 0; the pure a*x^24+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = f0 = 0),
// optionally times a rational scale. Completing the twenty-fourth
// power -- the shift y = x + c/(24a) that depresses the
// tetravicosaedic -- removes the x^23 term, reducing it to u =
// a*y^24 + p*y^22 + q*y^21 + r*y^20 + s*y^19 + t*y^18 + v*y^17 +
// w*y^16 + z*y^15 + d1*y^14 + e1*y^13 + f1*y^12 + g1*y^11 +
// h1*y^10 + i1*y^9 + j1*y^8 + k1*y^7 + l1*y^6 + m1*y^5 + n1*y^4 +
// p1*y^3 + q1*y^2 + r1*y + s1, so du/dy = 24a*y^23 + 22p*y^21 +
// 21q*y^20 + 20r*y^19 + 19s*y^18 + 18t*y^17 + 17v*y^16 + 16w*y^15 +
// 15z*y^14 + 14d1*y^13 + 13e1*y^12 + 12f1*y^11 + 11g1*y^10 +
// 10h1*y^9 + 9i1*y^8 + 8j1*y^7 + 7k1*y^6 + 6l1*y^5 + 5m1*y^4 +
// 4n1*y^3 + 3p1*y^2 + 2q1*y + r1 is NON-CONSTANT for every a != 0
// (for pure a*x^24+b, dx/du = (1/(24a))*((u-b)/a)^(-23/24), a
// fractional power of u; for the general case y is a root of a
// degree-24 equation in u, not a rational function of u). The
// affine recurrences integrate face^n(u) (F'(u) = face^n(u));
// after substitution the integrand is instead face^n(u) * dx/du,
// and differentiating any F(u)-candidate introduces
// (u-b)^(-47/24)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 pentavigesimal] Attempt (recognition only) for a
// SINGLE catalog face of odd order <= cap with a pentavigesimal
// (degree-25) argument
// u = a*x^25 + c*x^24 + d*x^23 + e*x^22 + f*x^21 + g*x^20 + h*x^19 +
// k*x^18 + m*x^17 + n*x^16 + p*x^15 + q0*x^14 + r0*x^13 + s0*x^12 +
// t0*x^11 + v0*x^10 + w0*x^9 + z0*x^8 + a0*x^7 + b0*x^6 + c0*x^5 +
// d0*x^4 + e0*x^3 + f0*x^2 + g0*x + b
// (a != 0; the pure a*x^25+b case is c = d = e = f = g = h = k = m = n =
// p = q0 = r0 = s0 = t0 = v0 = w0 = z0 = a0 = b0 = c0 = d0 = e0 = f0 =
// g0 = 0), optionally times a rational scale. Completing the
// twenty-fifth power -- the shift y = x + c/(25a) that depresses
// the pentavigesimal -- removes the x^24 term, reducing it to u =
// a*y^25 + p*y^23 + q*y^22 + r*y^21 + s*y^20 + t*y^19 + v*y^18 +
// w*y^17 + z*y^16 + d1*y^15 + e1*y^14 + f1*y^13 + g1*y^12 +
// h1*y^11 + i1*y^10 + j1*y^9 + k1*y^8 + l1*y^7 + m1*y^6 + n1*y^5 +
// p1*y^4 + q1*y^3 + r1*y^2 + s1*y + t1, so du/dy = 25a*y^24 +
// 23p*y^22 + 22q*y^21 + 21r*y^20 + 20s*y^19 + 19t*y^18 +
// 18v*y^17 + 17w*y^16 + 16z*y^15 + 15d1*y^14 + 14e1*y^13 +
// 13f1*y^12 + 12g1*y^11 + 11h1*y^10 + 10i1*y^9 + 9j1*y^8 +
// 8k1*y^7 + 7l1*y^6 + 6m1*y^5 + 5n1*y^4 + 4p1*y^3 + 3q1*y^2 +
// 2r1*y + s1 is NON-CONSTANT for every a != 0 (for pure
// a*x^25+b, dx/du = (1/(25a))*((u-b)/a)^(-24/25), a fractional
// power of u; for the general case y is a root of a degree-25
// equation in u, not a rational function of u). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u) * dx/du, and
// differentiating any F(u)-candidate introduces
// (u-b)^(-49/25)-type terms the recurrences -- rational in sin/cos
// of u -- cannot absorb. Hence the substitution NEVER closes for
// a != 0: no F(hi)-F(lo) value in x is licensed. Returning true
// therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value. Products and
// even/over-cap orders are outside this slice and fall through to
// the generic gate.

// [L-DEC-FUT-05 quartic] Attempt (recognition only) for a SINGLE catalog
// face of odd order <= cap with an even quartic argument
// u = a*x^4 + c*x^2 + b (a != 0; odd coefficients zero; the pure
// a*x^4+b case is c = 0), optionally times a rational scale. Set
// y = x^2 and complete the square in y: u = a*(y + c/(2a))^2 +
// (b - c^2/(4a)) =: a*z^2 + b', with z = y + c/(2a). Inverting
// that square gives y = z - c/(2a) with z = ((u-b')/a)^(1/2), and
// inverting y = x^2 gives the second square root x = (y)^(1/2):
// dx/du = 1/(4a*x*z) is a nested fractional power of u, not a
// rational function of u and not constant. For the pure case c = 0
// it collapses to dx/du = (1/(4a))*((u-b)/a)^(-3/4). The affine
// recurrences integrate face^n(u) (F'(u) = face^n(u)); after
// substitution the integrand is instead face^n(u)*dx/du, and
// differentiating any F(u) candidate introduces (u-b')^(-3/2)
// (and, for c != 0, nested-radical derivative) terms the
// recurrences -- rational in sin/cos of u -- cannot absorb. Hence
// the substitution NEVER closes for a != 0 (constant Jacobian
// would require a == 0, i.e. the affine slice above): no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. Products, odd-coefficient quartics
// (a*x^4 + c3*x^3 + ...) and even/over-cap orders are outside this
// slice and fall through to the generic gate.

// [L-DEC-FUT-05 quartic x-factor] Attempt (recognition only) for
// x * face1(a*x^4+c*x^2+b) * face2(...) * ... (>= 1 catalog faces
// on the SAME even quartic argument, odd net sin^p*cos^q order on
// every hitting lattice, optionally times a rational scale). Unlike
// the quadratic x-factor slice, the prefactor x does NOT cancel
// the Jacobian here: du = (4a*x^3+2c*x)*dx, so
// x*dx/du = 1/(4a*x^2+2c). For the pure case c = 0, x/(4a*x^3) =
// (1/(4a))*((u-b)/a)^(-1/2) -- a non-constant fractional power of
// u, the same obstruction as the bare quadratic face -- and for
// c != 0 the remaining factor involves x^2 = z - c/(2a) with
// z = ((u-b')/a)^(1/2), a nested square root. The integrand in u is
// therefore face-product(u) times a non-constant, non-rational
// function of u, and differentiating an F(u)-candidate introduces
// (u-b')^(-3/2)-type terms the recurrences cannot absorb. Hence
// this shape NEVER closes by the u-substitution: no F(hi)-F(lo)
// value in x is licensed. Returning true therefore means
// "attempted and did not close"; the caller refuses with a named
// NotSupported, never a value. (The x^3 prefactor WOULD cancel
// du for the pure a*x^4+b case; that distinct shape is handled
// separately by pv_transcendental_x3_quartic_factor. Even/over-cap
// nets and different arguments fall through to the generic gate.)
bool quartic_x_factor_attempt(const Expression& expression, const Expression& var) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  struct QuarticXFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, QuarticXFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = QuarticXFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
      return true;
    }
    if (cand.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(cand) == 2) {
      const Expression base = ast_arg_at(cand, 0);
      const auto exponent = ast_arg_at(cand, 1).try_rational();
      if (base.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(base) == 1 &&
          (base.fn_kind() == FnKind::Sin || base.fn_kind() == FnKind::Cos ||
           base.fn_kind() == FnKind::Tan) &&
          exponent && exponent->is_integer() && !exponent->is_zero() &&
          exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        const long long e = exponent->numerator().to_long_long();
        if (e > kMaxPvTransOrder || e < -kMaxPvTransOrder) return false;
        out = QuarticXFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  std::vector<QuarticXFace> faces;
  int x_factors = 0;
  for (const Expression& factor : factors) {
    if (factor.try_rational()) continue;  // rational scale only
    if (expr_equal(factor, var)) { ++x_factors; continue; }
    QuarticXFace f;
    if (!match_face(factor, f)) return false;
    faces.push_back(f);
  }
  if (faces.empty() || x_factors != 1) return false;
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return false;
  const auto dense = solver_detail::univariate_coeffs(faces[0].arg, var, Assumptions{});
  if (!dense || dense->size() != 5u || (*dense)[4].is_zero() || !(*dense)[1].is_zero() ||
      !(*dense)[3].is_zero())
    return false;   // ascending [b, 0, c, 0, a]: even quartic only
  long long p = 0;
  long long q = 0;
  for (const QuarticXFace& face : faces) {
    switch (face.kind) {
      case FnKind::Tan: p += face.exponent; q -= face.exponent; break;
      case FnKind::Sin: p += face.exponent; break;
      case FnKind::Cos: q += face.exponent; break;
      default: return false;
    }
  }
  if (p > kMaxPvTransOrder || p < -kMaxPvTransOrder || q > kMaxPvTransOrder ||
      q < -kMaxPvTransOrder)
    return false;
  const bool cos_lattice = p >= 0 && q < 0 && ((-q) % 2 != 0);
  const bool sin_lattice = p < 0 && q >= 0 && ((-p) % 2 != 0);
  const bool both_lattice = p < 0 && q < 0 && ((-p) % 2 != 0) && ((-q) % 2 != 0);
  return cos_lattice || sin_lattice || both_lattice;   // odd net only; even falls through
}

}  // namespace

/**
 * @details [DEC-55 / SHC-078 fatia-i] Guard fail-closed da FTC para a malha de polos TRANSCENDENTAIS da catalogação (tan, recíprocos de sin/cos/tan — zeros em π/2+kπ e kπ, invisíveis à varredura de raízes RACIONAIS).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note S1 do AUDITOR ciclo-12: ∫₀²tan saía Closed = −log(cos 2) atravessando o polo π/2 ∈ (0,2) — a impropria DIVERGE. DEC-55 vincula: Closed só com continuidade-no-fechado PROVADA; interseção provada com ordem inteira ⇒ Divergent (mesmo canal honesto do gate CAL-001); não-decidido na enclausuração exata de π ⇒ RECUSA-NOMEADA NotSupported (ConditionalUnchecked foi REJEITADO para esta classe; amostragem-probabilística VETADA).
 */
std::optional<IntegrationResult> transcendental_pole_gate(const Expression& expression,
                                                          const Expression& var,
                                                          const Rational& lower,
                                                          const Rational& upper,
                                                          bool principal_value_opt_in) {
  // [L-DEC-FUT-05 x-factor] PV opt-in only: x * face1(a*x^2+b) *
  // face2(a*x^2+b) * ... closes via du = 2a*x*dx (the x cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x_factor). Decided outcomes mirror the PV Pole
  // branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x_factor = pv_transcendental_x_factor(expression, var, lower, upper)) {
      if (x_factor->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x_factor->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x_factor->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quartic x^3-factor] PV opt-in only: x^3 * face1(a*x^4+b) *
  // face2(a*x^4+b) * ... closes via du = 4a*x^3*dx (the x^3 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x3_quartic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x3_quartic = pv_transcendental_x3_quartic_factor(expression, var, lower, upper)) {
      if (x3_quartic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x3_quartic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x3_quartic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quintic x^4-factor] PV opt-in only: x^4 * face1(a*x^5+b) *
  // face2(a*x^5+b) * ... closes via du = 5a*x^4*dx (the x^4 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x4_quintic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x4_quintic = pv_transcendental_x4_quintic_factor(expression, var, lower, upper)) {
      if (x4_quintic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x4_quintic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x4_quintic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 sextic x^5-factor] PV opt-in only: x^5 * face1(a*x^6+b) *
  // face2(a*x^6+b) * ... closes via du = 6a*x^5*dx (the x^5 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x5_sextic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x5_sextic = pv_transcendental_x5_sextic_factor(expression, var, lower, upper)) {
      if (x5_sextic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x5_sextic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x5_sextic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 septic x^6-factor] PV opt-in only: x^6 * face1(a*x^7+b) *
  // face2(a*x^7+b) * ... closes via du = 7a*x^6*dx (the x^6 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x6_septic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x6_septic = pv_transcendental_x6_septic_factor(expression, var, lower, upper)) {
      if (x6_septic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x6_septic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x6_septic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 octic x^7-factor] PV opt-in only: x^7 * face1(a*x^8+b) *
  // face2(a*x^8+b) * ... closes via du = 8a*x^7*dx (the x^7 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x7_octic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x7_octic = pv_transcendental_x7_octic_factor(expression, var, lower, upper)) {
      if (x7_octic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x7_octic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x7_octic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 nonic x^8-factor] PV opt-in only: x^8 * face1(a*x^9+b) *
  // face2(a*x^9+b) * ... closes via du = 9a*x^8*dx (the x^8 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x8_nonic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x8_nonic = pv_transcendental_x8_nonic_factor(expression, var, lower, upper)) {
      if (x8_nonic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x8_nonic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x8_nonic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 decic x^9-factor] PV opt-in only: x^9 * face1(a*x^10+b) *
  // face2(a*x^10+b) * ... closes via du = 10a*x^9*dx (the x^9 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x9_decic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and
  // reaches the generic gate.
  if (principal_value_opt_in) {
    if (const auto x9_decic = pv_transcendental_x9_decic_factor(expression, var, lower, upper)) {
      if (x9_decic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x9_decic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x9_decic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 undecic x^10-factor] PV opt-in only: x^10 * face1(a*x^11+b) *
  // face2(a*x^11+b) * ... closes via du = 11a*x^10*dx (the x^10 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x10_undecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x10_undecic = pv_transcendental_x10_undecic_factor(expression, var, lower, upper)) {
      if (x10_undecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x10_undecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x10_undecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 dodecic x^11-factor] PV opt-in only: x^11 * face1(a*x^12+b) *
  // face2(a*x^12+b) * ... closes via du = 12a*x^11*dx (the x^11 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x11_dodecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x11_dodecic = pv_transcendental_x11_dodecic_factor(expression, var, lower, upper)) {
      if (x11_dodecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x11_dodecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x11_dodecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tridecic x^12-factor] PV opt-in only: x^12 * face1(a*x^13+b) *
  // face2(a*x^13+b) * ... closes via du = 13a*x^12*dx (the x^12 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x12_tridecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x12_tridecic = pv_transcendental_x12_tridecic_factor(expression, var, lower, upper)) {
      if (x12_tridecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x12_tridecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x12_tridecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tetradecic x^13-factor] PV opt-in only: x^13 * face1(a*x^14+b) *
  // face2(a*x^14+b) * ... closes via du = 14a*x^13*dx (the x^13 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x13_tetradecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x13_tetradecic = pv_transcendental_x13_tetradecic_factor(expression, var, lower, upper)) {
      if (x13_tetradecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x13_tetradecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x13_tetradecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 pentadecic x^14-factor] PV opt-in only: x^14 * face1(a*x^15+b) *
  // face2(a*x^15+b) * ... closes via du = 15a*x^14*dx (the x^14 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x14_pentadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x14_pentadecic = pv_transcendental_x14_pentadecic_factor(expression, var, lower, upper)) {
      if (x14_pentadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x14_pentadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x14_pentadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 hexadecic x^15-factor] PV opt-in only: x^15 * face1(a*x^16+b) *
  // face2(a*x^16+b) * ... closes via du = 16a*x^15*dx (the x^15 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x15_hexadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x15_hexadecic = pv_transcendental_x15_hexadecic_factor(expression, var, lower, upper)) {
      if (x15_hexadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x15_hexadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x15_hexadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 heptadecic x^16-factor] PV opt-in only: x^16 * face1(a*x^17+b) *
  // face2(a*x^17+b) * ... closes via du = 17a*x^16*dx (the x^16 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x16_heptadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x16_heptadecic = pv_transcendental_x16_heptadecic_factor(expression, var, lower, upper)) {
      if (x16_heptadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x16_heptadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x16_heptadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 octodecic x^17-factor] PV opt-in only: x^17 * face1(a*x^18+b) *
  // face2(a*x^18+b) * ... closes via du = 18a*x^17*dx (the x^17 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x17_octodecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x17_octodecic = pv_transcendental_x17_octodecic_factor(expression, var, lower, upper)) {
      if (x17_octodecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x17_octodecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x17_octodecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 enneadecic x^18-factor] PV opt-in only: x^18 * face1(a*x^19+b) *
  // face2(a*x^19+b) * ... closes via du = 19a*x^18*dx (the x^18 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x18_enneadecic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x18_enneadecic = pv_transcendental_x18_enneadecic_factor(expression, var, lower, upper)) {
      if (x18_enneadecic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x18_enneadecic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x18_enneadecic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 icosaedic x^19-factor] PV opt-in only: x^19 * face1(a*x^20+b) *
  // face2(a*x^20+b) * ... closes via du = 20a*x^19*dx (the x^19 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x19_icosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x19_icosaedic = pv_transcendental_x19_icosaedic_factor(expression, var, lower, upper)) {
      if (x19_icosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x19_icosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x19_icosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 unicosaedic x^20-factor] PV opt-in only: x^20 * face1(a*x^21+b) *
  // face2(a*x^21+b) * ... closes via du = 21a*x^20*dx (the x^20 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x20_unicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x20_unicosaedic = pv_transcendental_x20_unicosaedic_factor(expression, var, lower, upper)) {
      if (x20_unicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x20_unicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x20_unicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 vicosaedic x^21-factor] PV opt-in only: x^21 * face1(a*x^22+b) *
  // face2(a*x^22+b) * ... closes via du = 22a*x^21*dx (the x^21 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x21_vicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x21_vicosaedic = pv_transcendental_x21_vicosaedic_factor(expression, var, lower, upper)) {
      if (x21_vicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x21_vicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x21_vicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 unvicosaedic x^22-factor] PV opt-in only: x^22 * face1(a*x^23+b) *
  // face2(a*x^23+b) * ... closes via du = 23a*x^22*dx (the x^22 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x22_unvicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x22_unvicosaedic = pv_transcendental_x22_unvicosaedic_factor(expression, var, lower, upper)) {
      if (x22_unvicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x22_unvicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x22_unvicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 tetravicosaedic x^23-factor] PV opt-in only: x^23 * face1(a*x^24+b) *
  // face2(a*x^24+b) * ... closes via du = 24a*x^23*dx (the x^23 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x23_tetravicosaedic_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x23_tetravicosaedic = pv_transcendental_x23_tetravicosaedic_factor(expression, var, lower, upper)) {
      if (x23_tetravicosaedic->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x23_tetravicosaedic->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x23_tetravicosaedic->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 pentavigesimal x^24-factor] PV opt-in only: x^24 * face1(a*x^25+b) *
  // face2(a*x^25+b) * ... closes via du = 25a*x^24*dx (the x^24 cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_x24_pentavigesimal_factor). Decided outcomes mirror the PV
  // Pole branch below; the default (no-PV) channel is untouched and reaches
  // the generic gate.
  if (principal_value_opt_in) {
    if (const auto x24_pentavigesimal = pv_transcendental_x24_pentavigesimal_factor(expression, var, lower, upper)) {
      if (x24_pentavigesimal->kind == PvTransOutcome::Kind::EdgePole) {
        IntegrationResult edge;
        edge.status = IntegrationStatus::Divergent;
        return edge;
      }
      if (x24_pentavigesimal->kind == PvTransOutcome::Kind::Value) {
        IntegrationResult published;
        published.status = IntegrationStatus::PrincipalValueOnly;
        published.value = x24_pentavigesimal->value;
        return published;
      }
      return missing(FailureKind::NotSupported);
    }
  }
  // [L-DEC-FUT-05 quadratic] PV opt-in only: a single odd-order face on a
  // general quadratic argument a*x^2+c*x+b is attempted
  // (quadratic_single_face_attempt) and the substitution provably does
  // not close (completing the square gives u = a*y^2+b' with
  // y = x+c/(2a); the non-constant Jacobian (u-b')^(-1/2)); refuse by
  // name here, before the affine-only lattice verdict would answer the
  // same status with a generic reason. The default (no-PV) channel is
  // untouched: it reaches the generic gate.
  // Roteador: cada *_single_face_attempt reconhece uma face em argumento
  // polinomial de grau fixo cuja substitucao provadamente nao fecha
  // (Jacobian nao-constante; ver mensagem de trace por grau). Ordem
  // preservada: primeira correspondencia decide a recusa nomeada.
  struct SingleFaceNoCloseAttempt {
    long long degree;  // 0 = quartic_x_factor_attempt (especial); >0 = grau do single_face
    const char* step;
    const char* message;
  };
  static constexpr SingleFaceNoCloseAttempt kSingleFaceNoCloseAttempts[] = {
  {2, "integration/dec_fut05_quadratic_no_close", "[L-DEC-FUT-05] quadratic single face: substitution u = a*x^2+c*x+b does not close "
               "(completing the square: u = a*(x+c/(2a))^2 + const, Jacobian dx/du is "
               "(u-const)^(-1/2) in u, not constant; the face recurrences do not absorb the "
               "(u-const)^(-3/2) terms) - named NotSupported refusal, no F(hi)-F(lo) "
               "value published in x"
  },
  {3, "integration/dec_fut05_cubic_no_close", "[L-DEC-FUT-05] cubic single face: substitution u = a*x^3+c2*x^2+c1*x+b "
               "does not close (completing the cube: u = a*y^3+p*y+q, Jacobian "
               "du/dy = 3a*y^2+p is non-constant in u; the face recurrences do not "
               "absorb the (3a*y^2+p)^(-2) terms) - named NotSupported refusal, no "
               "F(hi)-F(lo) value published in x"
  },
  {4, "integration/dec_fut05_quartic_no_close", "[L-DEC-FUT-05] quartic single face: substitution u = a*x^4+c*x^2+b does "
               "not close (completing the square in y=x^2: u = a*(y+c/(2a))^2+const, "
               "Jacobian dx/du is a nested fractional power of u, (u-const)^(-3/4) for "
               "c=0; the face recurrences do not absorb the (u-const)^(-3/2) terms) - "
               "named NotSupported refusal, no F(hi)-F(lo) value published in x"
  },
  {0, "integration/dec_fut05_quartic_x_factor_no_close", "[L-DEC-FUT-05] quartic x-factor: substitution u = a*x^4+c*x^2+b does not "
               "close for x*face(u) (du = (4a*x^3+2c*x)*dx, x*dx/du = 1/(4a*x^2+2c) is "
               "(u-const)^(-1/2)-like in u, not constant; the face recurrences do not "
               "absorb the (u-const)^(-3/2) terms) - named NotSupported refusal, no "
               "F(hi)-F(lo) value published in x"
  },
  {5, "integration/dec_fut05_quintic_no_close", "[L-DEC-FUT-05] quintic single face: substitution u = a*x^5+c*x^4+... does "
               "not close (completing the fifth power: u = a*(x+c/(5a))^5+lower terms, "
               "Jacobian dx/du is (u-const)^(-4/5)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-9/5) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {6, "integration/dec_fut05_sextic_no_close", "[L-DEC-FUT-05] sextic single face: substitution u = a*x^6+c*x^5+... does "
               "not close (completing the sixth power: u = a*(x+c/(6a))^6+lower terms, "
               "Jacobian dx/du is (u-const)^(-5/6)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-11/6) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {7, "integration/dec_fut05_septic_no_close", "[L-DEC-FUT-05] septic single face: substitution u = a*x^7+c*x^6+... does "
               "not close (completing the seventh power: u = a*(x+c/(7a))^7+lower terms, "
               "Jacobian dx/du is (u-const)^(-6/7)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-13/7) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {8, "integration/dec_fut05_octic_no_close", "[L-DEC-FUT-05] octic single face: substitution u = a*x^8+c*x^7+... does "
               "not close (completing the eighth power: u = a*(x+c/(8a))^8+lower terms, "
               "Jacobian dx/du is (u-const)^(-7/8)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-15/8) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {9, "integration/dec_fut05_nonic_no_close", "[L-DEC-FUT-05] nonic (degree-9) single face: substitution u = a*x^9+c*x^8+... "
               "does not close (completing the ninth power: u = a*(x+c/(9a))^9+lower terms, "
               "Jacobian dx/du is (u-const)^(-8/9)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-17/9) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {10, "integration/dec_fut05_decic_no_close", "[L-DEC-FUT-05] decic (degree-10) single face: substitution u = a*x^10+c*x^9+... "
               "does not close (completing the tenth power: u = a*(x+c/(10a))^10+lower terms, "
               "Jacobian dx/du is (u-const)^(-9/10)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-19/10) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {11, "integration/dec_fut05_undecic_no_close", "[L-DEC-FUT-05] undecic (degree-11) single face: substitution u = a*x^11+c*x^10+... "
               "does not close (completing the eleventh power: u = a*(x+c/(11a))^11+lower terms, "
               "Jacobian dx/du is (u-const)^(-10/11)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-21/11) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {12, "integration/dec_fut05_dodecic_no_close", "[L-DEC-FUT-05] dodecic (degree-12) single face: substitution u = a*x^12+c*x^11+... "
               "does not close (completing the twelfth power: u = a*(x+c/(12a))^12+lower terms, "
               "Jacobian dx/du is (u-const)^(-11/12)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-23/12) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {13, "integration/dec_fut05_tridecic_no_close", "[L-DEC-FUT-05] tridecic (degree-13) single face: substitution u = a*x^13+c*x^12+... "
               "does not close (completing the thirteenth power: u = a*(x+c/(13a))^13+lower terms, "
               "Jacobian dx/du is (u-const)^(-12/13)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-25/13) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {14, "integration/dec_fut05_tetradecic_no_close", "[L-DEC-FUT-05] tetradecic (degree-14) single face: substitution u = a*x^14+c*x^13+... "
               "does not close (completing the fourteenth power: u = a*(x+c/(14a))^14+lower terms, "
               "Jacobian dx/du is (u-const)^(-13/14)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-27/14) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {15, "integration/dec_fut05_pentadecic_no_close", "[L-DEC-FUT-05] pentadecic (degree-15) single face: substitution u = a*x^15+c*x^14+... "
               "does not close (completing the fifteenth power: u = a*(x+c/(15a))^15+lower terms, "
               "Jacobian dx/du is (u-const)^(-14/15)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-29/15) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {16, "integration/dec_fut05_hexadecic_no_close", "[L-DEC-FUT-05] hexadecic (degree-16) single face: substitution u = a*x^16+c*x^15+... "
               "does not close (completing the sixteenth power: u = a*(x+c/(16a))^16+lower terms, "
               "Jacobian dx/du is (u-const)^(-15/16)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-31/16) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {17, "integration/dec_fut05_heptadecic_no_close", "[L-DEC-FUT-05] heptadecic (degree-17) single face: substitution u = a*x^17+c*x^16+... "
               "does not close (completing the seventeenth power: u = a*(x+c/(17a))^17+lower terms, "
               "Jacobian dx/du is (u-const)^(-16/17)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-33/17) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {18, "integration/dec_fut05_octodecic_no_close", "[L-DEC-FUT-05] octodecic (degree-18) single face: substitution u = a*x^18+c*x^17+... "
               "does not close (completing the eighteenth power: u = a*(x+c/(18a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-17/18)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-35/18) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {19, "integration/dec_fut05_enneadecic_no_close", "[L-DEC-FUT-05] enneadecic (degree-18) single face: substitution u = a*x^19+c*x^18+... "
               "does not close (completing the nineteenth power: u = a*(x+c/(19a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-18/19)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-37/19) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {20, "integration/dec_fut05_icosaedic_no_close", "[L-DEC-FUT-05] icosaedic (degree-18) single face: substitution u = a*x^20+c*x^19+... "
               "does not close (completing the twentieth power: u = a*(x+c/(20a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-19/20)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-39/20) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {21, "integration/dec_fut05_unicosaedic_no_close", "[L-DEC-FUT-05] unicosaedic (degree-18) single face: substitution u = a*x^21+c*x^20+... "
               "does not close (completing the twenty-first power: u = a*(x+c/(21a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-20/21)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-41/21) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {22, "integration/dec_fut05_vicosaedic_no_close", "[L-DEC-FUT-05] vicosaedic (degree-18) single face: substitution u = a*x^22+c*x^21+... "
               "does not close (completing the twenty-second power: u = a*(x+c/(22a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-21/22)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-43/22) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {23, "integration/dec_fut05_unvicosaedic_no_close", "[L-DEC-FUT-05] unvicosaedic (degree-18) single face: substitution u = a*x^23+c*x^22+... "
               "does not close (completing the twenty-third power: u = a*(x+c/(23a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-22/23)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-45/23) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {24, "integration/dec_fut05_tetravicosaedic_no_close", "[L-DEC-FUT-05] tetravicosaedic (degree-18) single face: substitution u = a*x^24+c*x^23+... "
               "does not close (completing the twenty-fourth power: u = a*(x+c/(24a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-23/24)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-47/24) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  {25, "integration/dec_fut05_pentavigesimal_no_close", "[L-DEC-FUT-05] pentavigesimal (degree-18) single face: substitution u = a*x^25+c*x^24+... "
               "does not close (completing the twenty-fifth power: u = a*(x+c/(25a))^18+lower terms, "
               "Jacobian dx/du is (u-const)^(-24/25)-like in u, not constant; the face "
               "recurrences do not absorb the (u-const)^(-49/25) terms) - named NotSupported "
               "refusal, no F(hi)-F(lo) value published in x"
  },
  };
  if (principal_value_opt_in) {
    for (const SingleFaceNoCloseAttempt& attempt : kSingleFaceNoCloseAttempts) {
      const bool matched = attempt.degree == 0
          ? quartic_x_factor_attempt(expression, var)
          : single_face_no_close_attempt(expression, var, attempt.degree);
      if (matched) {
        TRACE_STEP(attempt.step, expression, Expression(), attempt.message);
        return missing(FailureKind::NotSupported);
      }
    }
  }
  using calc_integ::TransPoleVerdict;
  const TransPoleVerdict verdict =
      calc_integ::transcendental_pole_verdict(expression, var, lower, upper);
  if (verdict == TransPoleVerdict::Clear) return std::nullopt;   // continuidade provada: segue
  IntegrationResult outcome;
  switch (verdict) {
    case TransPoleVerdict::Pole:
      if (!principal_value_opt_in) {
        outcome.status = IntegrationStatus::Divergent;  // polo de ordem inteira: divergência É o resultado
        break;
      } {
    // [OAD-104 / owner ruling option C] CAPACITY channel separated from the MATHEMATICAL DIVERGENCE
    // channel. With an explicitly requested principal value the question is no longer "is there a pole?"
    // but "can symmetric exclusion cancel the logarithmic term?". An ODD total order admits the PV, and
    // publishing `Divergent` would then assert something false: the honest answer is a NAMED capability
    // refusal, because exact-form coverage of the wide PV route is the rational-Q family only. An EVEN
    // total order keeps the true divergence claim (the -2-order term survives symmetric exclusion).
    const calc_integ::TransPoleParity parity =
        calc_integ::transcendental_pole_parity(expression, var, lower, upper);
    if (parity == calc_integ::TransPoleParity::EvenOrderPole)
      outcome.status = IntegrationStatus::Divergent;   // divergência VERDADEIRA mesmo sob PV: manter
    else if (parity == calc_integ::TransPoleParity::OddOrderPole) {
      // [L-DEC-FUT-05] Slice verificável: a single catalog face (tan/cot/sec/csc,
      // affine-rational argument) of odd order 1 or >= 3, and products of >= 2 faces
      // sharing the same affine argument (net odd order on every hitting lattice),
      // publish PrincipalValueOnly via pv_transcendental_odd_order; edge poles stay
      // Divergent; other products, even orders and other odd forms keep the named
      // capacity refusal.
      const PvTransOutcome pv = pv_transcendental_odd_order(expression, var, lower, upper);
      if (pv.kind == PvTransOutcome::Kind::EdgePole) {
        outcome.status = IntegrationStatus::Divergent;
      } else if (pv.kind == PvTransOutcome::Kind::Value) {
        outcome.status = IntegrationStatus::PrincipalValueOnly;
        outcome.value = pv.value;
      } else {
        TRACE_STEP("integration/oad104_pv_capacity_refusal", expression, Expression(),
                   "[OAD-104] principal value requested but exact-form coverage requires the rational-Q "
                   "family (pv_transcendental_unsupported): catalog lattice poles have no exact PV form in "
                   "this engine - named capability refusal, never a divergence claim about the integrand");
        outcome = missing(FailureKind::NotSupported);
      }
    } else {
      TRACE_STEP("integration/oad104_pv_capacity_refusal", expression, Expression(),
                 "[OAD-104] principal value requested but exact-form coverage requires the rational-Q "
                 "family (pv_transcendental_unsupported): catalog lattice poles have no exact PV form in "
                 "this engine - named capability refusal, never a divergence claim about the integrand");
      outcome = missing(FailureKind::NotSupported);
    }
      }
      break;
    case TransPoleVerdict::Uncertain:
      outcome = missing(FailureKind::NotSupported);  // recusa nomeada: continuidade não provável
      break;
    case TransPoleVerdict::Clear:  // inatingível: Clear retornou acima (nullopt)
    default:
      outcome = missing(FailureKind::NotSupported);
      break;
  }
  TRACE_STEP("integration/dec55_trans_guard", expression, outcome.value,
             "DEC-55: guard transcendentais da FTC (rede pi/2+pi*k via catalogacao)");
  return outcome;
}

}  // namespace symmath
