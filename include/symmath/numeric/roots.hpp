// Raízes por método numérico — o que tem garantia e o que não tem.
//
// A distinção vem da própria Wolfram: NSolve devolve o conjunto COMPLETO de raízes de um polinômio,
// enquanto FindRoot devolve UMA testemunha dependente do ponto inicial (Cos, Sin e Log convergem para
// raízes diferentes conforme o início). Aqui isso é tipo, não documentação: RootsResult carrega
// `complete` e FindRootResult não promete nada além da testemunha.
//
// O único caminho com prova é find_root_bracketed: mudança de sinal em [a,b] mais continuidade dá
// bisseção racional com cota rigorosa. Os demais são Estimated/Unknown por construção.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/frontier_report.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/solve.hpp"   // ClosedFormPolicy; ver nota sobre direção de dependência

namespace symmath {

struct RootsResult {
  std::vector<ComplexApproximation> roots;
  // ADITIVO (gap F10/varredura): multiplicidade de CADA entrada de `roots`, na MESMA ordem.
  // Raízes exatas (erro zero) têm multiplicidade computada por divisão sintética sobre o polinômio
  // original; testemunhas aproximadas contam como 1. Completude agora vale quando a SOMA das
  // multiplicidades == grau (cobre raízes múltiplas, ex.: (x-1)² completa com multiplicity 2).
  std::vector<long long> multiplicities;
  // ADITIVO (sistemas): pontos multivariados — uma entrada por vetor de coordenadas na ordem de
  // `variables` de n_roots_system. Vazio quando o problema é univariado (use `roots`) ou ausente.
  std::vector<std::vector<ComplexApproximation>> points;
  // true significa que o número de raízes encontradas == grau do polinômio, PROVADO
  // (Σ multiplicidades == grau após deflation); formas fora do alcance devolvem ausência com motivo.
  bool complete = false;
  NumericStatus status = NumericStatus::NotConverged;
  FailureKind failure = FailureKind::NotSupported;
  // [P1-b/Lote-2 APPEND-ONLY] Causa TIPADA da incompletude quando as varreduras COMPLETARAM
  // dentro do orçamento mas restou massa fora do alcance do método (ex.: par conjugado não
  // gaussiano-racional ⇒ "non_gaussian_root_pair", literal canônico da failure_matrix).
  // nullptr quando não há causa a declarar (recursos esgotados carregam failure/status próprios;
  // completude provada não declara nada).
  FailureDetail reason = FailureDetail::None;

  /**
   * @details Verifica se a varredura concluiu dentro do orçamento sem falha.
   * @return true quando status é Converged e failure é None.
   * @note Completude é o campo complete, não esta leitura.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

// Ponto de partida para busca local. [Lote-0/§5.0] Escopo ATUAL: `start` PRECISA dobrar em Rational
// — um start complexo NÃO é descartado silenciosamente (bug medido antes desta linha: a parte
// imaginária caía fora e o Newton partia de 0); vira RECUSA NOMEADA "find_root_start_not_rational".
// O Newton em Q(i) genuíno é a fase P2b (docs/analise_complex_como_valor.md §5.1).
struct StartPoint {
  Expression variable;
  Expression start;
};

struct FindRootResult {
  std::vector<ComplexApproximation> point;
  NumericStatus status = NumericStatus::NotConverged;
  long long iterations = 0;
  long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  // [Lote-0/§5.0 docs/analise_complex_como_valor] Canal de MOTIVO nomeado da recusa (precedente
  // FrontierReport): literal canônico da matriz normativa (core/failure_matrix.hpp, append-only)
  // ou nullptr quando não há recusa de entrada. APPEND-ONLY no fim do agregado.
  FailureDetail reason = FailureDetail::None;

  /**
   * @details Verifica se a busca de raiz convergiu sem falha tipada.
   * @return true quando status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

/**
 * @details Encontra as raízes de um polinômio univariado.
 * @return RootsResult com as raízes encontradas, multiplicidades, completude e status.
 * @note complete é verdadeiro somente quando a soma das multiplicidades iguala o grau.
 */
SYMMATH_API RootsResult n_roots(const Expression& polynomial, const Expression& variable,
                               ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects,
                               const NumericOptions& options = {});

/**
 * @details Encontra as raízes de um sistema de polinômios.
 * @return RootsResult com os pontos multivariados, completude e status.
 * @note A redução é coordenada por variável; formas fora do alcance devolvem ausência.
 */
SYMMATH_API RootsResult n_roots_system(const std::vector<Expression>& polynomials,
                                      const std::vector<Expression>& variables,
                                      const NumericOptions& options = {});

/**
 * @details Encontra uma testemunha de raiz a partir dos pontos iniciais.
 * @param starts pontos iniciais, um por variável.
 * @return FindRootResult com o ponto encontrado, iterações e status.
 * @note Ponto inicial não racional é recusa nomeada "find_root_start_not_rational".
 */
SYMMATH_API FindRootResult find_root(const std::vector<Expression>& equations_or_functions,
                                     const std::vector<StartPoint>& starts,
                                     const NumericOptions& options = {});

/**
 * @details Encontra uma raiz por bisseção num intervalo com sinal trocado.
 * @param lower extremidade inferior racional.
 * @param upper extremidade superior racional.
 * @return FindRootResult com a testemunha e cota rigorosa quando verificada.
 * @note É o único resultado rigoroso do módulo; exige lower < upper e sinais trocados nas bordas.
 */
SYMMATH_API FindRootResult find_root_bracketed(const Expression& function, const Expression& variable,
                                               const Rational& lower, const Rational& upper,
                                               const NumericOptions& options = {});

}  // namespace symmath
