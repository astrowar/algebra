// calculus_continuity_parity — SPRINT-1 F2 [PARITY]: parity()/classify_continuity_at sobre as
// costuras S do backlog consolidado (docs/livros/insights_analise_escola_features.md P-E/P-F).
//
// WHY THIS FILE EXISTS (pins reais citados do livro):
//   * P-E: Ex 11.27 x²/(x²−1) EVEN; Ex 11.23 x+1/x ODD; Ex 3.3 produto par×ímpar = ímpar;
//     decomposição de polinômio por termos pares/ímpares (§3.4) — tudo medido por
//     substitute+equivalent (canonização REAL: ausência de prova ≠ falsidade);
//   * P-F: classifica em ponto reusando limit duas vezes (DirectionKind::FromAbove/FromBelow já
//     existentes): removível (buraco), salto, infinita; sin(1/x) em 0 ⇒ UNDETERMINED HONESTO
//     (pin POSITIVO de humildade — I-3 da leitura: veredicto graduado, jamais chute);
//   * borda medida hoje: o motor NÃO prova paridade de transcendentes (sin/cos/exp opacos ao
//     poly_canon) nem salta de sign/piecewise (laterais Unknown) — essas classes ficam reservadas
//     no enum (append-only) e os casos pinam a AUSÊNCIA nomeada, nunca palpite.
#include "harness.hpp"

#include <symmath/algebra/parity.hpp>
#include <symmath/calculus/continuity.hpp>
#include <symmath/calculus/limit.hpp>
#include <symmath/core/assumptions.hpp>

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

static int symmath_suite_calculus_continuity_parity() {
  const Expression x = symbol("x");

  scenario("parity_pins_do_livro", [&] {
    // Ex 11.27: x²/(x²−1) É PAR (identidade f(−x)=f(x) provada por canonização)
    const Expression feven = pow(x, number(2)) / (pow(x, number(2)) - number(1));
    ParityReport pe = parity(feven, x);
    check(pe.kind == Parity::Even && pe.verified, "Ex 11.27: x^2/(x^2-1) EVEN PROVADO");

    // Ex 11.23: x + 1/x É ÍMPAR
    const Expression fodd = x + number(1) / x;
    ParityReport po = parity(fodd, x);
    check(po.kind == Parity::Odd && po.verified, "Ex 11.23: x+1/x ODD PROVADO");

    // Ex 3.3: produto par × ímpar = ímpar
    const Expression mix = feven * fodd;
    ParityReport pm = parity(mix, x);
    check(pm.kind == Parity::Odd && pm.verified, "Ex 3.3: par x impar == impar PROVADO");

    // §3.4: polinômios separados por termos — x³+x ímpar; x⁴−x² par; constante par
    ParityReport cubic = parity(pow(x, number(3)) + x, x);
    check(cubic.kind == Parity::Odd && cubic.verified, "x^3+x ODD PROVADO (§3.4)");
    ParityReport quartic = parity(pow(x, number(4)) - pow(x, number(2)), x);
    check(quartic.kind == Parity::Even && quartic.verified, "x^4-x^2 EVEN PROVADO (§3.4)");
    ParityReport constant = parity(number(5), x);
    check(constant.kind == Parity::Even && constant.verified, "constante EVEN PROVADO");

    // BORDA HONESTA (medida): transcendentes não têm paridade provável hoje — ausência nomeada,
    // jamais "neither" fingindo refutação (o enum guarda Neither para quando houver canal de
    // decidibilidade completo; I-3: ausência informada > ausência muda).
    ParityReport sinp = parity(sin(x) + x, x);
    check(sinp.kind == Parity::Unknown && !sinp.verified,
          "sin(x)+x: UNKNOWN honesto (paridade trig nao provavel hoje)");
    check(sinp.reason != nullptr && std::string(sinp.reason).size() > 0,
          "UNKNOWN carrega motivo NOMEADO (nunca ausencia muda)");

    // Ponte declaration↔proof: even()/odd() exigem sujeito FN ABSTRATO — expressão concreta
    // não vira hipótese inventada (nullopt), disciplina da fabrica de Assumptions respeitada.
    check(!parity_assumption(pe, feven).has_value(),
          "parity_assumption devolve nullopt para sujeito concreto (nao inventa hipotese)");
    const Expression abs_fn = apply_function(abstract_function(Identifier("f")), {x});
    ParityReport abstest = parity(abs_fn, x);
    check(abstest.kind == Parity::Unknown, "funcao abstrata sem regras: UNKNOWN honesto");
  });

  scenario("classify_decision_pura_laterais", [&] {
    // Decisão PURA sobre laterais já medidas (molde sintético do saltinho de Heaviside: o motor
    // ainda não mede sign/piecewise em 0 — medido hoy; a lógica da classificação fica pinada
    // independentemente do alcance do motor de limites).
    const Expression up = number(1);
    const Expression down = number(-1);
    check(classify_from_sides(down, up, Expression()) == ContinuityClass::Jump,
          "laterais existem e diferem => Jump (salto, molde Heaviside-like)");
    check(classify_from_sides(up, up, Expression()) == ContinuityClass::Removable,
          "laterais coincidem, f(a) ausente => Removable (buraco)");
    check(classify_from_sides(up, up, number(1)) == ContinuityClass::Continuous,
          "laterais coincidem com f(a) => Continuous");
    check(classify_from_sides(up, up, number(7)) == ContinuityClass::Removable,
          "laterais coincidem, f(a)=7 diverge do limite => Removable (redefinível)");
    check(classify_from_sides(down, up, down) == ContinuityClass::Jump,
          "salto com f(a) igual a UM dos lados continua Jump (lados diferem)");
    check(classify_from_sides(negative_infinity(), positive_infinity(), Expression())
              == ContinuityClass::Infinite,
          "lateral em +-infinito => Infinite (1/x em 0, lados opostos)");
    check(classify_from_sides(Expression(), Expression(), number(0))
              == ContinuityClass::Undetermined,
          "sem medição lateral => Undetermined (ausencia != palpite)");
    check(classify_from_sides(Expression(), positive_infinity(), Expression())
              == ContinuityClass::Undetermined,
          "UM lateral so => Undetermined (metade da prova nao classifica)");
  });

  scenario("classify_em_ponto_via_motor_de_limites", [&] {
    // Pin CONTINUIDADE: x² em 2 (limite 4 == valor 4)
    ContinuityReport cont = classify_continuity_at(pow(x, number(2)), x, number(2));
    check(cont.kind == ContinuityClass::Continuous, "x^2 em 2 => Continuous");
    check(cont.value_at_point == number(4) && cont.limit_value == number(4),
          "x^2 em 2: valor e limite Ambos publicados (=4)");

    // Pin REMOVÍVEL (buraco): sin(x)/x em 0 — limite 1 provado; f(0) ausente (0/0 indeterminado)
    ContinuityReport rem = classify_continuity_at(sin(x) / x, x, number(0));
    check(rem.kind == ContinuityClass::Removable, "sin(x)/x em 0 => Removable (buraco)");
    check(rem.limit_value == number(1), "sin(x)/x em 0: limite publicado == 1");
    check(rem.value_at_point.is_null(), "sin(x)/x em 0: f(0) ausente (nao preenchido)");

    // Pin INFINITA: 1/x em 0 — laterais ±∞ opostos (medido: Exists/+infinity, Exists/-infinity)
    ContinuityReport inf = classify_continuity_at(number(1) / x, x, number(0));
    check(inf.kind == ContinuityClass::Infinite, "1/x em 0 => Infinite");
    check(!inf.from_below.value.is_null() && !inf.from_above.value.is_null(),
          "1/x em 0: ambos os laterais medidos e publicados (diagnostico)");

    // PIN DE HUMILDADE (I-3): sin(1/x) em 0 — o motor declara Bounded nos dois laterais;
    // a face publica UNDETERMINED, jamais "oscillatoria" sem prova (Oscillatory fica reservada).
    ContinuityReport osc = classify_continuity_at(sin(number(1) / x), x, number(0));
    check(osc.kind == ContinuityClass::Undetermined,
          "sin(1/x) em 0 => Undetermined HONESTO (pin I-3 da leitura)");
    check(osc.from_below.status == LimitStatus::Bounded &&
              osc.from_above.status == LimitStatus::Bounded,
          "sin(1/x): statuses medidos Bounded preservados no diagnostico");
  });

  return report("parity/classify_continuity_at validos");
}

void scenario_nomes_e_null() {
  // Tabela de nomes: todo valor do enum tem literal.
  check(std::string(continuity_class_name(ContinuityClass::Continuous)) == "continuous", "nome continuous");
  check(std::string(continuity_class_name(ContinuityClass::Removable)) == "removable", "nome removable");
  check(std::string(continuity_class_name(ContinuityClass::Jump)) == "jump", "nome jump");
  check(std::string(continuity_class_name(ContinuityClass::Infinite)) == "infinite", "nome infinite");
  check(std::string(continuity_class_name(ContinuityClass::Oscillatory)) == "oscillatory", "nome oscillatory");
  check(std::string(continuity_class_name(ContinuityClass::Undetermined)) == "undetermined", "nome undetermined");
  // Operando nulo: recusa tipada (InvalidArgument), nunca trap.
  const Expression x = symbol("x");
  check(classify_continuity_at(Expression(), x, number(0)).failure == FailureKind::InvalidArgument,
        "classify_continuity_at com f nulo => InvalidArgument");
  check(classify_continuity_at(x, Expression(), number(0)).failure == FailureKind::InvalidArgument,
        "classify_continuity_at com variavel nula => InvalidArgument");
  check(classify_continuity_at(x, x, Expression()).failure == FailureKind::InvalidArgument,
        "classify_continuity_at com ponto nulo => InvalidArgument");
}

}  // namespace

int symmath_suite_calculus_continuity_parity_extra() {
  std::cout << "SymMath — CONTINUITY (nomes + null) \n";
  scenario("nomes_e_null", scenario_nomes_e_null);
  return report("continuity nomes/null validos");
}

SYM_MATH_REGISTER("calculus_continuity_parity", "calculus", symmath_suite_calculus_continuity_parity)
SYM_MATH_REGISTER("continuity_names_null", "calculus", symmath_suite_calculus_continuity_parity_extra)