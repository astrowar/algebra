// node_identity_intrafamiliar — regressões da auditoria
// docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md (NI-01..NI-24): binders (Limit/RootOf),
// captura em substitute, Hold/Inactive, node_category, n_evaluate sem UB,
// differentiate(Complex / Integral definida), Sum/Product −∞, Or em
// reduce_inequality_system, groebner sin(x)^0, sign_of, definite_integral.
#include "harness.hpp"
#include "symmath/calculus/series.hpp"
#include "symmath/core/logic.hpp"
#include "symmath/core/node/node_descriptor.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node/node_properties.hpp"
#include "symmath/core/head.hpp"
#include "symmath/engine/status.hpp"

#include "symmath/algebra/expand.hpp"   // [Q-04] probe de expand da matriz gerada
#include "symmath/algebra/groebner.hpp"
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"
#include "symmath/calculus/differentiate.hpp"
#include "symmath/calculus/integrate.hpp"
#include "symmath/calculus/sum_product.hpp"
#include "symmath/core/constants.hpp"         // pi() — representante atomic.constant
#include "symmath/core/equivalence.hpp"      // expression_hash — probe de hashing
#include "symmath/core/free_symbols.hpp"
#include "symmath/core/node_invariants.hpp"
#include "symmath/core/serialization.hpp"     // serialize/deserialize — probe de round-trip
#include "symmath/engine/patterns.hpp"
#include "symmath/engine/rules.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "symmath/inequalities/analysis.hpp"
#include "symmath/inequalities/inequality.hpp"
#include "symmath/inequalities/inequality_solve.hpp"
#include "symmath/numeric/value.hpp"
#include "symmath/solver/numeric.hpp"
#include "symmath/solver/ode_exact.hpp"
#include "symmath/solver/solve.hpp"

#include "algebra/arith_fold.hpp"   // calc_detail::subst_var/eval_at (NI-07)
#include "engine/term_apply.hpp"     // beta_reduce (NI-05)
#include "internal/linear_form.hpp"  // NI-12
#include "internal/poly_canon.hpp"   // canon_rational_form (NI-23 rat_of)
#include "internal/special_values.hpp"  // NI-13
#include "solver/solve_detail.hpp"   // compare_root_of_families (NI-19)

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_limit_binder() {
  const Expression lim = limit_term(pow(X(), N(2)), X());
  check(is_limit(lim) && node_invariants_hold(lim), "limit_term: is_limit + invariantes");
  check(free_symbols_of(lim).empty(), "Limit: variável ligada não é símbolo livre");
  check(!mentions_symbol(lim, X()), "Limit: variável não é menção livre");
  check(alpha_equivalent(lim, limit_term(pow(Y(), N(2)), Y())), "Limit: alfa-equivalência renomeia");
  check(expr_equal(substitute(lim, X(), N(5)), lim), "Limit: substitute não toca o ligante");
  check(!node_invariants_hold(rebuild(identity_of(CalculusNodeType::Limit), {X(), N(1)})),
        "Limit com variável não-Symbol viola invariante");
}

void test_substitute_sem_captura_e_involucros() {
  const Expression sum = make_sum(symbol("z"), symbol("k"), N(0), N(10));
  const Expression sub = substitute(sum, symbol("z"), symbol("k"));
  const Identifier fresh_k = IdentifierGenerator{Identifier{"k"}, 0}.generate();  // "k#0"
  check(alpha_equivalent(sub, make_sum(symbol("k"), symbol(fresh_k), N(0), N(10))),
        "Sum: z→k renomeia o ligante (sem captura)");
  check(!expr_equal(sub, make_sum(symbol("k"), symbol("k"), N(0), N(10))),
        "Sum: resultado não é o nó capturado");
  const Expression integ = integral_term(symbol("z"), X());
  check(!expr_equal(substitute(integ, symbol("z"), X()), integral_term(X(), X())),
        "Integral: z→x não captura a variável de integração");
  check(expr_equal(substitute(hold(HoldKind::All, {X()}), X(), Y()),
                   hold(HoldKind::All, {X()})),
        "Hold: substitute não desce");
  check(expr_equal(substitute(inactive(X()), X(), Y()), inactive(X())),
        "Inactive: substitute não desce");
  const Expression root = root_of(make_add({pow(X(), N(2)), make_mul({N(-1), N(2)})}), 1);
  check(expr_equal(substitute(root, X(), N(2)), root), "RootOf: substitute preserva o polinômio");
  check(free_symbols_of(root).empty(), "RootOf: dummy do polinômio não é símbolo livre");
  check(alpha_equivalent(root, root_of(make_add({pow(Y(), N(2)), make_mul({N(-1), N(2)})}), 1)),
        "RootOf: alfa-equivalência ignora a dummy");
}

void test_node_category_e_n_evaluate() {
  check(node_category(identity_of(AlgebraicNodeType::Mul)) == NodeCategory::Algebraic,
        "node_category(Mul) é Algebraic");
  check(node_category(identity_of(FunctionalNodeType::Lambda)) == NodeCategory::Function,
        "node_category(Lambda) é Function");
  check(node_category(identity_of(CalculusNodeType::Derivative)) == NodeCategory::Structure,
        "node_category(Derivative) é Structure");
  check(node_category(identity_of(CalculusNodeType::Limit)) == NodeCategory::Structure,
        "node_category(Limit) é Structure");
  check(node_category(identity_of(StructuralNodeType::Piecewise)) == NodeCategory::Structure,
        "node_category(Piecewise) é Structure");
  check(node_category(identity_of(LogicNodeType::LogicalOp)) == NodeCategory::Function,
        "node_category(LogicalOp) é Function");
  check(node_category(identity_of(NumericNodeType::Complex)) == NodeCategory::Atom,
        "node_category(Complex) é Atom");
  check(expr_equal(n_evaluate(constant("pi")), constant("pi")), "n_evaluate(pi) preserva");
  check(expr_equal(n_evaluate(boolean_literal(true)), boolean_literal(true)),
        "n_evaluate(Boolean) preserva");
  check(expr_equal(n_evaluate(hold(HoldKind::All, {add({N(1), N(2)})})),
                   hold(HoldKind::All, {add({N(1), N(2)})})),
        "n_evaluate(Hold) preserva");
  check(expr_equal(n_evaluate(list({N(1), N(2)})), list({N(1), N(2)})), "n_evaluate(List) preserva");
}

void test_differentiate_complex_e_integral_definida() {
  check(expr_equal(differentiate(complex_number(X(), N(1)), X()), complex_number(N(1), N(0))),
        "differentiate(Complex(x,1), x) = Complex(1,0)");
  check(expr_equal(differentiate(complex_number(N(1), N(2)), X()), N(0)),
        "differentiate(Complex(1,2), x) = 0 (constante, colapso REP01)");
  check(expr_equal(simplify(differentiate(integral_term(pow(symbol("t"), N(2)), symbol("t"), N(0), Y()), Y())),
                   pow(Y(), N(2))),
        "Leibniz: d/da ∫_0^a t² dt = a²");
  check(expr_equal(differentiate(integral_term(pow(symbol("t"), N(2)), symbol("t"), N(0), N(1)), X()),
                   N(0)),
        "Integral definida com bordas constantes é constante em x");
}

void test_sum_product_infinito_e_duplicata() {
  const SumOutcome neg_inf = evaluate_sum(pow(N(2), symbol("k")), symbol("k"), negative_infinity(), N(0));
  // REVIEW(contract)[LIKELY]: evaluate_sum(2^k, k, -inf, 0) is only checked !resolved(); expected a status/failure pin, otherwise any non-closed status (e.g. Divergent) passes as the claimed refusal.
  check(!neg_inf.resolved(), "evaluate_sum com inferior −∞ não publica forma fechada");
  const SumOutcome dup = evaluate_sum_multi(
      symbol("k"), {SumRange{symbol("k"), N(0), N(1)}, SumRange{symbol("k"), N(0), N(1)}}, Assumptions{});
  check(dup.failure == FailureKind::InvalidArgument, "evaluate_sum_multi: índice duplicado recusado");
}

void test_integrate_definite_bordas_invertidas() {
  const Expression pole = make_pow(make_add({X(), make_mul({N(-1), rational(3, 2)})}), N(-1));
  const IntegrationResult reversed = integrate_definite(pole, IteratedRange{X(), N(2), N(1)});
  const IntegrationResult forward = integrate_definite(pole, IteratedRange{X(), N(1), N(2)});
  // REVIEW(contract)[CONFIRMED]: the reversed/forward pole integral is only checked for equal status; probe gives PrincipalValueOnly with value 0 for both, expected the value (0) pinned, otherwise a wrong principal value passes.
  check(reversed.status == forward.status &&
            (reversed.status == IntegrationStatus::Divergent ||
             reversed.status == IntegrationStatus::PrincipalValueOnly),
        "integrate_definite com bordas invertidas decide igual ao intervalo ordenado");
  const IntegrationResult neg = integrate_definite(pow(X(), N(2)), IteratedRange{X(), N(2), N(1)});
  check(neg.status == IntegrationStatus::Closed && neg.value.try_rational().has_value() &&
            neg.value.try_rational()->is_negative(),
        "integrate_definite(x², x, 2, 1) fecha com sinal trocado");
}

void test_logica_e_sinal() {
  const InequalityReductionResult or_result = reduce_inequality_system(
      std::vector<Expression>{cond_or({cond_less(X(), N(0)), cond_greater(X(), N(2))})}, X());
  // REVIEW(contract)[LIKELY]: the Or reduction is only checked for resolved()/pieces.size()==2; expected the two interval pieces (x<0 and x>2) pinned, otherwise wrong intervals pass.
  check(or_result.resolved() && or_result.pieces.size() == 2,
        "reduce_inequality_system consome peça Or (união de intervalos)");
  check(sign_of(approximate(Numeric{2.0})) == Sign::Positive, "sign_of(Approximate 2.0) é Positive");
  check(sign_of(pow(X(), rational(1, 3))) == Sign::Unknown,
        "sign_of(x^(1/3)) sem hipótese é Unknown (q ímpar ⇒ sinal da base)");
  check(sign_of(pow(X(), rational(2, 3))) == Sign::NonNegative,
        "sign_of(x^(2/3)) é NonNegative (q par)");
}

void test_groebner_e_integral_aproximada() {
  // REVIEW(contract)[CONFIRMED]: groebner(sin(x)^0) is only checked !ok() and groebner(x^0) only ok(); probe gives basis [1] for x^0, expected the reason and the basis pinned, otherwise a wrong basis passes.
  check(!groebner({pow(sin(X()), N(0))}, {X()}).ok(), "groebner(sin(x)^0) é recusado");
  check(groebner({pow(X(), N(0))}, {X()}).ok(), "groebner(x^0) fecha em [1]");
  const numeric::BoundedValue integral =
      numeric::definite_integral(pow(X(), N(2)), X(), approximate(Numeric{0.0}), approximate(Numeric{1.0}));
  check(integral.converged, "definite_integral aceita bordas Approximate");
  const auto mid = integral.midpoint.try_rational();
  check(mid.has_value() && mid->numerator() * Integer{10} > Integer{3} * mid->denominator() &&
            mid->numerator() * Integer{10} < Integer{4} * mid->denominator(),
        "definite_integral(x², 0, 1) ≈ 1/3");
}

void test_ode_classify_e_special_derivative_sem_abort() {
  // NI-01/03: Piecewise aninhado no lado livre não propaga nulo nem aborta.
  const Expression d2 = derivative_term(symbol("y"), {2});
  const Expression pw = piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0));
  const Expression eq = make_add({d2, make_mul({N(-1), pw})});
  const OdeClassificationResult r = classify_ode_equation(eq, symbol("y"), X());
  check(r.ok && r.reason == OdeClassificationReason::Direct,
        "classify_ode_equation(Piecewise aninhado) classifica sem abort (NI-01)");
  // NI-03: special_derivative sem ramo final — Complex fora do descritor: ausência tipada.
  check(!special_derivative(complex_number(X(), N(1)), X()).has_value(),
        "special_derivative(Complex(x,1)) é nullopt, não UB (NI-03)");
  check(expr_equal(special_derivative(make_fn(FnKind::Sin, {X()}), X()).value_or(Expression()),
                   make_fn(FnKind::Cos, {X()})),
        "special_derivative(sin(x)) = cos(x)");
}

void test_beta_e_subst_var_com_binders() {
  // NI-05: beta sobre Sum preserva o ligante x (argumento 5 não captura o corpo).
  const Expression app = apply_function(lambda({Identifier{"x"}}, make_sum(X(), X(), N(0), N(1))), {N(5)});
  check(expr_equal(beta_reduce(app), make_sum(X(), X(), N(0), N(1))),
        "beta(λx. Sum_{x=0..1}(x), 5) preserva o Sum (NI-05)");
  // NI-07: subst_var/eval_at não tocam ligante nem corpo de Sum.
  const Expression sum = make_sum(symbol("k"), symbol("k"), N(0), symbol("n"));
  check(expr_equal(calc_detail::subst_var(sum, symbol("k"), N(0)), sum),
        "subst_var(Sum_{k=0..n}(k), k, 0) preserva o nó ligado (NI-07)");
  check(expr_equal(calc_detail::eval_at(sum, symbol("k"), N(0)), sum),
        "eval_at(Sum_{k=0..n}(k), k, 0) preserva o nó ligado (NI-07)");
}

void test_linear_form_e_extended_pow_diretos() {
  // NI-12: (x+1)*x é quadrático — nullopt, nunca "x+5".
  check(!internal::linear_form(make_mul({make_add({X(), N(1)}), X()}), X()).has_value(),
        "linear_form((x+1)*x) é nullopt (grau 2) (NI-12)");
  const auto linear = internal::linear_form(make_mul({N(2), make_add({X(), N(3)})}), X());
  check(linear.has_value() && expr_equal(linear->coeff, N(2)) &&
            expr_equal(full_simplify(linear->rest), N(6)),
        "linear_form(2*(x+3)) = 2x+6 (NI-12)");
  // NI-13: (±∞)^0 = 1.
  check(extended_pow_value(ExtendedKind::PosInfinity, Rational{0}) == N(1),
        "extended_pow_value(+∞, 0) = 1 (NI-13)");
  check(extended_pow_value(ExtendedKind::NegInfinity, Rational{0}) == N(1),
        "extended_pow_value(−∞, 0) = 1 (NI-13)");
}

void test_node_category_parametrizado() {
  // NI-10: tabela exaustiva sobre todos os descritores, não 8 casos fixos.
  for (const NodeDescriptor* d : all_node_descriptors()) {
    if (d->reserved) {
      check(node_category(d->identity) == NodeCategory::Atom,
            ("node_category reservado " + std::string(d->name) + " cai em Atom").c_str());
      continue;
    }
    NodeCategory expected = NodeCategory::Atom;
    if (is_any_of(d->identity, AlgebraicNodeType::Add, AlgebraicNodeType::Mul, AlgebraicNodeType::Pow))
      expected = NodeCategory::Algebraic;
    else if (is_any_of(d->identity, FunctionalNodeType::Fn, FunctionalNodeType::Lambda,
                       FunctionalNodeType::Apply, LogicNodeType::Boolean,
                       LogicNodeType::Relation, LogicNodeType::LogicalOp))
      expected = NodeCategory::Function;
    else if (is_any_of(d->identity, EvaluationNodeType::Hold, EvaluationNodeType::Inactive))
      expected = NodeCategory::Wrapper;
    else if (is_any_of(d->identity, StructuralNodeType::List, StructuralNodeType::Piecewise,
                       AlgebraicNodeType::RootOf, CalculusNodeType::Derivative,
                       CalculusNodeType::Integral, CalculusNodeType::Limit,
                       CalculusNodeType::Sum, CalculusNodeType::Product,
                       CalculusNodeType::Series, LinearAlgebraNodeType::Matrix))
      expected = NodeCategory::Structure;
    check(node_category(d->identity) == expected,
          ("node_category(" + std::string(d->name) + ") parametrizado").c_str());
  }
}

void test_hold_first_rest_em_simplify_e_transform() {
  // NI-15: HoldFirst avalia só o 1º argumento; HoldRest avalia os demais.
  check(expr_equal(simplify(hold(HoldKind::First, {add({N(1), N(0)}), add({N(2), N(0)})})),
                   hold(HoldKind::First, {N(1), add({N(2), N(0)})})),
        "simplify(HoldFirst) avalia só o primeiro argumento (NI-15)");
  check(expr_equal(simplify(hold(HoldKind::Rest, {add({N(1), N(0)}), add({N(2), N(0)})})),
                   hold(HoldKind::Rest, {add({N(1), N(0)}), N(2)})),
        "simplify(HoldRest) avalia só os demais argumentos (NI-15)");
  const TransformResult tr = transform(
      hold(HoldKind::First, {add({X(), N(0)}), add({N(2), N(0)})}), algebraic_rules());
  check(expr_equal(tr.expression, hold(HoldKind::First, {X(), add({N(2), N(0)})})),
        "transform(HoldFirst) desce só no primeiro argumento (NI-15)");
}

void test_logica_aninhada_e_recusa_nomeada_em_solve() {
  // NI-18: parse de Or com Or aninhado achata (mesmo operador).
  const Expression nested_or = cond_or({cond_or({cond_less(X(), N(0)), cond_greater(X(), N(2))}),
                                        cond_less(X(), N(-5))});
  const auto parsed = system_from_expression(nested_or);
  check(parsed.has_value() && parsed->op == LogicalOperator::Or && parsed->constraints.size() == 3,
        "system_from_expression achata Or aninhado (NI-18)");
  // NI-18: Not/Boolean como equação em solve → NotSupported, não InvalidArgument.
  const SolutionSet not_set = solve({cond_not(cond_equal(X(), N(0)))}, {X()});
  check(not_set.failure == FailureKind::NotSupported,
        "solve(Not(...)) recusa NotSupported nomeada (NI-18)");
  const SolutionSet bool_set = solve({boolean_literal(true)}, {X()});
  check(bool_set.failure == FailureKind::NotSupported,
        "solve(Boolean) recusa NotSupported nomeada (NI-18)");
}

void test_apply_piecewise_pinoados_e_rootof_familias() {
  // NI-19: recusas nomeadas/pinadas de Apply e Piecewise.
  check(!ok(n_value(apply_function(lambda({Identifier{"x"}}, X()), {X()}), 10)) &&
            error_of(n_value(apply_function(lambda({Identifier{"x"}}, X()), {X()}), 10)).detail ==
                FailureDetail::NValueApplyNotSupported,
        "n_value(Apply) recusa ApplyNotSupported (NI-19)");
  check(!ok(n_value(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), 10)) &&
            error_of(n_value(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), 10)).detail ==
                FailureDetail::NValuePiecewiseNotSupported,
        "n_value(Piecewise) recusa PiecewiseNotSupported (NI-19)");
  check(differentiate(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), X()).is_null(),
        "differentiate(Piecewise) é ausência honesta (nullopt) (NI-19)");
  check(integrate(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), X()).status ==
            IntegrationStatus::Unevaluated,
        "integrate(Piecewise) é Unevaluated (NI-19)");
  // NI-19: compare_root_of_families agora tem consumidor (dedup em ordered_merge).
  const Expression poly = make_add({pow(X(), N(2)), make_mul({N(-1), N(2)})});
  check(solver_detail::compare_root_of_families(root_of(poly, 0), root_of(poly, 0)) ==
            solver_detail::RootOfComparison::Identical,
        "compare_root_of_families: mesmo polinômio+índice = Identical (NI-19)");
  check(solver_detail::compare_root_of_families(root_of(poly, 0), root_of(poly, 1)) ==
            solver_detail::RootOfComparison::SamePolynomial,
        "compare_root_of_families: mesmo polinômio, índice distinto (NI-19)");
  check(solver_detail::compare_root_of_families(root_of(poly, 0),
                                                root_of(make_add({pow(X(), N(2)), N(2)}), 0)) ==
            solver_detail::RootOfComparison::Different,
        "compare_root_of_families: polinômios distintos (NI-19)");
}

void test_rat_of_complex_e_hold_trig_e_product() {
  // NI-23: rat_of(Complex) com partes racionais = a + b·I (espelho de canon_polynomial).
  CanonBudget budget;
  check(canon_rational_form(complex_number(rational(1, 2), rational(3, 4)), Assumptions{}, budget).has_value(),
        "canon_rational_form(Complex(1/2, 3/4)) fecha (NI-23)");
  check(canon_rat_functions_equal(complex_number(rational(1, 2), rational(3, 4)),
                                  make_add({rational(1, 2),
                                            make_mul({rational(3, 4), imaginary_unit()})}),
                                  Assumptions{}, budget),
        "canon_rational_form(Complex(1/2,3/4)) ≡ 1/2 + (3/4)·I (NI-23)");
  CanonBudget budget2;
  check(!canon_rational_form(complex_number(approximate(Numeric{1.0}), N(1)), Assumptions{}, budget2).has_value(),
        "canon_rational_form(Complex com parte Approximate) recusa honesta (NI-23)");
  // NI-15: trig_reduce desce só nas posições avaliadas de HoldFirst/HoldRest.
  const Expression sq = pow(sin(X()), N(2));
  const Expression reduced = trig_reduce(sq);
  check(!expr_equal(reduced, sq), "trig_reduce(sin(x)^2) reduz (sanidade)");
  check(expr_equal(trig_reduce(hold(HoldKind::First, {sq, sq})),
                   hold(HoldKind::First, {reduced, sq})),
        "trig_reduce(HoldFirst) reduz só o 1º argumento (NI-15)");
  check(expr_equal(trig_reduce(hold(HoldKind::Rest, {sq, sq})),
                   hold(HoldKind::Rest, {sq, reduced})),
        "trig_reduce(HoldRest) reduz só os demais argumentos (NI-15)");
  check(expr_equal(trig_reduce(hold(HoldKind::All, {sq})), hold(HoldKind::All, {sq})),
        "trig_reduce(HoldAll) não desce (NI-15)");
  // Product: alfa-equivalência e substitute sem captura (espelho de Sum).
  check(alpha_equivalent(make_product(symbol("z"), symbol("k"), N(0), N(10)),
                         make_product(symbol("z"), symbol("j"), N(0), N(10))),
        "Product: alfa-equivalência renomeia o índice (NI-08)");
  const Identifier fresh_k = IdentifierGenerator{Identifier{"k"}, 0}.generate();
  check(alpha_equivalent(substitute(make_product(symbol("z"), symbol("k"), N(0), N(10)), symbol("z"), symbol("k")),
                         make_product(symbol("k"), symbol(fresh_k), N(0), N(10))),
        "Product: z→k renomeia o índice (sem captura)");
}

void test_matriz_de_suporte_pontos_chave() {
  // Verificação pontual de claims da docs/architecture/algorithm_support_matrix.md
  // (antes tabela de crença): um ponto por família corrigida pela auditoria.
  check(expr_equal(differentiate(complex_number(X(), N(1)), X()), complex_number(N(1), N(0))),
        "matriz: numeric.complex Differentiate Implemented (componentes)");
  check(!is_valid_properties(identity_of(EvaluationNodeType::Inactive),
                            NodeProperty::HasChildren | NodeProperty::Evaluatable),
        "matriz: evaluation.inactive não é Evaluatable");
  check(node_invariants_hold(matrix_node({{X(), Y()}, {N(1), N(2)}})),
        "matriz: linear_algebra.matrix passa invariantes retangulares");
  check(expr_equal(substitute(limit_term(pow(X(), N(2)), X()), X(), N(5)),
                   limit_term(pow(X(), N(2)), X())),
        "matriz: calculus.limit Substitute (binder)");
  const Expression pw = piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0));
  check(!expr_equal(piecewise_expand(make_mul({N(2), pw})), make_mul({N(2), pw})),
        "matriz: structural.piecewise Expand via piecewise_expand (distribui)");
}

void test_head_e_headed_estrutural() {
  // NI-21: Lambda solto é Structural; Apply(Lambda) é Functional.
  const Expression lam = lambda({Identifier{"x"}}, X());
  check(head(lam).kind() == HeadKind::Structural, "head(Lambda) é Structural (NI-21)");
  check(head(apply_function(lam, {N(1)})).kind() == HeadKind::Functional,
        "head(Apply(Lambda)) é Functional (NI-21)");
  // NI-21: headed("add", ...) casa cabeças estruturais.
  check(match(make_add({X(), N(1)}), headed(Identifier{"add"}, {any(), any()})),
        "headed(\"add\") casa Add (NI-21)");
  check(!match(make_mul({X(), N(1)}), headed(Identifier{"add"}, {any(), any()})),
        "headed(\"add\") não casa Mul (NI-21)");
}

void test_hold_preservado_em_simplify() {
  check(expr_equal(simplify(hold(HoldKind::All, {add({N(1), N(0)})})),
                   hold(HoldKind::All, {add({N(1), N(0)})})),
        "simplify não desce em Hold(All)");
  check(expr_equal(piecewise_expand(hold(HoldKind::All, {N(2)})),
                   hold(HoldKind::All, {N(2)})),
        "piecewise_expand não desce em Hold");
}

// [Q-04] Identidades intra-família verificadas para as 8 famílias antes sem
// representante (os 6 restantes são reservados: sem construtor real). Cada
// checagem abaixo é uma identidade real, provada pela operação indicada
// (expansão/derivação/numeric/beta/avaliação de produtório/série ou enumeração
// exaustiva) — não um pin de status. As expectativas de
// `support_probes()` abaixo são medidas sobre os mesmos representantes.
void test_identidades_intrafamiliares_sem_representante() {
  const Expression x = X(), y = Y();
  // numeric.approximate: linha de constante — d/dx 2.0 = 0; payload preservado.
  check(expr_equal(differentiate(approximate(Numeric{2.0}), x), N(0)),
        "approximate: d/dx 2.0 = 0 (linha de constante)");
  check(numeric_value_of(approximate(Numeric{2.5})).value() == 2.5,
        "approximate: payload 2.5 preservado");
  // algebraic.mul: distributividade por expansão e regra do produto.
  check(equivalent(expand(make_mul({N(2), make_add({x, N(1)})})),
                   make_add({make_mul({N(2), x}), N(2)})),
        "mul: 2*(x+1) = 2x+2 por expand");
  check(equivalent(differentiate(make_mul({x, x}), x), make_mul({N(2), x})),
        "mul: d/dx x*x = 2x (regra do produto)");
  // algebraic.rootof: dummy do polinômio é ligante — alfa-equivalência e
  // substitute não toca o polinômio.
  const Expression root = root_of(make_add({pow(x, N(2)), make_mul({N(-1), N(2)})}), 0);
  check(alpha_equivalent(root, root_of(make_add({pow(y, N(2)), make_mul({N(-1), N(2)})}), 0)),
        "rootof: RootOf[x^2-2,0] alfa-equiva a RootOf[y^2-2,0] (dummy)");
  check(expr_equal(substitute(root, x, N(2)), root),
        "rootof: substitute não toca o polinômio (dummy ligada)");
  // functional.apply: beta — (λx. x+1) 2 = 3.
  check(equivalent(beta_reduce(apply_function(
                          lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)})), {N(2)})),
                   N(3)),
        "apply: beta((lambda x. x+1) 2) = 2+1 = 3");
  // calculus.product: Π_{k=1}^3 k = 1*2*3 = 6, avaliado.
  const ProductOutcome prod = evaluate_product(symbol("k"), symbol("k"), N(1), N(3));
  check(prod.resolved() && expr_equal(prod.value, N(6)), "product: Π_{k=1}^3 k = 6");
  // calculus.series: D[Series[e^x,5]] = Series[e^x,4] (ordem cai 1); dummy.
  const SeriesData d_exp = differentiate_series(taylor(exp(x), x, 5));
  check(d_exp.resolved() && d_exp.order == 4 &&
            equivalent(d_exp.expression, taylor(exp(x), x, 4).expression),
        "series: D[Series[e^x,5]] = Series[e^x,4]");
  check(alpha_equivalent(series_term(x, x, N(0), 3), series_term(y, y, N(0), 3)),
        "series: alfa-equivalência renomeia a variável ligada");
  // logic.boolean: tautologia por enumeração exaustiva; n_evaluate preserva.
  check(validate_formula(boolean_literal(true)).tautology,
        "boolean: boolean_literal(true) é tautologia");
  check(expr_equal(n_evaluate(boolean_literal(true)), boolean_literal(true)),
        "boolean: n_evaluate preserva Boolean");
  // logic.relation: espécie Less preservada por substitute; p ∨ ¬p tautologia.
  check(relation_kind_of(cond_less(x, N(0))).has_value() &&
            *relation_kind_of(cond_less(x, N(0))) == RelationKind::Less,
        "relation: cond_less é Relation Less");
  check(expr_equal(substitute(cond_less(x, N(0)), x, y), cond_less(y, N(0))),
        "relation: substitute(cond_less(x,0), x, y) = cond_less(y,0)");
  const Expression p = cond_equal(x, N(1));
  check(validate_formula(cond_or({p, cond_not(p)})).tautology,
        "relation: p ∨ ¬p é tautologia com p Relation");
}

}  // namespace

// [T-05/Q-04] Probes de suporte por família (§17.5/D-20): UM representante por
// família, fonte única para (a) a auditoria `test_auditoria_suporte_familias`
// e (b) o gerador da matriz `support_matrix_text()` abaixo. `diff_expected`
// é a expectativa da auditoria: a matriz gerada reporta o status MEDIDO
// (Implemented/Unsupported), e o cenário `support_matrix_gerada` confere que
// medido == esperado — nunca o contrário.
// [Q-08] As expectativas de differentiation/integration/numeric_eval são
// MEDIDAS pinadas por probe: `test_auditoria_suporte_familias` falha se o
// status medido divergir daqui; `support_profile_text()`/`support_matrix_text()`
// reportam o status MEDIDO (nunca o esperado), de modo que o drift-check
// externo detecta mudança de comportamento. `logic.conditional` é o rótulo
// histórico do probe (cond_and = LogicalOp), não uma identidade distinta.
struct SupportProbe {
  const char* family;
  Expression node;
  bool diff_expected;
  IntegrationStatus integrate_expected;
  bool numeric_expected;  // n_value(node, 10) é ok()
};

std::vector<SupportProbe> support_probes() {
  using S = IntegrationStatus;
  const Expression x = X(), y = Y();
  return {
      {"numeric.rational", rational(1, 2), true, S::Closed, true},
      {"atomic.symbol", x, true, S::Closed, false},
      {"atomic.constant", pi(), true, S::Closed, false},
      {"algebraic.add", add({x, y}), true, S::Closed, false},
      {"algebraic.pow", pow(x, N(2)), true, S::Closed, false},
      {"functional.fn", sin(x), true, S::Closed, false},
      {"structural.list", list({x, N(1)}), false, S::Unevaluated, false},
      {"evaluation.hold", hold(HoldKind::All, {x}), false, S::Unevaluated, false},
      {"evaluation.inactive", inactive(pow(x, N(2))), false, S::Unevaluated, false},
      {"functional.lambda", lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)})), false, S::Unevaluated, false},
      {"structural.piecewise", piecewise({{cond_greater(x, N(0)), N(1)}}, N(0)), false, S::Unevaluated, false},
      {"logic.conditional", cond_and({cond_equal(x, N(0)), cond_greater(x, N(0))}), false, S::Unevaluated, false},
      {"numeric.extended", positive_infinity(), true, S::Closed, false},
      {"numeric.complex", complex_number(x, N(1)), true, S::Unevaluated, false},
      {"calculus.limit", limit_term(pow(x, N(2)), x), false, S::Unevaluated, false},
      {"calculus.integral", integral_term(pow(symbol("t"), N(2)), symbol("t")), true, S::Closed, false},  // FTC
      {"calculus.sum", make_sum(x, symbol("k"), N(0), N(10)), false, S::Unevaluated, false},
      {"calculus.derivative", derivative_term(y, {1}), false, S::Unevaluated, false},
      {"linear_algebra.matrix", matrix_node({{x, y}, {N(1), N(2)}}), false, S::Unevaluated, false},
      // [Q-04] As 8 famílias construíveis antes sem representante — identidades
      // verificadas em `test_identidades_intrafamiliares_sem_representante`.
      {"numeric.approximate", approximate(Numeric{2.0}), true, S::Closed, false},
      {"algebraic.mul", make_mul({x, y}), true, S::Closed, false},
      {"algebraic.rootof", root_of(make_add({pow(x, N(2)), make_mul({N(-1), N(2)})}), 0), true, S::Closed, false},  // RootOf atômico: derivada 0, integral fechada (x·rootof)
      {"functional.apply", apply_function(lambda({Identifier{"x"}}, x), {x}), false, S::Unevaluated, false},
      {"calculus.product", make_product(symbol("k"), symbol("k"), N(1), N(3)), false, S::Unevaluated, false},
      {"calculus.series", series_term(sin(x), x, N(0), 3), false, S::Unevaluated, false},
      {"logic.boolean", boolean_literal(true), false, S::Unevaluated, false},
      {"logic.relation", cond_less(x, N(0)), false, S::Unevaluated, false}};
}

// Identidades registradas em `all_node_descriptors()` (33 no total) SEM
// representante em `support_probes()` — residuo declarado, não afirmado.
// Só restam os reservados (sem construtor real): nenhuma identidade
// construível ficou sem representante. `logic.conditional` (probe) cobre
// LogicalOp via `cond_and`; logic.boolean/logic.relation têm seus próprios
// probes. 27 + 6 = 33.
inline constexpr const char* kResidualIdentities[] = {
    // Reservados (sem construtor real):
    "numeric.special_function", "linear_algebra.tensor", "quantum.commutator",
    "quantum.anticommutator",    "quantum.adjoint",      "quantum.tensor_product"};

// [T-05] Auditoria automatizada de suporte por família (§17.5/D-20): probes
// construction/validation/equality/hash/clone/printing/serialization/
// substitution/differentiation/integration sobre um representante por família.
// Invariantes universais são assertados para TODOS; Differentiate/Integrate
// declaram status explícito (Implemented = Result ok; Unsupported = Result erro).
void test_auditoria_suporte_familias() {
  const Expression x = X();
  const std::vector<SupportProbe> probes = support_probes();
  for (const SupportProbe& p : probes) {
    const std::string tag = std::string("suporte ") + p.family;
    check(!p.node.is_null(), tag + ": construction não-nula");
    check(node_invariants_hold(p.node), tag + ": validation (invariantes)");
    check(expr_equal(p.node, p.node), tag + ": equality reflexiva");
    const Expression cloned(p.node);
    check(cloned == p.node && expression_hash(cloned) == expression_hash(p.node),
          tag + ": clone + hash consistentes");
    check(!format(p.node).empty(), tag + ": printing não-vazio");
    const auto round_trip = deserialize_expression(serialize_expression(p.node));
    check(round_trip.has_value() && expr_equal(*round_trip, p.node),
          tag + ": serialization round-trip");
    check(expr_equal(substitute(p.node, symbol("z"), N(5)), p.node),
          tag + ": substitution por símbolo ausente é identidade");
    check(static_cast<bool>(differentiate(p.node, x)) == p.diff_expected,
          tag + ": differentiate status explícito (sem trap)");
    const IntegrationResult integrated = integrate(p.node, x);  // sem trap: qualquer status é declaração
    check(integrated.status == p.integrate_expected,
          tag + ": integrate status medido " + integration_status_name(integrated.status) +
              " == esperado " + integration_status_name(p.integrate_expected));
    const bool numeric_ok = ok(n_value(p.node, 10));
    check(numeric_ok == p.numeric_expected,
          tag + ": numeric_eval (n_value) medido " +
              (numeric_ok ? "Implemented" : "Unsupported") + " == esperado " +
              (p.numeric_expected ? "Implemented" : "Unsupported"));
  }
}

// [Q-04] Gerador da matriz de suporte (decisão adotada 2026-12-27): o texto
// é construído SÓ a partir de `support_probes()` — cada célula é o resultado
// MEDIDO de um probe (PASS/FAIL, Implemented/Unsupported, ou o status de
// `integrate`), nunca uma célula digitada à mão. Determinístico (sem data,
// rev ou aleatoriedade): a suíte `support_matrix_emit` o imprime entre
// marcadores e `tools/check_support_matrix.py` (ctest
// `support_matrix_generated`) faz diff contra
// `docs/architecture/algorithm_support_matrix.md`, falhando em drift.
// Escopo contido (fatia): as 27 famílias construíveis do harness T-05.
// Só os 6 reservados (sem construtor real) ficam fora — ver a seção
// Residual no rodapé gerado.
std::string support_matrix_text() {
  const Expression x = X();
  std::string out;
  out += "# Matriz de suporte por algoritmo\n\n";
  out += "> **GERADA** — não editar à mão. Gerada por `support_matrix_text()` em "
         "`tests/node_identity_intrafamiliar_test.cpp` a partir do harness de "
         "probes de T-05 (`support_probes()`, 27 famílias) e conferida por "
         "`tools/check_support_matrix.py` (ctest `support_matrix_generated`): "
         "regenera e faz diff contra este arquivo, falhando em drift. "
         "Regeneração offline: "
         "`python3 tools/check_support_matrix.py --exe <symmath_contract_core> "
         "--matrix docs/architecture/algorithm_support_matrix.md --record`.\n\n";
  out += "Cada célula é um resultado MEDIDO sobre o representante da família: "
         "`PASS`/`FAIL` para construction (nó não-nulo), validation "
         "(`node_invariants_hold`), equality (reflexiva), clone_hash (cópia + "
         "`expression_hash`), printing (`format` não-vazio), serialization "
         "(round-trip `deserialize(serialize(.))`), substitution_identity "
         "(`substitute` por símbolo ausente é identidade), simplify/expand/" 
         "evaluate (`simplify`/`expand`/`n_evaluate` devolvem nó não-nulo); "
         "`Implemented`/`Unsupported` para differentiate (nulo = ausência "
         "honesta, sem trap); e o status de `integrate` para integrate. "
         "`PASS` aqui significa apenas que o probe respondeu — a semântica "
         "(Preserved/Genérico/NotApplicable) da tabela manual anterior fica "
         "como resíduo não gerado (ver rodapé).\n\n";
  out += "| Família | construction | validation | equality | clone_hash | "
         "printing | serialization | substitution_identity | simplify | "
         "expand | evaluate | differentiate | integrate |\n";
  out += "|---|---|---|---|---|---|---|---|---|---|---|---|---|\n";
  for (const SupportProbe& p : support_probes()) {
    const auto cell = [](bool ok) { return std::string(ok ? "PASS" : "FAIL"); };
    const Expression cloned(p.node);
    const auto round_trip = deserialize_expression(serialize_expression(p.node));
    const bool diff_ok = !differentiate(p.node, x).is_null();
    out += "| " + std::string(p.family) + " | " + cell(!p.node.is_null()) + " | " +
           cell(node_invariants_hold(p.node)) + " | " + cell(expr_equal(p.node, p.node)) +
           " | " + cell(cloned == p.node && expression_hash(cloned) == expression_hash(p.node)) +
           " | " + cell(!format(p.node).empty()) + " | " +
           cell(round_trip.has_value() && expr_equal(*round_trip, p.node)) + " | " +
           cell(expr_equal(substitute(p.node, symbol("z"), N(5)), p.node)) + " | " +
           cell(!simplify(p.node).is_null()) + " | " + cell(!expand(p.node).is_null()) +
           " | " + cell(!n_evaluate(p.node).is_null()) + " | " +
           (diff_ok ? "Implemented" : "Unsupported") + " | " +
           std::string(integration_status_name(integrate(p.node, x).status)) + " |\n";
  }
  out += "\n## Residual (não gerado)\n\n";
  out += "Identidades SEM representante em `support_probes()` — nenhuma célula "
         "acima as afirma (27 com representante + 6 residuais = 33 descritores): ";
  for (std::size_t i = 0; i < sizeof(kResidualIdentities) / sizeof(kResidualIdentities[0]); ++i) {
    out += "`";
    out += kResidualIdentities[i];
    out += "`";
    out += (i + 1 == sizeof(kResidualIdentities) / sizeof(kResidualIdentities[0])) ? ". " : ", ";
  }
  out += "(a probe `logic.conditional` cobre apenas LogicalOp via `cond_and`; "
         "`numeric.special_function`, `linear_algebra.tensor` e `quantum.*` são "
         "reservados, não construtíveis). As alegações semânticas "
         "(Preserved/Genérico/NotApplicable) da tabela manual anterior para "
         "essas e para as 27 famílias continuam verificadas apenas "
         "pontualmente por `matriz_de_suporte_pontos_chave` e pelo restante "
         "desta suíte. Estender `support_probes()` com um representante novo "
         "regera a matriz inteira — é o caminho, não editar a tabela.\n";
  return out;
}

void test_support_matrix_gerada() {
  const std::string text = support_matrix_text();
  check(text.rfind("# Matriz de suporte por algoritmo", 0) == 0,
        "matriz gerada: começa pelo título gerado");
  check(text.find("não editar à mão") != std::string::npos,
        "matriz gerada: cabeçalho marca o artefato como gerado");
  check(text.find("## Residual (não gerado)") != std::string::npos,
        "matriz gerada: rodapé declara o residual não gerado");
  const std::vector<SupportProbe> probes = support_probes();
  check(probes.size() == 27, "matriz gerada: harness T-05 tem 27 famílias");
  for (const SupportProbe& p : probes) {
    const std::string row_marker = "| " + std::string(p.family) + " |";
    const std::size_t at = text.find(row_marker);
    check(at != std::string::npos, ("matriz gerada: linha de " + std::string(p.family)).c_str());
    if (at == std::string::npos) continue;
    const std::size_t eol = text.find('\n', at);
    const std::string row = text.substr(at, eol == std::string::npos ? std::string::npos : eol - at);
    check(row.find(p.diff_expected ? "Implemented" : "Unsupported") != std::string::npos,
          ("matriz gerada: differentiate de " + std::string(p.family) +
           " é o status MEDIDO (" + (p.diff_expected ? "Implemented" : "Unsupported") + ")")
              .c_str());
    check(row.find(integration_status_name(p.integrate_expected)) != std::string::npos,
          ("matriz gerada: integrate de " + std::string(p.family) + " é o status MEDIDO " +
           integration_status_name(p.integrate_expected))
              .c_str());
  }
}

// [Q-08/D-20] Perfil de suporte por NodeIdentity: mesmo motor de probes de
// T-05 (`support_probes()`), escopo mínimo formalizado em Decisoes.md D-20
// (construction, validation, equality, hashing, cloning, printing,
// serialization, substitution, differentiation, integration, numeric_eval).
// Cada valor é o resultado MEDIDO sobre o representante (nunca o esperado
// pinado); `test_support_profile_gerado` confere medido == esperado e
// `tools/check_support_profile.py` (ctest `support_profile_generated`)
// faz diff byte a byte contra `docs/architecture/node_support_profile.md`.
std::string support_profile_text() {
  const Expression x = X();
  const auto cell = [](bool ok) { return std::string(ok ? "PASS" : "FAIL"); };
  std::string out;
  out += "# Perfil de suporte por NodeIdentity (Q-08 / D-20)\n\n";
  out += "> **GERADA** — não editar à mão. Gerada por `support_profile_text()` "
         "em `tests/node_identity_intrafamiliar_test.cpp` a partir de "
         "`support_probes()` (27 famílias) e conferida por "
         "`tools/check_support_profile.py` (ctest `support_profile_generated`): "
         "regenera e faz diff contra este arquivo, falhando em drift. "
         "Regeneração offline: "
         "`python3 tools/check_support_profile.py --exe <symmath_contract_core> "
         "--profile docs/architecture/node_support_profile.md --record`.\n\n";
  out += "Escopo mínimo de D-20: construction, validation, equality, hashing, "
         "cloning, printing, serialization, substitution, differentiation, "
         "integration e numeric_eval. `PASS`/`FAIL` para os oito primeiros; "
         "`Implemented`/`Unsupported` para differentiation (derivada não-nula) "
         "e numeric_eval (`n_value(., 10)` ok); o status de `integrate` "
         "(`integration_status_name`) para integration. Determinístico: sem "
         "data, revisão ou aleatoriedade.\n\n";
  for (const SupportProbe& p : support_probes()) {
    Expression cloned(p.node);
    Expression moved = std::move(cloned);
    const auto round_trip = deserialize_expression(serialize_expression(p.node));
    const IntegrationStatus integrated = integrate(p.node, x).status;
    const bool numeric_ok = ok(n_value(p.node, 10));
    const bool diff_ok = !differentiate(p.node, x).is_null();
    out += "## " + std::string(p.family) + "\n";
    out += "- construction: " + cell(!p.node.is_null()) + "\n";
    out += "- validation: " + cell(node_invariants_hold(p.node)) + "\n";
    out += "- equality: " + cell(expr_equal(p.node, p.node)) + "\n";
    out += "- hashing: " +
           cell(expression_hash(p.node) == expression_hash(p.node) &&
                expression_hash(moved) == expression_hash(p.node)) +
           "\n";
    out += "- cloning: " + cell(moved == p.node && cloned.is_null()) + "\n";
    out += "- printing: " + cell(!format(p.node).empty()) + "\n";
    out += "- serialization: " +
           cell(round_trip.has_value() && expr_equal(*round_trip, p.node)) + "\n";
    out += "- substitution: " +
           cell(expr_equal(substitute(p.node, symbol("z"), N(5)), p.node)) + "\n";
    out += "- differentiation: " + std::string(diff_ok ? "Implemented" : "Unsupported") + "\n";
    out += "- integration: " + std::string(integration_status_name(integrated)) + "\n";
    out += "- numeric_eval: " + std::string(numeric_ok ? "Implemented" : "Unsupported") + "\n\n";
  }
  out += "## Residual (sem representante)\n\n";
  out += "Identidades registradas em `all_node_descriptors()` sem representante "
         "em `support_probes()` — nenhuma seção acima as afirma (27 + 6 = 33 "
         "descritores): ";
  for (std::size_t i = 0; i < sizeof(kResidualIdentities) / sizeof(kResidualIdentities[0]); ++i) {
    out += "`";
    out += kResidualIdentities[i];
    out += "`";
    out += (i + 1 == sizeof(kResidualIdentities) / sizeof(kResidualIdentities[0])) ? ". " : ", ";
  }
  out += "(a probe `logic.conditional` cobre apenas LogicalOp via `cond_and`; "
         "`numeric.special_function`, `linear_algebra.tensor` e `quantum.*` são "
         "reservados, não construtíveis). Estender `support_probes()` com um "
         "representante novo regera o perfil inteiro — é o caminho, não editar "
         "este arquivo.\n";
  return out;
}

void test_support_profile_gerado() {
  const std::string text = support_profile_text();
  check(text.rfind("# Perfil de suporte por NodeIdentity", 0) == 0,
        "perfil gerado: começa pelo título gerado");
  check(text.find("não editar à mão") != std::string::npos,
        "perfil gerado: cabeçalho marca o artefato como gerado");
  const std::vector<SupportProbe> probes = support_probes();
  check(probes.size() == 27, "perfil gerado: harness T-05 tem 27 famílias");
  check(all_node_descriptors().size() ==
            probes.size() + sizeof(kResidualIdentities) / sizeof(kResidualIdentities[0]),
        "perfil gerado: 27 probes + residuais = todos os descritores (33)");
  static constexpr const char* kOps[] = {"construction", "validation", "equality", "hashing",
                                         "cloning",     "printing",    "serialization",
                                         "substitution", "differentiation", "integration",
                                         "numeric_eval"};
  for (const SupportProbe& p : probes) {
    const std::string header = "## " + std::string(p.family) + "\n";
    const std::size_t at = text.find(header);
    check(at != std::string::npos, ("perfil gerado: seção de " + std::string(p.family)).c_str());
    if (at == std::string::npos) continue;
    const std::size_t end = text.find("\n## ", at + header.size());
    const std::string section = text.substr(at, end == std::string::npos ? std::string::npos : end - at);
    for (const char* op : kOps)
      check(section.find("- " + std::string(op) + ": ") != std::string::npos,
            ("perfil gerado: " + std::string(p.family) + " tem " + op).c_str());
    for (const char* core_op : {"construction", "validation", "equality", "hashing", "cloning",
                                "printing", "serialization", "substitution"})
      check(section.find(std::string("- ") + core_op + ": PASS") != std::string::npos,
            ("perfil gerado: " + std::string(p.family) + " " + core_op + " é PASS").c_str());
    check(section.find(std::string("- differentiation: ") +
                           (p.diff_expected ? "Implemented" : "Unsupported")) != std::string::npos,
          ("perfil gerado: differentiation de " + std::string(p.family) + " é o status MEDIDO").c_str());
    check(section.find(std::string("- integration: ") + integration_status_name(p.integrate_expected)) !=
              std::string::npos,
          ("perfil gerado: integration de " + std::string(p.family) + " é o status MEDIDO").c_str());
    check(section.find(std::string("- numeric_eval: ") +
                           (p.numeric_expected ? "Implemented" : "Unsupported")) != std::string::npos,
          ("perfil gerado: numeric_eval de " + std::string(p.family) + " é o status MEDIDO").c_str());
  }
  const std::size_t residual_at = text.find("## Residual (sem representante)");
  check(residual_at != std::string::npos, "perfil gerado: seção de residuais presente");
  if (residual_at != std::string::npos) {
    for (const char* name : kResidualIdentities)
      check(text.find(name, residual_at) != std::string::npos,
            ("perfil gerado: residual lista " + std::string(name)).c_str());
  }
}

static int symmath_suite_node_identity_intrafamiliar() {
  std::cout << "SymMath " << symmath_version() << " — modulo node-identity-intrafamiliar\n";
  scenario("limit_binder", test_limit_binder);
  scenario("substitute_sem_captura_e_involucros", test_substitute_sem_captura_e_involucros);
  scenario("node_category_e_n_evaluate", test_node_category_e_n_evaluate);
  scenario("differentiate_complex_e_integral_definida", test_differentiate_complex_e_integral_definida);
  scenario("sum_product_infinito_e_duplicata", test_sum_product_infinito_e_duplicata);
  scenario("integrate_definite_bordas_invertidas", test_integrate_definite_bordas_invertidas);
  scenario("logica_e_sinal", test_logica_e_sinal);
  scenario("groebner_e_integral_aproximada", test_groebner_e_integral_aproximada);
  scenario("hold_preservado_em_simplify", test_hold_preservado_em_simplify);
  scenario("ode_classify_e_special_derivative_sem_abort", test_ode_classify_e_special_derivative_sem_abort);
  scenario("beta_e_subst_var_com_binders", test_beta_e_subst_var_com_binders);
  scenario("linear_form_e_extended_pow_diretos", test_linear_form_e_extended_pow_diretos);
  scenario("node_category_parametrizado", test_node_category_parametrizado);
  scenario("hold_first_rest_em_simplify_e_transform", test_hold_first_rest_em_simplify_e_transform);
  scenario("logica_aninhada_e_recusa_nomeada_em_solve", test_logica_aninhada_e_recusa_nomeada_em_solve);
  scenario("apply_piecewise_pinoados_e_rootof_familias", test_apply_piecewise_pinoados_e_rootof_familias);
  scenario("head_e_headed_estrutural", test_head_e_headed_estrutural);
  scenario("rat_of_complex_e_hold_trig_e_product", test_rat_of_complex_e_hold_trig_e_product);
  scenario("matriz_de_suporte_pontos_chave", test_matriz_de_suporte_pontos_chave);
  scenario("identidades_intrafamiliares_sem_representante", test_identidades_intrafamiliares_sem_representante);
  scenario("auditoria_suporte_familias", test_auditoria_suporte_familias);
  scenario("support_matrix_gerada", test_support_matrix_gerada);
  scenario("support_profile_gerado", test_support_profile_gerado);
  return report("node-identity-intrafamiliar valida");
}

SYM_MATH_REGISTER("node_identity_intrafamiliar", "core", symmath_suite_node_identity_intrafamiliar)

// [Q-04] Emite `support_matrix_text()` entre marcadores, sem checagens:
// `tools/check_support_matrix.py` roda `symmath_contract_core
// support_matrix_emit` e extrai o texto entre os marcadores para diff contra
// o arquivo commitado. Família própria ("support_matrix") para NÃO rodar
// dentro de `contract_core` (que seleciona pela família "core").
int symmath_emit_support_matrix() {
  std::cout << "__SUPPORT_MATRIX_BEGIN__\n" << support_matrix_text()
            << "__SUPPORT_MATRIX_END__\n";
  return 0;
}

SYM_MATH_REGISTER("support_matrix_emit", "support_matrix", symmath_emit_support_matrix)

// [Q-08] Emite `support_profile_text()` entre marcadores, sem checagens:
// `tools/check_support_profile.py` roda `symmath_contract_core
// support_profile_emit` e extrai o texto para diff contra o perfil
// commitado. Família própria ("support_profile") para NÃO rodar dentro de
// `contract_core` (que seleciona pela família "core").
int symmath_emit_support_profile() {
  std::cout << "__SUPPORT_PROFILE_BEGIN__\n" << support_profile_text()
            << "__SUPPORT_PROFILE_END__\n";
  return 0;
}

SYM_MATH_REGISTER("support_profile_emit", "support_profile", symmath_emit_support_profile)
