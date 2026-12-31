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

// [L-DEC-FUT-05 pure-power x-factor cancellation] One body for every
// degree d in 2..25 (previously one function per degree): x^(d-1) *
// face1(a*x^d+b) * face2(a*x^d+b) * ... (>= 1 catalog faces, all on
// the SAME pure argument a*x^d+b, a != 0, no lower-degree term) DOES
// close, unlike the bare degree-d face: with u = a*x^d+b,
// du = d*a*x^(d-1)*dx, so the prefactor cancels the Jacobian exactly
// (x^(d-1)*dx = du/(d*a)) and the integral is (scale/(d*a)) * F(u)
// evaluated at u(lo), u(hi), where F is the ordinary antiderivative
// of the face PRODUCT in u -- the single-face recurrences for one
// face, or the net-exponent machinery (pv_transcendental_product)
// for >= 2 faces. The interval must not straddle x = 0 (the Jacobian
// vanishes there, so the substitution is not a diffeomorphism; the
// slice falls through). Any lower-degree term breaks the
// cancellation: du/dx = d*a*x^(d-1) + lower terms is not a constant
// multiple of x^(d-1). Delegation: rebuild every face in a dummy
// variable u with endpoints u(lo)/u(hi) and total scale scale/(d*a)
// and call pv_transcendental_odd_order there -- its affine slope is
// 1, so it returns exactly (scale/(d*a))*(F(u_hi)-F(u_lo)),
// including the {k*pi} endpoint (EdgePole) check. Publishing happens
// only when the u-space net exponents are odd on every hitting
// lattice (the same parity gate as pv_transcendental_product);
// even / over-cap nets fall through (nullopt) so the generic gate
// decides. Faces on DIFFERENT pure-degree-d arguments are decided
// Unsupported here (no common u, no delegation) -- the caller
// refuses by name. Returns nullopt when the shape does not match
// (caller falls through); otherwise a decided PvTransOutcome.
std::optional<PvTransOutcome> pv_transcendental_pure_power_factor(
    int degree, const Expression& expression, const Expression& var,
    const Rational& lower, const Rational& upper) {
  if (degree < 2 || degree > 25) return std::nullopt;
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const PvTransOutcome unsupported{PvTransOutcome::Kind::Unsupported, Expression()};
  struct PurePowerFace { FnKind kind = FnKind::Tan; long long exponent = 1; Expression arg; };
  const auto match_face = [&](const Expression& cand, PurePowerFace& out) -> bool {
    if (cand.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(cand) == 1 &&
        (cand.fn_kind() == FnKind::Sin || cand.fn_kind() == FnKind::Cos ||
         cand.fn_kind() == FnKind::Tan)) {
      out = PurePowerFace{cand.fn_kind(), 1, ast_arg_at(cand, 0)};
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
        out = PurePowerFace{base.fn_kind(), e, ast_arg_at(base, 0)};
        return true;
      }
    }
    return false;
  };
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale{1};
  std::vector<PurePowerFace> faces;
  long long x_exponent = 0;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (expr_equal(factor, var)) { ++x_exponent; continue; }
    // Pow(var, e) is accepted only for degree > 2: the original
    // quadratic (degree == 2) slice counted bare var factors only.
    if (degree > 2 && factor.type() == identity_of(AlgebraicNodeType::Pow) &&
        ast_arg_count(factor) == 2 && expr_equal(ast_arg_at(factor, 0), var)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && exponent->is_integer() && exponent->numerator().fits_long_long() &&
          exponent->numerator().to_long_long() != LLONG_MIN) {
        x_exponent += exponent->numerator().to_long_long();
        continue;
      }
      return std::nullopt;
    }
    PurePowerFace f;
    if (!match_face(factor, f)) return std::nullopt;
    faces.push_back(f);
  }
  if (faces.empty() || x_exponent != static_cast<long long>(degree) - 1) return std::nullopt;
  // Every face must sit on a pure degree-d argument a*x^d+b: dense
  // ascending of size degree+1, leading coefficient non-zero, every
  // intermediate coefficient (1..degree-1) zero.
  std::optional<DensePoly> first_dense;
  for (const PurePowerFace& face : faces) {
    const auto dense = solver_detail::univariate_coeffs(face.arg, var, Assumptions{});
    if (!dense || dense->size() != static_cast<std::size_t>(degree) + 1u ||
        (*dense)[static_cast<std::size_t>(degree)].is_zero())
      return std::nullopt;
    for (std::size_t idx = 1; idx < static_cast<std::size_t>(degree); ++idx)
      if (!(*dense)[idx].is_zero()) return std::nullopt;
    if (!first_dense) first_dense = dense;
  }
  if (lower.sign() < 0 && upper.sign() > 0) return std::nullopt;  // Jacobian vanishes at 0
  for (std::size_t i = 1; i < faces.size(); ++i)
    if (!equivalent(faces[i].arg, faces[0].arg)) return std::optional<PvTransOutcome>{unsupported};
  const Rational a = (*first_dense)[static_cast<std::size_t>(degree)];
  const Rational b = (*first_dense)[0];
  // Net sin^p*cos^q exponents, as in pv_transcendental_product. Only
  // odd nets on every hitting lattice delegate; the rest fall through.
  long long p = 0;
  long long q = 0;
  for (const PurePowerFace& face : faces) {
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
    Rational power{1};
    for (int i = 0; i < degree; ++i) power = canon_rat_mul(power, x);
    return canon_rat_add(canon_rat_mul(a, power), b);
  };
  const Rational u_lo = u_at(lower);
  const Rational u_hi = u_at(upper);
  const auto total_scale = canon_rat_div(scale, canon_rat_mul(Rational{degree}, a));
  if (!total_scale) return std::optional<PvTransOutcome>{unsupported};
  // Rebuild every face in the dummy variable u (see header comment).
  const Expression u_var = symbol("u");
  std::vector<Expression> rewritten_faces;
  for (const PurePowerFace& face : faces) {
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

// [L-DEC-FUT-05 quartic x-factor] Recognition only for x * face1(u) *
// face2(u) * ... on a common EVEN quartic argument u = a*x^4 + c*x^2 + b
// (a != 0, odd coefficients zero), optionally times a rational scale.
// The substitution u = a*x^4 + c*x^2 + b does not close: du/dx =
// 4a*x^3 + 2c*x, so x*dx/du = 1/(4a*x^2 + 2c) is (u-const)^(-1/2)-like
// in u, not constant. (The pure a*x^4+b case WOULD cancel du via the
// x^3 prefactor; that distinct shape is handled by
// pv_transcendental_pure_power_factor(degree = 4).) Even/over-cap nets
// and different arguments fall through to the generic gate. Returning
// true therefore means "attempted and did not close"; the caller
// refuses with a named NotSupported, never a value.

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
  // [L-DEC-FUT-05 pure-power x-factor] PV opt-in only: x^(d-1) *
  // face1(a*x^d+b) * face2(a*x^d+b) * ... for every degree d in 2..25
  // closes via du = d*a*x^(d-1)*dx (the prefactor cancels the
  // Jacobian) and publishes through the face-product machinery in u
  // (pv_transcendental_pure_power_factor, one body for all degrees).
  // Decided outcomes mirror the PV Pole branch below; the default
  // (no-PV) channel is untouched and reaches the generic gate.
  if (principal_value_opt_in) {
    for (int degree = 2; degree <= 25; ++degree) {
      if (const auto outcome =
              pv_transcendental_pure_power_factor(degree, expression, var, lower, upper)) {
        if (outcome->kind == PvTransOutcome::Kind::EdgePole) {
          IntegrationResult edge;
          edge.status = IntegrationStatus::Divergent;
          return edge;
        }
        if (outcome->kind == PvTransOutcome::Kind::Value) {
          IntegrationResult published;
          published.status = IntegrationStatus::PrincipalValueOnly;
          published.value = outcome->value;
          return published;
        }
        return missing(FailureKind::NotSupported);
      }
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
