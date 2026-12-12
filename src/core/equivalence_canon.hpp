// equivalence_canon.hpp — normalizador polinomial PRIVADO do módulo core-integrity.
//
// NÃO é API pública: vive em src/core/ e só equivalence.cpp o consome. A regra dura de
// dependência (core não pode subir para algebra) obriga este normalizador a ser autocontido:
// usa apenas core (Expression/Rational/Integer/Assumptions), nunca src/algebra.
//
// MODELO:
//   * um POLINÔMIO canônico é um mapa ordenado monômio -> coeficiente Rational exato;
//   * um MONÔMIO é um vetor ordenado de pares (chave-átomo, expoente inteiro >= 0);
//   * ÁTOMOS são folhas indistinguíveis pelo núcleo: Symbol, Constant e aplicação Fn
//     (a identidade da função + seus argumentos entram na chave, então sin(x) != sin(y));
//   * literais Rational são coeficientes; qualquer outra forma (Numeric, Lambda, Apply,
//     Hold, List, Derivative, Extended, Piecewise, Inactive, RootOf, Complex, expoente
//     fraco/negativo...) NÃO é polynomializável e devolve std::nullopt — ausência honesta,
//     nunca palpite.
#pragma once

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {

// Orçamento local de trabalho: cada operação canônica desconta unidades; esgotado, o
// normalizador aborta com nullopt ("não sei") em vez de rodar indefinidamente.
struct CanonBudget {
  std::size_t limit = 4096;
  std::size_t used = 0;
};

// Desconta `units`; false quando o teto foi atingido (chamador deve abortar).
bool canon_budget_spend(CanonBudget& budget, std::size_t units);

using MonoKey = std::vector<std::pair<std::string, int>>;   // ordenado por chave-átomo
using CanonPoly = std::map<MonoKey, Rational>;              // monômio -> coeficiente

bool canon_is_zero(const CanonPoly& poly);                  // polinômio identicamente nulo

// Normaliza `expr` como polinômio sob as hipóteses dadas. std::nullopt quando a forma não é
// polynomializável ou o orçamento esgota — quem chama decide o fallback honesto.
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget);

CanonPoly canon_poly_add(const CanonPoly& left, const CanonPoly& right);
CanonPoly canon_poly_sub(const CanonPoly& left, const CanonPoly& right);
// Produto distributivo com gasto de orçamento (expansão pode explodir; o budget contém).
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        CanonBudget& budget);

}  // namespace symmath