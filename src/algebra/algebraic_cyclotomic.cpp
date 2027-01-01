// Phase D: cyclotomic polynomials Phi_n(t) over Z (returned as QPoly of
// integer rationals) and the root_of_unity stub.
//
// Construction is the defining recurrence, with exact integer division:
//   t^n - 1 = product_{d | n} Phi_d(t),
// so Phi_n is obtained by dividing t^n - 1 by Phi_d for every proper
// divisor d of n, in increasing order. No coefficient tables, no
// floating point, no hard-coded cases: Phi_105 (degree 48, coefficient
// of t^7 = -2) falls out of the same loop as Phi_1.
//
// root_of_unity is NOT implemented: a Number representing exp(2*pi*I/n)
// needs a certified complex isolating box (Phase C: root_in_box /
// roots_complex), which does not exist yet. Returning a Number built
// from an approximation would fake a certificate, so it returns
// Unsupported explicitly, like the other Phase C entry points.
#include "symmath/algebra/algebraic.hpp"

#include <algorithm>
#include <map>

namespace symmath::algebraic {
namespace {

void trim_z(ZPoly& p) {
  while (!p.empty() && p.back().is_zero()) p.pop_back();
}

// Divide `a` by a MONIC integer polynomial `b`; false unless the
// division is exact (remainder zero). Integer long division only.
bool div_exact_monic(const ZPoly& a_in, const ZPoly& b, ZPoly& out) {
  if (b.empty() || b.back() != Integer{1}) return false;
  ZPoly rem = a_in;
  trim_z(rem);
  if (rem.empty()) {
    out.clear();
    return true;
  }
  if (rem.size() < b.size()) return false;
  ZPoly quo(rem.size() - b.size() + 1, Integer{0});
  while (!rem.empty() && rem.size() >= b.size()) {
    const std::size_t k = rem.size() - b.size();
    const Integer coeff = rem.back();  // divisor is monic
    quo[k] = coeff;
    for (std::size_t j = 0; j < b.size(); ++j) rem[k + j] = rem[k + j] - coeff * b[j];
    trim_z(rem);
  }
  if (!rem.empty()) return false;
  trim_z(quo);
  out = std::move(quo);
  return true;
}

// Euler's totient by trial division (n fits in uint32_t; result <= n).
std::uint32_t euler_phi(std::uint32_t n) {
  std::uint32_t result = n;
  std::uint32_t m = n;
  for (std::uint32_t p = 2; static_cast<std::uint64_t>(p) * p <= m; ++p) {
    if (m % p == 0) {
      while (m % p == 0) m /= p;
      result -= result / p;
    }
  }
  if (m > 1) result -= result / m;
  return result;
}

}  // namespace

Result<QPoly> cyclotomic(std::uint32_t n, const Limits& limits) {
  if (n == 0)
    return Result<QPoly>::make_err(ErrorCode::InvalidPolynomial, "cyclotomic: n must be >= 1");
  // Reject on phi(n) before doing any work: phis are stored in a map
  // keyed by divisor (never a vector of size n+1, which would allocate
  // O(n) for a huge n even when phi(n) exceeds the degree budget).
  if (euler_phi(n) > limits.max_degree)
    return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                   "cyclotomic: phi(n) exceeds max_degree");
  // Only divisors of n are needed (Phi_d for d|n, d<n, are the only
  // divisors ever divided out); computing every d <= n would wrongly
  // refuse Phi_105 because phi(103) = 102 exceeds the degree limit.
  std::vector<std::uint32_t> divisors;
  for (std::uint32_t d = 1; static_cast<std::uint64_t>(d) * d <= n; ++d) {
    if (n % d == 0) {
      divisors.push_back(d);
      if (d * d != n) divisors.push_back(n / d);
    }
  }
  std::sort(divisors.begin(), divisors.end());
  std::map<std::uint32_t, ZPoly> phis;  // only divisors of n are stored
  for (const std::uint32_t d : divisors) {
    const std::uint32_t expected_degree = euler_phi(d);
    if (expected_degree > limits.max_degree)
      return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                     "cyclotomic: phi(n) exceeds max_degree");
    // t^d - 1
    ZPoly result(static_cast<std::size_t>(d) + 1, Integer{0});
    result[0] = Integer{-1};
    result[d] = Integer{1};
    for (std::uint32_t e = 1; e < d; ++e) {
      if (d % e != 0) continue;
      ZPoly quotient;
      if (!div_exact_monic(result, phis.at(e), quotient))
        return Result<QPoly>::make_err(ErrorCode::InternalInvariant,
                                       "cyclotomic: t^d-1 not divisible by Phi_d (proper divisor)");
      result = std::move(quotient);
    }
    if (result.empty() || static_cast<std::uint32_t>(result.size()) - 1 != expected_degree ||
        result.back() != Integer{1})
      return Result<QPoly>::make_err(ErrorCode::InternalInvariant,
                                     "cyclotomic: resulting Phi_d is not monic of degree phi(d)");
    for (const Integer& c : result)
      if (static_cast<std::uint32_t>(c.bit_length()) > limits.max_coeff_bits)
        return Result<QPoly>::make_err(ErrorCode::BudgetExceeded,
                                       "cyclotomic: coefficient bits exceed limit");
    phis.emplace(d, std::move(result));
  }
  QPoly out;
  out.reserve(phis.at(n).size());
  for (const Integer& c : phis.at(n)) out.push_back(Rational{c});
  return Result<QPoly>::make_ok(std::move(out));
}

Result<QPoly> cyclotomic(std::uint32_t n) { return cyclotomic(n, Limits{}); }

Result<Number> root_of_unity(std::uint32_t, std::int64_t) {
  // Phase C required: a certified complex isolating box for
  // exp(2*pi*I*k/n) (root_in_box / roots_complex) does not exist yet.
  // Do NOT fake it with an approximation or a rational/minpoly guess.
  return Result<Number>::make_err(ErrorCode::Unsupported,
                                  "root_of_unity requires certified complex isolation (Phase C)");
}

}  // namespace symmath::algebraic
