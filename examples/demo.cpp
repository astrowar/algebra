// Demo da API proposta. ESTAGIO DUMMY: nenhuma operacao matematica e executada,
// entao o "obtido" reproduz a arvore construida em dump prefixado. As linhas
// "esperado" registram o resultado que o Algebra Engine deve produzir depois.
#include <symmath/symmath.hpp>

#include <iostream>

using namespace symmath;

namespace {

void show(const char* label, const char* expected, const Expression& actual) {
  std::cout << label << "\n    esperado (futuro): " << expected << "\n"
            << "    obtido (agora):   " << format(actual) << "\n";
}

}  // namespace

int run_body() {


  std::cout << "SymMath " << symmath_version()
            << " — build stub: " << (is_debug_stub_build() ? "sim" : "nao") << "\n\n";

  auto x = symbol("x");
  auto y = symbol("y");

  show("[expand]      pow(x + 1, 3)", "(x + 1)^3", expand(pow(x + 1, 3)));
  show("[expand_all]  pow(x + 2*y + 1, 4)", "<expansao completa>",
       expand_all(pow(x + 2 * y + 1, 4)));
  show("[factor]      x^2 - 5*x + 6", "(x - 2)*(x - 3)", factor(pow(x, 2) - 5 * x + 6));
  show("[simplify]    x^2 + 2*x + 1", "(x + 1)^2", simplify(pow(x, 2) + 2 * x + 1));
  show("[full_simp]   gamma(x)*gamma(1-x)", "pi/sin(pi*x)",
       full_simplify(gamma(x) * gamma(1 - x)));
  show("[together]    1/x + 1/y", "(x + y)/(x*y)", together(1 / x + 1 / y));
  show("[apart]       1/(x^2 - 1)", "1/(2*(x-1)) - 1/(2*(x+1))",
       apart(1 / (pow(x, 2) - 1), x));
  show("[cancel]      (x^2 - 1)/(x - 1)", "x + 1  [restricao: x != 1]",
       cancel((pow(x, 2) - 1) / (x - 1)));
  show("[collect]     3*x^2 + 2*x*y + 5*x", "<agrupado por x>",
       collect(3 * pow(x, 2) + 2 * x * y + 5 * x, x));
  show("[coefficient] coef de x^2", "5", coefficient(3 * pow(x, 3) + 5 * pow(x, 2), x, 2));
  show("[trig_expand] sin(x + y)", "sin(x)*cos(y) + cos(x)*sin(y)", trig_expand(sin(x + y)));
  show("[trig_reduce] sin(x)^2 + cos(x)^2", "1",
       trig_reduce(pow(sin(x), 2) + pow(cos(x), 2)));
  show("[assumptions] sqrt(x^2) com positive(x)", "x",
       simplify(sqrt(pow(x, 2)), assumptions({positive(x)})));

  std::cout << "\n[motor] regras declaradas: "
            << transformation_rules({algebraic_rules(), polynomial_rules()}).size() << "\n";
  TransformResult result = transform(pow(x + 1, 2), algebraic_rules());
  std::cout << "[motor] parada: " << stop_reason_name(result.stop_reason) << "\n";

  std::cout << "\n[estrutura] length((x^2-1)/(x-1)) = " << length((pow(x, 2) - 1) / (x - 1))
            << ", part(...,1) = " << format(part((pow(x, 2) - 1) / (x - 1), position(1))) << "\n";

  // Funcao como valor (ideia de Building Up Calculations).
  auto square = lambda({Identifier(std::string_view("x"))}, pow(x, 2) + 1);
  std::cout << "[funcao]  lambda = " << format(square) << "\n"
            << "[funcao]  applied = " << format(apply_function(square, {number(3)}))
            << "   (beta-reduction pendente)\n";

  ExprFunction identity = [](const Expression& e) { return e; };
  std::cout << "[composicao] map_terms/compose/fixed_point devolvem a entrada no esqueleto: "
            << format(compose(pow(x + 1, 2), {identity, identity})) << "\n";

    return 0;

  return 0;
}

int main() {
#ifdef SYMMATH_NO_EXCEPTIONS
  // Modo embarcado: entrada inválida é trap, não exceção — não há o que capturar.
  return run_body();
#else
  try {
    return run_body();
  } catch (const std::exception& error) {
    std::cerr << "excecao nao esperada no exemplo: " << error.what() << "\n";
    return 1;
  }
#endif
}
