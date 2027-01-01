// dense_rat_poly.cpp — implementação dos utilitários densos INTERNAL compartilhados
// [SPRINT-2]. Extraição mecânica de src/calculus/rational_shape.cpp (F2) para que
// solver/recurrence.cpp (F3) reuse a MESMA varredura/gcd/divisão sem segunda verdade.
#include "internal/dense_rat_poly.hpp"

#include <algorithm>

#include "internal/poly_canon.hpp"   // canon_rat_add/mul/neg/div/expr — aritmética canônica ÚNICA
#include "internal/rat_detail.hpp"    // detail::rat_abs (dono único do |·| racional)
#include "internal/poly_divrem.hpp"   // laço euclidiano denso ÚNICO (compartilhado com pv_divrem)

namespace symmath {
namespace densepoly {

/**
 * @details Remove os coeficientes de maior grau nulos do final de um polinômio denso.
 * @param poly Polinômio com coeficientes ascendentes, ajustado in place.
 */
void trim_high(Dense& poly) { while (!poly.empty() && poly.back().is_zero()) poly.pop_back(); }

/**
 * @details Soma densa (a + b) com coeficientes ascendentes, aparada.
 * @param a Operando com coeficientes ascendentes.
 * @param b Operando com coeficientes ascendentes.
 * @return a + b, aparado (trim_high).
 */
Dense poly_add(const Dense& a, const Dense& b) {
  Dense out(std::max(a.size(), b.size()), Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i) out[i] = canon_rat_add(out[i], a[i]);
  for (std::size_t i = 0; i < b.size(); ++i) out[i] = canon_rat_add(out[i], b[i]);
  trim_high(out);
  return out;
}

/**
 * @details Produto denso (a * b) com coeficientes ascendentes, aparado.
 * @param a Operando com coeficientes ascendentes.
 * @param b Operando com coeficientes ascendentes.
 * @return a * b, aparado (trim_high); polinômio vazio se algum operando é zero.
 */
Dense poly_mul(const Dense& a, const Dense& b) {
  if (a.empty() || b.empty()) return {};
  Dense out(a.size() + b.size() - 1, Rational(0));
  for (std::size_t i = 0; i < a.size(); ++i)
    for (std::size_t j = 0; j < b.size(); ++j)
      out[i + j] = canon_rat_add(out[i + j], canon_rat_mul(a[i], b[j]));
  trim_high(out);
  return out;
}

/**
 * @details Calcula a cota de Cauchy para as raízes de um polinômio denso.
 * @param coeffs Coeficientes ascendentes c0..cn.
 * @return 1 + max|c_i/c_n|, ou std::nullopt se o polinômio for vazio ou o líder for zero.
 */
std::optional<Rational> cauchy_bound(const Dense& coeffs) {
  if (coeffs.empty() || coeffs.back().is_zero()) return std::nullopt;
  Rational worst(0LL);
  for (std::size_t i = 0; i + 1 < coeffs.size(); ++i) {
    const std::optional<Rational> quot = canon_rat_div(coeffs[i], coeffs.back());
    if (quot && detail::rat_abs(*quot) > worst) worst = detail::rat_abs(*quot);
  }
  return canon_rat_add(worst, Rational(1LL));   // |raiz| ≤ 1 + max|c_i/c_n|
}

/**
 * @details Avalia um polinômio denso racional em um ponto exato pelo método de Horner.
 * @param coeffs Coeficientes ascendentes c0..cn.
 * @param point Ponto de avaliação.
 * @return Valor exato do polinômio em `point` (0 para polinômio vazio).
 */
Rational horner(const Dense& coeffs, const Rational& point) {
  if (coeffs.empty()) return Rational(0LL);
  Rational acc = coeffs.back();
  for (std::size_t k = coeffs.size() - 1; k-- > 0;)
    acc = canon_rat_add(canon_rat_mul(acc, point), coeffs[k]);
  return acc;
}

/**
 * @details Deflaciona um polinômio denso por uma raiz, devolvendo o quociente por (x − r).
 * @param coeffs Coeficientes ascendentes do polinômio.
 * @param root Raiz do polinômio.
 * @return Quociente da deflação, com coeficientes ascendentes.
 * @note Pré-condição: horner(coeffs, root) == 0.
 */
Dense ruffini_deflate(const Dense& coeffs, const Rational& root) {
  // REVIEW(defect)[likely]: ruffini_deflate com coeffs de tamanho 0 ou 1 -> quotient.back()/size-1 subflow/UB; expected guarda de grau >= 1 (precondicao horner==0 nao exclui constante).
  Dense quotient(coeffs.size() - 1);
  quotient.back() = coeffs.back();
  for (std::size_t k = coeffs.size() - 2; k-- > 0;)
    quotient[k] = canon_rat_add(coeffs[k + 1], canon_rat_mul(quotient[k + 1], root));
  return quotient;
}

/**
 * @details Varre todas as raízes racionais de um polinômio denso pelo teorema da raiz racional.
 * @param coeffs Coeficientes ascendentes; uma cópia é consumida pela varredura.
 * @return Raízes agregadas por multiplicidade em ordem crescente, o fator residual e se a varredura completou ou abortou por cota.
 */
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
    // REVIEW(defect)[confirmed]: scan_rational_roots({1, -5/2, 1}) (x^2-5/2x+1) -> complete=true, 0 raizes; expected raizes 1/2 e 2 (endpoints inteiros, coeficiente interno fracionario: p|a0/q|an perde as raizes, falta limpar denominadores).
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
    // REVIEW(defect)[likely]: A0 == LLONG_MIN -> -A0 overflow com sinal (UB); expected magnitude em unsigned/Integer antes do teto kMaxDivisorMagnitude.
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

/**
 * @details Calcula o máximo divisor comum mônico de dois polinômios densos por Euclides exato.
 * @param a Primeiro polinômio.
 * @param b Segundo polinômio.
 * @return MDC mônico dos dois polinômios.
 */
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
          rem[idx] = canon_rat_sub(rem[idx], canon_rat_mul(factor, b[j]));
      }
      trim_high(rem);
    }
    if (rem.size() == b.size() && !rem.back().is_zero()) {
      // grau igual sobrou: um passo de eliminação a mais resolve (lead/lead_b constante)
      const Rational factor = *canon_rat_div(rem.back(), lead_b);
      for (std::size_t j = 0; j < b.size(); ++j)
        rem[j] = canon_rat_sub(rem[j], canon_rat_mul(factor, b[j]));
      trim_high(rem);
    }
    if (rem.empty()) { a.swap(b); break; }
    a.swap(b);
    b.swap(rem);
  }
  return monic(a);
}

/**
 * @details Divide um polinômio denso por outro, com quociente e resto.
 * @param a Dividendo.
 * @param b_source Divisor.
 * @return Quociente e resto, ou std::nullopt quando deg(a) < deg(b) ou o divisor for zero.
 */
std::optional<DivWithRemainder> poly_div(const Dense& a, const Dense& b_source) {
  // Laço euclidiano ÚNICO em internal/poly_divrem.hpp (compartilhado com
  // polynomial.cpp::pv_divrem sobre KFrac). Contrato histórico preservado:
  // divisor zero ou deg(a) < deg(b) -> nullopt (o núcleo devolve quociente
  // vazio nesse caso; quociente vazio legítimo é impossível com deg(a) >= deg(b)).
  const auto result = internal::poly_divrem_dense(
      a, b_source,
      [](const Rational& x, const Rational& y) { return canon_rat_div(x, y); },
      [](const Rational& x, const Rational& y) { return std::optional<Rational>{canon_rat_sub(x, y)}; },
      [](const Rational& x, const Rational& y) { return std::optional<Rational>{canon_rat_mul(x, y)}; },
      [](const Rational& x) { return x.is_zero(); }, Rational(0LL));
  if (!result || result->first.empty()) return std::nullopt;
  DivWithRemainder out;
  out.quotient = std::move(result->first);
  out.remainder = std::move(result->second);
  return out;
}

/**
 * @details Divide um polinômio denso por outro exigindo divisão exata.
 * @param a Dividendo.
 * @param b Divisor.
 * @return Quociente, ou std::nullopt quando a divisão não é exata.
 */
std::optional<Dense> poly_exact_quotient(const Dense& a, const Dense& b) {
  const auto division = poly_div(a, b);
  if (!division || !division->remainder.empty()) return std::nullopt;
  if (division->quotient.empty()) return std::nullopt;
  return division->quotient;
}

}  // namespace densepoly
}  // namespace symmath
