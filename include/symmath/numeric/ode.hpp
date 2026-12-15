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
#include "symmath/core/expression.hpp"
#include "symmath/core/failure.hpp"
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
enum class OdeMethod { Auto, Adams, BDF, ExplicitRungeKutta, ImplicitRungeKutta, Extrapolation,
                      AdaptiveRungeKutta, RungeKuttaFehlberg45 };   // AdaptiveRungeKuta = Dormand–Prince RK5(4)7M (EDO-001); RungeKuttaFehlberg45 = RKF 4(5) de Fehlberg com par embarcado 4(5) e controlador adaptativo próprio (EDO-R-MULT/DEC-35)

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
};

SYMMATH_API OdeSolution ode_solve_numeric(const OdeSystem& system, const OdeRange& range,
                                          const OdeOptions& options = {});

// Fora do domínio dos nós é ENTRADA INVÁLIDA: extrapolar em silêncio é o tipo de resposta plausível
// que este projeto recusa.
SYMMATH_API Approximation interpolate(const Interpolant& solution, long long component,
                                      const Rational& point);

}  // namespace symmath
