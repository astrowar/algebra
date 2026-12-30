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
#include "symmath/core/failure_detail.hpp"
#include "symmath/core/failure_enums.hpp"

namespace symmath {

// FailureFamily vive em failure_enums.hpp (header folha) — FailureDetail o
// carrega estruturalmente; a matriz apenas o referencia.

/// Uma linha da matriz: quem emite, com qual FailureKind, com qual literal canônico.
struct FailureMatrixEntry {
  FailureFamily family = FailureFamily::Algebra;
  FailureKind kind = FailureKind::None;
  /// Literal canônico do canal `reason` (ASCII snake_case). `nullptr` => a família usa canal
  /// TIPADO (enum + `*_name()`), ou seja: NÃO existe literal a normatizar ali.
  FailureDetail reason = FailureDetail::None;
  /// Faces públicas que publicam este motivo (separadas por ", "). Texto de diagnostico,
  /// não é chave de comparação — a chave normativa é (`family`, `reason`).
  const char* producer = nullptr;
};

/// TABULA FIEL AO CÓDIGO (varredura de src/** na data da missão; ver regra 6 do bloco de topo).
// inline (nao constexpr): as FailureDetail sao `static const` inline — tabela de
// runtime; `for_each_failure_matrix_entry` itera em runtime, nao em template.
inline const FailureMatrixEntry kFailureMatrix[] = {
    // --- algebra/factor_report (ef::factorize -> abort classes SHC-195/SHC-196) -------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::OutsidePolynomialDomain,
     "factor_report, collect_report, polynomial_gcd_report, trig_factor_report, "
     "rational_reduce_report (cotas da onda 1 são domínio declarado)"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::ScanInterruptedByBudget,
     "factor_report, trig_factor_report, rational_reduce_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::DivisorEnumerationOverBudget,
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::RootCandidateCapExceeded,
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::TotalScanWorkOverBudget,
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::CoefficientOutsideLongLong,
     "factor_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::DegreeCeilingExceeded,
     "factor_report"},

    // --- algebra/collect_report (CollectResult::hard_failure, COR-02) -----------------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::NonAtomicVariable, "collect_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::CollectRenderFailed,
     "collect_report"},

    // --- algebra/apart_report|together_report|cancel_report (DES-12 §2.1 via Tagged) --------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::NotRationalizable,
     "apart_report, together_report, cancel_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::NoUniqueSymbol, "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::VariableAbsentFromDenominator,
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::NumeratorNotUnivariate,
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::DenominatorBaseNotMatched,
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::PoleShapeUnsupported,
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::PolesNotDistinct, "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::DegreeOutOfRange, "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::PolyDivisionFailed, "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::PartialFractionsFailed,
     "apart_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::RebuildFailed,
     "together_report, cancel_report, rational_reduce_report (certificado de igualdade)"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::ReduceFailed, "cancel_report"},

    // --- algebra/simplify_report|full_simplify_report (COR-02 truncamento) ------------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::NullExpression,
     "simplify_report, full_simplify_report, expand_report, expand_all_report, "
     "rational_reduce_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::ParityConflictEvenOdd,
     "simplify_report, full_simplify_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::CandidateSearchTruncated,
     "simplify_report, full_simplify_report"},

    // --- algebra/polynomial_gcd_report ([B4]: ausência hoje muda passa a NOMEAR o sitio) ----------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::GcdNoSharedAtom,
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::GcdEuclidOverBudget,
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::GcdParametricSplitFailed,
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::GcdRenderFailed,
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::ResourceLimit, FailureDetail::GcdParametricRenderFailed,
     "polynomial_gcd_report"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::GcdUnitNotPublished,
     "polynomial_gcd_report"},

    // --- algebra/trig_factor_report ([B4]: familia trig tem UMA recusa real nomeavel) --------------
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::OutsideTrigFamily,
     "trig_factor_report"},

    // --- engine: rotas iterativas (CompositionOutcome::reason, BUG-11/BUG-11b) --------------
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::FixedPointFunctorReturnsAbsence,
     "fixed_point_report"},
    // Ciclo estrutural: `converged=false` publica a parada, mas a casa manteve `failure=None`
    // (não é invalidade nem orçamento) — linha registrada COMO O CÓDIGO FAZ hoje.
    {FailureFamily::Engine, FailureKind::None, FailureDetail::FixedPointStructuralCycle,
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, FailureDetail::FixedPointNodeCeilingExceeded,
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, FailureDetail::FixedPointIterationCeilingExceeded,
     "fixed_point_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, FailureDetail::NestWhilePredicateHoldsAtIterationLimit, "nest_while_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::ComposeEmptyStepList,
     "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::ComposeNullFunctor, "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::ComposeStepReturnsAbsence,
     "compose_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::NestListNegativeTimes,
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, FailureDetail::NestListIterationCeilingExceeded,
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::NestListNullFunctor,
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::NestListFunctorReturnsAbsence,
     "nest_list_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::FoldLeftNullInitial,
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::FoldLeftNullOperation,
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::ResourceLimit, FailureDetail::FoldLeftIterationCeilingExceeded,
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::FoldLeftNullElement,
     "fold_left_report"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::FoldLeftOperationReturnsAbsence,
     "fold_left_report"},

    // --- engine: faces try_* (validacao-sem-trap; FrontierReport opcional) ------------------
    // [DEC-FUT-03] "select_null_expression" atende AS DUAS faces de select (predicado tipado E
    // padrao estrutural): `Pattern` é tipo-valor sem estado nulo, logo NAO nasceu um motivo
    // "pattern nulo" — reuso deliberado do literal canonico, nao alias redundante (ver MIGRATION.md).
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::SelectNullExpression,
     "try_select_subexpressions"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapThreadOperandNotAList,
     "try_map_thread"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapThreadListsLengthMismatch,
     "try_map_thread"},

    // --- engine: Map por ELEMENTOS de List + Apply troca-de-cabeca (missao map/apply) ---------
    // Literais bornidos pelo oráculo Mathematica 12.3 (evidence/map_apply_probe.wl M1/M3/M7):
    // Map[f,{a,b,c}]={f[a],f[b],f[c]} exige porta nomeada para alvo fora de List; a ausencia
    // nunca se disfarca de sucesso (ausencia ≠ palpite). "map_term_operand_not_a_list" NÃO foi
    // criado: map_term delega ao mesmo literal do mapa puro (precedente DEC-FUT-03: sem alias
    // redundante no vocabulário publicado).
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapListNullFunctor,
     "try_map_list"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapListOperandNotAList,
     "try_map_list, map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapListElementReturnsAbsence,
     "try_map_list, map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::MapTermNullFunctionTerm,
     "map_term"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::ApplyFnNullTerm,
     "try_apply_fn"},
    {FailureFamily::Engine, FailureKind::InvalidArgument, FailureDetail::ApplyFnTargetNotAList,
     "try_apply_fn"},

    // --- linalg: leitura LEGADA de List-aninhada sem tag ([BUG-07] sub-item 1) --------------
    {FailureFamily::Linalg, FailureKind::InvalidArgument, FailureDetail::MatrixTagPayloadMalformed,
     "try_matrix_report"},
    {FailureFamily::Linalg, FailureKind::InvalidArgument, FailureDetail::ListWithoutMatrixOriginTag,
     "try_matrix_report"},
    {FailureFamily::Linalg, FailureKind::InvalidArgument, FailureDetail::ExpressionNotAList,
     "try_matrix_report"},

    // --- numeric/ode_advanced: gates de ENTRADA bem-formada ---------------------------------
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::EmptyEventList,
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::NullCondition, "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::DirectionOutOfRange,
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::SystemWithoutUnknowns,
     "locate_ode_events, bvp_shooting, stiffness_diagnosis, ode_jacobian"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::SystemWithoutVariable,
     "locate_ode_events, bvp_shooting, stiffness_diagnosis, ode_jacobian"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::NonRationalIntervalBounds,
     "locate_ode_events, bvp_shooting, stiffness_diagnosis"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::MissingBoundaryConditions,
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::ComponentOutOfRange,
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::NullBoundaryValue, "bvp_shooting"},

    // --- numeric/ode_advanced: capacidade ausente, nomeada (NotProven, E-02/E-05) -----------
    // Motivos tipados como OdeAdvancedRefusal (ode_advanced_refusal_name); kind NotProven
    // desde a migração E-05 — capacidade ausente não é NotSupported nem InvalidArgument.
    {FailureFamily::Numeric, FailureKind::NotProven, FailureDetail::NoEventDetectionHook,
     "locate_ode_events"},
    {FailureFamily::Numeric, FailureKind::NotProven, FailureDetail::BvpBackendNotImplemented,
     "bvp_shooting"},
    {FailureFamily::Numeric, FailureKind::NotProven, FailureDetail::StiffnessMeasureNotImplemented,
     "stiffness_diagnosis"},
    {FailureFamily::Numeric, FailureKind::NotProven, FailureDetail::StateBackSubstitutionNotImplemented,
     "ode_jacobian"},

    // --- solver: CANAL TIPADO, sem literal (regra 4). Linhas de norma, nao de motivo. -------
    {FailureFamily::Solver, FailureKind::None, FailureDetail::None,
     "solve/solve_values_report: SolutionSet::failure + SolveProvenance::conditions"},
    {FailureFamily::Solver, FailureKind::InvalidArgument, FailureDetail::None,
     "solve/solve_values_report: ProjectionStatus + FailureKind (sem literal); causa nomeada por "
     "SolveRefusal::solve_refusal_name() [SPRINT-0]"},
    {FailureFamily::Solver, FailureKind::NotSupported, FailureDetail::None,
     "solve/solve_values_report: ProjectionStatus::NotSupported + SolveStatus; causa nomeada por "
     "SolveRefusal (relation_not_an_equation / nonlinear_system_out_of_slice / "
     "exp_trig_no_closed_form) [SPRINT-0]"},
    {FailureFamily::Solver, FailureKind::ResourceLimit, FailureDetail::None,
     "solve/solve_values_report: teto de busca reportado por FailureKind"},

    // --- calculus: CANAL TIPADO, sem literal (enums + *_status_name) ------------------------
    {FailureFamily::Calculus, FailureKind::None, FailureDetail::None,
     "integrate/limit/series/vector_ops: IntegrationStatus/LimitStatus/SeriesSumStatus + *_name(); "
     "IntegrationRefusal tipado incl. iter_range_inverted em faixas iteradas [SPRINT-0]; "
     "vector_ops: HessianCertainty/CriticalPointClass + hessian_certainty_name()/"
     "critical_point_class_name()"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::None,
     "differentiate: DerivativeVector::blocked_at + FailureKind; integrate: ranges vazios"},
    {FailureFamily::Calculus, FailureKind::NotSupported, FailureDetail::None,
     "integrate: Unevaluated honesto; series: RefusedDivergent/RefusedOutOfFamily; integrate: named "
     "refusal on pole placement, budget exhaustion, PV beyond rational-Q coverage "
     "[SHC-248][DEC-FUT-01][OAD-103][OAD-104]; vector_ops: componente de gradiente/jacobiana/"
     "hessiana/divergence/curl fora das regras formais de derivacao bloqueia o canal por kind "
     "(contrato DerivativeVectorResult) sem literal novo — pin OAD-103 mantido"},
    {FailureFamily::Calculus, FailureKind::ResourceLimit, FailureDetail::None,
     "series/truncate_to_order: corte por ordem orcada reportado por FailureKind"},
    // --- calculus/[DIFF-OP] ausência nomeada do átomo Derivative (canal ADITIVO -------------
    // differentiate_with_reason: átomos Derivative cuja dependência é indeterminável não viram
    // mais ausência SILENCIOSA — o literal abaixo é o motivo canônico (espelho da decisão em
    // diff_detail: forma só-de-ordens sem FunctionOf(raiz,var) declarado, par wrt outra variável,
    // ordens não-inteiras). KIND InvalidArgument (não NotSupported): a entrada CHEGOU sem a
    // informação que a operação exige (dependência declarada) — fora-do-domínio, não capacidade
    // faltante; a trava [OAD-103] (calculus/NotSupported permanece canal tipado com zero
    // literais) PERMANECE INTACTA — esta linha não toca aquele par family×kind.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::DerivativeChainUndetermined,
     "differentiate_with_reason, gates REPL (differentiate_absent enriquecido na ponte ui)"},
    // [C-G02] decide_integral_elementarity NÃO entra aqui: seus motivos
    // (non_elementary_*, not_in_non_elementary_class) são diagnósticos de
    // veredito, não recusas — a trava OAD-103 mantém Calculus×NotSupported
    // como canal tipado com zero literais.

    // --- inequalities: verificação por instanciação + regras (§13/spec do dono) ------------
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::RelationExpected,
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::BindingIncomplete,
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::OrderingNotDecidable,
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::StrictSignNotProved,
     "decide_strict_inequality"},
    // --- inequalities camada 2 (L-INEQ): partição por pontos críticos ---
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerNonRational,
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerNonUnivariate,
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerCriticalPointsIncomplete, "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerCriticalRootNotVerified,
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerIsolationIncomplete,
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::IntervalLayerSampleNotDecidable,
     "decide_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::NonStrictSignNotProved,
     "decide_non_strict_inequality"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::NonStrictIntervalCriticalNotClassified,
     "decide_non_strict_inequality_by_intervals"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeNoTrigTerm,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeNonUnivariate,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeUnsupportedFunction,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeArgumentNotAffine,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeTermNotSupported,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePeriodTooLarge,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticeCellNotDecided,
     "decide_strict_inequality_by_pi_lattice"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePolyArgumentNotPolynomial,
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePolyMixedArguments,
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePolyPartitionIncomplete,
     "decide_strict_inequality_by_pi_lattice_poly"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePolyMixedPartitionIncomplete,
     "decide_strict_inequality_by_pi_lattice_poly_mixed"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::TrigLatticePolyMixedTooManyArguments,
     "decide_strict_inequality_by_pi_lattice_poly_mixed"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::MultiInequalityNonStrictAtom,
     "decide_strict_inequality_system"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::MultiInequalityAtomNotProved,
     "decide_strict_inequality_system"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::ComparisonWithinMachineTolerance,
     "verify_relation, verify_constraint"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::ConstraintInvalid,
     "transitive_chain, add_both_sides, multiply_both_sides, divide_both_sides, "
     "combine_additive, combine_multiplicative"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::MiddleTermMismatch,
     "transitive_chain"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::ChainDirectionConflict,
     "transitive_chain"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::AddendAbsent, "add_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::MultiplierAbsent,
     "multiply_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::ZeroMultiplierCollapse,
     "multiply_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::MultiplierSignUnknown,
     "multiply_both_sides, normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::DivisorAbsent,
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::ZeroDivisor,
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::DivisorSignUnknown,
     "divide_both_sides"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::OrientationMismatch,
     "combine_additive, combine_multiplicative"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::SignPremiseMissing,
     "combine_multiplicative"},

    // --- inequalities fase 2: normalização afim, potenciação/recíproco, valor absoluto --------
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::VariableNotPresent,
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::NonAffineInVariable,
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::CoefficientVanishes,
     "normalize_linear"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::ExponentNotOdd,
     "power_odd_exponent"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::ExponentNotEvenPositive,
     "power_even_exponent"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::PowerEvenRequiresNonnegative,
     "power_even_exponent"},
    {FailureFamily::Inequalities, FailureKind::NotSupported, FailureDetail::ReciprocalSignPremiseMissing,
     "reciprocal_transform"},
    {FailureFamily::Inequalities, FailureKind::InvalidArgument, FailureDetail::AbsPatternExpected,
     "absolute_value_expansion"},

    // --- numeric/roots: Lote 0 do plano §5.0 (docs/analise_complex_como_valor; lotes 0–2 autorizados) -
    // find_root com StartPoint NÃO-racional: a im NÃO pode ser descartada em silêncio (comportamento
    // medido antes desta linha); a recusa é nomeada até o Newton em Q(i) existir (Lote P2b).
    {FailureFamily::Numeric, FailureKind::InvalidArgument, FailureDetail::FindRootStartNotRational,
     "find_root"},
    // find_root_bracketed sem troca de sinal nas bordas: o intervalo é válido
    // e f tem o mesmo sinal nas pontas — ausência de raiz bracketada é fato
    // do problema (antes: InvalidArgument, que dizia "entrada inválida").
    {FailureFamily::Numeric, FailureKind::NotSupported, FailureDetail::NoSignChangeInBracket,
     "find_root_bracketed"},

    // --- numeric/roots: Lote 2 (P1-b) do plano §5.0 — causa tipada da incompletude de n_roots -
    // Varreduras completaram dentro do orçamento mas restou massa: o par conjugado remanescente
    // tem partes fora do reticulado Q(i) (não-gaussiano-racional); a ausência diz POR QUÊ.
    {FailureFamily::Numeric, FailureKind::NotSupported, FailureDetail::NonGaussianRootPair,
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
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::VectorFieldNotAList,
     "gradient, jacobian, divergence, curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::VectorOpsEmptyVars,
     "gradient, jacobian, hessian, divergence, curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::CurlNeeds3Vars, "curl"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::VectorFieldLengthMismatch,
     "divergence"},
    {FailureFamily::Calculus, FailureKind::None, FailureDetail::HessianSymmetryUnchecked, "hessian"},
    // [ONDA-1/LIB item3] ordem do DiffVar fora do domínio das portas multivariadas: negativa/
    // fracionária/simbólica/nula/fora-do-intervalo (zero permanece identidade legítima ∂⁰f=f).
    // Antes: negative LANÇAVA domain_error e fracionária sumia em ausência silenciosa (medido
    // evidence/onda1_red_measure.txt); agora recusa NOMEADA antes da derivação. Consumidores da borda
    // REPL (gate diff(x,x,x)) podem fiar este literal verbatim — ponto único da norma.
    // OAD-103 INTACTA: par Calculus×NotSupported continua com zero literais; o motivo tipado
    // estrutural de componentes bloqueados (ComponentBlockCause + *_name) viaja por enum de
    // diagnóstico, nunca por linha desta tabela.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::DiffOrderNotPositiveInt,
     "gradient/jacobian/hessian/divergence/curl (DiffVar.order); gate REPL diff (borda ui)"},

    // --- algebra/[D-06] factor_list_report + SquareFreeResult::reason (append-only no fim) ----
    // factor_list_report reusa os literais canonicos InvalidArgument "outside_polynomial_domain"
    // e ResourceLimit "scan_interrupted_by_budget"/abort_reason de factor_report (sem alias novo);
    // so o zero nasce aqui: a lista vazia nao representa o polinomio zero (produto vazio == 1),
    // logo e recusa nomeada em vez de sucesso-vazio. SquareFreeResult preserva failure =
    // NotSupported em TODAS as recusas (pins existentes); os literais abaixo, todos
    // NotSupported, distinguem o sitio de cada early-return de square_free_decomposition.
    {FailureFamily::Algebra, FailureKind::InvalidArgument, FailureDetail::ZeroPolynomialHasNoFactors,
     "factor_list_report"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeNonAtomicVariable,
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeOutsidePolynomialDomain,
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeDegreeBelowOne,
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeDeflationFailed,
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeRenderFailed,
     "square_free_decomposition"},
    {FailureFamily::Algebra, FailureKind::NotSupported, FailureDetail::SquareFreeScalarQuotientFailed,
     "square_free_decomposition"},

    // --- calculus/vector_ops: L-COV fatia contida (N9a |det J| 2-var, integral de linha, Green 2D) ---
    // Append-only no fim da tabela: InvalidArgument = entrada estrutural fora do dominio
    // (substituicao/curva/campo com aridade != 2, vars != 2, ordem != 1, variavel/limite nulo);
    // singular = det J PROVADO zero (Phi degenerada, recusada nomeada, nunca |det|=0 silencioso).
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::ChangeOfVariablesNeedsTwoComponents,
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::ChangeOfVariablesNeedsTwoVars,
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::ChangeOfVariablesNeedsFirstOrderVars,
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::ChangeOfVariablesSingularJacobian,
     "change_of_variables_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LineIntegralNeedsTwoComponents,
     "line_integral, green_theorem_2d"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LineIntegralVariableNull,
     "line_integral"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GreenTheoremBoundNull,
     "green_theorem_2d"},
    // --- calculus/vector_ops: L-COV residual (Stokes no disco, Gauss no cubo, Lagrange) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremDiskRadiusNotPositive,
     "stokes_theorem_disk"},
    // Recusas NotSupported destas faces (jacobiano polar inesperado; gradiente/restricao
    // fora da fatia afim/quadratica; sistema nao-unico; verificacao falha) seguem o
    // canal TIPADO Calculus (reason=nullptr) — OAD-103: zero literais em NotSupported.
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremCubeVariableNull,
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremCubeBoundNull,
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremCubeNeedsThreeComponents,
     "gauss_theorem_cube"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNeedsTwoVars,
     "lagrange_multiplier"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierConstraintValueNotRational,
     "lagrange_multiplier"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNNeedsVars,
     "lagrange_multiplier_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNConstraintValueNotRational,
     "lagrange_multiplier_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierQuadNeedsTwoVars,
     "lagrange_multiplier_quad"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierQuadConstraintValueNotRational,
     "lagrange_multiplier_quad"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierCubicNeedsTwoVars,
     "lagrange_multiplier_cubic"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierCubicConstraintValueNotRational,
     "lagrange_multiplier_cubic"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierMultiNeedsConstraints,
     "lagrange_multiplier_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierMultiConstraintValueNotRational,
     "lagrange_multiplier_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeKktInequalityNeedsVars,
     "lagrange_kkt_inequality"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeKktInequalityConstraintValueNotRational,
     "lagrange_kkt_inequality"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeKktInequalitiesNeedsVars,
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeKktInequalitiesNeedsConstraints,
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeKktInequalitiesConstraintValueNotRational,
     "lagrange_kkt_inequalities"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremGraphVariableNull,
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremGraphBoundNull,
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremGraphNeedsThreeComponents,
     "stokes_theorem_graph"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidOffsetVariableNull,
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidOffsetCenterNotRational,
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidOffsetRadiusNotPositive,
     "gauss_theorem_ellipsoid_offset"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidOffsetNeedsThreeComponents,
     "gauss_theorem_ellipsoid_offset"},
    // --- calculus/vector_ops: L-COV residual (Gauss na esfera, Stokes no triangulo, Newton) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremSphereVariableNull,
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremSphereRadiusNotPositive,
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremSphereNeedsThreeComponents,
     "gauss_theorem_sphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremTriangleVariableNull,
     "stokes_theorem_triangle"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremTriangleNeedsThreeComponents,
     "stokes_theorem_triangle"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonNeedsTwoVars,
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonConstraintValueNotRational,
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonInitialPointNotRational,
     "lagrange_multiplier_newton"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidVariableNull,
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidRadiusNotPositive,
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremEllipsoidNeedsThreeComponents,
     "gauss_theorem_ellipsoid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremHemisphereVariableNull,
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremHemisphereRadiusNotPositive,
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremHemisphereNeedsThreeComponents,
     "stokes_theorem_hemisphere"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonNNeedsVars,
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonNConstraintValueNotRational,
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonNInitialPointNotRational,
     "lagrange_multiplier_newton_n"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonMultiNeedsVars,
     "lagrange_multiplier_newton_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonMultiConstraintValueNotRational,
     "lagrange_multiplier_newton_multi"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::LagrangeMultiplierNewtonMultiInitialPointNotRational,
     "lagrange_multiplier_newton_multi"},
    // --- calculus/vector_ops: L-COV residual (integrate_iterated_with_change_of_variables) ---
    // InvalidArgument = variaveis nulas/repetidas ou faixas que nao sao exatamente
    // as 2 variaveis de cada sistema de coordenadas; |det J| nao decidido / integracao
    // nao fechada seguem o canal TIPADO NotSupported (reason=nullptr, OAD-103).
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::IntegrateIteratedWithChangeOfVariablesVariableNull,
     "integrate_iterated_with_change_of_variables"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::IntegrateIteratedWithChangeOfVariablesNeedsTwoRanges,
     "integrate_iterated_with_change_of_variables"},
    // --- calculus/vector_ops: L-COV residual (Gauss num paraboloides) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremParaboloidVariableNull,
     "gauss_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremParaboloidRadiusNotPositive,
     "gauss_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::GaussTheoremParaboloidNeedsThreeComponents,
     "gauss_theorem_paraboloid"},
    // --- calculus/vector_ops: L-COV residual (Stokes num paraboloides) ---
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremParaboloidVariableNull,
     "stokes_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremParaboloidRadiusNotPositive,
     "stokes_theorem_paraboloid"},
    {FailureFamily::Calculus, FailureKind::InvalidArgument, FailureDetail::StokesTheoremParaboloidNeedsThreeComponents,
     "stokes_theorem_paraboloid"},
    // --- numeric/optimize: [C-G01] veredito KKT TIPADO, sem literal (append-only no fim) -----
    // KktVerdict (Unique/NonUnique/Inconsistent) + kkt_verdict_name() viajam em
    // OptimizationResult::kkt com status Converged — não é recusa via `reason`, logo
    // reason == nullptr, como solver/calculus (regra 4 do topo). NonUnique/Inconsistent
    // publicam o ponto com determined/multiplicadores disciplinados em KktCertificate.
    {FailureFamily::Numeric, FailureKind::None, FailureDetail::None,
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
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(FailureDetail reason);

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
 * @param reason Motivo procurado (FailureDetail::None casa apenas linhas de canal tipado).
 * @return Entrada com os tres campos exatos; nullptr quando nao esta na norma.
 */
SYMMATH_API const FailureMatrixEntry* failure_matrix_lookup(FailureFamily family, FailureKind kind,
                                                             FailureDetail reason);

/**
 * @details Formata a matriz inteira como texto humano (dump de diagnóstico).
 * @note Vive em `symmath_localize` (include/symmath/localize/names.hpp): formatar
 * FailureDetail como texto é conversão enum->texto, fora do núcleo (DEC-35).
 * @return Texto com cabeçalho e linhas por entrada.
 */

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