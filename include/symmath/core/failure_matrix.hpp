// =============================================================================
// MATRIZ NORMATIVA CENTRALIZADA DE MOTIVOS — [B1] (design_review §Classe B / §G)
// [POLÍTICA DE STRINGS docs/politica_strings.md] Borda de DIAGNÓSTICO: motivos literais estáticos
// atravessam a borda; internos transportam IDs/literais, nunca constroem texto próprio.
//
// O QUE ISTO É: UM LUGAR SÓ onde a casa declara QUAIS motivos literais (`reason`)
// existem, EM QUAL FailureKind e EM QUAL família. Antes desta matriz a norma vivia
// descentralizada em ~8 headers + os próprios `src/*` (cada face repetia seu literal),
// o que tornava impossível responder "todos os motivos possíveis da API?" sem grep.
// Agora existe UMA tabela somente-leitura (constexpr) fiel ao código; qualquer motivo
// novo passa por AQUI antes de virar literal em `src/`.
//
// REGRAS DA NORMA (blocos normativos; estilo da casa):
//   1. UM literal canônico = um sítio de recusa distinto. Token ASCII `[a-z0-9_]`,
//      snake_case minúsculo, SEM acento/espaço/hífen (precedente R1 dos testes e o
//      vocabulário já publicado por failure_kind_name/stop_reason_name). Motivos NÃO são
//      prosa: nunca mudam de valor depois de publicados (são comparados por teste), logo
//      renomear um literal é mudança de contrato — igual enum (DEC-35 append-only).
//   2. FAMÍLIAS seguem as pastas públicas (`include/symmath/<familia>/`). Um motivo só
//      pode nascer na família do header que o declara; cross-family usa o literal do dono.
//   3. FAMILY x KIND tem sentido fixo (decisão registrada em core/failure.hpp):
//        InvalidArgument = entrada fora do domínio esperado da operação;
//        ResourceLimit   = orçamento/teto cortou o trabalho;
//        NotSupported    = capacidade ainda não implementada (ausência honesta);
//        None            = identidade legítima classe-L OU canal tipado sem categorial.
//   4. FAMÍLIAS COM CANAL TIPADO não usam literal: solver/calculus nomeiam por enums
//      (`SolveStatus`/`ProjectionStatus`, `IntegrationStatus`, `LimitStatus`,
//      `SeriesSumStatus`) + `*_status_name()`/`*_kind_name()` como texto de diagnostico.
//      As linhas com `reason == nullptr` desta tabela documentam EXATAMENTE isso: elas
//      existem para impedir que alguém invente um literal numa família tipada.
//   5. SOMENTE-LEITURA / CUSTO ZERO: a tabela é `inline constexpr`; enquanto nenhum TU
//      referencia `kFailureMatrix`, `failure_family_name`, `failure_matrix_lookup`,
//      `failure_matrix_as_text` ou `for_each_failure_matrix_entry`, NENHUM byte é emitido
//      nem linca ( dado vive em .rodata só quando usado; o utilitário textual mora em
//      src/core/failure_matrix.cpp, objeto puxado apenas sob demanda em lib estática).
//      Nada aqui valida/normaliza em runtime: quem RECUSA decide em seu próprio módulo;
//      esta matriz é o espelho normativo, não um gate.
//   6. FIDELIDADE: cada linha foi montada por varredura exaustiva dos canais de recusa em
//      `src/**` (grep dos campos `reason`/`hard_failure`/`Tagged{...}`/`FrontierReport{...}`
//      e dos literais devolvidos por `*_absence_reason`). Motivo ausente no código vira
//      pendência "normatizar" no relatório da missão — nunca uma linha aspiracional.
//
// USO PARA TOOLING/DOCS (opcional, custo zero se ignorado):
//   for_each_failure_matrix_entry([](const FailureMatrixEntry& e) {
//     printf("%s | %s | %s | %s\n", failure_family_name(e.family),
//            failure_kind_name(e.kind), e.reason ? e.reason : "(canal tipado)", e.producer);
//   });
//   // ou, pronto: fwrite(failure_matrix_as_text().data(), 1, size, stdout);
//   const FailureMatrixEntry* hit = failure_matrix_lookup("outside_polynomial_domain");
//
// APPEND-ONLY (espelho de DEC-35): valores de `FailureFamily` podem ser ACRESSENTADOS no
// fim; renumerar/remover entry exigiria migrar consumidores dos literais publicados.
// =============================================================================
#pragma once

#include <cstddef>
#include <string>

#include "symmath/core/api.hpp"
#include "symmath/core/failure.hpp"

namespace symmath {

/// Família DONA do motivo: espelha as pastas públicas de `include/symmath/`.
/// Ordem estável (append-only, ver bloco de topo): não renumerar.
enum class FailureFamily { Numeric, Algebra, Solver, Calculus, Linalg, Engine,
                           // [DESIG-FASE1] espelho da pasta pública include/symmath/inequalities/
                           // (append-only no fim: renumerar migraria consumidores dos literais).
                           Inequalities,
                           // Sentinela append-only: contagem de familias reais (valores 0..6
                           // estaveis). Nao eh uma familia; failure_family_name(Count) == "?".
                           Count };

/// Uma linha da matriz: quem emite, com qual FailureKind, com qual literal canônico.
struct FailureMatrixEntry {
  FailureFamily family = FailureFamily::Algebra;
  FailureKind kind = FailureKind::None;
  /// Literal canônico do canal `reason` (ASCII snake_case). `nullptr` => a família usa canal
  /// TIPADO (enum + `*_name()`), ou seja: NÃO existe literal a normatizar ali.
  const char* reason = nullptr;
  /// Faces públicas que publicam este motivo (separadas por ", "). Texto de diagnostico,
  /// não é chave de comparação — a chave normativa é (`family`, `reason`).
  const char* producer = nullptr;
};

/// TABULA FIEL AO CÓDIGO (varredura de src/** na data da missão; ver regra 6 do bloco de topo).
inline constexpr FailureMatrixEntry kFailureMatrix[] = {
    // --- algebra/factor_report (ef::factorize -> abort classes SHC-195/SHC-196) -------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "outside_polynomial_domain",
     "factor_report, collect_report, polynomial_gcd_report, trig_factor_report, "
     "rational_reduce_report (cotas da onda 1 são domínio declarado)"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "scan_interrupted_by_budget",
     "factor_report, trig_factor_report, rational_reduce_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "divisor_enumeration_over_budget",
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "root_candidate_cap_exceeded",
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "total_scan_work_over_budget",
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "coefficient_outside_long_long",
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "degree_ceiling_exceeded",
     "factor_report"},

    // --- algebra/collect_report (CollectResult::hard_failure, COR-02) -----------------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "non_atomic_variable", "collect_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "collect_render_failed",
     "collect_report"},

    // --- algebra/apart_report|together_report|cancel_report (DES-12 §2.1 via Tagged) --------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "not_rationalizable",
     "apart_report, together_report, cancel_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "no_unique_symbol", "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "variable_absent_from_denominator",
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "numerator_not_univariate",
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "denominator_base_not_matched",
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "pole_shape_unsupported",
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "poles_not_distinct", "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "degree_out_of_range", "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "poly_division_failed", "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "partial_fractions_failed",
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "rebuild_failed",
     "together_report, cancel_report, rational_reduce_report (certificado de igualdade)"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "reduce_failed", "cancel_report"},

    // --- algebra/simplify_report|full_simplify_report (COR-02 truncamento) ------------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "null_expression",
     "simplify_report, full_simplify_report, expand_report, expand_all_report, "
     "rational_reduce_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "parity_conflict_even_odd",
     "simplify_report, full_simplify_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "candidate_search_truncated",
     "simplify_report, full_simplify_report"},

    // --- algebra/polynomial_gcd_report ([B4]: ausência hoje muda passa a NOMEAR o sitio) ----------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "gcd_no_shared_atom",
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "gcd_euclid_over_budget",
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "gcd_parametric_split_failed",
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "gcd_render_failed",
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, "gcd_parametric_render_failed",
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "gcd_unit_not_published",
     "polynomial_gcd_report"},

    // --- algebra/trig_factor_report ([B4]: familia trig tem UMA recusa real nomeavel) --------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "outside_trig_family",
     "trig_factor_report"},

    // --- engine: rotas iterativas (CompositionOutcome::reason, BUG-11/BUG-11b) --------------
    {FailureFamily::Engine, FailureKind::InvalidArgument, "fixed_point_functor_returns_absence",
     "fixed_point_report"},
    // Ciclo estrutural: `converged=false` publica a parada, mas a casa manteve `failure=None`
    // (não é invalidade nem orçamento) — linha registrada COMO O CÓDIGO FAZ hoje.
    {FailureFamily::Engine, FailureKind::None, "fixed_point_structural_cycle",
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, "fixed_point_node_ceiling_exceeded",
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, "fixed_point_iteration_ceiling_exceeded",
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit,
     "nest_while_predicate_holds_at_iteration_limit", "nest_while_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "compose_empty_step_list",
     "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "compose_null_functor", "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "compose_step_returns_absence",
     "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "nest_list_negative_times",
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, "nest_list_iteration_ceiling_exceeded",
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "nest_list_null_functor",
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "nest_list_functor_returns_absence",
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "fold_left_null_initial",
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "fold_left_null_operation",
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, "fold_left_iteration_ceiling_exceeded",
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "fold_left_null_element",
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "fold_left_operation_returns_absence",
     "fold_left_report"},

    // --- engine: faces try_* (validacao-sem-trap; FrontierReport opcional) ------------------
    // [DEC-FUT-03] "select_null_expression" atende AS DUAS faces de select (predicado tipado E
    // padrao estrutural): `Pattern` é tipo-valor sem estado nulo, logo NAO nasceu um motivo
    // "pattern nulo" — reuso deliberado do literal canonico, nao alias redundante (ver MIGRATION.md).
    {FailureFamily::Engine, FailureKind::InvalidArgument, "select_null_expression",
     "try_select_subexpressions"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_thread_operand_not_a_list",
     "try_map_thread"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_thread_lists_length_mismatch",
     "try_map_thread"},

    // --- engine: Map por ELEMENTOS de List + Apply troca-de-cabeca (missao map/apply) ---------
    // Literais bornidos pelo oráculo Mathematica 12.3 (evidence/map_apply_probe.wl M1/M3/M7):
    // Map[f,{a,b,c}]={f[a],f[b],f[c]} exige porta nomeada para alvo fora de List; a ausencia
    // nunca se disfarca de sucesso (ausencia ≠ palpite). "map_term_operand_not_a_list" NÃO foi
    // criado: map_term delega ao mesmo literal do mapa puro (precedente DEC-FUT-03: sem alias
    // redundante no vocabulário publicado).
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_list_null_functor",
     "try_map_list"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_list_operand_not_a_list",
     "try_map_list, map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_list_element_returns_absence",
     "try_map_list, map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "map_term_null_function_term",
     "map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "apply_fn_null_term",
     "try_apply_fn"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, "apply_fn_target_not_a_list",
     "try_apply_fn"},

    // --- linalg: leitura LEGADA de List-aninhada sem tag ([BUG-07] sub-item 1) --------------
    {FailureFamily::Linalg, FailureKind::InvalidArgument, "matrix_tag_payload_malformed",
     "try_matrix_report"},
    {FailureFamily::Linalg, FailureKind::InvalidArgument, "list_without_matrix_origin_tag",
     "try_matrix_report"},
    {FailureFamily::Linalg, FailureKind::InvalidArgument, "expression_not_a_list",
     "try_matrix_report"},

    // --- numeric/ode_advanced: gates de ENTRADA bem-formada ---------------------------------
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "empty_event_list",
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "null_condition", "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "direction_out_of_range",
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "system_without_unknowns",
     "locate_ode_events, bvp_shooting, stiffness_diagnosis, ode_jacobian"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "system_without_variable",
     "locate_ode_events, bvp_shooting, stiffness_diagnosis, ode_jacobian"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "non_rational_interval_bounds",
     "locate_ode_events, bvp_shooting, stiffness_diagnosis"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "missing_boundary_conditions",
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "component_out_of_range",
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "null_boundary_value", "bvp_shooting"},

    // --- numeric/ode_advanced: capacidade ausente, nomeada (NotProven, E-02/E-05) -----------
    // Motivos tipados como OdeAdvancedRefusal (ode_advanced_refusal_name); kind NotProven
    // desde a migração E-05 — capacidade ausente não é NotSupported nem InvalidArgument.
    {FailureFamily::Numeric, FailureKind::NotProven, "no_event_detection_hook",
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::NotProven, "bvp_backend_not_implemented",
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::NotProven, "stiffness_measure_not_implemented",
     "stiffness_diagnosis"},
    {FailureFamily::Numeric, FailureKind::NotProven, "state_back_substitution_not_implemented",
     "ode_jacobian"},

    // --- solver: CANAL TIPADO, sem literal (regra 4). Linhas de norma, nao de motivo. -------
    {FailureFamily::Solver, FailureKind::None, nullptr,
     "solve/solve_values_report: SolutionSet::failure + SolveProvenance::conditions"},
    {FailureFamily::Solver, FailureKind::InvalidArgument, nullptr,
     "solve/solve_values_report: ProjectionStatus + FailureKind (sem literal); causa nomeada por "
     "SolveRefusal::solve_refusal_name() [SPRINT-0]"},
    {FailureFamily::Solver, FailureKind::NotSupported, nullptr,
     "solve/solve_values_report: ProjectionStatus::NotSupported + SolveStatus; causa nomeada por "
     "SolveRefusal (relation_not_an_equation / nonlinear_system_out_of_slice / "
     "exp_trig_no_closed_form) [SPRINT-0]"},
    {FailureFamily::Solver, FailureKind::ResourceLimit, nullptr,
     "solve/solve_values_report: teto de busca reportado por FailureKind"},

    // --- calculus: CANAL TIPADO, sem literal (enums + *_status_name) ------------------------
    {FailureFamily::Calculus, FailureKind::None, nullptr,
     "integrate/limit/series/vector_ops: IntegrationStatus/LimitStatus/SeriesSumStatus + *_name(); "
     "IntegrationRefusal tipado incl. iter_range_inverted em faixas iteradas [SPRINT-0]; "
     "vector_ops: HessianCertainty/CriticalPointClass + hessian_certainty_name()/"
     "critical_point_class_name()"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, nullptr,
     "differentiate: DerivativeVector::blocked_at + FailureKind; integrate: ranges vazios"},
    {FailureFamily::Calculus, FailureKind::NotSupported, nullptr,
     "integrate: Unevaluated honesto; series: RefusedDivergent/RefusedOutOfFamily; integrate: named "
     "refusal on pole placement, budget exhaustion, PV beyond rational-Q coverage "
     "[SHC-248][DEC-FUT-01][OAD-103][OAD-104]; vector_ops: componente de gradiente/jacobiana/"
     "hessiana/divergence/curl fora das regras formais de derivacao bloqueia o canal por kind "
     "(contrato DerivativeVectorResult) sem literal novo — pin OAD-103 mantido"},
    {FailureFamily::Calculus, FailureKind::ResourceLimit, nullptr,
     "series/truncate_to_order: corte por ordem orcada reportado por FailureKind"},
    // --- calculus/[DIFF-OP] ausência nomeada do átomo Derivative (canal ADITIVO -------------
    // differentiate_with_reason: átomos Derivative cuja dependência é indeterminável não viram
    // mais ausência SILENCIOSA — o literal abaixo é o motivo canônico (espelho da decisão em
    // diff_detail: forma só-de-ordens sem FunctionOf(raiz,var) declarado, par wrt outra variável,
    // ordens não-inteiras). KIND InvalidArgument (não NotSupported): a entrada CHEGOU sem a
    // informação que a operação exige (dependência declarada) — fora-do-domínio, não capacidade
    // faltante; a trava [OAD-103] (calculus/NotSupported permanece canal tipado com zero
    // literais) PERMANECE INTACTA — esta linha não toca aquele par family×kind.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "derivative_chain_undetermined",
     "differentiate_with_reason, gates REPL (differentiate_absent enriquecido na ponte ui)"},
    // [C-G02] decide_integral_elementarity NÃO entra aqui: seus motivos
    // (non_elementary_*, not_in_non_elementary_class) são diagnósticos de
    // veredito, não recusas — a trava OAD-103 mantém Calculus×NotSupported
    // como canal tipado com zero literais.

    // --- inequalities: verificação por instanciação + regras (§13/spec do dono) ------------
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "relation_expected",
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "binding_incomplete",
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "ordering_not_decidable",
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "strict_sign_not_proved",
     "decide_strict_inequality"},
    // --- inequalities camada 2 (L-INEQ): partição por pontos críticos ---
    {FailureFamily::Inequalities, FailureKind::NotSupported, "interval_layer_non_rational",
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "interval_layer_non_univariate",
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported,
     "interval_layer_critical_points_incomplete", "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "interval_layer_critical_root_not_verified",
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "interval_layer_isolation_incomplete",
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "interval_layer_sample_not_decidable",
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "non_strict_sign_not_proved",
     "decide_non_strict_inequality"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "non_strict_interval_critical_not_classified",
     "decide_non_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_no_trig_term",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_non_univariate",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_unsupported_function",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_argument_not_affine",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_term_not_supported",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_period_too_large",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_cell_not_decided",
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_poly_argument_not_polynomial",
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_poly_mixed_arguments",
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "trig_lattice_poly_partition_incomplete",
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported,
     "trig_lattice_poly_mixed_partition_incomplete",
     "decide_strict_inequality_by_pi_lattice_poly_mixed"},
    {FailureFamily::Inequalities, FailureKind::NotSupported,
     "trig_lattice_poly_mixed_too_many_arguments",
     "decide_strict_inequality_by_pi_lattice_poly_mixed"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "multi_inequality_non_strict_atom",
     "decide_strict_inequality_system"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "multi_inequality_atom_not_proved",
     "decide_strict_inequality_system"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "comparison_within_machine_tolerance",
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "constraint_invalid",
     "transitive_chain, add_both_sides, multiply_both_sides, divide_both_sides, "
     "combine_additive, combine_multiplicative"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "middle_term_mismatch",
     "transitive_chain"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "chain_direction_conflict",
     "transitive_chain"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "addend_absent", "add_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "multiplier_absent",
     "multiply_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "zero_multiplier_collapse",
     "multiply_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "multiplier_sign_unknown",
     "multiply_both_sides, normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "divisor_absent",
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "zero_divisor",
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "divisor_sign_unknown",
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "orientation_mismatch",
     "combine_additive, combine_multiplicative"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "sign_premise_missing",
     "combine_multiplicative"},

    // --- inequalities fase 2: normalização afim, potenciação/recíproco, valor absoluto --------
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "variable_not_present",
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "non_affine_in_variable",
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "coefficient_vanishes",
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "exponent_not_odd",
     "power_odd_exponent"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "exponent_not_even_positive",
     "power_even_exponent"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "power_even_requires_nonnegative",
     "power_even_exponent"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, "reciprocal_sign_premise_missing",
     "reciprocal_transform"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, "abs_pattern_expected",
     "absolute_value_expansion"},

    // --- numeric/roots: Lote 0 do plano §5.0 (docs/analise_complex_como_valor; lotes 0–2 autorizados) -
    // find_root com StartPoint NÃO-racional: a im NÃO pode ser descartada em silêncio (comportamento
    // medido antes desta linha); a recusa é nomeada até o Newton em Q(i) existir (Lote P2b).
    {FailureFamily::Numeric, FailureKind::InvalidArgument, "find_root_start_not_rational",
     "find_root"},
    // find_root_bracketed sem troca de sinal nas bordas: o intervalo é válido
    // e f tem o mesmo sinal nas pontas — ausência de raiz bracketada é fato
    // do problema (antes: InvalidArgument, que dizia "entrada inválida").
    {FailureFamily::Numeric, FailureKind::NotSupported, "no_sign_change_in_bracket",
     "find_root_bracketed"},

    // --- numeric/roots: Lote 2 (P1-b) do plano §5.0 — causa tipada da incompletude de n_roots -
    // Varreduras completaram dentro do orçamento mas restou massa: o par conjugado remanescente
    // tem partes fora do reticulado Q(i) (não-gaussiano-racional); a ausência diz POR QUÊ.
    {FailureFamily::Numeric, FailureKind::NotSupported, "non_gaussian_root_pair",
     "n_roots"},

    // --- calculus/vector_ops: SPRINT-1 N1/N2/N10 (docs/design/api_propostas_calculo.md) --------
    // Literais bornidos pelo modulo vector_ops.hpp/.cpp (gradiente/jacobiana/hessiana,
    // divergence/curl/scalar_curl_2d, classify_critical_point). Append-only no fim das linhas
    // calculus: renumerar migraria consumidores dos literais publicados (DEC-35).
    //   * InvalidArgument: entrada estruturalmente fora do dominio da operacao (campo nao é
    //     List/escalar coberto, vars vazias, curl fora de 3 dims, campo != vars) — mesmo par
    //     family×kind precedentado por 'derivative_chain_undetermined' (a trava [OAD-103] sobre
    //     Calculus/NotSupported PERMANECE INTACTA: ausencia de componente segue canal tipado);
    //   * None + 'hessian_symmetry_unchecked': marcador estrutural de ReportedUnverified —
    //     parada legitima nao é erro (precedente fixed_point_structural_cycle).
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "vector_field_not_a_list",
     "gradient, jacobian, divergence, curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "vector_ops_empty_vars",
     "gradient, jacobian, hessian, divergence, curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "curl_needs_3_vars", "curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "vector_field_length_mismatch",
     "divergence"},
    {FailureFamily::Calculus, FailureKind::None, "hessian_symmetry_unchecked", "hessian"},
    // [ONDA-1/LIB item3] ordem do DiffVar fora do domínio das portas multivariadas: negativa/
    // fracionária/simbólica/nula/fora-do-intervalo (zero permanece identidade legítima ∂⁰f=f).
    // Antes: negative LANÇAVA domain_error e fracionária sumia em ausência silenciosa (medido
    // evidence/onda1_red_measure.txt); agora recusa NOMEADA antes da derivação. Consumidores da borda
    // REPL (gate diff(x,x,x)) podem fiar este literal verbatim — ponto único da norma.
    // OAD-103 INTACTA: par Calculus×NotSupported continua com zero literais; o motivo tipado
    // estrutural de componentes bloqueados (ComponentBlockCause + *_name) viaja por enum de
    // diagnóstico, nunca por linha desta tabela.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "diff_order_not_positive_int",
     "gradient/jacobian/hessian/divergence/curl (DiffVar.order); gate REPL diff (borda ui)"},

    // --- algebra/[D-06] factor_list_report + SquareFreeResult::reason (append-only no fim) ----
    // factor_list_report reusa os literais canonicos InvalidArgument "outside_polynomial_domain"
    // e ResourceLimit "scan_interrupted_by_budget"/abort_reason de factor_report (sem alias novo);
    // so o zero nasce aqui: a lista vazia nao representa o polinomio zero (produto vazio == 1),
    // logo e recusa nomeada em vez de sucesso-vazio. SquareFreeResult preserva failure =
    // NotSupported em TODAS as recusas (pins existentes); os literais abaixo, todos
    // NotSupported, distinguem o sitio de cada early-return de square_free_decomposition.
    {FailureFamily::Algebra, FailureKind::InvalidArgument, "zero_polynomial_has_no_factors",
     "factor_list_report"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_non_atomic_variable",
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_outside_polynomial_domain",
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_degree_below_one",
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_deflation_failed",
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_render_failed",
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, "square_free_scalar_quotient_failed",
     "square_free_decomposition"},

    // --- calculus/vector_ops: L-COV fatia contida (N9a |det J| 2-var, integral de linha, Green 2D) ---
    // Append-only no fim da tabela: InvalidArgument = entrada estrutural fora do dominio
    // (substituicao/curva/campo com aridade != 2, vars != 2, ordem != 1, variavel/limite nulo);
    // singular = det J PROVADO zero (Phi degenerada, recusada nomeada, nunca |det|=0 silencioso).
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "change_of_variables_needs_two_components",
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "change_of_variables_needs_two_vars",
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "change_of_variables_needs_first_order_vars",
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "change_of_variables_singular_jacobian",
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "line_integral_needs_two_components",
     "line_integral, green_theorem_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "line_integral_variable_null",
     "line_integral"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "green_theorem_bound_null",
     "green_theorem_2d"},
    // --- calculus/vector_ops: L-COV residual (Stokes no disco, Gauss no cubo, Lagrange) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_disk_radius_not_positive",
     "stokes_theorem_disk"},
    // Recusas NotSupported destas faces (jacobiano polar inesperado; gradiente/restricao
    // fora da fatia afim/quadratica; sistema nao-unico; verificacao falha) seguem o
    // canal TIPADO Calculus (reason=nullptr) — OAD-103: zero literais em NotSupported.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_cube_variable_null",
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_cube_bound_null",
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_cube_needs_three_components",
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_needs_two_vars",
     "lagrange_multiplier"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_constraint_value_not_rational",
     "lagrange_multiplier"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_n_needs_vars",
     "lagrange_multiplier_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_n_constraint_value_not_rational",
     "lagrange_multiplier_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_quad_needs_two_vars",
     "lagrange_multiplier_quad"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_quad_constraint_value_not_rational",
     "lagrange_multiplier_quad"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_cubic_needs_two_vars",
     "lagrange_multiplier_cubic"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_cubic_constraint_value_not_rational",
     "lagrange_multiplier_cubic"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_multi_needs_constraints",
     "lagrange_multiplier_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_multi_constraint_value_not_rational",
     "lagrange_multiplier_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_kkt_inequality_needs_vars",
     "lagrange_kkt_inequality"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_kkt_inequality_constraint_value_not_rational",
     "lagrange_kkt_inequality"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_kkt_inequalities_needs_vars",
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_kkt_inequalities_needs_constraints",
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_kkt_inequalities_constraint_value_not_rational",
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_graph_variable_null",
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_graph_bound_null",
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_graph_needs_three_components",
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_offset_variable_null",
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_offset_center_not_rational",
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_offset_radius_not_positive",
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_offset_needs_three_components",
     "gauss_theorem_ellipsoid_offset"},
    // --- calculus/vector_ops: L-COV residual (Gauss na esfera, Stokes no triangulo, Newton) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_sphere_variable_null",
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_sphere_radius_not_positive",
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_sphere_needs_three_components",
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_triangle_variable_null",
     "stokes_theorem_triangle"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_triangle_needs_three_components",
     "stokes_theorem_triangle"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_needs_two_vars",
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_constraint_value_not_rational",
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_initial_point_not_rational",
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_variable_null",
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_radius_not_positive",
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_ellipsoid_needs_three_components",
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_hemisphere_variable_null",
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_hemisphere_radius_not_positive",
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_hemisphere_needs_three_components",
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_n_needs_vars",
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_n_constraint_value_not_rational",
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_n_initial_point_not_rational",
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_multi_needs_vars",
     "lagrange_multiplier_newton_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_multi_constraint_value_not_rational",
     "lagrange_multiplier_newton_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "lagrange_multiplier_newton_multi_initial_point_not_rational",
     "lagrange_multiplier_newton_multi"},
    // --- calculus/vector_ops: L-COV residual (integrate_iterated_with_change_of_variables) ---
    // InvalidArgument = variaveis nulas/repetidas ou faixas que nao sao exatamente
    // as 2 variaveis de cada sistema de coordenadas; |det J| nao decidido / integracao
    // nao fechada seguem o canal TIPADO NotSupported (reason=nullptr, OAD-103).
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "integrate_iterated_with_change_of_variables_variable_null",
     "integrate_iterated_with_change_of_variables"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "integrate_iterated_with_change_of_variables_needs_two_ranges",
     "integrate_iterated_with_change_of_variables"},
    // --- calculus/vector_ops: L-COV residual (Gauss num paraboloides) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_paraboloid_variable_null",
     "gauss_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_paraboloid_radius_not_positive",
     "gauss_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "gauss_theorem_paraboloid_needs_three_components",
     "gauss_theorem_paraboloid"},
    // --- calculus/vector_ops: L-COV residual (Stokes num paraboloides) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_paraboloid_variable_null",
     "stokes_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_paraboloid_radius_not_positive",
     "stokes_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, "stokes_theorem_paraboloid_needs_three_components",
     "stokes_theorem_paraboloid"},
    // --- numeric/optimize: [C-G01] veredito KKT TIPADO, sem literal (append-only no fim) -----
    // KktVerdict (Unique/NonUnique/Inconsistent) + kkt_verdict_name() viajam em
    // OptimizationResult::kkt com status Converged — não é recusa via `reason`, logo
    // reason == nullptr, como solver/calculus (regra 4 do topo). NonUnique/Inconsistent
    // publicam o ponto com determined/multiplicadores disciplinados em KktCertificate.
    {FailureFamily::Numeric, FailureKind::None, nullptr,
     "find_minimum, n_minimize: KktVerdict (Unique/NonUnique/Inconsistent) + "
     "kkt_verdict_name() — canal tipado do certificado KKT, sem literal em reason"},
};

/**
 * @details Retorna o nome diagnóstico de uma família de falha.
 * @param family Família consultada.
 * @return Literal ASCII; "?" para valor fora de faixa.
 */
SYMMATH_API const char* failure_family_name(FailureFamily family);

/**
 * @details Busca um literal canônico em todas as famílias.
 * @param reason Literal procurado.
 * @return Entrada correspondente; nullptr quando não está na norma.
 */
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(const char* reason);

/**
 * @details Busca tipada por (familia, FailureKind) - a chave que os produtores
 * realmente emitem (E-02). Como varias linhas compartilham o mesmo par
 * (familia, kind), devolve a PRIMEIRA linha casada (mesma disciplina first-match
 * da busca por literal); use a sobrecarga com `reason` para chave exata.
 * @param family Familia dona do motivo.
 * @param kind Especie de falha.
 * @return Primeira entrada com o par (family, kind); nullptr quando nao ha linha.
 */
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind);

/**
 * @details Busca tipada exata por (familia, FailureKind, literal canonico).
 * @param family Familia dona do motivo.
 * @param kind Especie de falha.
 * @param reason Literal canonico procurado (nullptr casa apenas linhas de canal tipado).
 * @return Entrada com os tres campos exatos; nullptr quando nao esta na norma.
 */
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind,
                                                             const char* reason);

/**
 * @details Formata a matriz inteira como texto humano, uma linha por entrada.
 * @return Texto com cabeçalho e linhas por entrada.
 */
SYMMATH_API std::string failure_matrix_as_text();

/**
 * @details Itera somente leitura sobre a matriz chamando o callback por entrada.
 * @param emit Callback por entrada.
 * @return Quantidade emitida.
 */
template <class Emit>
inline std::size_t for_each_failure_matrix_entry(Emit emit) {
  std::size_t emitted = 0;
  for (const FailureMatrixEntry& entry : kFailureMatrix) {
    emit(entry);
    ++emitted;
  }
  return emitted;
}

/**
 * @details Conta as entradas da matriz.
 * @return Número de entradas de kFailureMatrix.
 */
inline constexpr std::size_t failure_matrix_entry_count() { return sizeof(kFailureMatrix) / sizeof(kFailureMatrix[0]); }

}  // namespace symmath