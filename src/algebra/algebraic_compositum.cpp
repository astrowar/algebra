// Compositum of two fields and primitive elements.
//
// Method (exact rational arithmetic only; no floating point anywhere):
//   * Tensor algebra A = Q[x,y] / (m1(x), m2(y)), represented as dense
//     bivariate polynomials reduced mod m1 in x and mod m2 in y.
//     Multiplication convolves in both variables and then reduces the
//     two variables one at a time (monic reduction). This reuses the
//     existing Rational kernel and `detail` helpers only.
//   * For c = 0, 1, 2, ..., theta = alpha + c*beta. Powers 1, theta,
//     theta^2, ... in A are scanned for the FIRST linear dependence
//     over Q; that dependence is theta's annihilator (its minimal
//     polynomial when A is a field, and in general the lcm of the
//     minimal polynomials of its components).
//   * theta is accepted ONLY after verifying that alpha and beta are
//     each polynomials in theta: linear systems for p(theta) = alpha
//     and q(theta) = beta in A, re-checked by exact Horner evaluation
//     in A. A theta passing this check is then turned into a Field:
//     first by trying the annihilator itself (make_field proves
//     irreducibility), and, when the annihilator is reducible because
//     A is a product of fields, by factoring it with the existing
//     certified modular-factorization engine and trying each
//     irreducible factor in increasing degree. An embedding polynomial
//     reduced mod a factor is accepted only after proving directly
//     that m1(emb1(theta)) == 0 and m2(emb2(theta)) == 0 in the
//     target field, so a factor is a genuine compositum, never a
//     guess.
//   * The compositum degree is therefore whatever the accepted theta
//     generates (<= d1*d2, strictly smaller for shared subfields).
//     The search is bounded by c <= d1*d2 + 2; exhaustion returns
//     BudgetExceeded.
//
// Embeddings map an arbitrary element of F1 (resp. F2) by composing its
// coefficient polynomial with emb1 (resp. emb2) and reducing mod the
// target modulus, via the public `eval` kernel.
#include "algebra/algebraic_internal.hpp"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace symmath::algebraic {
namespace {

// ----------------------------------------------------------- linear algebra
// Solve A x = b over Q by Gauss-Jordan elimination (exact Rational
// arithmetic). Free variables are set to 0. Returns nullopt when the
// system is inconsistent.
std::optional<std::vector<Rational>> solve_linear_system(
    std::vector<std::vector<Rational>> a, std::vector<Rational> b) {
  const std::size_t rows = a.size();
  if (rows == 0) return std::nullopt;
  const std::size_t cols = a[0].size();
  std::vector<std::size_t> pivots(cols, static_cast<std::size_t>(-1));
  std::size_t r = 0;
  for (std::size_t c = 0; c < cols && r < rows; ++c) {
    std::size_t piv = rows;
    for (std::size_t i = r; i < rows; ++i) {
      if (!a[i][c].is_zero()) {
        piv = i;
        break;
      }
    }
    if (piv == rows) continue;
    std::swap(a[piv], a[r]);
    std::swap(b[piv], b[r]);
    const auto inv = detail::r_div(Rational{1}, a[r][c]);
    if (!inv) return std::nullopt;
    for (std::size_t j = c; j < cols; ++j) a[r][j] = detail::r_mul(a[r][j], *inv);
    b[r] = detail::r_mul(b[r], *inv);
    for (std::size_t i = 0; i < rows; ++i) {
      if (i == r || a[i][c].is_zero()) continue;
      const Rational factor = a[i][c];
      for (std::size_t j = c; j < cols; ++j)
        a[i][j] = detail::r_sub(a[i][j], detail::r_mul(factor, a[r][j]));
      b[i] = detail::r_sub(b[i], detail::r_mul(factor, b[r]));
    }
    pivots[c] = r;
    ++r;
  }
  for (std::size_t i = 0; i < rows; ++i) {
    bool all_zero = true;
    for (std::size_t j = 0; j < cols; ++j)
      if (!a[i][j].is_zero()) all_zero = false;
    if (all_zero && !b[i].is_zero()) return std::nullopt;
  }
  std::vector<Rational> x(cols, Rational{});
  for (std::size_t c = 0; c < cols; ++c)
    if (pivots[c] != static_cast<std::size_t>(-1)) x[c] = b[pivots[c]];
  return x;
}

// --------------------------------------------------------------- tensor ----
struct TensorContext {
  std::uint32_t d1 = 0;
  std::uint32_t d2 = 0;
  QPoly m1;  // monic, degree d1
  QPoly m2;  // monic, degree d2
  std::size_t dim() const { return static_cast<std::size_t>(d1) * static_cast<std::size_t>(d2); }
  static std::size_t idx(std::size_t i, std::size_t j, std::uint32_t d2) {
    return i * static_cast<std::size_t>(d2) + j;
  }
};

using Tensor = std::vector<Rational>;

Tensor tensor_zero(const TensorContext& ctx) { return Tensor(ctx.dim(), Rational{}); }
Tensor tensor_one(const TensorContext& ctx) {
  Tensor t = tensor_zero(ctx);
  t[0] = Rational{1};
  return t;
}
Tensor tensor_constant(const TensorContext& ctx, const Rational& c) {
  Tensor t = tensor_zero(ctx);
  if (!c.is_zero()) t[0] = c;
  return t;
}
// Univariate polynomial in x (degree < d1) viewed as a tensor element.
Tensor tensor_from_x(const TensorContext& ctx, const QPoly& coeffs) {
  Tensor t = tensor_zero(ctx);
  for (std::size_t i = 0; i < coeffs.size() && i < ctx.d1; ++i)
    t[TensorContext::idx(i, 0, ctx.d2)] = coeffs[i];
  return t;
}
// Univariate polynomial in y (degree < d2) viewed as a tensor element.
Tensor tensor_from_y(const TensorContext& ctx, const QPoly& coeffs) {
  Tensor t = tensor_zero(ctx);
  for (std::size_t j = 0; j < coeffs.size() && j < ctx.d2; ++j)
    t[TensorContext::idx(0, j, ctx.d2)] = coeffs[j];
  return t;
}
Tensor tensor_add(const Tensor& a, const Tensor& b) {
  Tensor out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = detail::r_add(a[i], b[i]);
  return out;
}
Tensor tensor_scale(const Tensor& a, const Rational& s) {
  Tensor out(a.size());
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = detail::r_mul(a[i], s);
  return out;
}
bool tensor_bits_ok(const Tensor& t, const Limits& limits) {
  for (const Rational& c : t)
    if (static_cast<std::uint32_t>(detail::coeff_bit_length(c)) > limits.max_coeff_bits)
      return false;
  return true;
}

// Product in A: bivariate convolution, then monic reduction in x and
// then in y (x^d1 = -sum_{k<d1} m1[k] x^k, and likewise for y).
Tensor tensor_mul(const Tensor& a, const Tensor& b, const TensorContext& ctx) {
  const std::size_t rx = 2 * static_cast<std::size_t>(ctx.d1);
  const std::size_t ry = 2 * static_cast<std::size_t>(ctx.d2);
  std::vector<std::vector<Rational>> raw(rx, std::vector<Rational>(ry, Rational{}));
  for (std::size_t i1 = 0; i1 < ctx.d1; ++i1)
    for (std::size_t j1 = 0; j1 < ctx.d2; ++j1) {
      const Rational ca = a[TensorContext::idx(i1, j1, ctx.d2)];
      if (ca.is_zero()) continue;
      for (std::size_t i2 = 0; i2 < ctx.d1; ++i2)
        for (std::size_t j2 = 0; j2 < ctx.d2; ++j2) {
          const Rational cb = b[TensorContext::idx(i2, j2, ctx.d2)];
          if (cb.is_zero()) continue;
          const std::size_t i = i1 + i2;
          const std::size_t j = j1 + j2;
          raw[i][j] = detail::r_add(raw[i][j], detail::r_mul(ca, cb));
        }
    }
  // Reduce x: descending, so each substitution only lowers the degree.
  for (std::size_t i = rx; i-- > static_cast<std::size_t>(ctx.d1);) {
    for (std::size_t j = 0; j < ry; ++j) {
      const Rational coeff = raw[i][j];
      if (coeff.is_zero()) continue;
      for (std::size_t k = 0; k < ctx.d1; ++k)
        raw[i - ctx.d1 + k][j] =
            detail::r_sub(raw[i - ctx.d1 + k][j], detail::r_mul(coeff, ctx.m1[k]));
      raw[i][j] = Rational{};
    }
  }
  // Reduce y, row by row.
  for (std::size_t i = 0; i < ctx.d1; ++i) {
    for (std::size_t j = ry; j-- > static_cast<std::size_t>(ctx.d2);) {
      const Rational coeff = raw[i][j];
      if (coeff.is_zero()) continue;
      for (std::size_t k = 0; k < ctx.d2; ++k)
        raw[i][j - ctx.d2 + k] =
            detail::r_sub(raw[i][j - ctx.d2 + k], detail::r_mul(coeff, ctx.m2[k]));
      raw[i][j] = Rational{};
    }
  }
  Tensor out(ctx.dim(), Rational{});
  for (std::size_t i = 0; i < ctx.d1; ++i)
    for (std::size_t j = 0; j < ctx.d2; ++j)
      out[TensorContext::idx(i, j, ctx.d2)] = raw[i][j];
  return out;
}

// Evaluate a univariate polynomial at a tensor element by Horner.
Tensor tensor_eval(const QPoly& p, const Tensor& theta, const TensorContext& ctx) {
  Tensor result = tensor_zero(ctx);
  for (std::size_t i = p.size(); i-- > 0;) {
    result = tensor_mul(result, theta, ctx);
    if (!p[i].is_zero()) result = tensor_add(result, tensor_constant(ctx, p[i]));
  }
  return result;
}

// Solve sum_{i<d} coeff_i * powers[i] == target, where powers has at
// least d entries (vectors in A, length ctx.dim()).
std::optional<QPoly> solve_in_powers(const std::vector<Tensor>& powers, std::size_t d,
                                     const Tensor& target) {
  const std::size_t rows = target.size();
  std::vector<std::vector<Rational>> mat(rows, std::vector<Rational>(d, Rational{}));
  for (std::size_t row = 0; row < rows; ++row)
    for (std::size_t j = 0; j < d; ++j) mat[row][j] = powers[j][row];
  return solve_linear_system(std::move(mat), target);
}

// ------------------------------------------------------------- field build
// Verify that emb polynomials reduced mod `target` really embed the
// source generators: m1(emb1(theta)) == 0 and m2(emb2(theta)) == 0 in
// `target`, checked by exact evaluation. Returns the Compositum when
// both checks pass, std::nullopt otherwise.
std::optional<Compositum> attempt_field(const Field& target, const QPoly& emb1, const QPoly& emb2,
                                        const Field& a, const Field& b) {
  if (!target.valid()) return std::nullopt;
  const auto theta = generator(target);
  if (!theta.ok) return std::nullopt;
  const auto e1 = eval(emb1, theta.value);
  const auto e2 = eval(emb2, theta.value);
  if (!e1.ok || !e2.ok) return std::nullopt;
  const auto check1 = eval(a.modulus(), e1.value);
  const auto check2 = eval(b.modulus(), e2.value);
  if (!check1.ok || !check2.ok || !check1.value.is_zero() || !check2.value.is_zero())
    return std::nullopt;
  Compositum comp;
  comp.target = target;
  comp.source1 = a;
  comp.source2 = b;
  comp.emb1 = emb1;
  comp.emb2 = emb2;
  return comp;
}

// Try to turn a theta whose annihilator and embedding polynomials
// (verified in A) are given into a field. The annihilator itself is
// tried first; if it is reducible, its certified irreducible factors
// are tried in increasing degree.
std::optional<Compositum> try_build_field(const QPoly& annihilator, const QPoly& emb1,
                                          const QPoly& emb2, const Field& a, const Field& b,
                                          const Limits& limits) {
  const auto direct = make_field(annihilator, limits);
  if (direct.ok) {
    if (auto comp = attempt_field(direct.value, emb1, emb2, a, b)) return comp;
  }
  // Reducible (or unproven) annihilator: factor it. The tensor algebra
  // is then a product of fields; an irreducible factor selects one
  // component, and the reduced embedding polynomials still satisfy
  // the source moduli there (checked in attempt_field).
  const ZPoly primitive = detail::z_from_rational(annihilator);
  if (primitive.empty()) return std::nullopt;
  detail::WorkGuard guard{limits};
  const auto facs = detail::factor_squarefree_int(primitive, limits, &guard);
  if (!facs) return std::nullopt;
  std::vector<ZPoly> ordered = *facs;
  std::sort(ordered.begin(), ordered.end(), [](const ZPoly& x, const ZPoly& y) {
    if (x.size() != y.size()) return x.size() < y.size();
    return x < y;
  });
  for (const ZPoly& factor : ordered) {
    QPoly factor_q = detail::qpoly_from_integer(factor);
    detail::trim(factor_q);
    if (factor_q.size() < 2) continue;
    const auto field = make_field(factor_q, limits);
    if (!field.ok) continue;
    QPoly emb1_red = detail::p_rem(emb1, field.value.modulus());
    QPoly emb2_red = detail::p_rem(emb2, field.value.modulus());
    detail::trim(emb1_red);
    detail::trim(emb2_red);
    if (auto comp = attempt_field(field.value, emb1_red, emb2_red, a, b)) return comp;
  }
  return std::nullopt;
}

template <typename T, typename U>
Result<T> err_from(const Result<U>& other) {
  return Result<T>::make_err(other.error.code, other.error.message);
}

}  // namespace

Result<Compositum> compose_fields(const Field& a, const Field& b, const Limits& limits) {
  if (!a.valid() || !b.valid())
    return Result<Compositum>::make_err(ErrorCode::InvalidPolynomial,
                                        "compose_fields: invalid field");
  if (!detail::p_is_monic(a.modulus()) || !detail::p_is_monic(b.modulus()))
    return Result<Compositum>::make_err(ErrorCode::InvalidPolynomial,
                                        "compose_fields: non-monic modulus");
  const std::uint32_t d1 = a.degree();
  const std::uint32_t d2 = b.degree();
  if (d1 > limits.max_degree || d2 > limits.max_degree)
    return Result<Compositum>::make_err(ErrorCode::BudgetExceeded,
                                        "compose_fields: operand degree over limit");

  const auto gen_a = generator(a);
  const auto gen_b = generator(b);
  if (!gen_a.ok) return err_from<Compositum>(gen_a);
  if (!gen_b.ok) return err_from<Compositum>(gen_b);

  TensorContext ctx;
  ctx.d1 = d1;
  ctx.d2 = d2;
  ctx.m1 = a.modulus();
  ctx.m2 = b.modulus();
  const Tensor alpha = tensor_from_x(ctx, gen_a.value.coefficients());
  const Tensor beta = tensor_from_y(ctx, gen_b.value.coefficients());
  const std::size_t dim = ctx.dim();

  std::uint64_t work = 0;
  // c = 0, 1, ..., d1*d2 + 2.
  const std::uint64_t c_max = static_cast<std::uint64_t>(d1) * d2 + 2;
  for (std::uint64_t c_val = 0; c_val <= c_max; ++c_val) {
    const Rational c{static_cast<long long>(c_val)};
    const Tensor theta = tensor_add(alpha, tensor_scale(beta, c));
    if (!tensor_bits_ok(theta, limits))
      return Result<Compositum>::make_err(ErrorCode::BudgetExceeded,
                                          "compose_fields: coefficient bits over limit");

    // Powers 1, theta, theta^2, ... until the first linear dependence.
    std::vector<Tensor> powers;
    powers.push_back(tensor_one(ctx));
    powers.push_back(theta);
    bool found = false;
    QPoly annihilator;
    std::size_t dep_degree = 0;
    for (std::size_t d = 1; d <= dim; ++d) {
      if (d > 1) {
        ++work;
        if (work > limits.max_work)
          return Result<Compositum>::make_err(ErrorCode::BudgetExceeded,
                                              "compose_fields: work budget exceeded");
        Tensor next = tensor_mul(powers.back(), theta, ctx);
        if (!tensor_bits_ok(next, limits))
          return Result<Compositum>::make_err(ErrorCode::BudgetExceeded,
                                              "compose_fields: coefficient bits over limit");
        powers.push_back(std::move(next));
      }
      // Solve sum_{i<d} coeff_i * powers[i] == -powers[d].
      std::vector<Rational> rhs(dim);
      for (std::size_t row = 0; row < dim; ++row) rhs[row] = detail::r_neg(powers[d][row]);
      auto mat = std::vector<std::vector<Rational>>(dim, std::vector<Rational>(d, Rational{}));
      for (std::size_t row = 0; row < dim; ++row)
        for (std::size_t j = 0; j < d; ++j) mat[row][j] = powers[j][row];
      const auto sol = solve_linear_system(std::move(mat), std::move(rhs));
      if (!sol) continue;
      annihilator = *sol;
      annihilator.push_back(Rational{1});
      detail::trim(annihilator);
      if (annihilator.size() != d + 1 || annihilator.back() != Rational{1})
        return Result<Compositum>::make_err(ErrorCode::InternalInvariant,
                                            "compose_fields: bad dependence");
      dep_degree = d;
      found = true;
      break;
    }
    if (!found)
      return Result<Compositum>::make_err(ErrorCode::InternalInvariant,
                                          "compose_fields: no dependence by degree dim");

    // Acceptance check (in A): alpha and beta must be polynomials in
    // theta. Solve, then re-verify by exact evaluation.
    const auto emb1_opt = solve_in_powers(powers, dep_degree, alpha);
    const auto emb2_opt = solve_in_powers(powers, dep_degree, beta);
    if (!emb1_opt || !emb2_opt) continue;
    QPoly emb1 = *emb1_opt;
    QPoly emb2 = *emb2_opt;
    detail::trim(emb1);
    detail::trim(emb2);
    if (tensor_eval(emb1, theta, ctx) != alpha || tensor_eval(emb2, theta, ctx) != beta)
      continue;

    if (auto comp = try_build_field(annihilator, emb1, emb2, a, b, limits))
      return Result<Compositum>::make_ok(std::move(*comp));
    // Otherwise this c does not give a usable primitive element; the
    // next c is tried (never a guess).
  }
  return Result<Compositum>::make_err(ErrorCode::BudgetExceeded,
                                      "compose_fields: no primitive element found within search bound");
}

Result<QPoly> compositum_minpoly(const Compositum& comp) {
  if (!comp.target.valid())
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "compositum_minpoly: invalid compositum");
  return Result<QPoly>::make_ok(comp.target.modulus());
}

Result<Element> primitive_element(const Compositum& comp) {
  if (!comp.target.valid())
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "primitive_element: invalid compositum");
  return generator(comp.target);
}

namespace {
Result<Element> embed_with(const Compositum& comp, const Field& source, const QPoly& emb,
                           const Element& x) {
  if (!comp.target.valid() || !source.valid())
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "embed: invalid compositum/field");
  if (!x.field().valid() || x.field().modulus() != source.modulus())
    return Result<Element>::make_err(ErrorCode::DomainMismatch, "embed: element field mismatch");
  const auto theta = generator(comp.target);
  if (!theta.ok) return theta;
  const auto emb_elem = eval(emb, theta.value);
  if (!emb_elem.ok) return emb_elem;
  // The embedding polynomial must send the generator to an element
  // annihilated by the source modulus; refuse a hand-built Compositum
  // whose embedding does not.
  const auto check = eval(source.modulus(), emb_elem.value);
  if (!check.ok || !check.value.is_zero())
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "embed: embedding fails source modulus");
  return eval(x.coefficients(), emb_elem.value);
}
}  // namespace

Result<Element> embed_first(const Compositum& comp, const Element& x) {
  return embed_with(comp, comp.source1, comp.emb1, x);
}

Result<Element> embed_second(const Compositum& comp, const Element& x) {
  return embed_with(comp, comp.source2, comp.emb2, x);
}

Result<Element> embed(const Compositum& comp, const Element& x) {
  if (!x.field().valid())
    return Result<Element>::make_err(ErrorCode::InvalidPolynomial, "embed: invalid element field");
  const bool in1 = comp.source1.valid() && x.field().modulus() == comp.source1.modulus();
  const bool in2 = comp.source2.valid() && x.field().modulus() == comp.source2.modulus();
  if (in1 && !in2) return embed_first(comp, x);
  if (in2 && !in1) return embed_second(comp, x);
  if (in1 && in2)
    return Result<Element>::make_err(ErrorCode::DomainMismatch,
                                     "embed: ambiguous, both source fields share the modulus");
  return Result<Element>::make_err(ErrorCode::DomainMismatch, "embed: element field mismatch");
}

// ------------------------------------------------- embedded compositum ----
// Selection is by certified interval/box evaluation of the image
// polynomials over an isolating interval/box of a candidate theta
// root: subset of the input selector => accept, disjoint => reject,
// otherwise refine the theta isolation (Sturm bisection for real
// roots, root_in_box subdivision for complex roots) and re-evaluate.
// No rounding / float decision is ever made.
namespace {

RationalInterval point_iv(const Rational& v) {
  const auto built = RationalInterval::build(v, v);
  return built ? *built : RationalInterval{};
}
bool iv_subset(const RationalInterval& e, const RationalInterval& s) {
  return e.lower() >= s.lower() && e.upper() <= s.upper();
}
bool iv_disjoint(const RationalInterval& e, const RationalInterval& s) {
  return e.upper() < s.lower() || e.lower() > s.upper();
}
RationalInterval eval_real_interval(const QPoly& p, const RationalInterval& iv) {
  RationalInterval result = point_iv(Rational{});
  for (std::size_t i = p.size(); i-- > 0;) {
    result = result.mul(iv);
    result = result.add(point_iv(p[i]));
  }
  return result;
}
struct CInterval {
  RationalInterval re;
  RationalInterval im;
};
CInterval c_mul_iv(const CInterval& a, const CInterval& b) {
  return CInterval{a.re.mul(b.re).sub(a.im.mul(b.im)), a.re.mul(b.im).add(a.im.mul(b.re))};
}
CInterval eval_complex_interval(const QPoly& p, const RationalInterval& re_iv,
                                const RationalInterval& im_iv) {
  const CInterval z{re_iv, im_iv};
  CInterval result{point_iv(Rational{}), point_iv(Rational{})};
  for (std::size_t i = p.size(); i-- > 0;) {
    result = c_mul_iv(result, z);
    result.re = result.re.add(point_iv(p[i]));
  }
  return result;
}

enum class MatchStatus : std::uint8_t { Accept, Reject, Undecided };

MatchStatus status_real_eval(const RationalInterval& ev, const Number& src,
                             const Limits& limits) {
  if (src.has_complex_box()) {
    if (iv_subset(ev, src.re_interval()) && src.im_interval().lower() <= Rational{} &&
        Rational{} <= src.im_interval().upper())
      return MatchStatus::Accept;
    if (iv_disjoint(ev, src.re_interval()) || Rational{} < src.im_interval().lower() ||
        Rational{} > src.im_interval().upper())
      return MatchStatus::Reject;
    return MatchStatus::Undecided;
  }
  if (src.point_exact()) {
    const Rational pt = src.interval().lower();
    if (ev.is_point() && ev.lower() == pt) return MatchStatus::Accept;
    if (iv_disjoint(ev, point_iv(pt))) return MatchStatus::Reject;
    const auto r = root_in_interval(src.minpoly(), ev.lower(), ev.upper(), limits);
    return r.ok ? MatchStatus::Accept : MatchStatus::Undecided;
  }
  if (iv_subset(ev, src.interval())) return MatchStatus::Accept;
  if (iv_disjoint(ev, src.interval())) return MatchStatus::Reject;
  return MatchStatus::Undecided;
}

MatchStatus status_complex_eval(const CInterval& ev, const Number& src, const Limits& limits) {
  if (src.has_complex_box()) {
    if (iv_subset(ev.re, src.re_interval()) && iv_subset(ev.im, src.im_interval()))
      return MatchStatus::Accept;
    if (iv_disjoint(ev.re, src.re_interval()) || iv_disjoint(ev.im, src.im_interval()))
      return MatchStatus::Reject;
    return MatchStatus::Undecided;
  }
  if (src.point_exact()) {
    const Rational pt = src.interval().lower();
    if (ev.re.is_point() && ev.re.lower() == pt && ev.im.is_point() && ev.im.lower().is_zero())
      return MatchStatus::Accept;
    if (iv_disjoint(ev.re, point_iv(pt)) || ev.im.upper() < Rational{} || ev.im.lower() > Rational{})
      return MatchStatus::Reject;
    const auto r = root_in_box(src.minpoly(), ev.re, ev.im, limits);
    return r.ok ? MatchStatus::Accept : MatchStatus::Undecided;
  }
  if (iv_disjoint(ev.re, src.interval())) return MatchStatus::Reject;
  if (ev.im.upper() < Rational{} || ev.im.lower() > Rational{}) return MatchStatus::Reject;
  if (iv_subset(ev.re, src.interval())) {
    const auto r = root_in_box(src.minpoly(), ev.re, ev.im, limits);
    if (r.ok) {
      const auto isr = is_real(r.value);
      if (isr.ok) return isr.value ? MatchStatus::Accept : MatchStatus::Reject;
    }
    return MatchStatus::Undecided;
  }
  return MatchStatus::Undecided;
}

bool try_match_real_candidate(const Number& theta_in, const QPoly& emb1, const QPoly& emb2,
                              const Number& src1, const Number& src2, const Limits& limits,
                              Number& out) {
  Number theta = theta_in;
  static const std::uint32_t bits_list[] = {0, 4, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512};
  for (const std::uint32_t bits : bits_list) {
    if (bits != 0) {
      const auto ref = isolate_real(theta, bits, limits);
      if (!ref.ok) return false;
      theta.interval_ = ref.value;
      theta.point_exact_ = ref.value.is_point();
    }
    const auto ev1 = eval_real_interval(emb1, theta.interval());
    const auto ev2 = eval_real_interval(emb2, theta.interval());
    const MatchStatus s1 = status_real_eval(ev1, src1, limits);
    const MatchStatus s2 = status_real_eval(ev2, src2, limits);
    if (s1 == MatchStatus::Reject || s2 == MatchStatus::Reject) return false;
    if (s1 == MatchStatus::Accept && s2 == MatchStatus::Accept) {
      out = theta;
      return true;
    }
  }
  return false;
}

std::optional<Number> refine_complex_box_once(const Number& theta, const Limits& limits) {
  if (!theta.has_complex_box()) return std::nullopt;
  if (theta.re_interval().is_point() && theta.im_interval().is_point()) return std::nullopt;
  const Rational wre = detail::r_sub(theta.re_interval().upper(), theta.re_interval().lower());
  const Rational wim = detail::r_sub(theta.im_interval().upper(), theta.im_interval().lower());
  const std::vector<bool> axes{wre >= wim, wre < wim};
  static const std::vector<Rational> fractions{Rational{1, 3}, Rational{2, 3}, Rational{1, 2},
                                               Rational{1, 4}, Rational{3, 4}, Rational{1, 5},
                                               Rational{2, 5}, Rational{3, 5}, Rational{4, 5},
                                               Rational{1, 6}, Rational{5, 6}};
  for (const bool horizontal : axes) {
    const Rational width = horizontal
                               ? detail::r_sub(theta.re_interval().upper(), theta.re_interval().lower())
                               : detail::r_sub(theta.im_interval().upper(), theta.im_interval().lower());
    const Rational lower = horizontal ? theta.re_interval().lower() : theta.im_interval().lower();
    for (const Rational& frac : fractions) {
      const Rational split = detail::r_add(lower, detail::r_mul(frac, width));
      RationalInterval first_re = theta.re_interval(), first_im = theta.im_interval();
      RationalInterval second_re = theta.re_interval(), second_im = theta.im_interval();
      if (horizontal) {
        first_re = *RationalInterval::build(theta.re_interval().lower(), split);
        second_re = *RationalInterval::build(split, theta.re_interval().upper());
      } else {
        first_im = *RationalInterval::build(theta.im_interval().lower(), split);
        second_im = *RationalInterval::build(split, theta.im_interval().upper());
      }
      const auto r1 = root_in_box(theta.minpoly(), first_re, first_im, limits);
      if (r1.ok) return r1.value;
      const auto r2 = root_in_box(theta.minpoly(), second_re, second_im, limits);
      if (r2.ok) return r2.value;
    }
  }
  return std::nullopt;
}

bool try_match_complex_candidate(const Number& theta_in, const QPoly& emb1, const QPoly& emb2,
                                 const Number& src1, const Number& src2, const Limits& limits,
                                 Number& out) {
  Number theta = theta_in;
  for (std::uint32_t iter = 0; iter < 80; ++iter) {
    const CInterval ev1 = eval_complex_interval(emb1, theta.re_interval(), theta.im_interval());
    const CInterval ev2 = eval_complex_interval(emb2, theta.re_interval(), theta.im_interval());
    const MatchStatus s1 = status_complex_eval(ev1, src1, limits);
    const MatchStatus s2 = status_complex_eval(ev2, src2, limits);
    if (s1 == MatchStatus::Reject || s2 == MatchStatus::Reject) return false;
    if (s1 == MatchStatus::Accept && s2 == MatchStatus::Accept) {
      out = theta;
      return true;
    }
    const auto refined = refine_complex_box_once(theta, limits);
    if (!refined) return false;
    theta = *refined;
  }
  return false;
}

std::optional<Number> select_theta_root(const Field& target, const QPoly& emb1, const QPoly& emb2,
                                       const EmbeddedField& first, const EmbeddedField& second,
                                       const Limits& limits, long long c) {
  if (!first.root.has_complex_box() && !second.root.has_complex_box()) {
    const RationalInterval theta_iv =
        first.root.interval().add(second.root.interval().scale(Rational{c}));
    if (theta_iv.lower() < theta_iv.upper()) {
      const auto cand = root_in_interval(target.modulus(), theta_iv.lower(), theta_iv.upper(), limits);
      if (cand.ok) {
        Number out;
        if (try_match_real_candidate(cand.value, emb1, emb2, first.root, second.root, limits, out))
          return out;
      }
    }
  } else {
    const auto box_of = [](const Number& n) {
      return std::pair<RationalInterval, RationalInterval>{
          n.has_complex_box() ? n.re_interval() : n.interval(),
          n.has_complex_box() ? n.im_interval() : point_iv(Rational{})};
    };
    const auto [re1, im1] = box_of(first.root);
    const auto [re2, im2] = box_of(second.root);
    const RationalInterval re = re1.add(re2.scale(Rational{c}));
    const RationalInterval im = im1.add(im2.scale(Rational{c}));
    if (re.lower() < re.upper() && im.lower() < im.upper()) {
      const auto cand = root_in_box(target.modulus(), re, im, limits);
      if (cand.ok) {
        Number out;
        if (try_match_complex_candidate(cand.value, emb1, emb2, first.root, second.root, limits, out))
          return out;
      }
    }
  }
  const auto reals = roots_real(target.modulus(), limits);
  if (reals.ok) {
    for (const RealRoot& rr : reals.value) {
      Number out;
      if (try_match_real_candidate(rr.number, emb1, emb2, first.root, second.root, limits, out))
        return out;
    }
  }
  const auto complexes = roots_complex(target.modulus(), limits);
  if (complexes.ok) {
    for (const Number& cand : complexes.value) {
      Number out;
      if (try_match_complex_candidate(cand, emb1, emb2, first.root, second.root, limits, out))
        return out;
    }
  }
  return std::nullopt;
}

std::optional<EmbeddedCompositum> attempt_embedded_field(const Field& target, const QPoly& emb1,
                                                         const QPoly& emb2,
                                                         const EmbeddedField& first,
                                                         const EmbeddedField& second, long long c,
                                                         const Limits& limits) {
  if (!target.valid()) return std::nullopt;
  const auto theta = generator(target);
  if (!theta.ok) return std::nullopt;
  const auto e1 = eval(emb1, theta.value);
  const auto e2 = eval(emb2, theta.value);
  if (!e1.ok || !e2.ok) return std::nullopt;
  const auto check1 = eval(first.field.modulus(), e1.value);
  const auto check2 = eval(second.field.modulus(), e2.value);
  if (!check1.ok || !check2.ok || !check1.value.is_zero() || !check2.value.is_zero())
    return std::nullopt;
  const auto rat_c = from_rational(target, Rational{c});
  if (!rat_c.ok) return std::nullopt;
  const auto scaled = mul(e2.value, rat_c.value);
  if (!scaled.ok) return std::nullopt;
  const auto sum = add(e1.value, scaled.value);
  if (!sum.ok || sum.value.coefficients() != theta.value.coefficients()) return std::nullopt;
  const auto selected = select_theta_root(target, emb1, emb2, first, second, limits, c);
  if (!selected) return std::nullopt;
  EmbeddedCompositum out;
  out.target.field = target;
  out.target.root = *selected;
  out.image_first = e1.value;
  out.image_second = e2.value;
  return out;
}

std::optional<EmbeddedCompositum> try_build_embedded(const QPoly& annihilator, const QPoly& emb1,
                                                     const QPoly& emb2,
                                                     const EmbeddedField& first,
                                                     const EmbeddedField& second, long long c,
                                                     const Limits& limits) {
  const auto direct = make_field(annihilator, limits);
  if (direct.ok) {
    if (auto comp = attempt_embedded_field(direct.value, emb1, emb2, first, second, c, limits))
      return comp;
  }
  const ZPoly primitive = detail::z_from_rational(annihilator);
  if (primitive.empty()) return std::nullopt;
  detail::WorkGuard guard{limits};
  const auto facs = detail::factor_squarefree_int(primitive, limits, &guard);
  if (!facs) return std::nullopt;
  std::vector<ZPoly> ordered = *facs;
  std::sort(ordered.begin(), ordered.end(), [](const ZPoly& x, const ZPoly& y) {
    if (x.size() != y.size()) return x.size() < y.size();
    return x < y;
  });
  for (const ZPoly& factor : ordered) {
    QPoly factor_q = detail::qpoly_from_integer(factor);
    detail::trim(factor_q);
    if (factor_q.size() < 2) continue;
    const auto field = make_field(factor_q, limits);
    if (!field.ok) continue;
    QPoly emb1_red = detail::p_rem(emb1, field.value.modulus());
    QPoly emb2_red = detail::p_rem(emb2, field.value.modulus());
    detail::trim(emb1_red);
    detail::trim(emb2_red);
    if (auto comp = attempt_embedded_field(field.value, emb1_red, emb2_red, first, second, c, limits))
      return comp;
  }
  return std::nullopt;
}

bool embedded_field_valid(const EmbeddedField& ef) {
  if (!ef.field.valid() || !ef.root.valid()) return false;
  if (ef.root.minpoly() != ef.field.modulus()) return false;
  if (ef.root.interval().lower() > ef.root.interval().upper()) return false;
  if (ef.root.has_complex_box() &&
      (ef.root.re_interval().lower() > ef.root.re_interval().upper() ||
       ef.root.im_interval().lower() > ef.root.im_interval().upper()))
    return false;
  return true;
}

bool embedded_is_rational(const EmbeddedField& ef, Rational& value) {
  if (ef.field.degree() != 1 || !ef.root.point_exact()) return false;
  value = ef.root.interval().lower();
  return detail::p_eval(ef.field.modulus(), value).is_zero();
}

std::optional<QPoly> element_as_polynomial_in(const Element& x, const Element& y) {
  if (!x.field().valid() || x.field().modulus() != y.field().modulus()) return std::nullopt;
  const std::uint32_t deg = x.field().degree();
  if (deg == 0) return std::nullopt;
  std::vector<Element> powers;
  const auto one_res = one(x.field());
  if (!one_res.ok) return std::nullopt;
  powers.push_back(one_res.value);
  for (std::uint32_t i = 1; i < deg; ++i) {
    const auto next = mul(powers.back(), y);
    if (!next.ok) return std::nullopt;
    powers.push_back(next.value);
  }
  std::vector<std::vector<Rational>> mat(deg, std::vector<Rational>(deg, Rational{}));
  for (std::uint32_t row = 0; row < deg; ++row)
    for (std::uint32_t col = 0; col < deg; ++col)
      if (row < powers[col].coefficients().size()) mat[row][col] = powers[col].coefficients()[row];
  std::vector<Rational> rhs(deg, Rational{});
  for (std::uint32_t row = 0; row < deg && row < x.coefficients().size(); ++row)
    rhs[row] = x.coefficients()[row];
  const auto sol = solve_linear_system(std::move(mat), std::move(rhs));
  if (!sol) return std::nullopt;
  QPoly p = *sol;
  detail::trim(p);
  const auto check = eval(p, y);
  if (!check.ok || check.value.coefficients() != x.coefficients()) return std::nullopt;
  return p;
}

std::optional<Number> reconstruct_source_root(const Element& image, const Number& target_root,
                                              const QPoly& source_modulus, const Limits& limits) {
  Number cur = target_root;
  if (!cur.has_complex_box()) {
    static const std::uint32_t bits_list[] = {0, 4, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512, 768, 1024};
    for (const std::uint32_t bits : bits_list) {
      if (bits != 0) {
        const auto ref = isolate_real(cur, bits, limits);
        if (!ref.ok) return std::nullopt;
        cur.interval_ = ref.value;
        cur.point_exact_ = ref.value.is_point();
      }
      const auto ev = eval_real_interval(image.coefficients(), cur.interval());
      const auto r = root_in_interval(source_modulus, ev.lower(), ev.upper(), limits);
      if (r.ok) return r.value;
    }
    return std::nullopt;
  }
  for (std::uint32_t iter = 0; iter < 80; ++iter) {
    const CInterval ev = eval_complex_interval(image.coefficients(), cur.re_interval(), cur.im_interval());
    const auto r = root_in_box(source_modulus, ev.re, ev.im, limits);
    if (r.ok) return r.value;
    const auto refined = refine_complex_box_once(cur, limits);
    if (!refined) return std::nullopt;
    cur = *refined;
  }
  return std::nullopt;
}

MatchStatus verify_element_matches_number(const Element& e, const Number& target_root,
                                          const Number& num, const Limits& limits) {
  Number cur = target_root;
  if (!cur.has_complex_box()) {
    static const std::uint32_t bits_list[] = {0, 4, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512, 768, 1024};
    for (const std::uint32_t bits : bits_list) {
      if (bits != 0) {
        const auto ref = isolate_real(cur, bits, limits);
        if (!ref.ok) return MatchStatus::Undecided;
        cur.interval_ = ref.value;
        cur.point_exact_ = ref.value.is_point();
      }
      const MatchStatus s =
          status_real_eval(eval_real_interval(e.coefficients(), cur.interval()), num, limits);
      if (s != MatchStatus::Undecided) return s;
    }
    return MatchStatus::Undecided;
  }
  for (std::uint32_t iter = 0; iter < 80; ++iter) {
    const CInterval ev = eval_complex_interval(e.coefficients(), cur.re_interval(), cur.im_interval());
    const MatchStatus s = status_complex_eval(ev, num, limits);
    if (s != MatchStatus::Undecided) return s;
    const auto refined = refine_complex_box_once(cur, limits);
    if (!refined) return MatchStatus::Undecided;
    cur = *refined;
  }
  return MatchStatus::Undecided;
}

Result<Number> canonicalize_embedded_element(const Element& e, const Number& num,
                                             const Limits& limits) {
  const auto rat = as_rational(e);
  if (!rat.ok) return err_from<Number>(rat);
  if (rat.value) return Result<Number>::make_ok(from_rational_number(*rat.value));
  const auto mp = minpoly(e);
  if (!mp.ok) return err_from<Number>(mp);
  if (num.has_complex_box()) {
    const auto r = root_in_box(mp.value, num.re_interval(), num.im_interval(), limits);
    if (r.ok) return r;
    const auto all = roots_complex(mp.value, limits);
    if (all.ok) {
      for (const Number& cand : all.value) {
        if (!iv_disjoint(cand.re_interval(), num.re_interval()) &&
            !iv_disjoint(cand.im_interval(), num.im_interval()))
          return Result<Number>::make_ok(cand);
      }
    }
    return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                    "embed: cannot canonicalize complex element");
  }
  const auto r = root_in_interval(mp.value, num.interval().lower(), num.interval().upper(), limits);
  if (r.ok) return r;
  const auto all = roots_real(mp.value, limits);
  if (all.ok) {
    for (const RealRoot& rr : all.value) {
      if (rr.number.interval().lower() < num.interval().upper() &&
          num.interval().lower() < rr.number.interval().upper())
        return Result<Number>::make_ok(rr.number);
    }
  }
  return Result<Number>::make_err(ErrorCode::BudgetExceeded, "embed: cannot canonicalize element");
}

}  // namespace

Result<EmbeddedCompositum> compose_embedded(const EmbeddedField& first,
                                            const EmbeddedField& second, const Limits& limits) {
  if (!embedded_field_valid(first) || !embedded_field_valid(second))
    return Result<EmbeddedCompositum>::make_err(ErrorCode::InvalidPolynomial,
                                                "compose_embedded: invalid embedded field");
  const std::uint32_t d1 = first.field.degree();
  const std::uint32_t d2 = second.field.degree();
  if (d1 > limits.max_degree || d2 > limits.max_degree)
    return Result<EmbeddedCompositum>::make_err(ErrorCode::BudgetExceeded,
                                                "compose_embedded: operand degree over limit");
  if (first.field.modulus() == second.field.modulus()) {
    const auto same = equal(first.root, second.root);
    if (same.ok && same.value == Truth::True) {
      const auto gen = generator(first.field);
      if (!gen.ok) return err_from<EmbeddedCompositum>(gen);
      EmbeddedCompositum out;
      out.target.field = first.field;
      out.target.root = first.root;
      out.image_first = gen.value;
      out.image_second = gen.value;
      return Result<EmbeddedCompositum>::make_ok(std::move(out));
    }
  }
  Rational rational_value;
  if (embedded_is_rational(first, rational_value)) {
    const auto gen = generator(second.field);
    if (!gen.ok) return err_from<EmbeddedCompositum>(gen);
    const auto img = from_rational(second.field, rational_value);
    if (!img.ok) return err_from<EmbeddedCompositum>(img);
    EmbeddedCompositum out;
    out.target.field = second.field;
    out.target.root = second.root;
    out.image_first = img.value;
    out.image_second = gen.value;
    return Result<EmbeddedCompositum>::make_ok(std::move(out));
  }
  if (embedded_is_rational(second, rational_value)) {
    const auto gen = generator(first.field);
    if (!gen.ok) return err_from<EmbeddedCompositum>(gen);
    const auto img = from_rational(first.field, rational_value);
    if (!img.ok) return err_from<EmbeddedCompositum>(img);
    EmbeddedCompositum out;
    out.target.field = first.field;
    out.target.root = first.root;
    out.image_first = gen.value;
    out.image_second = img.value;
    return Result<EmbeddedCompositum>::make_ok(std::move(out));
  }
  const auto gen_a = generator(first.field);
  const auto gen_b = generator(second.field);
  if (!gen_a.ok) return err_from<EmbeddedCompositum>(gen_a);
  if (!gen_b.ok) return err_from<EmbeddedCompositum>(gen_b);
  TensorContext ctx;
  ctx.d1 = d1;
  ctx.d2 = d2;
  ctx.m1 = first.field.modulus();
  ctx.m2 = second.field.modulus();
  const Tensor alpha = tensor_from_x(ctx, gen_a.value.coefficients());
  const Tensor beta = tensor_from_y(ctx, gen_b.value.coefficients());
  const std::size_t dim = ctx.dim();
  const std::uint64_t c_max = static_cast<std::uint64_t>(d1) * d2 + 2;
  std::vector<long long> cs;
  for (std::uint64_t k = 1; k <= c_max; ++k) {
    cs.push_back(static_cast<long long>(k));
    cs.push_back(-static_cast<long long>(k));
  }
  std::uint64_t work = 0;
  for (const long long c_val : cs) {
    const Tensor theta = tensor_add(alpha, tensor_scale(beta, Rational{c_val}));
    if (!tensor_bits_ok(theta, limits))
      return Result<EmbeddedCompositum>::make_err(ErrorCode::BudgetExceeded,
                                                  "compose_embedded: coefficient bits over limit");
    std::vector<Tensor> powers;
    powers.push_back(tensor_one(ctx));
    powers.push_back(theta);
    bool found = false;
    QPoly annihilator;
    std::size_t dep_degree = 0;
    for (std::size_t d = 1; d <= dim; ++d) {
      if (d > 1) {
        ++work;
        if (work > limits.max_work)
          return Result<EmbeddedCompositum>::make_err(ErrorCode::BudgetExceeded,
                                                      "compose_embedded: work budget exceeded");
        Tensor next = tensor_mul(powers.back(), theta, ctx);
        if (!tensor_bits_ok(next, limits))
          return Result<EmbeddedCompositum>::make_err(ErrorCode::BudgetExceeded,
                                                      "compose_embedded: coefficient bits over limit");
        powers.push_back(std::move(next));
      }
      std::vector<Rational> rhs(dim);
      for (std::size_t row = 0; row < dim; ++row) rhs[row] = detail::r_neg(powers[d][row]);
      auto mat = std::vector<std::vector<Rational>>(dim, std::vector<Rational>(d, Rational{}));
      for (std::size_t row = 0; row < dim; ++row)
        for (std::size_t j = 0; j < d; ++j) mat[row][j] = powers[j][row];
      const auto sol = solve_linear_system(std::move(mat), std::move(rhs));
      if (!sol) continue;
      annihilator = *sol;
      annihilator.push_back(Rational{1});
      detail::trim(annihilator);
      if (annihilator.size() != d + 1 || annihilator.back() != Rational{1})
        return Result<EmbeddedCompositum>::make_err(ErrorCode::InternalInvariant,
                                                    "compose_embedded: bad dependence");
      dep_degree = d;
      found = true;
      break;
    }
    if (!found)
      return Result<EmbeddedCompositum>::make_err(ErrorCode::InternalInvariant,
                                                  "compose_embedded: no dependence by degree dim");
    const auto emb1_opt = solve_in_powers(powers, dep_degree, alpha);
    const auto emb2_opt = solve_in_powers(powers, dep_degree, beta);
    if (!emb1_opt || !emb2_opt) continue;
    QPoly emb1 = *emb1_opt;
    QPoly emb2 = *emb2_opt;
    detail::trim(emb1);
    detail::trim(emb2);
    if (tensor_eval(emb1, theta, ctx) != alpha || tensor_eval(emb2, theta, ctx) != beta) continue;
    if (auto comp = try_build_embedded(annihilator, emb1, emb2, first, second, c_val, limits))
      return Result<EmbeddedCompositum>::make_ok(std::move(*comp));
  }
  return Result<EmbeddedCompositum>::make_err(
      ErrorCode::BudgetExceeded,
      "compose_embedded: no uniquely certified embedding found within search bound");
}

Result<Number> embed(const Number& num, const EmbeddedCompositum& comp, InputSide side) {
  const Limits limits{};
  if (!comp.target.field.valid() || !num.valid() || !comp.target.root.valid())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "embed: invalid compositum/number");
  const Element& image = side == InputSide::First ? comp.image_first : comp.image_second;
  if (!image.field().valid() || image.field().modulus() != comp.target.field.modulus())
    return Result<Number>::make_err(ErrorCode::InvalidPolynomial, "embed: image field mismatch");
  if (num.minpoly().size() == 2 && num.point_exact())
    return Result<Number>::make_ok(from_rational_number(num.interval().lower()));
  const auto source_mp = minpoly(image);
  if (!source_mp.ok) return err_from<Number>(source_mp);
  Element e;
  if (num.minpoly() == source_mp.value) {
    const auto ev = eval(num.coefficients(), image);
    if (!ev.ok) return err_from<Number>(ev);
    e = ev.value;
  } else {
    const auto src_root = reconstruct_source_root(image, comp.target.root, source_mp.value, limits);
    if (!src_root)
      return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                      "embed: cannot reconstruct source root");
    const auto src_field = make_field(source_mp.value, limits);
    if (!src_field.ok) return err_from<Number>(src_field);
    EmbeddedField src_ef;
    src_ef.field = src_field.value;
    src_ef.root = *src_root;
    const auto num_field = make_field(num.minpoly(), limits);
    if (!num_field.ok) return err_from<Number>(num_field);
    EmbeddedField num_ef;
    num_ef.field = num_field.value;
    num_ef.root = num;
    const auto mid = compose_embedded(num_ef, src_ef, limits);
    if (!mid.ok) return err_from<Number>(mid);
    const auto p_opt = element_as_polynomial_in(mid.value.image_first, mid.value.image_second);
    if (!p_opt)
      return Result<Number>::make_err(ErrorCode::DomainMismatch,
                                      "embed: number is not in the source field");
    const auto ev = eval(*p_opt, image);
    if (!ev.ok) return err_from<Number>(ev);
    e = ev.value;
  }
  switch (verify_element_matches_number(e, comp.target.root, num, limits)) {
    case MatchStatus::Accept:
      break;
    case MatchStatus::Reject:
      return Result<Number>::make_err(ErrorCode::DomainMismatch,
                                      "embed: number embedding does not match the image");
    case MatchStatus::Undecided:
      return Result<Number>::make_err(ErrorCode::BudgetExceeded,
                                      "embed: cannot certify the embedding");
  }
  return canonicalize_embedded_element(e, num, limits);
}


}  // namespace symmath::algebraic
