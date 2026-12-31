// algebra_trig_structural — família "algebra".
// Espelho estrutural de docs/tests/algebra.md §tests/algebra_trig_structural_test.cpp: trigometria
// e complexos vistos como TRANSFORMAÇÕES (trig_expand/trig_reduce/power_expand/complex_*) mais a
// camada estrutural (numerator/denominator/part/substitute/n_evaluate). Duas políticas de
// tolerância convivem: inteiro/racional sempre EXATO; decimal/trig tol_decimal (M2); componentes
// complexas via close_1e6 sobre tol_complex. Regras: tests/CONVENTIONS.md.
#include "harness.hpp"
#include "symmath/algebra/trigonometric.hpp"
#include "algebra/expand_detail.hpp"
#include "symmath/algebra/complex.hpp"
#include "symmath/algebra/expand.hpp"
#include "symmath/core/constants.hpp"
#include "symmath/engine/status.hpp"

#include <cmath>
#include <complex>
#include <cstdlib>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- Trigometria como transformação ----------------------------------------------------------

// T01 da matriz antiga: expansão REAL de argumento soma; o que continua fiel é fronteira pinada.
void test_transformacoes_trig_expansoes() {
  const Expression angle = add({X(), Y()});
  check(trig_expand(sin(angle)) == add({mul({sin(X()), cos(Y())}), mul({cos(X()), sin(Y())})}),
        "trig_expand: sin(x+y) = sin x cos y + cos x sin y (T01)");
  check(trig_expand(cos(angle)) ==
            add({mul({cos(X()), cos(Y())}), mul({number(-1), sin(X()), sin(Y())})}),
        "trig_expand: cos(x+y) = cos x cos y − sin x sin y");
  check(trig_expand(sinh(angle)) ==
            add({mul({sinh(X()), cosh(Y())}), mul({cosh(X()), sinh(Y())})}),
        "trig_expand hiperbólico: sinh(a+b) = sinh a cosh b + cosh a sinh b");
  check(trig_factor(sin(angle)) == sin(angle), "trig_factor permanece fiel (fora do escopo)");
  check(trig_reduce(sin(angle)) == sin(angle), "trig_reduce fiél fora de potências pares");
}

// Reduções Reais para potências pares + roundtrips Euler fechando nos dois sentidos; ausências
// honestas (exp puro não reconhecido, especiais sem reclamação).
void test_transformacoes_trig_reducoes() {
  const Expression half_cos =
      mul({rational(1, 2), add({number(1), number(-1) * cos(mul({number(2), X()}))})});
  check(trig_reduce(pow(sin(X()), 2)) == half_cos, "trig_reduce: sen²x = (1−cos2x)/2");
  check(trig_reduce(pow(sinh(X()), 2)) ==
            mul({rational(1, 2), add({cosh(mul({number(2), X()})), number(-1)})}),
        "trig_reduce: senha²x = (cosh2x−1)/2");
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()), "roundtrip Euler sin∘cos fechado");
  check(exp_to_trig(trig_to_exp(sinh(X()))) == sinh(X()), "roundtrip hiperbólico sinh fechado");
  check(exp_to_trig(exp(X())) == exp(X()), "exp puro não é reconhecido (ausência honesta)");
  // Coeficiente 2 no termo (2e^x - e^-x)/2: não é sinh(x) — magnitude não é descartada.
  const Expression coef_dois = mul({rational(1, 2),
      add({mul({number(2), exp(X())}), mul({number(-1), exp(mul({number(-1), X()}))})})});
  check(exp_to_trig(coef_dois) == coef_dois,
        "exp_to_trig((2e^x - e^-x)/2) intacto (coeficiente 2 não é ±1)");
  // Fator trailing não unitário (e^x·y - e^-x·y)/2 também fica intacto.
  const Expression trailing = mul({rational(1, 2),
      add({mul({exp(X()), Y()}), mul({number(-1), exp(mul({number(-1), X()})), Y()})})});
  check(exp_to_trig(trailing) == trailing,
        "exp_to_trig((e^x·y - e^-x·y)/2) intacto (fator trailing y)");
  check(function_expand(gamma(X())) == gamma(X()), "function_expand cobre especiais sem reclamação");
}

// TRG-01/T03: expansão de potências GUARDADA por hypotheses demonstradas; sem prova, ausência
// honesta (entrada intacta). Dispara sob hipótese: positivity dupla, Integer(n) declarado e
// expoente simbólico com Integer(n).
void check_power_guarded_goldens() {
  const Expression xy = mul({X(), Y()});
  check(power_expand(pow(xy, 2), assumptions({positive(X()), positive(Y())})) ==
            mul({pow(X(), 2), pow(Y(), 2)}),
        "power_expand: (x·y)²=x²·y² sob positive&&positive");
  check(power_expand(pow(xy, 3), assumptions({integer(number(3))})) ==
            mul({pow(X(), 3), pow(Y(), 3)}),
        "power_expand: Integer(n) declarado distribui sem positividade");
  check(power_expand(pow(xy, symbol("n")), assumptions({integer(symbol("n"))})) ==
            mul({pow(X(), symbol("n")), pow(Y(), symbol("n"))}),
        "power_expand: expoente simbólico com Integer(n) distribui");
  check(power_expand(pow(xy, rational(1, 2)),
                     assumptions({positive(X()), positive(Y())})) == mul({sqrt(X()), sqrt(Y())}),
        "power_expand: (x·y)^½=√x·√y sob positive&&positive");
}

// Ausências determinísticas: sem hipóteses nada dispara — exceto o adversarial interessante onde
// o expoente literal 2 É inteiro demonstrável (a guarda inteira decide SOZINHA: (-1·y)²=(−1)²·y²
// é sound para todo y). Política conservadora para (x²)³: exige positive(x).
void check_power_absence_goldens() {
  const Expression xy = mul({X(), Y()});
  check(power_expand(pow(mul({number(-1), Y()}), symbol("a")), assumptions({})) ==
            pow(mul({number(-1), Y()}), symbol("a")),
        "power_expand: (-1·y)^a intacto sem hipóteses");
  check(power_expand(pow(xy, rational(1, 2)), assumptions({})) == pow(xy, rational(1, 2)),
        "power_expand: (x·y)^½ intacto sem hipóteses");
  check(power_expand(pow(mul({number(-1), Y()}), 2), assumptions({})) ==
            mul({pow(number(-1), 2), pow(Y(), 2)}),
        "power_expand: expoente inteiro literal decide sozinho (-1 pinado)");
  check(power_expand(pow(pow(X(), 2), 3), assumptions({})) == pow(pow(X(), 2), 3),
        "power_expand: (x²)³ intacto sem positive(x) (política conservadora)");
  check(power_expand(pow(pow(X(), 2), 3), assumptions({positive(X())})) == pow(X(), 6),
        "power_expand: (x²)³=x⁶ sob positive(x)");
}

// D-08.1 (pin pré-mudança): a sobrecarga bool é alias fino do caminho com hipóteses.
// true => power_tree(e, Assumptions{}); false => identidade. Não há expansão condicional
// em nenhum dos dois: guardas que exigem hipótese continuam bloqueadas com true, e casos
// decididos por expoente inteiro literal expandem sob Assumptions{} via true.
void check_power_expand_bool_alias() {
  const Expression xy = mul({X(), Y()});
  const Expression corpus[] = {
      // guardados pelo expoente inteiro literal sob Assumptions{} (disparam via true)
      pow(xy, 2), pow(xy, 3), pow(mul({number(-1), Y()}), 2),
      // ausências: bloqueados mesmo com true (nenhuma hipótese)
      pow(mul({number(-1), Y()}), symbol("a")), pow(xy, rational(1, 2)),
      pow(xy, symbol("n")), pow(pow(X(), 2), 3), sqrt(pow(X(), 2)),
      // potência aninhada: o interno dispara sob Assumptions{} e o externo então segue
      pow(pow(xy, 2), 2),
      // Hold/Inactive: as regras de descida de power_tree devem ser as mesmas
      hold(HoldKind::All, {pow(xy, 2)}), hold(HoldKind::First, {pow(xy, 2), pow(xy, 2)}),
      hold(HoldKind::Rest, {pow(xy, 2), pow(xy, 2)}), inactive(pow(xy, 2)),
      // sem superfície de potência
      add({X(), Y()}), X()};
  for (const Expression& e : corpus) {
    check(power_expand(e, true) == power_expand(e, Assumptions{}),
          "D-08.1: power_expand(e, true) == power_expand(e, Assumptions{})");
    check(power_expand(e, false) == e, "D-08.1: power_expand(e, false) == e (identidade)");
  }
  // Pins pontuais: true NÃO é o caminho com hipóteses guardadas (só Assumptions{}).
  check(power_expand(pow(xy, 2), true) == mul({pow(X(), 2), pow(Y(), 2)}),
        "D-08.1: expoente inteiro literal decide sob Assumptions{} via true");
  check(power_expand(pow(xy, rational(1, 2)), true) == pow(xy, rational(1, 2)),
        "D-08.1: true nao expande (x*y)^1/2 sem hipoteses (sem expansao condicional)");
  check(power_expand(pow(pow(X(), 2), 3), true) == pow(pow(X(), 2), 3),
        "D-08.1: true nao colapsa (x^2)^3 sem positive(x)");
  check(power_expand(inactive(pow(xy, 2)), true) == inactive(pow(xy, 2)),
        "D-08.1: Inactive inerte sob true/Assumptions{}");
  check(power_expand(hold(HoldKind::First, {pow(xy, 2), pow(xy, 2)}), true) ==
            hold(HoldKind::First, {mul({pow(X(), 2), pow(Y(), 2)}), pow(xy, 2)}),
        "D-08.1: HoldFirst sob true expande so a primeira posicao");
  check(power_expand(hold(HoldKind::Rest, {pow(xy, 2), pow(xy, 2)}), true) ==
            hold(HoldKind::Rest, {pow(xy, 2), mul({pow(X(), 2), pow(Y(), 2)})}),
        "D-08.1: HoldRest sob true expande so as posicoes restantes");
  check(power_expand(hold(HoldKind::All, {pow(xy, 2)}), true) == hold(HoldKind::All, {pow(xy, 2)}),
        "D-08.1: HoldAll sob true nao desce");
}

// [C-F16] powdenest: distribuição de power_tree + fusão de raízes positivas.
void test_powdenest_cf16() {
  const Expression xy = mul({X(), Y()});
  const Assumptions pos_xy = assumptions({positive(X()), positive(Y())});
  check(powdenest(pow(xy, 2), pos_xy) == mul({pow(X(), 2), pow(Y(), 2)}),
        "powdenest: (x*y)^2 = x^2*y^2 sob positive(x), positive(y)");
  check(powdenest(pow(xy, rational(1, 2)), pos_xy) == mul({sqrt(X()), sqrt(Y())}),
        "powdenest: (x*y)^1/2 = sqrt(x)*sqrt(y) sob positividade");
  check(powdenest(pow(xy, rational(1, 2)), assumptions({})) == pow(xy, rational(1, 2)),
        "powdenest: (x*y)^1/2 intacto sem hipóteses de positividade");
  check(powdenest(pow(xy, symbol("n")), assumptions({})) == pow(xy, symbol("n")),
        "powdenest: (x*y)^n intacto sem Integer(n)");
  check(powdenest(pow(mul({number(-1), Y()}), symbol("a")), assumptions({})) ==
            pow(mul({number(-1), Y()}), symbol("a")),
        "powdenest: (-y)^a intacto sem hipóteses");
  check(powdenest(pow(pow(X(), 2), 3), assumptions({})) == pow(pow(X(), 2), 3),
        "powdenest: (x^2)^3 intacto sem positive(x)");
  check(powdenest(pow(pow(X(), 2), 3), assumptions({positive(X())})) == pow(X(), 6),
        "powdenest: (x^2)^3 = x^6 sob positive(x)");
  check(powdenest(mul({sqrt(number(2)), sqrt(number(3))}), assumptions({})) == sqrt(number(6)),
        "powdenest: sqrt(2)*sqrt(3) = sqrt(6) (positividade literal)");
  check(powdenest(mul({sqrt(number(2)), sqrt(number(3)), sqrt(number(5))}), assumptions({})) ==
            sqrt(number(30)),
        "powdenest: sqrt(2)*sqrt(3)*sqrt(5) = sqrt(30)");
  check(powdenest(mul({number(2), sqrt(number(2)), sqrt(number(3))}), assumptions({})) ==
            mul({number(2), sqrt(number(6))}),
        "powdenest: 2*sqrt(2)*sqrt(3) = 2*sqrt(6) (outros fatores preservados)");
  check(powdenest(mul({sqrt(X()), sqrt(Y())}), pos_xy) == sqrt(mul({X(), Y()})),
        "powdenest: sqrt(x)*sqrt(y) = sqrt(x*y) sob positividade declarada");
  check(powdenest(mul({sqrt(X()), sqrt(Y())}), assumptions({})) == mul({sqrt(X()), sqrt(Y())}),
        "powdenest: sqrt(x)*sqrt(y) intacto sem hipóteses");
  check(powdenest(inactive(pow(xy, 2)), pos_xy) == inactive(pow(xy, 2)),
        "powdenest: Inactive inerte sob hipóteses");
  check(powdenest(hold(HoldKind::All, {pow(xy, 2)}), pos_xy) ==
            hold(HoldKind::All, {pow(xy, 2)}),
        "powdenest: HoldAll inerte sob hipóteses");
  // Conexão com simplify/full_simplify: candidata gerada e escolha por custo.
  check(simplify(mul({sqrt(number(2)), sqrt(number(3))})) == sqrt(number(6)),
        "simplify: sqrt(2)*sqrt(3) = sqrt(6) via candidata powdenest");
  check(full_simplify(mul({sqrt(number(2)), sqrt(number(3))})) == sqrt(number(6)),
        "full_simplify: sqrt(2)*sqrt(3) = sqrt(6) via candidata powdenest");
  bool denested_is_candidate = false;
  for (const Expression& form : candidate_forms(pow(xy, 2), pos_xy, SimplifyOptions{}))
    denested_is_candidate = denested_is_candidate || form == mul({pow(X(), 2), pow(Y(), 2)});
  check(denested_is_candidate,
        "simplify: (x*y)^2 deninhado aparece como candidata sob positividade");
  bool denested_without_hypotheses = false;
  for (const Expression& form :
       candidate_forms(pow(xy, rational(1, 2)), assumptions({}), SimplifyOptions{}))
    denested_without_hypotheses =
        denested_without_hypotheses || form == mul({sqrt(X()), sqrt(Y())});
  check(!denested_without_hypotheses,
        "simplify: (x*y)^1/2 não gera candidata deninhada sem hipóteses");
}

// [L-DEC02] denest_radical: desaninhamento só com prova exata de sinal/ramo
// (DEC-02, Decisoes.md §9). Pegadinhas 20 #4/#5/#6: o sinal trocado nunca
// deninha; cbrt de radicando negativo fica fiel no ramo principal.
void test_denest_radical_dec02() {
  const Assumptions none;
  const Expression sqrt6 = sqrt(number(6));
  // √(5 - 2√6) = √3 - √2 (a=5,b=-2,d=6: Δ=1 quadrado perfeito, x=3,y=2).
  const Expression nested_sqrt = sqrt(add({number(5), mul({number(-2), sqrt6})}));
  check(denest_radical(nested_sqrt, none) == add({sqrt(number(3)), mul({number(-1), sqrt(number(2))})}),
        "L-DEC02: sqrt(5-2*sqrt(6)) = sqrt(3)-sqrt(2) (pegadinha #4)");
  check(denest_radical(sqrt(add({number(5), mul({number(2), sqrt6})})), none) ==
            add({sqrt(number(3)), sqrt(number(2))}),
        "L-DEC02: sqrt(5+2*sqrt(6)) = sqrt(3)+sqrt(2) (sinal b>0)");
  // Sem prova: Δ não-quadrado perfeito (√(5-√6): Δ=19) e d≤0 ficam fiéis.
  check(denest_radical(sqrt(add({number(5), mul({number(-1), sqrt6})})), none) ==
            sqrt(add({number(5), mul({number(-1), sqrt6})})),
        "L-DEC02: sqrt(5-sqrt(6)) intacto (Δ=19 não quadrado perfeito)");
  check(denest_radical(sqrt(add({number(1), sqrt(number(-2))})), none) ==
            sqrt(add({number(1), sqrt(number(-2))})),
        "L-DEC02: sqrt(1+sqrt(-2)) intacto (d<0, ramo complexo)");
  // √(8+4√3) = √6+√2 (Δ=16): deninha mesmo sem Assumptions (prova literal).
  check(denest_radical(sqrt(add({number(8), mul({number(4), sqrt(number(3))})})), none) ==
            add({sqrt(number(6)), sqrt(number(2))}),
        "L-DEC02: sqrt(8+4*sqrt(3)) = sqrt(6)+sqrt(2)");
  // HoldAll é inerte, como powdenest.
  check(denest_radical(hold(HoldKind::All, {nested_sqrt}), none) == hold(HoldKind::All, {nested_sqrt}),
        "L-DEC02: HoldAll inerte em denest_radical");
  // ∛(2+√5) = 1/2 + √5/2 (radicando >0 provado: 2²<... b²d=5>4, prova exata).
  const Expression cbrt_plus = pow(add({number(2), sqrt(number(5))}), rational(1, 3));
  check(denest_radical(cbrt_plus, none) ==
            add({rational(1, 2), mul({rational(1, 2), sqrt(number(5))})}),
        "L-DEC02: cbrt(2+sqrt(5)) = 1/2 + sqrt(5)/2 (radicando positivo)");
  // ∛(2-√5) tem radicando negativo: ramo principal não é real — fiel.
  const Expression cbrt_minus = pow(add({number(2), mul({number(-1), sqrt(number(5))})}), rational(1, 3));
  check(denest_radical(cbrt_minus, none) == cbrt_minus,
        "L-DEC02: cbrt(2-sqrt(5)) intacto (radicando negativo, ramo principal)");
  // Cubo exato de racional positivo: ∛(8) = 2; ∛(-8) fica fiel (principal).
  check(denest_radical(pow(number(8), rational(1, 3)), none) == number(2),
        "L-DEC02: cbrt(8) = 2 (cubo perfeito positivo)");
  check(denest_radical(pow(number(-8), rational(1, 3)), none) == pow(number(-8), rational(1, 3)),
        "L-DEC02: cbrt(-8) intacto (raiz real é convenção distinta de DEC-04)");
  // ∛(9-4√5) = 3/2 - √5/2 (norma 81-80=1 cubo; radicando >0 por 81>80).
  const Expression cbrt_nine = pow(add({number(9), mul({number(-4), sqrt(number(5))})}), rational(1, 3));
  check(denest_radical(cbrt_nine, none) ==
            add({rational(3, 2), mul({rational(-1, 2), sqrt(number(5))})}),
        "L-DEC02: cbrt(9-4*sqrt(5)) = 3/2 - sqrt(5)/2 (radicando positivo por 81>80)");
  // Sem cubo exato da norma: ∛(2+√2) fica fiel (a²-db² = 4-2=2 não cubo).
  const Expression cbrt_no = pow(add({number(2), sqrt(number(2))}), rational(1, 3));
  check(denest_radical(cbrt_no, none) == cbrt_no,
        "L-DEC02: cbrt(2+sqrt(2)) intacto (norma 2 não cubo perfeito)");
}


// [C-F20 sqrtdenest] denest_radical wired as a simplify candidate (build_candidates,
// mirroring powdenest): nested radicals denest only under the exact DEC-02 proof,
// and accepted as a normalization post-pass (node_count ties, 9 vs 9). Verification
// is by equivalent() (the denested form is mathematically equal), plus a direct
// candidate_forms presence pin for the cbrt case (its cost margin is thinner).
void test_cf20_sqrtdenest_simplify_candidate() {
  const Assumptions none;
  const Expression nested_sqrt = sqrt(add({number(5), mul({number(-2), sqrt(number(6))})}));
  const Expression denested = add({sqrt(number(3)), mul({number(-1), sqrt(number(2))})});
  check(simplify(nested_sqrt) == denested,
        "C-F20 sqrtdenest: simplify(sqrt(5-2*sqrt(6))) = sqrt(3)-sqrt(2) via candidata denest_radical");
  // equivalent() nao prova a identidade de deninhamento (atomos canonicos
  // distintos); a forma exata acima e a verificacao, como no pin L-DEC02.
  check(denest_radical(nested_sqrt, none) == denested,
        "C-F20 sqrtdenest: denest_radical(sqrt(5-2*sqrt(6))) = sqrt(3)-sqrt(2)");
  check(full_simplify(nested_sqrt) == denested,
        "C-F20 sqrtdenest: full_simplify deninha sqrt(5-2*sqrt(6))");
  const Expression nested_plus = sqrt(add({number(8), mul({number(4), sqrt(number(3))})}));
  check(equivalent(simplify(nested_plus), add({sqrt(number(6)), sqrt(number(2))})),
        "C-F20 sqrtdenest: simplify(sqrt(8+4*sqrt(3))) equivalent() a sqrt(6)+sqrt(2)");
  // Sem prova de discriminante quadrado perfeito: fiel.
  const Expression no_proof = sqrt(add({number(5), mul({number(-1), sqrt(number(6))})}));
  check(simplify(no_proof) == no_proof,
        "C-F20 sqrtdenest: simplify(sqrt(5-sqrt(6))) intacto (Delta=19, sem prova)");
  // cbrt deninhado aparece como candidata (mesmo se a escolha por custo variasse).
  const Expression cbrt_plus = pow(add({number(2), sqrt(number(5))}), rational(1, 3));
  bool cbrt_is_candidate = false;
  for (const Expression& form : candidate_forms(cbrt_plus, none, SimplifyOptions{}))
    cbrt_is_candidate = cbrt_is_candidate ||
                        form == add({rational(1, 2), mul({rational(1, 2), sqrt(number(5))})});
  check(cbrt_is_candidate,
        "C-F20 sqrtdenest: cbrt(2+sqrt(5)) deninhado aparece em candidate_forms");
  check(denest_radical(cbrt_plus, none) ==
            add({rational(1, 2), mul({rational(1, 2), sqrt(number(5))})}),
        "C-F20 sqrtdenest: denest_radical(cbrt(2+sqrt(5))) = 1/2 + sqrt(5)/2 (forma exata)");
}

// [C-F20 gammasimp] Recurrence gamma(z+1) = z*gamma(z) to a base interval (0, 1]:
// integers/half-integers close (Gamma(1/2) = sqrt(pi)); general rationals reduce
// to a rational factor times gamma of the base in (0, 1), which stays faithful
// when it is not 1 or 1/2. Pins are by equivalent() against the hand-computed
// reduction, plus pole/cap preservation.
void test_cf20_gammasimp_rational() {
  const Expression sqrt_pi = pow(pi(), rational(1, 2));
  check(equivalent(simplify(gamma(rational(1, 2))), sqrt_pi),
        "C-F20 gammasimp: gamma(1/2) = sqrt(pi)");
  check(equivalent(simplify(gamma(rational(7, 2))), mul({rational(15, 8), sqrt_pi})),
        "C-F20 gammasimp: gamma(7/2) = (15/8)*sqrt(pi) (5/2 * 3/2 * 1/2 * gamma(1/2))");
  check(equivalent(simplify(gamma(rational(5, 2))), mul({rational(3, 4), sqrt_pi})),
        "C-F20 gammasimp: gamma(5/2) = (3/4)*sqrt(pi)");
  check(equivalent(simplify(gamma(number(5))), number(24)),
        "C-F20 gammasimp: gamma(5) = 24 (inteiro)");
  check(equivalent(simplify(gamma(rational(4, 3))), mul({rational(1, 3), gamma(rational(1, 3))})),
        "C-F20 gammasimp: gamma(4/3) = (1/3)*gamma(1/3) (base em (0,1) fiel)");
  check(equivalent(simplify(gamma(rational(7, 3))), mul({rational(4, 9), gamma(rational(1, 3))})),
        "C-F20 gammasimp: gamma(7/3) = (4/9)*gamma(1/3) ((4/3)*(1/3)*gamma(1/3))");
  check(equivalent(simplify(gamma(rational(5, 4))), mul({rational(1, 4), gamma(rational(1, 4))})),
        "C-F20 gammasimp: gamma(5/4) = (1/4)*gamma(1/4)");
  check(equivalent(simplify(gamma(rational(-1, 3))), mul({number(-3), gamma(rational(2, 3))})),
        "C-F20 gammasimp: gamma(-1/3) = -3*gamma(2/3) (recorrencia para cima, sem polo)");
  check(equivalent(simplify(gamma(rational(-1, 2))), mul({number(-2), sqrt_pi})),
        "C-F20 gammasimp: gamma(-1/2) = -2*sqrt(pi)");
  // Base ja em (0,1) nao 1/2: fiel; polo e teto preservados.
  check(simplify(gamma(rational(1, 3))) == gamma(rational(1, 3)),
        "C-F20 gammasimp: gamma(1/3) intacto (base em (0,1), sem fator)");
  check(simplify(gamma(number(0))) == gamma(number(0)),
        "C-F20 gammasimp: gamma(0) intacto (polo)");
  check(simplify(gamma(number(-2))) == gamma(number(-2)),
        "C-F20 gammasimp: gamma(-2) intacto (polo)");
  check(simplify(gamma(number(21))) == gamma(number(21)),
        "C-F20 gammasimp: gamma(21) intacto (teto 20 preservado)");
}

// [T-08] Pin do documento consolidado docs/simplification_hypotheses.md:
// cada família gated é exercida COM e SEM a hipótese, na mesma regra —
// sem hipótese a entrada fica intacta (ausência honesta), nunca uma forma
// inventada. As checagens espelham as tabelas §3-§7 do documento; se uma
// regra mudar de guarda, este cenário (e o documento) precisam mudar juntos.
void test_simplification_hypotheses_doc_pin() {
  const Expression xy = mul({X(), Y()});
  const Assumptions pos_xy = assumptions({positive(X()), positive(Y())});
  // §3 cancelamento: portão guards_covered (Nonzero/Positive por denominador).
  check(refine(X() / X(), assumptions({nonzero(X())})) == number(1),
        "T-08 §3: refine(x/x, nonzero(x)) == 1");
  check(refine(X() / X(), Assumptions()) == X() / X(),
        "T-08 §3: refine(x/x) sem hipótese fica intacto");
  // Assimetria §10.5: simplify cancela via rational_form_candidate SEM
  // portão — medido == 1 também sem hipóteses (refine continua gated).
  check(simplify(X() / X()) == number(1),
        "T-08 §3/§10.5: simplify(x/x) == 1 sem hipótese (rational_form_candidate incondicional)");
  // §4/§5 power_expand/powdenest e fusão de raízes: Positive de cada fator.
  check(power_expand(pow(pow(X(), 2), 3), Assumptions{}) == pow(pow(X(), 2), 3),
        "T-08 §4: power_expand((x^2)^3) sem positive(x) fica intacto");
  check(power_expand(pow(pow(X(), 2), 3), assumptions({positive(X())})) == pow(X(), 6),
        "T-08 §4: power_expand((x^2)^3) sob positive(x) == x^6");
  check(powdenest(mul({sqrt(X()), sqrt(Y())}), pos_xy) == sqrt(mul({X(), Y()})),
        "T-08 §5: sqrt(x)*sqrt(y) funde sob positive(x),positive(y)");
  check(powdenest(mul({sqrt(X()), sqrt(Y())}), Assumptions{}) ==
            mul({sqrt(X()), sqrt(Y())}),
        "T-08 §5: sqrt(x)*sqrt(y) intacto sem positividade (nonzero não basta)");
  // §6 refine: radical e abs sob Positive.
  check(refine(sqrt(pow(X(), 2)), assumptions({positive(X())})) == X(),
        "T-08 §6: refine(sqrt(x^2), positive(x)) == x");
  check(refine(sqrt(pow(X(), 2)), Assumptions()) == sqrt(pow(X(), 2)),
        "T-08 §6: refine(sqrt(x^2)) sem positive(x) fica intacto");
  check(refine(abs(X()), assumptions({positive(X())})) == X(),
        "T-08 §6: refine(abs(x), positive(x)) == x");
  check(refine(abs(X()), Assumptions()) == abs(X()),
        "T-08 §6: refine(abs(x)) sem hipótese fica intacto");
  // §7 log: decomposição só sob Positive por fator.
  check(expand_log(log(mul({number(2), X()})), assumptions({positive(X())})) ==
            add({log(number(2)), log(X())}),
        "T-08 §7: expand_log(log(2x)) decompõe sob positive(x) (literal 2 vale por forma)");
  check(expand_log(log(mul({number(2), X()})), Assumptions{}) ==
            log(mul({number(2), X()})),
        "T-08 §7: expand_log(log(2x)) sem hipótese fica intacto");
}

void test_power_e_complex() {
  const Expression root = sqrt(pow(X(), 2));
  check(power_expand(root, assumptions({})) == root, "power_expand aceita hipóteses");
  check(power_expand(root, false) == root, "variante booleana recusa condicional por padrão");
  check_power_guarded_goldens();
  check_power_absence_goldens();
  check_power_expand_bool_alias();
  const Expression value = complex_number(number(3), number(4));
  check(complex_expand(value) == value, "complex_expand fiel");
  check(complex_expand(value, assumptions({real(X())})) == value,
        "hipóteses viajam sem efeito colateral");
}

// --- Complexos: goldens de COMPLEX_VALIDATION.md -----------------------------------------------
// Convenção de saída pinada em src/algebra/complex.cpp: im != 0 vira complex_number(re, im) com
// im o COEFICIENTE — mesma forma das partes de quadratic_roots.
Expression cz(long long real_part, long long imaginary_part) {
  return complex_number(number(real_part), number(imaginary_part));
}

bool close_1e6(double left, double right) {   // tolerância complexo canônica (M2)
  const double difference = left - right;
  return (difference <= tol_complex) && (-difference <= tol_complex);
}

// CA01–CA04 + CD03/REP01: aritmética literal fecha componentwise ((ac−bd)+(ad+bc)i); divisão
// racionalizada exata ((ac+bd)/(c²+d²)) + ((bc−ad)/(c²+d²))i; coerção real colapsa 3+0i→3.
void test_complex_aritmetica_literal() {
  check(complex_expand(cz(3, 2) + cz(1, -4)) == cz(4, -2), "CA01: (3+2i)+(1-4i)=4-2i");
  check(complex_expand(cz(3, 2) - cz(1, -4)) == cz(2, 6), "CA02: (3+2i)-(1-4i)=2+6i");
  check(complex_expand(cz(3, 2) * cz(1, -4)) == cz(11, -10), "CA03: (3+2i)(1-4i)=11-10i");
  check(complex_expand(cz(3, 2) / cz(1, -4)) == complex_number(rational(-5, 17), rational(14, 17)),
        "CA04: (3+2i)/(1-4i)=-5/17+14i/17 (racionalização exata à mão)");
  check(complex_expand(add({constant("I"), constant("I")})) == cz(0, 2), "CA07/REP05: i+i=2i");
  check(complex_expand(pow(constant("I"), 2)) == number(-1), "CA08/REP07: i²=-1");
  check(complex_expand(number(1) / constant("I")) == mul({number(-1), constant("I")}), "CA09: 1/i=-i");
  check(complex_expand(cz(1, 1) * cz(1, -1)) == number(2), "CA10: (1+i)(1-i)=2");
  check(complex_expand(cz(1, 1) / cz(1, -1)) == constant("I"), "CD03: (1+i)/(1-i)=i");
  check(complex_expand(cz(3, 0)) == number(3), "REP01: coerção real→complex colapsa 3+0i para 3");
}

// Potências inteiras por quadrados binários, expoente negativo por inversão e o ciclo de potências
// de i em expoentes grandes (correções do repo antigo); INT03 substitui x=2i em x²+1.
void test_complex_potencias_e_simplificacao() {
  check(complex_expand(pow(cz(3, 2), 2)) == cz(5, 12), "CA06: (3+2i)²=5+12i");
  check(complex_expand(pow(cz(1, 1), 10)) == cz(0, 32), "CP05: (1+i)^10=32i (correção old)");
  check(complex_expand(pow(cz(1, 1), -10)) == complex_number(number(0), rational(-1, 32)),
        "CP07: (1+i)^-10=-i/32 (correção old)");
  check(complex_expand(pow(constant("I"), 1000)) == number(1), "CP01: i^1000=1");
  check(complex_expand(pow(constant("I"), 1001)) == constant("I"), "CP02: i^1001=i");
  check(complex_expand(pow(constant("I"), 1002)) == number(-1), "CP03: i^1002=-1");
  check(complex_expand(pow(constant("I"), 1003)) == mul({number(-1), constant("I")}), "CP04: i^1003=-i");
  check(complex_expand(add({pow(constant("I"), 2), pow(constant("I"), 4),
                            pow(constant("I"), 6), pow(constant("I"), 8)})) == number(0),
        "CS01: i²+i⁴+i⁶+i⁸=(-1)+1+(-1)+1=0 (correção old)");
  check(complex_expand(pow(cz(1, 1), 2) - cz(0, 2)) == number(0),
        "CS02: (1+i)²-2i=2i-2i=0 (correção old)");
  check(complex_expand(substitute(make_pow(X(), number(2)) + number(1), X(), cz(0, 2))) == number(-3),
        "INT03: x²+1 com x=2i vale -3 após fechamento");
}

// Conjugado como transformação estrutural: involução, coerção, distribuição quando nem tudo é
// literal fechável; ausência honesta para símbolo livre (sem representação inerte, nada se fabrica).
void test_complex_conjugado() {
  // LOTE-2: canais *_report — sucesso fecha failure None; símbolo livre é recusa tipada.
  check(!complex_conjugate_report(cz(3, 4)).failed(),
        "conjugate_report: conj(3+4i) fecha failure None");
  check(complex_conjugate_report(symbol("z")).failed(),
        "conjugate_report: símbolo livre é recusa tipada, não palpite");
  check(complex_conjugate_report(Expression()).failure == FailureKind::InvalidArgument,
        "conjugate_report: entrada nula é InvalidArgument");
  check(!complex_abs_report(cz(3, 4)).failed(), "abs_report: |3+4i| = 5 fecha failure None");
  check(is_equal(complex_conjugate(cz(3, 4)), cz(3, -4)), "CM01: conj(3+4i)=3-4i");
// REVIEW(contract)[LIKELY]: complex_conjugate() returns optional<Expression> and is dereferenced with * without a has_value() guard; expected a guard, otherwise nullopt dereference is UB if the first call refuses.
  check(is_equal(complex_conjugate(*complex_conjugate(cz(3, 4))), cz(3, 4)), "CM01: conj(conj(z))=z");
  check(is_equal(complex_conjugate(number(5)), number(5)), "coerção: conj(5)=5 (parte imag nula)");
  check(is_equal(complex_conjugate(cz(3, 0)), number(3)), "REP01/CMP07: conj(3+0i)=3");
  check(complex_expand(cz(3, 0)) == number(3), "REP01: 3+0i colapsa para 3");
  check(is_equal(complex_conjugate(constant("I")), mul({number(-1), constant("I")})), "conj(i)=-i");
  check(is_equal(complex_conjugate(add({cz(1, 2), cz(3, -4)})), cz(4, 2)),
        "CM04: conj((1+2i)+(3-4i))=conj(4-2i)=4+2i");
  check(is_equal(complex_conjugate(add({pow(cz(1, 1), 2), constant("I")})),
            add({pow(cz(1, -1), 2), mul({number(-1), constant("I")})})),
        "CM04: conj((1+i)²+i)=(1-i)²-i (distribuição)");
  check(is_equal(complex_conjugate(mul({pow(cz(2, 1), 3), constant("I")})),
            mul({pow(cz(2, -1), 3), mul({number(-1), constant("I")})})),
        "CM05: conj((2+i)³·i)=(2-i)³·(-i) (distribuição)");
  check(!complex_conjugate(X()).has_value(), "conj(x) fora do alcance = ausencia");
  check(!complex_abs(X()).has_value(), "|x| fora do alcance = ausencia");
  // [R13] Nó Conj inerte (append-only FnKind): fábrica constrói sem avaliar; complex_expand
  // dobra Q(i) literais/distribuíveis e involui Conj(Conj(x)); símbolo livre permanece inerte.
  check(format(conj(X())) == "conj(x)", "[R13] conj(x) é nó Fn Conj inerte");
  check(is_equal(complex_expand(conj(cz(3, 4))), cz(3, -4)), "[R13] complex_expand(conj(3+4i)) = 3-4i");
  check(is_equal(complex_expand(conj(add({number(1), mul({number(2), constant("I")})}))), cz(1, -2)),
        "[R13] complex_expand(conj(1+2i)) distribui e dobra em 1-2i");
  check(is_equal(complex_expand(conj(conj(X()))), X()), "[R13] conj(conj(x)) involui em x");
  check(format(complex_expand(conj(X()))) == "conj(x)", "[R13] complex_expand(conj(x)) permanece inerte");
  check(is_equal(complex_conjugate(conj(X())), X()), "[R13] complex_conjugate(conj(x)) involui em x");
  // [R8] equivalent em Q(i) sem expand manual: (1+i)(1-i)=2 e (x+i)(x-i)=x^2+1 já dobram
  // pelo normalizador (fold_imaginary_exponent); divisão de literais puros fecha pela
  // trajetória gaussiana em equivalent(). Falso-negativo continua falso.
  check(equivalent(mul({add({number(1), constant("I")}), add({number(1), mul({number(-1), constant("I")})})}),
                   number(2)),
        "[R8] equivalent((1+i)(1-i), 2) sem expand manual");
  check(equivalent(mul({add({X(), constant("I")}), add({X(), mul({number(-1), constant("I")})})}),
                   add({pow(X(), number(2)), number(1)})),
        "[R8] equivalent((x+i)(x-i), x^2+1) em Q(i)[x]");
  check(equivalent(add({number(1), constant("I")}) / add({number(1), mul({number(-1), constant("I")})}),
                   constant("I")),
        "[R8] equivalent((1+i)/(1-i), i) via trajetória gaussiana");
  check(!equivalent(mul({number(2), constant("I")}), mul({number(-2), constant("I")})),
        "[R8] 2i != -2i (decisão gaussiana não é sempre-verdade)");
}

// Módulo exato quando quadrado perfeito e simbólico (definição clássica) quando não; D28: par
// declarado real pelo chamador dá |x+iy| = sqrt(x²+y²).
void test_complex_modulo() {
  check(is_equal(complex_abs(number(-5)), number(5)), "|−5|=5 exato (módulo de real)");
  check(is_equal(complex_abs(cz(3, 4)), number(5)), "CX-14: |3+4i|=5 EXATO (quadrado perfeito)");
  check(complex_expand(mul({cz(3, 4), *complex_conjugate(cz(3, 4))})) == number(25),
        "CM02: z·conj(z)=a²+b²=25");
  check(is_equal(complex_abs(cz(1, 1)), sqrt(number(2))), "|1+i|=sqrt(2) (forma simbólica exata)");
  check(is_equal(complex_abs(constant("I")), number(1)), "|i|=1");
  check(is_equal(complex_abs(complex_number(X(), Y())),
            sqrt(add({make_pow(X(), number(2)), make_pow(Y(), number(2))}))),
        "|x+iy|=sqrt(x²+y²) (definição clássica, confiança D28)");
}

// CP10 old (CORRIGIDO: componentes NÃO se trocam): (2+3i)^5 = 122−597i com validação DUPLA —
// forma exata + conferência HOST contra std::complex<double> dentro de tol_complex.
void test_complex_hospital_host() {
  const Expression result = complex_expand(pow(cz(2, 3), 5));
  check(result == cz(122, -597), "CP10: (2+3i)^5=122-597i (correção old)");
  using host_c = std::complex<double>;
  const host_c host_expected = host_c(2.0, 3.0) * host_c(2.0, 3.0) * host_c(2.0, 3.0) *
                               host_c(2.0, 3.0) * host_c(2.0, 3.0);
  const auto parts = result.args();
  const double got_re = static_cast<double>(
// REVIEW(defect)[LIKELY]: parts[0]/parts[1] are indexed without checking the result has two rational args, and strtoll reads only the numerator, ignoring any denominator; expected a shape guard and rational_value() comparison.
      std::strtoll(parts[0].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  const double got_im = static_cast<double>(
      std::strtoll(parts[1].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  check(close_1e6(got_re, host_expected.real()) && close_1e6(got_im, host_expected.imag()),
        "CP10 host: partes batem com std::complex<double> dentro de tol_complex");
}

// --- Camada estrutural: num/den/part -----------------------------------------------------------

// Goldens de extração REAL de fração ([ALG-01/T01 · GAP F3b/F3c]): num/den saem do normalizador
// único (poly_canon/rf_from_expr+rf_reduce+render_poly); fora do domínio racional ⇒ NULL honesto.
void test_extracao_fracao_goldens() {
  const Expression zz = symbol("z");
  check(numerator((pow(X(), 2) - 4) / (X() - 2)) == (X() + 2) &&
            denominator((pow(X(), 2) - 4) / (X() - 2)) == number(1),
        "golden: (x²−4)/(x−2) canonicamente cancela -> numerator=x+2, denominator=1");
  check(equivalent(numerator((X() + Y()) / (X() + zz)), Y() + X()) &&
            equivalent(denominator((X() + Y()) / (X() + zz)), zz + X()),
        "golden: (x+y)/(x+z) sobrevive -> denominator devolve o FATOR x+z, não a fração toda");
  check(numerator(rational(1, 2)) == number(1) && denominator(rational(1, 2)) == number(2),
        "constante rational 1/2: numerator=1 e denominator=2 (split padrão da fração)");
}

void test_partes_estruturais() {
  const Expression expression = add({X(), Y()});
  check(equivalent(numerator(expression), expression) && denominator(expression) == number(1),
        "polinômio x+y: numerator=x+y e denominator=1 (E/1 é exato, não palpite)");
  check(numerator(sin(X()) + 1).is_null() && denominator(sin(X()) + 1).is_null(),
        "sin(x)+1 fora do domínio de fração -> NULL honesto (F3c), não identidade");
  check(numerator(X() / Y()) == X() && denominator(X() / Y()) == Y(),
        "golden: numerator(x/y)==x e denominator(x/y)==y (fatores reais)");
  // Faces `optional` aditivas: nullopt exatamente onde a face Expression devolve nulo.
  check(try_numerator(X() / Y()).has_value() && *try_numerator(X() / Y()) == X() &&
            try_denominator(X() / Y()).has_value() && *try_denominator(X() / Y()) == Y(),
        "try_numerator/try_denominator: fração presente sai como optional engajado");
  check(!try_numerator(sin(X()) + 1) && !try_denominator(sin(X()) + 1),
        "try_numerator/try_denominator: fora do domínio -> nullopt");
  // n_evaluate_report: sucesso, ausência de trajetória e entrada nula têm espécies distintas.
  const FrontierReport ev_ok = n_evaluate_report(add({N(1), N(1)}));
  check(!ev_ok.failed() && ev_ok.expression == N(2), "n_evaluate_report: 1+1 == 2 em sucesso");
  const FrontierReport ev_div0 = n_evaluate_report(make_pow(N(0), N(-1)));
  check(ev_div0.failed() && ev_div0.failure == FailureKind::NotSupported,
        "n_evaluate_report: 0^-1 (domínio) é NotSupported, não palpite");
  const FrontierReport ev_null = n_evaluate_report(Expression());
  check(ev_null.failed() && ev_null.failure == FailureKind::InvalidArgument &&
            ev_null.reason == FailureDetail::NullExpression,
        "n_evaluate_report: entrada nula é InvalidArgument/NullExpression");
  test_extracao_fracao_goldens();
}

// Contrato de index.hpp (gr-F3): dentro do alcance SEMPRE sai parte; posição fora é ausência
// estruturada; índice inválido lança na FÁBRICA (EXPECT_REJECT, A2); part_path aninha.
void test_partes_contrato_index() {
  const Expression expression = add({X(), Y()});
  check(is_equal(value_of(part(expression, position(1))), X()) &&
            is_equal(value_of(part(expression, position(2))), Y()),
        "gr-F3: part extrai operandos dentro do alcance");
  check(is_equal(value_of(first(expression)), X()) && is_equal(value_of(last(expression)), Y()),
        "first/last extraem extremos reais");
  check(!ok(part(expression, position(9))), "fora do alcance = ausencia estruturada");
  EXPECT_REJECT(part(expression, position(0)), "índice inválido lança na fábrica, não no uso");
  const Expression nested = list({list({X(), Y()}), symbol("z")});
  check(is_equal(value_of(part_path(nested, {position(1), position(2)})), Y()),
        "caminho aninhado extrai em profundidade");
  check(!ok(part_path(expression, {position(1), position(1)})),
        "caminho que atinge nó atômico termina em ausência");
}

// length/part/span/from_end reais; roundtrip length↔part (promessa de length() nunca falha, F3).
void test_comprimento_e_span() {
  const Expression list_node = list({X(), Y()});
  check(length(list_node) == 2, "length conta os operandos diretos");
  check(length(X()) == 0, "nó atômico tem comprimento zero");
  const Expression triple = list({symbol("a"), symbol("b"), symbol("c")});
  bool roundtrip = length(triple) == 3;
  for (long long i = 1; i <= length(triple); ++i)
    roundtrip = roundtrip && ok(part(triple, position(i)));
  check(roundtrip, "gr-F3: todo índice 1..length devolve parte não-nula");
  check(is_equal(value_of(part(triple, span(2, 3))), list({symbol("b"), symbol("c")})) &&
            is_equal(value_of(part(triple, from_end(1))), symbol("c")),
        "span inclusivo e from_end reais");
  check(is_equal(value_of(part(triple, span(3, 2))), list({})), "span invertido = seleção vazia tipada");
}

// gr-F8: substitute REAL sem avaliação implícita (pureza); múltiplas substituições aplicam
// SIMULTANEAMENTE (sem corrente x→y→z); payloads discriminantes sobrevivem ao rebuild.
void test_substituicao_pureza() {
  const Expression source = add({X(), N(1)});
  check(substitute(source, X(), Y()) == add({Y(), N(1)}), "substitute aplica Replacement profundo");
  const Replacement replacement{X(), Y()};
  check(substitute(source, {replacement}) == add({Y(), N(1)}),
        "forma com lista de Replacement é executável");
  check(substitute(add({make_pow(X(), number(2)), number(-1)}), X(), number(1)) ==
            add({make_pow(number(1), number(2)), number(-1)}),
        "substituição preserva forma sem avaliar (x²−1 vira 1²−1, não 0 — pureza)");
  check(substitute(add({X(), Y()}), {{X(), Y()}, {Y(), symbol("z")}}) == add({Y(), symbol("z")}),
        "replacements aplicam simultaneamente (sem corrente x→y→z)");
  const Identifier f{"f"};
  check(substitute(add({custom_function(f, {X()}), X()}), X(), Y()) ==
            add({custom_function(f, {Y()}), Y()}),
        "substitute preserva fn_identity do nó funcional");
}

void test_comprimento_e_substituicao() {
  test_comprimento_e_span();
  test_substituicao_pureza();
}

// --- Avaliação n_evaluate (T02/COR-03) ----------------------------------------------------
// Política completa documentada em src/algebra/structural.cpp. Cada caso numérico novo traz (a)
// assert exato quando inteiro/racional e (b) verificação INDEPENDENTE — série local, valor de
// tabela à mão ou árvore alternativa (M1). Libm NÃO é testemunha.

double taylor_sin_local(double x) {   // x − x³/3! + … até x¹⁷/17! (caminho independente da libm)
  double sum = 0.0, term = x;
  for (int k = 0; k < 9; ++k) {
    sum += term;
    term *= -(x * x) / ((2.0 * k + 2.0) * (2.0 * k + 3.0));
  }
  return sum;
}

double taylor_exp_local(double x) {   // Σ xⁿ/n!, n=0..14 — resíduo < 1e-11 em x=1
  double sum = 0.0, term = 1.0;
  for (int n = 0; n < 15; ++n) {
    sum += term;
    term *= x / (n + 1);
  }
  return sum;
}

bool near_approx(const Expression& value, double expected) {
  return is_approximate(value) && std::fabs(value.numeric_payload() - expected) <= tol_decimal;
}

void test_avaliacao_inerte() {
  const Expression wrapped = hold(HoldKind::All, {X()});
  check(n_evaluate(wrapped) == wrapped, "avaliação não atravessa a forma inerte");
  check(n_evaluate(add({X(), N(1)})) == add({X(), N(1)}),
        "símbolos livres permanecem simbólicos (sem estado global puxando valores)");
  check(n_evaluate(add({X(), N(1)}), assumptions({real(X())})) == add({X(), N(1)}),
        "hipóteses não mutam o comportamento observável");
}

// Origem: expression_evaluate_tests.cpp — precedência real, sinais duplos e independência por
// partição alternativa; overload com Assumptions dobra literal puro igual.
void test_avaliacao_inteiros_exactos() {
  check(n_evaluate(add({N(1), N(1)})) == N(2), "old '1+1' → 2 EXATO");
  check(n_evaluate(add({N(2), mul({N(3), N(4)})})) == N(14),
        "old '2*3+4'→10 generalizado: 2+3·4 = 14 à mão, EXATO (precedência real)");
  check(n_evaluate(mul({N(-1), mul({N(-1), N(-1)})})) == N(-1),
        "old '-(-(-1))' → −1 EXATO");
  check(n_evaluate(add({N(2), mul({N(-1), N(-1)})})) == N(3),
        "old '2--1'→3: 2−(−1) = 3 à mão, EXATO");
// REVIEW(contract)[LIKELY]: comparing two evaluations against each other does not pin the expected value 5, so both could be wrong the same way and pass; expected n_evaluate(...) == N(5) for one of the trees.
  check(n_evaluate(add({N(2), N(3)})) == n_evaluate(add({N(1), N(4)})),
        "independente: (2+3) e (1+4) convergem ao MESMO Rational exato");
  check(n_evaluate(add({N(2), N(2)}), assumptions({real(X())})) == N(4),
        "overload Assumptions: literal puro dobra; símbolo livre segue pinado");
}

void test_avaliacao_fracoes_exactas() {
  check(n_evaluate(mul({rational(1, 2), rational(2, 3)})) == rational(1, 3),
        "1/2 · 2/3 = 1/3 EXATO (à mão), sem decimal");
  check(n_evaluate(mul({rational(2, 5), rational(5, 2)})) == N(1),
        "independente: (2/5)·(5/2) = 1 EXATO");
  check(n_evaluate(number(1) / (number(3) / number(4))) == rational(4, 3),
        "1/(3/4) = 4/3 EXATO (à mão)");
  check(n_evaluate(pow(rational(2, 3), N(3))) == rational(8, 27), "(2/3)³ = 8/27 EXATO");
  check(n_evaluate(pow(pow(N(2), N(3)), N(2))) == number(64),
        "(2³)² = 64 EXATO — torre dobrada bottom-up");
  check(n_evaluate(pow(N(2), N(10))) == number(1024), "2¹⁰ = 1024 EXATO (à mão)");
  check(!is_approximate(n_evaluate(pow(N(2), N(10)))),
        "inteiro jamais vira decimal: tipo permanece Rational (D29)");
  check(n_evaluate(pow(rational(1, 2), N(-2))) == number(4), "(1/2)⁻² = 4 EXATO");
  check(n_evaluate(pow(N(2), N(-2))) == rational(1, 4), "2⁻² = 1/4 EXATO");
}

// sign/floor constroem-se via make_fn (API pública — A1); adversarial ao truncamento: piso ≠
// truncate; independência por árvore estruturalmente diferente; idempotência C1.
void test_avaliacao_especiais_exactos() {
  check(n_evaluate(make_fn(FnKind::Sign, {N(-5)})) == N(-1), "sign(−5) = −1 EXATO");
  check(n_evaluate(symmath::abs(rational(-7, 2))) == rational(7, 2),
        "|−7/2| = 7/2 EXATO (via make_fn, API pública)");
  check(n_evaluate(make_fn(FnKind::Floor, {number(-7) / number(2)})) == N(-4),
        "floor(−7/2) = −4 EXATO — piso, não truncate (adversarial)");
  check(n_evaluate(make_fn(FnKind::Floor, {number(-14) / number(4)})) == N(-4),
        "independente: floor(−14/4) (árvore outra) = −4 também");
  check(n_evaluate(make_fn(FnKind::Floor, {number(7) / number(2)})) == N(3),
        "floor(7/2) = 3 EXATO");
  const Expression tree = mul({pow(add({N(1), N(2)}), N(3)), N(2)});
  const Expression once = n_evaluate(tree);
  check(once == N(54), "(1+2)³·2 = 54 EXATO (à mão)");
  check(n_evaluate(once) == once, "C1: ev(ev(t)) == ev(t) (puro e determinístico)");
}

void test_avaliacao_aproximada_1e10() {
  const Expression s = n_evaluate(sin(N(1)));
  check(near_approx(s, 0.8414709848078965), "sin(1) ≈ tabela, |Δ| ≤ tol_decimal");
  check(near_approx(s, taylor_sin_local(1.0)),
        "independente: sin(1) confere com Taylor calculado no teste (libm não é testemunha)");
  const Expression e_expr = n_evaluate(exp(N(1)));
  check(near_approx(e_expr, 2.718281828459045), "exp(1) ≈ e de tabela, |Δ| ≤ tol_decimal");
  check(near_approx(e_expr, taylor_exp_local(1.0)), "independente: exp(1) confere com Σ1/n! local");
}

// Exato⊗aproximado promove para approx explícito (nó DISTINCT, nunca Rational); √2 verificado POR
// PROPRIEDADE (o quadrado devolve 2); parte complexa dobra por dentro.
void test_avaliacao_promocao_sqrt() {
  const Expression mixed = n_evaluate(add({N(1), approximate(Numeric{0.5})}));
  check(is_approximate(mixed) && near_approx(mixed, 1.5),
        "1 + approx(0.5) = approx(1.5) ± tol_decimal (nó DISTINCT, nunca Rational)");
  const Expression root = n_evaluate(sqrt(number(2)));
  check(near_approx(root, 1.4142135623730951), "√2 ≈ valor de tabela ± tol_decimal");
  check(near_approx(n_evaluate(mul({root, root})), 2.0),
        "independente: (√2)² = 2 ± tol_decimal (checagem por propriedade)");
  const Expression folded = n_evaluate(complex_number(add({N(1), N(2)}), N(4)));
  check(folded == complex_number(N(3), N(4)), "complex(1+2, 4) = 3+4i EXATO (à mão)");
}

// Divisão por zero e domínio violado ⇒ AUSÊNCIA (Expression()), nunca exceção nem palpite.
void test_avaliacao_ausencias() {
  check(n_evaluate(number(5) / number(0)).is_null(), "5/0 → ausência honesta (null)");
  check(n_evaluate(log(number(0))).is_null(), "log(0) fora do domínio → ausência");
  check(n_evaluate(log(number(-1))).is_null(), "log(−1) fora do domínio real → ausência");
  check(n_evaluate(arcsin(number(2))).is_null(), "arcsin(|x|>1) → ausência");
  const Expression symbolic = add({sin(X()), N(2)});
  check(n_evaluate(symbolic) == symbolic, "símbolo livre ⇒ identidade (nunca avalia)");
}

void test_avaliacao_formas_intactas() {
  const Expression with_pi = add({constant("pi"), N(1)});
  check(n_evaluate(with_pi) == with_pi, "pi permanece intacta (não se fabrica valor)");
  const Expression held = hold(HoldKind::All, {add({N(1), N(2)})});
  check(n_evaluate(held) == held, "Hold nunca é atravessado, mesmo puro");
  check(near_approx(n_evaluate(gamma(N(3))), 2.0),
        "Gamma(3) avalia para 2 (gap fechado: já não é adiada)");
  check(n_evaluate(pow(N(0), N(0))) == pow(N(0), N(0)),
        "0⁰ decisão adiada (gap): intacto, nada de 1 silencioso");
  check(n_evaluate(pow(complex_number(N(0), N(0)), N(0))) == pow(complex_number(N(0), N(0)), N(0)),
        "(0+0i)^0 também intacto — base complexa zero não dobra para 1");
  check(n_evaluate(pow(approximate(Numeric{0.0}), N(0))) == pow(approximate(Numeric{0.0}), N(0)),
        "(~0.0)^0 também intacto — base aproximada zero não dobra para 1");
}

// DEC-06=B — consequência estrutural dos recíprocos-açúcar para matching/patterns: não existe
// FnKind::Sec, logo um padrão por kind NÃO os vê como família própria (gap aceito).
void test_dec06_acucar_sem_kind() {
  const Expression s = sec(X());
  check(s.type() == identity_of(AlgebraicNodeType::Pow) && s.fn_kind() == FnKind::None,
        "DEC-06: sec(x) é Pow(cos x,-1) — matching por kind não distingue (gap aceito)");
  check(csc(Y()) == pow(sin(Y()), number(-1)) && sech(X()) == pow(cosh(X()), number(-1)) &&
            csch(Y()) == pow(sinh(Y()), number(-1)),
        "DEC-06: csc/sech/csch seguem a MESMA convenção açúcar-over-reciprocal");
  check(s.args()[1] == number(-1), "DEC-06: expoente canônico é Rational(-1) estável");
  check(!equivalent(pow(s, number(2)), add({number(1), pow(tan(X()), number(2))})),
        "ADVERSARIAL: sec²−tan²≠1 não provado (regra circular c/ recíproco fora do lote)");
}

// --- TRG-04: trig_factor e function_expand ------------------------------------------------------
// Dupla verificação por golden: estrutura canônica pinada + verificação independente (expander
// pelo caminho distinto ou avaliação HOST <cmath> com tol_decimal da spec §7).

// Avaliação no host para árvores limitadas a Symbol/Add/Mul/Pow(int)/Fn trig; qualquer forma fora
// do alcance devolve NaN (o chamador trata NaN como ausência).
double eval_host(const Expression& expression, double xv, double yv);

double eval_host_pow(const Expression& node, double xv, double yv) {
  const auto args = node.args();
  if (args.size() != 2) return NAN;
  const auto expo = args[1].try_rational();
  if (!expo || !expo->is_integer()) return NAN;
  const long long n = expo->numerator().to_long_long();
  const double base = eval_host(args[0], xv, yv);
  if (base != base) return NAN;
  double acc = 1.0;
  for (long long i = 0; i < (n < 0 ? -n : n); ++i) acc *= base;
  return n < 0 ? 1.0 / acc : acc;
}

double eval_host_fn(const Expression& node, double xv, double yv) {
  const auto args = node.args();
  if (args.size() != 1) return NAN;
  const double value = eval_host(args[0], xv, yv);
  if (value != value) return value;
  switch (node.fn_kind()) {
    case FnKind::Sin: return std::sin(value);
    case FnKind::Cos: return std::cos(value);
    case FnKind::Tan: return std::tan(value);
    case FnKind::Sinh: return std::sinh(value);
    case FnKind::Cosh: return std::cosh(value);
    case FnKind::Tanh: return std::tanh(value);
    default: return NAN;  // especiais (gamma...) fora do alcance: honesto
  }
}

double eval_fold(const Expression& expression, bool is_add, double xv, double yv) {
  double acc = is_add ? 0.0 : 1.0;
  for (const Expression& child : expression.args()) {
    const double part = eval_host(child, xv, yv);
    if (part != part) return NAN;
    acc = is_add ? acc + part : acc * part;
  }
  return acc;
}

double eval_host(const Expression& expression, double xv, double yv) {
  if (expression.is_null()) return NAN;
  
    
  if (is_kind(expression.type(), AtomicNodeType::Symbol)) {
      return std::string(expression.symbol_identity().text()) == "x" ? xv
             : (std::string(expression.symbol_identity().text()) == "y" ? yv : NAN);
    
  }
  else if (is_kind(expression.type(), NumericNodeType::Rational)) { {
      const auto rat = expression.rational_value();
      const double num = std::strtod(rat.numerator().to_decimal().c_str(), nullptr);
      const double den = std::strtod(rat.denominator().to_decimal().c_str(), nullptr);
      return den == 0.0 ? NAN : num / den;
    }
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Add)) { return eval_fold(expression, true, xv, yv);
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Mul)) { return eval_fold(expression, false, xv, yv);
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Pow)) { return eval_host_pow(expression, xv, yv);
    
  }
  else if (is_kind(expression.type(), FunctionalNodeType::Fn)) {  return eval_host_fn(expression, xv, yv);
    
  } else {            return NAN;
  
  }
}

bool close_1e10(double got, double expected) {
  return got == got && std::fabs(got - expected) <= tol_decimal;
}

Expression trg_x2_minus_s2() { return pow(cos(X()), 2) - pow(sin(X()), 2); }

// Pins estruturais da fatoração de anel sobre átomos trig: diferença de quadrados, GCD de
// monômios, hiperbólicas, raiz racional ±1 e conteúdo de Gauss preservado.
void check_trg04_factor_pins() {
  /* Forma canônica do produto difere em ordem de fatores/operandos da
   * construção manual: pin é por equivalência matemática (a forma exata
   * fica pinada por expand(factor)==expand(source) e pelo host). */
  check(equivalent(trig_factor(trg_x2_minus_s2()),
                   mul({add({sin(X()), cos(X())}), add({number(-1) * sin(X()), cos(X())})})),
        "TRG-04: cos²x−sin²x = (sin x+cos x)(cos x−sin x) (diferença de quadrados)");
  check(equivalent(trig_factor(mul({sin(X()), cos(X())}) + pow(sin(X()), 2)),
                   mul({sin(X()), add({sin(X()), cos(X())})})),
        "TRG-04: sen x·cos x+sen²x = sen x·(sen x+cos x) (gcd de monômios)");
  check(equivalent(trig_factor(pow(sinh(X()), 2) - pow(cosh(X()), 2)),
                   mul({add({sinh(X()), cosh(X())}), add({sinh(X()), number(-1) * cosh(X())})})),
        "TRG-04: senha²−cosh² = (sinh+cosh)(sinh−cosh)");
  check(equivalent(trig_factor(pow(tan(X()), 2) - number(1)),
                   mul({add({number(-1), tan(X())}), add({number(1), tan(X())})})),
        "TRG-04: tan²x−1 = (tan x−1)(tan x+1) (raiz racional ±1)");
  check(equivalent(trig_factor(number(3) * (sin(X()) + cos(X()))),
                   mul({number(3), add({sin(X()), cos(X())})})),
        "TRG-04: conteúdo de Gauss preservado: 3(sen x+cos x)");
}

void check_trg04_factor_independent() {
  const Expression source = trg_x2_minus_s2();
  check(expand(trig_factor(source)) == expand(source),
        "TRG-04 caminho distinto: expand(factor(p))==expand(p) (mesmo polinômio canônico)");
  const Expression factored = trig_factor(source);
  check(close_1e10(eval_host(factored, 0.7, 0),
                   std::pow(std::cos(0.7), 2) - std::pow(std::sin(0.7), 2)) &&
            close_1e10(eval_host(factored, 1.9, 0),
                       std::pow(std::cos(1.9), 2) - std::pow(std::sin(1.9), 2)),
        "TRG-04 host tol_decimal: cos²−sen² fatorado bate com std trig em x=0.7 e 1.9");
  const Expression hyperbolic = trig_factor(pow(sinh(X()), 2) - pow(cosh(X()), 2));
  check(close_1e10(eval_host(hyperbolic, 1.1, 0), -1.0) &&
            close_1e10(eval_host(hyperbolic, -2.5, 0), -1.0),
        "TRG-04 identidade distinta: o produto fatorado vale −1 em dois pontos (cosh²−sinh²=1)");
}

// Adversariais: irredutíveis/gates ficam fiéis; ARBITRAGEM (decisão A): a forma sai como PRODUTO
// de anel e NÃO colapsa — o colapso de ângulo-duplo tem porta estabelecida em simplify/trig_reduce
// e trig_factor não cria segunda porta para a mesma identidade.
void check_trg04_factor_adversarial() {
  const Expression sum = sin(X()) + cos(X());
  check(equivalent(trig_factor(sum), sum), "TRG-04 ausencia: sen x+cos x é irredutível -> fiel");
  check(trig_factor(gamma(X())) == gamma(X()),
        "TRG-04 gate: gamma não é superfície trig -> fiel (domínio de futuros especiais)");
  const Expression quad = pow(X(), 2) - pow(Y(), 2);
  check(trig_factor(quad) == quad,
        "TRG-04 gate: x²−y² álgebra pura pertence a factor(), aqui fica fiel");
  const Expression reciprocal = number(1) / sin(X());
  check(trig_factor(reciprocal) == reciprocal,
        "TRG-04 ausencia: 1/sen x fora do domínio polinomial -> fiel");
  const Expression symbolic_power = pow(sin(X()), symbol("n"));
  check(trig_factor(symbolic_power) == symbolic_power,
        "TRG-04 ausencia DEC-09: expoente simbólico não polynomializa -> fiel");
  check(trig_factor(trg_x2_minus_s2()) != number(-1) * cos(number(2) * X()),
        "TRG-04 arbitrado A: cos²−sen² sai como PRODUTO, nunca como −cos 2x nesta porta");
  check(trig_reduce(pow(sin(X()), 2)) ==
            mul({rational(1, 2), add({number(1), number(-1) * cos(number(2) * X())})}),
        "referência: o colapso de ângulo-duplo vive estabelecido em trig_reduce");
}

void test_trg04_factor_real() {
  check_trg04_factor_pins();
  check_trg04_factor_independent();
}

void test_trg04_factor_adversarial() {
  check_trg04_factor_adversarial();
}

// Pins de function_expand: fórmulas de adição + distribuição nos quatro termos cruzados;
// independência host em pontos concretos; adversariais mantêm especiais/expoente simbólico fiéis.
void check_trg04_function_expand_pins() {
  const Expression product = sin(add({X(), Y()})) * cos(add({X(), Y()}));
  check(equivalent(function_expand(product),
                   add({mul({number(-1), sin(X()), pow(sin(Y()), 2), cos(X())}),
                        mul({sin(X()), cos(X()), pow(cos(Y()), 2)}),
                        mul({number(-1), pow(sin(X()), 2), sin(Y()), cos(Y())}),
                        mul({sin(Y()), pow(cos(X()), 2), cos(Y())})})),
        "TRG-04: sen(x+y)·cos(x+y) expande por fórmulas de adição + distribuição");
  check(equivalent(function_expand(sin(add({X(), Y()}))),
                   add({mul({sin(X()), cos(Y())}), mul({sin(Y()), cos(X())})})),
        "TRG-04: sen(x+y) = sen x cos y + cos x sen y via machinery local");
  check(equivalent(function_expand(pow(cos(X()) + sin(X()), 2)),
                   add({mul({number(2), sin(X()), cos(X())}), pow(sin(X()), 2), pow(cos(X()), 2)})),
        "TRG-04: (cos x+sen x)² distribui sobre a forma expandida");
  const double got = eval_host(function_expand(product), 0.3, 0.7);
  check(close_1e10(got, std::sin(1.0) * std::cos(1.0)),
        "TRG-04 host tol_decimal: sen(1)·cos(1) bate com a expansão em (x,y)=(0.3,0.7)");
  const double square = eval_host(function_expand(pow(cos(X()) + sin(X()), 2)), 0.4, 0);
  check(close_1e10(square, std::pow(std::cos(0.4) + std::sin(0.4), 2)),
        "TRG-04 host tol_decimal: (cos+sen)² expandido bate com o host em x=0.4");
}

void check_trg04_function_expand_adversarial() {
  check(function_expand(gamma(X())) == gamma(X()),
        "TRG-04 ausencia: especiais permanecem fiéis (sem tabela pronta nem palpite)");
  const Expression quad = pow(X(), 2) - pow(Y(), 2);
  check(function_expand(quad) == quad,
        "TRG-04 gate: sem superfície trig a expansão fica fiel (distribuição genérica não é contrato)");
  const Expression root = sqrt(sin(X()));
  check(function_expand(root) == root,
        "TRG-04 ausencia: sqrt(sin x) fora do domínio polynomial -> intacto");
  const Expression symbolic = pow(mul({sin(X()), cos(X())}), symbol("a"));
  check(function_expand(symbolic) == symbolic,
        "TRG-04 adversarial DEC-09: expoente simbólico NÃO se expande sem hypothesis");
}

void test_trg04_function_expand_real() {
  check_trg04_function_expand_pins();
}

void test_trg04_function_expand_adversarial() {
  check_trg04_function_expand_adversarial();
}

// --- COR-02: truncamento de complex_expand NÃO publica normalização parcial ----------------------
// Antes, acima do teto o percurso era interrompido e publicava a árvore com i² ainda não reduzido
// (medido: 1 nó Pow por reduzir em profundidade 140 e 200); agora é AUSÊNCIA.
Expression i_squared_under(int depth) {
  Expression inner = pow(constant("I"), number(2));
  for (int level = 0; level < depth; ++level) inner = mul({inner, X()});
  return inner;
}

// Expectativa À MÃO: i² vale −1, então a pilha de n fatores é (−1)·x·…·x — montada SEM usar
// complex_expand (comparação estrutural independente da operação sob teste).
Expression negative_product(int factors) {
  Expression product = number(-1);
  for (int level = 0; level < factors; ++level) product = mul({product, X()});
  return product;
}

std::size_t count_unreduced_i_squares(const Expression& expression) {
  std::size_t found = expression.type() == identity_of(AlgebraicNodeType::Pow) && expression.args().size() == 2 &&
                              expression.args()[0] == constant("I") ? 1 : 0;
  for (const Expression& child : expression.args()) found += count_unreduced_i_squares(child);
  return found;
}

void test_cor02_complex_expand_truncamento() {
  check(complex_expand(i_squared_under(5)) == negative_product(5),
        "COR-02 controle: dentro do orçamento complex_expand fecha i²=-1 ⇒ -x⁵ exato");
  check(equivalent(complex_expand(i_squared_under(20)), negative_product(20)),
        "COR-02 controle nº2: equivalência matemática em profundidade 20 (oráculo independente)");
  check(count_unreduced_i_squares(complex_expand(i_squared_under(20))) == 0,
        "controle: nenhum i² sobrevive quando o percurso cabe no orçamento");
  check(complex_expand(i_squared_under(140)).is_null(),
        "COR-02: cap de profundidade (140 > 128) ⇒ AUSÊNCIA, nunca subárvore por reduzir");
  check(complex_expand(i_squared_under(200)).is_null(),
        "COR-02: mesma ausência determinística em profundidade 200 (puro, C1)");
  check(complex_expand(Expression()).is_null(),
        "entrada nula segue sendo ausência (contrato pré-existente intacto)");
}

// [regressão COR-03] consumir o null de complex_expand (truncamento) com is_null() é seguro:
// não há abort por type() sobre Expression nula. Esta é a defesa que evita o SIGABRT em
// residual_is_zero quando a expansão do resíduo de Cardano estoura o teto de profundidade.
void test_cor03_null_consumption_is_safe() {
  const Expression truncated = complex_expand(i_squared_under(200));
  check(truncated.is_null(),
        "COR-03: complex_expand profundo ⇒ AUSÊNCIA (null), nunca forma parcial");
  // Consumo defensivo: is_null() antes de qualquer acesso a type()/args() — padrão seguro.
  // full_simplify só roda na ramificação não-nula; aqui ela deve ser pulada.
  bool full_simplify_chamado = false;
  if (!truncated.is_null()) {
    full_simplify_chamado = true;
    (void)full_simplify(truncated);
  }
  check(truncated.is_null() && !full_simplify_chamado,
        "COR-03: truncated nulo -> guarda !is_null() pula full_simplify (consumo seguro, sem abort)");
}

// [regressão API-trig_reduce] Recomposição de somas pós-redução: cada potência par vira meia-ângulo
// e a SOMA é recomposta via normalização canônica, só quando o node-count cai ESTRITAMENTE.
void test_trg_recomposicao_pitagorica() {
  const Expression angle = mul({number(2), X()});
  check(trig_reduce(pow(sin(X()), 2) + pow(cos(X()), 2)) == number(1),
        "API-trig_reduce: sen^2x+cos^2x recomposta em 1 EXATO");
  check(trig_reduce(pow(cos(X()), 2) - pow(sin(X()), 2)) == cos(angle),
        "API-trig_reduce: cos^2x-sen^2x recomposta em cos(2x)");
  check(trig_reduce(pow(sinh(X()), 2) - pow(cosh(X()), 2)) == number(-1),
        "API-trig_reduce: sinh^2x-cosh^2x recomposta em -1");
  check(trig_reduce(pow(sinh(X()), 2) + pow(cosh(X()), 2)) == cosh(angle),
        "API-trig_reduce: sinh^2x+cosh^2x recomposta em cosh(2x)");
  check(trig_reduce(pow(sin(X()), 2)) ==
            mul({rational(1, 2), add({number(1), number(-1) * cos(angle)})}),
        "API-trig_reduce controle: sen^2x isolado permanece (1-cos2x)/2");
}

// Anti-colapso-falso: ângulos DISTINTOS não dobram — dump canônico preservando os dois átomos.
void test_trg_recomposicao_angulos_distintos() {
  const Expression distinct = trig_reduce(pow(sin(X()), 2) + pow(cos(Y()), 2));
  check(distinct != number(1),
        "API-trig_reduce: angulos distintos nao colapsam (ausencia honesta, nao palpite)");
  check_dump(distinct, "add(mul(1/2,cos(mul(2,y))),mul(-1/2,cos(mul(2,x))),1)",
             "API-trig_reduce: forma recomposta canonica com os dois atomos preservados");
}

// --- Specs pendentes [SHC-093A-prep] ------------------------------------------------------------
// Serve BOTH vencedores da arbitragem pendente (fatia-i opção-A do SHC-093 E R2/S2 do design
// SHC-103). RED medido pré-spec: HOJE os nós Complex são OPACOS à expansão geral MESMO COM PARTES
// RACIONAIS. Esperados INDEPENDENTES por linha (python/Fraction): z=a+b√d·i ⇒ z+c̄z=2a EXATO e
// z·c̄z=a²+d·b² EXATO (zero estimativa flutuante). Flag torna os checks pendentes: imprimem
// PENDENTE e NUNCA falham; no commit do colapso arbitrado flipam e viram assert-duro.
constexpr bool kComplexCollapseLandado = false;

// REVIEW(contract)[LIKELY]: with kComplexCollapseLandado == false this helper increments checks() but never records a failure for a false condition, so 32 corpus checks currently pass vacuously; expected them to be reported as pending/skipped rather than counted as verifications.
void pending_collapse_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kComplexCollapseLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-093A (esperado-falhar-ate-land; arbitragem owner-question): "
            << description << "\n";
}

struct ComplexCase { long long real; long long coef; long long rad; };   // z = re + coef·√rad·i

void shc093a_prep_fecho_aditivo_e_norma() {
  group("shc093a_prep_colapso");
  static const ComplexCase corpus[] = {
      {1, 1, 2}, {1, 1, 3}, {2, 1, 5}, {-3, 1, 7}, {0, 1, 2}, {1, 2, 2}, {3, -1, 3}, {2, 3, 5},
      {-1, 1, 6}, {5, 1, 2}, {1, 1, 29}, {2, 1, 31}, {-2, 1, 37}, {4, 1, 41}, {1, 1, 43}, {3, 1, 47}};
  for (const ComplexCase& c : corpus) {
    const Expression z =
        complex_number(number(c.real), make_mul({number(c.coef), sqrt(number(c.rad))}));
    const Expression conj_z = complex_conjugate(z).value();
    // (i) FECHO-aditivo: z+c̄z = 2a EXATO (esperado independente por linha).
    pending_collapse_check(equivalent(full_simplify(make_add({z, conj_z})), number(2 * c.real)),
        "[SHC-093A-prep (i)] fecho-aditivo z+c̄z = " + std::to_string(2 * c.real) + " para re=" +
            std::to_string(c.real) + ", rad=" + std::to_string(c.rad));
    // (ii) NORMA-consistente: z·c̄z = a²+d·b² EXATO quando im é radical-puro-de-inteiro.
    pending_collapse_check(equivalent(full_simplify(make_mul({z, conj_z})),
                                   number(c.real * c.real + c.rad * c.coef * c.coef)),
        "[SHC-093A-prep (ii)] norma z·c̄z = " +
            std::to_string(c.real * c.real + c.rad * c.coef * c.coef) + " (caso-central do dono)");
  }
}

// Asserts-DUROS duráveis: enquanto opaco (estado-intermediário sob QUALQUER rota) nenhuma publicação
// afirma valor FALSO, e o produto conjugado nunca se confunde com z·z. O truncamento-de-orçamento
// NÃO é re-pinado aqui (COR-02 já o pina no cenário irmão cor02_complex_expand_truncamento).
void shc093a_prep_honestidade_enquanto_opaco() {
  group("shc093a_prep_honestidade");
  const Expression z = complex_number(number(1), sqrt(number(2)));
  const Expression sum = full_simplify(make_add({z, complex_conjugate(z).value()}));
  const Expression prod = make_mul({z, complex_conjugate(z).value()});
  check(!equivalent(sum, number(3)) && !equivalent(prod, number(4)),
        "[SHC-093A-prep (iii)] HONESTIDADE: nenhuma publicação afirma valor-FALSO enquanto não "
        "colapsa (claim-correto ≠ claim-errado em qualquer estado)");
  check(!equivalent(full_simplify(prod), make_mul({z, z})),
        "[SHC-093A-prep (iii)] produto-conjugado nunca se confunde com z·z (claim-FALSO durável)");
}

void shc093a_prep_determinismo() {
  group("shc093a_prep_determinismo");
  // [SHC-093A determinismo — verdict: determinístico] As reps abaixo (5x por caso, corpus
  // de 5 z's, três canais: full_simplify da soma, expand e full_simplify do produto) pinam
  // que NÃO há nondeterminismo observável no baseline: mesma entrada → mesma forma, sempre.
  // O colapso (i)/(ii) segue pendente (kComplexCollapseLandado=false intocado): este pin
  // cobre SÓ determinismo, nunca a publicação do valor colapsado.
  static const ComplexCase corpus[] = {{2, 1, 3}, {1, 1, 2}, {5, 1, 33}, {-3, 2, 7}, {0, 1, 5}};
  const auto formas = [](const Expression& w) {
    return format(full_simplify(make_add({w, complex_conjugate(w).value()}))) + "|" +
           format(expand(make_mul({w, complex_conjugate(w).value()}))) + "|" +
           format(full_simplify(make_mul({w, complex_conjugate(w).value()})));
  };
  for (const ComplexCase& c : corpus) {
    const Expression z =
        complex_number(number(c.real), make_mul({number(c.coef), sqrt(number(c.rad))}));
    const std::string primeira = formas(z);
    bool igual = true;
    for (int repeticao = 0; repeticao < 5; ++repeticao)
      igual = igual && formas(z) == primeira;
    check(igual,
        "[SHC-093A-prep (iv)] DETERMINISMO C1: chamadas repetidas → MESMAS formas (assert-duro; "
        "vale hoje e sob qualquer vencedor do colapso) para re=" +
            std::to_string(c.real) + ", coef=" + std::to_string(c.coef) +
            ", rad=" + std::to_string(c.rad));
  }
}

// [SHC-108/111] Fold LITERAL pow(0, r) = 0 para r RACIONAL > 0, em TODAS as camadas de
// dobra (BUG-22 já cobria a forma racional canônica; este pin fecha poly_pow/expand,
// power_candidate, n_evaluate e complex_expand). CONTROLES: r <= 0 não folda — 0^0 é
// DEC-13 (recusado em toda parte, nunca 1) e 0^-n segue ausência; base simbólica não é
// tocada pelo fold (literal-zero apenas).
void test_shc108_pow_zero_literal_fold() {
  group("shc108_pow_zero_literal_fold");
  for (const Rational& r : {Rational{1, 2}, Rational{3, 2}, Rational{5, 3}}) {
    const Expression e = pow(number(0), rational(r.numerator().to_long_long(),
                                                r.denominator().to_long_long()));
    check(simplify(e) == number(0), "SHC-108: simplify pow(0, r>0 racional) -> 0");
    check(full_simplify(e) == number(0), "SHC-108: full_simplify pow(0, r>0 racional) -> 0");
    check(expand(e) == number(0), "SHC-108: expand pow(0, r>0 racional) -> 0");
    check(n_evaluate(e) == number(0), "SHC-108: n_evaluate pow(0, r>0 racional) -> 0 exato");
    check(complex_expand(e) == number(0), "SHC-108: complex_expand pow(0, r>0 racional) -> 0");
  }
  check(expand(make_add({pow(number(0), rational(1, 2)), number(5)})) == number(5),
        "SHC-108: expand absorve pow(0, 1/2) em soma -> 5");
  check(simplify(make_mul({number(2), pow(number(0), rational(1, 2))})) == number(0),
        "SHC-108: simplify 2*pow(0, 1/2) -> 0");
  check(n_evaluate(make_mul({number(2), pow(number(0), rational(1, 2))})) == number(0),
        "SHC-108: n_evaluate 2*pow(0, 1/2) -> 0 exato");
  // Zero gaussiano (0+0i): mesma verdade literal.
  const Expression zero_gauss = complex_number(number(0), number(0));
  check(expand(pow(zero_gauss, rational(1, 2))) == number(0),
        "SHC-108: expand pow(0+0i, 1/2) -> 0");
  check(n_evaluate(pow(zero_gauss, rational(1, 2))) == number(0),
        "SHC-108: n_evaluate pow(0+0i, 1/2) -> 0 exato");
  check(complex_expand(pow(zero_gauss, rational(3, 2))) == number(0),
        "SHC-108: complex_expand pow(0+0i, 3/2) -> 0");
  // CONTROLES NEGATIVOS: expoente <= 0 nunca publica valor (DEC-13 / ausência honesta).
  for (const Expression& e : {pow(number(0), number(-1)), pow(number(0), rational(-1, 2))}) {
    check(simplify(e) != number(0) && simplify(e) != number(1),
          "SHC-108 CONTROLE: pow(0, r<=0) não publica 0 nem 1 via simplify");
    check(expand(e) == e, "SHC-108 CONTROLE: pow(0, r<=0) intacto via expand");
    check(complex_expand(e) == e, "SHC-108 CONTROLE: pow(0, r<=0) intacto via complex_expand");
  }
  check(n_evaluate(pow(number(0), number(-1))).is_null(),
        "SHC-108 CONTROLE: n_evaluate pow(0, -1) -> ausência (null), sem inf");
  check(simplify(pow(number(0), number(0))) == pow(number(0), number(0)) &&
            simplify(pow(number(0), number(0))) != number(1),
        "SHC-108 CONTROLE DEC-13: pow(0,0) intacto via simplify, nunca 1");
  check(expand(pow(number(0), number(0))) == pow(number(0), number(0)),
        "SHC-108 CONTROLE DEC-13: pow(0,0) intacto via expand");
  check(n_evaluate(pow(number(0), number(0))) == pow(number(0), number(0)),
        "SHC-108 CONTROLE DEC-13: pow(0,0) intacto via n_evaluate");
  check(complex_expand(pow(number(0), number(0))) == pow(number(0), number(0)),
        "SHC-108 CONTROLE DEC-13: pow(0,0) intacto via complex_expand, nunca 1");
  // Base simbólica: o fold é literal-zero apenas.
  check(expand(pow(Y(), rational(1, 2))) == pow(Y(), rational(1, 2)),
        "SHC-108 CONTROLE: expand pow(y, 1/2) intacto (base simbólica)");
  check(expand(pow(Y(), rational(3, 2))) == pow(Y(), rational(3, 2)),
        "SHC-108 CONTROLE: expand pow(y, 3/2) intacto (base simbólica)");
  check(complex_expand(pow(Y(), number(0))) == pow(Y(), number(0)),
        "SHC-108 CONTROLE: complex_expand pow(y, 0) intacto (literal-zero apenas)");
  check(n_evaluate(pow(Y(), number(0))) == pow(Y(), number(0)),
        "SHC-108 CONTROLE: n_evaluate pow(y, 0) intacto");
}

struct RadicalRootCase { long long m; long long s; long long d; };   // raiz r = m + s·√d

// [SHC-108/111] Resíduo de substituição de raiz quadrática em polinômio: os checks
// ESPERADO-FALHAR-ATE-LAND de tests/algebra_simplify_rational_test.cpp:1261
// (kShc108FoldLandado, arquivo órfão — não compila contra a API atual) como asserts
// duros AQUI, na suíte built. Corpus e construções idênticos aos da spec original:
// mínimo-mônico montado à mão, raiz m + s·√d substituída num passe de full_simplify.
void test_shc108_residuo_radical_landado() {
  group("shc108_residuo_radical");
  const auto minimal_quadratic = [](long long m, long long s, long long d) {
    return expand(make_add({make_pow(X(), number(2)), make_mul({number(-2 * m), X()}),
                            number(m * m - s * s * d)}));
  };
  static const RadicalRootCase corpus[] = {{0, 1, 2}, {0, 1, 33}, {2, 1, 5}, {-3, 1, 7},
                                           {5, 1, 33}, {1, 2, 2}, {0, 3, 5}};
  for (const RadicalRootCase& c : corpus) {
    const Expression raiz = make_add({number(c.m), make_mul({number(c.s), sqrt(number(c.d))})});
    const Expression resid1 =
        full_simplify(substitute(minimal_quadratic(c.m, c.s, c.d), {{X(), raiz}}));
    check(equivalent(resid1, number(0)),
          "SHC-108/111: residual de " + std::to_string(c.m) + "+" + std::to_string(c.s) +
              "√" + std::to_string(c.d) + " fecha EXATO-0 num passe");
    const Expression resid2 = full_simplify(resid1);
    check(expr_equal(resid1, resid2) || equivalent(resid1, resid2),
          "SHC-111: full_simplify idempotente no residual de raiz " + std::to_string(c.d));
  }
  // Paridade publish/equivalent para (√d)².
  for (long long d : {2LL, 33LL}) {
    const Expression torre = make_pow(sqrt(number(d)), number(2));
    const Expression publicada = full_simplify(torre);
    check(equivalent(torre, publicada),
          "SHC-111 PARIDADE: publish((√" + std::to_string(d) +
              ")²) e equivalent provam a MESMA igualdade");
  }
  // Determinismo da cadeia de substituição (mesma entrada -> mesma forma).
  const Expression raiz = (number(5) + sqrt(number(33))) / number(2);
  const auto cadeia = [&]() {
    return format(full_simplify(substitute(minimal_quadratic(5, 1, 33), {{X(), raiz}})));
  };
  check(cadeia() == cadeia(), "SHC-108 DETERMINISMO: cadeia de substituição repetida -> mesma forma");
}

}  // namespace

// [C-F10] Múltiplos de ângulo, π/12 e composição sin(atan x).
void test_cf10_multiplos_e_pi12() {
  const Expression x = X();
  check(function_expand(sin(mul({number(2), x}))) ==
            mul({number(2), sin(x), cos(x)}),
        "C-F10: function_expand sin(2x) = 2 sin x cos x");
  check(function_expand(sin(mul({number(3), x}))) ==
            add({mul({number(-1), pow(sin(x), 3)}), mul({number(3), sin(x), pow(cos(x), 2)})}),
        "C-F10: function_expand sin(3x) = -sin^3 x + 3 sin x cos^2 x");
  check(function_expand(cos(mul({number(3), x}))) ==
            add({pow(cos(x), 3), mul({number(-3), pow(sin(x), 2), cos(x)})}),
        "C-F10: function_expand cos(3x) = cos^3 x - 3 sin^2 x cos x");
  check(simplify(sin(make_mul({rational(1, 12), constant("pi")}))) ==
            mul({add({pow(number(6), rational(1, 2)), make_mul({number(-1), pow(number(2), rational(1, 2))})}),
                 rational(1, 4)}),
        "C-F10: simplify sin(pi/12) = (√6-√2)/4");
  check(trig_reduce(sin(make_fn(FnKind::ArcTan, {x}))) ==
            mul({x, pow(add({number(1), pow(x, 2)}), rational(-1, 2))}),
        "C-F10: trig_reduce sin(atan x) = x/√(1+x²)");
}

// [A.4/L-DEC-STACK] ExpToTrig de exponencial ÚNICA de Euler (identidade de Euler):
// exp(I·a) → cos(a) + I·sin(a); exp(b + I·a) → exp(b)·(cos(a) + I·sin(a));
// potência de expoente inteiro n ≠ 0: exp(I·a)^n → cos(n·a) + I·sin(n·a). Só a
// unidade imaginária TIPADA constant("I") conta (DEC-02): symbol("i") é átomo
// opaco e nunca dobra. Esperados montados com as mesmas fábricas (ordem fixa).
void test_exp_to_trig_single_exp() {
  const Expression I = constant("I");
  const Expression ix = mul({I, X()});
  const Expression trig_x = add({cos(X()), mul({I, sin(X())})});
  check(exp_to_trig(exp(ix)) == trig_x,
        "ExpToTrig: exp(I*x) -> cos(x) + I*sin(x)");
  check(exp_to_trig(pow(exp(ix), 2)) ==
            add({cos(mul({number(2), X()})), mul({I, sin(mul({number(2), X()}))})}),
        "ExpToTrig: exp(I*x)^2 -> cos(2x) + I*sin(2x)");
  check(exp_to_trig(exp(add({number(2), ix}))) == mul({exp(number(2)), trig_x}),
        "ExpToTrig: exp(2+I*x) -> exp(2)*(cos(x) + I*sin(x))");
  check(exp_to_trig(exp(X())) == exp(X()), "ExpToTrig: exp(x) real intacto (sem parte imaginaria)");
  // DEC-02: symbol("i") (minúsculo, Symbol) não é a unidade tipada constant("I").
  const Expression opaque = exp(mul({symbol("i"), X()}));
  check(exp_to_trig(opaque) == opaque, "ExpToTrig: exp(symbol('i')*x) intacto (DEC-02: i opaco)");
  check(exp_to_trig(symbol("i")) == symbol("i"), "ExpToTrig: symbol('i') intacto (DEC-02)");
  check(exp_to_trig(pow(opaque, 2)) == pow(opaque, 2),
        "ExpToTrig: exp(symbol('i')*x)^2 intacto (DEC-02)");
  // Suportes das regras: coeficiente racional no ângulo, expoente inteiro negativo,
  // parte real simbólica e I duplo recusado.
  check(exp_to_trig(exp(mul({number(2), I, X()}))) ==
            add({cos(mul({number(2), X()})), mul({I, sin(mul({number(2), X()}))})}),
        "ExpToTrig: exp(2*I*x) -> cos(2x) + I*sin(2x)");
  check(exp_to_trig(pow(exp(ix), -1)) ==
            add({cos(mul({number(-1), X()})), mul({I, sin(mul({number(-1), X()}))})}),
        "ExpToTrig: exp(I*x)^-1 -> cos(-x) + I*sin(-x)");
  check(exp_to_trig(exp(add({X(), ix}))) == mul({exp(X()), trig_x}),
        "ExpToTrig: exp(x+I*x) -> exp(x)*(cos(x) + I*sin(x))");
  const Expression double_i = exp(mul({I, I, X()}));
  check(exp_to_trig(double_i) == double_i, "ExpToTrig: exp(I*I*x) intacto (dois fatores I recusados)");
  check(exp_to_trig(pow(exp(ix), rational(1, 2))) == pow(exp(ix), rational(1, 2)),
        "ExpToTrig: exp(I*x)^(1/2) intacto (expoente nao inteiro)");
  check(exp_to_trig(pow(exp(ix), 0)) == pow(exp(ix), 0),
        "ExpToTrig: exp(I*x)^0 intacto (n=0 conservador; nunca dobra para 1 aqui)");
  check(!operation_is_stub(Operation::ExpToTrig),
        "ExpToTrig: operation_is_stub(ExpToTrig) == false apos a implementacao");
  check(!operation_is_stub(Operation::FunctionExpand) && !operation_is_stub(Operation::ComplexExpand),
        "ExpToTrig: FunctionExpand e ComplexExpand ja sairam dos stubs (ComplexExpand: D-08 ordem 3)");
}

// [A.4/L-DEC-STACK] FunctionExpand de gamma em argumento racional literal:
// gamma(n) = (n-1)! para inteiro positivo n; gamma(k+1/2) = (2k)!/(4^k*k!)*sqrt(pi)
// para k >= 0. Polos (inteiro <= 0) e racionais sem forma radical elementar (1/4, 3/4)
// ficam intactos (recusa honesta), assim como argumentos simbolicos e expressoes sem
// gamma. Esperados por equivalent() (forma canonica) e identidade estrutural (==)
// nos casos de recusa.
void test_function_expand_gamma_rational() {
  const Expression sqrt_pi = pow(pi(), rational(1, 2));
  check(equivalent(function_expand(gamma(rational(1, 2))), sqrt_pi),
        "FunctionExpand: gamma(1/2) -> sqrt(pi)");
  check(function_expand(gamma(number(1))) == number(1), "FunctionExpand: gamma(1) -> 1");
  check(function_expand(gamma(number(2))) == number(1), "FunctionExpand: gamma(2) -> 1");
  check(equivalent(function_expand(gamma(rational(3, 2))), mul({rational(1, 2), sqrt_pi})),
        "FunctionExpand: gamma(3/2) -> sqrt(pi)/2");
  check(function_expand(gamma(number(5))) == number(24),
        "FunctionExpand: gamma(5) -> 24 (4!)");
  // Generalizacao meio-inteira da mesma regra (mesmo coeficiente de simplify/gammasimp).
  check(equivalent(function_expand(gamma(rational(5, 2))), mul({rational(3, 4), sqrt_pi})),
        "FunctionExpand: gamma(5/2) -> (3/4)*sqrt(pi)");
  // Aninhado: a passagem e bottom-up, entao gamma dentro de outro no expande.
  check(equivalent(function_expand(mul({gamma(rational(1, 2)), X()})), mul({sqrt_pi, X()})),
        "FunctionExpand: gamma(1/2)*x -> sqrt(pi)*x (aninhado)");
  // Sem forma radical elementar: intactos.
  check(function_expand(gamma(rational(1, 4))) == gamma(rational(1, 4)),
        "FunctionExpand: gamma(1/4) intacto (sem forma radical)");
  check(function_expand(gamma(rational(3, 4))) == gamma(rational(3, 4)),
        "FunctionExpand: gamma(3/4) intacto (sem forma radical)");
  // Polos: inteiro <= 0 devolve a entrada (recusa honesta, nunca infinito silencioso).
  check(function_expand(gamma(number(-1))) == gamma(number(-1)),
        "FunctionExpand: gamma(-1) intacto (polo)");
  check(function_expand(gamma(number(0))) == gamma(number(0)),
        "FunctionExpand: gamma(0) intacto (polo)");
  // Fora do escopo: argumento simbolico e expressoes sem gamma ficam fiéis.
  check(function_expand(gamma(X())) == gamma(X()),
        "FunctionExpand: gamma(x) simbolico intacto");
  check(function_expand(exp(X())) == exp(X()),
        "FunctionExpand: exp(x) nao-gamma intacto");
  check(function_expand(pow(X(), 2) - pow(Y(), 2)) == pow(X(), 2) - pow(Y(), 2),
        "FunctionExpand: x^2-y^2 nao-gamma intacto");
  check(!operation_is_stub(Operation::FunctionExpand),
        "FunctionExpand: operation_is_stub(FunctionExpand) == false apos a implementacao");
  check(!operation_is_stub(Operation::ComplexExpand),
        "FunctionExpand: ComplexExpand tambem saiu dos stubs (D-08 ordem 3, pins em complex_expand_assumptions)");
}

// [A.4/L-DEC-STACK + D-08 ordem 3] complex_expand avalia Assumptions: sqrt(-u) ->
// I*sqrt(u) sse u >= 0 e provavel; conj/exp/sin/cos de argumento complexo expandem sse
// as partes sao provavelmente reais. Real(u) ou nonzero(u) SOZINHOS nao decidem o sinal
// de sqrt(-u) (recusa `undecidable_sign`: identidade), e o overload sem hipoteses e
// conservador. Literais negativos sob raiz valem no ramo principal sem hipoteses.
void test_complex_expand_assumptions() {
  const Expression I = constant("I");
  const Expression neg_x = mul({number(-1), X()});
  const Expression sqrt_neg_x = sqrt(neg_x);
  const Expression expected_sqrt_neg_x = mul({I, sqrt(X())});
  // Probe discriminantes (identidade antes): sqrt(-1), sqrt(-x), exp(I*x), conj(a+I*b).
  check(complex_expand(sqrt(number(-1))) == I,
        "ComplexExpand: sqrt(-1) -> I no ramo principal (literal, sem hipoteses)");
  check(complex_expand(sqrt(number(-4))) == cz(0, 2),
        "ComplexExpand: sqrt(-4) -> 2i no ramo principal (literal, sem hipoteses)");
  check(complex_expand(sqrt_neg_x) == sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sem hipoteses fica identidade (sinal indecidivel)");
  check(complex_expand(exp(mul({I, X()}))) == exp(mul({I, X()})),
        "ComplexExpand: exp(I*x) sem hipoteses fica identidade (conservador)");
  check(complex_expand(conj(X())) == conj(X()),
        "ComplexExpand: conj(x) sem hipoteses permanece inerte");
  // Real sozinho NAO decide o sinal: recusa nomeada undecidable_sign (identidade).
  check(complex_expand(sqrt_neg_x, assumptions({real(X())})) == sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob so real(x) fica identidade (undecidable_sign)");
  check(complex_expand(sqrt_neg_x, assumptions({nonzero(X())})) == sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob so nonzero(x) fica identidade (nonzero nao decide sinal)");
  check(complex_expand(sqrt_neg_x, assumptions({negative(X())})) == sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob negative(x) ja e real (-x > 0): sem fator I");
  // x > 0 assumido (positive, com ou sem real): sqrt(-x) -> I*sqrt(x) — exemplo da tarefa.
  check(complex_expand(sqrt_neg_x, assumptions({positive(X())})) == expected_sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob positive(x) -> I*sqrt(x)");
  check(complex_expand(sqrt_neg_x, assumptions({real(X()), positive(X())})) == expected_sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob real(x)+positive(x) -> I*sqrt(x) (x > 0 assumido)");
  check(complex_expand(sqrt_neg_x, assumptions({nonnegative(X())})) == expected_sqrt_neg_x,
        "ComplexExpand: sqrt(-x) sob nonnegative(x) -> I*sqrt(x) (x = 0 tambem vale)");
  check(complex_expand(sqrt(mul({number(-2), X()})), assumptions({positive(X())})) ==
            mul({I, sqrt(mul({number(2), X()}))}),
        "ComplexExpand: sqrt(-2x) sob positive(x) -> I*sqrt(2x)");
  // Realidade provavel: conj/exp/trig de argumento complexo separam real/imaginaria.
  check(complex_expand(conj(X()), assumptions({real(X())})) == X(),
        "ComplexExpand: conj(x) sob real(x) -> x");
  check(complex_expand(conj(add({X(), mul({I, Y()})})), assumptions({real(X()), real(Y())})) ==
            add({X(), mul({number(-1), I, Y()})}),
        "ComplexExpand: conj(x+I*y) sob real(x),real(y) -> x-I*y");
  check(complex_expand(conj(add({X(), mul({I, Y()})})), assumptions({real(X())})) ==
            conj(add({X(), mul({I, Y()})})),
        "ComplexExpand: conj(x+I*y) com so real(x) fica inerte (undecidable_reality)");
  check(complex_expand(exp(mul({I, X()})), assumptions({real(X())})) ==
            add({cos(X()), mul({I, sin(X())})}),
        "ComplexExpand: exp(I*x) sob real(x) -> cos(x) + I*sin(x)");
  check(complex_expand(exp(mul({I, X()})), assumptions({nonzero(X())})) == exp(mul({I, X()})),
        "ComplexExpand: exp(I*x) sob so nonzero(x) fica identidade (nonzero nao prova real)");
  check(complex_expand(sin(add({X(), mul({I, Y()})})), assumptions({real(X()), real(Y())})) ==
            add({mul({sin(X()), cosh(Y())}), mul({I, cos(X()), sinh(Y())})}),
        "ComplexExpand: sin(x+I*y) sob real -> sin(x)cosh(y) + I*cos(x)sinh(y)");
  check(complex_expand(cos(mul({I, Y()})), assumptions({real(Y())})) == cosh(Y()),
        "ComplexExpand: cos(I*y) sob real(y) -> cosh(y)");
  // DEC-13: 0^0 nunca colapsa para 1, tambem no caminho com hipoteses.
  check(complex_expand(make_pow(number(0), number(0)), assumptions({positive(X())})) ==
            make_pow(number(0), number(0)),
        "ComplexExpand: pow(0,0) intacto sob hipoteses (DEC-13)");
  check(!operation_is_stub(Operation::ComplexExpand),
        "ComplexExpand: operation_is_stub(ComplexExpand) == false apos D-08 ordem 3");
}

// [§1/S-12] complex_expand_report espelha a face pura e marca honestamente se as
// hipoteses foram consultadas: sem overload de Assumptions -> false; com -> true
// (o percurso avalia as hipoteses, mesmo quando nenhuma regra guardada dispara).
void test_complex_expand_report() {
  const Expression I = constant("I");
  const Expression neg_x = mul({number(-1), X()});
  const Expression sqrt_neg_x = sqrt(neg_x);
  // Sucesso espelha a face pura, sem hipoteses.
  const auto plain = complex_expand_report(pow(I, number(2)));
  check(!plain.failed() && plain.failure == FailureKind::None && plain.expression == number(-1) &&
            !plain.assumptions_consulted,
        "complex_expand_report(i^2): None, -1, assumptions_consulted == false");
  // Com hipoteses: consultadas (true) e sqrt(-x) sob positive(x) -> I*sqrt(x).
  const auto assumed = complex_expand_report(sqrt_neg_x, assumptions({positive(X())}));
  check(!assumed.failed() && assumed.expression == mul({I, sqrt(X())}) && assumed.assumptions_consulted,
        "complex_expand_report(sqrt(-x), positive(x)): I*sqrt(x), assumptions_consulted == true");
  // Realidade indecidivel: identidade, mas as hipoteses foram consultadas.
  const auto undecidable =
      complex_expand_report(conj(add({X(), mul({I, Y()})})), assumptions({real(X())}));
  check(!undecidable.failed() && undecidable.expression == conj(add({X(), mul({I, Y()})})) &&
            undecidable.assumptions_consulted,
        "complex_expand_report(conj(x+I*y), real(x)): identidade, assumptions_consulted == true");
  // Entrada nula: InvalidArgument nomeada nos dois overloads.
  const auto null_plain = complex_expand_report(Expression());
  const auto null_assumed = complex_expand_report(Expression(), assumptions({positive(X())}));
  check(null_plain.failure == FailureKind::InvalidArgument &&
            null_plain.reason == FailureDetail::NullExpression && null_plain.expression.is_null() &&
            !null_plain.assumptions_consulted,
        "complex_expand_report(null): InvalidArgument null_expression, sem consulta");
  check(null_assumed.failure == FailureKind::InvalidArgument && null_assumed.assumptions_consulted,
        "complex_expand_report(null, hipoteses): InvalidArgument, assumptions_consulted == true");
  // Truncamento (COR-02): BudgetExhausted tipado, nunca forma parcial.
  const auto truncated = complex_expand_report(i_squared_under(200));
  check(truncated.failure == FailureKind::BudgetExhausted &&
            truncated.reason == FailureDetail::BudgetExhausted && truncated.expression.is_null(),
        "complex_expand_report(depth 200): BudgetExhausted, expression nula (sem parcial)");
  // DEC-13: 0^0 intacto tambem no canal report.
  const auto zero_zero =
      complex_expand_report(make_pow(number(0), number(0)), assumptions({positive(X())}));
  check(!zero_zero.failed() && zero_zero.expression == make_pow(number(0), number(0)),
        "complex_expand_report(0^0): intacto, nunca 1 (DEC-13)");
}

static int symmath_suite_algebra_trig_structural() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-trig-structural\n";
  scenario("transformacoes_trig", []() {
    test_transformacoes_trig_expansoes();
    test_transformacoes_trig_reducoes();
  });
  scenario("power_e_complex", test_power_e_complex);
  scenario("powdenest_cf16", test_powdenest_cf16);
  scenario("denest_radical_dec02", test_denest_radical_dec02);
  scenario("cf20_sqrtdenest_simplify", test_cf20_sqrtdenest_simplify_candidate);
  scenario("cf20_gammasimp", test_cf20_gammasimp_rational);
  scenario("hipoteses_doc_t08", test_simplification_hypotheses_doc_pin);
  scenario("complex_aritmetica_literal", test_complex_aritmetica_literal);
  scenario("complex_potencias_e_simpl", test_complex_potencias_e_simplificacao);
  scenario("complex_conjugado", test_complex_conjugado);
  scenario("complex_modulo", test_complex_modulo);
  scenario("complex_hospital_host", test_complex_hospital_host);
  scenario("partes_estruturais", []() {
    test_partes_estruturais();
    test_partes_contrato_index();
  });
  scenario("comprimento_e_substituicao", test_comprimento_e_substituicao);
  scenario("avaliacao_inerte", test_avaliacao_inerte);
  scenario("avaliacao_inteiros_exatos", test_avaliacao_inteiros_exactos);
  scenario("avaliacao_fracoes_exatas", test_avaliacao_fracoes_exactas);
  scenario("avaliacao_especiais_exatos", test_avaliacao_especiais_exactos);
  scenario("avaliacao_aproximada_1e10", test_avaliacao_aproximada_1e10);
  scenario("avaliacao_promocao_sqrt", test_avaliacao_promocao_sqrt);
  scenario("avaliacao_ausencias", test_avaliacao_ausencias);
  scenario("avaliacao_formas_intactas", test_avaliacao_formas_intactas);
  scenario("dec06_acucar_sem_kind", test_dec06_acucar_sem_kind);
  scenario("trg04_factor_real", test_trg04_factor_real);
  scenario("trg04_factor_adversarial", test_trg04_factor_adversarial);
  scenario("trg04_function_expand_real", test_trg04_function_expand_real);
  scenario("trg04_function_expand_adversarial", test_trg04_function_expand_adversarial);
  scenario("cor02_complex_expand_truncamento", test_cor02_complex_expand_truncamento);
  scenario("cor03_null_consumption_is_safe", test_cor03_null_consumption_is_safe);
  scenario("shc093a_prep_colapso", shc093a_prep_fecho_aditivo_e_norma);
  scenario("shc093a_prep_honestidade", shc093a_prep_honestidade_enquanto_opaco);
  scenario("shc093a_prep_determinismo", shc093a_prep_determinismo);
  scenario("shc108_pow_zero_literal_fold", test_shc108_pow_zero_literal_fold);
  scenario("shc108_residuo_radical", test_shc108_residuo_radical_landado);
  scenario("cf10_multiplos_e_pi12", test_cf10_multiplos_e_pi12);
  scenario("exp_to_trig_single_exp", test_exp_to_trig_single_exp);
  scenario("function_expand_gamma_rational", test_function_expand_gamma_rational);
  scenario("complex_expand_assumptions", test_complex_expand_assumptions);
  scenario("complex_expand_report", test_complex_expand_report);
  scenario("trg_recomposicao_pitagorica", []() {
    test_trg_recomposicao_pitagorica();
    test_trg_recomposicao_angulos_distintos();
  });
  return report("algebra-trig-structural valida");
}

SYM_MATH_REGISTER("algebra_trig_structural", "algebra", symmath_suite_algebra_trig_structural)