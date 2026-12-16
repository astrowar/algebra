// Módulo engine-rewriting — VALORES DOURADOS da REESCRITA por regras REAL: replace_all/
// replace_part/replace_at_levels/apply_at_levels via internal/walk.hpp com ponto fixo acotado,
// fábricas de regra (definitions.cpp), conjuntos e motor transform (rules.cpp).
// O CASAMENTO estrutural de padrões tem suíte própria: engine_matching_test.cpp.
#include "harness.hpp"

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
  // SHC-152 (auditoria c26): pré-fix o teto PARAVA-SILENCIOSAMENTE devolvendo a última forma
  // (medido: regra doubling → 1023 nós sem sinal = ausência-disfarçada-de-conclusão);
  // harmonizado para o canal-honesto com a MESMA política ResourceLimits do canal-geral:
  // recusa-nomeada [[noreturn]] nos dois perfis contratuais. Em builds NO_EXCEPTIONS o macro
  // segue a convenção da casa ([nao-verificavel-sem-excecoes] — precedência replace_part).
  const RewriteRule grow = rule_delayed(6u, variable(Identifier{"a"}),
                                        [](const MatchResult& m) { return m.bound(Identifier{"a"}) + N(1); });
  EXPECT_REJECT(replace_all(X(), {grow}),
                "regra autorreprodutiva acima dos tetos => RECUSA-NOMEADA (SHC-152; antes:"
                " truncamento silencioso medido pelo auditor c26)");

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

// --- [BUG-07 (=F9)] replace_part pela política D-index (Index tipado, base 1 canônica) -------
void test_bug07_replace_part_index_tipado() {
  // pow(add(x,y),2): pré-order = [Pow, Add, x, y, 2]; esperados construídos À MÃO.
  const Expression source = pow(add({X(), Y()}), 2);
  // Paridade de espaço de endereçamento: position(n) ≡ face legada no índice n−1 (mesma ordem
  // pré-order da árvore inteira; position(1) == raiz — a única diferença é a BASE declarada).
  bool parity = true;
  for (long long n = 1; n <= 5 && parity; ++n)
    parity = expr_equal(replace_part(source, position(n), N(7)),
                        replace_part(source, n - 1, N(7)));
  check(parity, "BUG-07: position(n) casa byte a byte com a face legada no índice n−1");
  check(expr_equal(replace_part(source, position(1), N(5)), N(5)),
        "BUG-07: position(1) é a raiz — troca a árvore inteira (base 1, sem índice cru)");
  check(expr_equal(replace_part(source, position(3), N(5)), pow(add({N(5), Y()}), 2)),
        "BUG-07: position(3) troca o primeiro operando de Add");
  check(expr_equal(replace_part(source, from_end(1), N(9)), pow(add({X(), Y()}), N(9))),
        "BUG-07: from_end(1) troca a última parte pré-order (o expoente)");
  check(expr_equal(replace_part(source, from_end(5), N(5)), N(5)),
        "BUG-07: from_end(size) coincide com position(1) — mesma raiz por construção");
  EXPECT_REJECT(replace_part(source, position(6), N(5)), "posição fora do alcance é inválida");
  EXPECT_REJECT(replace_part(source, from_end(6), N(5)), "from_end fora do alcance é inválido");
  EXPECT_REJECT(replace_part(source, all(), N(5)), "All é seleção múltipla: recusa nomeada");
  EXPECT_REJECT(replace_part(source, span(1, 2), N(5)), "Span é seleção múltipla: recusa nomeada");
  EXPECT_REJECT(replace_part(source, position(2), Expression()), "substituto nulo é inválido");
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

// --- ANCESTRAL-BLOCK: contrato documentado do early-return pós-substituição ---------------
// Verdade MEDIDA (probe .szwork/probe_levelspec.cpp): em cadeias g(h(x)) = sin(cos(x)), o
// primeiro nó qualifying trocado ENCERRA a ramificação (src/internal/walk.cpp, rebuild_levels —
// "se replacement retorna, NÃO desce"), então at_depth(1) ≡ at_depth(2) ≡ every_level colapsam
// no first-hit: TODOS produzem sin(f(x)); x no nível 2 jamais é visited. Contraste com a
// referência EXTERNA Wolfram (Apply[f, sin(cos(x)), {2}] alcançaria os nós profundos isolados —
// isso é referência documentada no comentário, NÃO expected deste produto). Quem precisa de
// alcance posicional profundo usa replace_part (índice linear pré-order). Nada aqui afrouxa
// assert: o pin fixa o comportamento real do motor como contrato.
void test_ancestral_block_contrato() {
  const Expression chain = sin(cos(X()));                 // raiz@0, cos@1, x@2
  const Expression collapsed = sin(cf({X()}, "f"));       // sin(f(x)): ancestral trocado engole x
  const Expression a3 = apply_at_levels(symbol("f"), chain, at_depth(1));
  const Expression a4 = apply_at_levels(symbol("f"), chain, at_depth(2));
  const Expression a5 = apply_at_levels(symbol("f"), chain, every_level());
  check(expr_equal(a3, collapsed) && expr_equal(a4, a3) && expr_equal(a5, a3),
        "ANCESTRAL-BLOCK [LEVELSPEC-DOC]: at_depth(k>=1) colapsa em first-hit em cadeias "
        "(early-return de rebuild_levels bloqueia descendentes; A3=A4=A5=sin(f(x)))");
  check(expr_equal(apply_at_levels(symbol("f"), chain, including_root()), cf({cos(X())}, "f")),
        "ANCESTRAL-BLOCK: at_depth(0)/including_root trocam SÓ a raiz sem descer (A6/A7)");
  RewriteRule seven = rule_immediate(9u, any(), number(7));
  check(expr_equal(replace_at_levels(chain, {seven}, first_level()), sin(number(7))),
        "ANCESTRAL-BLOCK: replace_at_levels obedece o MESMO bloqueio (cos trocado engole x)");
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

// ---------------------------------------------------------------------------
// [COR-01/F2b] Canal de DEFINIÇÕES: lookup origen-sensible + namespace único símbolo↔função.
// Cada golden confere el CONTEÚDO que carrega a distinção (id auditável em applied,
// origin do Identifier, forma preservada) e usa rota independente onde possível.
// Evidência medida nas sondas P1/P3/P4/P4b/E3/E4 do diagnóstico (findings F2/F11).
// Zero mudança de comportamento: tudo aqui pinava o CONTRATO atual documentado.
// ---------------------------------------------------------------------------
namespace {

const LevelSpec kAllLevels{-1, true};   // definições na própria expressão exigem including_root

Expression sym_of_origin(const char* text, Identifier::Origin origin) {
  return symbol(Identifier{text, origin});
}

Pattern one_arg_call() {
  Pattern pattern;
  pattern.kind = PatternKind::Any;
  pattern.parts = {variable(Identifier{"t"})};
  return pattern;
}

// (B) Duas entradas sob MESMO texto mas origens distintas coexistem isoladas; cada rota
// construída reconhece sua PRÓPRIA regra pelo id auditável (verificação independente por
// caminho distinto: rotas diferentes -> regras diferentes corretamente identificadas).
void check_cor01_origem_sensible() {
  const Identifier user_f{Identifier{"f"}};
  const Identifier gen_f{Identifier{"f", Identifier::Origin::Generated}};
  const RewriteTable both =
      RewriteTable{}.with_rule(user_f, rule_immediate(1u, any(), number(7)))
                        .with_rule(gen_f, rule_immediate(2u, any(), number(9)));
  check(both.rules_for(user_f).size() == 1 && both.rules_for(gen_f).size() == 1,
        "COR-01(B): duas entradas coexistem — mesmo texto, origins distintos, sem fusão");
  const RewriteOutcome via_user =
      rewrite(cf({X()}, "f"), both, RewriteOptions{}, kAllLevels);
  const RewriteOutcome via_gen =
      rewrite(custom_function(gen_f, std::vector<Expression>{X()}), both, RewriteOptions{}, kAllLevels);
  check(expr_equal(via_user.expression, number(7)) && via_user.applied == std::vector<RuleId>{1u},
        "COR-01(B) conteúdo: rota User dispara a regra id=1 (não a do vizinho Generated)");
  check(expr_equal(via_gen.expression, number(9)) && via_gen.applied == std::vector<RuleId>{2u},
        "COR-01(B) conteúdo: rota Generated dispara a regra id=2 — origem reconhecida");
}

// (B adversarial) Símbolo Generated NÃO empresta a regra User de mesmo texto: recusa honesta
// com auditoria vazia (medida P4: dispatch mudo seria o bug silencioso que F11 descreve).
void check_cor01_generated_nao_pede_emprestado() {
  const RewriteTable user_only =
      RewriteTable{}.with_rule(Identifier{"f"}, rule_immediate(1u, any(), number(7)));
  const Expression generated = sym_of_origin("f", Identifier::Origin::Generated);
  const RewriteOutcome outcome = rewrite(generated, user_only, RewriteOptions{}, kAllLevels);
  check(outcome.expression == generated && outcome.applied.empty() && outcome.stabilized,
        "COR-01(B) adversarial: origin Generated não herda regra User — forma intacta, applied vazio");
}

// (C guard + design) Namespace único por design estilo Wolfram: symbol f e função f(x)
// compartilham a entrada 'f'. O GUARD prático é a aridade estrita dos patterns:
// definição f(t_) NÃO toca o símbolo pelado (0 args); a definição aridade-agnóstica
// dispara em ambos — comportamento pinado como CONTRATO, não como suporte implícito.
void check_cor01_namespace_unico_guard() {
  const RewriteTable arity_strict =
      RewriteTable{}.with_rule(Identifier{"f"}, rule_immediate(5u, one_arg_call(), number(0)));
  const Expression bare = symbol(Identifier{"f"});
  const RewriteOutcome guarded = rewrite(bare, arity_strict, RewriteOptions{}, kAllLevels);
  check(guarded.expression == bare && guarded.applied.empty() && guarded.stabilized,
        "COR-01(C-guard): símbolo f com 0 args NÃO casa padrão f(t_) — aridade recusa");
  const RewriteOutcome call = rewrite(cf({X()}, "f"), arity_strict, RewriteOptions{}, kAllLevels);
  check(expr_equal(call.expression, number(0)),
        "COR-01(C): a MESMA tabela reescreve a chamada f(x) — distinção por aridade, não por sorte");
}

// (C/D design documentado) Definição aridade-agnóstica (any()) dispara tanto na chamada
// quanto no símbolo pelado E na constante homónima: namespace único POR DESIGN (P1/E3b
// medidos). Pins capturam o contrato presente para que ninguém leia isto como suporte
// implícito acidental; separação por kind exige decisão DES (fila registrada).
void check_cor01_namespace_unico_design() {
  const RewriteTable blunt =
      RewriteTable{}.with_rule(Identifier{"f"}, rule_immediate(6u, any(), number(42)));
  check(expr_equal(rewrite(symbol(Identifier{"f"}), blunt, RewriteOptions{}, kAllLevels).expression,
                   number(42)),
        "COR-01(C-design) fixado: any() sob 'f' TAMBÉM alcança o símbolo pelado (namespace único)");
  check(expr_equal(rewrite(cf({X()}, "f"), blunt, RewriteOptions{}, kAllLevels).expression,
                   number(42)),
        "COR-01(C-design) fixado: a mesma entrada dispara na chamada — um subject, dois usos");
  const Identifier pi_id = pi().symbol_identity();   // Identidade Constant catalog (texto+User)
  const RewriteTable on_pi =
      RewriteTable{}.with_rule(pi_id, rule_immediate(8u, any(), number(0)));
  check(expr_equal(rewrite(add({pi(), number(1)}), on_pi, RewriteOptions{}, kAllLevels).expression,
                   add({number(0), number(1)})),
        "COR-01(D) fixado: regra sob identidade de pi() dispara em pi()+1 (mesma classe de despacho)");
  const RewriteOutcome homonym =
      rewrite(symbol(Identifier{"pi"}),
              RewriteTable{}.with_rule(pi_id, rule_immediate(9u, one_arg_call(), number(0))),
              RewriteOptions{}, kAllLevels);
  check(homonym.applied.empty(),
        "COR-01(D) guard: símbolo homónimo 'pi' protegido pela mesma barreira de aridade");
}

// (G) Regression pós-F2: ausência nunca se disfarça — head(nulo) rejeita na fábrica e
// padrão nenhum casa sobre expressão nula.
void check_cor01_absence_regression() {
  EXPECT_REJECT(head(Expression()),
                "COR-01(G): head(expressão nula) rejeita — F2 fechado, ausencia não vira literal");
  check(!match(Expression(), any()) &&
            !match_with_bindings(Expression(), any()).matched(),
        "COR-01(G): expressão nula nunca casa — nem match nem bindings fabricatedos");
}

}  // namespace

void test_cor01_origem_sensible() {
  check_cor01_origem_sensible();
  check_cor01_generated_nao_pede_emprestado();
}

void test_cor01_namespace_e_ausencias() {
  check_cor01_namespace_unico_guard();
  check_cor01_namespace_unico_design();
  check_cor01_absence_regression();
}

// --- [SHC-150] replace_part é substituição ÚNICA sob NodePtr COMPARTILHADO ---------------------
// Medição-do-auditor (ciclo 26, base 466b81c): list(x,x) com UM único nó Symbol reusado nos dois
// ramos → replace_part(list(x,x), position(3), 9) media list(9,9) (ambos os ramos trocados),
// violando o contrato "replace_part é substituição ÚNICA" de patterns.hpp. Esperados construídos
// À MÃO e confrontados estruturalmente (o próprio engine NÃO é oráculo); controle-independente do
// auditor (nós distintos) confirma que a anomalia é específica-do-compartilhamento.
// Dividido em helpers privados ≤30 linhas (teto da casa, gate function_length).

// Central (medição-exata do auditor) + controle-independente: nó folha compartilhado.
void shc150_central_e_controle() {
  const Expression sx = X();                     // um ÚNICO nó Symbol; duas posições o alcançam
  const Expression shared_leaf = list({sx, sx});
  check(expr_equal(replace_part(shared_leaf, position(3), N(9)), list({X(), N(9)})),
        "SHC-150: position(3) troca SOMENTE o segundo ramo — o primeiro permanece x");
  check(expr_equal(replace_part(shared_leaf, position(2), N(9)), list({N(9), X()})),
        "SHC-150: position(2) troca SOMENTE o primeiro ramo");
  check(expr_equal(replace_part(shared_leaf, 2, N(9)), list({X(), N(9)})),
        "SHC-150: face legada índice 2 ≡ position(3) — única também na face crua");
  // Controle-independente do auditor: nós DISTINTOS construídos à mão — já correto (regressão).
  const Expression fresh_nodes = list({X(), X()});
  check(expr_equal(replace_part(fresh_nodes, position(3), N(9)), list({X(), N(9)})),
        "SHC-150 controle: símbolos separados (nós distintos) trocam só a posição endereçada");
}

// Vizinhos idiomáticos-de-compartilhamento: sub-árvore-média, from_end, wrappers, aliases.
void shc150_vizinhos_compartilhamento() {
  const Expression mid = add({X(), Y()});
  // REUSO TRIPL: mesma part em três ramos; pré-order [L, add, x, y | add, x, y | add, x, y]:
  // raiz da ocorrência 2 = position(5).
  const Expression triple = list({mid, mid, mid});
  check(expr_equal(replace_part(triple, position(5), N(9)), list({mid, N(9), mid})),
        "SHC-150: reuso tripl — position(5) troca SÓ a ocorrência intermediária");
  // FROM_END alcançando a segunda ocorrência: add(mid,mid) = [Add, add, x, y, add, x, y] (7 nós);
  // from_end(3) → raiz da parte B.
  const Expression dbl = add({mid, mid});
  check(expr_equal(replace_part(dbl, from_end(3), N(9)), add({mid, N(9)})),
        "SHC-150: from_end(3) troca só a segunda ocorrência — a primeira permanece intacta");
  // O MESMO nó sob WRAPPERS distintos: [L, p, add, x, y, q, add, x, y]: cópia sob q = position(7).
  const Expression wrapped = list({cf({mid}, "p"), cf({mid}, "q")});
  check(expr_equal(replace_part(wrapped, position(7), N(9)),
                   list({cf({mid}, "p"), cf({N(9)}, "q")})),
        "SHC-150: wrappers distintos — só a cópia sob o wrapper escolhido troca");
  // ALIASES renomeadas do mesmo nó (gatilho idiomático: reuso de uma Expression local):
  // [L, add, x, 1 | add, x, 1]: raiz da 2ª cópia = position(5).
  const Expression termo = add({X(), N(1)});
  const Expression primera_alias = termo;
  const Expression segunda_alias = termo;
  const Expression aliased = list({primera_alias, segunda_alias});
  check(expr_equal(replace_part(aliased, position(5), N(9)),
                   list({add({X(), N(1)}), N(9)})),
        "SHC-150: aliases renomeadas do mesmo nó — só a posição endereçada troca");
}

// Negativos nomeados + invariantes: drift-zero sem compartilhamento, composição, determinismo.
void shc150_negativos_e_invariantes() {
  // NEGATIVO — árvore SEM compartilhamento: comportamento dourado inalterado, saída
  // byte-idêntico ao esperado construído à mão (drift-zero na formatação).
  const Expression fresh_tree = pow(add({X(), Y()}), 2);
  check_dump(replace_part(fresh_tree, 2, N(5)), format(pow(add({N(5), Y()}), 2)),
             "SHC-150 negativo: sem compartilhamento, troca posicional byte-idêntica ao esperado");
  // Invariante — substituições SUCESSIVAS em posições distintas compõem deterministicamente
  // (mesma forma compartilhada do cenário central: um nó Symbol alcançado por duas posições).
  const Expression sx2 = X();
  const Expression shared_leaf = list({sx2, sx2});
  Expression twice = replace_part(shared_leaf, position(2), N(9));
  twice = replace_part(twice, position(3), N(7));
  check(expr_equal(twice, list({N(9), N(7)})),
        "SHC-150: duas trocas em posições distintas compõem como esperado");
  // Determinismo C1: mesma entrada consumida duas vezes → saídas idênticas byte-a-byte.
  check(format(replace_part(shared_leaf, position(3), N(9))) ==
            format(replace_part(shared_leaf, position(3), N(9))),
        "SHC-150: determinismo — execução repetida produz saída idêntica");
}

void test_shc150_substituicao_unica() {
  group("replace_part_unica_node_compartilhado");
  shc150_central_e_controle();
  shc150_vizinhos_compartilhamento();
  shc150_negativos_e_invariantes();
}

}  // namespace

// --- [SHC-152] Truncamento canônico-HONESTO em replace_all/replace_at_levels -----------------
// Defeito-medido (auditoria ciclo-26, tmp/briefs/reports/shc_cycle_026_engine_machinery_map.md
// §Técnica-3): ponto fixo parava no teto SEM SINAL (medido reproduzido por este executor antes
// do fix: regra doubling nó→nó·nó ⇒ replace_all devolvia 1023 nós silenciosamente,
// tmp/exec-shc-152/repro.exe), enquanto o canal-geral rewrite() reporta o mesmo limite como
// FailureKind::ResourceLimit. Harmonização-local com CLASSE-CANÔNICA-de-teto-em-face-pura
// (fix-forward F1, qa-s152): reject_OVERFLOW — trap.hpp "magnitude fora do intervalo, tipo distinto"
// + precedente series.cpp (teto-de-ordem); reject()-simples documenta "entrada inválida" e aqui a
// entrada é VÁLIDA — o que estoura é o ORÇAMENTO. SOMENTE o ponto-de-parada muda.
namespace {

// Asseveração EXPLÍCITA-de-classe (fix-forward F1): sob exceções exige overflow_error ESPECÍFICO
// com o token-canônico na mensagem (drift-de-classe fica visível — o EXPECT_REJECT genérico captura
// domain+overflow juntos e NÃO distinguiria). Sob NO_EXCEPTIONS o teto é trap [[noreturn]] não-
// observável dentro-do-processo ⇒ registra a limitação sem fingir cobertura (convenção EXPECT_REJECT).
void shc152_pin_ceiling(const std::function<Expression()>& call, const char* token,
                        const std::string& description) {
#ifdef SYMMATH_NO_EXCEPTIONS
  (void)call;
  (void)token;
  check(true, description + " [classe-nao-verificavel-sem-excecoes]");
#else
  ++checks();
  try {
    call();
    ++failures();
    std::cout << "  FALHOU (" << current_group() << "): " << description
              << " — NAO lancou (regressao do canal-honesto?)\n";
  } catch (const std::overflow_error& error) {
    const std::string message = error.what();
    if (message.find(token) == std::string::npos) {
      ++failures();
      std::cout << "  FALHOU (" << current_group() << "): " << description
                << " — token ausente: " << message << "\n";
    }
  } catch (const std::exception& error) {
    ++failures();
    std::cout << "  FALHOU (" << current_group() << "): " << description
              << " — DRIFT-de-classe: " << error.what() << "\n";
  }
#endif
}

}  // namespace

void shc152_canal_honesto_truncamento() {
  group("shc152_canal_honesto_truncamento");
  // REGRA-central medida-auditor (doubling). Contagem FORA-do-engine escrita à mão: árvore-inicial
  // 1 nó; k passadas ⇒ 2^k−1 nós; teto max_nodes=1024 ⇒ a forma seguinte (2^11−1=2047) excede
  // ⇒ recusa-nomeada de classe-canônica overflow_error (pré-fix: 1023 silencioso — S3/S2 por
  // fronteira; intermediate-v1 usava reject/domain_error, corrigido no fix-forward F1).
  const RewriteRule doubling = rule_delayed(7u, variable(Identifier{"a"}),
      [](const MatchResult& m) { return m.bound(Identifier{"a"}) * m.bound(Identifier{"a"}); });
  shc152_pin_ceiling([&] { return replace_all(X(), {doubling}); }, "node_ceiling_exceeded",
                     "SHC-152 CENTRAL: doubling acima do teto => overflow_error(canônico) com token");
  // Wrapper/composição: a MESMA política vale na face de níveis (irmã-directa do caminho).
  shc152_pin_ceiling(
      [&] { return replace_at_levels(add({X(), Y()}), {doubling}, LevelSpec{-1, true}); },
      "node_ceiling_exceeded", "SHC-152 face-níveis: mesma classe-canônica no teto");
  // NEGATIVO nomeado (drift-zero): árvore-ESTÁTICA-já-acima-do-teto com regras que NÃO casam
  // devolve INTACTA byte-idêntica — só formas-intermediárias-discentes disparam. Contagem À MÃO:
  // t₀=1; t_{n+1}=2·tₙ+1 (Add com dois filhos-espelho) ⇒ t₁₀=2¹¹−1=2047 posições > 1024.
  Expression big = X();
  for (int level = 0; level < 10; ++level) big = add({big, big});
  check(count_nodes(big) == 2047,
        "SHC-152 premissa independentemente contada: árvore estática tem exatamente 2047 nós");
  const Expression untouched = replace_all(big, {});
  check(expr_equal(untouched, big) && count_nodes(untouched) == 2047,
        "SHC-152 NEGATIVO: árvore-grande-estática sem regras-com-crescimento sai INTACTA"
        " (canal-honesto não confunde entrada-grande com truncamento)");
}

// FIX-FORWARD F2 (qa-s152 medido): o guard-de-teto é ABSOLUTO sobre a forma-intermediária, não
// relativo-a-crescimento — regra MODIFICADORA-convergente-que-NUNCA-cresce sobre entrada-acima-do-
// teto DISPARA node_ceiling_exceeded (pré-fix devolvia a ENTRADA intacta sem sinal; nenhum
// consumidor regride — direção-pós-mais-honesta-confirmada-pelo-pin-sweep-do-QA). Refinar para
// exigir crescimento seria mudança-de-policy-semântica = decisão-do-dono, deliberadamente NÃO
// tomada aqui (tmp/orch-integration/frag-s152ff.md). Este pin registra o comportamento-REAL.
void shc152_big_tree_modifying_convergent_rule() {
  group("shc152_big_tree_regra_modificadora");
  Expression big = X();   // t₁₀=2047 posições, contada à mão (mesma família do NEGATIVO acima)
  for (int level = 0; level < 10; ++level) big = add({big, big});
  check(count_nodes(big) == 2047, "premissa F2: entrada-de-2047-nos construída fora do engine");
  // Regra-modificadora-convergente-em-folha: símbolos viram 7 (NUNCA cresce; passada-2 estabiliza).
  const Identifier sym{"sym"};
  const RewriteRule mod_leaves = rule_delayed(2u,
      satisfying(NamedPredicate{sym, [](const Expression& candidate) {
        return candidate.type() == NodeType::Symbol;
      }}),
      [](const MatchResult&) { return number(7); });
  shc152_pin_ceiling([&] { return replace_all(big, {mod_leaves}); }, "node_ceiling_exceeded",
                     "SHC-152 F2 (comportamento-REAL-registrado): entrada-grande + regra"
                     " modificadora convergente nunca-crescente DISPARA guarda ABSOLUTA"
                     " (guard não é relativo-a-crescimento; refinar = policy-do-dono)");
}

// [CLUSTER-harm / owner directive DIR-2 characterization] kMulZero against Extended values.
// Measured red state before the fix (probe tmp/probe_cluster_harm.*, isolated library
// tmp/exec-clusterharm/pre): transform published 0 for 0 * (+inf / -inf / complex-infinity /
// Indeterminate), which contradicts the engine's own equivalence oracle (equivalent returns FALSE)
// and the universal NaN convention measured in Sympy. After the fix: the identity is preserved through
// the existing not_applicable channel. Drift zero measured with the same probe: 0*x, 0*7 and 0*sin(x)
// still simplify to 0; 0*(1/x) remains refused under DEC-13(a).
void cluster_harm_kmulzero_extended() {
  group("cluster_harm_kmulzero");
  const RuleSet basic = transformation_rules({algebraic_rules()});
  for (const Expression& factor : {positive_infinity(), negative_infinity(), complex_infinity(),
                                   indeterminate()}) {
    const TransformResult r = transform(make_mul({number(0), factor}), basic);
    check(!expr_equal(r.expression, number(0)),
          "CLUSTER-harm/DIR-2: zero times an Extended value does not collapse to zero; the identity "
          "is preserved (local named refusal, extension of DEC-13(a) in the 'zero power is refused "
          "everywhere' family)");
  }
  check(expr_equal(transform(make_mul({number(0), X()}), basic).expression, number(0)) &&
            expr_equal(transform(make_mul({number(0), number(7)}), basic).expression, number(0)),
        "CLUSTER-harm drift zero: zero times a symbol and zero times a rational still close to 0 "
        "(no capacity lost)");
}


// [CLUSTER-harm small3 / N-1] Wrapper-shaped Extended factors: the top-level is_extended check missed
// factors such as (x - x) + infinity because the Extended atom sits below an Add node while the pipeline
// folds the wrapper afterwards. Measured red state before this fix (probe tmp/probe_bs3.*): transform
// published 0 for 0 * ((x - x) + inf). After the fix the identity is preserved. Drift-zero negatives kept:
// ordinary products with no Extended content simplify exactly as before (see the sibling contract pin above).
void cluster_harm_small3_wrapper_extended_product() {
  group("cluster_harm_small3_n1");
  const RuleSet basic = transformation_rules({algebraic_rules()});
  const Expression wrapper = make_add({make_add({X(), make_mul({number(-1), X()})}), positive_infinity()});
  const TransformResult r = transform(make_mul({number(0), wrapper}), basic);
  check(!expr_equal(r.expression, number(0)),
        "CLUSTER-harm small3/N-1: zero times a wrapper-shaped factor containing an Extended atom does "
        "not collapse to zero; the recursive descendant check keeps the DEC-13(a) refusal complete");
  check(expr_equal(transform(make_mul({number(0), make_add({pow(X(), number(2)), number(1)})}), basic).expression,
                   number(0)),
        "CLUSTER-harm small3/N-1 drift zero: zero times an ordinary polynomial still closes to zero "
        "(no capacity lost)");
}


// [BATCH-engine-diag / SHC-207] Fold-aware literal anchors in the engine presets. Measured red state
// before the fix (probe tmp/probe_ed_m3.*): pow(x, add(1,-1)) under a Nonzero declaration, sin(add(1,-1))
// and complex_number(3, add(0,0)) all passed through unfolded because the factories keep constant
// arithmetic raw and every preset anchor tested literals only. After the fix these exact identities fire;
// the conservative direction is preserved everywhere else (undecided zero power stays refused, 0^0 stays
// refused, symbolic or Hold content never folds). Drift-zero corpus below stays byte-identical.
void shc207_folded_literal_anchors() {
  group("shc207_folded_anchors");
  const RuleSet polynomial = transformation_rules({polynomial_rules()});
  const RuleSet trigonometric = transformation_rules({trigonometric_rules()});
  const RuleSet algebraic = transformation_rules({algebraic_rules()});
  check(expr_equal(transform(pow(X(), make_add({number(1), number(-1)})), polynomial,
                             TransformOptions{}, assumptions({nonzero(X())})).expression,
                   number(1)),
        "SHC-207: x^(1-1) fires with a declared Nonzero base — the folded exponent reaches the "
        "guarded pow-zero rule exactly like the literal form");
  check(expr_equal(transform(sin(make_add({number(1), number(-1)})), trigonometric).expression, number(0)),
        "SHC-207: sin(1-1) collapses to 0 through the folded zero anchor");
  const RuleSet complex_set = transformation_rules({complex_rules()});
  check(expr_equal(transform(complex_number(number(3), make_add({number(0), number(0)})), complex_set).expression,
                   number(3)),
        "SHC-207: complex_number(3, 0+0) reduces to its real part through the folded imaginary anchor");
  check(expr_equal(transform(pow(X(), make_add({number(0), number(0)})), polynomial).expression,
                   pow(X(), make_add({number(0), number(0)}))),
        "SHC-207 conservative direction: an UNDECLARED zero-to-the-zero power stays refused even when "
        "its exponent folds to zero (DEC-13(b)/(c) guard intact)");
  check(expr_equal(transform(pow(X(), number(1)), polynomial).expression, X()) &&
            expr_equal(transform(sin(number(0)), trigonometric).expression, number(0)) &&
            expr_equal(transform(make_mul({number(0), X()}), algebraic).expression, number(0)),
        "SHC-207 drift zero: literal-anchor faces behave byte-identically after the change");
}


// [SHC-232] contains_negative_power fold-awareness: the DEC-13(a) pole guard now sees folded exponents.
// Measured red state before the fix (probe tmp/probe_s232.*): transform published 0 for
// 0 * pow(x, add(1,-2)) while the literal twin 0 * pow(x,-1) refused under DEC-13(a), and equivalent()
// is FALSE on both forms — an internal D04 contradiction. The SHC-207 fold evaluator closes the class;
// drift-zero negatives keep every currently-correct behavior byte-identical.
void shc232_folded_exponent_pole_guard() {
  group("shc232_folded_pole");
  const RuleSet basic = transformation_rules({algebraic_rules()});
  const Expression folded_pole = make_pow(X(), make_add({number(1), number(-2)}));
  const TransformResult refused = transform(make_mul({number(0), folded_pole}), basic);
  check(!expr_equal(refused.expression, number(0)),
        "SHC-232: zero times a folded-exponent negative power does NOT collapse to zero — the DEC-13(a) "
        "guard sees the folded exponent exactly like its literal sibling");
  check(expr_equal(transform(make_mul({number(0), X()}), basic).expression, number(0)) &&
            expr_equal(transform(make_mul({number(0), make_add({number(1), number(1)})}), basic).expression,
                         number(0)),
        "SHC-232 drift zero: zero times plain factors and ordinary constants still close to zero");
}


static int symmath_suite_engine_rewriting() {
  std::cout << "SymMath " << symmath_version() << " — modulo engine-rewriting\n";
  scenario("replace_all_cobrencia", test_replace_all_cobrencia);
  scenario("replace_all_ponto_fixo", test_replace_all_ponto_fixo);
  scenario("replace_part_dourado", test_replace_part_dourado);
  scenario("bug07_replace_part_index_tipado", test_bug07_replace_part_index_tipado);
  scenario("shc150_substituicao_unica", test_shc150_substituicao_unica);
  scenario("shc152_canal_honesto_truncamento", shc152_canal_honesto_truncamento);
  scenario("shc152_big_tree_regra_modificadora", shc152_big_tree_modifying_convergent_rule);
  scenario("niveis_dourados", test_niveis_dourados);
  scenario("ancestral_block_contrato", test_ancestral_block_contrato);
  scenario("regras_imediatas_e_diferidas", test_regras_imediatas_e_diferidas);
  scenario("tabela_por_valor", test_tabela_por_valor);
  scenario("rewrite_executavel", test_rewrite_executavel);
  scenario("conjuntos_de_regras", test_conjuntos_de_regras);
  scenario("transform_dourado", test_transform_dourado);
  scenario("determinismo", test_determinismo);
  scenario("cor01_origem_sensible", test_cor01_origem_sensible);
  scenario("cor01_namespace_e_ausencias", test_cor01_namespace_e_ausencias);
  cluster_harm_kmulzero_extended();   // [CLUSTER-harm] kMulZero vs Extended values contract
  cluster_harm_small3_wrapper_extended_product();   // [CLUSTER-harm small3/N-1] wrapper-shaped Extended factors
  shc207_folded_literal_anchors();   // [SHC-207] folded literal anchors
  shc232_folded_exponent_pole_guard();   // [SHC-232] folded-exponent pole guard
  return report("engine-rewriting valida");
}

SYM_MATH_REGISTER("engine_rewriting", "engine", symmath_suite_engine_rewriting)
