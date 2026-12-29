// Demo de uso real: LIMITE POR DUAS ROTAS QUE CONCORDAM.
//
// Para cada limite 0/0, o usuário obtém respostas por caminhos independentes e exige concordância:
//   rota A: limit() direto (motor simbólico);
//   rota B: L'Hôpital via o PRÓPRIO motor — d/dx do numerador sobre d/dx do denominador;
//           o resultado deve dar Exists com o MESMO valor da rota A;
//   conferência externa: amostragem em ponto pequeno com aritmética double fora do núcleo
//   (a casa mantém floats FORA do caminho exato; o demo os usa só como segunda opinião).
// Inclui um limite no infinito ((x^2+1)/(x^2-x) -> 1), resolvido sem ambiguidade.
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

#include <cmath>
#include <cstdio>
// stdout puro (sem iostream): mantém o demo leve no caminho de link estático do ESP32 —
// medição em docs/size_ledger.md. Doubles impressos por %g: mesmo formato default
// (defaultfloat, precisão 6) que std::cout usava — saída byte-idêntica.
#include <functional>
#include <string>
#include <vector>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

struct RouteCheck {
  const char* name;
  Expression numerator;                       // forma 0/0: ambos tendem a 0
  Expression denominator;
  std::function<double(double)> sample;       // avaliação externa independente
  long long expected;                         // valor conhecido analyticamente
};

std::string describe(const LimitResult& result) {
  // Forma mais simplificada publicamente para o valor calculado (regra do dono).
  return std::string(limit_status_name(result.status)) + " -> " + format(simplify(result.value));
}

bool check_route(const RouteCheck& route, const LimitPoint& at_zero, bool& ok) {
  const Expression direct_function = route.numerator / route.denominator;
  const LimitResult direct = limit(direct_function, at_zero);
  const Expression after_hopital =
      full_simplify(differentiate(route.numerator, symbol("x"))
                    / differentiate(route.denominator, symbol("x")));
  const LimitResult hopital = limit(after_hopital, at_zero);
  const double sampled = route.sample(1e-6);
  const bool close_to_sample = std::abs(sampled - static_cast<double>(route.expected)) < 1e-5;
  const bool agrees_with_direct =
      direct.status == LimitStatus::Exists && hopital.status == LimitStatus::Exists
      && equivalent(direct.value, hopital.value)
      && equivalent(direct.value, number(route.expected));
  char amostra_txt[40];
  std::snprintf(amostra_txt, sizeof(amostra_txt), "%g", sampled);
  say(std::string(route.name) + "\n" +
      "  rota A (limit):         " + describe(direct) + "\n" +
      "  rota B (L'Hopital):     " + describe(hopital) + "\n" +
      "  amostra externa f(1e-6): " + amostra_txt + "\n");
  ok = ok && agrees_with_direct && close_to_sample;
  return agrees_with_direct;
}

}  // namespace

int main() {
  const Expression x = symbol("x");
  const LimitPoint at_zero{limit_point(x, number(0))};
  const std::vector<RouteCheck> routes = {
      {"sin(x)/x", sin(x), x, [](double t) { return std::sin(t) / t; }, 1},
      {"(exp(x)-1)/x", exp(x) - number(1), x, [](double t) { return (std::exp(t) - 1.0) / t; }, 1},
  };

  bool ok = true;
  for (const RouteCheck& route : routes) check_route(route, at_zero, ok);

  // Limite no infinito: (x^2+1)/(x^2-x) -> 1 (razões dominantes iguais).
  const LimitResult at_infinity =
      limit((pow(x, 2) + number(1)) / (pow(x, 2) - x), limit_point(x, positive_infinity()));
  say(std::string("(x^2+1)/(x^2-x) @ +inf\n  ") + describe(at_infinity) + "\n");
  ok = ok && at_infinity.status == LimitStatus::Exists && equivalent(at_infinity.value, number(1));

  say(std::string(ok ? "\nDEMO OK: as duas rotas simbólicas concordam entre si e com a amostra." : "\nDEMO FALHOU") + "\n");
  std::fflush(stdout);
  return ok ? 0 : 1;
}