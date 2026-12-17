// algebraic_domain — [F4] pins do domínio AlgebraicNumber: radicais puros como citizens-first da
// solver layer, igualdade ESTRUTURAL (mínimo único + testemunho determinístico), recusas nomeadas.
// Cada pin cobre uma cláusula da spec §3.3 ou uma arbitragem registrada em
// docs/numeric_architecture_adaptation.md. Sem epsilon em nenhum ponto: comparação é exata.
#include "harness.hpp"

#include <symmath/solver/algebraic.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

Expression sqrt2()  { return make_pow(rational(2, 1), rational(1, 2)); }   // √2 = 2^(1/2)
Expression cbrt5()  { return make_pow(rational(5, 1), rational(1, 3)); }   // ∛5 = 5^(1/3)
Expression fourth_of_4() { return make_pow(rational(4, 1), rational(1, 4)); }  // 4^(1/4) == √2!

void scenario_reconhecimento_e_deflate() {
  const auto two_root = algebraic_from_expression(sqrt2());
  check(two_root.refusal == AlgebraicRefusal::Accepted && two_root.value.has_value(),
        "[F4] 2^(1/2) entra no domínio algébrico");
  check(two_root.value->polynomial() == std::vector<Integer>({Integer{-2}, Integer{0}, Integer{1}}),
        "[F4] mínimo de √2 é x²−2 (ascendente, inteiro, gcd=1, líder+)");

  // DEFLETE à forma mínima: 4^(1/4) é MATEMATICAMENTE √2 e chega ao MESMO testemunho — este é o
  // pin que dá sentido à igualdade estrutural entre geradores diferentes do mesmo número.
  const auto four_root = algebraic_from_expression(fourth_of_4());
  check(four_root.refusal == AlgebraicRefusal::Accepted &&
            algebraic_numbers_equal(*two_root.value, *four_root.value),
        "[F4] 4^(1/4) defla para √2: mesmo polinômio E mesmo isolamento ⇒ IGUAIS (exato)");

  const auto five_root = algebraic_from_expression(cbrt5());
  check(five_root.refusal == AlgebraicRefusal::Accepted &&
            !algebraic_numbers_equal(*two_root.value, *five_root.value),
        "[F4] √2 ≠ ∛5 — polinômios mínimos DIFERENTES provam números distintos (unicidade)");
}

void scenario_testemunho_deterministico() {
  const auto first = algebraic_from_expression(sqrt2()).value;
  const auto second = algebraic_from_expression(sqrt2()).value;
  check(first && second && first->equals(*second),
        "[F4] construção é função pura da entrada: mesma expressão ⇒ mesmo testemunho");
  if (!first || !second) return;
  // O intervalo realmente isola: lower < upper estrito (ordem por produto cruzado exato).
  check(first->lower() < first->upper(),
        "[F4] isolamento não-degenerado: lower < upper estrito");
}

void scenario_recusas_nomeadas() {
  // Base negativa: fora da raiz positiva canônica do domínio v1 → motivo nomeado.
  const auto negative_base = algebraic_from_expression(make_pow(rational(-4, 1), rational(1, 2)));
  check(negative_base.refusal == AlgebraicRefusal::BaseNaoPositiva,
        "[F4] base negativa é recusa NOMEADA 'base_nao_positiva'");
  // Forma composta/símbolo/racional simples: escopo v1 documentado → recusa nomeada.
  check(algebraic_from_expression(X()).refusal == AlgebraicRefusal::NaoRadicalPuro,
        "[F4] símbolo é recusa 'nao_radical_puro' (não é radical puro)");
  check(algebraic_from_expression(number(4)).refusal == AlgebraicRefusal::NaoRadicalPuro,
        "[F4] racional simples fica na API Rational — recusa 'nao_radical_puro'");
  const auto composite = algebraic_from_expression(
      make_add({make_pow(rational(2, 1), rational(1, 2)), number(1)}));
  check(composite.refusal == AlgebraicRefusal::NaoRadicalPuro,
        "[F4] raiz de SOMA está fora do escopo v1 — recusa nomeada, jamais palpite");
}

void scenario_ida_e_volta_ast() {
  const auto witness = algebraic_from_expression(cbrt5()).value;
  check(witness.has_value(), "[F4] premissa: ∛5 reconhecido");
  if (!witness) return;
  const Expression back = witness->to_expression();
  check(back.type() == NodeType::Pow && expr_equal(full_simplify(back), full_simplify(cbrt5())),
        "[F4] to_expression() volta à AST na forma radical canônica idêntica à entrada");
}

}  // namespace

static int symmath_suite_algebraic_domain() {
  std::cout << "SymMath — ALGEBRAIC DOMAIN (spec §3.3)\n";
  scenario("reconhecimento_e_deflate", scenario_reconhecimento_e_deflate);
  scenario("testemunho_deterministico", scenario_testemunho_deterministico);
  scenario("recusas_nomeadas", scenario_recusas_nomeadas);
  scenario("ida_e_volta_ast", scenario_ida_e_volta_ast);
  return report("algebraic-domain valida o domínio F4");
}

SYM_MATH_REGISTER("algebraic_domain", "algebra", symmath_suite_algebraic_domain)