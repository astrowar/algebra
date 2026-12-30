// Decisao de nao-elementaridade (C-G02): helpers ne_* + decide_integral_elementarity.
// Extraido de src/calculus/integrate.cpp — bloco auto-contido: usa apenas
// integrate.hpp, ast_args, poly_canon, rat_detail, expand e failure_detail.
#include "symmath/calculus/integrate.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/rational_value.hpp"

#include <vector>

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"

namespace symmath {

// --- [C-G02 residual] Decisão de não-elementaridade em classe estreita -------------------
// Fatia contida, NÃO algoritmo Risch completo. Polinômios são vetores de
// coeficientes racionais em grau crescente, lidos da forma expandida; o
// sistema de Liouville S' + P' S = R (resp. o par S sin(P) + T cos(P))
// é resolvido exatamente em Q por rat_gauss_solve. Completeness do teste
// polinomial: um S racional com polo teria polo de ordem maior em S'+P'S
// (P polinomial não cancela), logo R polinomial força S polinomial; para
// sin/cos, a forma exponencial e^{±iP} reduz ao mesmo argumento sobre Q(i).
// Sem solução e deg(P) >= 2 => ProvenNonElementary; com solução =>
// HasElementaryForm. Coeficientes racionais A/D usam S=U/D (limpeza D^2),
// e erf(P) com coeficiente racional usa a antiderivada racional Q de R
// (U/D com U'D - U D' = A D) na redução por partes a exp(-P^2); Q
// logarítmica (ex.: R=1/x) fica NotInClass. Argumentos não-polinomiais
// (exp de função racional, erf de não-polinômio) e mais de dois fatores
// transcendentais ficam NotInClass.
namespace {

using NePoly = std::vector<Rational>;  // coeficientes em grau crescente
constexpr int kNeMaxDegree = 16;

NePoly ne_trim(NePoly poly) {
  while (poly.size() > 1 && poly.back().is_zero()) poly.pop_back();
  if (poly.empty()) poly = NePoly{Rational(0)};
  return poly;
}
bool ne_is_zero(const NePoly& poly) {
  for (const Rational& c : poly)
    if (!c.is_zero()) return false;
  return true;
}
int ne_degree(const NePoly& poly) {
  int d = -1;
  for (std::size_t i = 0; i < poly.size(); ++i)
    if (!poly[i].is_zero()) d = static_cast<int>(i);
  return d;
}
NePoly ne_add(const NePoly& a, const NePoly& b) {
  NePoly out(std::max(a.size(), b.size()), Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = canon_rat_add(out[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) out[i] = canon_rat_add(out[i], b[i]);
  return ne_trim(out);
}
NePoly ne_mul(const NePoly& a, const NePoly& b) {
  if (ne_is_zero(a) || ne_is_zero(b)) return NePoly{Rational(0)};
  NePoly out(a.size() + b.size() - 1, Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(a[i], b[j]));
  return ne_trim(out);
}
NePoly ne_deriv(const NePoly& a) {
  if (a.size() <= 1) return NePoly{Rational(0)};
  NePoly out(a.size() - 1, Rational(0));
  for (std::size_t i = 1; i < a.size(); ++i)
    out[i - 1] = canon_rat_mul(Rational(static_cast<long long>(i)), a[i]);
  return ne_trim(out);
}
// Lê `expr` como polinômio univariado em `variable` com coeficientes em Q.
std::optional<NePoly> ne_read_poly(const Expression& expr, const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    return NePoly{*literal};
  }
  if (expr_equal(expr, variable)) {
    return NePoly{Rational(0), Rational(1)};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    NePoly acc{Rational(0)};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_poly(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc = ne_add(acc, *part);
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    NePoly acc{Rational(1)};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_poly(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc = ne_mul(acc, *part);
      if (ne_degree(acc) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n < 0 || n > kNeMaxDegree) return std::nullopt;
    const auto base = ne_read_poly(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    NePoly acc{Rational(1)};
    for (long long i = 0; i < n; ++i) acc = ne_mul(acc, *base);
    return acc;
  }
  return std::nullopt;
}
std::optional<NePoly> ne_poly_of(const Expression& expr, const Expression& variable) {
  return ne_read_poly(expand(expr), variable);
}

// Sistema de Liouville para R * exp(P): S' + P' * S = R, deg(S) <= deg(R).
enum class NeSolve { Consistent, Inconsistent, Undecided };
NeSolve ne_solve_exp(const NePoly& r, const NePoly& p) {
  if (ne_is_zero(r)) return NeSolve::Consistent;  // S = 0
  const int d = ne_degree(r);
  const int max_deg = std::max(d, (ne_degree(p) - 1) + d);
  const NePoly pd = ne_deriv(p);
  detail::RatGrid matrix(static_cast<std::size_t>(max_deg + 1),
                         detail::RatVec(static_cast<std::size_t>(d + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_deg + 1), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    if (k <= d) rhs[static_cast<std::size_t>(k)] = r[static_cast<std::size_t>(k)];
    // S': coeficiente k vem de (k+1) * s_{k+1}.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    // P' * S: coeficiente k = sum_i pd[i] * s_{k-i}.
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)], pd[static_cast<std::size_t>(i)]);
    }
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// Sistema pareado para R * sin(P) / R * cos(P):
//   S' + P' T = target_sin,   T' - P' S = target_cos.
NeSolve ne_solve_trig(const NePoly& r, const NePoly& p, bool want_sin) {
  if (ne_is_zero(r)) return NeSolve::Consistent;
  const int d = ne_degree(r);
  const int max_deg = std::max(d, (ne_degree(p) - 1) + d);
  const NePoly pd = ne_deriv(p);
  const std::size_t cols = static_cast<std::size_t>(2 * (d + 1));
  // Duas equações por grau k: linha 2k (sen) e linha 2k+1 (cos).
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_deg + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_deg + 1)), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    const Rational target = (k <= d) ? r[static_cast<std::size_t>(k)] : Rational(0);
    // Equação sen (linha 2k): S' + P' T = target_sin.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>(k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>(k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>((d + 1) + j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(2 * k)][static_cast<std::size_t>((d + 1) + j)],
                        pd[static_cast<std::size_t>(i)]);
    }
    if (want_sin) rhs[static_cast<std::size_t>(2 * k)] = target;
    // Equação cos (linha 2k+1): T' - P' S = target_cos.
    if (k + 1 <= d) matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>((d + 1) + k + 1)] =
        canon_rat_add(matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>((d + 1) + k + 1)],
                      Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j < 0 || j > d) continue;
      matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>(j)] =
          canon_rat_add(matrix[static_cast<std::size_t>(2 * k + 1)][static_cast<std::size_t>(j)],
                        canon_rat_neg(pd[static_cast<std::size_t>(i)]));
    }
    if (!want_sin) rhs[static_cast<std::size_t>(2 * k + 1)] = target;
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// --- [C-G02 rational/product] Coeficiente racional R = A/D e produtos exp*trig ---
// Para R racional, a ansatz de Liouville usa S (e T) com o MESMO denominador D:
// S = U/D, T = V/D, U/V polinomios. Completeness: um polo de S de ordem m>0
// forca, em S'+P'S = R (resp. no sistema pareado, pelo segundo argumento de
// ordem de polo), um polo de R de ordem >= m+1; logo o denominador reduzido
// de S divide D (e, para deg(P)>=2, o grau de U fica <= deg(A)). Multiplicar
// a equacao por D^2 torna o sistema polinomial em U,V:
//   U'D - U D' + P' U D = A D        (exp)
//   U'D - U D' + P' U D - Q' V D = (A D se sin)   (exp*trig, linha sen)
//   Q' U D + V'D - V D' + P' V D = (A D se cos)   (exp*trig, linha cos)
// Sem solucao e deg(P)>=2 (resp. max(deg P, deg Q)>=2, via exp(P+-iQ)) =>
// ProvenNonElementary; deg menor fica Undecided, como nos solvers polinomiais.
Rational ne_coeff(const NePoly& poly, int index) {
  if (index < 0 || static_cast<std::size_t>(index) >= poly.size()) return Rational(0);
  return poly[static_cast<std::size_t>(index)];
}
NePoly ne_pow_poly(const NePoly& base, long long n) {
  NePoly acc{Rational(1)};
  for (long long i = 0; i < n; ++i) acc = ne_mul(acc, base);
  return acc;
}
void ne_add_entry(detail::RatGrid& matrix, std::size_t row, std::size_t col, const Rational& value) {
  if (!value.is_zero())
    matrix[row][col] = canon_rat_add(matrix[row][col], value);
}
// Termo U' * poly na linha k (colunas base..base+dU).
void ne_add_deriv_times_poly(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                             const NePoly& poly, int k, const Rational& sign) {
  for (int col = 1; col <= dU; ++col) {
    const Rational term = canon_rat_mul(Rational(static_cast<long long>(col)),
                                        ne_coeff(poly, k - (col - 1)));
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, term));
  }
}
// Termo U * poly' na linha k.
void ne_add_times_deriv(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                        const NePoly& poly, int k, const Rational& sign) {
  for (int col = 0; col <= dU; ++col) {
    const int j = k - col;
    const Rational term = canon_rat_mul(Rational(static_cast<long long>(j + 1)),
                                        ne_coeff(poly, j + 1));
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, term));
  }
}
// Termo A * U * B na linha k.
void ne_add_times_two_polys(detail::RatGrid& matrix, std::size_t row, int dU, int base,
                            const NePoly& a, const NePoly& b, int k, const Rational& sign) {
  for (int col = 0; col <= dU; ++col) {
    Rational sum(Rational(0));
    for (int i = 0; i <= ne_degree(a) && i <= k - col; ++i) {
      const Rational prod = canon_rat_mul(ne_coeff(a, i), ne_coeff(b, k - col - i));
      sum = canon_rat_add(sum, prod);
    }
    ne_add_entry(matrix, row, static_cast<std::size_t>(base + col), canon_rat_mul(sign, sum));
  }
}
struct NeRat {
  NePoly num{Rational(0)};
  NePoly den{Rational(1)};
};
std::optional<NeRat> ne_read_rational(const Expression& expr, const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    return NeRat{NePoly{*literal}, NePoly{Rational(1)}};
  }
  if (expr_equal(expr, variable)) {
    return NeRat{NePoly{Rational(0), Rational(1)}, NePoly{Rational(1)}};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    NeRat acc{NePoly{Rational(0)}, NePoly{Rational(1)}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_rational(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc.num = ne_add(ne_mul(acc.num, part->den), ne_mul(part->num, acc.den));
      acc.den = ne_mul(acc.den, part->den);
      if (ne_degree(acc.num) > kNeMaxDegree || ne_degree(acc.den) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    NeRat acc{NePoly{Rational(1)}, NePoly{Rational(1)}};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_read_rational(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      acc.num = ne_mul(acc.num, part->num);
      acc.den = ne_mul(acc.den, part->den);
      if (ne_degree(acc.num) > kNeMaxDegree || ne_degree(acc.den) > kNeMaxDegree) return std::nullopt;
    }
    return acc;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long()) return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n == 0) {
      return NeRat{NePoly{Rational(1)}, NePoly{Rational(1)}};
    }
    if (n < -kNeMaxDegree || n > kNeMaxDegree) return std::nullopt;
    const auto base = ne_read_rational(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    if (n > 0) {
      return NeRat{ne_pow_poly(base->num, n), ne_pow_poly(base->den, n)};
    }
    return NeRat{ne_pow_poly(base->den, -n), ne_pow_poly(base->num, -n)};
  }
  return std::nullopt;
}
std::optional<NeRat> ne_rational_of(const Expression& expr, const Expression& variable) {
  if (const auto expanded = ne_read_rational(expand(expr), variable)) return expanded;
  return ne_read_rational(expr, variable);
}
int ne_rational_max_k(const NePoly& rhs_poly, int dU, const NePoly& den,
                      const std::vector<NePoly>& derivs) {
  int max_k = ne_degree(rhs_poly);
  if (dU > 0) max_k = std::max(max_k, (dU - 1) + ne_degree(den));
  if (ne_degree(den) > 0) max_k = std::max(max_k, dU + ne_degree(den) - 1);
  for (const NePoly& d : derivs)
    if (!ne_is_zero(d)) max_k = std::max(max_k, ne_degree(d) + dU + ne_degree(den));
  return max_k;
}
NeSolve ne_solve_exp_rational(const NeRat& r, const NePoly& p) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1) return NeSolve::Undecided;  // exp(constante): S' = R, grau de U = deg(A)+1
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, pd, r.den, k, Rational(1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
// Antiderivada racional de R = A/D, quando existe: busca Q = U/D com
// deg(U) <= deg(A)+1 (o grau de Q em infinito e <= deg(A)-deg(D)+1, logo
// U = Q*D tem esse teto; se Q racional existe, U e polinomial com D o
// denominador dado). Equacao: U'*D - U*D' = A*D. Consistente => Q e
// antiderivada genuina de R (a equacao e a definicao de Q'); inconsistente
// => nenhuma antiderivada racional (a ansatz e completa p/ D dado), logo
// a reducao por partes de erf(P) com coeficiente racional deixa log.
struct NeAntiderivativeOutcome {
  NeSolve solve = NeSolve::Undecided;
  NeRat q;   // só preenchida quando solve == Consistent
};
NeAntiderivativeOutcome ne_rational_antiderivative(const NeRat& r) {
  if (ne_is_zero(r.num))
    return NeAntiderivativeOutcome{NeSolve::Consistent,
                                  NeRat{NePoly{Rational(0)}, NePoly{Rational(1)}}};
  const int dU = ne_degree(r.num) + 1;
  if (dU > kNeMaxDegree) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = std::max(ne_degree(rhs_poly), (dU - 1) + ne_degree(r.den));
  if (max_k > 64) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, static_cast<std::size_t>(k), dU, 0, r.den, k, Rational(-1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  if (!solved.consistent) return NeAntiderivativeOutcome{NeSolve::Inconsistent, NeRat{}};
  if (solved.particular.size() != static_cast<std::size_t>(dU + 1))
    return NeAntiderivativeOutcome{NeSolve::Undecided, NeRat{}};
  return NeAntiderivativeOutcome{NeSolve::Consistent, NeRat{solved.particular, r.den}};
}

NeSolve ne_solve_trig_rational(const NeRat& r, const NePoly& p, bool want_sin) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1) return NeSolve::Undecided;
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  const std::size_t cols = static_cast<std::size_t>(2 * (dU + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_k + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_k + 1)), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    ne_add_deriv_times_poly(matrix, sin_row, dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, sin_row, dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, sin_row, dU, 0, pd, r.den, k, Rational(1));
    if (want_sin) rhs[sin_row] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, cos_row, dU, dU + 1, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, cos_row, dU, dU + 1, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, cos_row, dU, dU + 1, pd, r.den, k, Rational(1));
    if (!want_sin) rhs[cos_row] = ne_coeff(rhs_poly, k);
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
// Paired polynomial system for R*exp(P)*sin(Q) / R*exp(P)*cos(Q):
//   S' + P' S - Q' T = target_sin,   Q' S + T' + P' T = target_cos.
NeSolve ne_solve_exp_trig(const NePoly& r, const NePoly& p, const NePoly& q, bool want_sin) {
  if (ne_is_zero(r)) return NeSolve::Consistent;
  const int d = ne_degree(r);
  const NePoly pd = ne_deriv(p);
  const NePoly qd = ne_deriv(q);
  const int max_deg = std::max(d, std::max(ne_degree(pd) + d, ne_degree(qd) + d));
  const std::size_t cols = static_cast<std::size_t>(2 * (d + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_deg + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_deg + 1)), Rational(0));
  for (int k = 0; k <= max_deg; ++k) {
    const Rational target = (k <= d) ? r[static_cast<std::size_t>(k)] : Rational(0);
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    if (k + 1 <= d) ne_add_entry(matrix, sin_row, static_cast<std::size_t>(k + 1),
                                 Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d) ne_add_entry(matrix, sin_row, static_cast<std::size_t>(j), pd[static_cast<std::size_t>(i)]);
    }
    for (int i = 0; i <= ne_degree(qd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d)
        ne_add_entry(matrix, sin_row, static_cast<std::size_t>((d + 1) + j), canon_rat_neg(qd[static_cast<std::size_t>(i)]));
    }
    if (want_sin) rhs[sin_row] = target;
    for (int i = 0; i <= ne_degree(qd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d) ne_add_entry(matrix, cos_row, static_cast<std::size_t>(j), qd[static_cast<std::size_t>(i)]);
    }
    if (k + 1 <= d) ne_add_entry(matrix, cos_row, static_cast<std::size_t>((d + 1) + k + 1),
                                 Rational(static_cast<long long>(k + 1)));
    for (int i = 0; i <= ne_degree(pd) && i <= k; ++i) {
      const int j = k - i;
      if (j >= 0 && j <= d)
        ne_add_entry(matrix, cos_row, static_cast<std::size_t>((d + 1) + j), pd[static_cast<std::size_t>(i)]);
    }
    if (!want_sin) rhs[cos_row] = target;
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}
NeSolve ne_solve_exp_trig_rational(const NeRat& r, const NePoly& p, const NePoly& q, bool want_sin) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_degree(p) < 1 && ne_degree(q) < 1) return NeSolve::Undecided;
  const int dU = ne_degree(r.num);
  const NePoly pd = ne_deriv(p);
  const NePoly qd = ne_deriv(q);
  const NePoly rhs_poly = ne_mul(r.num, r.den);
  const int max_k = ne_rational_max_k(rhs_poly, dU, r.den, {pd, qd});
  if (max_k > 64 || dU > kNeMaxDegree) return NeSolve::Undecided;
  const std::size_t cols = static_cast<std::size_t>(2 * (dU + 1));
  detail::RatGrid matrix(static_cast<std::size_t>(2 * (max_k + 1)), detail::RatVec(cols, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(2 * (max_k + 1)), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    const std::size_t sin_row = static_cast<std::size_t>(2 * k);
    const std::size_t cos_row = static_cast<std::size_t>(2 * k + 1);
    ne_add_deriv_times_poly(matrix, sin_row, dU, 0, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, sin_row, dU, 0, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, sin_row, dU, 0, pd, r.den, k, Rational(1));
    ne_add_times_two_polys(matrix, sin_row, dU, dU + 1, qd, r.den, k, Rational(-1));
    if (want_sin) rhs[sin_row] = ne_coeff(rhs_poly, k);
    ne_add_times_two_polys(matrix, cos_row, dU, 0, qd, r.den, k, Rational(1));
    ne_add_deriv_times_poly(matrix, cos_row, dU, dU + 1, r.den, k, Rational(1));
    ne_add_times_deriv(matrix, cos_row, dU, dU + 1, r.den, k, Rational(-1));
    ne_add_times_two_polys(matrix, cos_row, dU, dU + 1, pd, r.den, k, Rational(1));
    if (!want_sin) rhs[cos_row] = ne_coeff(rhs_poly, k);
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

NePoly ne_neg_poly(const NePoly& poly) {
  NePoly out = poly;
  for (Rational& c : out) c = canon_rat_neg(c);
  return out;
}
NePoly ne_sub_poly(const NePoly& a, const NePoly& b) { return ne_add(a, ne_neg_poly(b)); }

// [C-G02 rational-P] exp(P) com P RACIONAL (nao polinomial): S' + P' S = R,
// P = Ap/Dp, R = A/D, ansatz S = U/D. Completeness (polos): se alpha tem
// polo de ordem r>=1 em P e de ordem s em R, um polo de S de ordem m>=1
// da polo de ordem m+r+1 em P'S, dominante sobre m+1 em S' e sobre s em
// R; logo m+r+1 <= s (e, se alpha nao e polo de P, m+1 <= s). Em ambos
// os casos m <= s-1, logo o denominador reduzido de S divide D. Grau de
// U: com delta = deg(U)-deg(D), delta <= deg(A)-deg(D) se deg(P')>=0 e
// delta <= max(deg(A)-deg(D)+1, 0) se deg(P')<=-2 (o termo x^-1 de P'
// seria resíduo, impossivel para uma derivada racional); logo
// deg(U) <= max(deg(A)+1, deg(D)) e o sistema e completo quando P' != 0.
// Multiplicando por D^2*Dp^2:
//   U'*(D*Dp^2) - U*(D'*Dp^2) + U*((Ap'*Dp - Ap*Dp')*D) = A*D*Dp^2.
// Inconsistente => nenhuma S racional existe => ProvenNonElementary
// (sem limiar de grau); consistente => HasElementaryForm.
NeSolve ne_solve_exp_rational_p(const NeRat& r, const NeRat& p) {
  if (ne_is_zero(r.num)) return NeSolve::Consistent;
  if (ne_is_zero(p.den)) return NeSolve::Undecided;
  const NePoly pd_num =
      ne_sub_poly(ne_mul(ne_deriv(p.num), p.den), ne_mul(p.num, ne_deriv(p.den)));
  if (ne_is_zero(pd_num)) return NeSolve::Undecided;  // P constante: P' = 0
  const int dU = std::max(ne_degree(r.num) + 1, ne_degree(r.den));
  if (dU > kNeMaxDegree) return NeSolve::Undecided;
  const NePoly dp2 = ne_pow_poly(p.den, 2);
  const NePoly term1 = ne_mul(r.den, dp2);
  const NePoly rhs_poly = ne_mul(ne_mul(r.num, r.den), dp2);
  int max_k = ne_degree(rhs_poly);
  if (dU > 0) max_k = std::max(max_k, (dU - 1) + ne_degree(term1));
  max_k = std::max(max_k, dU + ne_degree(ne_mul(dp2, ne_deriv(r.den))));
  max_k = std::max(max_k, dU + ne_degree(ne_mul(pd_num, r.den)));
  if (max_k > 64) return NeSolve::Undecided;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(static_cast<std::size_t>(dU + 1), Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    ne_add_deriv_times_poly(matrix, static_cast<std::size_t>(k), dU, 0, term1, k, Rational(1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, dp2, ne_deriv(r.den), k,
                           Rational(-1));
    ne_add_times_two_polys(matrix, static_cast<std::size_t>(k), dU, 0, pd_num, r.den, k,
                           Rational(1));
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeSolve::Undecided;
  return solved.consistent ? NeSolve::Consistent : NeSolve::Inconsistent;
}

// [C-G02 >2 fatores] Reducao de produtos de trig por soma de produtos:
//   sin A sin B = (cos(A-B) - cos(A+B))/2, cos A cos B = (cos(A+B) + cos(A-B))/2,
//   sin A cos B = (sin(A+B) + sin(A-B))/2, cos A sin B = (sin(A+B) + sin(B-A))/2.
// Cada par e reduzido por vez; o caso de >2 fatores se decide iterando o
// sistema pareado de 2 fatores em cada somando final (<=1 fator trig).
// Coeficientes 1/2 nao afetam consistência do sistema linear. sin(0)
// descarta o somando; cos(0)=1 o deixa sem fator trig. Somandos
// duplicados sao fundidos: os expoentes exp(P +/- iQ) finais sao
// distintos, e por Liouville para expoentes distintos um somando sem
// forma elementar (deg>=2, inconsistente) torna a soma sem forma.
struct NeTrigFactor {
  bool is_sin = false;
  NePoly arg{Rational(0)};
};
struct NeTrigSummand {
  std::vector<NeTrigFactor> factors;
};
bool ne_poly_equal(const NePoly& a, const NePoly& b) {
  if (a.size() != b.size()) return false;
  for (std::size_t i = 0; i < a.size(); ++i)
    if (a[i] != b[i]) return false;
  return true;
}
struct NePairTerm {
  bool drop = false;
  bool has_factor = false;
  NeTrigFactor factor;
};
NePairTerm ne_pair_term(bool is_sin, const NePoly& arg) {
  NePairTerm term;
  if (ne_is_zero(arg)) {
    if (is_sin) term.drop = true;
    return term;
  }
  term.has_factor = true;
  term.factor = NeTrigFactor{is_sin, arg};
  return term;
}
std::vector<NePairTerm> ne_combine_trig_pair(const NeTrigFactor& a, const NeTrigFactor& b) {
  const NePoly sum = ne_add(a.arg, b.arg);
  const NePoly diff = ne_sub_poly(a.arg, b.arg);
  const NePoly diff_ba = ne_sub_poly(b.arg, a.arg);
  if (a.is_sin && b.is_sin) return {ne_pair_term(false, diff), ne_pair_term(false, sum)};
  if (!a.is_sin && !b.is_sin) return {ne_pair_term(false, sum), ne_pair_term(false, diff)};
  if (a.is_sin) return {ne_pair_term(true, sum), ne_pair_term(true, diff)};
  return {ne_pair_term(true, sum), ne_pair_term(true, diff_ba)};
}
std::vector<NeTrigSummand> ne_reduce_trig_products(const std::vector<NeTrigFactor>& initial) {
  std::vector<NeTrigSummand> summands{NeTrigSummand{initial}};
  std::size_t index = 0;
  while (index < summands.size()) {
    if (summands[index].factors.size() < 2) {
      ++index;
      continue;
    }
    NeTrigSummand current = summands[index];
    summands.erase(summands.begin() + static_cast<long long>(index));
    const std::vector<NePairTerm> terms =
        ne_combine_trig_pair(current.factors[0], current.factors[1]);
    std::vector<NeTrigSummand> generated;
    for (const NePairTerm& term : terms) {
      if (term.drop) continue;
      NeTrigSummand next;
      if (term.has_factor) next.factors.push_back(term.factor);
      for (std::size_t i = 2; i < current.factors.size(); ++i)
        next.factors.push_back(current.factors[i]);
      generated.push_back(std::move(next));
    }
    summands.insert(summands.begin() + static_cast<long long>(index),
                    std::make_move_iterator(generated.begin()),
                    std::make_move_iterator(generated.end()));
  }
  std::vector<NeTrigSummand> unique;
  for (const NeTrigSummand& summand : summands) {
    bool duplicate = false;
    for (const NeTrigSummand& kept : unique) {
      if (kept.factors.size() != summand.factors.size()) continue;
      if (kept.factors.empty() && summand.factors.empty())
        duplicate = true;
      else if (kept.factors.size() == 1 && summand.factors.size() == 1 &&
               kept.factors[0].is_sin == summand.factors[0].is_sin &&
               ne_poly_equal(kept.factors[0].arg, summand.factors[0].arg))
        duplicate = true;
    }
    if (!duplicate) unique.push_back(summand);
  }
  return unique;
}
NeSolve ne_solve_trig_term(bool has_rest_poly, const NePoly& rest, const NeRat& rest_rat,
                           const NePoly* exp_p, const NeTrigFactor* trig) {
  if (exp_p == nullptr && trig == nullptr) return NeSolve::Consistent;
  if (trig == nullptr)
    return has_rest_poly ? ne_solve_exp(rest, *exp_p) : ne_solve_exp_rational(rest_rat, *exp_p);
  if (exp_p == nullptr)
    return has_rest_poly ? ne_solve_trig(rest, trig->arg, trig->is_sin)
                         : ne_solve_trig_rational(rest_rat, trig->arg, trig->is_sin);
  return has_rest_poly ? ne_solve_exp_trig(rest, *exp_p, trig->arg, trig->is_sin)
                       : ne_solve_exp_trig_rational(rest_rat, *exp_p, trig->arg, trig->is_sin);
}
bool ne_trig_term_proven_threshold(const NePoly* exp_p, const NeTrigFactor* trig) {
  if (exp_p != nullptr && trig != nullptr)
    return std::max(ne_degree(*exp_p), ne_degree(trig->arg)) >= 2;
  if (exp_p != nullptr) return ne_degree(*exp_p) >= 2;
  if (trig != nullptr) return ne_degree(trig->arg) >= 2;
  return false;
}

// --- [C-G02 residual 30] Logaritmos e radicais de quadratica ----------------
// Logaritmo: R(x)*log(x)^k (R polinomial em Q, k inteiro >= 0). Toda
// integral dessa forma tem primitiva elementar, provada pelo sistema de
// reducao por partes: uma primitiva candidata sum_j P_j(x)*log(x)^j tem
// derivada sum_j P_j' log^j + sum_{j>=1} j*P_j/x * log^(j-1). Coeficiente
// a log^k da P_k' = R; a log^j (j<k) da P_j' + (j+1)*P_{j+1}/x = 0.
// Escolhendo cada P_j com constante de integracao zero (P_j(0)=0), a
// divisao por x e sempre polinomial e o sistema fecha de cima para
// baixo. ne_log_power_elementary CONSTRUI esse sistema; sucesso e a
// prova, nao uma assercao sobre o grau. k<0 (ex.: 1/log(x)) fica fora
// da fatia: NoMatch -> NotInClass no chamador.
// Radical: R(x)/sqrt(Q) (resp. R(x)*sqrt(Q) = (R*Q)/sqrt(Q)) com Q
// polinomial de grau 1 ou 2. A substituicao de Euler (primeiro tipo,
// sqrt(Q) = t*x + ... na forma canonica, ou a reducao padrao para
// racionais em x e sqrt(Q)) transforma a integral num racional em t,
// logo elementar para todo Q de grau <= 2 com coeficiente dominante
// nao nulo. Potencias de sqrt(Q) distintas de +/-1/2, mais de um fator
// radical ou Q de grau >= 3 ficam NoMatch -> NotInClass.
enum class NeDecision { NoMatch, HasElementary, Incomplete };
NePoly ne_antiderivative_zero(const NePoly& s) {
  NePoly out(s.size() + 1, Rational(0));
  for (std::size_t i = 0; i < s.size(); ++i) {
    const auto quotient = canon_rat_div(s[i], Rational(static_cast<long long>(i + 1)));
    if (!quotient) return NePoly{};
    out[i + 1] = *quotient;
  }
  return out;
}
bool ne_log_power_elementary(const NePoly& r, int k) {
  if (k < 0) return false;
  if (ne_is_zero(r)) return true;
  NePoly pj = ne_antiderivative_zero(r);  // P_k, com P_k(0)=0 por construcao
  if (pj.empty()) return false;
  for (int j = k; j >= 1; --j) {
    if (pj.empty() || !pj[0].is_zero()) return false;  // P_j(0) != 0: divisao por x nao e polinomial
    NePoly divided(pj.size() > 1 ? pj.size() - 1 : 0, Rational(0));
    for (std::size_t i = 0; i < divided.size(); ++i)
      divided[i] = canon_rat_neg(canon_rat_mul(Rational(static_cast<long long>(j)), pj[i + 1]));
    pj = ne_antiderivative_zero(divided);
    if (pj.empty()) return false;
  }
  return true;
}
bool ne_is_log_of_variable(const Expression& factor, const Expression& variable) {
  return factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
         factor.fn_kind() == FnKind::Log && expr_equal(ast_arg_at(factor, 0), variable);
}
NeDecision ne_try_log_power(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int total_k = 0;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (ne_is_log_of_variable(factor, variable)) {
      total_k += 1;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ne_is_log_of_variable(ast_arg_at(factor, 0), variable)) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return NeDecision::NoMatch;
      const long long n = exponent->numerator().to_long_long();
      if (n < 1 || n > 64) return NeDecision::NoMatch;  // k<0 ou gigante: fora da fatia
      total_k += static_cast<int>(n);
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeDecision::NoMatch;
    rest.push_back(factor);
  }
  if (total_k == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  return ne_log_power_elementary(r, total_k) ? NeDecision::HasElementary
                                              : NeDecision::Incomplete;
}
NeDecision ne_try_sqrt_quadratic(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  Rational sqrt_exponent(Rational(0));
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && (*exponent == Rational(-1, 2) || *exponent == Rational(1, 2))) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && (ne_degree(*q_opt) == 1 || ne_degree(*q_opt) == 2)) { const NePoly& q = *q_opt;
          quad = q;
          sqrt_exponent = *exponent;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && (ne_degree(*q_opt) == 1 || ne_degree(*q_opt) == 2)) { const NePoly& q = *q_opt;
          quad = q;
          sqrt_exponent = Rational(-1, 2);
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return NeDecision::NoMatch;  // mais de um fator radical
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeDecision::NoMatch;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  // R*sqrt(Q) = (R*Q)/sqrt(Q): mesmo argumento de Euler. A validade e
  // o grau de Q (1 ou 2, ja checado); o polinomio efetivo so e usado
  // para garantir que o restante e polinomial (checagem acima).
  if (sqrt_exponent == Rational(1, 2)) r = ne_mul(r, quad);
  (void)r;
  return NeDecision::HasElementary;
}

// --- [C-G02 log(g)/torre/elíptica] Divisão polinomial em Q (para log(g),
// torre exp(exp(...)) e cúbica elíptica) ---
struct NeDivMod {
  NePoly quotient{Rational(0)};
  NePoly remainder{Rational(0)};
};
NeDivMod ne_poly_divmod(const NePoly& a, const NePoly& b) {
  NeDivMod out;
  if (ne_is_zero(b)) {
    out.remainder = a;
    return out;
  }
  const int da = ne_degree(a);
  const int db = ne_degree(b);
  if (da < db) {
    out.remainder = a;
    return out;
  }
  NePoly work = a;
  out.quotient.assign(static_cast<std::size_t>(da - db + 1), Rational(0));
  const Rational lead_b = ne_coeff(b, db);
  for (int k = da - db; k >= 0; --k) {
    const auto coeff = canon_rat_div(ne_coeff(work, db + k), lead_b);
    if (!coeff) return NeDivMod{};  // divisor nulo: não esperado (lead_b != 0)
    out.quotient[static_cast<std::size_t>(k)] = *coeff;
    for (int i = 0; i <= db; ++i) {
      work[static_cast<std::size_t>(i + k)] = canon_rat_add(
          work[static_cast<std::size_t>(i + k)],
          canon_rat_neg(canon_rat_mul(*coeff, ne_coeff(b, i))));
    }
  }
  work = ne_trim(work);
  out.quotient = ne_trim(out.quotient);
  out.remainder = work;
  return out;
}
NePoly ne_poly_rem(const NePoly& a, const NePoly& b) { return ne_poly_divmod(a, b).remainder; }
int ne_poly_gcd_degree(NePoly a, NePoly b) {
  while (!ne_is_zero(b)) {
    NePoly r = ne_poly_rem(a, b);
    a = b;
    b = r;
  }
  return ne_degree(a);  // 0 se o mdc é constante não nula; >= 1 se há fator comum
}
NePoly ne_poly_add_const(const NePoly& p, const Rational& c) {
  NePoly out = p.empty() ? NePoly{Rational(0)} : p;
  out[0] = canon_rat_add(out[0], c);
  return out;
}
// Logaritmos de argumento polinomial g (não só x): R(x)*log(g(x))^k.
// k=1: por partes uma vez, ∫R·log(g) = Q·log(g) - ∫ Q·g'/g com Q
// antiderivada polinomial de R; o segundo termo é racional, logo
// elementar (frações parciais). k>=2: primitiva ansatz
// sum_j P_j(x)·log(g)^j com P_j polinomiais; derivar dá P_k' = R e
// P_j' + (j+1)·P_{j+1}·g'/g = 0 (j<k). Construindo de cima para
// baixo, a constante de integração de P_{j+1} é escolhida para que
// P_{j+1}·g' seja divisível por g (resto de P_{j+1}·g' e de g' módulo
// g devem cancelar: sistema linear 1-desconhecida em Q, sem fatorar
// g). Sucesso da construção é a prova; falha NÃO prova nada (ex.:
// log(x^2+1)^2 pode exigir dilogaritmos) => NoMatch => NotInClass.
// Cobre log(x^2) (g=x^2), log(1+x), log(2x+1), log((x-1)^2), potências
// de um polinômio linear, e log(x) já tratado antes. Coeficiente
// racional ou outros fatores ficam fora.
bool ne_log_power_polynomial_ansatz(const NePoly& r, const NePoly& g, int k) {
  if (k < 1 || ne_is_zero(g) || ne_degree(g) < 1) return false;
  if (ne_is_zero(r)) return true;
  NePoly pj = ne_antiderivative_zero(r);  // P_k, constante ainda a escolher
  if (pj.empty()) return false;
  const NePoly gp = ne_deriv(g);
  for (int j = k; j >= 1; --j) {
    const NePoly rem_p = ne_poly_rem(ne_mul(pj, gp), g);
    const NePoly rem_gp = ne_poly_rem(gp, g);  // deg(g') < deg(g): vale g'
    bool have_c = false;
    Rational c{Rational(0)};
    const std::size_t max_i = std::max(rem_p.size(), rem_gp.size());
    for (std::size_t i = 0; i < max_i; ++i) {
      const Rational ai = ne_coeff(rem_p, static_cast<int>(i));
      const Rational bi = ne_coeff(rem_gp, static_cast<int>(i));
      if (bi.is_zero()) {
        if (!ai.is_zero()) return false;
        continue;
      }
      const auto cand = canon_rat_div(canon_rat_neg(ai), bi);
      if (!cand) return false;
      if (!have_c) {
        have_c = true;
        c = *cand;
      } else if (*cand != c) {
        return false;
      }
    }
    if (!have_c) return false;  // g' nula: g constante, excluído acima
    pj = ne_poly_add_const(pj, c);
    const NeDivMod dm = ne_poly_divmod(ne_mul(pj, gp), g);
    if (!ne_is_zero(dm.remainder)) return false;
    if (j == 1) return true;  // P_0 livre: qualquer constante fecha
    NePoly scaled;
    for (const Rational& coeff : dm.quotient)
      scaled.push_back(canon_rat_mul(canon_rat_neg(Rational(static_cast<long long>(j))), coeff));
    scaled = ne_trim(scaled);
    pj = ne_antiderivative_zero(scaled);
    if (pj.empty()) return false;
  }
  return true;
}
NeDecision ne_try_log_general(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  bool have_log = false;
  NePoly g;
  int total_k = 0;
  std::vector<Expression> rest;
  auto read_log_arg = [&](const Expression& arg) -> std::optional<NePoly> {
    return ne_poly_of(arg, variable);
  };
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) {
      if (factor.fn_kind() != FnKind::Log || ast_arg_count(factor) != 1)
        return NeDecision::NoMatch;
      const auto gi_opt = read_log_arg(ast_arg_at(factor, 0));
      if (!gi_opt) return NeDecision::NoMatch;
      const NePoly& gi = *gi_opt;
      if (!have_log) {
        have_log = true;
        g = gi;
      } else if (!ne_poly_equal(g, gi)) {
        return NeDecision::NoMatch;
      }
      ++total_k;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2 &&
        ast_arg_at(factor, 0).type() == identity_of(FunctionalNodeType::Fn) &&
        ast_arg_at(factor, 0).fn_kind() == FnKind::Log) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
        return NeDecision::NoMatch;
      const long long n = exponent->numerator().to_long_long();
      if (n < 1 || n > 64) return NeDecision::NoMatch;
      const auto gi_opt = read_log_arg(ast_arg_at(ast_arg_at(factor, 0), 0));
      if (!gi_opt) return NeDecision::NoMatch;
      const NePoly& gi = *gi_opt;
      if (!have_log) {
        have_log = true;
        g = gi;
      } else if (!ne_poly_equal(g, gi)) {
        return NeDecision::NoMatch;
      }
      total_k += static_cast<int>(n);
      continue;
    }
    rest.push_back(factor);
  }
  if (!have_log || total_k == 0) return NeDecision::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeDecision::NoMatch;
    r = *r_opt;
  }
  if (ne_is_zero(r)) return NeDecision::HasElementary;
  if (total_k == 1) return NeDecision::HasElementary;  // por partes + racional (ver cabeçalho)
  return ne_log_power_polynomial_ansatz(r, g, total_k) ? NeDecision::HasElementary
                                                       : NeDecision::NoMatch;
}
// [C-G02 torre logarítmica] log(log(x)) com coeficiente constante
// não nulo. Por partes: d/dx[x*log(log(x))] = log(log(x)) + 1/log(x),
// logo ∫log(log(x)) dx = x*log(log(x)) - ∫dx/log(x) = x*log(log(x)) -
// li(x). Se a primitiva fosse elementar, li(x) = x*log(log(x)) - F(x)
// seria elementar (diferença de funções elementares), contra o
// teorema de Liouville para a integral logarítmica ∫dx/log(x). Só
// coeficiente constante e exatamente Log(Log(x)): coeficiente não
// constante sai da redução (o resto ∫R/(x*log(x)) não é li), profundidade
// > 2, log(log(g)) com g != x e potências log(log(x))^k ficam fora =>
// false -> NotInClass no chamador.
bool ne_is_log_log_of_variable(const Expression& factor, const Expression& variable) {
  if (factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != FnKind::Log ||
      ast_arg_count(factor) != 1)
    return false;
  const Expression& inner = ast_arg_at(factor, 0);
  return inner.type() == identity_of(FunctionalNodeType::Fn) && inner.fn_kind() == FnKind::Log &&
         ast_arg_count(inner) == 1 && expr_equal(ast_arg_at(inner, 0), variable);
}
bool ne_try_log_log_tower(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int tower_count = 0;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    if (ne_is_log_log_of_variable(factor, variable)) {
      ++tower_count;
      continue;
    }
    rest.push_back(factor);
  }
  if (tower_count != 1) return false;
  if (rest.empty()) return true;
  const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
  NePoly r{Rational(1)};
  const auto r_opt = ne_poly_of(rest_expr, variable);
  return r_opt && ne_degree(*r_opt) == 0 && !ne_is_zero(*r_opt);
}

// Torres de exponenciais: argumento H de um Exp externo é "torre não
// constante" se H = exp(P) com P polinomial não constante, H é
// polinomial (Add/Mul/Pow inteiro >= 0) em um único átomo exp(P),
// ou H = exp(H') com H' torre/polinomial em átomo. exp(H) com H
// torre e coeficiente constante => ProvenNonElementary pelo teste
// de torre de Liouville (integrais de exp(polinômio não constante em
// exp(P)) reduzem, com u=exp(P), a ∫exp(Q(u))/u du, Q não constante,
// sem primitiva elementar; o caso Q afim é Ei). Coeficiente não
// constante, sin/cos de torre e expoentes mistos com x ficam fora.
struct NePolyInExpAtom {
  NePoly atom;          // só válida quando has_atom é true
  bool has_atom = false;
  int degree_atom = 0;
};
std::optional<NePolyInExpAtom> ne_poly_in_exp_atom(const Expression& expr,
                                                   const Expression& variable) {
  if (const auto literal = expr.try_rational()) {
    (void)literal;
    return NePolyInExpAtom{};   // has_atom=false, degree_atom=0
  }
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Exp &&
      ast_arg_count(expr) == 1) {
    const auto p = ne_poly_of(ast_arg_at(expr, 0), variable);
    if (!p || ne_degree(*p) < 1) return std::nullopt;
    return NePolyInExpAtom{*p, true, 1};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::optional<NePoly> atom;
    bool any_atom = false;
    int degree = 0;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_poly_in_exp_atom(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      if (part->has_atom) {
        if (any_atom && !ne_poly_equal(*atom, part->atom)) return std::nullopt;
        if (!any_atom) atom = part->atom;
        any_atom = true;
      }
      degree = std::max(degree, part->degree_atom);
    }
    return NePolyInExpAtom{atom.value_or(NePoly{Rational(0)}), any_atom, degree};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::optional<NePoly> atom;
    bool any_atom = false;
    int degree = 0;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = ne_poly_in_exp_atom(ast_arg_at(expr, i), variable);
      if (!part) return std::nullopt;
      if (part->has_atom) {
        if (any_atom && !ne_poly_equal(*atom, part->atom)) return std::nullopt;
        if (!any_atom) atom = part->atom;
        any_atom = true;
      }
      degree += part->degree_atom;
    }
    return NePolyInExpAtom{atom.value_or(NePoly{Rational(0)}), any_atom, degree};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent || !exponent->is_integer() || !exponent->numerator().fits_long_long())
      return std::nullopt;
    const long long n = exponent->numerator().to_long_long();
    if (n < 0 || n > 64) return std::nullopt;
    if (n == 0) return NePolyInExpAtom{};
    const auto base = ne_poly_in_exp_atom(ast_arg_at(expr, 0), variable);
    if (!base) return std::nullopt;
    return NePolyInExpAtom{base->atom, base->has_atom,
                           base->degree_atom * static_cast<int>(n)};
  }
  return std::nullopt;
}
bool ne_is_exp_tower_function(const Expression& expr, const Expression& variable) {
  if (expr.type() != identity_of(FunctionalNodeType::Fn) || expr.fn_kind() != FnKind::Exp ||
      ast_arg_count(expr) != 1)
    return false;
  const Expression& inner = ast_arg_at(expr, 0);
  if (const auto p = ne_poly_of(inner, variable); p && ne_degree(*p) >= 1)
    return true;  // exp(P), P não constante
  if (const auto atom = ne_poly_in_exp_atom(inner, variable);
      atom && atom->has_atom && atom->degree_atom >= 1)
    return true;  // exp(polinômio não constante em exp(P))
  return ne_is_exp_tower_function(inner, variable);  // exp(torre)
}
bool ne_is_exp_tower_argument(const Expression& h, const Expression& variable) {
  if (ne_is_exp_tower_function(h, variable)) return true;
  const auto atom = ne_poly_in_exp_atom(h, variable);
  return atom && atom->has_atom && atom->degree_atom >= 1;
}
// Elíptica/hiperelíptica (fatia estreita): 1/sqrt(Q), Q livre de
// quadrados (mdc(Q, Q') constante), coeficiente constante não nulo.
// A curva y^2=Q é de gênero g = floor((deg(Q)-1)/2): deg 3 ou 4 =>
// gênero 1, deg 5 => gênero 2, deg 6 => gênero 2 e deg >= 7 =>
// gênero >= 3. Em todos, dx/y é um diferencial holomorfo não nulo
// sobre uma curva de gênero >= 1, logo sem primitiva elementar
// (redução elíptica/hiperelíptica). R não constante (ex.:
// x^2/sqrt(x^3+1) é elementar), expoente != -1/2, Q com fator
// repetido (gênero cai; ex.: 1/sqrt(x^4) é racional) e outros
// radicais ficam fora => NotInClass. Não é Hermite geral.
bool ne_try_inv_sqrt_squarefree(const Expression& expression, const Expression& variable,
                                int min_degree, int max_degree) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && *exponent == Rational(-1, 2)) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && ne_degree(*q_opt) >= min_degree && ne_degree(*q_opt) <= max_degree) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && ne_degree(*q_opt) >= min_degree && ne_degree(*q_opt) <= max_degree) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return false;
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return false;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return false;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return false;
    r = *r_opt;
  }
  if (ne_is_zero(r) || ne_degree(r) != 0) return false;  // só coeficiente constante não nulo
  return ne_poly_gcd_degree(quad, ne_deriv(quad)) == 0;  // livre de quadrados
}
bool ne_try_elliptic_cubic(const Expression& expression, const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 3, 3);
}
// Graus 4-5: mesma prova de gênero >= 1, motivo nomeado distinto
// da cúbica elíptica (gênero 1 para deg 4; gênero 2 para deg 5).
bool ne_try_hyperelliptic_45(const Expression& expression, const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 4, 5);
}
// Graus >= 6: mesma prova de gênero (floor((deg-1)/2) >= 2; deg 6 =>
// gênero 2, deg >= 7 => gênero >= 3), motivo nomeado distinto dos
// graus 4-5. Teto kNeMaxDegree: o leitor de polinômios já impõe esse
// teto (Pow x^n com n > 16 não é lido), logo deg > 16 cai em
// NotInClass, nunca em prova. Não é Hermite geral.
bool ne_try_hyperelliptic_high_degree(const Expression& expression,
                                       const Expression& variable) {
  return ne_try_inv_sqrt_squarefree(expression, variable, 6, kNeMaxDegree);
}

// [C-G02 Hermite em extensão quadrática] int(R(x)/sqrt(Q), x) com Q
// livre de quadrados (mdc(Q, Q') constante) de grau 3 ou 4 e R
// polinomial em Q. O passo de Hermite aqui é a redução de grau do
// numerador: para y = sqrt(Q),
//     (U(x)*y)' = (2*Q*U' + Q'*U) / (2*y),
// logo R/y - (U*y)' = R0/y com R0 = R - (2*Q*U' + Q'*U)/2. Escolhendo
// deg(U) = deg(R) - deg(Q) + 1 (quando deg(R) >= deg(Q)-1) e
// resolvendo o sistema linear exato em Q para os coeficientes de U
// (equações dos graus deg(Q)-1 .. deg(R); o sistema é triangular com
// diagonal a_d*(2*deg(U)+deg(Q))/2 != 0), o grau cai para
// deg(R0) <= deg(Q)-2. O resto é a forma canônica: deg 3 => a + b*x;
// deg 4 => a + b*x + c*x^2. R0 = 0 => a primitiva é U*y (algébrica),
// HasElementaryForm. deg 3 com R0 != 0: a dx/y (holomorfo) e x dx/y
// (segunda espécie, polo de ordem 2 no infinito) são não-elementares
// sobre uma curva de gênero 1. deg 4 com a != 0 (holomorfo) ou
// c != 0 (segunda espécie) => ProvenNonElementary. Resto puro b*x em
// grau 4 é terceira espécie (só polos simples no infinito): NÃO se
// afirma não-elementaridade pelo argumento de gênero — para Q par
// (Q(x) = Q2(x^2), deg Q2 = 2) a substituição u = x^2 reduz a um
// radical quadrático, HasElementaryForm (ex.: x/sqrt(x^4+1) =
// (1/2) asinh(x^2)); para Q não par fica NoMatch (residual: a
// terceira espécie pode ser especial ou não). Só o expoente -1/2 é
// coberto (R*sqrt(Q) e expoentes != -1/2 ficam NoMatch); Q com fator
// repetido (mdc(Q,Q') não constante) também fica NoMatch. O caso de
// coeficiente constante já é decidido antes, pelos motivos
// elíptico/hiperelíptico, com precedência preservada.
enum class NeHermiteSqrtResult { NoMatch, HasElementary, ProvenNonElementary, Incomplete };
NeHermiteSqrtResult ne_try_hermite_sqrt_deg34(const Expression& expression,
                                              const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int sqrt_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && *exponent == Rational(-1, 2)) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && (ne_degree(*q_opt) == 3 || ne_degree(*q_opt) == 4)) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && *inner_exp == Rational(1, 2) && q_opt && (ne_degree(*q_opt) == 3 || ne_degree(*q_opt) == 4)) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (sqrt_count > 0) return NeHermiteSqrtResult::NoMatch;
      ++sqrt_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return NeHermiteSqrtResult::NoMatch;
    rest.push_back(factor);
  }
  if (sqrt_count == 0) return NeHermiteSqrtResult::NoMatch;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return NeHermiteSqrtResult::NoMatch;
    r = *r_opt;
  }
  if (ne_is_zero(r)) return NeHermiteSqrtResult::HasElementary;
  // Livre de quadrados: mdc(Q, Q') constante. Sem isso o gênero cai
  // (ex.: 1/sqrt(x^3) é racional em sqrt(x)) e o argumento não vale.
  if (ne_poly_gcd_degree(quad, ne_deriv(quad)) != 0) return NeHermiteSqrtResult::NoMatch;
  const int d = ne_degree(quad);
  NePoly remainder = r;
  if (ne_degree(r) >= d - 1) {
    const int m = ne_degree(r) - d + 1;
    const int rows = m + 1;
    detail::RatGrid matrix(static_cast<std::size_t>(rows),
                           detail::RatVec(static_cast<std::size_t>(rows), Rational(0)));
    detail::RatVec rhs(static_cast<std::size_t>(rows), Rational(0));
    for (int row = 0; row < rows; ++row) {
      const int k = d - 1 + row;
      rhs[static_cast<std::size_t>(row)] = ne_coeff(r, k);
      for (int j = 0; j <= m; ++j) {
        Rational term(Rational(0));
        if (j >= 1)
          term = canon_rat_add(term, canon_rat_mul(Rational(static_cast<long long>(j)),
                                                   ne_coeff(quad, k - j + 1)));
        term = canon_rat_add(term, canon_rat_mul(Rational(1, 2), ne_coeff(ne_deriv(quad), k - j)));
        matrix[static_cast<std::size_t>(row)][static_cast<std::size_t>(j)] = term;
      }
    }
    const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
    if (!solved.decided || !solved.consistent ||
        solved.particular.size() != static_cast<std::size_t>(rows))
      return NeHermiteSqrtResult::Incomplete;
    const NePoly u_poly = solved.particular;
    NePoly half_qp_u;
    for (const Rational& coeff : ne_mul(ne_deriv(quad), u_poly))
      half_qp_u.push_back(canon_rat_mul(coeff, Rational(1, 2)));
    half_qp_u = ne_trim(half_qp_u);
    remainder = ne_sub_poly(r, ne_add(ne_mul(quad, ne_deriv(u_poly)), half_qp_u));
    if (ne_degree(remainder) >= d - 1) return NeHermiteSqrtResult::Incomplete;
  }
  if (ne_is_zero(remainder)) return NeHermiteSqrtResult::HasElementary;
  if (d == 3) return NeHermiteSqrtResult::ProvenNonElementary;
  const Rational r0 = ne_coeff(remainder, 0);
  const Rational r1 = ne_coeff(remainder, 1);
  const Rational r2 = ne_coeff(remainder, 2);
  if (!r0.is_zero() || !r2.is_zero()) return NeHermiteSqrtResult::ProvenNonElementary;
  if (!r1.is_zero()) {
    bool q_even = true;
    for (std::size_t i = 1; i < quad.size(); i += 2)
      if (!quad[i].is_zero()) q_even = false;
    if (q_even) return NeHermiteSqrtResult::HasElementary;  // u = x^2 -> radical quadrático
    return NeHermiteSqrtResult::NoMatch;  // terceira espécie: não provado por gênero
  }
  return NeHermiteSqrtResult::HasElementary;
}

// [C-G02 potências fracionárias] Q^(-1/q) com q = 3 ou 4, Q livre de
// quadrados de grau >= 3 e coeficiente constante não nulo. A curva
// y^q = Q(x) tem gênero >= 1 (deg 3, q = 3: gênero 1; deg 4, q = 4:
// gênero 3; demais casos deg >= 3: (q-1)(deg-1)/2 >= 1 com a correção
// de mdc(q, deg), sempre >= 1). O diferencial dx/y é holomorfo em
// todo o lugar finito (raiz simples de Q: ordem q-2 >= 1) e, exceto
// (q, deg) = (3, 3), (4, 4) (polos simples no infinito com resíduos
// em razão uma raiz da unidade, não racionais) e (4, 3) (polo de
// ordem 2 no infinito, segunda espécie sobre gênero >= 1), é
// holomorfo também no infinito — em todos os casos não é soma de
// diferencial exato com diferenciais de logaritmo. Só p = -1 e q <= 4
// são cobertos; R não constante, Q com fator repetido, deg < 3,
// p != -1 ou q >= 5 ficam NoMatch (residual documentado em
// docs/C_G02_NON_ELEMENTARY_INTEGRALS.md §13).
bool ne_try_fractional_power(const Expression& expression, const Expression& variable) {
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  int radical_count = 0;
  NePoly quad;
  std::vector<Expression> rest;
  for (const Expression& factor : factors) {
    bool handled = false;
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (exponent && (*exponent == Rational(-1, 3) || *exponent == Rational(-1, 4))) {
        if (const auto q_opt = ne_poly_of(ast_arg_at(factor, 0), variable); q_opt && ne_degree(*q_opt) >= 3) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      } else if (exponent && *exponent == Rational(-1) &&
                 ast_arg_at(factor, 0).type() == identity_of(AlgebraicNodeType::Pow) &&
                 ast_arg_count(ast_arg_at(factor, 0)) == 2) {
        const auto inner_exp = ast_arg_at(ast_arg_at(factor, 0), 1).try_rational();
        if (const auto q_opt = ne_poly_of(ast_arg_at(ast_arg_at(factor, 0), 0), variable); inner_exp && (*inner_exp == Rational(1, 3) || *inner_exp == Rational(1, 4)) && q_opt && ne_degree(*q_opt) >= 3) { const NePoly& q = *q_opt;
          quad = q;
          handled = true;
        }
      }
    }
    if (handled) {
      if (radical_count > 0) return false;
      ++radical_count;
      continue;
    }
    if (factor.type() == identity_of(FunctionalNodeType::Fn)) return false;
    rest.push_back(factor);
  }
  if (radical_count == 0) return false;
  NePoly r{Rational(1)};
  if (!rest.empty()) {
    const Expression rest_expr = rest.size() == 1 ? rest.front() : make_mul(rest);
    const auto r_opt = ne_poly_of(rest_expr, variable);
    if (!r_opt) return false;
    r = *r_opt;
  }
  if (ne_is_zero(r) || ne_degree(r) != 0) return false;  // só coeficiente constante não nulo
  return ne_poly_gcd_degree(quad, ne_deriv(quad)) == 0;  // livre de quadrados
}

// [C-G02 Hermite] Integrais racionais R = A/D em Q, denominador não
// constante. Redução de Hermite em um passo, construtiva:
//   1. divisão polinomial A = Q*D + A0 (parte polinomial Q, cuja
//      primitiva é polinomial; só o resto A0/D precisa de redução);
//   2. G = mdc(D, D') (monico) e S = D/G: D = G*S com S livre de
//      quadrados (se D = prod p_i^{e_i}, G = prod p_i^{e_i-1} e
//      S = prod p_i). "GCD reduction": a redução divide o
//      denominador pelo seu mdc com a derivada, deixando o núcleo
//      livre de quadrados S;
//   3. buscar polinômios U (deg < deg G) e A1 (deg < deg S) com
//          A0/D = (U/G)' + A1/S
//      ou seja, em polinômios (denominador comum G^2*S):
//          A0*G = S*(U'*G - U*G') + A1*G^2.
//      Sistema linear exato em Q (rat_gauss_solve). Consistente =>
//      o denominador foi reduzido a S livre de quadrados, cuja
//      primitiva é elementar por frações parciais (log de fatores
//      lineares e arctan de quadráticas sobre C); o termo (U/G)' já
//      é uma primitiva. Logo HasElementaryForm.
// NUNCA ProvenNonElementary aqui: toda função racional tem primitiva
// elementar sobre C (frações parciais). Sistema inconsistente (não
// esperado dentro dos tetos de grau) cai em Incomplete, nunca em
// prova de não-elementaridade. Denominador constante (polinômio puro)
// fica NoMatch para preservar o pin histórico de NotInClass.
NePoly ne_poly_monic(const NePoly& poly) {
  if (ne_is_zero(poly)) return NePoly{Rational(0)};
  const Rational lead = ne_coeff(poly, ne_degree(poly));
  NePoly out;
  for (const Rational& coeff : poly) {
    const auto divided = canon_rat_div(coeff, lead);
    if (!divided) return NePoly{Rational(0)};
    out.push_back(*divided);
  }
  return ne_trim(out);
}
NePoly ne_poly_gcd_poly(NePoly a, NePoly b) {
  if (ne_is_zero(a)) return ne_poly_monic(b);
  if (ne_is_zero(b)) return ne_poly_monic(a);
  while (!ne_is_zero(b)) {
    NePoly remainder = ne_poly_rem(a, b);
    a = b;
    b = remainder;
  }
  return ne_poly_monic(a);
}
std::optional<NePoly> ne_poly_exact_div(const NePoly& a, const NePoly& b) {
  if (ne_is_zero(b)) return std::nullopt;
  const NeDivMod dm = ne_poly_divmod(a, b);
  if (!ne_is_zero(dm.remainder)) return std::nullopt;
  return dm.quotient;
}
NeDecision ne_try_rational_hermite(const Expression& expression, const Expression& variable) {
  const auto r_opt = ne_rational_of(expression, variable);
  if (!r_opt) return NeDecision::NoMatch;
  const NeRat& r = *r_opt;
  if (ne_degree(r.den) < 1) return NeDecision::NoMatch;  // polinômio puro: pin histórico
  if (ne_degree(r.num) > kNeMaxDegree || ne_degree(r.den) > kNeMaxDegree)
    return NeDecision::Incomplete;
  if (ne_is_zero(r.num)) return NeDecision::HasElementary;
  const NePoly a0 = ne_poly_divmod(r.num, r.den).remainder;  // parte polinomial removida
  const NePoly g = ne_poly_gcd_poly(r.den, ne_deriv(r.den));
  if (ne_is_zero(g)) return NeDecision::Incomplete;
  const auto s_opt = ne_poly_exact_div(r.den, g);
  if (!s_opt) return NeDecision::Incomplete;
  const NePoly& s = *s_opt;
  const int dG = ne_degree(g);
  const int dS = ne_degree(s);
  if (dG < 0 || dS < 1 || dS > kNeMaxDegree) return NeDecision::Incomplete;
  const std::size_t nU = static_cast<std::size_t>(dG);   // coeficientes U_0..U_{dG-1}
  const std::size_t nA = static_cast<std::size_t>(dS);   // coeficientes A1_0..A1_{dS-1}
  const NePoly sg = ne_mul(s, g);
  const NePoly sgd = ne_mul(s, ne_deriv(g));
  const NePoly g2 = ne_mul(g, g);
  const NePoly rhs_poly = ne_mul(a0, g);
  const int max_k = std::max(ne_degree(rhs_poly), 2 * dG + dS);
  if (max_k > 64) return NeDecision::Incomplete;
  detail::RatGrid matrix(static_cast<std::size_t>(max_k + 1),
                         detail::RatVec(nU + nA, Rational(0)));
  detail::RatVec rhs(static_cast<std::size_t>(max_k + 1), Rational(0));
  for (int k = 0; k <= max_k; ++k) {
    rhs[static_cast<std::size_t>(k)] = ne_coeff(rhs_poly, k);
    // S*G*U': coeficiente k vem de j * (S*G)_{k-(j-1)} para U_j (j>=1).
    for (int j = 1; j < dG; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), static_cast<std::size_t>(j),
                   canon_rat_mul(Rational(static_cast<long long>(j)), ne_coeff(sg, k - j + 1)));
    }
    // -S*G'*U: coeficiente k vem de -(S*G')_{k-j} para U_j.
    for (std::size_t j = 0; j < nU; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), j,
                   canon_rat_neg(ne_coeff(sgd, k - static_cast<int>(j))));
    }
    // A1*G^2: coeficiente k vem de (G^2)_{k-j} para A1_j.
    for (std::size_t j = 0; j < nA; ++j) {
      ne_add_entry(matrix, static_cast<std::size_t>(k), nU + j,
                   ne_coeff(g2, k - static_cast<int>(j)));
    }
  }
  const detail::ExactGauss solved = detail::rat_gauss_solve(matrix, rhs);
  if (!solved.decided) return NeDecision::Incomplete;
  // Inconsistência não é prova de não-elementaridade (ver cabeçalho).
  return solved.consistent ? NeDecision::HasElementary : NeDecision::Incomplete;
}

}  // namespace

IntegralElementarityDecision decide_integral_elementarity(const Expression& expression,
                                                          const Expression& variable) {
  IntegralElementarityDecision decision;
  auto not_in_class = [&]() {
    decision.verdict = ElementarityVerdict::NotInClass;
    decision.reason = FailureDetail::NotInNonElementaryClass;
    return decision;
  };
  auto incomplete = [&]() {
    decision.verdict = ElementarityVerdict::Undecided;
    decision.reason = FailureDetail::NonElementaryDecisionIncomplete;
    return decision;
  };
  if (expression.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    return incomplete();
  }
  // [C-G02 residual 30] Fatias algebrica/logaritmica antes do despacho
  // exp/trig/erf: R*log(x)^k (k>=0) e R/sqrt(Q) (Q quadratica ou afim)
  // decidem HasElementaryForm quando casam; NoMatch cai no fluxo antigo
  // (que devolve NotInClass para Log/Pow fora da fatia).
  switch (ne_try_log_power(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  switch (ne_try_sqrt_quadratic(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  // [C-G02 log(g)/torre/elíptica] log(g)^k com g polinomial (k=1 por
  // partes; k>=2 pela construção polinomial P_j) e 1/sqrt(cúbica livre
  // de quadrados) com coeficiente constante (elíptica de 1ª espécie).
  if (ne_try_log_general(expression, variable) == NeDecision::HasElementary) {
    decision.verdict = ElementarityVerdict::HasElementaryForm;
    return decision;
  }
  if (ne_try_elliptic_cubic(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryEllipticCubic;
    return decision;
  }
  // [C-G02 hiperelíptica] 1/sqrt(Q) livre de quadrados de grau 4 ou 5
  // (gênero 1 ou 2): mesmo diferencial holomorfo dx/y, motivo distinto.
  if (ne_try_hyperelliptic_45(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryHyperelliptic;
    return decision;
  }
  // [C-G02 hiperelíptica grau >= 6] 1/sqrt(Q) livre de quadrados,
  // deg(Q) 6..16 (gênero floor((deg-1)/2) >= 2; deg 6 => 2, deg >= 7
  // => >= 3): mesmo diferencial holomorfo dx/y, motivo distinto.
  if (ne_try_hyperelliptic_high_degree(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryHyperellipticHighDegree;
    return decision;
  }
  // [C-G02 Hermite em extensão] R/sqrt(Q) com Q livre de quadrados de
  // grau 3 ou 4: redução de grau por (U*y)' e sistema linear exato;
  // resto nulo / puro x com Q par => HasElementaryForm; resto com
  // parte holomorfa ou de segunda espécie => ProvenNonElementary;
  // resto puro x com Q não par => NoMatch (terceira espécie).
  switch (ne_try_hermite_sqrt_deg34(expression, variable)) {
    case NeHermiteSqrtResult::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeHermiteSqrtResult::ProvenNonElementary:
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryHermiteSqrt;
      return decision;
    case NeHermiteSqrtResult::Incomplete: return incomplete();
    case NeHermiteSqrtResult::NoMatch: break;
  }
  // [C-G02 potências fracionárias] Q^(-1/3) / Q^(-1/4) com Q livre de
  // quadrados, deg >= 3, coeficiente constante (gênero >= 1).
  if (ne_try_fractional_power(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryFractionalPower;
    return decision;
  }
  // [C-G02 torre logarítmica] log(log(x)) com coeficiente constante:
  // redução por partes a li(x) (não-elementar por Liouville).
  if (ne_try_log_log_tower(expression, variable)) {
    decision.verdict = ElementarityVerdict::ProvenNonElementary;
    decision.reason = FailureDetail::NonElementaryLogLogTower;
    return decision;
  }
  // [C-G02 Hermite] Racional puro A/D com denominador não constante:
  // redução de Hermite (parte polinomial + núcleo livre de quadrados).
  // Fechou => HasElementaryForm; teto de grau/inconsistente =>
  // Incomplete. Nunca ProvenNonElementary para racionais.
  switch (ne_try_rational_hermite(expression, variable)) {
    case NeDecision::HasElementary:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeDecision::Incomplete: return incomplete();
    case NeDecision::NoMatch: break;
  }
  // Fatores: um ou dois fatores transcendentais (Fn Exp/Sin/Cos/Erf) e o
  // resto polinomial OU racional em Q. Dois fatores so sao decididos na
  // forma R*exp(P)*sin/cos(Q) (paired system); Erf com dois fatores fica
  // fora da classe.
  std::vector<Expression> factors;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul))
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  else
    factors.push_back(expression);
  std::vector<Expression> transc_factors;
  std::vector<Expression> rest_factors;
  for (const Expression& factor : factors) {
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(factor) == 1 &&
        (factor.fn_kind() == FnKind::Exp || factor.fn_kind() == FnKind::Sin ||
         factor.fn_kind() == FnKind::Cos || factor.fn_kind() == FnKind::Erf)) {
      transc_factors.push_back(factor);
    } else if (factor.type() == identity_of(FunctionalNodeType::Fn)) {
      return not_in_class();
    } else {
      rest_factors.push_back(factor);
    }
  }
  if (transc_factors.empty()) return not_in_class();
  NePoly rest{Rational(1)};
  NeRat rest_rat;
  bool has_rest_poly = true;
  bool has_rest_rational = false;
  if (!rest_factors.empty()) {
    const Expression rest_expr = rest_factors.size() == 1 ? rest_factors.front()
                                                          : make_mul(rest_factors);
    const auto rest_opt = ne_poly_of(rest_expr, variable);
    has_rest_poly = rest_opt.has_value();
    if (has_rest_poly) rest = *rest_opt;
    if (!has_rest_poly) {
      const auto rest_rat_opt = ne_rational_of(rest_expr, variable);
      has_rest_rational = rest_rat_opt.has_value();
      if (has_rest_rational) rest_rat = *rest_rat_opt;
      if (!has_rest_rational) return not_in_class();
      // Denominador constante nao e o caso racional: ne_poly_of ja cobriu.
      if (ne_degree(rest_rat.den) < 1) return not_in_class();
    }
  } else {
    rest_rat = NeRat{NePoly{Rational(1)}, NePoly{Rational(1)}};
    has_rest_rational = true;
  }
  // [C-G02 >2 fatores] exceto exp*trig 1+1 (paired system abaixo): Erf
  // fora; exps fundem-se (exp(A)*exp(B)=exp(A+B), argumentos polinomiais)
  // e trigs reduzem por soma de produtos; cada somando decide pelo
  // sistema pareado de <=1 fator trig. Todos consistentes =>
  // HasElementaryForm; um somando inconsistente com deg>=2 =>
  // ProvenNonElementary; qualquer Undecided/deg<2 inconsistente =>
  // Undecided.
  if (transc_factors.size() >= 2) {
    int exp_count = 0, trig_count = 0, erf_count = 0;
    for (const Expression& f : transc_factors) {
      if (f.fn_kind() == FnKind::Exp) ++exp_count;
      else if (f.fn_kind() == FnKind::Sin || f.fn_kind() == FnKind::Cos) ++trig_count;
      else ++erf_count;
    }
    if (erf_count == 0 && !(exp_count == 1 && trig_count == 1)) {
      NePoly exp_sum{Rational(0)};
      bool has_exp = false;
      std::vector<NeTrigFactor> trig_factors;
      bool args_ok = true;
      for (const Expression& f : transc_factors) {
        if (f.fn_kind() == FnKind::Exp) {
          const auto p_opt = ne_poly_of(ast_arg_at(f, 0), variable);
          if (!p_opt) args_ok = false;
          else {
            const NePoly& p = *p_opt;
            exp_sum = ne_add(exp_sum, p);
            has_exp = true;
          }
        } else {
          const auto p_opt = ne_poly_of(ast_arg_at(f, 0), variable);
          if (!p_opt) args_ok = false;
          else trig_factors.push_back(NeTrigFactor{f.fn_kind() == FnKind::Sin, *p_opt});
        }
      }
      if (!args_ok) return not_in_class();
      const std::vector<NeTrigSummand> summands = ne_reduce_trig_products(trig_factors);
      if (summands.empty()) {
        decision.verdict = ElementarityVerdict::HasElementaryForm;  // sin(0) factor: integrando 0
        return decision;
      }
      bool any_proven = false;
      bool any_undecided = false;
      FailureDetail proven_reason = FailureDetail::None;
      for (const NeTrigSummand& summand : summands) {
        const NePoly* exp_ptr = has_exp ? &exp_sum : nullptr;
        const NeTrigFactor* trig_ptr =
            summand.factors.empty() ? nullptr : &summand.factors.front();
        switch (ne_solve_trig_term(has_rest_poly, rest, rest_rat, exp_ptr, trig_ptr)) {
          case NeSolve::Consistent: break;
          case NeSolve::Undecided: any_undecided = true; break;
          case NeSolve::Inconsistent:
            if (ne_trig_term_proven_threshold(exp_ptr, trig_ptr)) {
              any_proven = true;
              proven_reason = (exp_ptr != nullptr && trig_ptr != nullptr)
                                  ? FailureDetail::NonElementaryExpTrigPolynomial
                                  : (exp_ptr != nullptr ? FailureDetail::NonElementaryExpPolynomial
                                                        : FailureDetail::NonElementaryTrigPolynomial);
            } else {
              any_undecided = true;
            }
            break;
        }
      }
      if (any_proven) {
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = proven_reason;
        return decision;
      }
      if (any_undecided) return incomplete();
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    }
  }
  if (transc_factors.size() == 2) {
    Expression exp_factor, trig_factor;
    int exp_count = 0, trig_count = 0;
    for (const Expression& f : transc_factors) {
      if (f.fn_kind() == FnKind::Exp) {
        ++exp_count;
        exp_factor = f;
      } else if (f.fn_kind() == FnKind::Sin || f.fn_kind() == FnKind::Cos) {
        ++trig_count;
        trig_factor = f;
      }
    }
    if (exp_count != 1 || trig_count != 1) return not_in_class();
    const auto p_opt = ne_poly_of(ast_arg_at(exp_factor, 0), variable);
    const auto q_opt = ne_poly_of(ast_arg_at(trig_factor, 0), variable);
    if (!p_opt || !q_opt) return not_in_class();
    const NePoly& p = *p_opt;
    const NePoly& q = *q_opt;
    const NeSolve solved = has_rest_poly
                               ? ne_solve_exp_trig(rest, p, q, trig_factor.fn_kind() == FnKind::Sin)
                               : ne_solve_exp_trig_rational(rest_rat, p, q,
                                                            trig_factor.fn_kind() == FnKind::Sin);
    switch (solved) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        if (std::max(ne_degree(p), ne_degree(q)) >= 2) {
          decision.verdict = ElementarityVerdict::ProvenNonElementary;
          decision.reason = FailureDetail::NonElementaryExpTrigPolynomial;
          return decision;
        }
        return incomplete();
      case NeSolve::Undecided: return incomplete();
    }
  }
  if (transc_factors.size() != 1) return not_in_class();  // Erf com >1 fator e demais casos >2
  const Expression transc_factor = transc_factors.front();
  const FnKind kind = transc_factor.fn_kind();
  const Expression argument = ast_arg_at(transc_factor, 0);
  if (kind == FnKind::Exp) {
    if (const auto p_opt = ne_poly_of(argument, variable); p_opt) {
      const NePoly& p = *p_opt;
      switch (has_rest_poly ? ne_solve_exp(rest, p) : ne_solve_exp_rational(rest_rat, p)) {
        case NeSolve::Consistent:
          decision.verdict = ElementarityVerdict::HasElementaryForm;
          return decision;
        case NeSolve::Inconsistent:
          if (ne_degree(p) >= 2) {
            decision.verdict = ElementarityVerdict::ProvenNonElementary;
            decision.reason = FailureDetail::NonElementaryExpPolynomial;
            return decision;
          }
          return incomplete();
        case NeSolve::Undecided: return incomplete();
      }
    }
    // Torre exp(H), H não constante em exp(P): teste de torre de
    // Liouville, só com coeficiente constante racional.
    if (has_rest_poly && ne_degree(rest) == 0 && ne_is_exp_tower_argument(argument, variable)) {
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryExpExpTower;
      return decision;
    }
    // P racional nao polinomial: ne_solve_exp_rational_p (ansatz S=U/D
    // completa, sem limiar de grau). P polinomial de grau > kNeMaxDegree
    // nao entra aqui (denominador constante).
    const auto p_rat_opt = ne_rational_of(argument, variable);
    if (!p_rat_opt || ne_degree(p_rat_opt->den) < 1) return not_in_class();
    const NeRat& p_rat = *p_rat_opt;
    const NeRat r_rat = has_rest_poly ? NeRat{rest, NePoly{Rational(1)}} : rest_rat;
    switch (ne_solve_exp_rational_p(r_rat, p_rat)) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryExpRational;
        return decision;
      case NeSolve::Undecided: return incomplete();
    }
  }
  if (kind == FnKind::Sin || kind == FnKind::Cos) {
    // sin/cos(exp(P)): só coeficiente constante racional e deg(P) >= 2.
    if (argument.type() == identity_of(FunctionalNodeType::Fn) && argument.fn_kind() == FnKind::Exp &&
        ast_arg_count(argument) == 1) {
      const auto inner_opt = ne_poly_of(ast_arg_at(argument, 0), variable);
      if (!inner_opt) return not_in_class();
      const NePoly& inner = *inner_opt;
      if (has_rest_poly && ne_degree(rest) == 0 && ne_degree(inner) >= 2) {
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryTrigExpPolynomial;
        return decision;
      }
      return not_in_class();
    }
    const auto p_opt = ne_poly_of(argument, variable);
    if (!p_opt) return not_in_class();
    const NePoly& p = *p_opt;
    switch (has_rest_poly ? ne_solve_trig(rest, p, kind == FnKind::Sin)
                          : ne_solve_trig_rational(rest_rat, p, kind == FnKind::Sin)) {
      case NeSolve::Consistent:
        decision.verdict = ElementarityVerdict::HasElementaryForm;
        return decision;
      case NeSolve::Inconsistent:
        if (ne_degree(p) >= 2) {
          decision.verdict = ElementarityVerdict::ProvenNonElementary;
          decision.reason = FailureDetail::NonElementaryTrigPolynomial;
          return decision;
        }
        return incomplete();
      case NeSolve::Undecided: return incomplete();
    }
  }
  // Erf(P), deg(P) >= 2: por partes, ∫R erf(P) = Q erf(P) - ∫ Q P' e^{-P^2}
  // (constante 2/√π irrelevante), com Q antiderivada de R. Reduz ao caso
  // exp(-P^2) quando Q e racional: coeficiente polinomial (Q polinomial) ou
  // coeficiente racional A/D cuja antiderivada racional U/D existe
  // (ne_rational_antiderivative). Se Q nao e racional (ex.: R = 1/x, Q =
  // log), a reducao por partes sai da classe racional => NotInClass. O
  // veredito Consistent do solver reduzido so e HasElementaryForm no caso
  // trivial coeficiente reduzido nulo (o termo Q*erf(P) em si nao e
  // elementar); qualquer outro Consistent seria inesperado e cai em
  // incomplete, nunca em palpite.
  const auto p_opt = ne_poly_of(argument, variable);
  if (!p_opt || ne_degree(*p_opt) < 2) return not_in_class();
  const NePoly& p = *p_opt;
  if (!has_rest_poly) {
    const NeAntiderivativeOutcome antiderivative = ne_rational_antiderivative(rest_rat);
    switch (antiderivative.solve) {
      case NeSolve::Undecided: return incomplete();
      case NeSolve::Inconsistent: return not_in_class();  // Q logaritmica
      case NeSolve::Consistent: break;
    }
    const NeRat& q_rat = antiderivative.q;
    NeRat reduced_r;
    reduced_r.num = ne_mul(q_rat.num, ne_deriv(p));
    reduced_r.den = q_rat.den;
    NePoly neg_p2 = ne_mul(p, p);
    for (Rational& c : neg_p2) c = canon_rat_neg(c);
    switch (ne_solve_exp_rational(reduced_r, neg_p2)) {
      case NeSolve::Consistent:
        if (ne_is_zero(reduced_r.num)) {
          decision.verdict = ElementarityVerdict::HasElementaryForm;
          return decision;
        }
        return incomplete();
      case NeSolve::Inconsistent:
        decision.verdict = ElementarityVerdict::ProvenNonElementary;
        decision.reason = FailureDetail::NonElementaryErfPolynomial;
        return decision;
      case NeSolve::Undecided: return incomplete();
    }
  }
  NePoly q{ Rational(0) };
  if (!ne_is_zero(rest)) {
    q.assign(rest.size() + 1, Rational(0));
    for (std::size_t i = 0; i < rest.size(); ++i) {
      const auto quotient = canon_rat_div(rest[i], Rational(static_cast<long long>(i + 1)));
      if (!quotient) return incomplete();
      q[i + 1] = *quotient;
    }
  }
  NePoly reduced_r = ne_mul(q, ne_deriv(p));
  NePoly neg_p2 = ne_mul(p, p);
  for (Rational& c : neg_p2) c = canon_rat_neg(c);
  switch (ne_solve_exp(reduced_r, neg_p2)) {
    case NeSolve::Consistent:
      decision.verdict = ElementarityVerdict::HasElementaryForm;
      return decision;
    case NeSolve::Inconsistent:
      decision.verdict = ElementarityVerdict::ProvenNonElementary;
      decision.reason = FailureDetail::NonElementaryErfPolynomial;
      return decision;
    case NeSolve::Undecided: return incomplete();
  }
  return not_in_class();
}

}  // namespace symmath
