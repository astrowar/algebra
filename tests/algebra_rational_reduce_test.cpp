// algebra_rational_reduce — [ONDA-1/LIB item2] pins GREEN da redução racional canônica compacta
// (rational_reduce/rational_reduce_report, opção-(b) registrada em evidence/onda1lib_progress.md).
// Motivação medida na onda: os 4 componentes da hessiana do pin Ex 6.7 (g = x·y·(x²−y²)/(x²+y²))
// nascem com 477–527B no formato cru e NENHUMA forma vigente os leva abaixo de SYM_UI_MAX_TEXT=256
// na borda (evidence/onda1_hess_size_measure.txt: expand/simplify 377–403B; together/cancel PIORAM para
// 505–509B). A redução combina os termos sobre o MMC das potencias das bases estruturais com
// aritmética CanonPoly e publica SOMENTE mediante certificado canon_rat_functions_equal.
//
// Goldens medidos NA FACE PÚBLICA FINAL (evidence/onda1lib_c2_measure.txt, sonda evidence/onda1lib_c2_probe.cpp)
// e CONFERIDOS CONTRA A EXPANSÃO MANUAL feita à mão nesta missão (M1 — esperado calculado por outro
// meio, nunca copiado da saída do código):
//   f_x  = (x⁴y + 4x²y³ − y⁵)/(x²+y²)²              (regra do quociente à mão)
//   f_xx = (−4x³y³ + 12xy⁵)/(x²+y²)³                ⇒ @(1,2) = (−32+384)/125 = 352/125 (pin da onda)
//   f_xy = (x⁶ + 9x⁴y² − 9x²y⁴ − y⁶)/(x²+y²)³       ⇒ @(1,2) = (1+36−144−64)/125 = −171/125
//   f_yy = (−12x⁵y + 4x³y³)/(x²+y²)³                ⇒ @(1,2) = (−24+32)/125 = 8/125
// O dump canônico publicado byte-a-byte pela lib bate com essas frações reduzidas e com o protoGREEN
// pré-lib (evidence/onda1_reduce_proto5_measure.txt: H11/H22=135B, H12/H21=167B). Triangulação adicional:
// o valor NUMÉRICO em (1,2) é checado no componente CRU (diferenciação) E no reduzido — duas rotas
// independentes apontando para o mesmo racional exato (M2: classe racional/exato = igualdade
// estrutural SEM epsilon).
//
// Recusas: apenas literais JÁ NORMATIZADOS reusados com produtor acrescentado nesta onda
// (null_expression / outside_polynomial_domain / rebuild_failed — ZERO literais novos na matriz;
// paridade runtime↔norma pinada via failure_matrix_lookup, molde calculus_blocked_cause_test).
// As faces NÃO lançam (contrato exception-free da library): recusa é AFIRMAÇÃO de ausência com canal
// de procedência completo (M3/A5) — por isso não há EXPECT_REJECT aqui; o macro cobre lançamento,
// e este contrato publica motivo por FrontierReport{failure,reason}.
#include "harness.hpp"
#include "symmath/core/constants.hpp"

#include <symmath/algebra/rational.hpp>
#include <symmath/algebra/structural.hpp>
#include <symmath/calculus/vector_ops.hpp>
#include <symmath/core/expression.hpp>
#include <symmath/core/failure.hpp>
#include <symmath/core/failure_matrix.hpp>

#include <cstddef>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Valor de SYM_UI_MAX_TEXT da borda ui (ui/docs/interface_contract.md). NÃO incluímos o header do
// adapter (ui/ é fora do escopo desta onda); o número é pinado aqui como cota declarada da onda:
// a redução tem que caber no corte REAL da borda. Constexpr nomeado com justificativa (M2).
constexpr std::size_t kUiMaxTextBytes = 256;

Expression G67() {
  // g = x·y·(x²−y²)/(x²+y²) — fábricas tipadas (A1), mesma construção do probe da onda.
  return make_mul({make_mul({X(), Y(),
                             make_add({make_pow(X(), number(2)),
                                      make_mul({number(-1), make_pow(Y(), number(2))})})}),
                  make_pow(make_add({make_pow(X(), number(2)), make_pow(Y(), number(2))}),
                           number(-1))});
}

std::vector<Expression> HessianComponents() {
  const std::vector<DiffVar> xy{diff_var(X()), diff_var(Y())};
  HessianResult r = hessian(G67(), xy);
  check(r.failure == FailureKind::None && r.hessian.rows() == 2 && r.hessian.cols() == 2,
        "[ONDA-1/item2] hessian(Ex6.7) segue completa 2x2 sem falha (face legada intacta)");
  check(std::string(hessian_certainty_name(r.certainty)) == "reported_unverified",
        "certainty reported_unverified permanece — MAT-NOTA nao foi tocada por rational_reduce");
  std::vector<Expression> comps;
  for (long long i = 1; i <= r.hessian.rows(); ++i)
    for (long long j = 1; j <= r.hessian.cols(); ++j) comps.push_back(value_of(r.hessian.at(i, j)));
  return comps;
}

static int symmath_suite_algebra_rational_reduce() {

  scenario("algebra_rr_ex67_goldens_canonicos", [] {
  // Goldens = expansão manual acima conferida contra a medição da face pública final.
  const std::vector<Expression> comps = HessianComponents();
  check(comps.size() == 4, "quatro componentes hessianos coletados na ordem (1,1),(1,2),(2,1),(2,2)");
  const char* goldens[4] = {
      "mul(add(mul(-4,pow(x,3),pow(y,3)),mul(12,x,pow(y,5))),"
      "pow(add(pow(y,6),pow(x,6),mul(3,pow(x,4),pow(y,2)),mul(3,pow(x,2),pow(y,4))),-1))",
      "mul(add(mul(-1,pow(y,6)),pow(x,6),mul(9,pow(x,4),pow(y,2)),mul(-9,pow(x,2),pow(y,4))),"
      "pow(add(pow(y,6),pow(x,6),mul(3,pow(x,4),pow(y,2)),mul(3,pow(x,2),pow(y,4))),-1))",
      "mul(add(mul(-1,pow(y,6)),pow(x,6),mul(9,pow(x,4),pow(y,2)),mul(-9,pow(x,2),pow(y,4))),"
      "pow(add(pow(y,6),pow(x,6),mul(3,pow(x,4),pow(y,2)),mul(3,pow(x,2),pow(y,4))),-1))",
      "mul(add(mul(-12,pow(x,5),y),mul(4,pow(x,3),pow(y,3))),"
      "pow(add(pow(y,6),pow(x,6),mul(3,pow(x,4),pow(y,2)),mul(3,pow(x,2),pow(y,4))),-1))"};
  const char* nomes[4] = {"f_xx", "f_xy", "f_yx", "f_yy"};
  for (std::size_t k = 0; k < comps.size(); ++k) {
    FrontierReport rep = rational_reduce_report(comps[k]);
    check(!rep.failed(),
          std::string("[ONDA-1/item2] ") + nomes[k] +
              ": report SEM recusa — certificado canon_rat_functions_equal fechou");
    check_dump(rep.expression, goldens[k],
               std::string("[ONDA-1/item2] golden canônico de ") + nomes[k] +
                   " = fração reduzida da expansão manual");
  }
// REVIEW(defect)[LIKELY]: comps[1] and comps[2] are indexed without a size check after the earlier size check only records a failure; expected a guard, otherwise a short HessianComponents result reads out of bounds.
  check(rational_reduce(comps[1]) == rational_reduce(comps[2]),
        "Schwarz visível na saída: formas reduzidas de f_xy e f_yx são estruturalmente iguais");
  });

  scenario("algebra_rr_veredito_pino_1_2", [] {
  // M1/M2: ponto (1,2) com racionais EXATOS à mão (ver cabeçalho); igualdade estrutural sem epsilon.
  const std::vector<Expression> comps = HessianComponents();
  const std::initializer_list<Replacement> ponto{{X(), number(1)}, {Y(), number(2)}};
  const std::pair<long long, long long> esperados[4] = {{352, 125}, {-171, 125}, {-171, 125}, {8, 125}};
  for (std::size_t k = 0; k < comps.size(); ++k) {
    const Expression reduzido = rational_reduce(comps[k]);
    check(!reduzido.is_null(), "redução publica forma nao-nula para o componente k");
    // substitute preserva payload sem dobrar números (contrato F8): a dobra exata é papel
    // posterior via n_evaluate — rota canônica de avaliação numérica da casa.
    const Rational obtido = n_evaluate(substitute(reduzido, ponto)).rational_value();
    check(obtido == rational(esperados[k].first, esperados[k].second).rational_value(),
          "veredicto reduzido @(1,2) fecha com o racional calculado à mão");
    // segunda rota independente: o componente CRU (diferenciação) vale o MESMO racional no ponto
    const Rational cru = n_evaluate(substitute(comps[k], ponto)).rational_value();
    check(cru == obtido,
          "cru e reduzido concordam em (1,2) — prova cruzada independente do certificado");
  }
  });

  scenario("algebra_rr_tamanho_corte_256", [] {
  // O MOTIVO DA ONDA: encolher ate CABER no corte real da borda (SYM_UI_MAX_TEXT=256).
  // Sizes crus pinados como caracterizacao da face legada. RE-MEDIDO 27/12 (excecao KF-1:
  // a forma crua de differentiate driftou desde a onda — 641/589/589/628 B; os reduzidos
  // 135/167/167/135 e os invariantes <256 / encolhimento seguem intactos).
  const std::vector<Expression> comps = HessianComponents();
  const std::size_t crus[4] = {641, 589, 589, 628};
  const std::size_t reduzidos[4] = {135, 167, 167, 135};
  for (std::size_t k = 0; k < comps.size(); ++k) {
    const std::string cru = format(comps[k]);
    const std::string red = format(rational_reduce(comps[k]));
    check(cru.size() == crus[k], "tamanho do componente cru preservado byte-a-byte (face legada)");
    check(red.size() == reduzidos[k], "tamanho reduzido reproduz o protoGREEN medido (135-167 B)");
    check(red.size() < kUiMaxTextBytes,
          "forma reduzida CABE no corte real SYM_UI_MAX_TEXT=256 da borda ui");
    check(red.size() < cru.size(), "a redução efetivamente encolheu o componente (motivacao da onda)");
  }
  });

  scenario("algebra_rr_idempotente_e_equivalencia", [] {
  // Idempotencia: reduzir forma JA reduzida estabiliza byte-a-byte e re-certifica.
  const std::vector<Expression> comps = HessianComponents();
  const Expression uma_vez = rational_reduce(comps[0]);
  const Expression duas_vezes = rational_reduce(uma_vez);
  check(!duas_vezes.is_null() && format(duas_vezes) == format(uma_vez),
        "reduce(reduce(e)) == reduce(e) byte-a-byte — idempotencia da normalizacao");
  // Certificado verificável pelo canal público de equivalencia (DEC-01(B)): a prova existe,
  // vale no dominio COMUM e as restricoes Nonzero dos denominadores VIAJAM juntas.
  const auto provada = rational_equivalent(comps[0], uma_vez);
  check(provada.has_value(), "rational_equivalent(componente cru, forma reduzida) PROVA a igualdade");
// REVIEW(defect)[LIKELY]: provada is dereferenced without a has_value() guard after the preceding check only records a failure; expected an early return, otherwise nullopt dereference is UB if rational_equivalent refuses.
  check(provada->expression.type() == comps[0].type() && !provada->conditions.empty(),
        "guard devolve lhs sob condicoes Nonzero dos denominadores — dominio publicado junto da prova");
  const auto provada2 = rational_equivalent(comps[3], rational_reduce(comps[3]));
  check(provada2.has_value(), "mesma prova fecha para f_yy (canal unico, nao caso especial)");
  });

  scenario("algebra_rr_recusas_nomeadas", [] {
  // Zero literais novos: os tres motivos reusados ja normatizados na matriz (append-only da onda).
  struct BadCase { const char* nome; Expression entrada; };
  const std::vector<BadCase> maus = {
      {"expoente fracionario", make_pow(X(), rational(1, 2))},   // fora da dobra de expoente inteiro
      {"aproximado NS-05", approximate(Numeric{0.5})},            // Numeric aproximado fora do canon
      {"expoente 65", make_pow(X(), number(65))},                 // cota |k| <= 64 da onda 1
      {"bases acima de 8", make_add({make_pow(make_add({X(), number(1)}), number(-1)),
                                     make_pow(make_add({X(), number(2)}), number(-1)),
                                     make_pow(make_add({X(), number(3)}), number(-1)),
                                     make_pow(make_add({X(), number(4)}), number(-1)),
                                     make_pow(make_add({X(), number(5)}), number(-1)),
                                     make_pow(make_add({X(), number(6)}), number(-1)),
                                     make_pow(make_add({X(), number(7)}), number(-1)),
                                     make_pow(make_add({X(), number(8)}), number(-1)),
                                     make_pow(make_add({X(), number(9)}), number(-1))})},
      {"folhas acima de 64", make_mul(std::vector<Expression>(7, make_add({X(), Y()})))}};
  for (const BadCase& bc : maus) {
    FrontierReport rep = rational_reduce_report(bc.entrada);
    check(rep.failed() && rep.failure == FailureKind::InvalidArgument,
          std::string("[ONDA-1/item2] caso '") + bc.nome + "' recusa com InvalidArgument nomeado");
    check(rep.reason != FailureDetail::None &&
              rep.reason == FailureDetail::OutsidePolynomialDomain,
          std::string("'") + bc.nome + "' cai em outside_polynomial_domain (dominio declarado da onda)");
    check(rational_reduce(bc.entrada).is_null(),
          std::string("a face pura devolve ausencia honesta (nulo) para '") + bc.nome + "'");
    // REGRA DE PRECEDÊNCIA D14: sob recusa .expression ECOA a entrada recebida, nunca um resultado.
    check(format(rep.expression) == format(bc.entrada),
          std::string("D14: eco da entrada em '") + bc.nome + "' (recusa nunca finge resultado)");
  }
  // null_expression e o motivo proprio da entrada nula (nao colide com o de dominio).
  FrontierReport nula = rational_reduce_report(Expression());
  check(nula.failed() && nula.failure == FailureKind::InvalidArgument &&
            nula.reason != FailureDetail::None && nula.reason == FailureDetail::NullExpression,
        "entrada nula ganha causa propia null_expression (reuso do literal ja normatizado)");
  check(nula.expression.is_null(), "D14 com entrada nula: eco e a propria ausencia");
  });

  scenario("algebra_rr_paridade_norma_matriz", [] {
  // Runtime <-> norma: cada literal observado existe na matriz com family/kind corretos e produtor
  // acrescentado por esta onda (molde failure_matrix_lookup do calculus_blocked_cause_test).
  const FailureDetail motivos[3] = {FailureDetail::NullExpression,
                                    FailureDetail::OutsidePolynomialDomain,
                                    FailureDetail::RebuildFailed};
  for (const FailureDetail motivo : motivos) {
    const FailureMatrixEntry* entry = failure_matrix_lookup(motivo);
    check(entry != nullptr && entry->family == FailureFamily::Algebra &&
              entry->kind == FailureKind::InvalidArgument,
          std::string("motivo ") + std::to_string(motivo.code) +
              " esta na norma Algebra x InvalidArgument");
    check(entry != nullptr && entry->producer != nullptr &&
              std::string(entry->producer).find("rational_reduce_report") != std::string::npos,
          std::string("produtor de ") + std::to_string(motivo.code) +
              " cita rational_reduce_report (zero literais novos)");
  }
  });

  scenario("algebra_rr_face_pura_determinismo", [] {
  // Determinismo C1: chamadas repetidas produzirem o MESMO byte a byte.
  const Expression primeira = rational_reduce(G67());
  const Expression segunda = rational_reduce(G67());
  check(!primeira.is_null() && format(primeira) == format(segunda),
        "determinismo: duas chamadas identicas => mesmo formato byte-a-byte");
  // Caminhos felizes simples (goldens conferidos a mao): polinomio puro, inteiro, soma de frações.
  check(format(rational_reduce(make_mul({make_pow(X(), number(2)), Y()}))) == "mul(pow(x,2),y)",
        "polinomio puro reduce a si mesmo na forma canonica de produto");
  check(format(rational_reduce(number(7))) == "7", "inteiro atravessa a reducao inalterado");
  check(format(rational_reduce(make_add({make_pow(X(), number(-1)),
                                         make_pow(Y(), number(-1))}))) ==
            "mul(add(y,x),pow(mul(x,y),-1))",
        "1/x + 1/y combina sobre MMC das bases (x+y)/(x*y) — aritmetica manual confere");
  // Denominador constante != 1 não é unidade: 1/2 e 1/2+1/3 reduzem de fato.
  const FrontierReport meia = rational_reduce_report(rational(1, 2));
  check(!meia.failed() && !rational_reduce(rational(1, 2)).is_null() &&
            n_evaluate(rational_reduce(rational(1, 2))).rational_value() == Rational(1, 2),
        "rational_reduce(1/2) == 1/2 (denominador 2 não é unidade)");
  const Expression soma_meias = make_add({rational(1, 2), rational(1, 3)});
  check(!rational_reduce(soma_meias).is_null() &&
            n_evaluate(rational_reduce(soma_meias)).rational_value() == Rational(5, 6),
        "rational_reduce(1/2 + 1/3) == 5/6 (aritmética manual)");
  // Face pura == report em sucesso (corpo unico: value_or do mesmo veredito).
  const Expression base = make_pow(X(), number(2));
  const FrontierReport rep = rational_reduce_report(base);
  check(!rep.failed() && format(rep.expression) == format(rational_reduce(base)),
        "face pura e report compartilham o MESMO veredito byte a byte (corpo único)");
  });

  scenario("simplify_valores_especiais_canonicos", [] {
  // Argumento CANONICAMENTE zero (não literal): simplify deve dobrar via special_value_rule.
  // Medido antes: simplify(exp(0*x)) devolvia exp(0*x) — o matching exigia literal 0.
  check(expr_equal(simplify(exp(number(0) * X())), number(1)), "simplify(exp(0*x)) == 1");
  check(expr_equal(simplify(exp(number(-1) * (number(0) * X()))), number(1)),
        "simplify(exp(-0*x)) == 1");
  check(expr_equal(simplify(sin(X() - X())), number(0)), "simplify(sin(x-x)) == 0");
  check(expr_equal(simplify(cos(number(0) * X())), number(1)), "simplify(cos(0*x)) == 1");
  // Fold ANINHADO: candidate_impl propagava a reconstrucao so de Fn/Add; simplify(exp(-sin(0)*x))
  // devolvia a entrada intacta porque o fold do filho era descartado no Mul.
  check(expr_equal(simplify(exp(make_mul({number(-1), sin(number(0)), X()}))), number(1)),
        "simplify(exp(-sin(0)*x)) == 1 (fold aninhado)");
  check(expr_equal(simplify(exp(make_mul({number(-1), sin(make_mul({number(0), number(0)})), X()}))),
                       number(1)),
        "simplify(exp(-sin(0*0)*x)) == 1 (fold aninhado duplo)");
  // Matriz de mutacoes de argumento: cada forma de zero deve dobrar igual ao literal 0
  // (e 1 igual ao literal 1), em todos os Fn cobertos por special_value_rule.
  const std::vector<std::pair<std::string, Expression>> zero_forms = {
      {"0", number(0)}, {"0*x", number(0) * X()}, {"-0*x", number(-1) * (number(0) * X())},
      {"x-x", X() - X()}, {"0*0", number(0) * number(0)}, {"2-2", number(2) - number(2)},
      {"sin(0)", sin(number(0))}, {"0*sin(x)", number(0) * sin(X())},
  };
  struct ZeroCase { Expression (*fn)(const Expression&); long long expected; const char* name; };
  const std::vector<ZeroCase> zero_cases = {
      {sin, 0, "sin"}, {cos, 1, "cos"}, {tan, 0, "tan"}, {exp, 1, "exp"},
      {sinh, 0, "sinh"}, {cosh, 1, "cosh"}, {tanh, 0, "tanh"},
      {arctan, 0, "arctan"}, {arcsin, 0, "arcsin"},
  };
  for (const auto& zc : zero_cases)
    for (const auto& zf : zero_forms)
      check(expr_equal(simplify(zc.fn(zf.second)), number(zc.expected)),
            std::string("simplify(") + zc.name + "(" + zf.first + ") == " +
                std::to_string(zc.expected));
  // log: 1 dobra para 0; 0 permanece log(0) (indefinido — nunca vira numero).
  check(expr_equal(simplify(log(number(2) - number(1))), number(0)), "simplify(log(2-1)) == 0");
  check(expr_equal(simplify(log(number(0) * X())), log(number(0))),
        "simplify(log(0*x)) == log(0) (indefinido preservado)");
  check(expr_equal(simplify(log(make_mul({number(-1), sin(make_mul({number(0), number(0)})), X()}))),
                       log(number(0))),
        "simplify(log(-sin(-0*0)*x)) == log(0) (fold aninhado)");
  // Controles: formas nao degeneradas nao podem ser dobradas por engano.
  check(expr_equal(simplify(exp(number(2) * X())), exp(number(2) * X())), "simplify(exp(2*x)) intacto");
  check(expr_equal(simplify(sin(X())), sin(X())), "simplify(sin(x)) intacto");
  check(expr_equal(simplify(log(X() + number(1))), log(X() + number(1))),
        "simplify(log(x+1)) intacto");
  // pi: marcas racionais da tabela TRG-03 via candidate_impl (antes simplify nao chamava
  // pi_special_value_rule; pi/2 chegava como pi * 2^(-1) e o leitor nao lia a potencia).
  check(expr_equal(simplify(sin(pi())), number(0)), "simplify(sin(pi)) == 0");
  check(expr_equal(simplify(cos(pi())), number(-1)), "simplify(cos(pi)) == -1");
  check(expr_equal(simplify(sin(pi() / number(2))), number(1)), "simplify(sin(pi/2)) == 1");
  check(expr_equal(simplify(cos(pi() / number(2))), number(0)), "simplify(cos(pi/2)) == 0");
  check(expr_equal(simplify(tan(pi() / number(4))), number(1)), "simplify(tan(pi/4)) == 1");
  check(expr_equal(simplify(cos(number(2) * pi())), number(1)), "simplify(cos(2*pi)) == 1");
// REVIEW(contract)[LIKELY]: only 'sin(' appearing in the dump is asserted, so e.g. sin(x) would also pass; expected an exact structural pin that sin(pi/4) stays symbolic.
  check(format(simplify(sin(pi() / number(4)))).find("sin(") != std::string::npos,
        "simplify(sin(pi/4)) permanece simbolico (valor irracional fora da tabela racional)");
  // infinito (Extended): exp/log(+inf) e exp(-inf) dobram; sin(inf) e log(-inf) sao
  // indefinidos e permanecem simbolicos — nunca fabricar valor.
  check(expr_equal(simplify(exp(positive_infinity())), positive_infinity()),
        "simplify(exp(+inf)) == +inf");
  check(expr_equal(simplify(log(positive_infinity())), positive_infinity()),
        "simplify(log(+inf)) == +inf");
  check(expr_equal(simplify(exp(negative_infinity())), number(0)),
        "simplify(exp(-inf)) == 0");
  check(expr_equal(simplify(sin(positive_infinity())), sin(positive_infinity())),
        "simplify(sin(+inf)) permanece simbolico (indefinido)");
  check(expr_equal(simplify(exp(make_mul({number(-1), positive_infinity()}))), number(0)),
        "simplify(exp(-1*+inf)) == 0 (forma Mul(-1, inf) normalizada)");
  // Inversas trigonométricas notáveis (tabela dona-única em notable_angles, ligada ao
  // candidate_impl): pi/2 e pi/4 têm MAIS nós que a entrada — a exceção de avaliação
  // fechada em constantes (apply_choice) é o que permite o fold.
  check(expr_equal(simplify(arcsin(number(1))), make_mul({rational(1, 2), pi()})),
        "simplify(arcsin(1)) == pi/2");
  check(expr_equal(simplify(arcsin(number(-1))), make_mul({rational(-1, 2), pi()})),
        "simplify(arcsin(-1)) == -pi/2");
  check(expr_equal(simplify(arccos(number(0))), make_mul({rational(1, 2), pi()})),
        "simplify(arccos(0)) == pi/2");
  check(expr_equal(simplify(arccos(number(1))), number(0)), "simplify(arccos(1)) == 0");
  check(expr_equal(simplify(arccos(number(-1))), pi()), "simplify(arccos(-1)) == pi");
  check(expr_equal(simplify(arctan(number(1))), make_mul({rational(1, 4), pi()})),
        "simplify(arctan(1)) == pi/4");
  check(expr_equal(simplify(arctan(number(-1))), make_mul({rational(-1, 4), pi()})),
        "simplify(arctan(-1)) == -pi/4");
  check(expr_equal(simplify(arcsin(rational(1, 2))), make_mul({rational(1, 6), pi()})),
        "simplify(arcsin(1/2)) == pi/6");
  // Hiperbólicas em 0 (canônico e literal): tabela at_zero já coberta; pin da forma 0*x.
  check(expr_equal(simplify(sinh(number(0) * X())), number(0)), "simplify(sinh(0*x)) == 0");
  check(expr_equal(simplify(cosh(number(0) * X())), number(1)), "simplify(cosh(0*x)) == 1");
  check(expr_equal(simplify(tanh(number(0) * X())), number(0)), "simplify(tanh(0*x)) == 0");
  // Cancelamento monominal comum (qualquer número de átomos): antes rf_reduce só
  // reduzia o caso univariado de UM átomo compartilhado.
  check(expr_equal(cancel(make_mul({make_mul({pi(), make_pow(euler(), number(-1))}),
                                    make_mul({euler(), make_pow(pi(), number(-1))})})),
                       number(1)),
        "cancel((pi/e)*(e/pi)) == 1");
  check(expr_equal(simplify(make_mul({make_mul({pi(), make_pow(euler(), number(-1))}),
                                      make_mul({euler(), make_pow(pi(), number(-1))})})),
                       number(1)),
        "simplify((pi/e)*(e/pi)) == 1");
  check(expr_equal(cancel(make_mul({make_add({make_mul({make_pow(X(), number(2)), Y()}), X()}),
                                    make_pow(X(), number(-1))})),
                       make_add({make_mul({X(), Y()}), number(1)})),
        "cancel((x^2*y+x)/x) == x*y+1");
  check(expr_equal(cancel(make_mul({make_pow(pi(), number(2)), X(), make_pow(make_mul({pi(), X()}), number(-1))})),
                       pi()),
        "cancel((pi^2*x)/(pi*x)) == pi");
  });

  return report("reducao racional canonica compacta Ex6.7 (ONDA-1/lib item2)");
}

}  // namespace

SYM_MATH_REGISTER("algebra_rational_reduce", "algebra", symmath_suite_algebra_rational_reduce)
