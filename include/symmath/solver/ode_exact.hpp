// Resolucao SIMBOLICA de EDOs — analogo restrito do DSolve (EDO-006).
//
// Divergencia deliberada da API conceitual do Wolfram (`DSolve[eq, y[x], x]` com lambdas): o
// modelo da casa e Expression simbolico tipado + FailureKind + ausencia estruturada. Em vez de
// uma equacao-opaca pasada por parser, cada CLASSE de EDO tem uma forma estruturada propria em
// OdeSpec; a dispatch automatica cobre apenas as formas inequivocas. Lambdas de `double` nao
// existem aqui (esse mundo eh numeric/ode.hpp); esta superficie e o eixo EXATO.
//
// ARQUITETURA DE VERIFICACAO (contrato central): toda familia publicada passou pelo oraculo de
// substituicao — a familia e diferenciada e o residuo da EDO original eh canonicamente ZERO
// (full_simplify + igualdade estrutural). Sem prova de residuo zero nao ha publicacao: a saida
// vira ausencia tipada (FailureKind::ResourceLimit = "nao provei dentro do orcamento").
//
// STATUS: SolveStatus::Complete so quando a cobertura da família vem de contagem construtiva
// (lição SOLV-002). O default conservador e Generic: vale no espaco generico de parametros.
// Condicoes de dominio (x!=0, ramos) solucoes singulares perdidas por divisao VIAJAM aqui.
#pragma once

#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/identifier.hpp"
#include "symmath/solver/solve.hpp"   // SolveStatus reusado: mesma taxonomia de completude

namespace symmath {

enum class OdeClass {
  Unspecified,            // deteccao automatica entre as formas suportadas
  DirectIntegrate,        // y^(n) = f(x)  — n primitivas sucessivas          (EDO-006.1)
  Separable,              // y' = f(x)·g(y)                                   (EDO-006.2)
  FirstOrderLinear,       // y' + p(x)·y = q(x) — fator integrante            (EDO-006.3)
  ConstantCoefficients    // soma p_k·y^(k) = q(x), p_k ∈ Q                   (EDO-006.4/.5/.6)
};

SYMMATH_API const char* ode_class_name(OdeClass kind);   // diagnostico

// Descricao ESTRUTURADA da EDO. Campos inexistentes na classe pedida sao ignorados; campos
// obrigatorios ausentes viram failure=InvalidArgument (ausencia tipada, nunca lancamento).
// `variable` nulo significa "x"; `unknown` nulo significa "y" (apenas para Separable).
struct OdeSpec {
  OdeClass kind = OdeClass::Unspecified;
  long long order = 1;             // ordem da derivada mais alta (DirectIntegrate)
  Expression fx;                   // f(x): rhs de DirectIntegrate; fator-x de Separable
  Expression gy;                   // g(y): fator-y de Separable
  Expression px;                   // p(x): coeficiente de y em FirstOrderLinear
  Expression qx;                   // q(x): forcante (FirstOrderLinear / ConstantCoefficients)
  std::vector<Expression> coeffs;  // ConstantCoefficients: p_0..p_n multiplicando y^(k)
  Expression variable;             // variavel independente (nula => symbol("x"))
  Expression unknown;              // simbolo dependente (nulo => symbol("y"))
};

// Resultado da family-general. Quando `implicit_form` é true, `family` é cond_equal(G_y, F_x+C):
// relacao implicita declarada como tal, sem fingir explicitabilidade (ex.: y'=-x/y).
struct SymbolicOdeResult {
  Expression family;                    // y(x) = family(x, C#1, ...) ou a equacao implicita
  bool implicit_form = false;           // family é cond_equal(...), não atribuição direta
  std::vector<Identifier> constants;    // constantes arbitrárias na ordem de aparecimento
  std::vector<Expression> singular;     // soluções extras perdidas por divisão (nunca silenciosas)
  SolveStatus status = SolveStatus::Unknown;
  Assumptions conditions;               // domínio onde a família vale (viaja com o resultado)
  FailureKind failure = FailureKind::None;
  bool residual_verified = false;       // true ⇔ substituição exata deu identicamente zero
};

// Condição inicial: y^(order)(point) = value (pontos/valores qualquer Expression; o sistema
// linear resultante só fecha com coeficientes racionais — fora disso, ausência tipada).
struct OdeInitialValue {
  long long order = 0;
  Expression point;
  Expression value;
};

// Resultado do IVP sobre a família geral verificada. CANAIS DISTINTOS DE AUSÊNCIA:
//   inconsistent    ⇒ sistema PROVADAMENTE sem solução (fato matemático, não silêncio);
//   !determined     ⇒ busca parcial (ex.: sub-determinado — `general` é preservado íntegro);
//   failure ≠ None  ⇒ recusa estruturada (entrada inválida / prova não fechou).
struct SymbolicIvResult {
  Expression solution;              // família com constantes resolvidas; null quando não única
  Expression general;               // família geral verificada herdada (contexto/parcial)
  bool determined = false;          // solução única EXATA (sistema consistente + núcleo vazio)
  bool inconsistent = false;        // sem solução — determinado por linear_solve, nunca chutado
  Assumptions conditions;           // domínio da família geral viaja com o resultado
  FailureKind failure = FailureKind::None;
};

// Núcleo exato: resolve a classe pedida (ou detecta sob Unspecified) e publica a família
// SOMENTE com residuo provadamente zero. Toda outra saída é ausência nomeada.
SYMMATH_API SymbolicOdeResult ode_solve_exact(const OdeSpec& spec);

// IVP: fixa as constantes da família geral por sistema LINEAR EXATO (coefficient_arrays +
// linear_solve). Para cross-check independente contra o integrador numérico já existente
// (numeric/ode.hpp), compare a solução publicada em pontos racionais dentro do domínio.
SYMMATH_API SymbolicIvResult ode_solve_ivp(const OdeSpec& spec,
                                           const std::vector<OdeInitialValue>& conditions);

}  // namespace symmath