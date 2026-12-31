// interval_arithmetic — [F5] pins da aritmética intervalar EXATA (spec §7). Cada pin cobre uma
// lei de sonoridade (resultado ⊇ conjunto verdadeiro), uma relation decidível em Q, ou uma recusa
// nomeada. Sem epsilon em nenhum ponto: extremos racionais fecham COMPOSTOS FINITOS de extremos.
#include "harness.hpp"

#include <symmath/core/interval.hpp>

using namespace symmath;
using namespace symmath::testing;

namespace {

RationalInterval make_interval(long long lower_num, long long lower_den,
                               long long upper_num, long long upper_den) {
  auto built = RationalInterval::build(Rational(lower_num, lower_den), Rational(upper_num, upper_den));
  check(built.has_value(), "[F5] premissa: intervalo bem-formado na fábrica");
  return *built;
}

void scenario_sonoridade_das_operacoes() {
  // [1,2] + [3,4] = [4,6]: menor/maior soma de extremos — monotonicidade provada em Q.
  const RationalInterval a = make_interval(1, 1, 2, 1);
  const RationalInterval b = make_interval(3, 1, 4, 1);
  const RationalInterval sum = a.add(b);
  check(sum.lower() == Rational(4) && sum.upper() == Rational(6),
        "[F5] [1,2]+[3,4] = [4,6] exato");

  // Produto CRUZANDO o sinal: [-1,2]·[3,4] — mínimo/máximo dos 4 produtos cobre todos os sinais.
  const RationalInterval crossed = make_interval(-1, 1, 2, 1);
  const RationalInterval product = crossed.mul(b);
  check(product.lower() == Rational(-4) && product.upper() == Rational(8),
        "[F5] [-1,2]·[3,4] = [-4,8] — o caso de sinal é COBERTO pelos próprios produtos");

  // Frações fracionárias fecham também: [1/3,1/2]·[2,3] = [2/3,3/2].
  const RationalInterval fractional = make_interval(1, 3, 1, 2);
  const RationalInterval scaled = fractional.mul(make_interval(2, 1, 3, 1));
  check(scaled.lower() == Rational(2, 3) && scaled.upper() == Rational(3, 2),
        "[F5] produto fracionário fecha em Q sem arredondamento");

  // sub ≡ add(neg): UMA verdade para a subtração.
  const RationalInterval difference = a.sub(b);
  check(difference.lower() == Rational(-3) && difference.upper() == Rational(-1),
        "[F5] a−B = A+(−B): [-3,-1] via neg+add");

  // pow fechado: [2,3]^3 = [8,27]; expoente negativo é AUSÊNCIA (pode abrir fora de Q).
  const RationalInterval cube = make_interval(2, 1, 3, 1);
  // Sinal cruzado: potências por mul repetido são SONORAS, não apertadas.
  // [-2,3]^2 = [-6,9] por mul repetido (contém o alcance exato [0,9], mas -6 < 0:
  // soundness-only, nunca tightness). [-2,3]^3 = [-18,27] (contém [-8,27] exato).
  const RationalInterval crossed_pow = make_interval(-2, 1, 3, 1);
  const auto crossed_sq = crossed_pow.pow(2);
  check(crossed_sq.has_value() && crossed_sq->lower() == Rational(-6) &&
            crossed_sq->upper() == Rational(9),
        "[F5] [-2,3]^2 = [-6,9] por mul repetido — sonora (contém [0,9]), não apertada");
  const auto crossed_cu = crossed_pow.pow(3);
  check(crossed_cu.has_value() && crossed_cu->lower() == Rational(-18) &&
            crossed_cu->upper() == Rational(27),
        "[F5] [-2,3]^3 = [-18,27] por mul repetido — sonora (contém [-8,27]), não apertada");
  const auto powered = cube.pow(3);
  check(powered.has_value() && powered->lower() == Rational(8) && powered->upper() == Rational(27),
        "[F5] [2,3]^3 = [8,27] por produto fechado");
  check(!cube.pow(-1).has_value(), "[F5] expoente negativo é ausência nomeada, não inf silencioso");
  // Teto de expoente: acima de 1024 devolve ausência (o laço exato cresceria
  // sem bound); no teto ainda resolve.
  check(!cube.pow(100000).has_value(), "pow com expoente acima do teto é ausência nomeada");
  check(cube.pow(1024).has_value(), "pow no teto (1024) resolve");
}

void scenario_divisao_e_recusas() {
  const RationalInterval a = make_interval(1, 1, 2, 1);
  // Dividir por intervalo COM zero é inválido por construção → ausência nomeada.
  const RationalInterval through_zero = make_interval(-1, 1, 1, 1);
  check(!a.div(through_zero).has_value(),
        "[F5] divisor contendo 0 devolve ausência — jamais resultado mudo");
  // Divisor sem zero: [1,2]/[2,4] = [1/4,1] (ordem invertida do inverso coberta pela guarda).
  // REVIEW(unhandled)[LIKELY]: division is only tested by a positive divisor [2,4]; probe [1,2]/[-4,-2] = [-1,-1/4] is untested, expected a negative-divisor pin.
  const auto quotient = a.div(make_interval(2, 1, 4, 1));
  check(quotient.has_value() && quotient->lower() == Rational(1, 4) && quotient->upper() == Rational(1),
        "[F5] [1,2]/[2,4] = [1/4,1] exato");

  // √ só quando AMBOS os extremos são quadrados perfeitos: [4,9]→[2,3]; [2,3] recusa (√2 ∉ Q).
  const auto perfect = make_interval(4, 1, 9, 1).sqrt();
  check(perfect.has_value() && perfect->lower() == Rational(2) && perfect->upper() == Rational(3),
        "[F5] √[4,9] = [2,3] — prova de quadratura perfeita via exact_sqrt");
  // REVIEW(unhandled)[LIKELY]: sqrt is only tested on non-negative [2,3]; probe sqrt[-9,-4] is nullopt, expected a negative-interval sqrt refusal pin.
  check(!make_interval(2, 1, 3, 1).sqrt().has_value(),
        "[F5] √[2,3] recusa raiz_nao_perfeita — sairia de Q, approximation vetada");

  // Fábrica valida o invariante: par invertido NÃO existe mal-formado.
  auto invalid = RationalInterval::build(Rational(2), Rational(1));
  check(!invalid.has_value() && !interval_order_valid(Rational(2), Rational(1)),
        "[F5] ordem inválida na fábrica é AUSÊNCIA com diagnóstico nomeado (invariante do tipo)");
}

void scenario_relations_exatas() {
  const RationalInterval a = make_interval(1, 1, 2, 1);
  const RationalInterval disjoint_from_a = make_interval(3, 1, 4, 1);
  check(a.disjoint(disjoint_from_a) && !a.overlaps(disjoint_from_a),
        "[F5] disjuntos: upper < other.lower decide SEM epsilon");
  const auto shared = a.intersection(make_interval(2, 1, 5, 1));
  check(shared.has_value() && shared->lower() == Rational(2) && shared->upper() == Rational(2),
        "[F5] interseção de bordas toca no ponto exato [2,2]");
  const auto empty = a.intersection(make_interval(3, 1, 4, 1));
  check(!empty.has_value(), "[F5] interseção vazia é AUSÊNCIA tipada, não intervalo-mágico");
  check(a.contains(Rational(3, 2)) && a.contains(Rational(1)) && a.contains(Rational(2)),
        "[F5] contém ponto interno E ambas as bordas (l≤x≤u exato)");
  check(!a.contains(Rational(5, 2)), "[F5] ponto externo é decidido por recusa de ordem estrita");
}

void scenario_scale_pow_zero_e_nomes() {
  const RationalInterval a = make_interval(1, 1, 2, 1);
  // scale(k) ≡ mul por ponto exato: [1,2]·2 = [2,4]; negativo inverte a ordem via mul.
  const RationalInterval doubled = a.scale(Rational(2));
  check(doubled.lower() == Rational(2) && doubled.upper() == Rational(4),
        "[F5] [1,2].scale(2) = [2,4]");
  const RationalInterval negated = a.scale(Rational(-1));
  check(negated.lower() == Rational(-2) && negated.upper() == Rational(-1),
        "[F5] [1,2].scale(-1) = [-2,-1] (ordem preservada pelo mul)");
  // pow(0) = [1,1] (unidade); pow(1) = o próprio intervalo.
  const auto zero_pow = a.pow(0);
  check(zero_pow.has_value() && zero_pow->lower() == Rational(1) && zero_pow->upper() == Rational(1),
        "[F5] [1,2]^0 = [1,1]");
  const auto one_pow = a.pow(1);
  check(one_pow.has_value() && one_pow->lower() == Rational(1) && one_pow->upper() == Rational(2),
        "[F5] [1,2]^1 = [1,2]");
  // Tabela de nomes de IntervalRefusal: todo valor tem literal.
  check(std::string(interval_refusal_name(IntervalRefusal::Accepted)) == "aceito", "[NOME] aceito");
  check(std::string(interval_refusal_name(IntervalRefusal::OrdemInvalida)) == "ordem_invalida", "[NOME] ordem-invalida");
  check(std::string(interval_refusal_name(IntervalRefusal::ZeroNoIntervalo)) == "zero_no_intervalo", "[NOME] zero-no-intervalo");
  check(std::string(interval_refusal_name(IntervalRefusal::RaizNaoPerfeita)) == "raiz_nao_perfeita", "[NOME] raiz-nao-perfeita");
}

// T-17: *_report nomeia cada recusa que o optional fundia; FailureKind mapeado (E-01).
void scenario_report_recusas_nomeadas() {
  const RationalInterval a = make_interval(1, 1, 2, 1);
  const auto neg = a.pow_report(-1);
  check(neg.refused() && !neg.value.has_value() && neg.refusal == IntervalRefusal::ExpoenteNegativo &&
            neg.failure == FailureKind::InvalidArgument,
        "[T-17] pow(-1) recusado como ExpoenteNegativo/InvalidArgument, nao nullopt mudo");
  const auto over = a.pow_report(1025);
  check(over.refused() && over.refusal == IntervalRefusal::ExpoenteAcimaDoTeto &&
            over.failure == FailureKind::BudgetExhausted,
        "[T-17] pow acima do teto e ExpoenteAcimaDoTeto -> BudgetExhausted (E-01)");
  const auto ok_pow = a.pow_report(2);
  check(ok_pow.accepted() && ok_pow.value.has_value() && ok_pow.value->lower() == Rational(1) &&
            ok_pow.value->upper() == Rational(4) && ok_pow.failure == FailureKind::None,
        "[T-17] pow_report(2) aceito com valor e kind None (invariante Accepted <=> value presente)");
  const auto legacy_pow = a.pow(2);
  check(legacy_pow.has_value() && legacy_pow->lower() == Rational(1) && legacy_pow->upper() == Rational(4),
        "[T-17] pow() legado e projecao de pow_report().value");
  const auto zero_div = a.div_report(make_interval(-1, 1, 1, 1));
  check(zero_div.refused() && zero_div.refusal == IntervalRefusal::ZeroNoIntervalo &&
            zero_div.failure == FailureKind::InvalidArgument,
        "[T-17] divisor com zero recusado como ZeroNoIntervalo");
  const auto quotient = a.div_report(make_interval(2, 1, 4, 1));
  check(quotient.accepted() && quotient.value.has_value() && quotient.value->lower() == Rational(1, 4) &&
            quotient.value->upper() == Rational(1),
        "[T-17] div_report sem zero fecha em Q");
  const auto legacy_div = a.div(make_interval(2, 1, 4, 1));
  check(legacy_div.has_value() && legacy_div->lower() == Rational(1, 4) && legacy_div->upper() == Rational(1),
        "[T-17] div() legado e projecao de div_report()");
  const auto bad_root = make_interval(2, 1, 3, 1).sqrt_report();
  check(bad_root.refused() && bad_root.refusal == IntervalRefusal::RaizNaoPerfeita &&
            bad_root.failure == FailureKind::NotSupported,
        "[T-17] raiz nao perfeita recusada como RaizNaoPerfeita");
  const auto empty = a.intersection_report(make_interval(3, 1, 4, 1));
  check(empty.refused() && empty.refusal == IntervalRefusal::InterseccaoVazia &&
            empty.failure == FailureKind::None,
        "[T-17] interseccao vazia e ausencia provada (InterseccaoVazia, kind None)");
  const auto inverted = RationalInterval::build_report(Rational(2), Rational(1));
  check(inverted.refused() && inverted.refusal == IntervalRefusal::OrdemInvalida,
        "[T-17] build_report(2,1) recusado como OrdemInvalida");
  check(std::string(interval_refusal_name(IntervalRefusal::ExpoenteNegativo)) == "expoente_negativo",
        "[T-17] nome de ExpoenteNegativo");
  check(std::string(interval_refusal_name(IntervalRefusal::ExpoenteAcimaDoTeto)) == "expoente_acima_do_teto",
        "[T-17] nome de ExpoenteAcimaDoTeto");
  check(std::string(interval_refusal_name(IntervalRefusal::InterseccaoVazia)) == "interseccao_vazia",
        "[T-17] nome de InterseccaoVazia");
  check(interval_refusal_failure_kind(IntervalRefusal::Accepted) == FailureKind::None &&
            interval_refusal_failure_kind(IntervalRefusal::ZeroNoIntervalo) == FailureKind::InvalidArgument,
        "[T-17] mapeamento refusal->FailureKind nos casos base");
}

}  // namespace

static int symmath_suite_interval_arithmetic() {
  std::cout << "SymMath — INTERVAL ARITHMETIC (spec §7, fechado em Q)\n";
  scenario("sonoridade_das_operacoes", scenario_sonoridade_das_operacoes);
  scenario("divisao_e_recusas", scenario_divisao_e_recusas);
  scenario("relations_exatas", scenario_relations_exatas);
  scenario("scale_pow_zero_e_nomes", scenario_scale_pow_zero_e_nomes);
  scenario("report_recusas_nomeadas", scenario_report_recusas_nomeadas);
  return report("interval-arithmetic valida a sonoridade intervalar");
}

SYM_MATH_REGISTER("interval_arithmetic", "core", symmath_suite_interval_arithmetic)