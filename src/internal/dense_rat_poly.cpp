// dense_rat_poly.cpp — implementação dos utilitários densos INTERNAL compartilhados
// [SPRINT-2]. Extraição mecânica de src/calculus/rational_shape.cpp (F2) para que
// solver/recurrence.cpp (F3) reuse a MESMA varredura/gcd/divisão sem segunda verdade.
#include "internal/dense_rat_poly.hpp"

#include <algorithm>

#include "internal/poly_canon.hpp"   // canon_rat_add/mul/neg/div/expr — aritmética canônica ÚNICA

namespace symmath {
namespace densepoly {

void trim_high(Dense& poly) { while (!poly.empty() && poly.back().is_zero()) poly.pop_back(); }

Rational rat_sub(const Rational& a, const Rational& b) { return canon_rat_add(a, canon_rat_neg(b)); }

Rational horner(const Dense& coeffs, const Rational& point) {
  if (coeffs.empty()) return Rational(0LL);
  Rational acc = coeffs.back();
  for (std::size_t k = coeffs.size() - 1; k-- > 0;)
    acc = canon_rat_add(canon_rat_mul(acc, point), coeffs[k]);
  return acc;
}

Dense ruffini_deflate(const Dense& coeffs, const Rational& root) {
  Dense quotient(coeffs.size() - 1);
  quotient.back() = coeffs.back();
  for (std::size_t k = coeffs.size() - 2; k-- > 0;)
    quotient[k] = canon_rat_add(coeffs[k + 1], canon_rat_mul(quotient[k + 1], root));
  return quotient;
}

RootScanResult scan_rational_roots(Dense coeffs) {
  RootScanResult result;
  while (true) {
    trim_high(coeffs);
    if (coeffs.size() <= 1) {           // constante (inclusive zero): nada mais a deflar
      result.complete = true;
      result.residual = coeffs;
      break;
    }
    const Rational a0 = coeffs.front();
    const Rational an = coeffs.back();
    if (!a0.is_integer() || !an.is_integer()) { result.aborted = true; break; }
    const Integer ia0 = a0.numerator();
    const Integer ian = an.numerator();
    if (!ia0.fits_long_long() || !ian.fits_long_long()) { result.aborted = true; break; }
    const long long A0 = ia0.to_long_long();
    const long long AN = ian.to_long_long();
    if (A0 == 0) {                      // raiz zero: defla imediatamente e re-varre
      coeffs.erase(coeffs.begin());
      result.roots.push_back({Rational(0LL), 1});
      continue;
    }
    const long long magA0 = A0 < 0 ? -A0 : A0;
    const long long magAN = AN < 0 ? -AN : AN;
    if (magA0 > kMaxDivisorMagnitude || magAN > kMaxDivisorMagnitude) {
      result.aborted = true;            // parede nomeada: sem veredicto, nunca chute
      break;
    }
    std::vector<long long> divisors_a0, divisors_an;
    for (long long d = 1; d * d <= magA0; ++d)
      if (magA0 % d == 0) { divisors_a0.push_back(d); if (d != magA0 / d) divisors_a0.push_back(magA0 / d); }
    for (long long d = 1; d * d <= magAN; ++d)
      if (magAN % d == 0) { divisors_an.push_back(d); if (d != magAN / d) divisors_an.push_back(magAN / d); }

    bool found_any = false;
    for (const long long p : divisors_a0) {
      if (found_any) break;
      for (const long long q : divisors_an) {
        if (found_any) break;
        for (const int sign : {1, -1}) {
          const Rational candidate(static_cast<long long>(sign) * p, q);
          if (!horner(coeffs, candidate).is_zero()) continue;
          coeffs = ruffini_deflate(coeffs, candidate);   // remove UMA ocorrência
          result.roots.push_back({candidate, 1});
          found_any = true;
          break;
        }
      }
    }
    if (!found_any) {                   // sem raiz racional neste restante
      result.complete = true;
      result.residual = coeffs;
      break;
    }
  }
  // Agregação determinística: mesma raiz vira uma entrada com multiplicidade somada,
  // na ordem canônica Crescente de Rational (determinismo léxico da casa).
  std::sort(result.roots.begin(), result.roots.end(),
            [](const auto& left, const auto& right) { return left.first < right.first; });
  std::vector<std::pair<Rational, unsigned>> merged;
  for (const auto& entry : result.roots) {
    if (!merged.empty() && merged.back().first == entry.first) merged.back().second += entry.second;
    else merged.push_back(entry);
  }
  result.roots.swap(merged);
  return result;
}

Dense poly_gcd_monic(Dense a, Dense b) {
  trim_high(a);
  trim_high(b);
  auto monic = [](Dense poly) {
    trim_high(poly);
    if (poly.empty()) return poly;
    const Rational lead = poly.back();
    // lead foi provado não-nulo pelo trim: divisão sempre definida.
    for (Rational& coeff : poly) coeff = *canon_rat_div(coeff, lead);
    return poly;
  };
  if (a.empty()) return monic(b);
  if (b.empty()) return monic(a);
  Dense rem;
  while (true) {
    trim_high(a);
    trim_high(b);
    if (b.empty()) return monic(a);
    rem = a;
    const Rational lead_b = b.back();
    while (rem.size() > b.size()) {
      const long long shift = static_cast<long long>(rem.size()) - static_cast<long long>(b.size());
      const Rational factor = *canon_rat_div(rem.back(), lead_b);   // lead_b não-nulo (trim)
      for (std::size_t j = 0; j < b.size(); ++j) {
        const std::size_t idx = j + static_cast<std::size_t>(shift);
        if (idx < rem.size())
          rem[idx] = rat_sub(rem[idx], canon_rat_mul(factor, b[j]));
      }
      trim_high(rem);
    }
    if (rem.size() == b.size() && !rem.back().is_zero()) {
      // grau igual sobrou: um passo de eliminação a mais resolve (lead/lead_b constante)
      const Rational factor = *canon_rat_div(rem.back(), lead_b);
      for (std::size_t j = 0; j < b.size(); ++j)
        rem[j] = rat_sub(rem[j], canon_rat_mul(factor, b[j]));
      trim_high(rem);
    }
    if (rem.empty()) { a.swap(b); break; }
    a.swap(b);
    b.swap(rem);
  }
  return monic(a);
}

std::optional<DivWithRemainder> poly_div(Dense a, const Dense& b_source) {
  trim_high(a);
  Dense bb = b_source;
  trim_high(bb);
  if (bb.empty()) return std::nullopt;
  if (a.size() < bb.size()) return std::nullopt;
  const std::size_t degree_b = bb.size() - 1;
  Dense work = a;
  Dense quotient(a.size() - bb.size() + 1, Rational(0LL));
  for (long long i = static_cast<long long>(a.size()) - 1; i >= static_cast<long long>(degree_b); --i) {
    // bb.back() não-nulo (trim): divisão sempre definida.
    const Rational coeff = *canon_rat_div(work[static_cast<std::size_t>(i)], bb.back());
    const std::size_t k = static_cast<std::size_t>(i) - degree_b;
    quotient[k] = coeff;
    for (std::size_t j = 0; j <= degree_b; ++j)
      work[k + j] = rat_sub(work[k + j], canon_rat_mul(coeff, bb[j]));
  }
  DivWithRemainder out;
  out.quotient = quotient;
  trim_high(out.quotient);
  out.remainder.assign(work.begin(), work.begin() + static_cast<long long>(degree_b) + 1);
  trim_high(out.remainder);
  return out;
}

std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b) {
  const auto division = poly_div(a, b);
  if (!division || !division->remainder.empty()) return std::nullopt;
  if (division->quotient.empty()) return std::nullopt;
  return division->quotient;
}

long long poly_degree(const Dense& poly) {
  for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
    if (!poly[static_cast<std::size_t>(i)].is_zero()) return i;
  return -1;
}

Dense poly_derivative(const Dense& poly) {
  Dense out;
  for (std::size_t k = 1; k < poly.size(); ++k)
    out.push_back(canon_rat_mul(poly[k], Rational(static_cast<long long>(k))));
  if (out.empty()) out.push_back(Rational{});
  return out;
}

Dense poly_mul(const Dense& lhs, const Dense& rhs) {
  if (lhs.empty() || rhs.empty()) return {Rational{}};
  Dense out(lhs.size() + rhs.size() - 1, Rational{});
  for (std::size_t i = 0; i < lhs.size(); ++i)
    for (std::size_t j = 0; j < rhs.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(lhs[i], rhs[j]));
  while (out.size() > 1 && out.back().is_zero()) out.pop_back();
  return out;
}

std::optional<std::pair<Rational, Dense>> content_and_primitive(const Dense& coeffs) {
  Integer scale{1};
  for (const Rational& coeff : coeffs) {
    const Integer& den = coeff.denominator();
    scale = scale / igcd(scale, den) * den;
  }
  Integer common{0};
  for (const Rational& coeff : coeffs) {
    const Integer numer = coeff.numerator() * (scale / coeff.denominator());
    common = igcd(common, numer < Integer{0} ? -numer : numer);
  }
  if (common.is_zero()) return std::nullopt;  // polinômio nulo (defensivo)
  Dense prim;
  for (const Rational& coeff : coeffs) {
    const Integer numer = coeff.numerator() * (scale / coeff.denominator());
    prim.push_back(Rational(numer / common));
  }
  return std::make_pair(Rational(common, scale), prim);
}

std::optional<Dense> monic_normalize(Dense poly) {
  const long long degree = poly_degree(poly);
  if (degree < 0) return std::nullopt;
  const Rational lead = poly[static_cast<std::size_t>(degree)];
  for (Rational& coeff : poly) {
    const auto scaled = canon_rat_div(coeff, lead);
    if (!scaled) return std::nullopt;
    coeff = *scaled;
  }
  return poly;
}

std::optional<Dense> poly_gcd_monic_bounded(Dense left, Dense right, long long guard) {
  while (poly_degree(right) >= 0) {
    if (guard-- <= 0) return std::nullopt;
    const auto division = poly_div(left, right);
    if (!division) return std::nullopt;
    left = std::move(right);
    if (const auto primitive = content_and_primitive(division->remainder))
      right = std::move(primitive->second);  // representante primitivo: trava o inchaço
    else
      right = std::move(division->remainder);  // polinômio nulo: termina o laço
  }
  if (poly_degree(left) < 0) return std::nullopt;  // ambos nulos: indeterminado
  return monic_normalize(std::move(left));
}

}  // namespace densepoly
}  // namespace symmath