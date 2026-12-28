// =============================================================================
// RECURRENCE — solve_linear_recurrence: recorrências lineares com coeficientes
// constantes (SPRINT-2 F3; D1 cap 6, Thm 6.8 + §6.3–6.4; docs/livros/
// insights_fundamentos_features.md P1).
//
// MESMA ÁLGEBRA do dsolve de coeficientes constantes (ode_exact): polinômio
// CARACTERÍSTICO montado dos coeficientes da regra, raízes RACIONAIS exatas por
// varredura completa (teorema da raíz racional), constantes fixadas pelas condições
// iniciais via linear_solve (linalg existente — sem segunda verdade aritmética) e
// VERIFICAÇÃO POR SUBSTITUIÇÃO: os primeiros termos são gerados EXATAMENTE pela
// própria recorrência e comparados à forma fechada publicada (mesmo padrão do gate
// de resíduo de EDO; terms_checked visível — nunca além do que foi fechado).
//
// HONESTIDADE ESTRUTURAL:
//   * par complexo conjugado de ORDEM 2: forma polar exata
//     A·ρ^n·cos(n·θ) + B·ρ^n·sin(n·θ) com θ = acos(α/ρ), verificada em Q(√D);
//     par complexo de ORDEM 3 com raiz racional simples s: forma polar
//     A·ρ^n·cos(n·θ) + B·ρ^n·sin(n·θ) + C·s^n, verificada em Q(√D);
//     par complexo em ordem >= 4 segue fora da fatia: nenhuma forma fechada é
//     inventada, e a PERIODICIDADE (quando existe) é MEDIDA por repetição de pares
//     na geração exata (ExhaustiveEnumeration — pin Ex 6.10 omega período 6);
//   * forcante polinomial P(n) e geométrico-polinomial P(n)·sⁿ (coeficientes
//     exatos em Q, via ForcingTerm::polynomial_coefficients; s = base
//     racional != 0, != 1 no caso geométrico) em ordem 1 e 2, e ordem 3
//     somente polinômio puro (base 1): particular por
//     coeficientes indeterminados com ansatz n^m·sⁿ·Q(n) — m = multiplicidade
//     da raiz s na charpoly (ressonância; base 1 é o caso puro, m = mult. de
//     1) — somado à forma homogênea, com as condições iniciais deslocadas
//     pelo particular; geométrico-polinomial de ordem >= 3, qualquer canal
//     polinomial de ordem >= 4, coefficient junto com polinômio e forcing
//     fora da família c·sⁿ => recusa NOMEADA
//     append-only, jamais silêncio. s não-racional é inexpressível: base é
//     Rational por tipo;
//   * Pitfall do livro (Ex 6.18): as condições iniciais se aplicam à solução COMPLETA
//     u_n + particular — o sistema linear aqui usa exatamente essa composição.
// =============================================================================
#pragma once

#include "symmath/core/api.hpp"

#include <optional>
#include <vector>

#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/proof_origin.hpp"       // [SPRINT-2/F1] origem da validação
#include "symmath/core/rational_value.hpp"

namespace symmath {

/// Forcante familiar Q(n)·sⁿ nesta fatia. Dois canais, exclusivos:
///   * `polynomial_coefficients` vazio (legado): Q(n) = CONSTANTE `coefficient`
///     c, ou seja f(n) = c·sⁿ (caso s=1 é constante pura; Hanoi e Ex 6.18 caem
///     aqui). c = 0 equivale a ausência de forcing;
///   * `polynomial_coefficients` não vazio (canal polinomial): f(n) = P(n)·sⁿ
///     com P(n) = Σ_i polynomial_coefficients[i]·n^i em coeficientes ASCENDENTES
///     exatos em Q. Nesta fatia `coefficient == 0`; ordem 1 e 2 aceitam
///     puro e geométrico-polinomial, e ordem 3 somente polinômio puro;
///     `base == 1` é P(n) puro e `base != 1` (racional, não nula) é
///     o geométrico-polinomial P(n)·sⁿ. Coefficient junto com polinômio,
///     geométrico-polinomial de ordem >= 3 ou qualquer canal polinomial de
///     ordem >= 4 é recusa nomeada `ForcingUnsupported`. Polinômio
///     identicamente nulo equivale a ausência de forcing.
struct ForcingTerm {
  Rational coefficient;   // c ≠ 0 publicado; c = 0 equivale a ausência de forcing
  Rational base{Rational(1LL)};   // s da parte geométrica sⁿ (1 quando puro constante)
  std::vector<Rational> polynomial_coefficients;  // vazio => canal legado c·sⁿ
};

/// Spec estruturado da recorrência: a_n = c₁·a_{n−1} + … + c_k·a_{n−k} + f(n).
/// `coefficients` segue a ORDEM DO LIVRO: índice 0 multiplica a_{n−1}, índice j
/// multiplica a_{n−(j+1)} (Ex 6.9: aₙ=aₙ₋₁+6aₙ₋₂ ⇒ {1, 6}).
struct RecurrenceSpec {
  std::vector<Rational> coefficients;          // c₁..c_k (k = ordem; vazio => InvalidArgument)
  std::optional<ForcingTerm> forcing;          // ausente => homogênea
  std::vector<Expression> initial_values;      // a₀, a₁, … (racionais exatos; k valores)
};

/// Veredito tipado (append-only; canal enum + *_name(), norma da matriz normativa §4).
enum class RecurrenceVerdict {
  Solved,                     ///< forma fechada publicada E verificada por substituição
  InitialCountMismatch,       ///< #condições ≠ ordem declarada (recusa de entrada)
  OrderUnsupported,           ///< ordem 0 ou coefficients vazios (recusa de entrada)
  CharacteristicRootsIncomplete,  ///< sobra factor irracional/complexo na charpoly: bases
                                  ///  n^i·r^n não enumeráveis nesta fatia — ausência nomeada
  LinearSystemUndetermined,   ///< sistema das condições indeciso em Q (nunca palpite)
  NonRationalInitialValue,    ///< alguma condição inicial não dobra em Rational exato (recusa)
  ForcingUnsupported,         ///< forcing polinomial fora da fatia (ordem >= 4, ou
                              ///  geométrico-polinomial de ordem >= 3, ou coefficient junto
                              ///  com polinômio; s != 1 é suportado em ordem 1 e 2, e
                              ///  polinômio puro também em ordem 3)
};

/**
 * @details Devolve o literal ASCII canônico do veredito de uma recorrência linear.
 * @param verdict veredito a nomear
 * @return literal ASCII do veredito; "?" para valor fora da tabela.
 */
SYMMATH_API const char* recurrence_verdict_name(RecurrenceVerdict verdict);

struct RecurrenceSolutionResult {
  RecurrenceVerdict verdict = RecurrenceVerdict::OrderUnsupported;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;   // ver doc: Solved fecha VerificationBySubstitution

  Expression closed_form;              // a_n em símbolo livre "n"; NULL quando não fechado
  std::vector<Rational> generated_terms;   // termos exatos gerados pela PRÓPRIA recorrência
                                           //   (a₀.. até o limite de verificação — evidência)
  bool rule_verified = false;          // true <=> substituição na regra fechou nos termos gerados
  std::size_t terms_checked = 0;       // até onde a forma fechada foi comparada (visível)

  /// Período PURA detectado por repetição do par (a₀,a₁) na geração exata; presente
  /// mesmo sem forma fechada (pin Ex 6.10 ω período 6). Ausente => não detectado no
  /// limite buscado (não-existência NÃO é alegada — honestidade por ausência).
  std::optional<long long> period;
};

/**
 * @details Resolve a recorrência linear de coeficientes constantes a_n = Σ cⱼ·a_{n−j} + f(n), com as condições iniciais a₀..a_{k−1} dadas, publicando a forma fechada somente quando verificada por substituição. f(n) é c·sⁿ (canal legado) ou um polinômio P(n) exato em Q (ordem 1, 2 e 3) ou um geométrico-polinomial P(n)·sⁿ com s racional != 1 (ordem 1 e 2), por coeficientes indeterminados com ansatz n^m·sⁿ·Q(n) (m = multiplicidade da raiz s; base 1 é o polinômio puro).
 * @param spec especificação da recorrência, incluindo coeficientes, forcante e condições iniciais
 * @return resultado com veredito tipado, forma fechada quando fechada e termos gerados exatos para verificação.
 */
SYMMATH_API RecurrenceSolutionResult solve_linear_recurrence(const RecurrenceSpec& spec);

/// Veredito tipado da equação diofantina linear de duas incógnitas (append-only).
enum class DiophantineVerdict {
  Solved,       ///< forma paramétrica completa publicada (x0,y0 + passos)
  NoSolution,   ///< gcd(a,b) não divide c: sem solução inteira
  Degenerate,   ///< a=b=0 e c=0: toda par inteira é solução (sem passo único)
};

/**
 * @details Devolve o literal ASCII canônico do veredito diofantino.
 * @param verdict veredito a nomear
 * @return literal ASCII do veredito; "?" para valor fora da tabela.
 */
SYMMATH_API const char* diophantine_verdict_name(DiophantineVerdict verdict);

struct DiophantineSolution {
  DiophantineVerdict verdict = DiophantineVerdict::NoSolution;
  FailureKind failure = FailureKind::None;
  ProofOrigin origin = ProofOrigin::Unverified;  ///< Solved fecha ExactComputation

  Integer gcd_value;                 ///< d = gcd(a,b) >= 0 (0 somente quando a=b=0)
  Integer particular_x;               ///< solução particular x0
  Integer particular_y;               ///< solução particular y0
  Integer step_x;                     ///< passo de x: x = x0 + step_x * t
  Integer step_y;                     ///< passo de y: y = y0 + step_y * t
  Expression x_expression;            ///< x0 + step_x * t em símbolo "t" (Solved)
  Expression y_expression;            ///< y0 + step_y * t em símbolo "t" (Solved)
};

/**
 * @details Resolve a equação diofantina linear a·x + b·y = c em inteiros.
 * @param a coeficiente de x (Integer exato)
 * @param b coeficiente de y (Integer exato)
 * @param c termo independente (Integer exato)
 * @return solução paramétrica completa x = x0 + (b/d)·t, y = y0 − (a/d)·t, t ∈ ℤ,
 *   com d = gcd(a,b) (Euclides estendido em Integer); recusa nomeada quando d ∤ c.
 */
SYMMATH_API DiophantineSolution solve_diophantine_linear(const Integer& a, const Integer& b,
                                                         const Integer& c);

}  // namespace symmath