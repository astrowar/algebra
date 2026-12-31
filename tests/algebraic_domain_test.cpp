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
Expression half_of_1() { return make_pow(rational(1, 1), rational(1, 2)); }
Expression half_of_4() { return make_pow(rational(4, 1), rational(1, 2)); }
Expression half_of_9() { return make_pow(rational(9, 1), rational(1, 2)); }
Expression half_of_9_4() { return make_pow(rational(9, 4), rational(1, 2)); }  // (9/4)^(1/2) == 3/2
Expression third_of_8() { return make_pow(rational(8, 1), rational(1, 3)); }
Expression third_of_27() { return make_pow(rational(27, 1), rational(1, 3)); }
Expression fourth_of_16() { return make_pow(rational(16, 1), rational(1, 4)); }

// Sinal exato de p(a/b) via aritmética inteira: o denominador b^deg > 0, logo o
// sinal é o de sum_i coeff_i * a^i * b^(deg-i). Sem epsilon, sem Rational aritmética pública.
int poly_sign_at(const std::vector<Integer>& poly, const Rational& point) {
  if (poly.empty()) return 0;
  const std::size_t degree = poly.size() - 1;
  Integer accumulator{0};
  Integer numerator_power{1};
  for (std::size_t i = 0; i <= degree; ++i) {
    const Integer denominator_power = point.denominator().pow(static_cast<unsigned>(degree - i));
    accumulator = accumulator + poly[i] * numerator_power * denominator_power;
    numerator_power = numerator_power * point.numerator();
  }
  return accumulator.sign();
}

// Isolamento ESTRITO: lower < upper e p(lower) < 0 < p(upper). Para a forma
// x^n − q (monotônica em x ≥ 0) isso é exatamente lower < raiz < upper.
bool strictly_isolates(const AlgebraicNumber& number) {
  return number.lower() < number.upper() &&
         poly_sign_at(number.polynomial(), number.lower()) < 0 &&
         poly_sign_at(number.polynomial(), number.upper()) > 0;
}

bool brackets_known_root(const AlgebraicNumber& number, const Rational& root) {
  return number.lower() < root && root < number.upper() && strictly_isolates(number);
}

void check_brackets_known_root(const AlgebraicFromExpression& result, const Rational& root,
                               const std::string& description) {
  if (!result.value.has_value()) {
    check(false, description + " [premissa: expressão não reconhecida]");
    return;
  }
  check(brackets_known_root(*result.value, root), description);
}

void scenario_reconhecimento_e_deflate() {
// REVIEW(defect)[LIKELY]: two_root/four_root are dereferenced via .value->... with no has_value() guard after the first check only records a failure; expected an early return like scenario_ordem_total, otherwise dereferencing a nullopt is UB if the constructor refuses.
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

  // Potências perfeitas em expoentes 2 e 3 deflacionam ao expoente 1 (mínimo x−2 / x−3);
  // antes 4^(1/2) e 8^(1/3) ficavam em x²−4 / x³−8 e nunca se reconheciam iguais.
  const auto four_half = algebraic_from_expression(half_of_4());
  const auto eight_third = algebraic_from_expression(third_of_8());
  check(four_half.refusal == AlgebraicRefusal::Accepted && four_half.value.has_value() &&
            four_half.value->polynomial() == std::vector<Integer>({Integer{-2}, Integer{1}}),
        "[F4] 4^(1/2) defla para o mínimo x−2 (expoente 2 também deflaciona)");
  check(eight_third.refusal == AlgebraicRefusal::Accepted && eight_third.value.has_value() &&
            eight_third.value->polynomial() == std::vector<Integer>({Integer{-2}, Integer{1}}),
        "[F4] 8^(1/3) defla para o mínimo x−2 (expoente 3 também deflaciona)");
  if (four_half.value.has_value() && eight_third.value.has_value()) {
    check(algebraic_numbers_equal(*four_half.value, *eight_third.value),
          "[F4] 4^(1/2) e 8^(1/3) são o mesmo número 2: igualdade estrutural exata");
    const auto perfect_compare = algebraic_compare(*four_half.value, *eight_third.value);
    check(perfect_compare.status == AlgebraicComparisonStatus::Decided &&
              perfect_compare.order.has_value() &&
              *perfect_compare.order == AlgebraicOrder::Equal,
          "[F4] algebraic_compare decide EQUAL para potências perfeitas deflacionadas (sem exaurir orçamento)");
  } else {
    check(false, "[F4] premissa: 4^(1/2) e 8^(1/3) reconhecidos");
  }

  const auto nine_half = algebraic_from_expression(half_of_9());
  const auto twenty_seven_third = algebraic_from_expression(third_of_27());
  check(nine_half.refusal == AlgebraicRefusal::Accepted && nine_half.value.has_value() &&
            nine_half.value->polynomial() == std::vector<Integer>({Integer{-3}, Integer{1}}),
        "[F4] 9^(1/2) defla para o mínimo x−3");
  check(twenty_seven_third.refusal == AlgebraicRefusal::Accepted &&
            twenty_seven_third.value.has_value() &&
            twenty_seven_third.value->polynomial() ==
                std::vector<Integer>({Integer{-3}, Integer{1}}),
        "[F4] 27^(1/3) defla para o mínimo x−3");
  if (nine_half.value.has_value() && twenty_seven_third.value.has_value())
    check(algebraic_numbers_equal(*nine_half.value, *twenty_seven_third.value),
          "[F4] 9^(1/2) e 27^(1/3) são o mesmo número 3");
  else
    check(false, "[F4] premissa: 9^(1/2) e 27^(1/3) reconhecidos");

  const auto sixteen_fourth = algebraic_from_expression(fourth_of_16());
  check(sixteen_fourth.refusal == AlgebraicRefusal::Accepted &&
            sixteen_fourth.value.has_value() &&
            sixteen_fourth.value->polynomial() ==
                std::vector<Integer>({Integer{-2}, Integer{1}}),
        "[F4] 16^(1/4) defla para o mínimo x−2");
  if (sixteen_fourth.value.has_value() && four_half.value.has_value())
    check(algebraic_numbers_equal(*sixteen_fourth.value, *four_half.value),
          "[F4] 16^(1/4) e 4^(1/2) são o mesmo número 2");

  const auto nine_quarter_half = algebraic_from_expression(half_of_9_4());
  check(nine_quarter_half.refusal == AlgebraicRefusal::Accepted &&
            nine_quarter_half.value.has_value() &&
            nine_quarter_half.value->polynomial() ==
                std::vector<Integer>({Integer{-3}, Integer{2}}),
        "[F4] (9/4)^(1/2) defla para x−3/2: polinômio [-3, 2] (escala d=2)");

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
  // O intervalo realmente isola ESTRITAMENTE: p(lower) < 0 < p(upper) ⇒ lower < raiz < upper,
  // não apenas lower < upper — o critério antigo passava com upper == raiz em 1^(1/2) e 9^(1/2).
  check(strictly_isolates(*first),
        "[F4] isolamento ESTRITO de √2: p(lower) < 0 < p(upper) ⇒ lower < √2 < upper");
  check(first->lower() < first->upper(),
        "[F4] isolamento não-degenerado: lower < upper estrito");

  // Potências perfeitas deflacionadas têm raiz racional conhecida: o pin literal é
  // lower < raiz < upper (estrito dos dois lados), nunca upper == raiz.
  const auto one_half = algebraic_from_expression(half_of_1());
  check(one_half.refusal == AlgebraicRefusal::Accepted && one_half.value.has_value() &&
            one_half.value->polynomial() == std::vector<Integer>({Integer{-1}, Integer{1}}),
        "[F4] 1^(1/2) defla para o mínimo x−1");
  check_brackets_known_root(one_half, Rational{1},
                            "[F4] isolamento estrito de 1: lower < 1 < upper (upper ≠ 1)");
  check_brackets_known_root(algebraic_from_expression(half_of_9()), Rational{3},
                            "[F4] isolamento estrito de 3: lower < 3 < upper (upper ≠ 3) para 9^(1/2)");
  check_brackets_known_root(algebraic_from_expression(half_of_4()), Rational{2},
                            "[F4] isolamento estrito de 2: lower < 2 < upper para 4^(1/2)");
  check_brackets_known_root(algebraic_from_expression(third_of_8()), Rational{2},
                            "[F4] isolamento estrito de 2: lower < 2 < upper para 8^(1/3)");
  check_brackets_known_root(algebraic_from_expression(third_of_27()), Rational{3},
                            "[F4] isolamento estrito de 3: lower < 3 < upper para 27^(1/3)");
  check_brackets_known_root(algebraic_from_expression(fourth_of_16()), Rational{2},
                            "[F4] isolamento estrito de 2: lower < 2 < upper para 16^(1/4)");
  // (9/4)^(1/2): o ponto médio inicial (0+3)/2 = 3/2 é a raiz exata — a bisseção não
  // pode pousar uma extremidade sobre ela; o re-enquadramento em ±1/4 da largura importa.
  check_brackets_known_root(algebraic_from_expression(half_of_9_4()), Rational{3, 2},
                            "[F4] isolamento estrito de 3/2: lower < 3/2 < upper mesmo com ponto médio exato na raiz");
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