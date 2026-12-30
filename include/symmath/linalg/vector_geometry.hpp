// Geometria de vetores sobre o Vector existente — SPRINT-1 F1 [LINALG-CROSS].
//
// O que o backlog consolidado (docs/livros/insights_algebra_features.md P1, pins do gabarito
// A1 ch018/ch011) pede aqui e o que EVITAR: CrossResult/Wolfram misturam recusa de dimensão com
// valor plausível; este módulo segue a disciplina das faces existentes de linalg/:
//   * dimensão errada é ENTRADA INVÁLIDA → reject() nomeado (mesma política de dot/matmul:
//     nunca resultado silencioso);
//   * aritmética RACIONAL fecha EXATA por canon_rat_* (única verdade aritmética da casa) — o pin
//     Ex 1.29 u×v=(0,0,3) sai com coordenadas literais, sem epsilon;
//   * divisão por norma/norm_sq passa pelo ZeroTest injetável (padrão solve.hpp): zero PROVADO é
//     recusa nomeada; zero NÃO-DECIDIDO propaga CONDIÇÃO (Nonzero), jamais palpite mudo;
//   * norm publica a forma fechada √(v·v): raiz quadrada perfeita DOBRA (detail::exact_sqrt —
//     prova, não palpite); o resto permanece como pow(n,1/2) exato, nunca decimal.
// Sinergia declarada no backlog: o consumo futuro de div/curl/Green-Stokes (N2-P2) usa `cross`
// desta mesma face.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (dimensao errada = erro previsível)
#include "symmath/core/failure_enums.hpp"
#include "symmath/linalg/matrix.hpp"   // Vector
#include "symmath/linalg/solve.hpp"    // LinalgOptions/ZeroTest — o pivô é decidido, nunca adivinhado

namespace symmath {

/**
 * @details Calcula o produto vetorial em R^3.
 * @return Produto, ou erro se algum vetor não tem exatamente 3 entradas.
 * @note Racionais combinam exatos; símbolos permanecem como composição.
 */
SYMMATH_API Result<Vector> cross(const Vector& a, const Vector& b);

/**
 * @details Calcula a norma ao quadrado v·v.
 * @return Norma ao quadrado, ou erro se o vetor é vazio.
 */
SYMMATH_API Result<Expression> norm_sq(const Vector& v);

/**
 * @details Calcula a norma ‖v‖ em forma fechada exata.
 * @return Raiz exata (dobrada se quadrada perfeita), ou erro se o vetor é vazio.
 * @note Caso contrário, pow(v·v, 1/2); nunca decimal.
 */
SYMMATH_API Result<Expression> norm(const Vector& v);

// cosseno do ângulo, publicado na forma fechada EXATA dot(a,b)/(‖a‖‖b‖) com dobradiça Q quando
// as normas fecham (pin: cos((3,4),(1,0))==3/5). θ=acos só quando o motor CERTIFICA — fora deste
// escopo (registro honesto: radicais compostos ainda não são prováveis pelo poly_canon; ausência
// de prova ≠ falsidade). Dimensões incompatíveis/vazias: reject; norma zero PROVADA: recusa
// nomeada via canal estruturado (nunca divisão muda).
struct AngleCosResult {
  Expression cos_theta;   // nulo sob recusa (falha ⇒ apenas failure+reason significativos)
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Calcula o cosseno do ângulo entre dois vetores.
 * @return AngleCosResult com cos_theta, ou failure/reason nomeado.
 * @note Dimensões incompatíveis ou vazias: reject; norma zero provada: recusa nomeada.
 */
SYMMATH_API AngleCosResult angle_cos(const Vector& a, const Vector& b);

// Projeção de v sobre a reta do eixo: (v·e)/(e·e)·e. O pivô (e·e) é decidido pelo ZeroTest
// INJETÁVEL (padrão LinearSolution/LinalgOptions): e·e zero PROVADO ⇒ recusa nomeada
// 'project_onto_zero_axis'; NÃO-decidido ⇒ valor simbólico COM conditions (Nonzero(e·e)),
// publicação CondicionallyInvertible — nunca valor mudo. Pin Ex 10.23: Pb(1,3 | reta(2,1))=(2,1)
// com erro (−1,2)⟂e medido por dot==0 exato.
struct ProjectionResult {
  Vector value;            // vazio sob recusa
  Expression conditions;   // Nonzero(e·e) quando o zero-test não decidiu; nulo caso contrário
  FailureKind failure = FailureKind::None;
  FailureDetail reason = FailureDetail::None;
};

/**
 * @details Projeta v sobre a reta do eixo.
 * @param axis Direção da reta.
 * @param options ZeroTest injetável.
 * @return Projeção, ou failure/reason nomeado; condições quando o zero do eixo não é decidido.
 * @note e·e zero provado: recusa project_onto_zero_axis; não decidido: condição Nonzero(e·e).
 */
SYMMATH_API ProjectionResult project_onto(const Vector& v, const Vector& axis,
                                          const LinalgOptions& options = {});

/**
 * @details Soma dois vetores componente a componente.
 * @return Soma, ou erro se as dimensões diferem ou são vazias.
 */
SYMMATH_API Result<Vector> vector_add(const Vector& a, const Vector& b);
/**
 * @details Subtrai dois vetores componente a componente.
 * @return Diferença, ou erro se as dimensões diferem ou são vazias.
 */
SYMMATH_API Result<Vector> vector_sub(const Vector& a, const Vector& b);

struct GramSchmidtResult {
  Matrix q;                 // colunas ortonormalizadas (radicais exatos, nunca decimal)
  Matrix original;          // colunas = entrada, preservada p/ reconstrução A = Q·R
  Matrix r;                 // R = Qᵀ·original (triangular superior); vazia se matmul falhar
  bool orthonormal_verified = false;   // QᵀQ == I PROVADO via matmul+equivalent; false honesto
  FailureKind failure = FailureKind::None;
  /**
   * @details Indica se o resultado de Gram-Schmidt carrega uma falha nomeada.
   * @return true quando failure difere de FailureKind::None.
   */
  SYMMATH_API bool failed() const { return failure != FailureKind::None; }
  FailureDetail reason = FailureDetail::None;   // "gs_input_linearly_dependent" | "gs_dimension_mismatch" | "gs_empty_input"
};

/**
 * @details Processo de Gram-Schmidt clássico (columnwise, na ordem de entrada):
 * cada vetor é ortogonalizado contra os q anteriores via `project_onto` e normalizado
 * por `norm`; dependência linear (resíduo zero provado) é recusa nomeada.
 * @param vecs Vetores de entrada, todos de mesma dimensão positiva.
 * @param options ZeroTest injetável (decide resíduo zero / pivô).
 * @return Q, A original e R = QᵀA, ou recusa nomeada.
 */
SYMMATH_API GramSchmidtResult gram_schmidt(const std::vector<Vector>& vecs,
                                             const LinalgOptions& options = {});

}  // namespace symmath
