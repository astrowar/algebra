// Demo de uso real: INTEGRAL DEFINIDA FECHADA comparada contra QUADRATURA NUMÉRICA.
//
// Fluxo: para f(x) = 3x^2 + 2x em [0, 2] o usuário obtém três respostas independentes:
//   (1) integrate_definite()  -> valor fechado EXATO (racional);
//   (2) Teorema fundamental: primitiva integrate() avaliada nos extremos (a constante C cancela
//       na diferença — demonstrado com o motor, não afiançado);
//   (3) n_integrate()          -> quadratura adaptativa com RAIO de erro tipado (BoundKind);
//       a rota fechada deve cair dentro do raio reportado pela numérica.
// Bônus honesto: uma integral que o motor AINDA não resolve (sqrt) é mostrada como recusa nomeada
// (Unevaluated) — ausência é comportamento legítimo da casa, não falha do demo.
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

#include <cmath>
#include <cstdio>
// stdout puro (sem iostream): mantém o demo leve no caminho de link estático do ESP32 —
// medição em docs/size_ledger.md. Saída byte-idêntica à versão std::cout.
#include <string>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

// Regra do dono (tests/CONVENTIONS.md §Forma simplificada): resultados impressos saem na forma
// mais simplificada publicamente; as verificacoes continuam com as expressoes originais.
std::string simp(const Expression& e) { return format(simplify(e)); }

std::string rational_text(const Rational& value) {
  return value.numerator().to_decimal() + "/" + value.denominator().to_decimal();
}

// Conversão DEFENSIVA para double: vive AQUI (fora do núcleo exato), como em physics_throw.
// Fora do intervalo de long long o demo devolve distância enorme — falha visível, não silêncio.
double as_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long()) return 1e300;
  return static_cast<double>(value.numerator().to_long_long())
         / static_cast<double>(value.denominator().to_long_long());
}

// Rotas (1) fechada e (2) Teorema fundamental do Cálculo — ambas EXatas.
bool exact_routes(const Expression& f, const Expression& x) {
  IntegrateOptions closed_options;
  closed_options.constants = ConstantPolicy::None;
  const IntegrationResult closed =
      integrate_definite(f, IteratedRange{x, number(0), number(2)}, Assumptions{}, closed_options);
  say(std::string("(1) integrate_definite(3x^2+2x, [0,2]) = ") + integration_status_name(closed.status) +
      " -> " + simp(closed.value) + "\n");
  const IntegrationResult primitive = integrate(f, x, Assumptions{}, IntegrateOptions{});
  const Expression fundamental =
      full_simplify(substitute(primitive.value, {{x, number(2)}})
                    - substitute(primitive.value, {{x, number(0)}}));
  say(std::string("(2) TFC: primitiva ") + simp(primitive.value) +
      ", F(2)-F(0) = " + simp(fundamental) + "\n");
  return closed.status == IntegrationStatus::Closed && closed.value == number(12)
         && equivalent(fundamental, number(12));
}

// Rota (3): quadratura com raio de erro tipado; a rota exata deve cair DENTRO do raio.
bool numeric_route_within_radius(const Expression& f, const Expression& x) {
  const NIntegrationResult numeric = n_integrate(f, {IteratedRange{x, number(0), number(2)}});
  const auto value = trusted_value(numeric.value);
  say(std::string("(3) n_integrate: ") + numeric_status_name(numeric.status) + " -> " +
      (value ? rational_text(*value) : std::string("<nao confiavel>")) +
      " +/- " + rational_text(numeric.value.error) + "\n");
  const double distance = value ? std::abs(12.0 - as_double(*value)) : 1e300;
  return numeric.status == NumericStatus::Converged && value.has_value()
         && numeric.value.trustworthy() && distance <= as_double(numeric.value.error);
}

// [SER-BIN/DEF-EVAL] Repin do bônus: sqrt(x) AGORA fecha — a dobra de potências racionais exatas
// (raiz quadrada de racional) permite que F(b)−F(a) publique (2/3)·9^(3/2) = 18 EXATO
// (SymPy integrate(sqrt(x),(x,0,9))=18; conferido em evidence/evidence_fase_b.py).
bool rational_power_closes_route(const Expression& x) {
  IntegrateOptions gap_options;
  gap_options.constants = ConstantPolicy::None;
  const IntegrationResult gap =
      integrate_definite(sqrt(x), IteratedRange{x, number(0), number(9)}, Assumptions{}, gap_options);
  const auto value = gap.value.try_rational();
  say(std::string("(bonus) integrate_definite(sqrt(x), [0,9]) = ") +
      integration_status_name(gap.status) + " = " + (value ? rational_text(*value) : std::string("?")) +
      " (fecha por SER-BIN; SymPy = 18)");
  return gap.status == IntegrationStatus::Closed && value.has_value() && *value == Rational(18);
}

}  // namespace

int main() {
  const Expression x = symbol("x");
  const Expression f = 3 * pow(x, 2) + 2 * x;
  const bool ok = exact_routes(f, x) && numeric_route_within_radius(f, x)
                  && rational_power_closes_route(x);
  say("conferencia: fechada==12 exato, TFC==12 via equivalent(), numerica dentro do raio.\n" +
      std::string(ok ? "\nDEMO OK: rotas fechada/TFC/numérica concordam em 12." : "\nDEMO FALHOU") + "\n");
  std::fflush(stdout);
  return ok ? 0 : 1;
}