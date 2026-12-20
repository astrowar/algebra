// solve_detail.hpp — primitivas polinomiais do solver EXATO (unidade privada interna).
//
// NAO e API publica. Consumido por src/solver/solve.cpp (solver-symbolic) e por
// src/linalg/eigen.cpp (autovalores ate grau 2 usam o MESMO machinery de raizes, conforme
// registrado em API.md). Toda aritmetica passa por canon_rat_* (internal/poly_canon) e toda
// normalizacao polinomial por canon_polynomial — nenhuma segunda verdade vive aqui.
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "internal/sqrt_detail.hpp"   // [D6-move] shared exact-sqrt primitives (forwarding below)
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {
namespace solver_detail {

// Polinomio univariado denso: coeficientes em grau CRESCENTE; vazio == identicamente zero.
using DensePoly = std::vector<Rational>;

// Raiz de um polinomio de grau >= 1 com todos os coeficientes racionais.
struct RootFinding {
  std::vector<Expression> roots;   // ordem deterministica (ver solve.cpp)
  FailureKind failure = FailureKind::None;
  // true quando o conjunto é PARTCIAL por construção (ex.: Cardano de delta<0 devolve só a
  // raiz real; o par complexo conjugado é gap D28). Quem consome deve reportar status!=Complete.
  bool partial = false;
};

// Exact square root of a rational when it exists (num and den both perfect squares).
// [D6-move] Pure relocation: implementation now lives in src/internal/sqrt_detail.*; the forwarding
// alias below preserves the legacy solver_detail name with byte-identical behavior while foreign
// WIP call sites (src/calculus/integ_detail.cpp, paused) stay untouched. Alias removal is queued
// with that migration (registered as blocked-with-reason in the D6-move fragment).
inline std::optional<Rational> exact_sqrt(const Rational& value) {
  return detail::exact_sqrt(value);
}

// Integer floor square root by Newton over arbitrary Integer (no int64 on the path).
// [D6-move] Same pure relocation and forwarding policy as exact_sqrt above.
inline Integer isqrt_floor(const Integer& value) { return detail::isqrt_floor(value); }

// Divisores POSITIVOS de |value| em ordem crescente, com teto de tentativas (ResourceLimit
// estourado devolve nullopt — ausencia honesta, nao lista truncada disfarçada).
std::optional<std::vector<Rational>> divisor_candidates(const Integer& value, std::size_t limit);

// coeff * sqrt(radicand) como Arvore: coeffs == 0 -> nulo; radicand == 0 -> canon(expr);
// coeffs == +-1 sem numeral espurio. Unica construcao de radicais RACIONAIS deste modulo.
// ALG-03: sai na forma CANONICA c*sqrt(r) com r livre de fatores quadrados perfectos
// (radicand 8 + coeff 1/2 => sqrt(2); radicand 12 + coeff 1/2 => sqrt(3)); quadrados
// perfeitos continuam saindo racionais puros via exact_sqrt. Radicais SIMBOLICOS (discriminante
// parametrico de SLD-02, abaixo) nao passam por aqui: sqrt(u) simbolico mantem u intacto —
// nao ha fatoracao de quadrados perfeita decidivel em Q(parametros).
std::optional<Expression> signed_sqrt(const Rational& coeff, const Rational& radicand);

// Formula quadratica exata para a x^2 + b x + c (a != 0): raizes racionais, radicales ou
// complexas (complex_number). Filtragem por dominio é papel do chamador.
std::vector<Expression> quadratic_roots(const Rational& a, const Rational& b, const Rational& c);

// SLD-02 — Bhaskara SIMBOLICO: le expr como A*x^2 + B*x + C com coeficientes Expressões LIVRES
// de var (simbolos/parametros ou racionais). Fecha apenas quando o grau em x e exatamente 2 e a
// lider A nao e estruturalmente zero; ai devolve as duas formas fechadas em ordem deterministica
// (sinal - primeiro, depois +): (-B -+ sqrt(B^2 - 4AC)) / (2A), radiceis simbolicos intocados
// (sem segunda verdade de radical: a fabrica core sqrt(e) e o unico construtor). Nullopt fora
// do caso (ausencia honesta: lider possivelmente zero sem hypothesis, grau diferente de 2,
// termo fora do polinomio em x) — o chamador preserva a ausencia anterior.
std::optional<std::vector<Expression>> parametric_quadratic_roots(const Expression& expr,
                                                                 const Expression& var);

// Regressão SOLV-002 — conditions do caminho FORMAL paramétrico (sem hypotheses): a fórmula
// divide por 2A e todo Symbol livre na lider A pode degenerar a equação (A=0). Publicamos
// Nonzero(A) para que status Complete cubra o valor especial de parâmetro (contrato do header).
// Sem símbolos na lider a quadrática é irredutivelmente quadrática ⇒ conditions vazias lícitas.
// nullopt fora da leitura paramétrica quadrática (o chamador preserva o desfecho anterior).
std::optional<Assumptions> parametric_formal_conditions(const Expression& expr,
                                                       const Expression& var);

// [F1-2 sub-lote POLY] Linear simbólico grau-1 — caso degenerado da Bhaskara formal (SLD-02):
// lê expr como A·x+B com coeficientes Expressões LIVRES de var; fecha apenas quando o grau em x
// é exatamente 1 e a lider A não é estruturalmente zero. Devolve a raiz única (-B)/A montada
// pelos operadores canônicos do core MAIS as conditions: Nonzero(A) quando A menciona símbolo
// livre (caso degenerado A=0 coberto, DEC-09=A coerente com SOLV-002); vazio quando a lider é
// literal (não-nulidade já provada por aritmética). nullopt fora do caso — quem chama preserva
// a ausência anterior intacta (Bhaskara grau-2, dobra trig, NotSupported honesto).
struct ParametricLinearRoot {
  Expression root;        // (-B)/A em operadores canônicos (forma estrutural única)
  Assumptions conditions; // Nonzero(lider) quando há símbolo livre; vazio caso contrário
};
std::optional<ParametricLinearRoot> parametric_linear_root(const Expression& expr,
                                                          const Expression& var);

// Cardano PARAMETRICO (grau exatamente 3, coeficientes Expressoes livres de var): depressa
// t = x + B/3A e formula generica u+v, omega*u + omega^2*v, omega^2*u + omega*v com
// v = -p/3u (consistencia uv = -p/3 por construcao). Sem sign-do-discriminante (parametro
// livre): as tres formas fechadas sao publicadas e o chamador marca Unknown sob Real.
// Nullopt fora do caso (grau != 3, lider estruturalmente zero/ausente, termo fora do polinomio).
struct ParametricPolynomialRoots {
  std::vector<Expression> roots;   // tres formas fechadas (ou uma, se raiz tripla p=q=0)
  Assumptions conditions;          // Nonzero(lider) quando ha simbolo livre / Numeric nela
};
std::optional<ParametricPolynomialRoots> parametric_cubic_roots(const Expression& expr,
                                                          const Expression& var);

// Quártico PAR paramétrico A4*x^4 + A2*x^2 + A0 = 0 via y = x^2 (Bhaskara paramétrica em y,
// x = ±sqrt(y) por raiz). Nullopt fora do caso (grau ímpar, grau != 4, lider zero/ausente).
std::optional<ParametricPolynomialRoots> parametric_even_quartic_roots(
    const Expression& expr, const Expression& var);

// [F1-1 sub-lote POLY] Equações RACIONAIS simples: leitura reducente de uma diferença
// lhs−rhs como função racional exato (dono único: canon_rational_form/CONS-01) + coleta
// genérica dos denominadores originais da AST (padrão anti-SOLV-003: bases de potências de
// expoente inteiro negativo, primeira-aparição, teto honesto — nunca lookup de forma famosa).
// Semântica dos campos:
//   * zero_denominator: algum denominador coletado é LITERALMENTE zero ⇒ domínio classicamente
//     vazio por construção (quem chama publica recusa explícita, jamais silencia);
//   * numerator: P(x) denso em grau crescente restrito ao átomo var (coeficientes racionais);
//     VAZIO <=> P≡0 (identidade racional nos domínios); nullopt <=> não redutiveis a polinômio
//     em var (átimos livres extras/tetos) — quem chama preserva a camada anterior intacta;
//   * denominators: denominadores originais (ordem de primeira aparição) para publicar as
//     condições nonzero(denom_i) do domínio da solução.
struct RationalEquationForm {
  bool zero_denominator = false;
  std::optional<DensePoly> numerator;
  std::vector<Expression> denominators;
};
std::optional<RationalEquationForm> rational_equation_form(const Expression& difference,
                                                           const Expression& var);

// N1/OPCAO_B — CASUS por sign-do-discriminant sob hypotheses explicitas. Exige no canal de
// conditions: Nonzero(lider A), Real(cada simbolo livre dos coeficientes) e uma claim
// Greater/Less/Equal casando D = B^2 - 4AC com zero ate normalizacao polinomial (ou D ≡ 0).
// Devolve as raizes fechadas do casus (D>0 par generico; D=0 raiz dupla; D<0 par conjugado
// Complex) MAIS as hypothesis consumidas para publicar. nullopt quando nenhuma claim aplicavel
// existe — o chamador entao preserva o comportamento formal+Unknown de SLD-02 intacto.
struct CasedQuadratic {
  std::vector<Expression> roots;   // par/dupla fechada conforme o casus
  Assumptions conditions;          // hypothesis declaradas consumidas (nonzero + real + sign)
};
std::optional<CasedQuadratic> cased_quadratic_roots(const Expression& expr, const Expression& var,
                                                    const Assumptions& assumptions);

// Normaliza `expr` como polinômio na variável `var`: nullopt quando há outro átomo
// (parametro/transcendental) ou forma nao polynomializavel. Coeficientes sempre Rationais.
std::optional<DensePoly> univariate_coeffs(const Expression& expr, const Expression& var,
                                           const Assumptions& assumptions);

// --- [SLD-03] Normalizacao e parts de RootOf (unidade privada; ZERO superficie publica nova) ---

// Forma canonica do polinomio caracterizador de uma familia RootOf: MÔNICO exato (divide pelo
// lider via canon_rat_div). nullopt quando o lider e zero (politinomio degenerado).
std::optional<DensePoly> normalize_monic(DensePoly poly);

// Parts minimas de um no RootOf(p, k): operandos tipados com indice integral exato.
struct RootOfParts {
  Expression polynomial;
  long long index = 0;
};
std::optional<RootOfParts> root_of_parts(const Expression& node);

// Grau do polinomio sob RootOf: exige UM unico atomo-livre (a incognita); forma fora do
// dominio polynomial => nullopt (ausencia honesta, nunca palpite).
std::optional<long long> root_of_degree(const Expression& node);

// Residuo EXATO de candidato racional: p(c) por Horner rationais decide Zero/NonZero sem
// tolerancia; forma nao polynomializavel => Undecided (ausencia honesta).
enum class PolynomialResidue { IsZero, IsNonZero, Undecided };
PolynomialResidue rational_residual_status(const Expression& expr, const Expression& var,
                                           const Rational& candidate);

// Dedup canonico entre duas familias RootOf: compara os polinominhos MONICIZADOS + aparados.
// Identical exige tambem o mesmo indice; SamePolynomial ignora o indice (mesma familia formal);
// Different prova familias distintas; Undecided = alguma parte fora do dominio.
enum class RootOfComparison { Identical, SamePolynomial, Different, Undecided };
RootOfComparison compare_root_of_families(const Expression& left, const Expression& right);

// Horner exato: valor do polinômio em x (grau crescente).
Rational poly_value(const DensePoly& poly, const Rational& x);

// Division por (x - root): quociente quando o resto é EXATAMENTE zero; caso contrario nullopt.
std::optional<DensePoly> deflate_by_root(DensePoly poly, const Rational& root);

}  // namespace solver_detail
}  // namespace symmath