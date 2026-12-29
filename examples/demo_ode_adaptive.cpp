// Demo de uso real: VALOR INICIAL com DORMAND–PRINCE 5(4) ADAPTATIVO, conferido contra a solução
// analítica — e um sistema 2×2 verificado por um INVARIANTE geométrico que não usa solução fechada.
//
// Fluxo (todas as respostas conferidas DENTRO do próprio binário; rc != 0 se qualquer falhar):
//   (1) IVP escalar y' = -2y, y(0)=1 em [0,1]: o integrador adaptativo controla tolerância
//       abs/rel declaradas POR CHAMADA; y(1) deve cair dentro da banda do erro declarado ao redor
//       de e^-2 (alvo analítico à mão, nunca copiado do produto). Mostra também o passo médio
//       resultante (nós) — eficiência é consequência, não promessa.
//   (2) Sistema acoplado x'=y, y'=-x com x(0)=1, y(0)=0: rotação no plano PRESERVA x²+y² = 1.
//       O demo confere o invariante em TODOS os nós — evidência independente da solução fechada.
//   (3) Recusa honesta: rigidez severa (lambda=-3000) sob teto de passos devolve parada tipada
//       (EvaluationLimit/StepTooSmall) com solução parcial — ausência é comportamento legítimo.
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

Expression X() { return symbol("x"); }

std::string rational_text(const Rational& value) {
  return value.numerator().to_decimal() + "/" + value.denominator().to_decimal();
}

double as_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return 1e300;
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

std::string sci(double value) {
  char buffer[32];
  std::snprintf(buffer, sizeof(buffer), "%.3e", value);
  return buffer;
}

Rational power_of_ten(unsigned exponent) {
  return Rational(Integer(1), Integer(10).pow(exponent));
}

Expression decay_equation(long long rate) {
  const Expression y = symbol("y");
  return cond_equal(derivative_term(y, {1}),
                    mul({number(rate), custom_function(y.symbol_identity(), {X()})}));
}

OdeSystem decay_system(long long rate) {
  OdeSystem system;
  system.equations = {decay_equation(rate)};
  system.conditions = {cond_equal(custom_function(symbol("y").symbol_identity(), {number(0)}),
                                  number(1))};
  system.unknowns = {symbol("y")};
  system.variable = X();
  return system;
}

OdeSystem rotation_system() {
  const Expression x = symbol("x");
  const Expression y = symbol("y");
  OdeSystem system;
  system.equations = {
      cond_equal(derivative_term(x, {1}), custom_function(y.symbol_identity(), {X()})),
      cond_equal(derivative_term(y, {1}), mul({number(-1), custom_function(x.symbol_identity(), {X()})}))};
  system.conditions = {cond_equal(custom_function(x.symbol_identity(), {number(0)}), number(1)),
                       cond_equal(custom_function(y.symbol_identity(), {number(0)}), number(0))};
  system.unknowns = {x, y};
  system.variable = X();
  return system;
}

OdeOptions adaptive(double absolute, double relative) {
  OdeOptions options;
  options.method = OdeMethod::AdaptiveRungeKutta;
  options.abs_tol = power_of_ten(static_cast<unsigned>(-std::log10(absolute)));
  options.rel_tol = power_of_ten(static_cast<unsigned>(-std::log10(relative)));
  return options;
}

bool route_scalar_decay() {
  // Alvo analítico à mão: e^-2 = 0.1353352832366127 (série exponencial em 16 casas).
  const OdeSolution solution =
      n_ode_solve(decay_system(-2), OdeRange{number(0), number(1)}, adaptive(1e-10, 1e-10));
  const Approximation endpoint = value_of(interpolate(solution.branches[0], 0, Rational(1)));
  const double error = std::fabs(as_double(endpoint.value) - 0.13533528323661269);
  say(std::string("(1) y'=-2y adaptativo: ") + numeric_status_name(solution.status) + " em " +
      std::to_string(solution.steps) + " passos; y(1)=" + rational_text(endpoint.value) +
      "\n    |y(1) - e^-2| = " + sci(error) + " <= 1e-7 esperado\n");
  return solution.status == NumericStatus::Converged && solution.reached == Rational(1) &&
         endpoint.bound == BoundKind::Unknown && error <= 1e-7;
}

bool route_rotation_invariant() {
  const OdeSolution solution =
      n_ode_solve(rotation_system(), OdeRange{number(0), number(1)}, adaptive(1e-10, 1e-10));
  const Interpolant& branch = solution.branches[0];
  double worst_drift = 0.0;
  for (std::size_t node = 0; node < branch.nodes.size(); ++node) {
    const double x = as_double(branch.values[0][node].value);
    const double y = as_double(branch.values[1][node].value);
    worst_drift = std::max(worst_drift, std::fabs(x * x + y * y - 1.0));
  }
  say(std::string("(2) sistema x'=y, y'=-x: ") + numeric_status_name(solution.status) + ", " +
      std::to_string(branch.nodes.size()) + " nos; deriva maxima de x^2+y^2 = 1: " +
      sci(worst_drift) + " <= 1e-6 esperado\n");
  return solution.status == NumericStatus::Converged && worst_drift <= 1e-6;
}

bool route_honest_refusal() {
  OdeOptions capped = adaptive(1e-10, 1e-10);
  capped.max_steps = 200;
  const OdeSolution severe =
      n_ode_solve(decay_system(-3000), OdeRange{number(0), number(1)}, capped);
  say(std::string("(3) rigidez severa lambda=-3000 sob teto de 200 passos: ") +
      numeric_status_name(severe.status) + "; alcançou t=" + rational_text(severe.reached) +
      " (parada tipada honesta, jamais Converged fingido)\n");
  return severe.status != NumericStatus::Converged && !severe.branches.empty() &&
         severe.reached < Rational(1);
}

}  // namespace

int main() {
  const bool ok = route_scalar_decay() && route_rotation_invariant() && route_honest_refusal();
  say(ok ? "DEMO OK: conferencias internas passaram\n" : "DEMO FALHOU\n");
  return ok ? 0 : 1;
}