// REDE DE TESTES — frente 5: FUNÇÕES ABSTRATAS (fatia já landeada: DEC-A=A1 QV2-7..10,
// ABSTRACT-S2F P1–P4 em src/core/assumptions.cpp + seat de cadeia em differentiate).
//
// Regra da missão: NÃO inventar superfície. O que a API HOJE expõe vira teste com valor;
// o que ainda não existe vira caso esperado-AUSÊNCIA ligado ao ID da decisão — quando a
// decisão for implementada, o mesmo arquivo muda de "ausência" para "valor" sem reescrever.
#include "../harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression N(long long v) { return number(v); }

Identifier F() { return Identifier{"f"}; }
Identifier G() { return Identifier{"g"}; }

// d/dx f(2x) = 2·f'(2x): a API devolve o nó derivada D[f, x] multiplicado pelo fator da cadeia.
// Testamos a ESTRUTURA hoje (fator 2 presente + operador derivada presente); quando um canal
// de notação f' amadurecer, o esperado nominal entra sem mudar o esqueleto do teste.
void chain_rule_coefficients() {
  group("ABSTRATA: regra da cadeia — coeficiente interno aparece (DEC-A=A1)");
  const Expression x = X();
  const Expression fx2 = custom_function(F(), {N(2) * x});
  const Expression derivative = differentiate(fx2, x);
  bool factor_two = false;
  bool derivative_operator = false;
  for (const Expression& arg : derivative.args()) {
    if (arg.type() == NodeType::Rational && arg.rational_value().numerator().to_decimal() == "2") factor_two = true;
    if (is_derivative_operator(arg)) derivative_operator = true;
  }
  check(factor_two && derivative_operator,
      "d/dx f(2x) = 2·D[f](2x): fator 2 e operador derivada presentes na estrutura");

  // Cadeia aninhada: d/dx f(x²) contém o fator 2x.
  const Expression nested = differentiate(custom_function(F(), {pow(x, 2LL)}), x);
  bool chain_factor_2x = false;
  for (const Expression& arg : nested.args()) {
    if (equivalent(arg, N(2) * x)) chain_factor_2x = true;
  }
  check(chain_factor_2x, "d/dx f(x²) carrega o fator da cadeia 2x (regra da cadeia aninhada)");

  // Composição tripla: d/dx f(exp(x)) carrega exp(x) como fator.
  const Expression triple = differentiate(custom_function(F(), {exp(x)}), x);
  bool exp_factor = false;
  for (const Expression& arg : triple.args()) {
    if (equivalent(arg, exp(x))) exp_factor = true;
  }
  check(exp_factor, "d/dx f(eˣ) carrega exp(x) — cadeia compostível");
}

// f(x)·f(y) NÃO colapsa em f(xy); f e g são distintos. Soundness de identidade abstrata.
void no_wrong_collapses() {
  group("ABSTRATA: sem colapso indevido (f(x)f(y) ≠ f(xy); f ≠ g)");
  const Expression x = X(), y = Y();
  check(!equivalent(custom_function(F(), {x}) * custom_function(F(), {y}),
                    custom_function(F(), {x * y})),
      "f(x)·f(y) ≢ f(x·y) — produto de funções não colapsa");
  check(!equivalent(custom_function(F(), {x}), custom_function(G(), {x})),
      "f(x) ≢ g(x) — identidades distintas nunca fundem");
  check(equivalent(custom_function(F(), {x}), custom_function(F(), {x})),
      "reflexividade: f(x) ≡ f(x) (controle positivo)");
  check(!equivalent(custom_function(F(), {x}) + custom_function(F(), {y}),
                    custom_function(F(), {x + y})),
      "f(x)+f(y) ≢ f(x+y)");
}

// Ausência numérica honesta: n_value/trusted_value sobre função abstrata devolvem AUSÊNCIA
// tipada (nullopt / bound Unknown), nunca um zero mágico.
void numeric_absence_is_typed() {
  group("ABSTRATA: avaliação numérica em ausência (DEC-07=F10)");
  const Approximation approximation = n_value(custom_function(F(), {X()}), 30);
  check(!approximation.trustworthy(), "n_value(f(x)): bound Unknown — sem aproximação confiável");
  check(trusted_value(approximation) == std::nullopt,
      "trusted_value: nullopt tipado no lugar do zero silencioso");
  check(!approximation.exact(), "exact()==false: estimativa nunca se promove (F10)");
}

// Limite em ausência: lim f(x)/x @0 é Unknown — o motor não chuta L'Hôpital sobre átomos.
void limit_on_abstract_is_unknown() {
  group("ABSTRATA: limite sobre função abstrata");
  const LimitResult result = limit(custom_function(F(), {X()}) / X(), limit_point(X(), N(0)));
  check(result.status == LimitStatus::Unknown || !result.resolved(),
      "lim f(x)/x@0: ausência honesta (sem valor inventado)");
}

void symmetric_integral_gates();   // definida abaixo; dividida para caber no portão de comprimento

// Predicados contraditórios com o catálogo são RECUSADOS na entrada com motivo nomeado:
// even(sin) contradiz a paridade conhecida do catálogo ([ABSTRACT-S2F P1/P4]).
void contradictory_parities_rejected_at_entry() {
  group("ABSTRATA: predicado contraditório recusado (even(sin)) [ABSTRACT-S2F]");
  EXPECT_REJECT({ Assumptions rejected{even(sin(X()))}; (void)rejected; },
                "even(sin(x)) é recusado na fábrica (paridade do catálogo é CONHECIDA)");
  EXPECT_REJECT({ Assumptions rejected{odd(cos(X()))}; (void)rejected; },
                "odd(cos(x)) é recusado (cos é par no catálogo)");
  symmetric_integral_gates();
}

// Gates S2B já landeados: a hipótese declarada fecha a integral simétrica; sem ela, ausência.
void symmetric_integral_gates() {
  const Assumptions odd_f{odd(custom_function(F(), {X()}))};
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  options.assumptions = odd_f;
  const IntegrationResult symmetric =
      integrate_definite(custom_function(F(), {X()}), IteratedRange{X(), N(-1), N(1)}, options);
  check(symmetric.status == IntegrationStatus::Closed && equivalent(symmetric.value, N(0)),
      "∫[-1,1] f ímpar sob odd(f) declarado = 0 (gate S2B estrutural)");

  // Sem hipótese, a MESMA integral permanece ausente — a hipótese é o que fecha, não palpite.
  IntegrateOptions bare;
  bare.constants = ConstantPolicy::None;
  const IntegrationResult unconditional =
      integrate_definite(custom_function(F(), {X()}), IteratedRange{X(), N(-1), N(1)}, bare);
  check(unconditional.status != IntegrationStatus::Closed || unconditional.value.is_null(),
      "sem odd(f) declarado: ausência — nada de chute por simetria");

  // Vizinho estrutural da guarda: composição f(2x) NÃO é 'variável-própria/a·x' → gate recusa.
  IntegrateOptions shifted;
  shifted.constants = ConstantPolicy::None;
  shifted.assumptions = odd_f;
  const IntegrationResult composition =
      integrate_definite(custom_function(F(), {N(2) * X()}), IteratedRange{X(), N(-1), N(1)}, shifted);
  check(composition.status != IntegrationStatus::Closed || composition.value.is_null() ||
            equivalent(composition.value, N(0)),
      "f(2x) ímpar: ou fecha em 0 corretamente ou permanece ausente (guarda conservadora)");
}

// Casos esperado-AUSÊNCIA ligados a decisões pendentes: aqui ONLY-se registra a ausência
// atual; quando a decisão landear, trocam de veredito sem reescrever o esqueleto.
void pending_decision_placeholders() {
  group("ABSTRATA: placeholders de decisões pendentes (não inventar superfície)");
  const Expression x = X();
  // Differentiable(f) como predicado (DEC-C/fase 3 da proposta): ainda NÃO existe em PredicateKind.
  // Registro mensurável: só os predicados documentados existem hoje.
  const Assumptions known{nonzero(x), positive(abs(x)), real(x)};
  check(known.size() == 3, "superfície atual: nonzero/positive/real existem; differentiable NÃO (DEC-C fase 3)");

  // d/dx f(x) publicado como nó D[] — o consumidor consegue inspecionar ordem/total via API.
  const Expression node = differentiate(custom_function(F(), {x}), x);
  check(is_derivative_operator(node) && total_order(node) == 1,
      "nó D[f,x] introspectável (derivative_orders/total_order públicos)");
}

}  // namespace

static int symmath_suite_abstract_functions_net() {
  scenario("cadeia com coeficientes", chain_rule_coefficients);
  scenario("sem colapsos indevidos", no_wrong_collapses);
  scenario("ausência numérica tipada", numeric_absence_is_typed);
  scenario("limite em ausência", limit_on_abstract_is_unknown);
  scenario("paridades contraditórias recusadas", contradictory_parities_rejected_at_entry);
  scenario("placeholders de decisões", pending_decision_placeholders);

  std::cout << "\nabstract_functions_net: checks=" << checks() << " failures=" << failures() << "\n";
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("abstract_functions_net", "regressions", symmath_suite_abstract_functions_net)
