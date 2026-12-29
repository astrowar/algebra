// Exemplo de Fisica: lancamento vertical a partir de uma altura (cinematica 1D).
//
// Problema: uma bola e lancada para cima com v0 = 20 m/s, a partir de h0 = 15 m,
// com g = 10 m/s^2.   h(t) = h0 + v0*t - (g/2)*t^2
//
//   (1) velocidade        v(t) = dh/dt
//   (2) instante do apice  v(t) = 0
//   (3) altura maxima      h(t_apice)
//   (4) instante do impacto h(t) = 0, com t > 0
//
// Estado do esqueleto: differentiate e solve sao STUBS. Por isso o exemplo faz duas coisas:
//   a) formula o problema com a API (e o que o motor devera resolver);
//   b) confere a resposta por aritmetica comum, independente do SymMath, para que a coluna
//      "esperado" seja verificada e nao apenas afirmada.
// Quando o motor for real, "obtido" deve ser EQUIVALENTE a "esperado" (comparar com
// equivalent(), nunca por dump: nao ha forma canonica ainda, ver D3/D12).
//
// O uso de double fica AQUI, fora do nucleo exato: o caminho aproximado do projeto vive em
// solver/numeric.hpp e expressa incerteza em cotas racionais (BoundedValue), nao em float solto.
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)
#include <cmath>
// stdout puro (sem iostream/sstream/iomanip): mantém o exemplo leve no caminho de link
// estático do ESP32 — medição em docs/size_ledger.md. %.4f reproduz exatamente
// std::fixed+setprecision(4); saída byte-idêntica à versão std::cout.
#include <cstdio>
#include <string>
using namespace symmath;
namespace {
void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }
struct Truth { double t_apex, h_max, t_ground; };
Truth analytic(double g, double v0, double h0) {
  return {v0 / g, h0 + v0 * v0 / (2 * g), (v0 + std::sqrt(v0 * v0 + 2 * g * h0)) / g};
}
std::string num(double x) {
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%.4f", x);
  return buf;
}
// Regra do dono (tests/CONVENTIONS.md §Forma simplificada): todo resultado IMPRESSO sai na
// forma mais simplificada publicamente. As comparacoes continuam com as expressoes originais.
std::string simp(const Expression& e) { return format(simplify(e)); }
std::string describe(const SolutionSet& s) {
  // "sem solução" e "não resolvi" precisam ser distinguíveis na saída: proven_empty diz qual é.
  std::string out = std::string("status=") + solve_status_name(s.status) +
                    ", falha=" + failure_kind_name(s.failure) +
                    ", solucoes=" + std::to_string(s.size()) +
                    ", ausencia_provada=" + (s.proven_empty() ? "sim" : "nao");
  for (const auto& solution : s.solutions)
    for (const Replacement& r : solution) out += "  [" + simp(r.from) + " -> " + simp(r.to) + "]";
  return out;
}
void row(const std::string& what, const std::string& expected, const std::string& got,
         bool stub_output = false) {
  // Sem este marcador, a saída do stub (devolve a entrada / nada resolvido) lê-se como
  // RESPOSTA ERRADA em vez de AUSÊNCIA.
  std::string line = "\n" + what + "\n  esperado: " + expected + "\n  obtido:   " + got;
  if (stub_output) line += "    <- stub: nenhum cálculo executado";
  say(line + "\n");
}
// Extração do corpo de main (portão de comprimento): conta quantas das quatro perguntas o motor
// REALMENTE resolveu — contado em vez de afirmado.
int resolved_by_motor(const SolutionSet& apex, const SolutionSet& ground,
                      const Expression& v, const Expression& h, const Expression& h_max) {
  return static_cast<int>(apex.failure != FailureKind::NotSupported) +
         static_cast<int>(ground.failure != FailureKind::NotSupported) +
         static_cast<int>(v != h) + static_cast<int>(h_max != h);
}
// Autoverificação da resposta analítica (não depende do SymMath).
bool analytic_check(long long g, long long v0, long long h0, const Truth& truth) {
  const auto height = [&](double s) { return h0 + v0 * s - 0.5 * g * s * s; };
  return std::fabs(height(truth.t_ground)) < 1e-9 &&
         std::fabs((v0 - g * truth.t_apex)) < 1e-12 &&
         std::fabs(height(truth.t_apex) - truth.h_max) < 1e-9;
}
}  // namespace
int main() {
  constexpr long long g = 10, v0 = 20, h0 = 15;   // SI; g/2 = 5 exato
  const Truth truth = analytic(g, v0, h0);
  const Expression t = symbol("t");
  // h(t) = h0 + v0 t - (g/2) t^2
  const Expression h = number(h0) + v0 * t - (g / 2) * pow(t, 2);
  say("Lancamento vertical: g=" + std::to_string(g) + " m/s^2, v0=" + std::to_string(v0) +
      " m/s, h0=" + std::to_string(h0) + " m\nh(t) = " + simp(h) + "\n");
  // (1) v(t) = dh/dt
  const Expression v = differentiate(h, t);
  row("(1) velocidade v(t)", "20 - 10 t", simp(v), v == h);
  // (2) apice: v(t) = 0
  const SolutionSet apex = solve({cond_equal(v, number(0))}, {t});
  row("(2) instante do apice", "t = " + num(truth.t_apex) + " s", describe(apex));
  // (3) altura maxima: h no instante do apice (v0/g, racional exato)
  const Expression h_max = substitute(h, t, rational(v0, g));
  row("(3) altura maxima", num(truth.h_max) + " m", simp(h_max), h_max == h);
  // (4) impacto: h(t) = 0 com t > 0, em R, com radicais (a outra raiz e negativa)
  SolveOptions options;
  options.domain = SolveDomain::Real;
  options.closed_form = ClosedFormPolicy::Radicals;
  const SolutionSet ground =
      solve({cond_equal(h, number(0))}, {t}, assumptions({positive(t)}), options);
  row("(4) instante do impacto",
      "t = 2 + sqrt(7) = " + num(truth.t_ground) + " s   (forma fechada valida para estes dados)",
      describe(ground));
  say("\nItens resolvidos pelo motor: " +
      std::to_string(resolved_by_motor(apex, ground, v, h, h_max)) + "/4"
      "  (0 enquanto differentiate/solve/substitute são stubs)\n");
  const bool ok = analytic_check(g, v0, h0, truth);
  say(std::string("\nConferencia analitica (h(t_impacto)=0, v(t_apice)=0, h(t_apice)=h_max): ") +
      (ok ? "ok" : "FALHOU") + "\n");
  std::fflush(stdout);
  return ok ? 0 : 1;
}
