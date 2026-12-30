// inequalities_reduce — pins da API publica reduce_inequality
// (include/symmath/inequalities/inequality_solve.hpp, motor movido do adaptador).
//
// Contrato pinado: resultado e uma UNIAO DISJUNTIVA de pecas (vetor, nao um no
// unico cond_or) de atomos/conjuncoes nos nos canonicos cond_*; `empty_proven`
// (com failure == None) e PROVA de vazio pela particicao completa, distinto de
// recusa; recusa e `failure != FailureKind::None` + `reason` literal nomeado,
// com pieces vazio e empty_proven falso. As comparacoes sao ESTRUTURAIS sobre
// cada peca (igualdade de Expression) — nunca equivalent() (que nao desce em
// Piecewise e nao e o canal desta API).
//
// Recorte pinado: racionais univariadas (numerador/denominador polinomiais)
// sim; Abs/sin fora (non_polynomial_inequality); `==` segue a rota solve
// (relation_is_equation_use_solve). Borda registrada: denominador
// identicamente zero na forma NAO expandida (1/(x-x)) recusa
// non_polynomial_inequality — o caminho den_deg.is_zero -> empty_proven do
// motor nao e atingivel a partir dessas formas (ver docs/reduce_discontinuities.md).
#include "harness.hpp"

#include <symmath/inequalities/inequality_solve.hpp>
#include <symmath/core/constants.hpp>

#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression N(long long v) { return number(v); }
Expression neg(const Expression& e) { return make_mul({N(-1), e}); }

// sqrt(2) na forma canonica da casa (Pow literal com expoente Rational).
Expression sqrt2() { return pow(number(2), rational(1, 2)); }

bool has_piece(const InequalityReductionResult& result, const Expression& piece) {
  for (const Expression& actual : result.pieces)
    if (actual == piece) return true;
  return false;
}

// Sucesso com exatamente estas pecas, nesta ordem (fronteiras ordenadas pelo motor).
void check_pieces(const InequalityReductionResult& result,
                  const std::vector<Expression>& expected, const std::string& description) {
  check(result.resolved() && result.failure == FailureKind::None && result.reason == FailureDetail::None &&
            !result.empty_proven && result.pieces == expected,
        description);
}

// Vazio PROVADO: sucesso (None) sem pecas, mas empty_proven — nunca recusa.
void check_empty_proven(const InequalityReductionResult& result, const std::string& description) {
  check(result.resolved() && result.failure == FailureKind::None && result.reason == FailureDetail::None &&
            result.empty_proven && result.pieces.empty(),
        description);
}

// Recusa nomeada: failure tipado + literal exato; pieces vazio, empty_proven falso.
void check_refusal(const InequalityReductionResult& result, FailureKind expected_failure,
                   FailureDetail expected_reason, const std::string& description) {
  check(!result.resolved() && result.failure == expected_failure && result.reason != FailureDetail::None &&
            result.reason == expected_reason && result.pieces.empty() &&
            !result.empty_proven,
        description);
}

void test_polynomials() {
  const Expression x = X();
  check_pieces(reduce_inequality(cond_greater(pow(x, 2), N(1)), x),
               {cond_less(x, N(-1)), cond_greater(x, N(1))},
               "x^2>1: pecas x<-1 e x>1 (uniao disjuntiva, ordem crescente)");
  check_pieces(reduce_inequality(cond_less(pow(x, 2), N(1)), x),
               {cond_and({cond_greater(x, N(-1)), cond_less(x, N(1))})},
               "x^2<1: uma peca-conjuncao -1<x<1");
  check_pieces(reduce_inequality(cond_geq(pow(x, 2), N(1)), x),
               {cond_leq(x, N(-1)), cond_geq(x, N(1))},
               "x^2>=1: pecas nao-estritas x<=-1 e x>=1");
  check_empty_proven(reduce_inequality(cond_less(make_add({pow(x, 2), N(1)}), N(0)), x),
                     "x^2+1<0: empty_proven (prova de vazio, nao recusa)");
  // Estrito exclui o zero isolado; nao-estrito com quadrado fecha a reta toda.
  check_pieces(reduce_inequality(cond_greater(pow(x, 2), N(0)), x),
               {cond_less(x, N(0)), cond_greater(x, N(0))},
               "x^2>0: x<0 ou x>0 (0 excluido pelo estrito)");
  check_pieces(reduce_inequality(cond_leq(pow(make_add({x, N(-1)}), 2), N(0)), x),
               {cond_equal(x, N(1))},
               "(x-1)^2<=0: ponto isolado x==1");
}

void test_rational_with_discontinuities() {
  const Expression x = X();
  const InequalityReductionResult inv_gt = reduce_inequality(cond_greater(N(1) / x, N(1)), x);
  check_pieces(inv_gt, {cond_and({cond_greater(x, N(0)), cond_less(x, N(1))})},
               "1/x>1: 0<x<1 (descontinuidade em 0 divide o eixo)");
  const InequalityReductionResult inv_geq = reduce_inequality(cond_geq(N(1) / x, N(1)), x);
  check_pieces(inv_geq, {cond_and({cond_greater(x, N(0)), cond_leq(x, N(1))})},
               "1/x>=1: 0<x<=1");
  // PIN NEGATIVO explicito: 1/x>=1 NUNCA vira x>=0 (0 nao pertence, nem como
  // peca solta nem como conjuncao com bound 0 inclusivo).
  check(!has_piece(inv_geq, cond_geq(x, N(0))) && !has_piece(inv_geq, cond_greater(x, N(0))) &&
            inv_geq.pieces.size() == 1u,
        "1/x>=1: nenhuma peca x>=0 / x>0 solta (0 e descontinuidade, nao fronteira de solucao)");
  check_pieces(reduce_inequality(cond_greater(make_add({x, N(1)}) / make_add({x, N(-1)}), N(0)), x),
               {cond_less(x, N(-1)), cond_greater(x, N(1))},
               "(x+1)/(x-1)>0: x<-1 ou x>1 (zeros do num e do den dividem o eixo)");
  const InequalityReductionResult cancelled =
      reduce_inequality(cond_greater(make_add({pow(x, 2), N(-1)}) / make_add({x, N(-1)}), N(0)), x);
  // (x^2-1)/(x-1): o fator (x-1) cancela ALGEBRAICAMENTE, mas 1 continua
  // descontinuidade — sem fusao de runs em torno de 1.
  check_pieces(cancelled,
               {cond_and({cond_greater(x, N(-1)), cond_less(x, N(1))}), cond_greater(x, N(1))},
               "(x^2-1)/(x-1)>0: -1<x<1 e x>1, com furo em x=1");
  check(!has_piece(cancelled, cond_geq(x, N(1))) && !has_piece(cancelled, cond_equal(x, N(1))),
        "(x^2-1)/(x-1)>0: x=1 nao e solucao (descontinuidade nao se funde)");
  const InequalityReductionResult self =
      reduce_inequality(cond_greater(x / x, N(0)), x);
  check_pieces(self, {cond_less(x, N(0)), cond_greater(x, N(0))},
               "x/x>0: x<0 ou x>0 (cancelamento NAO apaga o furo em 0)");
  check(!has_piece(self, cond_and({cond_greater(x, negative_infinity()),
                                   cond_less(x, positive_infinity())})),
        "x/x>0: nao vira reta inteira (furo em 0 preservado)");
  check_pieces(reduce_inequality(cond_greater(N(1) / make_add({x, N(-1)}), N(0)), x),
               {cond_greater(x, N(1))}, "1/(x-1)>0: x>1 (unica fronteira de descontinuidade)");
  check_pieces(reduce_inequality(cond_greater(x / make_add({x, N(-1)}), N(0)), x),
               {cond_less(x, N(0)), cond_greater(x, N(1))},
               "x/(x-1)>0: x<0 ou x>1");
}

void test_irrational_denominator() {
  const Expression x = X();
  // REVIEW(contract)[confirmed]: comment and check message state the solution as -sqrt(2) < x < sqrt(2), but 1/(x^2-2)>0 holds outside that interval; expected wording to match the asserted pieces x<-sqrt(2) or x>sqrt(2).
  // Fronteiras irracionais certificadas (isolamento Sturm): -sqrt(2) < x < sqrt(2).
  check_pieces(reduce_inequality(cond_greater(N(1) / make_add({pow(x, 2), N(-2)}), N(0)), x),
               {cond_less(x, neg(sqrt2())), cond_greater(x, sqrt2())},
               "1/(x^2-2)>0: -sqrt(2)<x<sqrt(2) (fronteiras radicais exatas)");
}

void test_zero_numerator_and_denominator() {
  const Expression x = X();
  check_empty_proven(reduce_inequality(cond_greater(N(0) / x, N(0)), x),
                     "0/x>0: numerador zero => empty_proven");
  check_empty_proven(
      reduce_inequality(cond_greater(make_add({x, neg(x)}) / x, N(0)), x),
      "(x-x)/x>0: numerador identicamente zero => empty_proven");
  // REVIEW(defect)[confirmed]: probe: 0/x>=0 returns the full-line piece and includes x=0, where 0/x is undefined; expected x<0 or x>0 (0 excluded as a pole), not the whole line.
  // Contraste nao-estrito: 0/x>=0 vale onde 0/x e definido — reta inteira.
  check_pieces(reduce_inequality(cond_geq(N(0) / x, N(0)), x),
               {cond_and({cond_greater(x, negative_infinity()),
                          cond_less(x, positive_infinity())})},
               "0/x>=0: reta inteira (conjuncao com infinitos canonicos)");
  // Borda registrada (comportamento real do motor, nao o ideal): denominador
  // identicamente zero na forma nao expandida recusa — o caminho
  // den_deg.is_zero -> empty_proven nao e atingido por 1/(x-x).
  check_refusal(reduce_inequality(cond_greater(N(1) / make_add({x, neg(x)}), N(0)), x),
                FailureKind::NotSupported, FailureDetail::NonPolynomialInequality,
                "1/(x-x)>0: recusa non_polynomial_inequality (borda: denominador identicamente zero nao expandido)");
  check_refusal(reduce_inequality(cond_greater(N(1) / N(0), N(0)), x),
                FailureKind::NotSupported, FailureDetail::ConstantOrderNotDecidable,
                "1/0>0: recusa constant_order_not_decidable (constante indefinida)");
}

void test_refusals_named() {
  const Expression x = X();
  check_refusal(reduce_inequality(cond_greater(make_fn(FnKind::Abs, {x}), N(1)), x),
                FailureKind::NotSupported, FailureDetail::NonPolynomialInequality,
                "abs(x)>1: fora da familia racional => non_polynomial_inequality");
  check_refusal(reduce_inequality(cond_greater(make_fn(FnKind::Sin, {x}), N(0)), x),
                FailureKind::NotSupported, FailureDetail::NonPolynomialInequality,
                "sin(x)>0: fora da familia racional => non_polynomial_inequality");
  check_refusal(reduce_inequality(cond_equal(x, N(1)), x),
                FailureKind::InvalidArgument, FailureDetail::RelationIsEquationUseSolve,
                "x==1: equacao segue a rota solve => relation_is_equation_use_solve");
  check_refusal(reduce_inequality(cond_not_equal(x, N(1)), x),
                FailureKind::NotSupported, FailureDetail::RelationNeqUnsupported,
                "x!=1: complemento fora do recorte => relation_neq_unsupported");
  check_refusal(reduce_inequality(cond_greater(Y(), N(0)), x),
                FailureKind::InvalidArgument, FailureDetail::VariableNotInRelation,
                "y>0 com variavel x: => variable_not_in_relation");
  check_refusal(reduce_inequality(x, x),
                FailureKind::InvalidArgument, FailureDetail::RelationNotAnAtom,
                "entrada nao-atomica (x solto): => relation_not_an_atom");
}

void test_system_conjunctions() {
  const Expression x = X();
  // Conjunção de duas desigualdades: interseção das soluções (Wolfram:
  // Reduce[{x<0, x>-1}, x] -> -1 < x < 0, encadeada).
  const auto interval = reduce_inequality_system({cond_less(x, N(0)), cond_greater(x, N(-1))}, x);
  check(interval.failure == FailureKind::None && interval.pieces.size() == 1,
        "[SYS] [x<0, x>-1]: uma peça de interseção");
  if (interval.pieces.size() == 1)
    check(format(interval.pieces[0]) == "and(>(x,-1),<(x,0))",
          "[SYS] [x<0, x>-1] -> and(x>-1, x<0)");
  // Interseção de união com raio: x^2>1 (x<-1 ou x>1) ∩ x>0 -> x>1.
  const auto ray = reduce_inequality_system({cond_greater(make_pow(x, N(2)), N(1)), cond_greater(x, N(0))}, x);
  check(ray.failure == FailureKind::None && ray.pieces.size() == 1 &&
            format(ray.pieces[0]) == ">(x,1)",
        "[SYS] [x^2>1, x>0] -> x>1");
  // Interseção vazia provada: x<0 ∩ x>1.
  const auto empty = reduce_inequality_system({cond_less(x, N(0)), cond_greater(x, N(1))}, x);
  check(empty.failure == FailureKind::None && empty.empty_proven && empty.pieces.empty(),
        "[SYS] [x<0, x>1]: interseção vazia PROVADA");
  // Ponto: x>=1 ∩ x<=1.
  const auto point = reduce_inequality_system({cond_geq(x, N(1)), cond_leq(x, N(1))}, x);
  check(point.failure == FailureKind::None && point.pieces.size() == 1 &&
            format(point.pieces[0]) == "and(>=(x,1),<=(x,1))", 
        "[SYS] [x>=1, x<=1] -> ponto x=1 como conjunção");
  // Recusa de uma relação propaga (sin fora da família racional).
  const auto refused = reduce_inequality_system({cond_greater(make_fn(FnKind::Sin, {x}), N(0)), cond_less(x, N(1))}, x);
  check(refused.failure == FailureKind::NotSupported &&
            refused.reason == FailureDetail::NonPolynomialInequality,
        "[SYS] recusa de relação propaga o literal nomeado");
}

void test_constantes_transcendentes_e_infinito() {
  const Expression x = X();
  // Constante transcendente: sinal decidido por numv_eval com cota de erro.
  // REVIEW(defect)[likely]: constant/infinity cases assert only pieces.size()==1 (or empty_proven), never failure==None or the piece itself; expected check_pieces-style full-line assertions for pi>3, sqrt(2)>1, x<+inf and x>-inf.
  check(reduce_inequality(cond_greater(pi(), N(3)), x).pieces.size() == 1,
        "[CONST] pi>3: reta inteira (sinal rigoroso)");
  check(reduce_inequality(cond_greater(euler(), pi()), x).empty_proven,
        "[CONST] e>pi: vazio provado (e < pi)");
  check(reduce_inequality(cond_greater(make_pow(number(2), rational(1, 2)), N(1)), x).pieces.size() == 1,
        "[CONST] sqrt(2)>1: reta inteira");
  // Fronteira estendida: x < +∞ sempre; x > +∞ nunca; x > -∞ sempre.
  // REVIEW(unhandled)[confirmed]: parametric/complex bounds are never tested here; probe: x<1+I and x<y return the relation itself as a piece, expected refusal for the real domain (or an explicit pin of that behaviour).
  check(reduce_inequality(cond_less(x, positive_infinity()), x).pieces.size() == 1,
        "[INF] x<+inf: reta inteira");
  check(reduce_inequality(cond_greater(x, positive_infinity()), x).empty_proven,
        "[INF] x>+inf: vazio provado");
  check(reduce_inequality(cond_greater(x, make_mul({number(-1), positive_infinity()})), x).pieces.size() == 1,
        "[INF] x>-inf (mul(-1,+inf)): reta inteira");
  // Fronteira constante transcendente: solução é a própria relação.
  const auto bound = reduce_inequality(cond_less(x, make_pow(number(2), rational(1, 2))), x);
  check(bound.failure == FailureKind::None && bound.pieces.size() == 1 &&
            format(bound.pieces[0]) == "<(x,pow(2,1/2))",
        "[FRONTEIRA] x<sqrt(2) devolve a própria relação");
  const auto flipped = reduce_inequality(cond_less(pi(), x), x);
  check(flipped.failure == FailureKind::None && flipped.pieces.size() == 1 &&
            format(flipped.pieces[0]) == ">(x,pi)",
        "[FRONTEIRA] pi<x normaliza para x>pi");
}

int symmath_suite_inequalities_reduce() {
  test_constantes_transcendentes_e_infinito();
  test_polynomials();
  test_rational_with_discontinuities();
  test_irrational_denominator();
  test_zero_numerator_and_denominator();
  test_refusals_named();
  test_system_conjunctions();
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("inequalities_reduce", "algebra", symmath_suite_inequalities_reduce)
}  // namespace
