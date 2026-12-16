// expand_factor_detail.hpp — helpers privados do módulo algebra-expand-factor.
//
// Tudo que expand/factor precisam além da superfície pública vive AQUI, sempre construído sobre
// internal/poly_canon (forma canônica única: mapa monômio->coeficiente Rational). Este arquivo
// NÃO reimplementa esse mapa: normaliza via canon_polynomial e reconstrói expressões concretas a
// partir do CanonPoly + registro de átomos. A aritmética racional local é escalar (conteúdo de
// Gauss, raiz quadrada exata de Inteiros), não estrutural.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

#include "internal/poly_canon.hpp"

namespace symmath {
namespace ef {

// Teto local de unidades de orçamento por operação (contém explosão combinatória; estouro aborta
// a expansão parcial de forma honesta, nunca vira reject — limitação não é entrada inválida).
inline constexpr std::size_t kDefaultBudget = 65536;

// Polinômio canônico + registro dos átomos concretos que ele referencia (chave -> Expression).
struct NormalizedPolynomial {
  CanonPoly poly;
  CanonAtoms atoms;
};

// Normaliza com budget próprio; nullopt quando a forma não é polynomializável ou o orçamento
// estoura (ausência honesta — quem chama decide o fallback).
std::optional<NormalizedPolynomial> normalize(const Expression& expr, const Assumptions& assumptions);

// Reconstrói a expressão concreta do polinômio canônico. Expression() quando alguma chave de
// átomo não está no registro (nunca chute: sem registro não há reconstrução).
Expression rebuild(const CanonPoly& poly, const CanonAtoms& atoms);

// Escalares reutilizados por factor.cpp (conteúdo/primitiva e divisão exata).
Rational content_of(const CanonPoly& poly);            // conteúdo de Gauss > 0 (poly != 0)
CanonPoly scale_poly(const CanonPoly& poly, const Rational& factor);
Rational reciprocal(const Rational& r);                // 1/r; r != 0 garantido pelo chamador
Rational scale_coefficient(const Rational& coeff, const Rational& factor);

// Um fator com multiplicidade. `poly` usa sempre as chaves-átomo do registro original.
struct FactorPiece {
  CanonPoly poly;
  long long exponent = 1;
};

// Resultado completo: conteúdo racional (sinal já dobrado no conteúdo) + fatores primitivos.
struct FactorResult {
  Rational content = Rational(static_cast<long long>(1));
  std::vector<FactorPiece> pieces;
};

// Fatoração sobre Q: conteúdo + try-division por raízes racionais (univariadas) + diferença de
// quadrados (multivariada). nullopt quando o polinômio é identicamente nulo OU quando a busca
// foi INTERROMPIDA POR ORÇAMENTO no meio do caminho ([ALG-BUDGET-PARTIAL] — COR-02:
// truncamento jamais se publica como fatoração completa; ausência nomeada > peça parcial).
// LIMITES NÃO-ORÇAMENTO (grau/coeficientes fora de alcance, teto de candidatos por estágio,
// profundidade de diferenças) seguem devolvendo a forma remanescente como irredutível —
// são cotas declaradas do algoritmo, não interrupções silenciosas.
// [SHC-195] When `abort_reason` is non-null, the first non-budget scan-abort class encountered
// during the scan is recorded through it as a named diagnostic literal
// (`coefficient_outside_long_long`, `root_candidate_cap_exceeded`, `degree_ceiling_exceeded`);
// it remains null otherwise. This lets the report-channel sibling (`factor_report`) name
// interrupted scans instead of presenting a partial result as a complete factorization over Q.
// Control flow and return values are unchanged: non-budget ceilings still publish the remaining
// form as irreducible for the pure APIs (byte-identical legacy behavior).
std::optional<FactorResult> factorize(const CanonPoly& poly, CanonBudget& budget,
                                      const char** abort_reason = nullptr);

}  // namespace ef
}  // namespace symmath