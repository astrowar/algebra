// Módulo engine-rewriting: padrões com predicado de três valores, regras e tabelas de definição.
// O fecho sem identidade devolve Indeterminate — nunca "diferente" silencioso.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_padroes_e_kinds() {
  check(std::string(pattern_kind_name(PatternKind::Any)) == "any", "kind do padrão é diagnosticável");
  const Pattern named = satisfying(NamedPredicate{Identifier{"pos"}, [](const Expression&) { return true; }});
  const Pattern anonymous = satisfying(NamedPredicate{Identifier{}, [](const Expression&) { return true; }});
  check(pattern_equality(named, anonymous) == PatternEquality::Indeterminate,
        "fecho sem identidade devolve Indeterminate");
  check(pattern_equality(named, named) != PatternEquality::Different,
        "padrão nomeado igual a ele próprio não é 'diferente'");
  check(std::string(pattern_equality_name(PatternEquality::Equal)) == "equal", "nome estável");
}

void test_igualdade_de_padrao() {
  check(pattern_equal(any(), any()), "padrões estruturais iguais comparam iguais");
  check(!pattern_equal(of_type(NodeType::Add), of_type(NodeType::Mul)), "alvos distintos são diferentes");
  const Identifier x{Identifier{"x"}};
  check(pattern_equal(variable(x), variable(Identifier{"x"})), "variável por identidade, não por ponteiro");
  check(!pattern_equal(variable(x), variable(Identifier{"y"})), "nomes diferentes não se confundem");
}

void test_casamento_stub() {
  check(!match(X(), any()), "stub não casa: ausência explícita em vez de palpite");
  check(!match_with_bindings(add({X(), Y()}), variable(Identifier{"a"})).matched(),
        "match_with_bindings nasce não-casado");
  check(!match_q(sin(X()), of_type(NodeType::Fn)), "match_q segue o mesmo contrato honesto");
  MatchResult empty = MatchResult::unmatched();
  check(!empty.has(Identifier{"a"}) && empty.bound(Identifier{"a"}).is_null(),
        "consulta em resultado não-casado devolve ausência");
}

void test_regras_imediatas_e_diferidas() {
  const RewriteRule immediate = rule_immediate(1u, of_type(NodeType::Add), number(0));
  check(immediate.id == 1 && immediate.left.kind == PatternKind::OfType,
        "regra imediata carrega id fornecido pelo chamador (sem contador global)");
  bool invoked = false;
  const RewriteRule delayed = rule_delayed(2u, any(), [&](const MatchResult&) {
    invoked = true;
    return number(1);
  });
  delayed.right(MatchResult::unmatched());
  check(invoked, "lado direito diferido produz a forma a partir das ligações quando chamado");
}

void test_tabela_por_valor() {
  const Identifier f{Identifier{"f"}};
  const Identifier g{Identifier{"g"}};
  const RewriteTable table = RewriteTable{}.with_rule(f, rule_immediate(1u, any(), number(0)));
  check(table.size() == 1, "tabela construída por valor, sem registro global");
  check(table.rules_for(f).size() == 1 && table.rules_for(g).empty(),
        "regras indexadas por símbolo e isoladas entre si");
  auto rules = table.rules_for(f);
  rules.clear();
  check(table.rules_for(f).size() == 1, "rules_for devolve CÓPIA: mutação externa não vaza");
}

void test_rewrite_executavel() {
  const Identifier f{Identifier{"f"}};
  const RewriteTable table = RewriteTable{}.with_rule(f, rule_immediate(1u, of_type(NodeType::Add), number(0)));
  const Expression source = add({X(), Y()});
  const RewriteOutcome outcome = rewrite(source, table, RewriteOptions{});
  check(outcome.iterations == 0, "stub não itera; o campo existe para o motor real");
  check(outcome.failed(), "motivo estruturado sempre presente no outcome");
  check(outcome.expression == source, "forma preservada enquanto não há aplicação");
  const RewriteOutcome scoped = rewrite(source, table, RewriteOptions{}, at_depth(1));
  check(scoped.expression == source, "LevelSpec parametriza o mesmo conjunto de regras");
}

void test_conjuntos_de_regras() {
  const RuleSet base = algebraic_rules();
  check(base.empty(), "presets atuais vazios e declarados");
  Rule probe{7u, [](const Expression&, const TransformContext&) { return RuleResult::produced(number(0)); }};
  const RuleSet extended = base.with_rule(probe);
  check(base.size() == 0 && extended.size() == 1, "with_rule devolve NOVO conjunto, original intacto");
  check((base | polynomial_rules()).size() == 0, "união por operador| concatena por valor");
  const RuleResult none = RuleResult::not_applicable();
  check(!none.applied && none.expression.is_null(), "'não aplicada' ≠ 'aplicada com resultado idêntico'");
}

void test_substituicao_e_transform() {
  const Expression source = pow(add({X(), N(1)}), 2);
  const RewriteRule rule = rule_immediate(1u, any(), number(0));
  check(replace_all(source, {rule}) == source, "replace_all fiel enquanto nao ha percorrida");
  check(replace_part(source, 0, N(5)) == source, "replace_part devolve a forma intacta (stub)");
  check(replace_at_levels(source, {rule}, LevelSpec{-1, true}) == source,
        "replace_at_levels recebe LevelSpec e devolve a entrada");
  const TransformResult result = transform(source, algebraic_rules());
  check(result.expression == source && result.iterations == 0,
        "transform preserva a forma sem iterar");
  check(result.failed() && result.failure == FailureKind::NotSupported,
        "motor ausente se declara NotSupported (D14: failure prevalece sobre stop_reason)");
  check(result.applied.empty(), "nenhuma regra aplicada registrada pelo motor inexistente");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo engine-rewriting\n";
  scenario("padroes-e-kinds", test_padroes_e_kinds);
  scenario("igualdade-de-padrao", test_igualdade_de_padrao);
  scenario("casamento-stub", test_casamento_stub);
  scenario("regras-imediatas-e-diferidas", test_regras_imediatas_e_diferidas);
  scenario("tabela-por-valor", test_tabela_por_valor);
  scenario("rewrite-executavel", test_rewrite_executavel);
  scenario("conjuntos-de-regras", test_conjuntos_de_regras);
  scenario("substituicao-e-transform", test_substituicao_e_transform);
  return report("engine-rewriting valida");
}