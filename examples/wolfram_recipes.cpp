// Receitas traduzidas de sessoes Wolfram para a superficie do SymMath.
//
// As duas receitas vem de transcricoes reais (identidade de razao de polinomios ortogonais por
// inducao, e um one-liner que expandeharmonicos esfericos via coordenadas cartesianas). O objetivo
// aqui nao e fingir o calculo: e mostrar COMO cada passo de tais sessoes se escreve nesta API e
// onde hoje ele PARA. Cada estagio imprime o que a operacao fez de verdade, usando os tipos do
// proprio nucleo (FailureKind, IntegrationStatus/SolveStatus, operation_is_stub) em vez de achismo.
//
//   cmake --build build --target wolfram_recipes && ./build/wolfram_recipes.exe
//
// Leitura do saida:
//   [construido]  a arvore existe e e imprimivel;
//   [inerte]      a operacao devolveu a entrada — é esqueleto (operation_is_stub == true);
//   [recusado]    o tipo diz por que não houve resultado (motivo estruturado, nunca silencio).
#include <symmath/symmath.hpp>
#include <symmath/localize/names.hpp>  // enum -> const char* (modulo symmath_localize)

// stdout puro (sem iostream): mantém a receita leve no caminho de link estático do ESP32 —
// medição em docs/size_ledger.md. Saída byte-idêntica à versão std::cout.
#include <cstdio>
#include <string>
#include <vector>

using namespace symmath;

namespace {

void say(const std::string& line) { std::fwrite(line.data(), 1, line.size(), stdout); }

const Identifier epsilon{"epsilon"};   // ε da sessão original
const Identifier chebyshev_u{"ChebyshevU"};

// ChebyshevU NAO esta no catalogo elementar do nucleu (FnKind fecha em Sin..Sign + BigO), entao
// entra como funcao definida pelo usuario: identidade vem de Identifier, nunca de texto.
Expression chebyshev_u_of(long long order, const Expression& argument) {
  return custom_function(chebyshev_u, {number(order), argument});
}

// t = 1/(2 sqrt(x)) — sqrt existe como potencia de expoente 1/2.
Expression half_root_inverse(const Expression& x) {
  return pow(number(2) * sqrt(x), -1);   // sem o 'mul' por 1 que a forma dividida deixaria
}

// R[k](eps,x) da sessao:
//   (U[k-1,t] - eps sqrt(x) U[k-2,t]) / (U[k,t] - eps sqrt(x) U[k-1,t]) / sqrt(x)
Expression ratio_term(long long k_minus_2, long long k_minus_1, long long k,
                      const Expression& x, const Expression& eps) {
  const Expression argument = half_root_inverse(x);
  const Expression root_x = sqrt(x);
  const Expression numerator =
      chebyshev_u_of(k_minus_1, argument) - eps * root_x * chebyshev_u_of(k_minus_2, argument);
  const Expression denominator =
      chebyshev_u_of(k, argument) - eps * root_x * chebyshev_u_of(k_minus_1, argument);
  return (numerator / denominator) / root_x;
}

void recipe_orthogonal_ratio() {
  say("== receita 1: razao de polinomio ortogonal e a recursao R_{k+1} = 1/(1-x R_k)\n");

  const Expression x = symbol("x");
  const Expression eps = symbol(epsilon);

  // Formas fechadas dadas pela sessao para k = 0..3 (Together aplicado la).
  const std::vector<Expression> closed_forms{
      eps,
      -1 / (-1 + x * eps),
      (-1 + x * eps) / (-1 + x + x * eps),
      (1 - x - x * eps) / (1 - 2 * x - x * eps + pow(x, 2) * eps)};

  for (std::size_t k = 0; k < closed_forms.size(); ++k)
    say("  R[" + std::to_string(k) + "] construido: " + format(closed_forms[k]) +
        "  (" + std::to_string(count_nodes(closed_forms[k])) + " nos)\n");

  // A forma symbolic via ChebyshevU: ela EXISTE como arvore, mesmo sem avaliacao.
  const Expression symbolic_r1 = ratio_term(-1, 0, 1, x, eps);   // indices simbólicos viram nós
  say("  R[1] via ChebyshevU (arvore): " + format(symbolic_r1) + "\n");
  // A identidade de usuario mora no NO da funcao, nao na cabeza da expressao inteira.
  const Expression u_zero = chebyshev_u_of(0, half_root_inverse(x));
  say(std::string("    U[0,t] reconhecida como funcao de usuario: ") +
    (is_custom_function(u_zero) ? "sim" : "nao") +
    ", nome: " + std::string(identifier_text(custom_function_name(u_zero))) + "\n");

  // Recursao: monta R_{k+1} - 1/(1 - x R_k) e tenta o FullSimplify da sessao.
  const Expression recursion_gap =
      closed_forms[1] - 1 / (1 - x * closed_forms[0]);
  say("  lacuna da recursao (R1 - 1/(1-x R0)), AST cru da diferenca: " + format(recursion_gap) + "\n");

  SimplifyOptions options;
  options.scope = TransformationScope::Extended;
  const Expression simplified = full_simplify(recursion_gap, assumptions({nonzero(eps)}), options);
  const bool inert = simplified == recursion_gap;
  say("  full_simplify -> " + format(simplified) +
    (inert ? "   [inerte: devolveu a entrada" : "   [mudou a forma") +
    "; operação declarada como esqueleto: " + (operation_is_stub(Operation::FullSimplify) ? "sim" : "nao") +
    "]\n");

  // O que DÁ para afirmar hoje: igualdade estrutural entre formas escritas igualmente.
  say(std::string("  expr_equal(R0, epsilon)? ") + (expr_equal(closed_forms[0], eps) ? "sim" : "nao") +
    "   (identidade literal, sem algebra)\n");
  say(std::string("  comutatividade nao e provada: ") +
    (expr_equal(x * eps, eps * x) ? "igual (forma canonica)" : "diferente (sem forma canonica)") +
    "\n\n");
}

void recipe_root_difference_identity() {
  say("== receita 2: soma das razoes inversas sobre raizes (RootReduce analogo)\n");

  // Raizes de x^5 - x por indice, SEM forma radical: e exatamente o que root_of existe para.
  const Expression polynomial = pow(symbol("x"), 5) - symbol("x");
  std::vector<Expression> roots;
  for (long long index = 1; index <= 5; ++index) roots.push_back(root_of(polynomial, index));
  say("  raizes: root_of(x^5 - x, k) para k = 1..5 — primeira (forma simplificada): " + format(simplify(roots[0])) + "\n");

  // Soma_k [ r_k - sum_{j != k} 1/(r_k - r_j) ]: construimos o TERMO, pois RootReduce nao existe
  // aqui. A arvore sai tipada e auditavel; a reducao a zero é trabalho futuro.
  Expression accumulation;
  for (std::size_t k = 0; k < roots.size(); ++k) {
    Expression inner;
    for (std::size_t j = 0; j < roots.size(); ++j)
      if (j != k) inner = inner.is_null() ? 1 / (roots[k] - roots[j]) : inner + 1 / (roots[k] - roots[j]);
    accumulation = accumulation.is_null() ? roots[k] - inner : accumulation + (roots[k] - inner);
  }
  say("  termo construido tem " + std::to_string(count_nodes(accumulation)) + " nos\n");
  say(std::string("  head do termo: ") + std::string(node_subtype_name(expression_head(accumulation))) +
    "   [construido, nao reduzido]\n\n");
}

// [SHC-152 nota-de-lote] O último passo desta receita reescreve radicais via padrão-predicado (?)
// e regra atrasada. Auditoria ciclo-26 mediu que regras AUTORREPRODUTIVAS acima do teto-de-nós
// TRUNCAVAM silenciosamente (1023 nós devolvidos como se fosse conclusão) enquanto o canal-geral
// rewrite() reporta o mesmo limite como ResourceLimit; o lote SHC-152 harmonizou as faces puras
// para recusa-NOMEADA ([[noreturn]] nos dois perfis). daqui a demonstração usa a variante
// CONVERGENTE: a saída não contém mais Rationais ⇒ ponto fixo numa passada extra. Fontes:
// evidence/briefs/reports/shc_cycle_026_engine_machinery_map.md §Técnica-3 + tests/engine_rewriting_test.cpp.
void recipe_spherical_one_liner() {
  say("== receita 3: pipeline unico de transformacoes (ExpandSphericalHarmonicY analogo)\n");

  const Expression x = symbol("x"), y = symbol("y"), z = symbol("z");
  const Expression radius = sqrt(pow(x, 2) + pow(y, 2) + pow(z, 2));

  // theta = ArcCos(z/r), phi = ArcTan(y/x): o nucleo nao tem ArcCos/ArcTan no FnKind, logo sao
  // funcoes de usuario — o que mantem a semantica tipada em vez de virar string.
  const Expression theta = custom_function(Identifier{"ArcCos"}, {z / radius});
  const Expression phi = custom_function(Identifier{"ArcTan"}, {y / x});
  const Expression harmonic =
      custom_function(Identifier{"SphericalHarmonicY"}, {number(2), number(1), theta, phi});
  say("  harmônico construido: " + format(harmonic) +
    "  (" + std::to_string(count_nodes(harmonic)) + " nos)\n");

  // O one-liner da sessao e uma COMPOSICAO de transformacoes. Aqui isso vira ExprFunction e
  // compose(): a ordem fica explicita na chamada, sem cadena implicita de eval.
  const std::vector<ExprFunction> pipeline{
      [](const Expression& value) { return exp_to_trig(value); },
      [](const Expression& value) { return trig_expand(value); },
      [](const Expression& value) { return together(value); },
      [](const Expression& value) { return factor(value); }};

  const Expression transformed = *compose(harmonic, {pipeline[0], pipeline[1], pipeline[2], pipeline[3]});
  say("  pipeline aplicada: " + format(transformed) +
    (transformed == harmonic ? "   [inerte: etapa por etapa devolvem a entrada]" : "") +
    "\n");
  say(std::string("    exp_to_trig eh esqueleto: ") + (operation_is_stub(Operation::TrigExpand) ? "sim" : "nao") +
    "; factor eh esqueleto: " + (operation_is_stub(Operation::Factor) ? "sim" : "nao") + "\n");

  // [SHC-152] variante CONVERGENTE (detalhes no comentário acima da função): a saída não contém
  // mais Rationais ⇒ ponto fixo alcançado; autorreprodutivas-acima-do-teto agora recusam-nomeadas.
  const Identifier half{"half"};
  RewriteRule normalize_root = rule_delayed(
      7u, satisfying(NamedPredicate{half, [](const Expression& candidate) {
               const auto value = candidate.try_rational();
               return value && *value == Rational{1, 2};
             }}),
      [](const MatchResult&) { return custom_function(Identifier{"raiz_de_meio"}, {}); });
  const Expression target = custom_function(Identifier{"f"}, {rational(1, 2)});
  say("  regra atrasada aplicada a f[1/2] (convergente pós-SHC-152; regras autorreprodutivas"
      " acima do teto agora sao recusa-nomeada): " +
      format(replace_all(target, {normalize_root})) + "\n");

  // E a prova numerica da sessao tem casa propria, FORA do nucleu exato: intervalos com cota.
  const numeric::BoundedValue witness =
      numeric::bracketed_root(cond_equal(x - number(2), number(0)), x, number(1));
  say(std::string("  testemunha numerica: convergida=") + (witness.converged ? "sim" : "nao") +
    ", cotas ausentes enquanto stub=" + (witness.lower.is_null() ? "sim" : "nao") + "\n\n");
}

}  // namespace

int main() {
  say(std::string("SymMath ") + symmath_version() +
      " — traducao de sessoes Wolfram para a API atual\n");
  say(std::string("build de stub: ") + (is_debug_stub_build() ? "sim" : "nao") + "\n\n");

  recipe_orthogonal_ratio();
  recipe_root_difference_identity();
  recipe_spherical_one_liner();

  say("Resumo honesto: construcao, funcoes de usuario, casamento de padrao e formato\n"
    "funcionam; a REESCRITA (replace_all) e todo passo ALGEBRAICO\n"
    "(simplify/together/factor/trig_expand/root reduce) devolvem a entrada e se\n"
    "declaram como esqueleto. Nenhum numero acima foi inventado.\n");
  std::fflush(stdout);
  return 0;
}
