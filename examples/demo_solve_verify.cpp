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

#include <iostream>
#include <string>

using namespace symmath;

namespace {

std::string root_list(const SolutionSet& solutions) {
  std::string out;
  for (const auto& solution : solutions.solutions)
    for (const Replacement& replacement : solution)
      out += "  " + format(replacement.from) + " = " + format(replacement.to) + "\n";
  return out;
}

bool residual_is_exact_zero(const Expression& poly, const Expression& root) {
  const Expression residual = full_simplify(substitute(poly, {{symbol("x"), root}}));
  return residual.type() == NodeType::Rational && residual.rational_value().is_zero();
}

}  // namespace

int main() {
  const Expression x = symbol("x");
  // (x-1)(x-2)(x-3) expandido: raízes racionais 1, 2, 3.
  const Expression poly = pow(x, 3) - 6 * pow(x, 2) + 11 * x - 6;
  std::cout << "Equacao: " << format(poly) << " = 0\n";

  const SolutionSet solutions = solve({cond_equal(poly, number(0))}, {x});
  std::cout << "solve status=" << solve_status_name(solutions.status)
            << ", raizes=" << solutions.size() << "\n"
            << root_list(solutions);

  bool ok = solutions.status == SolveStatus::Complete && solutions.size() == 3;
  for (const auto& solution : solutions.solutions) {
    for (const Replacement& replacement : solution) {
      const bool zero = residual_is_exact_zero(poly, replacement.to);
      std::cout << "  resíduo em " << format(replacement.to) << ": "
                << (zero ? "0 EXATO" : "NAO-ZERO <<<") << "\n";
      ok = ok && zero;
    }
  }

  const bool factor_agrees = equivalent(expand(factor(poly)), poly);
  std::cout << "factor(" << format(poly) << ") = " << format(factor(poly)) << "\n"
            << "expand(factor(p)) equivalente a p: " << (factor_agrees ? "sim" : "NAO <<<") << "\n";
  ok = ok && factor_agrees;

  std::cout << (ok ? "\nDEMO OK: todas as soluções verificam por substituição exata."
                   : "\nDEMO FALHOU") << "\n";
  return ok ? 0 : 1;
}