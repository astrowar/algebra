// Problemas de valor inicial para EDOs — apenas isso.
//
// Escopo declarado (a página da Wolfram trata EDO, EDP, DAE e atraso com a mesma chamada NDSolve):
// EDP e equações algébrico-diferenciais estão FORA. Valor de contorno entra apenas no recorte
// estrito de `n_ode_solve_bvp` abaixo (segunda ordem, Dirichlet, shooting RK4) — os IVPs acima
// seguem fora desse escopo e `n_ode_solve` não muda. A evolução temporal do pacote de onda do
// oscilador quártico pertence a essa parte excluída, não a este cabeçalho.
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
#include "symmath/core/failure_enums.hpp"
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
// [L-ODE-NUM/BDF3] `BDF3` entra DEPOIS de `BDF2`: BDF de ordem 3, três passos, passo fixo,
// resolvido por Newton com Jacobiana por diferenças finitas; o primeiro passo é um passo
// BDF1, o segundo um passo BDF2 e os seguintes usam a fórmula de três passos. O `BDF`
// genérico segue SEM corpo.
// [L-ODE-NUM/Rosenbrock] `Rosenbrock` entra DEPOIS de `BDF3`: Rosenbrock-Wanner de DOIS
// estágios, ordem 2, passo fixo, LINEARMENTE implícito — UMA Jacobiana por passo (diferenças
// finitas à frente de `f`, como nos BDF, jamais analítica) e os dois estágios resolvem
// sistemas lineares com a MESMA matriz `(I - gamma*h*J)` via `solve_dense_system`, sem
// iteração de Newton. Conjunto de coeficientes usado (forma de Rosenbrock-Wanner de
// Verwer & Wanner / Hairer & Wanner, *Solving ODEs II*):
//   gamma = 1/2, alpha (abscissa do 2o estágio) = 1, beta (peso de k1 em y) = 1/2,
//   gamma21 = -1/2, b1 = b2 = 1/2, ou seja
//     (I - gamma*h*J) * k1 = h*f(t_n, y_n);
//     (I - gamma*h*J) * k2 = h*f(t_n + alpha*h, y_n + beta*k1) + gamma21*h*J*k1;
//     y_{n+1} = y_n + b1*k1 + b2*k2.
// Satisfaz as condições de ordem 2 (b1+b2 = 1; b2*alpha = 1/2;
// b1*gamma + b2*(beta + gamma21 + gamma) = 1/2), sem satisfazer a condição de ordem 3
// em J^2 (gamma*(gamma+beta+gamma21) = 0 != 1/6): a ordem é 2 também nos problemas
// lineares. O valor gamma = (1 + 1/sqrt(3))/2, sugerido como alternativa, NÃO foi usado:
// ele satisfaz gamma*(1-gamma) = 1/6 e promove a ordem 3 nos problemas lineares
// (y' = -y, oscilador), o que tornaria um pino de "segunda ordem" nesses problemas falso.
// Falha de estágio (amostra não finita, pivô singular ou incremento não finito) devolve
// NotConverged/ResourceLimit com `branches` VAZIO; teto de passos devolve
// EvaluationLimit. O `BDF` genérico e `ImplicitRungeKutta` seguem SEM corpo.
enum class OdeMethod { Auto, Adams, BDF, ExplicitRungeKutta, ImplicitRungeKutta, Extrapolation,
                      AdaptiveRungeKutta, RungeKuttaFehlberg45, Euler, Heun, RK2, RK3, BDF1, BDF2, BDF3, Rosenbrock };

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
  // [L-ODE-NUM/WHEN-EVENT] Evento opcional, só nos métodos FIXOS da família RK4
  // (Auto/ExplicitRungeKutta = RK4 clássico e Euler/Heun/RK2/RK3 de baixa ordem).
  // `event_function` é g(t, estado) na MESMA convenção dos lados direitos: a variável como
  // Symbol e cada componente como custom_function("y_i", {t}), avaliada numericamente (double)
  // em cada nó aceito. Ausente => comportamento histórico inalterado. Presente em método
  // adaptativo/Adams/BDF => ausência estruturada (NotSupported, sem branches), nunca integração
  // fingida com o evento ignorado. Nula (Expression()) ou `event_tolerance` não-finita/<= 0 com
  // evento presente => InvalidArgument, sem branches.
  //   * troca de sinal estrita entre os extremos de um passo => bisseção sobre o passo,
  //     re-integrando a partir do início do passo com o MESMO método e passo reduzido, até a
  //     largura do bracket ser <= `event_tolerance` (absoluta, em t, padrão 1e-10) ou 60 iterações;
  //     o evento publicado é a ponta do bracket final com menor |g| amostrada;
  //   * g == 0 exato num nó é registrado uma única vez naquele nó; g que toca zero sem trocar
  //     de sinal (ou amostra não-finita) não gera evento — nunca adivinha;
  //   * `stop_on_event` = false (padrão): registrar e CONTINUAR até o alvo; true: parar após
  //     completar o passo que contém o evento (o nó do fim desse passo é publicado e `reached`
  //     é esse nó; evento no próprio nó âncora para antes de qualquer passo). Parar por evento
  //     publica status Converged/failure None, como uma marcha intencionalmente encerrada.
  std::optional<Expression> event_function;
  bool stop_on_event = false;
  double event_tolerance = 1e-10;   // largura absoluta máxima do bracket de bisseção, em t
  // [NDSOLVE-RANGE] (APPEND-ONLY: membro novo só no FIM). Número de subintervalos desejado
  // para os métodos de passo fixo: o passo passa a ser |b - a| / steps em vez do teto
  // 1/10. Ausente => comportamento histórico (starting_step/max_step, teto 1/10).
  std::optional<long long> requested_steps;
};

// Um evento localizado pela detecção de eventos (WHEN-EVENT): tempo racional digitalizado
// (mesma convenção dos nós) e estado na ordem dos unknowns, com rastreio BoundKind::Unknown
// como os nós da trajetória. `value` é g amostrado no ponto publicado (exato zero num nó;
// pequeno na ponta do bracket final após a bisseção).
struct OdeEventHit {
  Rational time;
  std::vector<Approximation> state;
  double value = 0.0;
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
  // [L-ODE-NUM/WHEN-EVENT] (APPEND-ONLY: novo membro só no FIM). Eventos detectados nos
  // métodos fixos quando `event_function` foi declarada; vazio quando não há evento declarado
  // ou nenhum cruzamento/zero nodal foi medido. Não é publicado nos demais métodos.
  std::vector<OdeEventHit> events;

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

// --- Valor de contorno de segunda ordem por shooting (L-ODE-NUM/BVP, recorte parcial) ---
// Problema: y''(t) = f(t, y(t)) em [a, b], y(a) = y_a, y(b) = y_b, com a < b racionais.
// Entrada na mesma convenção de `n_ode_solve`: UMA equação Derivative[2][y] == f (f pode usar a
// variável e y como custom_function("y", {t}); sem Derivative, sem outro símbolo e sem outra
// custom_function — y'' = f(t, y, y') segue FORA), UMA unknown e DUAS condições Dirichlet,
// custom_function(y, {a}) == y_a e custom_function(y, {b}) == y_b. A integração é o sistema de
// primeira ordem (y' = v, v' = f(t, y)) com o RK4 clássico de passo fixo já existente; o
// shooting varre a inclinação inicial s = y'(a) resolvendo g(s) = y(b; s) - y_b = 0 por Newton
// salvaguardado: derivada por diferenças finitas, chute de Newton fora do bracket (ou derivada
// ausente/zero) cai para bisseção do bracket, teto de iterações e tolerância de resíduo absolutos
// abaixo. Bracket ausente vale [-1, 1] e chute inicial o ponto médio. Não-convergência devolve
// NotConverged/ResourceLimit com `branches` VAZIO (sem solução parcial) — como em BDF1/BDF2.
struct SecondOrderBvpOptions : OdeOptions {
  std::optional<double> slope_bracket_lo;   // bracket de s; ausente em ambos => [-1, 1]
  std::optional<double> slope_bracket_hi;   // só um dos dois presente => InvalidArgument
  std::optional<double> initial_slope;      // chute inicial de s; ausente => ponto médio do bracket
  double shooting_tolerance = 1e-6;         // tolerância absoluta de |g(s)| = |y(b; s) - y_b|
  long long max_shooting_iterations = 50;   // teto de iterações Newton/bisseção do laço principal
  double shooting_derivative_step = 1e-6;   // passo FD relativo: delta = step * max(1, |s|)
};

/**
 * @details Resolve um problema de valor de contorno de segunda ordem por shooting com RK4.
 * @return OdeSolution com a branch (componentes y, depois v = y') quando o resíduo fecha dentro
 *         da tolerância; NotConverged/InvalidArgument para entrada fora da forma declarada e
 *         NotConverged/ResourceLimit, sem branches, para não-convergência do shooting.
 * @note `method` só aceita Auto/ExplicitRungeKutta (a integração é o RK4 clássico); a inclinação
 *         inicial encontrada fica legível na componente 1 (v) no nó a.
 */
SYMMATH_API OdeSolution n_ode_solve_bvp(const OdeSystem& system, const OdeRange& range,
                                         const SecondOrderBvpOptions& options = {});

/**
 * @details Interpola o valor de uma componente da solução num ponto.
 * @param component índice 0-based da componente a interpolar: 0 é a primeira componente
 *        (`values[0]`), 1 a segunda, e assim por diante (base 0 — diferente de
 *        `Matrix::at`, que é 1-based). Valores < 0 ou >= número de componentes são recusados.
 * @param point ponto de avaliação, dentro do domínio dos nós.
 * @return Result com a aproximação interpolada, ou erro de entrada inválida fora do domínio.
 * @note Não faz extrapolação silenciosa fora do domínio dos nós.
 */
SYMMATH_API Result<Approximation> interpolate(const Interpolant& solution, long long component,
                                      const Rational& point);

}  // namespace symmath
