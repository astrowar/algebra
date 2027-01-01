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

}  // namespace symmath::algebraic
