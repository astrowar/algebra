// Demo da superfície algébrica — ESTAGIO ESQUELETO.
//
// Convenção deste arquivo: cada linha mostra o dump PREFIXADO do que foi construído ("obtido")
// e, logo acima, o resultado que o Algebra Engine deve produzir ("esperado"). O dump é honesto:
// add/mul/pow aparecem como foram escritos, porque ainda não existe forma canônica (D12) e
// operator== é igualdade estrutural. Comparar por string é justamente o que este projeto recusa.
//
// Regra de leitura: nada aqui é calculado. Quando o motor existir, as colunas "esperado" viram
// asserção verificável com equivalent(), nunca com comparação de texto (C2).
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

  // --- O que a superfície ganhou depois da primeira versão -------------------------------------
  // Ordem estrutural total: dá base para desempate determinístico sem depender de hash nem de dump.
  std::cout << "[ordem] structural_order(x,y) = " << structural_order(x, y)
            << "; nulo ordena antes: " << (structural_order(Expression(), x) < 0 ? "sim" : "nao") << "\n";

  // Matriz como VALOR imutável: retangular por construção, índice 1-based, sem broadcast silencioso.
  const Matrix matrix = Matrix::from_rows({{x, number(2)}, {number(3), y}});
  std::cout << "[matriz] " << matrix.rows() << "x" << matrix.cols()
            << "; produto por identidade nao colapsa: "
            << format(matmul(matrix, Matrix::identity(2)).at(1, 1)) << "\n";

  // Eixo numérico declarado: todo resultado traz BoundKind e motivo, nunca número solto.
  const Approximation evaluation = n_value(sqrt(number(2)), 20);
  std::cout << "[numerico] n_value bound=" << bound_kind_name(evaluation.bound)
            << "; solver reporta " << failure_kind_name(solve({cond_equal(x, number(0))}, {x}).failure)
            << " em vez de devolver vazio mudo\n";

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
