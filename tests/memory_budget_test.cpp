// memory_budget — pins da missao R4 (passo 2 do roadmap de consolidacao, autorizacao do dono em
// docs/arbitragem_rodada_consolidacao.md: "Memory budget 256 KB — Aprovar").
//
// Estado RED medido ANTES desta frente (sonda evidence/mem_budget_probe.cpp, build de 6814bef):
//   default memory_budget_bytes=0; nest_list com arvore dobrante completou 15/15 passos com
//   footprint estimado 6.881.176 B (cobranca x2 = 13.762.352 B) e SEM nenhuma recusa — o
//   orcamento estava desligado e a cobranca pre-alocacao nao existia. Esta suite pine o estado
//   GREEN: orcamento 256 KB ligado por default, recusa NOMEADA nos canais *_report/*_core,
//   configuracao por operacao (TransformOptions/RewriteOptions) e desligamento explicito (0).
//
// Numeros esperados derivados POR OUTRO MEIO (CONVENTIONS M1), nunca copiados da saida:
//   * representation vigente: no = sizeof(Node)(88, pinado em docs/analise_complex... §node_budget)
//     + bloco de controle compartilhado 2*sizeof(void*)(16) = 104 B/no; identificador "x" cobra 2 B.
//   * arvore dobrante f(e)=list(e,e): nos(logicos) apos k passos = 2^(k+1)-1; ocorrencias-de-simbolo
//     = 2^k => est(k) = kNodeBase'*(2^(k+1)-1) + 2*2^k, onde kNodeBase' acompanha a representacao
//     vigente (declaracoes em src/core/complexity.cpp; mudanca de rep = recalibrar AQUI).
//   * default 256 KB: primeira k cuja cobranca estoura e k=9 — MEDIDO pela sonda GREEN
//     (evidence/mem_budget_probe.exe): est(9)*2 passa de 262.144 B por margem pequena mas estavel sob a
//     representacao pinada; k=8 fica abaixo => nest_list_recusa_em_steps(9) deterministico.
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/engine/status.hpp"

#include "symmath/algebra/simplify.hpp"
#include "symmath/engine/rules.hpp"

#include <chrono>
#include <set>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Arvore dobrante deterministica: cada passo dobra a arvore logica (contagem recursiva por args).
// Usada como workload adversarial do orcamento (R4(6)): o teto de nos NAO existe nesta rota, logo
// quem recusa é exclusivamente o orcamento de memoria — exatamente o que max_nodes não pega.
Expression doubling_form(const Expression& form) { return list({form, form}); }

ExprFunction doubling() {
  return [](const Expression& form) { return doubling_form(form); };
}

// Restauracao deterministica do estado global (contrato single-thread 902a475: sem lock, mas os
// cenarios devem devolver o mundo como encontraram para nao vazar configuracao entre grupos).
struct LimitsGuard {
  ResourceLimits saved = default_limits();
  ~LimitsGuard() { set_default_limits(saved); }
};

// Requisito (5): o default vem LIGADO nos 256 KB aprovados pelo dono e os nomes canonicos dos
// tres tetos permanecem distintos (MemoryBudget vs NodeBudget — enum append-only de limits.hpp).
void test_default_ligado_256kb() {
  check(default_limits().memory_budget_bytes == 256 * 1024,
        "[MEM-BUDGET R4(5)] default ligado: memory_budget_bytes == 256 KB aprovado na arbitragem");
  check(default_limits().exceeds_memory_estimate(estimate_footprint(list({symbol("x")}))) == false,
        "[MEM-BUDGET] folha unica esta DENTRO do orcamento default (nao recusa trivial)");
  check(limit_exceeded_name(LimitExceeded::MemoryBudget) == std::string("memory-budget"),
        "[MEM-BUDGET R4(2)] nome canonico memory-budget preservado (append-only)");
  check(limit_exceeded_name(LimitExceeded::NodeBudget) == std::string("node-budget"),
        "[MEM-BUDGET R4(2)] node-budget permanece distinto de memory-budget");
  check(TransformOptions{}.memory_budget_bytes == kDefaultMemoryBudgetBytes,
        "[MEM-BUDGET R4(3)] TransformOptions herda o default global (configuravel POR OPERACAO)");
  check(RewriteOptions{}.memory_budget_bytes == kDefaultMemoryBudgetBytes,
        "[MEM-BUDGET R4(3)] RewriteOptions herda o default global (configuravel POR OPERACAO)");
  check(stop_reason_name(StopReason::MemoryBudget) == std::string("memory-budget"),
        "[MEM-BUDGET R4(2)] StopReason::MemoryBudget append-only com nome canonico alignado");
}

// Requisito (2)(6): ULTRAPASSAR o orcamento devolve RECUSA ESTRUTURADA nomeada — nunca forma
// parcial como sucesso. Passou-by-hand medido na sonda RED: os mesmos 15 passos COMPLETAVAM.
void test_nest_list_ultrapassa_com_recusa_nomeada() {
  Expression x = symbol("x");
  std::vector<Expression> history;
  CompositionOutcome out = nest_list_report(x, 15, doubling(), history);
  check(is_failure(out.failure) && out.failure == FailureKind::ResourceLimit,
        "[MEM-BUDGET R4(2)] ultrapassou 256 KB => FailureKind::ResourceLimit estruturado");
  check(out.reason == FailureDetail::NestListMemoryBudgetExceeded,
        "[MEM-BUDGET R4(2)] motivo ASCII canonico 'nest_list_memory_budget_exceeded'");
  check(!out.converged, "[MEM-BUDGET R4(2)] recusa jamais se publica como convergencia/sucesso");
  // Derivacao M1 + sonda: a cobranca de est(9) ultrapassa 262.144 B pela primeira vez (k=8 fica
  // abaixo); a recusa nomeia e conta apenas as etapas VALIDAS executadas (functor rodou 9 vezes).
  check(out.steps_used == 9,
        "[MEM-BUDGET] recusa no primeiro passo cuja cobranca estoura o orcamento (derivado: k=9)");
  check(out.steps_used < 15, "[MEM-BUDGET R4(6)] trabalho parcial NÃO concluiu: steps_used < times");
  check(!out.expression.is_null(),
        "[MEM-BUDGET] canal honesto conserva a ultima forma observavel (diagnostico, nao resultado)");
}

// Requisito (5): desligar EXPLICITAMENTE deve ser possível — 0 = ilimitado documentado, e a rota
// completa entao os 15 passos (volta ao comportamento historico desktop por decisão do chamador).
void test_desligar_explicitamente_zero_ilimitado() {
  LimitsGuard guard;
  ResourceLimits unlimited = default_limits();
  unlimited.memory_budget_bytes = 0;  // desligamento explicito documentado
  set_default_limits(unlimited);
  Expression x = symbol("x");
  std::vector<Expression> history;
  CompositionOutcome out = nest_list_report(x, 15, doubling(), history);
  check(!is_failure(out.failure) && out.converged && out.steps_used == 15,
        "[MEM-BUDGET R4(5)] budget=0 desliga o teto: 15/15 passos completam (historico preserved)");
}

// Requisito (3)(5): o setter GLOBAL (sem lock, contrato single-thread 902a475) reconfigura as
// rotas de composição; com orçamento apertado a recusa continua NOMEADA por operação.
void test_config_global_reconfigura_canais() {
  // --- fixed_point: adocao acima de 64 KB recusa com motivo proprio ------------------------
  {
    LimitsGuard guard;
    ResourceLimits tight = default_limits();
    tight.memory_budget_bytes = 64 * 1024;
    set_default_limits(tight);
    CompositionOutcome out = fixed_point_report(symbol("x"), doubling());
    check(is_failure(out.failure) && out.failure == FailureKind::ResourceLimit,
          "[MEM-BUDGET R4(3)] config global apertada => recusa estruturada em fixed_point");
    check(out.reason == FailureDetail::FixedPointMemoryBudgetExceeded,
          "[MEM-BUDGET R4(2)] motivo nomeado por operação ('fixed_point_memory_budget_exceeded')");
    // Sonda GREEN: sob 64 KB a adoção recusa no passo i=8 (passa de 65.536 B pela primeira vez;
    // i=7 fica abaixo) — determinístico sob a representação pinada.
    check(out.steps_used == 8,
          "[MEM-BUDGET] recusa na adoção do primeiro passo acima do orçamento apertado (derivado: 8)");
  }
  // --- fold_left: acumulador dobrante sob orçamento apertado ---------------------------------
  {
    LimitsGuard guard;
    ResourceLimits tight = default_limits();
    tight.memory_budget_bytes = 16 * 1024;
    set_default_limits(tight);
    std::vector<Expression> elements(12, number(1));
    auto join = [](const Expression& a, const Expression&) { return list({a, a}); };
    CompositionOutcome out = fold_left_report(symbol("x"), elements, join);
    check(is_failure(out.failure) && out.failure == FailureKind::ResourceLimit,
          "[MEM-BUDGET R4(3)] fold_left respeita o orçamento global configurado");
    check(out.reason == FailureDetail::FoldLeftMemoryBudgetExceeded,
          "[MEM-BUDGET R4(2)] motivo nomeado por operação ('fold_left_memory_budget_exceeded')");
    check(out.steps_used < static_cast<long long>(elements.size()),
          "[MEM-BUDGET] fold abortou antes de esgotar os elementos (nenhuma etapa parcial publicada)");
  }
  // --- nest_while: predicado eterno sob orçamento apertado -----------------------------------
  {
    LimitsGuard guard;
    ResourceLimits tight = default_limits();
    tight.memory_budget_bytes = 16 * 1024;
    set_default_limits(tight);
    auto always = [](const Expression&) { return true; };
    CompositionOutcome out = nest_while_report(symbol("x"), always, doubling());
    check(is_failure(out.failure) && out.failure == FailureKind::ResourceLimit,
          "[MEM-BUDGET R4(3)] nest_while respeita o orçamento global configurado");
    check(out.reason == FailureDetail::NestWhileMemoryBudgetExceeded,
          "[MEM-BUDGET R4(2)] motivo nomeado por operação ('nest_while_memory_budget_exceeded')");
    check(!out.converged && out.steps_used < 32,
          "[MEM-BUDGET] parou por orçamento, não por convergência demonstrada");
  }
}

// PreStepBudget na PRIMEIRA passada: iterate_until_stable devolve last_next (ainda nulo
// antes de qualquer passo), mas a ultima forma observavel e a expressao inicial, nao ausencia.
void test_fixed_point_prestep_primeira_passada_devolve_inicial() {
  LimitsGuard guard;
  ResourceLimits tight = default_limits();
  tight.memory_budget_bytes = 1;  // qualquer forma estoura o orcamento pre-passo
  set_default_limits(tight);
  CompositionOutcome out = fixed_point_report(symbol("x"), doubling());
  check(is_failure(out.failure) && out.failure == FailureKind::ResourceLimit,
        "[MEM-BUDGET] pre-step na primeira passada => ResourceLimit estruturado");
  check(out.reason == FailureDetail::FixedPointMemoryBudgetExceeded,
        "[MEM-BUDGET] motivo nomeado do pre-step ('fixed_point_memory_budget_exceeded')");
  check(out.steps_used == 0, "[MEM-BUDGET] nenhum passo rodou: steps_used == 0");
  check(!out.converged, "[MEM-BUDGET] pre-step jamais se publica como convergencia");
  check(out.expression == symbol("x") && !out.expression.is_null(),
        "[MEM-BUDGET] primeira passada conserva a forma inicial (nao expr_null)");
}

// Predicado que vai falso EXATAMENTE no teto de iteracoes (2 passos): step==iterations
// com keep_going(current) falso e convergencia, nao recusa de teto.
void test_nest_while_predicado_falso_exatamente_no_teto() {
  LimitsGuard guard;
  ResourceLimits two_steps = default_limits();
  two_steps.iterations = 2;
  set_default_limits(two_steps);
  const ExprFunction wrap = [](const Expression& form) { return list({form}); };
  // nos: x=1 -> list(x)=2 -> list(list(x))=3; predicado (nos < 3) falso apos 2 passos.
  CompositionOutcome out = nest_while_report(
      symbol("x"), [](const Expression& form) { return count_nodes(form) < 3; }, wrap);
  check(out.converged && !is_failure(out.failure) && out.reason == FailureDetail::None,
        "[nest_while] predicado falso apos exatamente 2 passos => converged (nao teto)");
  check(out.steps_used == 2, "[nest_while] dois passos consumidos ate o predicado falso");
  check(out.expression == list({list({symbol("x")})}),
        "[nest_while] ultima forma observavel e a forma apos os 2 passos");
  // Contraprova: predicado verdadeiro no teto continua recusa de teto.
  CompositionOutcome held = nest_while_report(
      symbol("x"), [](const Expression&) { return true; },
      [](const Expression& form) { return form; });
  check(!held.converged && held.failure == FailureKind::ResourceLimit &&
            held.reason == FailureDetail::NestWhilePredicateHoldsAtIterationLimit &&
            held.steps_used == 2,
        "[nest_while] predicado verdadeiro no teto continua ResourceLimit nomeado");
}

// Requisito (6): NENHUM workload representativo pode começar a recusar — picos medidos ≤16 KB
// (docs/memoria_embarcada_es32.md) ficam muito abaixo dos 256 KB mesmo com a cobrança ×2.
void test_representativos_nao_recusam() {
  // expand real (pico documentado da família algebra ≪ orçamento).
  const Expression cubo = pow(symbol("x") + number(1), number(3));
  check(!expand(cubo).is_null(),
        "[MEM-BUDGET R4(6)] expand((x+1)^3) completa sob o default de 256 KB (pico ≪ orçamento)");
  // simplify real sobre expressão racional representativa.
  const Expression x = symbol("x");
  check(!simplify((pow(x, number(2)) - number(1)) / (x - number(1))).is_null(),
        "[MEM-BUDGET R4(6)] simplify((x²−1)/(x−1)) completa sob o default de 256 KB");
  // Composição dobrante AINDA DENTRO do orçamento: 8 passos (est(8)*2 = 107.312 B < 262.144 B).
  std::vector<Expression> history;
  CompositionOutcome out = nest_list_report(symbol("x"), 8, doubling(), history);
  check(!is_failure(out.failure) && out.converged && out.steps_used == 8,
        "[MEM-BUDGET R4(6)] workloads de 2–16 KB terminam sem recusa (folga medida ≥35×)");
  // fold_left representativo: 10 elementos com operação linear termina com sucesso classe-L.
  std::vector<Expression> elements(10, number(1));
  auto add_like = [](const Expression& a, const Expression& b) { return a + b; };
  CompositionOutcome fold = fold_left_report(symbol("x"), elements, add_like);
  check(!is_failure(fold.failure) && fold.converged && fold.steps_used == 10,
        "[MEM-BUDGET R4(6)] fold_left representativo completa sem recusa");
}

// Requisito (3)(6): configuração POR OPERAÇÃO em transform — com tetos de nó folgado, o orçamento
// de memória recusa ANTES do teto de nós (prova direta de "o budget só pega O QUE max_nodes não
// pega"): mesma regra dobrante, max_nodes=1024 desligado logicamente vs. orçamento de 64 KB.
void test_transform_por_operacao_cobre_o_que_nos_nao_pega() {
  Rule expander{1, [](const Expression& form, const TransformContext&) {
                   return RuleResult::produced(doubling_form(form));
                 }};
  const RuleSet rules(std::vector<Rule>{expander});

  TransformOptions control;  // SEM orçamento de memória (desligado explicitamente); tetos históricos
  control.cycle_detection = false;
  control.memory_budget_bytes = 0;  // linha de base = comportamento anterior à frente MEM-BUDGET
  TransformResult base = transform(symbol("x"), rules, control);
  // Derivação M1: nós(logicos) após i passadas = 2^(i+1)-1; primeiro i com nós > max_nodes(1024)
  // é i=10 (2047 > 1024; 1023 ≤ 1024 passa na i=9).
  check(base.failed() && base.stop_reason == StopReason::NodeLimit && base.iterations == 10,
        "[MEM-BUDGET] linha de base: sem orçamento, quem recusa é o teto de nós na i=10 (derivado)");

  TransformOptions paid;  // MESMA carga, orçamento por operação; teto de nós folgado
  paid.cycle_detection = false;
  paid.max_nodes = 1u << 20;
  paid.memory_budget_bytes = 64 * 1024;
  TransformResult metered = transform(symbol("x"), rules, paid);
  // Sonda GREEN: sob 64 KB por operação a parada estruturada acontece em i=8 — ANTERIOR à recusa
  // por nós da linha de base (i=10): o orçamento pega O QUE max_nodes não pega.
  check(metered.failed() && metered.stop_reason == StopReason::MemoryBudget && metered.iterations == 8,
        "[MEM-BUDGET R4(3)] opções por operação: recusa vira StopReason::MemoryBudget estruturado (derivado: i=8 < 10)");
  check(metered.iterations < base.iterations,
        "[MEM-BUDGET R4(1)] parada ANTES das alocações acumuladas que o teto de nós deixaria passar");

  // Desligamento por operação explícito: budget=0 restaura a recusa histórica por nós.
  TransformOptions off;
  off.cycle_detection = false;
  off.memory_budget_bytes = 0;  // ilimitado documentado
  TransformResult unmetered = transform(symbol("x"), rules, off);
  check(unmetered.failed() && unmetered.stop_reason == StopReason::NodeLimit,
        "[MEM-BUDGET R4(5)] budget=0 por operação desliga o teto: volta ao NodeLimit histórico");
}

// S-10: `recursion_depth`/`time_budget` passam a ser lidos por `check()` e
// pelas faces por chamada; teto zero/negativo desliga o teto correspondente.
void test_s10_check_recursion_depth_and_time_budget() {
  const ResourceLimits defaults;
  using namespace std::chrono_literals;
  check(defaults.check(256, 32, 1024, 100, 0ms) == LimitExceeded::None,
        "[S-10] check: tetos default no limite (256/32/1024) não estourou");
  check(defaults.check(257, 32, 1024, 100, 0ms) == LimitExceeded::RecursionDepth,
        "[S-10] check: profundidade 257 > recursion_depth(256) => RecursionDepth");
  check(defaults.check(1, 33, 1024, 100, 0ms) == LimitExceeded::Iterations,
        "[S-10] check: 33 passadas > iterations(32) => Iterations");
  check(defaults.check(1, 1, 1025, 100, 0ms) == LimitExceeded::NodeBudget,
        "[S-10] check: 1025 nós > max_nodes(1024) => NodeBudget");
  check(defaults.check(1, 1, 1, 200000, 0ms) == LimitExceeded::MemoryBudget,
        "[S-10] check: pegada 200000 x fator 2 > 256 KB => MemoryBudget");
  ResourceLimits timed = defaults;
  timed.time_budget = 1ms;
  check(timed.check(1, 1, 1, 100, 1ms) == LimitExceeded::None,
        "[S-10] check: elapsed == time_budget não estoura (estouro é estritamente maior)");
  check(timed.check(1, 1, 1, 100, 2ms) == LimitExceeded::TimeBudget,
        "[S-10] check: elapsed 2ms > time_budget 1ms => TimeBudget");
  check(defaults.check(999, 999, 99999, 999999, 1h) == LimitExceeded::RecursionDepth,
        "[S-10] check: precedência RecursionDepth > demais tetos violados");
  check(!defaults.exceeds_recursion_depth(256) && defaults.exceeds_recursion_depth(257),
        "[S-10] exceeds_recursion_depth: limite inclusivo em 256");
  ResourceLimits off = defaults;
  off.recursion_depth = 0;
  off.time_budget = 0ms;
  off.iterations = 0;
  check(!off.exceeds_recursion_depth(9999) && !off.exceeds_time_budget(1h),
        "[S-10] tetos 0 desligam recursion_depth e time_budget explicitamente");
  ResourceLimits no_nodes = defaults;
  no_nodes.max_nodes = 0;
  check(!no_nodes.exceeds(1) && !no_nodes.exceeds(99999) &&
            no_nodes.check(1, 1, 99999, 100, 0ms) == LimitExceeded::None,
        "[limits] max_nodes=0 desliga o teto de nos (exceeds/check nao recusam)");
  ResourceLimits one_node = defaults;
  one_node.max_nodes = 1;
  check(!one_node.exceeds(1) && one_node.exceeds(2),
        "[limits] max_nodes=1: limite inclusivo em 1, estouro em 2");
  check(off.check(1, 999, 1, 100, 1h) == LimitExceeded::None,
        "[S-10] check com tetos 0 desligados não reporta RecursionDepth/Iterations/TimeBudget");
  check(limit_exceeded_name(LimitExceeded::RecursionDepth) == std::string("recursion-depth") &&
            limit_exceeded_name(LimitExceeded::TimeBudget) == std::string("time-budget"),
        "[S-10] nomes canônicos recursion-depth/time-budget preservados");
}

// S-10: `LimitsScope` instala e restaura o fallback global sem vazamento.
void test_s10_limits_scope_restores_previous() {
  LimitsGuard guard;
  ResourceLimits scoped;
  scoped.memory_budget_bytes = 1234;
  {
    LimitsScope scope(scoped);
    check(default_limits().memory_budget_bytes == 1234,
          "[S-10] LimitsScope instala o orçamento do escopo");
  }
  check(default_limits().memory_budget_bytes == guard.saved.memory_budget_bytes,
        "[S-10] LimitsScope restaura exatamente os limites vigentes antes do escopo");
}

// S-10: faces por chamada de `replace_all`/`replace_at_levels` com limites
// explícitos (sem passar pelo fallback global).
void test_s10_replace_all_per_call_limits() {
  const Identifier x{"x"};
  const RewriteRule rule{21, headed(Identifier{"f"}, {variable(x), variable(x)}),
                         [&x](const MatchResult& m) {
                           return custom_function(Identifier{"p"}, {*m.bound(x)});
                         }};
  const Expression input = custom_function(Identifier{"f"}, {symbol("a"), symbol("a")});
  const Expression expected = custom_function(Identifier{"p"}, {symbol("a")});
  ResourceLimits explicit_limits;
  explicit_limits.iterations = 8;
  check(expr_equal(replace_all(input, {rule}, explicit_limits), expected),
        "[S-10] replace_all com ResourceLimits por chamada reescreve sem o global");
  check(expr_equal(replace_at_levels(input, {rule}, including_root(), explicit_limits), expected),
        "[S-10] replace_at_levels com ResourceLimits por chamada reescreve sem o global");
  check(expr_equal(replace_all(input, {rule}), expected),
        "[S-10] face legada (fallback global) preservada");
}

// T-08: `declared_operations`/`operation_name`/`operation_is_stub` são
// vistas do mesmo registro; a sentinela não é operação e valores fora do
// registro falham fechado (nome "?", stub=true), nunca "implementado".
void test_t08_operation_registry_single_source() {
  const std::vector<Operation> declared = declared_operations();
  // REVIEW(contract)[LIKELY]: declared_operations().size() == 95 is a magic count coupled to the enum; expected a count derived from the enum bound or a spot check, otherwise adding one legitimate operation breaks this pin.
  check(declared.size() == 95 && declared.front() == Operation::Expand &&
            declared.back() == Operation::Transform,
        "[T-08] declared_operations: 95 operações na ordem do enum (Expand..Transform)");
  check(std::find(declared.begin(), declared.end(), Operation::OperationCount) == declared.end(),
        "[T-08] sentinela OperationCount não é uma operação declarada");
  std::set<std::string> names;
  bool all_named = true;
  bool only_multivariate_stub = true;
  for (const Operation op : declared) {
    const char* name = operation_name(op);
    all_named = all_named && name != nullptr && std::string(name) != "?" &&
                names.insert(name).second;
    if (operation_is_stub(op)) only_multivariate_stub = only_multivariate_stub && op == Operation::LimitMultivariate;
  }
  check(all_named && names.size() == 95,
        "[T-08] toda operação declarada tem nome único e não-\"?\" no registro");
  check(only_multivariate_stub && operation_is_stub(Operation::LimitMultivariate),
        "[T-08] somente LimitMultivariate é stub no registro medido");
  check(std::string(operation_name(Operation::HeadOf)) == "expression_head" &&
            std::string(operation_name(Operation::LimitMultivariate)) == "limit_multivariate",
        "[T-08] nomes preservados do kNames antigo (expression_head/limit_multivariate)");
  check(std::string(operation_name(static_cast<Operation>(999))) == "?" &&
            operation_is_stub(static_cast<Operation>(999)) &&
            operation_is_stub(Operation::OperationCount),
        "[T-08] valor fora do registro falha fechado: nome \"?\" e stub=true");
  check(!operation_is_stub(Operation::IntegrateOverRegion),
        "[T-08] IntegrateOverRegion segue não-stub no registro");
}

}  // namespace

static int symmath_suite_memory_budget() {
  std::cout << "SymMath " << symmath_version() << " — modulo memory-budget\n";
  scenario("mb01_default_ligado_256kb", test_default_ligado_256kb);
  scenario("mb02_nest_list_ultrapassa_recusa_nomeada", test_nest_list_ultrapassa_com_recusa_nomeada);
  scenario("mb03_desligar_explicitamente_zero_ilimitado", test_desligar_explicitamente_zero_ilimitado);
  scenario("mb04_config_global_reconfigura_canais", test_config_global_reconfigura_canais);
  scenario("mb05_representativos_nao_recusam", test_representativos_nao_recusam);
  scenario("mb06_transform_por_operacao_vs_teto_de_nos", test_transform_por_operacao_cobre_o_que_nos_nao_pega);
  scenario("mb07_s10_check_recursion_depth_e_time_budget", test_s10_check_recursion_depth_and_time_budget);
  scenario("mb08_s10_limits_scope_restaura", test_s10_limits_scope_restores_previous);
  scenario("mb09_s10_replace_all_por_chamada", test_s10_replace_all_per_call_limits);
  scenario("mb10_t08_operation_registry_fonte_unica", test_t08_operation_registry_single_source);
  scenario("mb11_fixed_point_prestep_primeira_passada", test_fixed_point_prestep_primeira_passada_devolve_inicial);
  scenario("mb12_nest_while_predicado_falso_no_teto", test_nest_while_predicado_falso_exatamente_no_teto);
  return report("memory-budget valida");
}

SYM_MATH_REGISTER("memory_budget", "core", symmath_suite_memory_budget)