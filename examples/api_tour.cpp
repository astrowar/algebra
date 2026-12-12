#include <symmath/symmath.hpp>

#include <chrono>
#include <iostream>

using namespace symmath;

int run_body() {


  auto x = symbol("x"), y = symbol("y");
  const Identifier u{"u"};

  auto e = pow(x + 1, 3);            // pow(add(x,1),3)
  auto frac = 1 / x;                 // mul(1,pow(x,-1))
  auto nums = list({number(1), rational(1, 2)});

  Assumptions hyp = assumptions({positive(x)}) && assumptions({nonzero(y)});

  RewriteRule rule = rule_delayed(1u, variable(u), [u](const MatchResult& m) {
    return pow(m.bound(u), 2);
  });
  RewriteTable table = RewriteTable().with_rule(Identifier{"f"}, rule);

  auto square = lambda({Identifier{"x"}}, pow(x, 2) + 1);
  auto applied = apply_to_args(square, add({x, y}));
  // funcao-valor vira ExprFunction atraves de apply_function
  ExprFunction square_step = [square](const Expression& input) {
    return apply_function(square, {input});
  };
  ExprFunction step = compose_functions(square_step, square_step);

  SimplifyOptions opts;
  opts.cost = with_penalty(node_count_cost(), [](const Expression& expression) {
    return expression.type() == NodeType::Pow ? 8 : 0;
  });

  opts.scope = TransformationScope::Extended;
  auto candidates = candidate_forms(e, hyp, opts);

  std::cout << format(e) << " | " << format(frac) << " | " << format(nums) << "\n"
            << "hyp: " << format(hyp) << " tabela: " << table.size()
            << " aplicada: " << format(applied) << " passo: " << format(step(applied))
            << " candidatas: " << candidates.size() << "\n";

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
