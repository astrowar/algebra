// poly_divrem.hpp — divisão euclidiana densa ÚNICA sobre polinômios univariados.
//
// Antes viviam duas cópias do MESMO laço (T6/SC-01): densepoly::poly_div sobre
// Rational e polynomial.cpp::pv_divrem sobre KFrac (frações de CanonPoly),
// diferindo apenas nas operações de coeficiente e nos tetos (CanonBudget).
// O laço vive aqui, parametrizado nas operações; cada dono mantém sua
// semântica de borda:
//
//   * divisor identicamente zero -> nullopt (ausência honesta);
//   * deg(a) < deg(b): este núcleo devolve quociente vazio + resto = a;
//     densepoly::poly_div mapeia isso para nullopt (contrato histórico);
//   * operações que falham (divisão por zero / orçamento) propagam nullopt.
//
// Operações: div/sub/mul devolvem std::optional<Coeff>; is_zero decide o grau.
// A subtração escreve em `remainder` por índice `power - bottom + j`, idêntico
// nos dois laços originais.
#pragma once

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace symmath {
namespace internal {

/**
 * @details Divide dois polinômios densos univariados por eliminação euclidiana, usando operações de coeficiente fornecidas.
 * @param a Dividendo, com coeficientes ascendentes.
 * @param b Divisor, com coeficientes ascendentes.
 * @param div Operação de divisão de coeficientes, devolvendo optional.
 * @param sub Operação de subtração de coeficientes, devolvendo optional.
 * @param mul Operação de multiplicação de coeficientes, devolvendo optional.
 * @param is_zero Predicado que decide se um coeficiente é zero (define os graus).
 * @param zero Coeficiente zero usado para inicializar o quociente.
 * @return Par (quociente, resto), ou std::nullopt quando o divisor é identicamente zero ou alguma operação de coeficiente falha.
 * @note Quando deg(a) < deg(b), devolve quociente vazio e resto igual a `a`.
 */
template <typename Coeff, typename Div, typename Sub, typename Mul, typename IsZero>
std::optional<std::pair<std::vector<Coeff>, std::vector<Coeff>>>
poly_divrem_dense(const std::vector<Coeff>& a, const std::vector<Coeff>& b, Div div, Sub sub,
                  Mul mul, IsZero is_zero, const Coeff& zero) {
  const auto degree = [&](const std::vector<Coeff>& poly) {
    for (long long i = static_cast<long long>(poly.size()) - 1; i >= 0; --i)
      if (!is_zero(poly[static_cast<std::size_t>(i)])) return i;
    return -1LL;
  };
  const long long top = degree(a);
  const long long bottom = degree(b);
  if (bottom < 0) return std::nullopt;
  if (top < bottom) return std::make_pair(std::vector<Coeff>{}, a);
  std::vector<Coeff> remainder = a;
  std::vector<Coeff> quotient(static_cast<std::size_t>(top - bottom) + 1, zero);
  for (long long power = top; power >= bottom; --power) {
    const auto factor = div(remainder[static_cast<std::size_t>(power)], b[static_cast<std::size_t>(bottom)]);
    if (!factor) return std::nullopt;
    quotient[static_cast<std::size_t>(power - bottom)] = *factor;
    for (long long j = 0; j <= bottom; ++j) {
      const auto term = mul(*factor, b[static_cast<std::size_t>(j)]);
      if (!term) return std::nullopt;
      const auto next = sub(remainder[static_cast<std::size_t>(power - bottom + j)], *term);
      if (!next) return std::nullopt;
      remainder[static_cast<std::size_t>(power - bottom + j)] = *next;
    }
  }
  const auto trim = [&](std::vector<Coeff>& poly) {
    while (!poly.empty() && is_zero(poly.back())) poly.pop_back();
  };
  trim(quotient);
  trim(remainder);
  return std::make_pair(std::move(quotient), std::move(remainder));
}

}  // namespace internal
}  // namespace symmath
