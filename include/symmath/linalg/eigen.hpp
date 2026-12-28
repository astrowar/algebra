// Autovalores de matriz: pares com multiplicidade e BASE DO AUTOESPAÇO.
//
// Contra a Wolfram: Eigenvectors preenche com vetores NULOS quando faltam autovetores — zero plausível
// onde deveria haver ausencia. Aqui cada par traz algebraic_multiplicity e a base geométrica real; nada
// de preenchimento. Para n >= 5 as raízes só existem como objetos RootOf, o que reaproveita o núcleo,
// mas exige ordem determinística de índice (structural_order resolve o desempate imediato).
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"   // Assumptions (conditions do relatório)
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (erro previsível: matriz não-quadrada)
#include "symmath/core/failure.hpp"
#include "symmath/core/proof_origin.hpp"   // [SPRINT-2/F1] ProofOrigin append-only
#include "symmath/linalg/matrix.hpp"
#include "symmath/solver/solve.hpp"   // ClosedFormPolicy; acoplamento registrado em API.md

namespace symmath {

/// Par autovalor + dados de multiplicidade: nada de preenchimento com vetores nulos
/// (a divergência deliberada face ao Eigenvectors da Wolfram, documentada no topo).
struct Eigenpair {
  Expression value;
  long long algebraic_multiplicity = 1;
  std::vector<Vector> eigenspace_basis;   // pode ser vazia: ausência geométrica, não zero plausível
};

// Canal de prova tipado (T-06/P-01): `origin` é DERIVADO de `EigenProof::all_proven()`
// em eigensystem(), nunca de `failure == None`. Append-only: novos valores só no fim.
enum class EigenGateKind { ResidualZero, Multiplicity, Distinctness };
enum class EigenGateOutcome { Proven, Refuted, BudgetExhausted, Undecided };

/**
 * @details Devolve o nome textual de um tipo de gate de autovalores.
 * @return Literal ASCII do gate, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* eigen_gate_kind_name(EigenGateKind kind);
/**
 * @details Devolve o nome textual de um desfecho de gate de autovalores.
 * @return Literal ASCII do desfecho, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* eigen_gate_outcome_name(EigenGateOutcome outcome);

struct EigenGate {
  EigenGateKind kind = EigenGateKind::ResidualZero;
  EigenGateOutcome outcome = EigenGateOutcome::Undecided;
};

struct EigenProof {
  std::vector<EigenGate> gates;
  /**
   * @details Indica se todo gate registrado fechou como provado.
   * @return true somente com ao menos um gate e todos Proven.
   * @note Canal vazio não prova nada: retorna false.
   */
  SYMMATH_API bool all_proven() const;
};

struct EigenResult {
  std::vector<Eigenpair> pairs;
  FailureKind failure = FailureKind::NotSupported;
  EigenProof proof;   // T-06: registro dos gates que sustentam `origin` (additive)
  ProofOrigin origin = ProofOrigin::Unverified;   // derivado de proof.all_proven() em eigensystem()
  /**
   * @details Indica se o resultado carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
};

/**
 * @details Computa autovalores e bases de autovetores exatos de uma matriz.
 * @param closed_form Política de forma fechada para as raízes.
 * @return Pares com multiplicidade e base, ou failure nomeada quando fora do alcance.
 * @note Grau <= 2 via charpoly/Cardano e grau >= 3 via deflação/Ruffini ou RootOf conforme a política; matriz não quadrada ou 0x0 é recusa nomeada.
 */
SYMMATH_API EigenResult eigensystem(const Matrix& matrix,
                                    ClosedFormPolicy closed_form = ClosedFormPolicy::RootObjects);

struct DiagonalizationReport {
  bool diagonalizable = false;
  bool decided = false;   // false: eigensystem falhou ou bases incompletas — nunca false por palpite
  Matrix p;               // colunas = bases dos autoespaços coladas; vazia se não diagonalizável
  Matrix d;               // diag(autovalores, um por coluna de P); vazia se não diagonalizável
  Assumptions conditions; // condições publicadas por eigensystem (ZeroTest)
  FailureKind failure = FailureKind::None;
  /**
   * @details Indica se o relatório de diagonalização carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
  const char* reason = nullptr;   // "not_diagonalizable" | "diagonalize_real_only" |
                                  // "eigensystem_basis_incomplete" | "eigensystem_failed"
};

/**
 * @details Decide diagonalizabilidade real por política sobre os dados de `eigensystem`:
 * diagonalizável ⇔ Σ dim E_λ == n. Real-only: sem autovalor real não há diagonalização real
 * (recusa nomeada `diagonalize_real_only`, ex. rotação [[0,-1],[1,0]]); base incompleta
 * (RootOf sem prova) nunca vira `diagonalizable=false` — `decided=false`.
 * @param matrix Matriz quadrada.
 * @return Relatório com P/D quando diagonalizável, ou decisão/recusa nomeada.
 */
SYMMATH_API DiagonalizationReport diagonalize(const Matrix& matrix);

/**
 * @details Calcula o polinômio característico det(x·I − A).
 * @param variable Símbolo da variável do polinômio.
 * @return Polinômio como árvore, ou erro quando não quadrada, variável não símbolo, colisão de binder ou fora do domínio.
 * @note Entradas racionais dão coeficientes exatos; entradas simbólicas permanecem como árvore composicional.
 */
SYMMATH_API Result<Expression> characteristic_polynomial(const Matrix& matrix, const Expression& variable);

}  // namespace symmath
