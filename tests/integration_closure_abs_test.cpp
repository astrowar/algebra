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
void scenario_diff_alta_ordem_normalizada() {
  const auto r = differentiate(make_fn(FnKind::Exp, {make_pow(X(), number(2))}), X(), 2);
  check(ok(r), "[closure-abs] differentiate(exp(x^2),x,2) resolve");
  check(format(value_of(r)).size() < 100 &&
            format(value_of(r)).find("exp(pow(x,2))") != std::string::npos,
        "[closure-abs] 2a derivada em forma coletada (sem arvore aninhada exponencial)");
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
  scenario("cosh_feliz", scenario_cosh_feliz);
  return report("integration-closure-abs valida a guarda de nulidade da orbita");
}

SYM_MATH_REGISTER("integration_closure_abs", "calculus", symmath_suite_integration_closure_abs)
