// Demo de uso real: RESOLVER E VERIFICAR SUBSTITUINDO.
//
// Fluxo completo que um usuário escreve na prática:
//   (1) formula a equação cúbica com a API;
//   (2) resolve com solve();
//   (3) VERIFICA cada solução substituindo na equação original e exigindo residual EXATAMENTE
//       zero (racionais exatos — tolerância da casa para este tipo de asserção);
//   (4) cruza com factor(): o produto fatorado deve ser equivalent() ao polinômio de partida.
//
// Sem double envolvido: tudo é aritmética racional exata dentro do núcleo. O demo sai não-zero
// se qualquer verificação falhar — é registrado no ctest como demo_solve_verify.
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

// stdout puro (sem iostream): mantém o demo leve no caminho de link estático do ESP32 —
// medição em docs/size_ledger.md. Saída byte-idêntica à versão std::cout.
#include <cstdio>
#include <string>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

// Regra do dono (tests/CONVENTIONS.md §Forma simplificada): resultados impressos saem na forma
// mais simplificada publicamente; as verificacoes continuam com as expressoes originais.
std::string simp(const Expression& e) { return format(simplify(e)); }

std::string root_list(const SolutionSet& solutions) {
  std::string out;
  for (const auto& solution : solutions.solutions)
    for (const Replacement& replacement : solution)
      out += "  " + simp(replacement.from) + " = " + simp(replacement.to) + "\n";
  return out;
}

bool residual_is_exact_zero(const Expression& poly, const Expression& root) {
  const Expression residual = full_simplify(substitute(poly, {{symbol("x"), root}}));
  return is_kind(residual.type(), NumericNodeType::Rational) && residual.rational_value().is_zero();
}

}  // namespace

int main() {
  const Expression x = symbol("x");
  // (x-1)(x-2)(x-3) expandido: raízes racionais 1, 2, 3.
  const Expression poly = pow(x, 3) - 6 * pow(x, 2) + 11 * x - 6;
  say("Equacao: " + simp(poly) + " = 0\n");

  const SolutionSet solutions = solve({cond_equal(poly, number(0))}, {x});
  say(std::string("solve status=") + solve_status_name(solutions.status) + ", raizes=" +
      std::to_string(solutions.size()) + "\n" + root_list(solutions));

  bool ok = solutions.status == SolveStatus::Complete && solutions.size() == 3;
  for (const auto& solution : solutions.solutions) {
    for (const Replacement& replacement : solution) {
      const bool zero = residual_is_exact_zero(poly, replacement.to);
      say(std::string("  resíduo em ") + simp(replacement.to) + ": " +
          (zero ? "0 EXATO" : "NAO-ZERO <<<") + "\n");
      ok = ok && zero;
    }
  }

  const bool factor_agrees = equivalent(expand(factor(poly)), poly);
  say("factor(" + format(poly) + ") = " + simp(factor(poly)) + "\n" +
      "expand(factor(p)) equivalente a p: " + (factor_agrees ? "sim" : "NAO <<<") + "\n");
  ok = ok && factor_agrees;

  say(std::string(ok ? "\nDEMO OK: todas as soluções verificam por substituição exata." : "\nDEMO FALHOU") + "\n");
  std::fflush(stdout);
  return ok ? 0 : 1;
}