// Tour da superfície pública — o que dá para escrever HOJE, e o que cada chamada devolve de verdade.
//
// Este arquivo é documentação executável: ele não afirma resultados, ele mostra a FORMA das chamadas
// e imprime o que o esqueleto faz. Cada bloco explica a decisão por trás da API naquele ponto, porque
// a assinatura sozinha não diz por que existe.
//
// Leitura do saida:
//   dump prefixado (add/mul/pow)  — arvore construida sem avaliacao (D12: ainda nao ha forma canonica);
//   "esperado (futuro)"           — o resultado que o Algebra Engine deve produzir depois;
//   motivo estruturado            — ausencia declarada (FailureKind/NumericStatus), nunca silencio.
#include <symmath/symmath.hpp>

#include <iostream>
#include <string>
#include <vector>

using namespace symmath;

namespace {

const Expression x = symbol("x");
const Expression y = symbol("y");

void section(const char* title) { std::cout << "\n-- " << title << "\n"; }

}  // namespace

int run_body() {
  std::cout << "SymMath " << symmath_version()
            << " — tour da API (build de stub: " << (is_debug_stub_build() ? "sim" : "nao") << ")\n";

  // --- Construcao: a arvore guarda estrutura, texto so aparece na impressao --------------------
  section("construcao e impressao");
  const Expression polynomial = pow(x + number(1), number(3));
  const Expression fraction = number(1) / x;                 // mul(1, pow(x,-1))
  const Expression numbers = list({number(1), rational(1, 2)});
  std::cout << "  " << format(polynomial) << "\n"
            << "  esperado (futuro): (x+1)^3\n"
            << "  " << format(fraction) << " | " << format(numbers) << "\n"
            << "  nos em (x+1)^3: " << count_nodes(polynomial)
            << "; cabe em 1024? " << (default_limits().exceeds(count_nodes(polynomial)) ? "nao cabe" : "sim")
            << "\n";

  // Hipoteses sao conjuncao tipada; disjuncao vive na AST (cond_or), nao aqui.
  const Assumptions hypotheses = assumptions({positive(x)}) && assumptions({nonzero(y)});
  std::cout << "  hipoteses: " << format(hypotheses) << "\n";

  // --- Padroes e regras: identidade por token, nunca por texto ---------------------------------
  section("padroes e regras");
  const Identifier u{"u"};
  RewriteRule squared = rule_delayed(1u, variable(u), [u](const MatchResult& match) {
    // Builder puro (C1): le as ligacoes e devolve arvore nova; nada de efeito colateral.
    return pow(match.bound(u), number(2));
  });
  const RewriteTable table = RewriteTable().with_rule(Identifier{"f"}, squared);
  std::cout << "  tabela com " << table.size() << " entrada(s); regra atrasada: "
            << (table.rules_for(Identifier{"f"}).front().delayed ? "sim" : "nao") << "\n";
  std::cout << "  replace_all ainda nao traverseia: " << format(replace_all(pow(x, 2), {squared})) << "\n";

  // --- Funcao como valor: termo, aplicacao e pipeline de etapas -------------------------------
  section("funcoes como valor");
  const Expression square_term = lambda({Identifier{"x"}}, pow(x, number(2)) + number(1));
  const Expression applied = apply_to_args(square_term, add({x, y}));
  ExprFunction square_step = [square_term](const Expression& input) {
    return apply_function(square_term, {input});
  };
  // compose_functions executa de dentro para fora; compose() ainda eh esqueleto (ordem nao observavel).
  const ExprFunction twice = compose_functions(square_step, square_step);
  std::cout << "  termo aplicado: " << format(applied) << "\n"
            << "  funcao composta: " << format(twice(number(2))) << "\n";

  // --- Simplificacao auditável: custo declarado e desempate determinístico ---------------------
  section("candidatas e ordem estrutural");
  SimplifyOptions options;
  options.cost = with_penalty(node_count_cost(), [](const Expression& expression) {
    return expression.type() == NodeType::Pow ? 8 : 0;   // penalidade explícita, não heurística escondida
  });
  options.scope = TransformationScope::Extended;
  const std::vector<Expression> candidates = candidate_forms(polynomial, hypotheses, options);
  std::cout << "  candidatas: " << candidates.size()
            << "; melhor eh a entrada enquanto nao ha motor: "
            << (best_candidate(polynomial, hypotheses, options) == polynomial ? "sim" : "nao") << "\n";
  // structural_order é o critério que permite ordenar formas sem depender de hash nem de dump.
  std::cout << "  ordem estrutural: x < y? " << (structural_order(x, y) < 0 ? "sim" : "nao")
            << "; nulo vem antes de tudo? " << (structural_order(Expression(), x) < 0 ? "sim" : "nao")
            << "\n";

  // --- Matriz como valor imutável ------------------------------------------------------------
  section("matrizes");
  const Matrix matrix = Matrix::from_rows({{x, number(2)}, {number(3), y}});
  const Matrix block = matrix.block(span(1, 1), all());       // Index reaproveitado
  std::cout << "  " << matrix.rows() << "x" << matrix.cols()
            << "; bloco superior esquerdo: " << format(block.at(1, 1)) << "\n"
            << "  transposta: " << format(matrix.transpose().at(1, 2)) << "\n"
            << "  produto por identidade nao colapsa (sem forma canonica): "
            << format(matmul(matrix, Matrix::identity(2)).at(1, 1)) << "\n";

  // --- Solver: ausencia declarada vale mais que lista vazia -----------------------------------
  section("solver e ausencia provada");
  const SolutionSet solutions = solve({cond_equal(pow(x, 2), number(1))}, {x});
  std::cout << "  size=" << solutions.size() << ", empty=" << (solutions.empty() ? "sim" : "nao")
            << ", proven_empty=" << (solutions.proven_empty() ? "sim" : "nao")
            << ", motivo=" << failure_kind_name(solutions.failure) << "\n";

  // --- Eixo numerico: tipo diz quanto se sabe, nao só o valor --------------------------------
  section("eixo numerico");
  const Approximation evaluation = n_value(sqrt(number(2)), 20);
  std::cout << "  n_value: bound=" << bound_kind_name(evaluation.bound)
            << " (numero sem rastreio seria exatamente o erro que este modulo evita)\n";
  const FindRootResult bracketed = find_root_bracketed(pow(x, 2) - number(2), x, Rational{-2}, Rational{2});
  std::cout << "  bisseção com borda: status=" << numeric_status_name(bracketed.status)
            << ", motivo=" << failure_kind_name(bracketed.failure) << "\n";

  std::cout << "\nNada acima foi calculado: o nucleo constroi e declara. Ver docs/API.md.\n";
  return 0;
}

int main() {
#ifdef SYMMATH_NO_EXCEPTIONS
  // Modo embarcado: coordenada fora do alcance e dimensão incompatível são trap, não exceção.
  // Não há o que capturar — e não há também como demonstrar o rejeito dentro do processo.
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
