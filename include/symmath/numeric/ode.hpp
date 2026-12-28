// Problemas de valor inicial para EDOs — apenas isso.
//
// Escopo declarado (a página da Wolfram trata EDO, EDP, DAE e atraso com a mesma chamada NDSolve):
// EDP, valor de contorno e equações algébrico-diferenciais estão FORA. A evolução temporal do pacote
// de onda do oscilador quártico pertence a essa parte excluída, não a este cabeçalho.
//
// Duas lições da Wolfram viram tipo:
//   * as condições precisam ser SUFICIENTES (a ordem define quantas); falta vira estado, não erro mudo;
//   * perto de singularidade o passo encolhe até parar (y' = -1/x^2): aqui isso é StepTooSmall com a
//     solução parcial preservada em branches e `reached` indicando até onde foi.
#pragma once

#include <optional>
#include <vector>

#include "symmath/core/api.hpp"
#include "symmath/core/error.hpp"        // Result<T> (componente/ponto fora do domínio)
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/numeric_facade.hpp"   // [NDSOLVE-PARITY] NumericOrigin — rótulo canônico append-only
#include "symmath/core/rational_value.hpp"
#include "symmath/numeric/value.hpp"

namespace symmath {

struct OdeSystem {
  std::vector<Expression> equations;
  std::vector<Expression> conditions;
  std::vector<Expression> unknowns;
  Expression variable;
};

struct OdeRange {
  Expression lower;
  Expression upper;
};

// APPEND-ONLY (DEC-35): `RungeKuttaFehlberg45` entra DEPOIS de todos os valores existentes — a
// ordem e os números dos enumeradores legados não mudam um bit. Nenhum slot morto foi reservado:
// Bogacki-Shampine 3(2) segue FORA deste lote porque sua tabela pública foi medida INVÁLIDA
// (ordem empírica ~1) e exigiria derivação de coeficientes antes de existir corpo.
// AdaptiveRungeKuta = Dormand–Prince RK5(4)7M (EDO-001); RungeKuttaFehlberg45 = RKF 4(5) de Fehlberg
// com par embarcado 4(5) e controlador adaptativo próprio (EDO-R-MULT/DEC-35).
// [L-ODE-NUM] `Euler`, `Heun`, `RK2` (ponto médio) e `RK3` (Kutta clássico) entram DEPOIS de
// `RungeKuttaFehlberg45`: métodos EXPLÍCITOS de passo fixo, mesmo contrato de `run_rk4`
// (passo aparado ao alvo, nós racionais, BoundKind::Unknown). Rosenbrock segue FORA
// (sem corpo, sem superfície).
// [L-ODE-NUM/BDF1] `BDF1` entra DEPOIS de `RK3`: Euler implícito (BDF de ordem 1), passo fixo,
// resolvido por Newton com Jacobiana por diferenças finitas (sem Jacobiana analítica). O `BDF`
// genérico (multistep de ordem > 1) segue SEM corpo e devolve ausência estruturada.
// [L-ODE-NUM/BDF2] `BDF2` entra DEPOIS de `BDF1`: BDF de ordem 2, dois passos, passo fixo,
// resolvido por Newton com Jacobiana por diferenças finitas; o primeiro passo é um passo
// BDF1 e os seguintes usam a fórmula de dois passos. O `BDF` genérico segue SEM corpo.
enum class OdeMethod { Auto, Adams, BDF, ExplicitRungeKutta, ImplicitRungeKutta, Extrapolation,
                      AdaptiveRungeKutta, RungeKuttaFehlberg45, Euler, Heun, RK2, RK3, BDF1, BDF2 };

/**
 * @details Devolve o nome diagnóstico do método de EDO.
 * @return Nome ASCII do método, ou "?" para valor desconhecido.
 */
SYMMATH_API const char* ode_method_name(OdeMethod method);

struct OdeOptions : NumericOptions {
  OdeMethod method = OdeMethod::Auto;
  long long difference_order = 0;              // 0 = automático
  long long max_steps = 0;                     // 0 = sem teto próprio
  std::optional<Rational> starting_step;
  std::optional<Rational> max_step;
  // Tolerâncias do ADAPTATIVO (EDO-001): explícitas POR CHAMADA, jamais globais (COB-06).
  // Norma controlada: max_i |erro_local_i| / (abs_tol + rel_tol·|y_i|) <= 1 aceita o passo.
  // Ausentes => derivadas dos dígitos do nó (teto de certificação documentado no .cpp).
  // Não-finitas/não-positivas declaradas => InvalidArgument estruturado, nunca integração fingida.
  std::optional<Rational> abs_tol;
  std::optional<Rational> rel_tol;
  // [NDSOLVE-PARITY] Mapeamento NDSolve → casa (docs/reference/gap_ode_ndsolve.md §F6/F7):
  //   AccuracyGoal  ≡ goals.accuracy_digits  ⇒ abs_tol derivada 10^-acc quando abs_tol ausente;
  //   PrecisionGoal ≡ goals.precision_digits ⇒ rel_tol derivada 10^-prec quando rel_tol ausente;
  //   WorkingPrecision ≠ MachinePrecision não tem homólogo fora da infra machine_precision da casa
  //   (mundo double = arbitragem anterior; fronteira DECLARADA, não-fimplementada).
  // Prioridade POR CANAL (documentada): explícita > goal nomeado > deriva dos dígitos (certified
  // floor). Defaults SEM goals seguem o caminho histórico byte-a-byte. Goal ≤ 0 (ou conversão
  // impossível em double) => InvalidArgument estruturado, como toda tolerância inválida da casa.
  // Tolerâncias do ADAPTATIVO valem para `AdaptiveRungeKutta` E para `RungeKuttaFehlberg45`
  // (EDO-R-MULT): mesma estimativa local escalada, mesmo controlador; sem elas vale a derivada dos
  // dígitos com piso de certificação documentado no .cpp. Os métodos fixos (RK4 clássico, Adams)
  // continuam NÃO prometendo tolerância nenhuma.
};

// Solução aproximada: nós racionais por componente, como InterpolatingFunction, mas com o rastreio do
// Approximation em cada valor armazenado.
struct Interpolant {
  std::vector<Rational> nodes;
  std::vector<std::vector<Approximation>> values;
  // EDO-004 (ADIÇÃO): derivadas nodais g(x_i, y_i) guardadas a partir dos estágios JÁ amostrados em
  // cada aceitação do integrador; habilitam interpolação Hermite cúbica DENSE dentro do passo sem
  // recomputar. Alinhadas com `nodes`; vazias/desalinhadas => interpolate cai na corda linear
  // histórica (compatibilidade estrita).
  std::vector<std::vector<Approximation>> derivs;
};

struct OdeSolution {
  std::vector<Interpolant> branches;   // várias soluções quando o problema tem mais de uma
  NumericStatus status = NumericStatus::NotConverged;
  Rational reached;                    // até onde a integração avançou
  long long steps = 0;
  long long evaluations = 0;
  FailureKind failure = FailureKind::NotSupported;
  // [NDSOLVE-PARITY] (APPEND-ONLY, DEC-35: membros novos só no FIM; ordem/valores legados intactos).
  // Rótulos da TRAJETÓRIA — decisão de formato documentada em docs/reference/gap_ode_ndsolve.md §3:
  // Interpolant/OdeSolution JÁ são o tipo próprio de dado-de-curva, deliberadamente FORA do
  // NumericalResult escalar (arbitragem F2 preservada); o que faltava era o rótulo honesto.
  //   origin: os nós são digitizações racionais de amostras MACHINE (mundo double da casa) —
  //     MachineApproximation é a origem verdadeira; promoção silenciosa a Exact NÃO existe (D29).
  //   error_witness: maior norma de erro local ESCALADA observada nas etapas ACEITAS
  //     (max_i |err_i|/(abs+rel·|y_i|); ≤ 1 = dentro das tolerâncias vigentes desta chamada).
  //     0.0 = NÃO MEDIDO (métodos fixos não têm estimativa local — nada é fabricado aqui).
  NumericOrigin origin = NumericOrigin::MachineApproximation;
  double error_witness = 0.0;

  /**
   * @details Verifica se a solução convergiu sem falha tipada.
   * @return true quando status é Converged e failure é None.
   */
  SYMMATH_API bool converged() const {
    return status == NumericStatus::Converged && failure == FailureKind::None;
  }
};

/**
 * @details Resolve um sistema de EDO de valor inicial.
 * @return Solução aproximada com ramos, status, alcance, passos e avaliações.
 * @note Métodos sem corpo devolvem ausência estruturada; condições insuficientes viram InvalidArgument.
 */
SYMMATH_API OdeSolution n_ode_solve(const OdeSystem& system, const OdeRange& range,
                                          const OdeOptions& options = {});

/**
 * @details Interpola o valor de uma componente da solução num ponto.
 * @param component índice da componente a interpolar.
 * @param point ponto de avaliação, dentro do domínio dos nós.
 * @return Result com a aproximação interpolada, ou erro de entrada inválida fora do domínio.
 * @note Não faz extrapolação silenciosa fora do domínio dos nós.
 */
SYMMATH_API Result<Approximation> interpolate(const Interpolant& solution, long long component,
                                      const Rational& point);

}  // namespace symmath
