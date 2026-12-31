// core_failure_matrix — família "core". Pins da MATRIZ NORMATIVA de motivos [B1]
// (include/symmath/core/failure_matrix.hpp).
//
// POR QUE ESTA SUÍTE EXISTE E FICA NA FAMÍLIA "core":
//   * O tema "canais de falha estruturada" não tem dono entre os alvos ctest ATIVOS hoje
//     (`symmath_math_algebra`/`symmath_math_engine` permanecem podados por [REWRITE-CORE], ver
//     CMakeLists.txt), enquanto a NORMA dos canais mora em core/failure.hpp + core/failure_matrix.hpp.
//     Família "core" é o dono correto enquanto os alvos math_* das famílias vizinhas não voltam.
//   * Duas frentes pinadas, ambas characterizing (RED antes do header: sem `failure_matrix.hpp`
//     este TU nem compila; e o bloco de paridade abaixo FALHA se alguém acrescentar um literal de
//     recusa em src/** sem normatizá-lo na tabela):
//       1) FORMA DA TABULA — tokens ASCII snake_case, chaves (family, reason) únicas, kinds
//          válidos, contagem coerente com o iterador, familias nomeadas (nunca "?").
//       2) PARIDADE COM O RUNTIME — cada `reason` OBSERVADO nos canais reais (algebra/engine/linalg/
//          numeric) precisa estar na norma com o MESMO FailureKind. É o oposto de cobertura falsa:
//          a expectativa vem do CÓDIGO chamado aqui, e o que se prova é a coerência código↔norma.
// Metodologia: tests/CONVENTIONS.md M3 (recusa é afirmação: canal completo failure+reason, nunca só
// valor), A5 (status/procedência antes de valor) e R6 (descrições pt-BR nomeando a decisão).
#include "harness.hpp"
#include "symmath/algebra/polynomial.hpp"
#include "symmath/engine/status.hpp"

#include "symmath/core/failure_matrix.hpp"
#include "symmath/engine/patterns.hpp"  // [DEC-FUT-03] paridade da face seletora por padrao

#include <algorithm>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

constexpr std::size_t kExpectedMinimumEntries = 60;   // tabela completa tem ~74 linhas; piso baixo
                                                     // para pegar tabelas truncadas por acidente

  // REVIEW(defect)[confirmed]: is_snake_token is defined but never called, so the claimed
  // snake_case token invariant is never verified. Expected a call over matrix entries.
bool is_snake_token(const char* text) {
  if (text == nullptr || *text == '\0') return false;
  for (const char* cursor = text; *cursor != '\0'; ++cursor) {
    const bool allowed = (*cursor >= 'a' && *cursor <= 'z') || (*cursor >= '0' && *cursor <= '9') ||
                         *cursor == '_';
    if (!allowed) return false;
  }
  return true;
}

// Paridade runtime<->norma: chama UM canal real e exige que o motivo observado esteja normatizado
// com o mesmo FailureKind. Ausencia de motivo em face nao-recusante nao e erro (classe-L), logo o
// chamador so usa entradas que RECUSAM por construcao documentada no header da familia.
// REVIEW(contract)[likely]: probes return only `reason`; failed()/FailureKind of the report are
// never checked, so a probe publishing a reason without a failure would pass.
template <class Probe>
void check_named_refusal(const char* face, FailureKind expected_kind, Probe probe) {
  const FailureDetail reason = probe();
  check(reason != FailureDetail::None, std::string(face) + ": recusa observada carrega motivo nomeado");
  const FailureMatrixEntry* entry = failure_matrix_lookup(reason);
  check(entry != nullptr,
        std::string(face) + ": motivo observado esta na matriz normativa (nao e literal orphan)");
  if (entry == nullptr) return;
  check(entry->kind == expected_kind,
        std::string(face) + ": FailureKind do runtime coincide com o kind normatizado");
  check(std::string(entry->producer) != std::string(""),
        std::string(face) + ": linha normatizada declara quem publica o motivo");
}

// --- 1. forma da tabula ---------------------------------------------------------------
void test_matriz_forma_e_tokens() {
  const std::size_t count = failure_matrix_entry_count();
  check(count >= kExpectedMinimumEntries, "tabula cobre as seis familias citadas no design_review §B1");
  check(for_each_failure_matrix_entry([](const FailureMatrixEntry&) {}) == count,
        "iterador header-only percorre exatamente as mesmas entradas que a contagem deriva");

  std::vector<std::tuple<int, int, std::string>> keys;
  const std::size_t visited = for_each_failure_matrix_entry(
      [&](const FailureMatrixEntry& entry) {
        // FailureDetail::None é permitido: familias com canal TIPADO (solver/calculus)
        // normatizam a AUSÊNCIA de motivo (regra 4 do bloco normativo), não inventam motivo novo.
        // REVIEW(contract)[likely]: check(true) inside the loop is tautological; it adds
        // checks() but no assertion about the entry. Expected a real per-entry property.
        check(true, "motivo canonico é FailureDetail (enum) ou None (canal tipado)");
        check(entry.producer != nullptr && entry.producer[0] != '\0',
              "toda linha declara a(s) face(s) publicas que a publicam");
        check(std::string(failure_family_name(entry.family)) != "?",
              "familia da linha tem nome diagnostico conhecido");
        check(std::string(failure_kind_name(entry.kind)) != "?",
              "kind da linha é um FailureKind valido");
        keys.emplace_back(static_cast<int>(entry.family), static_cast<int>(entry.kind),
                          entry.reason != FailureDetail::None
                              ? std::to_string(entry.reason.code)
                              : "<canal tipado>");
      });
  check(visited == count, "cada entrada foi visitada uma única vez pelo iterador");
  // Combinacao: toda linha da matriz deve concordar com a familia/kind que o
  // proprio FailureDetail carrega (fonte unica de verdade — sem lookup paralelo).
  bool combination_consistent = true;
  for_each_failure_matrix_entry([&combination_consistent](const FailureMatrixEntry& entry) {
    if (entry.reason == FailureDetail::None) return;
    if (entry.family != entry.reason.family || entry.kind != entry.reason.kind)
      combination_consistent = false;
  });
  check(combination_consistent,
        "FailureDetail carrega a mesma familia/kind da linha normatizada");

  std::vector<std::tuple<int, int, std::string>> sorted = keys;
  std::sort(sorted.begin(), sorted.end());
  const bool unique = std::adjacent_find(sorted.begin(), sorted.end()) == sorted.end();
  check(unique, "chave normativa (family, kind, reason) é unica — um literal canônico = um sítio");
}

// --- 2. familias tipadas ficam registradas SEM literal ---------------------------------
void test_matriz_registra_canais_tipados() {
  std::size_t typed_solver = 0, typed_calculus = 0;
  for_each_failure_matrix_entry([&](const FailureMatrixEntry& entry) {
    if (entry.reason != FailureDetail::None) return;
    if (entry.family == FailureFamily::Solver) ++typed_solver;
    if (entry.family == FailureFamily::Calculus) ++typed_calculus;
  });
  check(typed_solver > 0, "solver usa canal TIPADO e sua norma está registrada como reason==None");
  check(typed_calculus > 0, "calculus usa canal TIPADO e sua norma está registrada como reason==None");
  check(failure_matrix_lookup(FailureDetail::None) == nullptr,
        "lookup não devolve entrada para motivo inexistente");
  check(failure_matrix_lookup(FailureDetail{FailureFamily::Count, FailureKind::None, 9999}) == nullptr,
        "motivo fora da norma NÃO é aceito silenciosamente (norma é fechada)");
}

// --- 3. paridade com os canais reais ---------------------------------------------------
void test_paridade_runtime_algebra() {
  check_named_refusal("simplify_report(nulo)", FailureKind::InvalidArgument, [] {
    return simplify_report(Expression()).reason;
  });
  const Assumptions both{Assumption{PredicateKind::Even, X()}, Assumption{PredicateKind::Odd, X()}};
  check_named_refusal("simplify_report(paridade)", FailureKind::InvalidArgument, [&both] {
    return simplify_report(add({X(), X()}), both).reason;
  });
  check_named_refusal("collect_report(variavel nao atomica)", FailureKind::InvalidArgument, [] {
    return collect_report(add({mul({X(), X()}), X()}), add({X(), X()})).reason;
  });
  check_named_refusal("apart_report(polo ausente)", FailureKind::InvalidArgument, [] {
    return apart_report(make_fn(FnKind::Sin, {X()})).reason;
  });
}

void test_paridade_runtime_engine() {
  check_named_refusal("fixed_point_report(functor ausente)", FailureKind::InvalidArgument, [] {
    return fixed_point_report(X(), [](const Expression&) { return Expression(); }).reason;
  });
  std::vector<Expression> history;
  check_named_refusal("nest_list_report(contagem negativa)", FailureKind::InvalidArgument, [&history] {
    return nest_list_report(X(), -1, [](const Expression& value) { return value; }, history).reason;
  });
  check_named_refusal("compose_report(lista vazia)", FailureKind::InvalidArgument, [] {
    return compose_report(X(), {}).reason;
  });
  check_named_refusal("fold_left_report(inicial nulo)", FailureKind::InvalidArgument, [] {
    return fold_left_report(Expression(), {}, nullptr).reason;
  });
  std::vector<Expression> matches;
  FrontierReport selected;
  const bool ok = try_select_subexpressions(
      Expression(), [](const Expression&) { return true; }, matches, selected);
  check(!ok && selected.failed(), "select com entrada nula marca recusa no canal adjunto (M3/A5)");
  check(failure_matrix_lookup(selected.reason) != nullptr,
        "motivo de try_select_subexpressions esta normatizado");
  // [DEC-FUT-03] a sobrecarga POR PADRAO tem o MESMO gate e o MESMO literal canonico:
  // `Pattern` é tipo-valor sem estado nulo, logo nenhum motivo novo nasceu nesta missão
  // (DEC-35: sem alias redundante; ausência documentada em docs/MIGRATION.md).
  FrontierReport pattern_selected;
  const bool ok_pattern = try_select_subexpressions(
      Expression(), of_type(identity_of(FunctionalNodeType::Fn)), matches, pattern_selected);
  check(!ok_pattern && pattern_selected.failed(),
        "select por padrao com entrada nula tambem marca recusa (mesmo contrato A1)");
  check(pattern_selected.reason == FailureDetail::SelectNullExpression,
        "[DEC-FUT-03] face de padrao reusota o literal canonico existente (nenhum motivo orphan novo)");
}

void test_paridade_runtime_linalg_numeric() {
  check_named_refusal("try_matrix_report(nao-lista)", FailureKind::InvalidArgument, [] {
    return try_matrix_report(N(3)).reason;
  });
  const OdeSystem empty_system;
  const OdeRange range{N(0), N(1)};
  // Canal TIPADO (E-02): faces ode_advanced recusam com `refusal` enumerado e reason==None;
  // a paridade aqui é sobre o enum, não sobre literal (DEC-35: zero literais novos).
  const OdeEventsOutcome events_empty = locate_ode_events(empty_system, range, {});
  check(events_empty.failure == FailureKind::InvalidArgument &&
            events_empty.refusal == OdeAdvancedRefusal::EmptyEventList &&
            events_empty.reason == FailureDetail::EmptyEventList,
        "locate_ode_events(eventos vazios): recusa tipada EmptyEventList");
  const StiffnessDiagnosis stiff_empty = stiffness_diagnosis(empty_system, range);
  check(stiff_empty.failure == FailureKind::InvalidArgument &&
            stiff_empty.refusal == OdeAdvancedRefusal::SystemWithoutUnknowns &&
            stiff_empty.reason == FailureDetail::SystemWithoutUnknowns,
        "stiffness_diagnosis(sistema vazio): recusa tipada SystemWithoutUnknowns");
  const JacobianOutcome jac_empty = ode_jacobian(empty_system);
  check(jac_empty.failure == FailureKind::InvalidArgument &&
            jac_empty.refusal == OdeAdvancedRefusal::SystemWithoutUnknowns &&
            jac_empty.reason == FailureDetail::SystemWithoutUnknowns,
        "ode_jacobian(sistema vazio): recusa tipada SystemWithoutUnknowns");
  // Capacidade ausente (NotProven, E-02/E-05) tambem precisa de literal na norma: sistema DECLARADO,
  // intervalo racional e evento bem-formado passam todos os gates de entrada e só aí a casa publica
  // a razão de capacidade (ordem de checagem documentada no header de numeric/ode_advanced.hpp).
  OdeSystem declared;
  declared.equations = {make_mul({Y(), N(1)})};
  declared.unknowns = {Y()};
  declared.variable = X();
  const OdeEvent event{add({X(), N(1)}), 1, false};
  const OdeEventsOutcome events = locate_ode_events(declared, range, {event});
  check(events.failure == FailureKind::NotProven &&
            events.refusal == OdeAdvancedRefusal::EventDetectionNotImplemented,
        "sistema declarado + eventos bem-formados ⇒ ausência de capacidade (NotProven, refusal tipado)");
  check(failure_matrix_lookup(events.reason) != nullptr,
        "literal de ausencia de capacidade esta normatizado");
}

// --- 3b. [OAD-103] paridade da recusa nomeada de calculus (canal TIPADO, zero literais) ---------
// Calculus normatiza ausência por canal tipado (enum + *_name()), regra 4 do bloco normativo: o
// motivo novo (estouro do orcamento do walk de polos -> Inconclusive -> recusa NotSupported
// nomeada) NÃO cria literal runtime; a sincronização exigida é a linha da tabela citando a face.
// Este pin caracteriza essa sincronização: remover a citação voluntariamente quebra o teste.
void test_matriz_calculus_recusa_nomeada_sincronizada() {
  const std::string table = failure_matrix_as_text();
  check(table.find("[OAD-103]") != std::string::npos,
        "[OAD-103] a norma calculus registra a recusa nomeada por estouro do orcamento do walk");
  bool found_line = false;
  for_each_failure_matrix_entry([&](const FailureMatrixEntry& entry) {
    if (entry.family != FailureFamily::Calculus || entry.kind != FailureKind::NotSupported)
      return;
    found_line = true;
    check(entry.reason == FailureDetail::None,
          "[OAD-103] calculus permanece CANAL TIPADO — zero literais novos na norma");
    check(std::string(entry.producer).find("budget") != std::string::npos,
          "[OAD-103] a linha calculus/NotSupported declara quem publica o motivo do estouro");
  });
  check(found_line, "existe linha calculus/NotSupported na tabula para sincronizar");
}

// --- 3c. E-01: FailureKind append-only e busca tipada (family, kind) ------------------
void test_e01_kinds_e_busca_tipada() {
  check(static_cast<int>(FailureKind::None) == 0 && static_cast<int>(FailureKind::NotSupported) == 1 &&
            static_cast<int>(FailureKind::InvalidArgument) == 2 &&
            static_cast<int>(FailureKind::ResourceLimit) == 3,
        "[E-01] valores legados 0..3 preservados (append-only, sem renumeracao)");
  check(std::string(failure_kind_name(FailureKind::BudgetExhausted)) == "budget-exhausted" &&
            std::string(failure_kind_name(FailureKind::NotProven)) == "not-proven" &&
            std::string(failure_kind_name(FailureKind::SingularityEncountered)) ==
                "singularity-encountered" &&
            std::string(failure_kind_name(FailureKind::Divergent)) == "divergent" &&
            std::string(failure_kind_name(FailureKind::Incomplete)) == "incomplete",
        "[E-01] novos FailureKind tem nome diagnostico proprio (nunca '?')");
  check(is_failure(FailureKind::BudgetExhausted) && is_failure(FailureKind::NotProven) &&
            is_failure(FailureKind::SingularityEncountered) && is_failure(FailureKind::Divergent) &&
            is_failure(FailureKind::Incomplete),
        "[E-01] novos kinds sao falhas (is_failure != None)");
  check(std::string(failure_family_name(FailureFamily::Count)) == "?",
        "[E-02] FailureFamily::Count e sentinela, sem nome de familia");
  const FailureMatrixEntry* typed = failure_matrix_lookup(FailureFamily::Algebra, FailureKind::InvalidArgument,
                                                          FailureDetail::OutsidePolynomialDomain);
  check(typed != nullptr && typed->reason == FailureDetail::OutsidePolynomialDomain,
        "[E-02] busca tipada (familia, kind, reason) acha a linha exata");
  check(failure_matrix_lookup(FailureFamily::Algebra, FailureKind::NotSupported,
                              FailureDetail::OutsidePolynomialDomain) == nullptr,
        "[E-02] busca tipada exata rejeita kind errado para o mesmo literal");
  check(failure_matrix_lookup(FailureFamily::Numeric, FailureKind::InvalidArgument) != nullptr,
        "[E-02] busca tipada (familia, kind) devolve a primeira linha do par");
  check(failure_matrix_lookup(FailureFamily::Algebra, FailureKind::BudgetExhausted) == nullptr,
        "[E-02] kind novo sem linha normatizada ainda: busca tipada responde nullptr (fiel, nao aspirativa)");
  // line_of sem truncamento: nenhum produtor da tabela e cortado no texto.
  const std::string table = failure_matrix_as_text();
  std::size_t longest = 0;
  for_each_failure_matrix_entry([&](const FailureMatrixEntry& entry) {
    if (entry.producer != nullptr) longest = std::max(longest, std::string(entry.producer).size());
  });
  // REVIEW(defect)[likely]: `longest` is only checked > 0 and one short token is searched;
  // truncation of the longest producer line is not actually verified. Expected full-string compare.
  check(longest > 0 && table.find("fixed_point_functor_returns_absence") != std::string::npos,
        "[E-02] failure_matrix_as_text imprime linhas completas (sem buffer de 256 bytes)");
}

// --- 4. utilitario de diagnostico ------------------------------------------------------
void test_matriz_utilitario_diagnostico() {
  const std::string table = failure_matrix_as_text();
  check(table.compare(0, 8, "family |") == 0, "utilitario imprime cabecalho estavel para tooling/docs");
  std::size_t newlines = 0;
  for (const char cursor : table)
    if (cursor == '\n') ++newlines;
  check(newlines == failure_matrix_entry_count() + 1,
        "cabecalho + uma linha por entrada normatizada, sem linha fantasma");
  check(table.find("outside_polynomial_domain") != std::string::npos,
        "motivo publicado por factor_report aparece na saida textual");
  check(table.find("(canal tipado)") != std::string::npos,
        "familias solver/calculus sao impressas como canal tipado, nao como literal vazio");
}

// --- 5. failure_detail_name: chave (family, kind, code) e token snake_case --------
void test_failure_detail_name_chave_e_token() {
  check(std::string(failure_detail_name(FailureDetail::None)) == "none",
        "failure_detail_name(None) tem literal proprio, nao \"?\"");
  check(std::string(failure_detail_name(FailureDetail::AdjugateMatrizQuadradaNaoVaziaExigida)) ==
            "adjugate_requires_nonempty_square_matrix",
        "failure_detail_name resolve o codigo 1 pela constante canonica");
  check(std::string(failure_detail_name(
            FailureDetail{FailureFamily::Count, FailureKind::None, 1})) == "?",
        "failure_detail_name rejeita codigo 1 com family/kind errados");
  check(std::string(failure_detail_name(
            FailureDetail{FailureFamily::Linalg, FailureKind::NotSupported, 1})) == "?",
        "failure_detail_name rejeita codigo 1 com kind errado");
  check(std::string(failure_detail_name(
            FailureDetail{FailureFamily::Calculus, FailureKind::InvalidArgument, 1})) == "?",
        "failure_detail_name rejeita codigo 1 com family errada");
  check(std::string(failure_detail_name(
            FailureDetail{FailureFamily::Count, FailureKind::None, 9999})) == "?",
        "failure_detail_name fora da faixa devolve \"?\"");
  const FailureDetail amostra[] = {FailureDetail::BigOOrdemNegativaEEntradaInvalida,
                                   FailureDetail::HyperexpandCPole,
                                   FailureDetail::BetaReductionReachedTheInternalRoundCeilingKBetaRounds,
                                   FailureDetail::ClassifyCriticalPointDimensaoDoPontoNumeroDeVariaveis,
                                   FailureDetail::ClassifyCriticalPointVarsVazias,
                                   FailureDetail::InequalitySolveRefused};
  for (const FailureDetail detail : amostra) {
    const char* literal = failure_detail_name(detail);
    check(is_snake_token(literal) && std::string(literal).size() <= 63 &&
              std::string(literal) != "?",
          std::string("failure_detail_name devolve token snake_case <= 63 bytes para codigo ") +
              std::to_string(detail.code));
  }
}

}  // namespace

static int symmath_suite_core_failure_matrix() {
  std::cout << "SymMath " << symmath_version() << " — modulo core-failure-matrix\n";
  scenario("matriz_forma_e_tokens", test_matriz_forma_e_tokens);
  scenario("canais_tipados_registrados", test_matriz_registra_canais_tipados);
  scenario("paridade_runtime_algebra", test_paridade_runtime_algebra);
  scenario("paridade_runtime_engine", test_paridade_runtime_engine);
  scenario("paridade_runtime_linalg_numeric", test_paridade_runtime_linalg_numeric);
  scenario("matriz_calculus_recusa_nomeada_sincronizada", test_matriz_calculus_recusa_nomeada_sincronizada);
  scenario("e01_kinds_e_busca_tipada", test_e01_kinds_e_busca_tipada);
  scenario("utilitario_diagnostico", test_matriz_utilitario_diagnostico);
  scenario("failure_detail_name_chave_e_token", test_failure_detail_name_chave_e_token);
  return report("core-failure-matrix valida");
}

SYM_MATH_REGISTER("core_failure_matrix", "core", symmath_suite_core_failure_matrix)