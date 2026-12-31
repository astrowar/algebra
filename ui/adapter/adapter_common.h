/* adapter_common.h - header interno do adaptador (Fase 3 do refactor do
 * REPL): includes, globais e declaracoes cruzadas entre os modulos
 * adapter_{convert,ineq,expr_ops,dsolve,ops}.cpp. Nao e API publica. */
#ifndef SYMMATH_ADAPTER_COMMON_H
#define SYMMATH_ADAPTER_COMMON_H

#include "sym/engine.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cmath>
#include <optional>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "sym/parser.h"
#include "sym/util.h"
#include "symmath/localize/names.hpp"  // enum->texto (FailureDetail, recusas): camada UI

#include "symmath/algebra/complex.hpp"     /* [AUDIT-a11] complex_conjugate/complex_abs (faces conj/abs_c) */
#include "symmath/algebra/expand.hpp"
#include "symmath/algebra/factor.hpp"
#include "symmath/algebra/parity.hpp"      /* [SPRINT-1/F2] parity via substitute+equivalent */
#include "symmath/algebra/rational.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/continuity.hpp" /* [SPRINT-1/F2] classify_continuity_at sobre limit+laterais */
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/limit.hpp"
#include "symmath/calculus/rational_shape.hpp" /* [SPRINT-2/F2] analyze_rational: assintotas/buracos (S17 cap 11) */
#include "symmath/calculus/series.hpp"
#include "symmath/calculus/vector_ops.hpp"  /* [UI-R1/MULTIVAR] ondas R1: as 8 portas do SPRINT-1 */
#include "symmath/core/constants.hpp"
#include "symmath/core/equivalence.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/format.hpp"
#include "symmath/core/failure.hpp"
#include "symmath/core/rational_value.hpp"  /* [L-EXACT-SQRT] exact_sqrt público (adapter_dsolve) */
#include "symmath/core/symbol.hpp"   /* [REPL-COV] is_symbol (LP senses) */
#include "symmath/engine/patterns.hpp"     /* [PATTERNS-REPL] match/replace_all sobre Pattern */
#include "symmath/engine/composition.hpp"  /* [MAP/APPLY] map_list/try_map_list + recusas nomeadas */
#include "symmath/numeric/roots.hpp"       /* [MISSÃO repl-expand item 2] n_roots/find_root_bracketed */
#include "symmath/numeric/transcendent.hpp" /* [TRANSCENDENTES] passo 3: numv(pi)/numv(e) digitados c/ origem rotulada */
#include "symmath/numeric/sum.hpp"         /* [MISSÃO repl-expand item 2] n_sum/n_product               */
#include "symmath/calculus/sum_product.hpp" /* [SUM-PROD] sum/product simbólicos + fallback do n_sum */
#include "symmath/inequalities/transformations.hpp" /* [DESIG] auto-redução afim no REPL ('2*k+1>0'→'k>-1/2') */
#include "symmath/linalg/matrix.hpp"          /* [SPRINT-1/F1] Vector/ponte lista↔matriz */
#include "symmath/linalg/solve.hpp"        /* [UI-FACEMAT] gap nº7 audit: determinant/inverse (DetResult/InverseResult) */
#include "symmath/linalg/eigen.hpp"         /* [REPL-COV] eigensystem/characteristic_polynomial */
#include "symmath/linalg/linear_programming.hpp" /* [REPL-COV] linear_programming exata */
#include "symmath/numeric/ode.hpp"          /* [REPL-COV] n_ode_solve (ndsolve) */
#include "symmath/linalg/vector_geometry.hpp" /* [SPRINT-1/F1] cross/norm/angle_cos/project_onto */
#include "symmath/numeric/integrate.hpp"   /* [MISSÃO repl-expand item 2] n_integrate                   */
#include "symmath/numeric/optimize.hpp"    /* [MISSÃO repl-expand item 2] find/n_minimize              */
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/root_isolation.hpp" /* [STORM] pontos críticos algébricos isolados nas desigualdades */
#include "symmath/solver/ode_families.hpp"
#include "symmath/solver/recurrence.hpp" /* [SPRINT-2/F3] recurrence: solve_linear_recurrence (D1 cap 6) */
#include "symmath/solver/ode_families.hpp" /* [REPL-COV] ode_series/logistic (power-series + logistic) */
#include "symmath/engine/rules.hpp"        /* [REPL-COV] transform(expr, RuleSet) */
#include "symmath/solver/solve.hpp"
#include "symmath/algebra/polynomial.hpp"      /* [DESIG-REPL/INEQ-FACE] degree(): gate polinomial */
#include "symmath/algebra/groebner.hpp"         /* [GROEBNER-REPL] fallback nao-linear de solve */
#include "symmath/inequalities/analysis.hpp"   /* [L-G2G3] verify_relation p/ relações fechadas */
#include "symmath/inequalities/inequality.hpp" /* [DESIG-REPL/INEQ-FACE] Relation/constraint bridge */
#include "symmath/inequalities/inequality_solve.hpp" /* reduce_inequality_system (conjunções) */

using namespace symmath;

#ifndef LONG_MAX_C
#define LONG_MAX_C LONG_MAX
#endif

#ifndef LONG_MAX_C
#define LONG_MAX_C LONG_MAX
#endif

#define NULL_BOOL() ((bool*)0)

/* Pontes de compatibilidade com a migração NodeIdentity: a lib passou a
 * devolver std::optional; os sítios do adaptador ainda usam a forma bool+out. */
inline bool constraint_from_expression(const symmath::Expression& e,
                                       symmath::InequalityConstraint* out) {
  const auto value = symmath::constraint_from_expression(e);
  if (!value) return false;
  *out = *value;
  return true;
}
inline bool relation_from_expression(const symmath::Expression& e, symmath::Relation* out) {
  const auto value = symmath::relation_from_expression(e);
  if (!value) return false;
  *out = *value;
  return true;
}
/* Or/And de vetor (cond_or/cond_and só tomam initializer_list): dobra binária. */
inline symmath::Expression logical_or_of(const std::vector<symmath::Expression>& pieces) {
  symmath::Expression combined = pieces.front();
  for (std::size_t i = 1; i < pieces.size(); ++i) combined = symmath::cond_or({combined, pieces[i]});
  return combined;
}
inline symmath::Expression logical_and_of(const std::vector<symmath::Expression>& pieces) {
  symmath::Expression combined = pieces.front();
  for (std::size_t i = 1; i < pieces.size(); ++i) combined = symmath::cond_and({combined, pieces[i]});
  return combined;
}

/* structs de trabalho compartilhadas (definidas aqui na Fase 3; antes viviam
 * no meio de symmath_adapter.cpp, fora de qualquer header) */
struct InequalitySolution {
  std::vector<Expression> pieces; /* união disjuntiva: átomo/conjunção por trecho */
  bool empty_proven = false;      /* relação FALSA em toda reta: conjunto vazio PROVADO */
};
/* [P0/ode] DeqClassification migrou para a lib: OdeClassificationResult /
 * classify_ode_equation em symmath/solver/ode_exact.hpp. */
/* globais de estado do adaptador (definidos nos modulos; escopo de processo,
 * como antes da Fase 3 — modelo de processo unico documentado em cada uso) */
extern char g_conv_detail[96];
extern const char* g_conv_detail_ptr;
enum NumFail { NF_NONE = 0, NF_FORMAT, NF_RANGE, NF_DECIMAL_RANGE }; /* NF_DECIMAL_RANGE append-only: literal decimal (ponto/expoente) fora de alcance; NF_RANGE fica so para digitos inteiros puros */
extern NumFail g_num_fail;
enum ConvOutcome { CONV_OK = 0, CONV_OP_REFUSED };
extern ConvOutcome g_conv_outcome;
extern const char* g_conv_qualifier;
extern bool g_derivative_computed_mode;
extern bool g_bare_function_call_mode;
extern const char* g_declared_functions[64];
extern const char* g_declared_vars[64];
extern unsigned g_n_declared_functions;
extern long long g_precision_setting_digits;

bool name_span_eq(const char* a, unsigned la, const char* b);
std::string span_to_string(const sm_parse_ctx& ctx, const sm_node& nd);
bool copy_capped(const std::string& s, char* dst, size_t cap, bool* truncated);
Expression number_from_text(const std::string& t, bool* ok);
bool conv_refuse(const char* qualifier);
bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out);

/* [DECL-FIRST/F2] protótipo: definição na seção das portas de EDO (usa o registro acima). */
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered);

bool declared_function_name(const Expression& e);

/* Normalizacao basica de apresentacao (D/diff): so fold racional/potencia
 * (1/2*2*x -> x*(...)); sem identidades trigometricas nem coleta de potencias. */
Expression normalize_basic(const Expression& e);
sm_status op_declare_fn(const char* const* argv, int argc, sm_result* out);
bool collect_call_args(const sm_parse_ctx& pc, const sm_node& nd,
                       std::vector<Expression>& args);
bool conv_int_arg(const Expression& e, long lo, long* out);
/* Ponto único de parse de slots inteiros TEXTUAIS (ordem de diff/taylor, direção de lim,
 * dígitos de numv/precision): texto → expressão → dobra puramente numérica → Rational
 * inteiro. Aceita '2', '2/2', '1+1', '2.0'; recusa simbólico/não-inteiro/< lo. */
bool parse_int_slot(const char* text, long long lo, long long* out);
bool conv_ranges_from_call_args(const std::vector<Expression>& range_args,
                                std::vector<IteratedRange>* ranges,
                                const char** refusal);
bool is_expression_op_name(const std::string& n);
bool conv_matrix_arg(const Expression& e, Matrix* out, const char** refusal);
bool conv_vars_arg(const Expression& vars_node, std::vector<DiffVar>* out_vars, const char** refusal);
/* Slot de VARIÁVEL (símbolo não-ligado): std::nullopt se `candidate` é Symbol;
 * senão o literal nomeado da espécie recebida — constante reservada (pi/e/i), valor
 * (racional/numérico/estendido), função (Fn) ou operador/composto. Antes, esses casos
 * caíam em trap genérico da lib e a tela mostrava só 'entrada invalida' sem causa. */
std::optional<const char*> unbound_variable_refusal(const Expression& candidate);
Expression matrix_as_nested_list(const Matrix& m);
bool carries_approximate(const Expression& e);
bool eval_at_core(const Expression& target, const Expression& sol,
                  Expression* out, const char** refusal);
/* Wrapper fino (adapter_groebner.cpp) sobre symmath::groebner_solve_system (lib,
 * include/symmath/algebra/groebner.hpp): adapta o GroebnerSolveResult tipado para
 * SolutionSet + const char** refusal, preservando as recusas nomeadas. */
bool groebner_solve_system(const std::vector<Expression>& equations,
                           const std::vector<Expression>& unknowns, SolutionSet* out_set,
                           const char** refusal);
bool solve_inequality_core(const Expression& relation_node, const Expression& variable,
                           InequalitySolution* out_sol, const char** refusal);
Expression fold_if_pure_numeric(const Expression& e);
bool subtree_is_closed_numeric(const Expression& e);
Expression fold_numeric_subtrees(const Expression& e, bool in_add = false);
bool system_has_equation(const std::vector<Expression>& equations);
bool eval_expression_op(const std::string& name, const sm_parse_ctx& pc,
                        const sm_node& nd, Expression* out);
bool eval_unary_expr_op(const std::string& name, const Expression& arg, Expression* out);
bool eval_binary_expr_op(const std::string& name, const Expression& element,
                         const Expression& extra, Expression* out);
bool convert_number(const sm_parse_ctx& pc, const sm_node& nd, Expression* out);
bool convert_symbol(const sm_parse_ctx& pc, const sm_node& nd, Expression* out);
bool convert_fn(const sm_parse_ctx& pc, const sm_node& nd, Expression* out);
bool convert(const sm_parse_ctx& pc, sm_u16 idx, Expression* out);
bool text_to_expr(const char* text, Expression* out, sm_err_cat* err_cat);
bool expr_to_text(const Expression& e, sm_result* res, bool* too_big);
sm_status map_failure(FailureKind f);
void collect_free_symbols(const Expression& expression, std::vector<Expression>& acc);
bool parse_assume_spec(const char* spec, Assumptions* out);   // protótipo: spec viaja antes da definição
/* [PATTERNS-REPL] adapter_patterns.cpp: parser de padrões em texto cru + ops. */
sm_status op_matchq(const char* const* argv, int argc, sm_result* out);
sm_status op_match(const char* const* argv, int argc, sm_result* out);
sm_status op_cases(const char* const* argv, int argc, sm_result* out);
sm_status op_replace_pat(const char* const* argv, int argc, sm_result* out);

sm_status op_eval(const char* const* argv, int argc, sm_result* out);
sm_status op_diff(const char* const* argv, int argc, sm_result* out);
sm_status integrate_one(const IntegrationResult& r, sm_result* out, bool* too_big);
bool parse_assume_spec(const char* spec, Assumptions* out);
sm_status op_integrate(const char* const* argv, int argc, sm_result* out);
bool deq_rational_is_square(const Rational& value);
Expression deq_drop_zero_terms(const Expression& e);
bool deq_symbol_text(const Expression& head, std::string* out);
std::optional<std::string> deq_class_name_of(const char* const* argv, int argc);
void deq_refuse_qualifier(const char* reason, sm_result* out);
sm_status deq_publish(const SymbolicOdeResult& r, sm_result* out, bool* too_big);
bool contains_symbol_of(const Expression& expr, const Expression& target);
Expression deq_fold(const Expression& e);
Expression deq_add(const Expression& a, const Expression& b);
void deq_collect_factors(const Expression& node, std::vector<Expression>* out);
bool expr_is_declared_symbol(const Expression& e);
bool declared_hypothesized_diff(const Expression& e, const Expression& variable,
                                long long order, Expression* out, const char** reason,
                                bool* var_covered);
bool formal_differentiation_extend(const Expression& e, long long extra,
                                   const Expression& variable, Expression* out);
bool deq_parse_relation(const char* text, Expression* lhs, Expression* rhs,
                        bool* parsed_as_expression);
/* [FIX] fix(family[, x], x0, y0[, y'(x0)]) sobre Expressões já convertidas:
 * resolve a aridade (variável explícita vs inferida da família) e chama
 * symmath::fix_constants; parse falho => false + refusal (qualifier nomeado),
 * resultado sempre em *result (veredicto/falha viajam nele). */
bool fix_resolve_expressions(const std::vector<Expression>& args, FixConstantsResult* result,
                             const char** refusal);
const char* fix_refusal_literal(const FixConstantsResult& result);
sm_status fix_publish(const FixConstantsResult& result, sm_result* out, bool* too_big);
sm_status op_fix(const char* const* argv, int argc, sm_result* out);
sm_status deq_equation_route(const char* const* argv, int argc, sm_result* out);
struct DeqClassOutcome {
  bool shape_ok = false;
  bool unknown_class = false;
  const char* refusal = nullptr;
  SymbolicOdeResult result;
};
Expression deq_restore_declared(const Expression& e, const Expression& dependent);
Expression restore_declared_for_solve(const Expression& e,
                                      const std::vector<Expression>& unknowns);
DeqClassOutcome deq_class_solve(const std::vector<Expression>& args);
sm_status op_deq(const char* const* argv, int argc, sm_result* out);
sm_status op_limit(const char* const* argv, int argc, sm_result* out);
sm_status op_series(const char* const* argv, int argc, sm_result* out);
sm_status op_sum_product(const char* const* argv, int argc, sm_result* out, bool is_product);
bool carries_symbolic_constant(const Expression& e);
sm_status op_numeric(const char* const* argv, int argc, sm_result* out);
Expression approx_to_expr(const Approximation& a);
Expression im_factor_expr(const Approximation& im);
Expression complex_point_expr(const ComplexApproximation& c);
bool point_is_exact(const ComplexApproximation& c);
sm_status op_roots(const char* const* argv, int argc, sm_result* out);
sm_status op_find_root(const char* const* argv, int argc, sm_result* out);
sm_status op_n_series(const char* const* argv, int argc, sm_result* out, bool is_product);
sm_status op_n_integrate(const char* const* argv, int argc, sm_result* out);
sm_status op_optimize(const char* const* argv, int argc, sm_result* out);
sm_status op_eval_at(const char* const* argv, int argc, sm_result* out);
sm_status op_equivalent(const char* const* argv, int argc, sm_result* out);
sm_status op_solve(const char* const* argv, int argc, sm_result* out);
FnKind map_head_kind(const char* name);
sm_status op_list(const char* const* argv, int argc, sm_result* out);
sm_status op_map(const char* const* argv, int argc, sm_result* out);
sm_status op_apply(const char* const* argv, int argc, sm_result* out);
bool has_free_symbol_other_than(const Expression& e, const Identifier& var);
bool plot_form_check(const Expression& e, const Identifier& var);
std::optional<double> plot_eval(const Expression& e, const Identifier& var, double x_value);
sm_status op_sample(const char* const* argv, int argc, sm_result* out);
sm_status dispatch(void* user, sm_op op, const char* const* argv, int argc,
                   sm_result* out);

#endif /* SYMMATH_ADAPTER_COMMON_H */
