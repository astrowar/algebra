// integration_closure_abs — regressao do trap encontrado pelo gerador
// combinatorio tools/repl_gen_mutate.py (--mode gen --depth 2):
//   intg(abs(x)*cosh(x),x) abortava (SIGABRT) — differentiate() devolve null
//   (D de abs em 0 indecidivel) e next_orbit_element em integ_closure.cpp
//   alimentava expand(null) -> trap "type() sobre Expression nula".
// Correto: ausencia honesta (Unevaluated), nunca abort. Controle: cosh(x)
// sozinho continua fechando.
#include "harness.hpp"

#include <symmath/calculus/differentiate.hpp>
#include <symmath/calculus/integrate.hpp>
#include <symmath/calculus/series.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/format.hpp>

// [R1/R2] Pin direto das unidades internas tocadas: Coord AtomId-keyed
// (calculus/integ_closure.hpp) e a face zero-copy args_view (internal/ast_args.hpp).
// calc_detail::confirms_antiderivative: re-verifica a primitiva publicada por derivação
// (mesmo oráculo que integrate() usa para publicar — precedente integration_campaign).
#include "calculus/calc_detail.hpp"
#include "calculus/integ_closure.hpp"
#include "calculus/integ_trigpow.hpp"  // calc_integ::power_basis_equal (produto-soma)
#include "internal/ast_args.hpp"

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

void scenario_abs_cosh_nao_aborta() {
  const IntegrationResult r =
      integrate(make_mul({make_fn(FnKind::Abs, {X()}), make_fn(FnKind::Cosh, {X()})}), X());
  check(!r.resolved() && r.status == IntegrationStatus::Unevaluated,
        "[closure-abs] intg(abs(x)*cosh(x),x) => Unevaluated honesto (antes: abort SIGABRT)");
}

// Bug #2 (gerador --funcs all, depth 2): intg(arcsin(cos(x)),x) levava >20s
// (ibp_alone_row sem guard de argumento afim: residual x·du disparava busca
// exponencial). Agora: Unevaluated rapido (guard affine_shape).
void scenario_arcsin_cos_nao_travando() {
  const IntegrationResult r =
      integrate(make_fn(FnKind::ArcSin, {make_fn(FnKind::Cos, {X()})}), X());
  check(!r.resolved() && r.status == IntegrationStatus::Unevaluated,
        "[closure-abs] intg(arcsin(cos(x)),x) => Unevaluated rapido (antes: >20s)");
}

// Bug #3 (gerador random, depth 3): taylor(1/exp(x^2),x,0,3) levava >30s —
// laurent_terms pedia order+2*kMaxOrder=131 coeficientes de h. Agora:
// 1 - x^2 + O(x^3) rapido.
void scenario_taylor_reciprocal_exp() {
  const SeriesData d = taylor(make_pow(make_fn(FnKind::Exp, {make_pow(X(), number(2))}), number(-1)),
                              X(), 3);
  check(d.failure == FailureKind::None &&
            format(d.expression) == "add(1,mul(-1,pow(x,2)),O(pow(x,3)))",
        "[closure-abs] taylor(1/exp(x^2),x,0,3) = 1 - x^2 + O(x^3) rapido (antes: >30s)");
}

// Bug #4 (gerador random): diff(exp(x^2),x,10) levava 6s e ordem 20 estourava
// 20s — apply_order incorporava a arvore anterior inteira a cada passo.
// Normalizacao expand() por passo: ordem 35 em ~0,03s, forma coletada.
// (Tempo não é asserido aqui — sem relógio no harness; o pin é a forma/fechamento
// das ordens altas 20 e 35 que o comentário anuncia, não só a ordem 2.)
void scenario_diff_alta_ordem_normalizada() {
  const Expression exp_x2 = make_fn(FnKind::Exp, {make_pow(X(), number(2))});
  const auto r2 = differentiate(exp_x2, X(), 2);
  check(ok(r2), "[closure-abs] differentiate(exp(x^2),x,2) resolve");
  check(format(value_of(r2)).size() < 100 &&
            format(value_of(r2)).find("exp(pow(x,2))") != std::string::npos,
        "[closure-abs] 2a derivada em forma coletada (sem arvore aninhada exponencial)");
  const auto r20 = differentiate(exp_x2, X(), 20);
  check(ok(r20) && format(value_of(r20)).find("exp(pow(x,2))") != std::string::npos,
        "[closure-abs] ordem 20 fecha em forma coletada com fator exp(x^2) (antes: >20s)");
  const auto r35 = differentiate(exp_x2, X(), 35);
  check(ok(r35) && format(value_of(r35)).find("exp(pow(x,2))") != std::string::npos &&
            format(value_of(r35)) != format(value_of(r2)),
        "[closure-abs] ordem 35 fecha em forma coletada com fator exp(x^2) (antes: estourava)");
}

// Bug #5 (gerador --mode bound, seed 103): intg(arcsin(x)*cosh(x),x) pendurava
// >8s. Raiz: pick_liate escolhia u = (1-x^2)^(-3/2) (Radicate < Trig) e du
// aumentava o expoente negativo (-3/2 -> -5/2 -> ... -> -15/2, coeficientes
// 105/945/135135). Agora: radical de expoente negativo nunca e' u; recusa
// honesta Unevaluated rapida. Mesma familia: arccos*exp/cos, arcsin*exp/cos.
void scenario_arcsin_cosh_nao_travando() {
  const auto refused = [](const Expression& integrand) {
    const IntegrationResult r = integrate(integrand, X());
    return !r.resolved() && r.status == IntegrationStatus::Unevaluated;
  };
  check(refused(make_mul({make_fn(FnKind::ArcSin, {X()}), make_fn(FnKind::Cosh, {X()})})),
        "[closure-abs] intg(arcsin(x)*cosh(x),x) => Unevaluated rapido (antes: >8s)");
  check(refused(make_mul({make_fn(FnKind::ArcCos, {X()}), make_fn(FnKind::Cosh, {X()})})),
        "[closure-abs] intg(arccos(x)*cosh(x),x) => Unevaluated rapido (antes: >8s)");
  check(refused(make_mul({make_fn(FnKind::ArcSin, {X()}), make_fn(FnKind::Exp, {X()})})),
        "[closure-abs] intg(arcsin(x)*exp(x),x) => Unevaluated rapido (antes: hang)");
  check(refused(make_mul({make_fn(FnKind::ArcSin, {X()}), make_fn(FnKind::Cos, {X()})})),
        "[closure-abs] intg(arcsin(x)*cos(x),x) => Unevaluated rapido (antes: hang)");
  const IntegrationResult def = integrate_definite(
      make_mul({make_fn(FnKind::ArcSin, {X()}), make_fn(FnKind::Cosh, {X()})}),
      IteratedRange{X(), number(0), number(1)});
  check(!def.resolved(), "[closure-abs] intg(arcsin(x)*cosh(x),x,0,1) => sem primitiva (antes: hang)");
}

// Linhas G&R §2.81–2.83 (transcricoes/pagina_0290–0291.md): (arcsin(x/a))^n
// (2.811/2.812), x^n·arcsin/arccos (2.831/2.832, via ∫x^{n+1}/√(a²−x²)) e
// arctan(c·x)/arctan(x/a) (2.822.1). Antes: tudo recusava.
// Cada caso é re-verificado por diferenciação (confirms_antiderivative), não só por status.
void scenario_gr_arcsin_powers() {
  const auto closed = [](const Expression& integrand) {
    const IntegrationResult r = integrate(integrand, X());
    return r.resolved() && r.status == IntegrationStatus::Closed &&
           calc_detail::confirms_antiderivative(integrand, r.value, X());
  };
  check(closed(make_pow(make_fn(FnKind::ArcSin, {X()}), number(3))),
        "[gr] intg(arcsin(x)^3,x) => Closed (2.811)");
  check(closed(make_pow(make_fn(FnKind::ArcCos, {X()}), number(3))),
        "[gr] intg(arccos(x)^3,x) => Closed (2.812)");
  check(closed(make_pow(make_fn(FnKind::ArcSin, {make_mul({rational(1, 2), X()})}), number(3))),
        "[gr] intg(arcsin(x/2)^3,x) => Closed (2.811 com a=2)");
  check(closed(make_mul({X(), make_fn(FnKind::ArcSin, {X()})})),
        "[gr] intg(x*arcsin(x),x) => Closed (2.831)");
  check(closed(make_mul({make_pow(X(), number(2)), make_fn(FnKind::ArcSin, {X()})})),
        "[gr] intg(x^2*arcsin(x),x) => Closed (2.831)");
  check(closed(make_mul({make_pow(X(), number(2)), make_pow(make_add({number(1), make_mul({number(-1), make_pow(X(), number(2))})}), rational(-1, 2))})),
        "[gr] intg(x^2/sqrt(1-x^2),x) => Closed (residuo 2.831)");
  check(closed(make_fn(FnKind::ArcTan, {make_mul({X(), make_pow(symbol("a"), number(-1))})})),
        "[gr] intg(arctan(x/a),x) => Closed (2.822.1)");
}

// §2.85x (pagina_0294.md): arctan(x)/(α+βx)² (2.855), x·arctan(x)/√(1−x²)
// (2.858), x²·arctan(x)/(1+x²) (2.856.2), arctan(x)/√(a+bx²)³ com a<b (2.859).
// §2.15x: exp(a·x²+b·x+c) por quadrado completo (erf p/ a<0, erfi p/ a>0).
// Cada caso é re-verificado por diferenciação (confirms_antiderivative), não só por status.
void scenario_gr_arctan_and_erfi() {
  const auto closed = [](const Expression& integrand) {
    const IntegrationResult r = integrate(integrand, X());
    return r.resolved() && r.status == IntegrationStatus::Closed &&
           calc_detail::confirms_antiderivative(integrand, r.value, X());
  };
  const auto arctan_x = make_fn(FnKind::ArcTan, {X()});
  check(closed(make_mul({arctan_x, make_pow(make_add({number(1), X()}), rational(-2, 1))})),
        "[gr] intg(arctan(x)/(1+x)^2,x) => Closed (2.855)");
  check(closed(make_mul({X(), arctan_x, make_pow(make_add({number(1), make_mul({number(-1), make_pow(X(), number(2))})}), rational(-1, 2))})),
        "[gr] intg(x*arctan(x)/sqrt(1-x^2),x) => Closed (2.858)");
  check(closed(make_mul({make_pow(X(), number(2)), arctan_x, make_pow(make_add({number(1), make_pow(X(), number(2))}), rational(-1, 1))})),
        "[gr] intg(x^2*arctan(x)/(1+x^2),x) => Closed (2.856.2)");
  check(closed(make_mul({arctan_x, make_pow(make_add({number(1), make_mul({number(4), make_pow(X(), number(2))})}), rational(-3, 2))})),
        "[gr] intg(arctan(x)/sqrt(1+4*x^2)^3,x) => Closed (2.859 a<b)");
  check(closed(make_fn(FnKind::Exp, {make_pow(X(), number(2))})),
        "[gr] intg(exp(x^2),x) => Closed via erfi (2.15x)");
  check(closed(make_fn(FnKind::Exp, {make_add({make_pow(X(), number(2)), make_mul({number(2), X()})})})),
        "[gr] intg(exp(x^2+2*x),x) => Closed via erfi (quadrado completo)");
  check(closed(make_fn(FnKind::Exp, {make_mul({number(-2), make_pow(X(), number(2))})})),
        "[gr] intg(exp(-2*x^2),x) => Closed via erf (2.15x)");
  check(closed(make_fn(FnKind::Erfi, {X()})),
        "[gr] intg(erfi(x),x) => Closed (primitiva erfi)");
}

// [R2] args_view() deve reproduzir args() exatamente (ordem e valores) sem
// materializar vector<Expression> — e sobreviver à origem (NodePtr próprio).
void scenario_args_view_matches_args() {
  const Expression null_expr;
  check(args_view(null_expr).empty() && args_view(null_expr).size() == 0 &&
            args_view(null_expr)[0].is_null() && args_view(null_expr).begin() == args_view(null_expr).end(),
        "[R2] args_view(null) é vazio e indexação fora do domínio é nula");
  const Expression leaf = number(3);
  check(args_view(leaf).empty(), "[R2] args_view(folha) é vazio");
  const Expression expr = make_add({X(), symbol("y"), number(1)});
  const std::vector<Expression> materialized = expr.args();
  std::vector<Expression> collected;
  for (const Expression arg : args_view(expr)) collected.push_back(arg);
  check(collected.size() == materialized.size(), "[R2] args_view visita o mesmo nº de operandos que args()");
  bool same_order = collected.size() == materialized.size();
  for (std::size_t i = 0; same_order && i < collected.size(); ++i)
    same_order = collected[i] == materialized[i] && args_view(expr)[i] == materialized[i];
  check(same_order, "[R2] args_view preserva ordem e valores de args() (Add)");
  const Expression pow_expr = make_pow(X(), number(2));
  check(args_view(pow_expr).size() == 2 && args_view(pow_expr)[0] == X() &&
            args_view(pow_expr)[1] == number(2),
        "[R2] args_view(Pow) = {x, 2}");
  Expression owner = make_mul({X(), symbol("z")});
  args_range view = args_view(owner);
  owner = Expression();   // solta o handle original: a visão mantém o nó vivo
  check(view.size() == 2 && view[0] == X() && view[1] == symbol("z"),
        "[R2] args_view sobrevive à destruição do Expression de origem (NodePtr próprio)");
}

// [R1] Coord agora é flat_ordered_map<AtomId, Rational, AtomKeyLess> (ordem por
// conteúdo, não por id de inserção): as primitivas de fechamento devem continuar
// exatas — provadas por resíduo d/dx(F)-f == 0 canônico, não por forma textual.
void scenario_closure_coord_atomid_residuals() {
  const auto residuo_zero = [](const Expression& integrand) {
    const auto primitive = calc_integ::closure_antiderivative(integrand, X());
    if (!primitive) return false;
    const Expression residuo = simplify(differentiate(*primitive, X()) - integrand);
    const auto q = residuo.try_rational();
    return q.has_value() && q->is_zero();
  };
  check(residuo_zero(make_mul({make_fn(FnKind::Exp, {X()}), make_fn(FnKind::Cos, {X()})})),
        "[R1] closure_antiderivative(exp(x)*cos(x),x) fecha com resíduo zero");
  check(residuo_zero(make_mul({make_fn(FnKind::Exp, {X()}), make_fn(FnKind::Sin, {X()})})),
        "[R1] closure_antiderivative(exp(x)*sin(x),x) fecha com resíduo zero");
  // cosh(x) NÃO é caso de closure_antiderivative: o gate has_exp_fn_family
  // (exp-family) o exclui — integrate() o fecha por linha direta; ver cosh_feliz.
  check(residuo_zero(make_mul({X(), make_fn(FnKind::Exp, {X()})})),
        "[R1] closure_antiderivative(x*exp(x),x) fecha com resíduo zero");
  // ausências continuam honestas: D de abs é indecidível (guarda pré-existente).
  check(!calc_integ::closure_antiderivative(
            make_mul({make_fn(FnKind::Abs, {X()}), make_fn(FnKind::Cosh, {X()})}), X()),
        "[R1] closure_antiderivative(abs(x)*cosh(x),x) segue recusando (nullopt)");
}

// G&R 2.859 com a>b (antes: recusa honesta; a<b já fechava). Derivação: partes com
// ∫dx/(a+bx²)^(3/2)=x/(a·√(a+bx²)) + t=√(a+bx²) no resíduo →
// x·arctan(x)/(a·√(a+bx²)) - (1/(2a·√(a-b)))·(log|√(a+bx²)-√(a-b)| - log(√(a+bx²)+√(a-b))).
// Sinal MENOS no termo log (a transcrição em docs/reference/transcricoes/pagina_0294.md
// traz +, refutado por derivação numérica/simbólica). Cada caso abaixo é re-verificado
// por diferenciação (confirms_antiderivative), não só por status Closed.
void scenario_gr_2859_a_gt_b() {
  const auto verified_closed = [](const Expression& integrand) {
    const IntegrationResult r = integrate(integrand, X());
    return r.resolved() && r.status == IntegrationStatus::Closed &&
           calc_detail::confirms_antiderivative(integrand, r.value, X());
  };
  const auto refused = [](const Expression& integrand) {
    const IntegrationResult r = integrate(integrand, X());
    return !r.resolved() && r.status == IntegrationStatus::Unevaluated;
  };
  const auto arctan_cubed = [](const Expression& a, const Expression& b) {
    return make_mul({make_fn(FnKind::ArcTan, {X()}),
                     make_pow(make_add({a, make_mul({b, make_pow(X(), number(2))})}),
                              rational(-3, 2))});
  };
  check(verified_closed(arctan_cubed(number(4), number(1))),
        "[gr] intg(arctan(x)/sqrt(4+x^2)^3,x) => Closed verificado por derivação (2.859 a>b)");
  check(verified_closed(arctan_cubed(number(9), number(4))),
        "[gr] intg(arctan(x)/sqrt(9+4*x^2)^3,x) => Closed verificado por derivação (2.859 a>b)");
  check(verified_closed(arctan_cubed(number(5), number(1))),
        "[gr] intg(arctan(x)/sqrt(5+x^2)^3,x) => Closed verificado por derivação (2.859 a-b=4 quadrado perfeito)");
  check(verified_closed(arctan_cubed(rational(3, 2), rational(1, 2))),
        "[gr] intg(arctan(x)/sqrt(3/2+x^2/2)^3,x) => Closed verificado por derivação (2.859 a,b racionais)");
  check(verified_closed(arctan_cubed(number(1), number(4))),
        "[gr] intg(arctan(x)/sqrt(1+4*x^2)^3,x) => Closed verificado por derivação (2.859 a<b, controle)");
  check(refused(arctan_cubed(number(2), number(2))),
        "[gr] intg(arctan(x)/sqrt(2+2*x^2)^3,x) => recusa honesta (2.859 a==b fora da linha)");
  check(refused(arctan_cubed(number(4), number(-1))),
        "[gr] intg(arctan(x)/sqrt(4-x^2)^3,x) => recusa honesta (2.859 exige b>0)");
}

// Pares cruzados em produto-soma sao SEMPRE em Sin: cos(x)sin(y) =
// 1/2[sin(x+y) - sin(x-y)] (usar kinds[0] dava 1/2[cos(x+y)-cos(x-y)] = -sin x sin y).
void scenario_produto_soma_pares_cruzados() {
  CanonBudget budget{4096};
  const Expression x = X();
  const Expression y = symbol("y");
  const Expression cos_x_sin_y = make_mul({make_fn(FnKind::Cos, {x}), make_fn(FnKind::Sin, {y})});
  const Expression expected =
      make_mul({rational(1, 2),
                make_add({make_fn(FnKind::Sin, {make_add({x, y})}),
                          make_mul({number(-1), make_fn(FnKind::Sin, {make_add({x, make_mul({number(-1), y})})})})})});
  check(calc_integ::power_basis_equal(cos_x_sin_y, expected, budget),
        "[produto-soma] cos(x)*sin(y) = 1/2[sin(x+y) - sin(x-y)]");
  const Expression sin_x_cos_y = make_mul({make_fn(FnKind::Sin, {x}), make_fn(FnKind::Cos, {y})});
  const Expression expected_sin_cos =
      make_mul({rational(1, 2),
                make_add({make_fn(FnKind::Sin, {make_add({x, y})}),
                          make_fn(FnKind::Sin, {make_add({x, make_mul({number(-1), y})})})})});
  check(calc_integ::power_basis_equal(sin_x_cos_y, expected_sin_cos, budget),
        "[produto-soma] sin(x)*cos(y) = 1/2[sin(x+y) + sin(x-y)]");
}

void scenario_cosh_feliz() {
  const IntegrationResult r = integrate(make_fn(FnKind::Cosh, {X()}), X());
  check(r.resolved() && r.status == IntegrationStatus::Closed,
        "[closure-abs] controle: intg(cosh(x),x) continua Closed");
}

}  // namespace

static int symmath_suite_integration_closure_abs() {
  std::cout << "SymMath — CLOSURE ABS (D indecidivel nao vira trap)\n";
  scenario("abs_cosh_nao_aborta", scenario_abs_cosh_nao_aborta);
  scenario("arcsin_cos_nao_travando", scenario_arcsin_cos_nao_travando);
  scenario("taylor_reciprocal_exp", scenario_taylor_reciprocal_exp);
  scenario("diff_alta_ordem_normalizada", scenario_diff_alta_ordem_normalizada);
  scenario("arcsin_cosh_nao_travando", scenario_arcsin_cosh_nao_travando);
  scenario("gr_arcsin_powers", scenario_gr_arcsin_powers);
  scenario("gr_arctan_and_erfi", scenario_gr_arctan_and_erfi);
  scenario("gr_2859_a_gt_b", scenario_gr_2859_a_gt_b);
  scenario("cosh_feliz", scenario_cosh_feliz);
  scenario("produto_soma_pares_cruzados", scenario_produto_soma_pares_cruzados);
  scenario("args_view_matches_args", scenario_args_view_matches_args);
  scenario("closure_coord_atomid_residuals", scenario_closure_coord_atomid_residuals);
  return report("integration-closure-abs valida a guarda de nulidade da orbita");
}

SYM_MATH_REGISTER("integration_closure_abs", "calculus", symmath_suite_integration_closure_abs)
