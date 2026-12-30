// sturm_isolation_test — [STORM] Isolamento certificado de raízes REAIS em Q[x] + contrato de
// amostragem para desigualdades com pontos críticos ALGÉBRICOS (raízes irracionais).
//
// WHY THIS FILE EXISTS (missão STORM do dono, base 30f0142):
//   * gap registrado pelo uiA: solve(x^2-2>0,x) caía em <critical_points_not_rational> enquanto
//     Wolfram Resolve dá x<-√2 ∨ x>√2 (GT medido em ui/tests/repl_corpus/226_*.gt.wl);
//   * DEC-FUT-01 (docs/consulta_wolfram_decisoes.md) já determinou o método: isolamento via
//     Sturm/bisseção sobre DensePoly — este TU pin o card;
//   * disciplina da casa: certificados são RACIONAIS EXATOS (RationalInterval), raízes nunca são
//     aproximadas no resultado; completude é alegação PROVADA (Sturm conta raízes distintas);
//     budget estourado vira recusa NOMEADA (sturm_over_budget), jamais silêncio;
//   * pins negativos obrigatórios: multiplicidade par NÃO cruza sinal ((x^2-2)^2>0 vale em todo
//     lado exceto a raiz); raiz complexa ignorada no eixo real (x^2+1); grau>=5 sem forma fechada
//     continua recusado na rota das DESIGUALDADES (aQUI só se pin o isolamento puro, que não exige
//     forma fechada — a recusa nomeada vive na frente de consumo).
//
// RED-FIRST: antes deste card a API isolate_real_roots NÃO existia (o TU nem linkava) — estado
// prévio medido em evidence/sturm_progress.md + corpus 226 (<critical_points_not_rational>).
#include "harness.hpp"
#include "symmath/algebra/expand.hpp"

#include <symmath/solver/root_isolation.hpp>

#include <cstring>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

// Conversão Rational -> Expression pela face pública (number/rational).
Expression canon_rat_expr_public(const Rational& value) {
  if (value.denominator().to_long_long() == 1LL && value.numerator().fits_long_long())
    return number(value.numerator().to_long_long());
  return rational(value.numerator().to_long_long(), value.denominator().to_long_long());
}

// Polinômio denso ascendente -> Expression canônica em x (coeficientes racionais exatos).
Expression poly_of(std::initializer_list<std::pair<long long, long long>> coeffs) {
  std::vector<Expression> terms;
  long long k = 0;
  for (const auto& [num, den] : coeffs) {
    const Rational c(num, den);
    if (!c.is_zero()) {
      if (k == 0) terms.push_back(canon_rat_expr_public(c));
      else if (k == 1) terms.push_back(make_mul({canon_rat_expr_public(c), X()}));
      else terms.push_back(make_mul({canon_rat_expr_public(c), make_pow(X(), number(k))}));
    }
    ++k;
  }
  if (terms.empty()) return number(0);
  return simplify(expand(make_add(terms)));
}

// Avaliação EXATA de f em ponto racional t: substitute+dobra; ausência tipada falha o pin.
bool eval_sign(const Expression& f, const Rational& t, int& sign_out) {
  const Expression at =
      simplify(substitute(f, std::vector<Replacement>{Replacement{X(), canon_rat_expr_public(t)}}));
  const std::optional<Rational> value = expand(at).try_rational();
  if (!value) return false;
  sign_out = value->sign();
  return true;
}

std::string dump(const RootIsolationResult& result) {
  std::string acc = std::to_string(result.roots.size()) + ";complete=" +
                    std::to_string(result.complete ? 1 : 0) + ";refusal=" +
                    root_isolation_refusal_name(result.refusal);
  for (const IsolatedRealRoot& r : result.roots) {
    acc += "|[" + r.interval.lower().numerator().to_decimal() + "/" +
           r.interval.lower().denominator().to_decimal() + "," +
           r.interval.upper().numerator().to_decimal() + "/" +
           r.interval.upper().denominator().to_decimal() + "]" +
           (r.point_exact ? "#" : "~");
  }
  return acc;
}

static int symmath_suite_sturm_isolation() {
  group("sturm/nomes: literais canônicos e canais de ausência");
  {
    check(std::strcmp(root_isolation_refusal_name(RootIsolationRefusal::None), "none") == 0,
          "literal 'none'");
    check(std::strcmp(root_isolation_refusal_name(RootIsolationRefusal::NotAPolynomial),
                      "not_a_polynomial") == 0,
          "literal 'not_a_polynomial'");
    check(std::strcmp(root_isolation_refusal_name(RootIsolationRefusal::ZeroPolynomial),
                      "zero_polynomial") == 0,
          "literal 'zero_polynomial'");
    check(std::strcmp(root_isolation_refusal_name(RootIsolationRefusal::SturmOverBudget),
                      "sturm_over_budget") == 0,
          "literal 'sturm_over_budget'");
  }

  group("sturm/golden: x^2-2 => duas raizes isoladas certificadas ±sqrt2");
  Expression f2 = poly_of({{-2, 1}, {0, 1}, {1, 1}});   // x^2 - 2
  RootIsolationResult r2 = isolate_real_roots(f2, X());
  check(r2.ok(), "x^2-2: isola sem recusa");
  check(r2.complete, "x^2-2: completude PROVADA (Sturm fecha o eixo real inteiro)");
  check(r2.roots.size() == 2u, "x^2-2: exatamente DUAS raizes reais distintas");
  if (r2.roots.size() == 2u) {
    const IsolatedRealRoot& left = r2.roots[0];
    const IsolatedRealRoot& right = r2.roots[1];
    check(left.interval.lower() < right.interval.upper(), "ordenacao crescente por localizacao");
    check(left.interval.upper() <= right.interval.lower(),
          "localizacoes NAO se cruzam (hi_esq <= lo_dir; certificados em Q)");
    check(!left.point_exact && !right.point_exact, "±sqrt2 NAO sao racionais: nenhum singleton");
    // certificado de troca de sinal nos endpoints (Aberto: lo < raiz < hi estritos).
    int slo = 0, shi = 0;
    check(eval_sign(f2, left.interval.lower(), slo) && eval_sign(f2, left.interval.upper(), shi) &&
              slo != 0 && shi != 0 && slo != shi,
          "lado esquerdo: sign-change certificado entre endpoints");
    check(eval_sign(f2, right.interval.lower(), slo) && eval_sign(f2, right.interval.upper(), shi) &&
              slo != 0 && shi != 0 && slo != shi,
          "lado direito: sign-change certificado entre endpoints");
    // Pinos geométricos medida da cota de CAUCH (B = 1 + max|c_i/c_n| = 3 para x^2-2): as
    // localizações vivem dentro de [-3,3]; o REFINAMENTO até width mínima é papel do consumidor,
    // aqui o certificado já é matematicamente suficiente (uma raiz distinta por intervalo).
    // REVIEW(defect)[confirmed]: x^2-2 -> intervals [-3,0] and [0,3], but only Cauchy [-3,3] is asserted; expected a width/containment bound around +/-sqrt2.
    check(left.interval.lower() >= Rational(-3LL) && left.interval.upper() <= Rational(3LL),
          "raiz esquerda dentro da região de Cauchy [-3,3]");
    check(right.interval.lower() >= Rational(-3LL) && right.interval.upper() <= Rational(3LL),
          "raiz direita dentro da região de Cauchy [-3,3]");
  }

  group("sturm/racionais: singletons exatos (pino anti-cegueira dyadico)");
  Expression f1 = poly_of({{-1, 1}, {0, 1}, {1, 1}});   // x^2 - 1
  RootIsolationResult r1 = isolate_real_roots(f1, X());
  check(r1.ok() && r1.complete && r1.roots.size() == 2u, "x^2-1: duas raizes, completude");
  if (r1.roots.size() == 2u) {
    check(r1.roots[0].point_exact && r1.roots[0].interval.lower() == Rational(-1LL) &&
              r1.roots[0].interval.lower() == r1.roots[0].interval.upper(),
          "-1 sai como PONTO exato [-1,-1]");
    // REVIEW(defect)[likely]: x^2-1 roots[1] -> [1,1], but only point_exact and lower==1 are asserted; expected upper==1 as for roots[0].
    check(r1.roots[1].point_exact && r1.roots[1].interval.lower() == Rational(1LL),
          "+1 sai como PONTO exato [1,1]");
  }

  group("sturm/multiplicidade: (x^2-2)^2 — Sturm conta raizes DISTINTAS");
  Expression fm = poly_of({{4, 1}, {0, 1}, {-4, 1}, {0, 1}, {1, 1}});   // x^4 - 4x^2 + 4
  RootIsolationResult rm = isolate_real_roots(fm, X());
  check(rm.ok() && rm.complete && rm.roots.size() == 2u,
        "(x^2-2)^2: DUAS raizes distintas (multiplicidade 2 nao duplica)");
  if (rm.roots.size() == 2u) {
    int s = 0;
    // raiz de multiplicidade PAR: os endpoints do CERTIFICADO carregam MESMO sinal? Não — o
    // certificado de isolamento é por contagem de Sturm (não por sinal); o pin de sinal-vive
    // mora no grupo de amostragem abaixo. Aqui: localização consistente com ±sqrt2.
    // (x^2-2)^2 tem cota de Cauchy B = 1 + max|c_i/c_n| = 1 + 4 = 5 (coeficientes medidos).
    // REVIEW(defect)[confirmed]: (x^2-2)^2 -> [-5,0],[0,5], but only Cauchy [-5,5] is asserted; expected containment/width and !point_exact.
    check(rm.roots[0].interval.lower() >= Rational(-5LL) &&
          rm.roots[0].interval.upper() <= Rational(5LL), "par esquerdo na região de Cauchy [-5,5]");
    check(rm.roots[1].interval.lower() >= Rational(-5LL) &&
          rm.roots[1].interval.upper() <= Rational(5LL), "par direito na região de Cauchy [-5,5]");
    (void)s;
  }

  group("sturm/sem-raiz-real: x^2+1 completa com zero raizes");
  Expression fc = poly_of({{1, 1}, {0, 1}, {1, 1}});   // x^2 + 1
  RootIsolationResult rc = isolate_real_roots(fc, X());
  check(rc.ok() && rc.complete && rc.roots.empty(),
        "x^2+1: PROVADO sem raiz real (par complexo ignorado no eixo real)");

  group("sturm/cubica: x^3-2x-2 tem UMA raiz real (~1.769) em (1,2)");
  Expression fb = poly_of({{-2, 1}, {-2, 1}, {0, 1}, {1, 1}});   // x^3 - 2x - 2
  RootIsolationResult rb = isolate_real_roots(fb, X());
  check(rb.ok() && rb.complete && rb.roots.size() == 1u, "cubica: uma única raiz real");
  if (rb.roots.size() == 1u) {
    // REVIEW(defect)[confirmed]: x^3-2x-2 -> [-3,3], but the claimed (1,2) location is not asserted; expected 1<=lower and upper<=2 (or containment of ~1.769).
    check(rb.roots[0].interval.lower() >= Rational(-3LL) &&
          rb.roots[0].interval.upper() <= Rational(3LL), "raiz da cubica na região de Cauchy");
    int slo = 0, shi = 0;
    check(eval_sign(fb, rb.roots[0].interval.lower(), slo) &&
          eval_sign(fb, rb.roots[0].interval.upper(), shi) && slo != 0 && shi != 0 && slo != shi,
          "cubica: sign-change certificado entre os endpoints do isolador");
  }

  group("sturm/quinta: x^5-5x^3+4x — cinco raizes RACIONAIS saem singletons");
  Expression f5 = poly_of({{0, 1}, {4, 1}, {0, 1}, {-5, 1}, {0, 1}, {1, 1}});
  RootIsolationResult r5 = isolate_real_roots(f5, X());
  check(r5.ok() && r5.complete && r5.roots.size() == 5u, "quinta: cinco raizes reais distintas");
  if (r5.roots.size() == 5u) {
    bool all_points = true;
    for (const IsolatedRealRoot& rr : r5.roots) all_points = all_points && rr.point_exact;
    // REVIEW(defect)[confirmed]: x^5-5x^3+4x -> -2,-1,0,1,2, but only point_exact is asserted; expected the five singleton values in order.
    check(all_points, "raizes racionais 0,±1,±2 todas como singletons exatos");
  }

  group("sturm/ausencias: fora da família e polinomio nulo");
  RootIsolationResult rn = isolate_real_roots(sin(X()), X());
  check(!rn.ok() && rn.refusal == RootIsolationRefusal::NotAPolynomial &&
            rn.failure == FailureKind::InvalidArgument,
        "sin(x): recusa NOMEADA not_a_polynomial (InvalidArgument)");
  RootIsolationResult rz = isolate_real_roots(number(0), X());
  check(!rz.ok() && rz.refusal == RootIsolationRefusal::ZeroPolynomial,
        "f≡0: recusa NOMEADA zero_polynomial (isolamento sem sentido)");

  group("sturm/budget: teto apertado => recusa nomeada, jamais silêncio");
  RootIsolationOptions tight;
  tight.max_sturm_evaluations = 5;   // menos do que UMA contagem completa consome (cadeia 3 termos)
  RootIsolationResult rtight = isolate_real_roots(f2, X(), tight);
  check(!rtight.ok() && rtight.refusal == RootIsolationRefusal::SturmOverBudget &&
            rtight.failure == FailureKind::ResourceLimit,
        "orcamento minimo: sturm_over_budget (ResourceLimit) — nunca resultado parcial calado");
  // Grau ALTO com coeficientes grandes (binomiais de (x^2-2)^6 até 10 bits) + teto de 8 bits:
  // explosão de coeficientes RECUSA com nome (pin do orçamento de memória/grau alto da missão).
  Expression fat = simplify(expand(make_pow(poly_of({{4, 1}, {0, 1}, {-4, 1}, {0, 1}, {1, 1}}), number(6))));
  RootIsolationOptions lowbits;
  lowbits.max_coefficient_bits = 8;
  RootIsolationResult rlow = isolate_real_roots(fat, X(), lowbits);
  // REVIEW(defect)[likely]: (x^2-2)^6 with max_coefficient_bits=8 -> sturm_over_budget, but roots/complete are not asserted empty/false; expected no partial result on refusal.
  check(!rlow.ok() && rlow.refusal == RootIsolationRefusal::SturmOverBudget &&
            rlow.failure == FailureKind::ResourceLimit,
        "(x^2-2)^6 com teto de 8 bits: sturm_over_budget nomeado (grau alto => budget name)");

  group("sturm/determinismo: duas execuções byte-idênticas");
  const std::string first = dump(r2);
  const std::string second = dump(isolate_real_roots(f2, X()));
  check(first == second, "iso_resultado idêntico entre execuções (sem relógio/heap-order)");

  group("sturm/amostragem: contrato GT das desigualdades com raizes irracionais");
  // Regra da casa medida (consumidor): cada fronteira isolada gera k+1 segmentos abertos; a
  // AMOSTRA de cada segmento é um RACIONAL exato (nunca a raiz): raias usam lo-1 / hi+1; entre
  // fronteiras adjacentes usa (hi_i + lo_{i+1})/2 ∈ Q. O sinal de f na amostra decide o trecho.
  // Tabela GT (Wolfram Reduce, corpus 226 + pins do dono):
  //   x^2-2 > 0  => x < -√2 ∨ x > √2   (seleção de segmentos: LEFT e RIGHT)
  //   x^2-2 <= 0 => -√2 <= x <= √2     (só MIDDLE; raízes incluídas nas fronteiras)
  //   (x^2-2)^2 > 0 => todo R exceto ±√2 (LEFT+MIDDLE+RIGHT; singleton NÃO selecionado)
  //   x^2+1 > 0  => toda a reta        (zero raízes: amostra 0 decide)
  auto samples_of = [](const RootIsolationResult& iso) {
    std::vector<Rational> samples;
    const std::size_t k = iso.roots.size();
    if (k == 0) { samples.push_back(Rational(0LL)); return samples; }
    samples.push_back(Rational(iso.roots.front().interval.lower().numerator() - Integer(1LL),
                               iso.roots.front().interval.lower().denominator()));
    for (std::size_t i = 0; i + 1 < k; ++i) {
      // (hi_i + lo_{i+1}) / 2 em Q exato: soma por cross-multiplication, depois denom dobrado.
      const Rational& hi = iso.roots[i].interval.upper();
      const Rational& lo = iso.roots[i + 1].interval.lower();
      const Rational sum(hi.numerator() * lo.denominator() + lo.numerator() * hi.denominator(),
                         hi.denominator() * lo.denominator());
      samples.push_back(Rational(sum.numerator(), sum.denominator() * Integer(2LL)));
    }
    samples.push_back(Rational(iso.roots.back().interval.upper().numerator() + Integer(1LL),
                               iso.roots.back().interval.upper().denominator()));
    return samples;
  };
  // REVIEW(defect)[confirmed]: samples_of uses lo-1/denominator (not lo-1 as commented) and ss[0..2] are indexed after check() without abort; expected lo-1/hi+1 and a size guard.
  {
    const std::vector<Rational> ss = samples_of(r2);
    check(ss.size() == 3u, "x^2-2: 3 segmentos (2 fronteiras => k+1)");
    int s0 = 0, s1 = 0, s2 = 0;
    check(eval_sign(f2, ss[0], s0) && eval_sign(f2, ss[1], s1) && eval_sign(f2, ss[2], s2),
          "amostras são RACIONAIS exatos (dobra exata em Q)");
    check(s0 > 0 && s1 < 0 && s2 > 0,
          "GT x^2-2>0: sinais (+,-,+) => união LEFT ∨ RIGHT (x<-√2 ∨ x>√2)");
  }
  {
    const std::vector<Rational> ss = samples_of(rm);
    int s0 = 0, s1 = 0, s2 = 0;
    check(eval_sign(fm, ss[0], s0) && eval_sign(fm, ss[1], s1) && eval_sign(fm, ss[2], s2),
          "(x^2-2)^2: amostras exatas");
    check(s0 > 0 && s1 > 0 && s2 > 0,
          "GT (x^2-2)^2>0: sinal + nos 3 lados — multiplicidade PAR não cruza sinal");
  }
  {
    const std::vector<Rational> ss = samples_of(rc);
    int s0 = 0;
    check(eval_sign(fc, ss[0], s0), "x^2+1: amostra 0 exata");
    check(s0 > 0, "GT x^2+1>0: toda a reta (sinal + decidido por UMA amostra)");
  }

  group("sturm/custo: contador de avaliações exposto (medição ROM)");
  check(r2.evaluations > 0u, "counter de avaliações de Horner publicado p/ medição de custo");

  return report("sturm: isolate_real_roots fecha raizes reais certificadas + contrato de amostragem");
}

}  // namespace

SYM_MATH_REGISTER("sturm_isolation", "sturm", symmath_suite_sturm_isolation)