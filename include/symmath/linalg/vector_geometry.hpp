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
#include "symmath/core/expression.hpp"
#include "symmath/core/error.hpp"        // Result<T> (dimensao errada = erro previsível)
#include "symmath/core/failure.hpp"
#include "symmath/linalg/matrix.hpp"   // Vector
#include "symmath/linalg/solve.hpp"    // LinalgOptions/ZeroTest — o pivô é decidido, nunca adivinhado

namespace symmath {

// Produto vetorial em R^3: entradas EXATAMENTE 3 em cada lado (outra dimensão é reject,
// coerente com dot/matmul). Coordenadas racionais combinam EXATOS via canon_rat_*; simbólicas
// permanecem composição estrutural honesta (mat-NOTA: equivalência exige expand+equivalent a jusante).
// Pin: Ex 1.29 (2,0,0)×(1,3/2,0)=(0,0,3); identidade mensurada: cross(a,b)⟂a e ⟂b via dot==0.
SYMMATH_API Result<Vector> cross(const Vector& a, const Vector& b);

// Norma ao quadrado v·v com fold Q-exato (pin: norm_sq((3,4))==25). Composition pura para símbolos.
SYMMATH_API Result<Expression> norm_sq(const Vector& v);

// Norma ‖v‖ = √(v·v) em forma FECHADA exata: quadrada perfeita dobra para o inteiro/racional
// exato (norm((3,4))==5); caso contrário permanece pow(v·v,1/2) — decimal jamais (D29/T02).
SYMMATH_API Result<Expression> norm(const Vector& v);

// cosseno do ângulo, publicado na forma fechada EXATA dot(a,b)/(‖a‖‖b‖) com dobradiça Q quando
// as normas fecham (pin: cos((3,4),(1,0))==3/5). θ=acos só quando o motor CERTIFICA — fora deste
// escopo (registro honesto: radicais compostos ainda não são prováveis pelo poly_canon; ausência
// de prova ≠ falsidade). Dimensões incompatíveis/vazias: reject; norma zero PROVADA: recusa
// nomeada via canal estruturado (nunca divisão muda).
struct AngleCosResult {
  Expression cos_theta;   // nulo sob recusa (falha ⇒ apenas failure+reason significativos)
  FailureKind failure = FailureKind::None;
  const char* reason = nullptr;
};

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
  const char* reason = nullptr;
};

SYMMATH_API ProjectionResult project_onto(const Vector& v, const Vector& axis,
                                          const LinalgOptions& options = {});

// Soma e diferença COMPONENTE A COMPONENTE de vetores (entidade matemática
// Vector, não aritmética de List). Dimensões incompatíveis/vazias: reject.
// Componentes combinam com fold Q-exato (mesmo molde de cross).
SYMMATH_API Result<Vector> vector_add(const Vector& a, const Vector& b);
SYMMATH_API Result<Vector> vector_sub(const Vector& a, const Vector& b);

}  // namespace symmath