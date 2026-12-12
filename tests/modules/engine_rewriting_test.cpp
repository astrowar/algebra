// Módulo engine-rewriting — VALORES DOURADOS da REESCRITA por regras REAL: replace_all/
// replace_part/replace_at_levels/apply_at_levels via internal/walk.hpp com ponto fixo acotado,
// fábricas de regra (definitions.cpp), conjuntos e motor transform (rules.cpp).
// O CASAMENTO estrutural de padrões tem suíte própria: tests/modules/engine_matching_test.cpp.
#include "../harness.hpp"

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression cf(std::initializer_list<Expression> args, const char* name = "f") {
  return custom_function(Identifier{name}, std::vector<Expression>(args));
}

// --- Reescrita: replace_all, prioridade, :> tardia, ponto fixo acotado ---------
void test_replace_all_cobrencia() {
  const RewriteRule zero_fns = rule_immediate(1u, of_type(NodeType::Fn), number(0));
  check(expr_equal(replace_all(add({sin(X()), cos(Y())}), {zero_fns}), add({N(0), N(0)})),
        "regra por tipo aplica em TODAS as ocorrências (TR-01..TR-04 adaptados)");

  // Prioridade: primeira regra que casa vence o nó (ordem de inserção).
  const RewriteRule first_wins = rule_immediate(2u, of_type(NodeType::Rational), number(0));
  const RewriteRule second = rule_immediate(3u, of_type(NodeType::Rational), number(1));
  check(expr_equal(replace_all(add({X(), N(5)}), {first_wins, second}), add({X(), N(0)})),
        "prioridade por ordem de inserção, sem cascade no mesmo nó");

  // :> tardia: o lado direito só é avaliado onde a regra casa.
  int evaluations = 0;
  const RewriteRule delayed = rule_delayed(4u, of_type(NodeType::Symbol), [&](const MatchResult&) {
    ++evaluations;
    return number(0);
  });
  check(expr_equal(replace_all(add({X(), Y()}), {delayed}), add({N(0), N(0)})),
        "regra atrasada reescreve cada nó que casa");
  check(evaluations == 2, "lado direito avaliado exatamente nas aplicações (não nos nós residuais)");
}

// Ponto fixo acotado + ausências honestas.
void test_replace_all_ponto_fixo() {
  // Ponto fixo: regra constante estabiliza em duas passadas comparáveis.
  const RewriteRule squash = rule_immediate(5u, any(), number(7));
  check(expr_equal(replace_all(add({X(), Y()}), {squash}), number(7)),
        "qualquer nó vira 7; raiz vencida => forma final number(7)");

  // Crescimento controlado: x -> x+1 repete até o teto (limite documentado, não laço infinito).
  const RewriteRule grow = rule_delayed(6u, variable(Identifier{"a"}),
                                        [](const MatchResult& m) { return m.bound(Identifier{"a"}) + N(1); });
  const Expression grown = replace_all(X(), {grow});
  check(count_nodes(grown) > 30 && count_nodes(grown) <= 1024,
        "regra autorreprodutiva para no tetos de ResourceLimits, determinística");

  // Sem regras: árvore NOVA com o mesmo conteúdo estrutural.
  const Expression source = pow(add({X(), Y()}), 2);
  check(expr_equal(replace_all(source, {}), source),
        "lista vazia devolve árvore com mesmo conteúdo estrutural");
}

// --- replace_part: índice linear pré-order e bounds ---------------------------
void test_replace_part_dourado() {
  // pow(add(x,y),2): pré-order = [Pow, Add, x, y, 2].
  const Expression source = pow(add({X(), Y()}), 2);
  check(expr_equal(replace_part(source, 2, N(5)), pow(add({N(5), Y()}), 2)),
        "índice 2 troca o primeiro operando de Add");
  check(expr_equal(replace_part(source, 4, N(9)), pow(add({X(), Y()}), N(9))),
        "índice 4 (pré-order profundo) troca o expoente");
  check(expr_equal(replace_part(source, 0, N(5)), N(5)),
        "índice 0 substitui a árvore inteira pela substituição");
  EXPECT_REJECT(replace_part(source, 5, N(5)), "índice além do alcance é entrada inválida");
  EXPECT_REJECT(replace_part(source, -1, N(5)), "índice negativo é entrada inválida");
  EXPECT_REJECT(replace_part(source, 0, Expression()), "substituto nulo é entrada inválida");
}

// --- apply_at_levels e replace_at_levels ---------------------------------------
void test_niveis_dourados() {
  const Expression nested = pow(add({X(), Y()}), 2);
  // LevelSpec{1,false}: nós de nível 1 (Add e 2) trocam de cabeçalho.
  const Expression expected = pow(cf({X(), Y()}), cf({}, "f"));
  check(expr_equal(apply_at_levels(symbol("f"), nested, LevelSpec{1, false}), expected),
        "apply_at_levels troca o cabeçalho dos nós qualifying preservando operandos");
  check(expr_equal(apply_at_levels(symbol("f"), nested, at_depth(0)), cf({add({X(), Y()}), N(2)}, "f")),
        "depth 0 troca somente o cabeçalho da raiz");
  const Expression lambda_term = lambda({Identifier{"t"}}, X());
  check(apply_at_levels(lambda_term, add({X(), Y()}), at_depth(0)).type() == NodeType::Apply,
        "termo sem identidade cai em apply_function (não força nome inventado)");

  const RewriteRule zero_fns = rule_immediate(1u, of_type(NodeType::Fn), number(0));
  check(expr_equal(replace_at_levels(add({sin(X()), cos(Y())}), {zero_fns}, first_level()),
                   add({N(0), N(0)})),
        "replace_at_levels restringe a aplicação aos níveis do LevelSpec");
  const RewriteRule squash = rule_immediate(2u, any(), number(7));
  check(expr_equal(replace_at_levels(nested, {squash}, LevelSpec{-1, true}), number(7)),
        "include_self permite reescrever a raiz antes de descer");
}

// --- Regras/fábricas (contratos de definitions.cpp já reais) -------------------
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

// Rewrite real (definitions.cpp): despacho exige subject; forma/estabilidade auditáveis.
void test_rewrite_executavel() {
  const Identifier f{Identifier{"f"}};
  const Expression structural = add({X(), N(1)});
  const RewriteTable empty_table = RewriteTable{}.with_rule(f, rule_immediate(1u, any(), number(0)));
  const RewriteOutcome scoped = rewrite(structural, empty_table);
  check(scoped.expression == structural && scoped.stabilized && !scoped.failed(),
        "nó estrutural nunca despacha definições: forma preservada e estabilizada");
  check(scoped.iterations >= 1 && scoped.applied.empty(),
        "motor rodou ao menos uma passada sem aplicar regra alguma");

  const Expression defined = cf({X()}, "f");
  // Nota: o default de rewrite usa every_level(), que nao qualifica a raiz; definições na
  // própria expressão exigem including_root (gap reportado ao dono do definitions.cpp).
  const RewriteOutcome applied = rewrite(defined, empty_table, RewriteOptions{}, LevelSpec{-1, true});
  check(expr_equal(applied.expression, number(0)) && applied.stabilized && !applied.failed(),
        "definição de f reescreve f[x] -> 0 e estabiliza");
  check(applied.applied == std::vector<RuleId>{1u}, "auditoria registra a regra aplicada");
}

// Conjuntos de regras (rules.cpp reais): presets declarados + dedup por RuleId.
void test_conjuntos_de_regras() {
  check(algebraic_rules().size() == 3 && polynomial_rules().size() == 2,
        "presets algébrico/polinomial têm os tamanhos declarados");
  check(rational_rules().size() == 1 && trigonometric_rules().size() == 3,
        "presets racional/trigonométricos têm os tamanhos declarados");
  check(complex_rules().size() == 1 && special_function_rules().size() == 3,
        "presets complexo/especiais têm os tamanhos declarados");
  Rule probe_a{7u, [](const Expression&, const TransformContext&) { return RuleResult::produced(number(0)); }};
  Rule probe_b{7u, [](const Expression&, const TransformContext&) { return RuleResult::produced(number(1)); }};
  Rule probe_c{8u, probe_a.apply};
  const RuleSet base{std::vector<Rule>{probe_a}};
  const RuleSet union_set = union_of(base, RuleSet{std::vector<Rule>{probe_b, probe_c}});
  check(union_set.size() == 2, "union_of deduplica por RuleId mantendo a PRIMEIRA ocorrência");
  check(base.with_rule(probe_c).size() == 2 && base.size() == 1,
        "with_rule devolve NOVO conjunto, original intacto");
  const RuleResult none = RuleResult::not_applicable();
  check(!none.applied && none.expression.is_null(), "'não aplicada' ≠ 'aplicada com resultado idêntico'");
}

// Transform real (rules.cpp): identidades seguras em ponto fixo demonstrável.
void test_transform_dourado() {
  const TransformResult zero_drop = transform(add({X(), N(0)}), algebraic_rules());
  check(expr_equal(zero_drop.expression, X()) && zero_drop.converged(),
        "x+0 -> x via preset algébrico, convergência demonstrada");
  check(!zero_drop.failed() && !zero_drop.applied.empty(), "conclusão limpa sem falha; auditoria preenchida");
  const TransformResult mul_zero = transform(mul({N(0), X()}), algebraic_rules());
  check(expr_equal(mul_zero.expression, N(0)) && mul_zero.converged(), "0*x -> 0 (identidade segura)");
  const TransformResult sin_zero = transform(sin(N(0)), trigonometric_rules());
  check(expr_equal(sin_zero.expression, N(0)) && sin_zero.converged(), "sin(0) -> 0 via preset trig");
  const TransformResult no_rules = transform(X(), RuleSet{});
  check(no_rules.stop_reason == StopReason::NoRules && !no_rules.failed(),
        "conjunto vazio: NoRules sem falha (motor existe, nada a aplicar)");
  const TransformResult cycle = transform(X(), transformation_rules(
      {RuleSet{std::vector<Rule>{Rule{9u, [](const Expression& e, const TransformContext&) {
         return RuleResult::produced(add({e, X()})); }}}}}));
  check(cycle.failed() && !cycle.converged(),
        "regra autorreprodutiva é interrompida por política de recursos (ciclo/teto)");
}

// --- Determinismo (contrato C1) -------------------------------------------------
void test_determinismo() {
  const Expression source = add({sin(X()), cos(Y())});
  const RewriteRule rule = rule_immediate(1u, of_type(NodeType::Fn), number(0));
  check(expr_equal(replace_all(source, {rule}), replace_all(source, {rule})),
        "replace_all é função pura: mesma entrada, mesma saída");
}

}  // namespace

int main() {
  std::cout << "SymMath " << symmath_version() << " — modulo engine-rewriting\n";
  scenario("replace-all-cobrencia", test_replace_all_cobrencia);
  scenario("replace-all-ponto-fixo", test_replace_all_ponto_fixo);
  scenario("replace-part-dourado", test_replace_part_dourado);
  scenario("niveis-dourados", test_niveis_dourados);
  scenario("regras-imediatas-e-diferidas", test_regras_imediatas_e_diferidas);
  scenario("tabela-por-valor", test_tabela_por_valor);
  scenario("rewrite-executavel", test_rewrite_executavel);
  scenario("conjuntos-de-regras", test_conjuntos_de_regras);
  scenario("transform-dourado", test_transform_dourado);
  scenario("determinismo", test_determinismo);
  return report("engine-rewriting valida");
}