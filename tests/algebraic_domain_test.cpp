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
// REVIEW(defect)[LIKELY]: two_root/four_root are dereferenced via .value->... with no has_value() guard after the first check only records a failure; expected an early return like scenario_ordem_total, otherwise dereferencing a nullopt is UB if the constructor refuses.
  const auto two_root = algebraic_from_expression(sqrt2());
  check(two_root.refusal == AlgebraicRefusal::Accepted && two_root.value.has_value(),
        "[F4] 2^(1/2) entra no domínio algébrico");
// REVIEW(defect)[CONFIRMED]: perfect-power bases are untested and do not deflate: 4^(1/2) -> x^2-4 (not minimal x-2), 8^(1/3) -> x^3-8, so algebraic_numbers_equal(4^(1/2), 8^(1/3)) is false and algebraic_compare exhausts its budget; expected minimal-polynomial deflation.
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
// REVIEW(defect)[CONFIRMED]: the check only proves lower < upper, not strict isolation; 1^(1/2) and 9^(1/2) return upper == root exactly (upper=1/1, 3/1); expected lower < root < upper for every accepted witness.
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
  const Expression back = witness->to_expression().value();
  check(back.type() == identity_of(AlgebraicNodeType::Pow) && expr_equal(full_simplify(back), full_simplify(cbrt5())),
        "[F4] to_expression() volta à AST na forma radical canônica idêntica à entrada");
}

void scenario_identidade_vs_testemunho() {
  // T-13: identidade é o polinômio mínimo; o testemunho é só a prova de
  // isolamento. 4^(1/4) defla para o mesmo mínimo de √2 — equals é true
  // por identidade, e same_witness é a pergunta separada (intervalos).
  const auto sqrt2_w = algebraic_from_expression(sqrt2()).value;
  const auto fourth_w = algebraic_from_expression(fourth_of_4()).value;
  check(sqrt2_w && fourth_w, "[T-13] premissa: √2 e 4^(1/4) reconhecidos");
  if (!sqrt2_w || !fourth_w) return;
  check(sqrt2_w->equals(*fourth_w),
        "[T-13] equals decide pelo mínimo: 4^(1/4) e √2 são o MESMO número");
  check(sqrt2_w->same_witness(*fourth_w),
        "[T-13] construção determinística: testemunhos também coincidem aqui");
  check(sqrt2_w->witness().lower == sqrt2_w->lower() &&
            sqrt2_w->witness().upper == sqrt2_w->upper() &&
            sqrt2_w->witness().depth == 80u,
        "[T-13] witness() expõe o intervalo da profundidade fixa (80)");
  check(sqrt2_w->witness().equals(sqrt2_w->witness()),
        "[T-13] igualdade de intervalo é só extremos (depth é proveniência)");
  const auto sqrt3_w = algebraic_from_expression(
      make_pow(rational(3, 1), rational(1, 2))).value;
  check(sqrt3_w && !sqrt2_w->equals(*sqrt3_w) && !sqrt2_w->same_witness(*sqrt3_w),
        "[T-13] √2 ≠ √3: nem identidade nem testemunho coincidem");
}

void scenario_ordem_total() {
  // [F4/follow-up] Ordenação TOTAL entre algébricos distintos, SEM epsilon: disjuntos decidem na
  // hora; sobrepostos refinam por bisseção exata. √2≈1.414 < ∛5≈1.710 e < √3≈1.732.
  // Nomes locais com 'w_' colidem visualmente com os HELPERS de mesma raiz — expressão explícita.
  const auto sqrt2_w = algebraic_from_expression(make_pow(rational(2, 1), rational(1, 2))).value;
  const auto cbrt5_w = algebraic_from_expression(make_pow(rational(5, 1), rational(1, 3))).value;
  const auto sqrt3_w = algebraic_from_expression(make_pow(rational(3, 1), rational(1, 2))).value;
  check(sqrt2_w && cbrt5_w && sqrt3_w, "[F4/ordem] premissa: três testemunhos construídos");
  if (!sqrt2_w || !cbrt5_w || !sqrt3_w) return;

  const auto less = algebraic_compare(*sqrt2_w, *cbrt5_w);
  check(less.status == AlgebraicComparisonStatus::Decided &&
            less.order.has_value() && *less.order == AlgebraicOrder::Less,
        "[F4/ordem] √2 < ∛5 DECIDIDO (refinamento por sinal de p(mid), sem aproximação)");

  const auto greater = algebraic_compare(*cbrt5_w, *sqrt2_w);
  check(greater.status == AlgebraicComparisonStatus::Decided &&
            greater.order.has_value() && *greater.order == AlgebraicOrder::Greater,
        "[F4/ordem] antisimetria: ∛5 > √2 espelha o veredicto");

  const auto fourth = algebraic_from_expression(fourth_of_4()).value;
  check(fourth.has_value(), "[F4/ordem] premissa: 4^(1/4) reconhecido (deflato para √2)");
  if (!fourth) return;
  const auto equal_case = algebraic_compare(*sqrt2_w, *fourth);
  check(equal_case.status == AlgebraicComparisonStatus::Decided &&
            equal_case.order.has_value() && *equal_case.order == AlgebraicOrder::Equal,
        "[F4/ordem] mesmo número (deflate idêntico) decide EQUAL estruturalmente");

  const auto sqrt2_vs_3 = algebraic_compare(*sqrt2_w, *sqrt3_w);
  check(sqrt2_vs_3.status == AlgebraicComparisonStatus::Decided &&
            sqrt2_vs_3.order.has_value() && *sqrt2_vs_3.order == AlgebraicOrder::Less,
        "[F4/ordem] √2 < √3 DECIDIDO — mesmo polinômio-tipo, radicandos distintos");

  // Determinismo: comparar duas vezes dá o MESMO veredicto (função pura das entradas).
  const auto repeat = algebraic_compare(*sqrt2_w, *cbrt5_w);
  check(repeat.order == less.order && repeat.status == less.status,
        "[F4/ordem] comparação é função pura: repetição dá veredicto idêntico");
}

}  // namespace

static int symmath_suite_algebraic_domain() {
  std::cout << "SymMath — ALGEBRAIC DOMAIN (spec §3.3)\n";
  scenario("reconhecimento_e_deflate", scenario_reconhecimento_e_deflate);
  scenario("testemunho_deterministico", scenario_testemunho_deterministico);
  scenario("recusas_nomeadas", scenario_recusas_nomeadas);
  scenario("ida_e_volta_ast", scenario_ida_e_volta_ast);
  scenario("ordem_total", scenario_ordem_total);
  scenario("identidade_vs_testemunho", scenario_identidade_vs_testemunho);
  return report("algebraic-domain valida o domínio F4");
}

SYM_MATH_REGISTER("algebraic_domain", "algebra", symmath_suite_algebraic_domain)