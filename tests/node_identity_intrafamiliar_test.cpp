// node_identity_intrafamiliar — regressões da auditoria
// docs/NODEIDENTITY_INTFAMILIAR_AUDIT.md (NI-01..NI-24): binders (Limit/RootOf),
// captura em substitute, Hold/Inactive, node_category, n_evaluate sem UB,
// differentiate(Complex / Integral definida), Sum/Product −∞, Or em
// reduce_inequality_system, groebner sin(x)^0, sign_of, definite_integral.
#include "harness.hpp"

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
  check(!neg_inf.resolved(), "evaluate_sum com inferior −∞ não publica forma fechada");
  const SumOutcome dup = evaluate_sum_multi(
      symbol("k"), {SumRange{symbol("k"), N(0), N(1)}, SumRange{symbol("k"), N(0), N(1)}}, Assumptions{});
  check(dup.failure == FailureKind::InvalidArgument, "evaluate_sum_multi: índice duplicado recusado");
}

void test_integrate_definite_bordas_invertidas() {
  const Expression pole = make_pow(make_add({X(), make_mul({N(-1), rational(3, 2)})}), N(-1));
  const IntegrationResult reversed = integrate_definite(pole, IteratedRange{X(), N(2), N(1)});
  const IntegrationResult forward = integrate_definite(pole, IteratedRange{X(), N(1), N(2)});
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
  check(or_result.resolved() && or_result.pieces.size() == 2,
        "reduce_inequality_system consome peça Or (união de intervalos)");
  check(sign_of(approximate(Numeric{2.0})) == Sign::Positive, "sign_of(Approximate 2.0) é Positive");
  check(sign_of(pow(X(), rational(1, 3))) == Sign::Unknown,
        "sign_of(x^(1/3)) sem hipótese é Unknown (q ímpar ⇒ sinal da base)");
  check(sign_of(pow(X(), rational(2, 3))) == Sign::NonNegative,
        "sign_of(x^(2/3)) é NonNegative (q par)");
}

void test_groebner_e_integral_aproximada() {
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
            std::string(error_of(n_value(apply_function(lambda({Identifier{"x"}}, X()), {X()}), 10)).reason) ==
                "n_value: ApplyNotSupported",
        "n_value(Apply) recusa ApplyNotSupported (NI-19)");
  check(!ok(n_value(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), 10)) &&
            std::string(error_of(n_value(piecewise({{cond_greater(X(), N(0)), N(1)}}, N(0)), 10)).reason) ==
                "n_value: PiecewiseNotSupported",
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

}  // namespace

// [T-05] Auditoria automatizada de suporte por família (§17.5/D-20): probes
// construction/validation/equality/hash/clone/printing/serialization/
// substitution/differentiation/integration sobre um representante por família.
// Invariantes universais são assertados para TODOS; Differentiate/Integrate
// declaram status explícito (Implemented = Result ok; Unsupported = Result erro).
void test_auditoria_suporte_familias() {
  const Expression x = X(), y = Y();
  struct Probe { const char* family; Expression node; bool diff_expected; };
  const std::vector<Probe> probes{
      {"numeric.rational", rational(1, 2), true},   {"atomic.symbol", x, true},
      {"atomic.constant", pi(), true},              {"algebraic.add", add({x, y}), true},
      {"algebraic.pow", pow(x, N(2)), true},        {"functional.fn", sin(x), true},
      {"structural.list", list({x, N(1)}), false},  {"evaluation.hold", hold(HoldKind::All, {x}), false},
      {"evaluation.inactive", inactive(pow(x, N(2))), false},
      {"functional.lambda", lambda({Identifier{"x"}}, add({symbol(Identifier{"x"}), N(1)})), false},
      {"structural.piecewise", piecewise({{cond_greater(x, N(0)), N(1)}}, N(0)), false},
      {"logic.conditional", cond_and({cond_equal(x, N(0)), cond_greater(x, N(0))}), false},
      {"numeric.extended", positive_infinity(), true},
      {"numeric.complex", complex_number(x, N(1)), true},
      {"calculus.limit", limit_term(pow(x, N(2)), x), false},
      {"calculus.integral", integral_term(pow(symbol("t"), N(2)), symbol("t")), true},  // FTC: differentiate devolve Result ok
      {"calculus.sum", make_sum(x, symbol("k"), N(0), N(10)), false},
      {"calculus.derivative", derivative_term(y, {1}), false},
      {"linear_algebra.matrix", matrix_node({{x, y}, {N(1), N(2)}}), false}};
  for (const Probe& p : probes) {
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
    const IntegrationResult integrated = integrate(p.node, x);   // sem trap: qualquer status é declaração
    check(integrated.status == IntegrationStatus::Closed ||
              integrated.status == IntegrationStatus::Unevaluated ||
              integrated.status == IntegrationStatus::Divergent ||
              integrated.status == IntegrationStatus::Conditional ||
              integrated.status == IntegrationStatus::Unresolved,
          tag + ": integrate devolve status (sem trap)");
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
  scenario("auditoria_suporte_familias", test_auditoria_suporte_familias);
  return report("node-identity-intrafamiliar valida");
}

SYM_MATH_REGISTER("node_identity_intrafamiliar", "core", symmath_suite_node_identity_intrafamiliar)
