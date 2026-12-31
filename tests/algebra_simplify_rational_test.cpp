// algebra_simplify_rational — família "algebra".
// Espelho estrutural de docs/tests/algebra.md §tests/algebra_simplify_rational_test.cpp: goldens
// matemáticos REAIS sobre a camada canônica compartilhada (internal/poly_canon) — grau/expoente,
// coeficientes, collect, divisão polinomial, gcd, together/apart, cancel com domínio,
// simplify/refine/candidatos, avaliação numérica grande, rational_equivalent (DEC-01(B)), canal
// guardado GuardedExpression (DEC-05/COR-05) e relatórios de fronteira *_report (DES12-F).
// Validação INDEPENDENTE por substituição com aritmética racional EXATA: evaluate_exact é um
// avaliador próprio (M1 literal — o esperado nunca vem da saída do código sob teste); casos
// 'integration-pending' exercitam o parceiro algebra-expand-factor: se falharem, reportar —
// NUNCA desabilitar o assert. Regras: tests/CONVENTIONS.md.
#include "harness.hpp"
#include <symmath/symmath.hpp>

#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

using Pt = std::map<std::string, Rational>;

// --- Avaliação racional EXATA (validação independente por substituição, tolerância zero) -------

Rational badd(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

Rational bmul(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
}

Rational bdiv(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator(), a.denominator() * b.numerator());
}

std::optional<Rational> evaluate_exact(const Expression& expr,
                                       const std::map<std::string, Rational>& env);

std::optional<Rational> pow_at(const Expression& base, long long exponent,
                               const std::map<std::string, Rational>& env) {
  const auto value = evaluate_exact(base, env);
// REVIEW(defect)[LIKELY]: pow_at returns the zero value for any exponent when the base evaluates to 0, including negative exponents and 0^0; expected a nullopt / undefined result for exponent <= 0 with zero base.
  if (!value || value->is_zero()) return value;
  Rational acc(1);
  const long long count = exponent < 0 ? -exponent : exponent;
  for (long long i = 0; i < count; ++i) acc = bmul(acc, *value);
  return exponent < 0 ? bdiv(Rational(1), acc) : acc;
}

// Avaliador recursivo próprio sobre Rational — Symbol/Add/Mul/Pow(inteiro); qualquer outra forma
// devolve nullopt (não avaliável ⇒ reprova, não silencia).
std::optional<Rational> evaluate_exact(const Expression& expr,
                                       const std::map<std::string, Rational>& env) {
  if (expr.is_null()) return std::nullopt;
  
    
  if (is_kind(expr.type(), NumericNodeType::Rational)) {
      return expr.rational_value();
    
  }
  else if (is_kind(expr.type(), AtomicNodeType::Symbol)) { {
      const auto found = env.find(std::string(expr.symbol_identity().text()));
      return found == env.end() ? std::nullopt : std::optional<Rational>(found->second);
    }
    
  }
  else if (is_kind(expr.type(), AlgebraicNodeType::Add)) { {
      std::optional<Rational> acc;
      for (const Expression& term : expr.args()) {
        const auto part = evaluate_exact(term, env);
        if (!part) return std::nullopt;
        acc = acc ? std::optional<Rational>(badd(*acc, *part)) : part;
      }
      return acc;
    }
    
  }
  else if (is_kind(expr.type(), AlgebraicNodeType::Mul)) { {
      std::optional<Rational> acc;
      for (const Expression& factor : expr.args()) {
        const auto part = evaluate_exact(factor, env);
        if (!part) return std::nullopt;
        acc = acc ? std::optional<Rational>(bmul(*acc, *part)) : part;
      }
      return acc;
    }
    
  }
  else if (is_kind(expr.type(), AlgebraicNodeType::Pow)) { {
      const auto args = expr.args();
      if (args.size() != 2 || args[1].type() != identity_of(NumericNodeType::Rational) ||
          !args[1].rational_value().is_integer() ||
          !args[1].rational_value().numerator().fits_long_long())
        return std::nullopt;
      return pow_at(args[0], args[1].rational_value().numerator().to_long_long(), env);
    }
    
  } else {
      return std::nullopt;
  
  }
}

// Igualdade NUMÉRICA exata em cada ponto: lado não avaliável ou valor divergente reprova
// (tolerância zero — aritmética de Integer arbitrário, mission_rules §7).
void check_pointwise(const Expression& left, const Expression& right,
                     const std::vector<std::map<std::string, Rational>>& points,
                     const std::string& description) {
  bool ok = true;
  for (const auto& point : points) {
    const auto lv = evaluate_exact(left, point);
    const auto rv = evaluate_exact(right, point);
    ok = ok && lv && rv && *lv == *rv;
  }
  check(ok, description);
}

std::map<std::string, Rational> point_xy(long long xv, long long yv) {
  return {{"x", Rational(xv)}, {"y", Rational(yv)}};
}

std::vector<Pt> points_x(const std::initializer_list<long long>& values) {
  std::vector<Pt> result;
  for (long long value : values) result.push_back(Pt{{"x", Rational(value)}});
  return result;
}

bool any_candidate_equivalent(const std::vector<Expression>& forms, const Expression& target) {
  for (const Expression& form : forms)
    if (equivalent(form, target)) return true;
  return false;
}

// --- Núcleo polinomial legado ------------------------------------------------------------------

// P05 e companhia: DegreeResult carrega TRÊS significados distintos (transcendental / zero / grau);
// nenhum grau pode ser fabricado. exponent de constante sem x é ausência explícita.
void test_degree_e_exponente() {
  const DegreeResult transcendental = degree(sin(X()) + X(), X());   // P05
  check(!transcendental.is_polynomial && transcendental.degree == -1,
        "P05: sin(x)+x nao e polinomio — flag honesta, sem grau fabricado");
  const DegreeResult cubic = degree(pow(X(), 3) + X(), X());
  check(cubic.is_polynomial && !cubic.is_zero && cubic.degree == 3,
        "degree(x^3+x, x) == 3");
  const DegreeResult zero = degree(number(0), X());
  check(zero.is_polynomial && zero.is_zero && zero.degree == -1,
        "polinomio zero eh declarado is_zero (grau invalido, nao zero magico)");
  check(!degree(sqrt(X()), X()).is_polynomial, "sqrt(x) tem expoente fraco: fora do dominio");
  check(exponent(pow(X(), 3) + X(), X()) == number(3), "exponent(x^3+x, x) == 3");
  // exponent() devolve std::optional<Expression>: ausência é nullopt, não Expression nulo.
  check(!exponent(number(7), X()).has_value(),
        "exponent de constante sem x: ausencia explicita (nullopt)");
}

// P01/P02 + semântica multivariada de "coeficiente": demais símbolos viram COEFICIENTE; ausência
// é NULL, não zero mágico; coefficient_rules publica uma regra por monômio.
void test_coeficientes_univariados() {
  const Expression polynomial = number(3) * pow(X(), 2) + number(2) * X() + number(1);
  check(coefficient(polynomial, X(), 2) == number(3), "P01: coeficiente de x^2 eh 3");
  const std::vector<Expression> list = coefficient_list(polynomial, X());
  check(list.size() == 3 && list[0] == number(1) && list[1] == number(2) && list[2] == number(3),
        "P02: coefficient_list(3x^2+2x+1, x) == [1, 2, 3]");
  check(coefficient(polynomial, X()) == number(2), "coefficient(..., x) == coeficiente de x^1");
  // coefficient() devolve std::optional<Expression>: ausência é nullopt, não Expression nulo.
  check(!coefficient(number(3) * pow(X(), 2) + number(1), X()).has_value(),
        "coeficiente ausente devolve nullopt, nao zero magico");
}

void test_coeficientes_multivariados() {
  const Expression mixed = X() * Y() + symbol("z") * X();
  const auto mixed_coeff = coefficient(mixed, X());
  check(mixed_coeff.has_value() && equivalent(mixed_coeff.value(), Y() + symbol("z")),
        "coefficient(xy+xz, x) == y+z (demais simbolos viram coeficiente)");
  const Expression rules_src = number(3) * pow(X(), 2) + number(2) * X() + number(1);
  const auto rules = coefficient_rules(rules_src);
  bool p01_rule = false;
  for (const CoefficientRule& rule : rules)
    if (rule.exponents == std::vector<long long>{2} && rule.coefficient == number(3)) p01_rule = true;
  check(rules.size() == 3 && p01_rule,
        "coefficient_rules: uma regra por monomio, expoentes alinhados à lista ordenada");
  check(coefficient_list(X() * Y(), X()).empty(),
        "lista de coeficientes multivariada declara ausencia (vazia)");
}

// E6-07/R30: agrupamento canônico preservando o sinal (check_pointwise confirma x=3 e x=-2).
// Fora do domínio polinomial a recusa é Classe R formal do contrato des12 §2.3; efeito colateral
// ASSUMIDO: (x²+1)/2 É polinômio sobre Q, logo collect passa a recolhê-lo.
void test_collect_formas_e_sinais() {
  const Expression grouped = collect(X() * Y() + symbol("z") * X(), X());
  check(equivalent(grouped, X() * (Y() + symbol("z"))),
        "E6-07: collect(x*y+x*z, x) agrupa os termos por x (diferença canônica)");
  check(equivalent(collect(X() + number(3) * X(), X()), number(4) * X()),
        "collect funde termos semelhantes: x+3x == 4x");
  const Expression negated = collect(-(pow(X(), 2) + number(1)), X());
  check(equivalent(negated, -(pow(X(), 2) + number(1))), "R30: collect preserva o sinal de -(x^2+1)");
  check_pointwise(negated, -(pow(X(), 2) + number(1)), {point_xy(3, 0), point_xy(-2, 0)},
                  "R30 numérico exato em x=3 e x=-2: o sinal sobrevive");
  const Expression fraction = approximate(Numeric{0.5}) * (pow(X(), 2) + number(1));
  check(collect(fraction, X()) == fraction,
        "Classe R: collect recusa forma não-polinomial (~0.5*(x^2+1)) e devolve a entrada");
  const Expression half_fraction = (pow(X(), 2) + number(1)) / number(2);
  check(equivalent(collect(half_fraction, X()), half_fraction),
        "collect((x^2+1)/2, x) recolhe — divisão por literal é aritmética em Q");
  check(terms_list(pow(X(), 3) + X()).size() == 2, "terms_list acha os dois termos somados");
  check(monomial_list(pow(X(), 3) + X()).size() == 2,
        "monomial_list lista os monômios não-constantes");
}

// P04/P03: quociente/resto com a distinção "resto zero é resposta legítima, não ausência";
// divisor não-polinomial e divisão por zero declaram par null consistente.
void test_divisao_polimonial() {
  const Expression quotient = polynomial_quotient(pow(X(), 2) + number(1), X() + number(1), X());
  const Expression remainder = polynomial_remainder(pow(X(), 2) + number(1), X() + number(1), X());
  check(equivalent(quotient, X() - number(1)), "P04: quociente de (x^2+1)/(x+1) eh x-1");
  check(remainder == number(2), "P04: resto de (x^2+1)/(x+1) eh 2");
  check(equivalent(polynomial_quotient(pow(X(), 3), X(), X()), pow(X(), 2)),
        "x^3 / x == x^2 (divisão exata)");
  check(polynomial_remainder(pow(X(), 3), X(), X()) == number(0),
        "resto ZERO eh resposta legítima (não ausência) quando a divisão é exata");
  check(polynomial_quotient(sin(X()), X(), X()).is_null() &&
            polynomial_remainder(sin(X()), X(), X()).is_null(),
// REVIEW(contract)[LIKELY]: the description says 'divisor nao-polinomial' but the call passes dividend sin(x) with divisor X(); expected the description to name the non-polynomial dividend.
        "divisor não-polinomial: par null consistente (ausência, nunca lixo)");
  check(polynomial_quotient(pow(X(), 2), number(0), X()).is_null(),
        "divisão por zero polinomial declara ausência");
  // try_apply_rewrite: functor ausente é nullopt tipado; a face Expression segue nula.
  const RewriteFunctor empty_functor;
  check(!try_apply_rewrite(empty_functor, X()) && apply_rewrite(empty_functor, X()).is_null(),
        "try_apply_rewrite/apply_rewrite: functor vazio -> nullopt / Expression() nulo");
  // Canal tipado aditivo: a face pura segue nula, o *_report nomeia a espécie.
  const FrontierReport qrep = polynomial_quotient_report(pow(X(), 3), X(), X());
  check(!qrep.failed() && equivalent(qrep.expression, pow(X(), 2)),
        "polynomial_quotient_report: x^3/x == x^2 em sucesso");
  const FrontierReport zrep = polynomial_quotient_report(pow(X(), 2), number(0), X());
  check(zrep.failed() && zrep.failure == FailureKind::InvalidArgument,
        "polynomial_quotient_report: divisor zero é InvalidArgument, não ausência muda");
  const FrontierReport nrep = polynomial_remainder_report(sin(X()), X(), X());
  check(nrep.failed() && nrep.failure == FailureKind::NotSupported,
        "polynomial_remainder_report: não-polinomial é NotSupported");
  const FrontierReport nullrep = polynomial_remainder_report(Expression(), X(), X());
  check(nullrep.failed() && nullrep.failure == FailureKind::InvalidArgument &&
            nullrep.reason == FailureDetail::NullExpression,
        "polynomial_remainder_report: entrada nula é InvalidArgument/NullExpression");
}

void test_gcd_poly() {
  check(equivalent(polynomial_gcd(pow(X(), 2) - number(1), pow(X(), 2) - number(2) * X() + number(1)),
                   X() - number(1)),
        "P03: gcd(x^2-1, x^2-2x+1) == x-1 (normalizado mônico)");
  check(equivalent(polynomial_gcd(pow(X(), 2), X()), X()), "gcd(x^2, x) == x");
  check(polynomial_gcd(sin(X()), X()).is_null(), "gcd com operando não-polinomial: ausência");
  // gcd(a, 0) == a (header), normalizado mônico; gcd(0, 0) == 0.
  check(equivalent(polynomial_gcd(add({X(), number(1)}), number(0)), add({X(), number(1)})),
        "gcd(x+1, 0) == x+1 (zero à direita)");
  check(equivalent(polynomial_gcd(number(0), add({X(), number(1)})), add({X(), number(1)})),
        "gcd(0, x+1) == x+1 (zero à esquerda)");
  check(equivalent(polynomial_gcd(number(0), number(0)), number(0)), "gcd(0, 0) == 0");
  // Coprimos: ausência de unidade consistente (unidade não é publicada em
  // nenhum domínio — x+1/x+2 e x+1/y+1 são ambas nulas na face pura).
  check(polynomial_gcd(add({X(), number(1)}), add({X(), number(2)})).is_null(),
        "gcd(x+1, x+2) nulo (coprimos, unidade não publicada)");
  check(polynomial_gcd(add({X(), number(1)}), add({Y(), number(1)})).is_null(),
        "gcd(x+1, y+1) nulo (coprimos, unidade não publicada)");
}

// [ALG-02] gcd paramétrico sobre Q(parâmetros)[x]: coeficientes em Fração canônica de átomos
// livres, normalização MÔNICA na variável principal, coprimos ⇒ null honesto (docs/TODO.md §INT-PAR).
void test_gcd_parametrico_alg02() {
  const Expression parameter = symbol("a");
  struct GcdCase { const char* label; Expression left; Expression right; };
  const std::vector<GcdCase> positivos = {
      {"gcd(x^2-a^2, x-a)", pow(X(), 2) - pow(parameter, 2), X() - parameter},
      {"gcd(3*(x-a), 2*(x-a))", number(3) * (X() - parameter), number(2) * (X() - parameter)},
      {"gcd(x^2-a^2, x^2-a*x)", pow(X(), 2) - pow(parameter, 2), pow(X(), 2) - parameter * X()},
  };
  for (const GcdCase& c : positivos)
    check(equivalent(polynomial_gcd(c.left, c.right), X() - parameter),
          std::string("ALG-02: ") + c.label + " == x-a (gcd mônico em x sobre Q(a)[x])");
  // a*x^2-a = a(x-1)(x+1): gcd com (x-1) é mônico x-1 (não x-a — o caso estava
  // errado na expectativa original; sonda 2026-12-31: polynomial_gcd devolve x-1).
  check(equivalent(polynomial_gcd(parameter * pow(X(), 2) - parameter, X() - number(1)),
                   X() - number(1)),
        "ALG-02: gcd(a*x^2-a, x-1) == x-1 (gcd mônico em x sobre Q(a)[x])");
  check(polynomial_gcd(pow(X(), 2) + number(1), X() - parameter).is_null(),
        "ALG-02: coprimos gcd(x^2+1, x-a) -> null (ausência honesta de gcd não trivial)");
  check(polynomial_gcd(pow(X(), 2) - pow(parameter, 2), X() - symbol("b")).is_null(),
        "ALG-02: parâmetros sem divisor comum gcd(x^2-a^2, x-b) -> null");
}

// --- Divisão paramétrica [ALG-05] --------------------------------------------------------------
// Símbolos livres extras entram como COEFICIENTES (gate "só x" relaxado via MonoKey/atom_key).
// DUPLA verificação: identidade euclidiana num = q·den + r por canonicalização + substituição
// racional EXATA nos parâmetros (tolerância zero).

void check_division_identity(const Expression& numerator, const Expression& denominator,
                             const Expression& quotient, const Expression& remainder,
                             const std::vector<Pt>& points, const std::string& description) {
  const Expression reconstructed = make_add({make_mul({quotient, denominator}), remainder});
  check(equivalent(reconstructed, numerator), description + " [identidade via canonicalização]");
  bool ok = true;
  for (const Pt& point : points) {
    const auto left = evaluate_exact(numerator, point);
    const auto right = evaluate_exact(reconstructed, point);
    ok = ok && left && right && *left == *right;
  }
  check(ok, description + " [avaliação racional EXATA — tolerância zero]");
}

void test_divisao_exata_parametrica_alg05() {
  const Expression pa = symbol("a");
  const Expression sq_diff = pow(X(), 2) - pow(pa, 2);
  const Expression linear = X() - pa;
  const Expression q1 = polynomial_quotient(sq_diff, linear, X());
  const Expression r1 = polynomial_remainder(sq_diff, linear, X());
  check(equivalent(q1, X() + pa), "ALG-05: quociente de (x^2-a^2)/(x-a) == x+a");
  check(r1 == number(0), "ALG-05: resto da divisão exata é 0 legítimo (não ausência)");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(5)}, {"a", Rational(3)}}},
                               Pt{{"x", Rational(-2)}, {"a", Rational(7)}},
                               Pt{{"x", Rational(1, 2)}, {"a", Rational(-4)}}};
  check_division_identity(sq_diff, linear, q1, r1, pts, "ALG-05: (x^2-a^2) = (x-a)*(x+a) + 0");
}

void test_divisao_resto_nao_nulo_alg05() {
  const Expression pb = symbol("b"), pc = symbol("c");
  const Expression cubic_plus_b = pow(X(), 3) + pb;
  const Expression x_minus_c = X() - pc;
  const Expression q2 = polynomial_quotient(cubic_plus_b, x_minus_c, X());
  const Expression r2 = polynomial_remainder(cubic_plus_b, x_minus_c, X());
  check(equivalent(q2, make_add({pow(X(), 2), pc * X(), pow(pc, 2)})),
        "ALG-05: quociente de (x^3+b)/(x-c) == x^2+c*x+c^2");
  check(equivalent(r2, make_add({pb, pow(pc, 3)})), "ALG-05: resto == b+c^3");
  const DegreeResult rem_degree = degree(r2, X());
  check(rem_degree.is_polynomial && !rem_degree.is_zero && rem_degree.degree == 0,
        "ALG-05: grau_x(resto)=0 < grau_x(divisor)=1 (contrato euclidiano)");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(4)}, {"b", Rational(2)}, {"c", Rational(-1)}}},
                               Pt{{"x", Rational(-3)}, {"b", Rational(5, 2)}, {"c", Rational(2)}}};
  check_division_identity(cubic_plus_b, x_minus_c, q2, r2, pts,
                          "ALG-05: (x^3+b) = (x-c)*(x^2+cx+c^2) + (b+c^3)");
}

void test_divisao_constante_alg05() {
  const Expression pa = symbol("a");
  const Expression doubled = number(2) * pa * pow(X(), 2) + number(4) * pa * X() + number(6);
  const Expression q3 = polynomial_quotient(doubled, number(2), X());
  const Expression r3 = polynomial_remainder(doubled, number(2), X());
  check(equivalent(q3, pa * pow(X(), 2) + number(2) * pa * X() + number(3)),
        "ALG-05: quociente de (2ax^2+4ax+6)/2 == a*x^2+2ax+3");
  check(r3 == number(0), "ALG-05: resto da divisão por constante inteira é 0");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(3)}, {"a", Rational(-5)}}},
                               Pt{{"x", Rational(-1, 3)}, {"a", Rational(7)}}};
  check_division_identity(doubled, number(2), q3, r3, pts, "ALG-05: 2ax^2+4ax+6 = 2*(ax^2+2ax+3)");
}

// Ausências honestas obrigatórias: a assinatura pública não transporta Assumptions; ausência >
// palpite condicional (líder anulável, divisor constante paramétrico, variável ausente, expoente
// fraco, aproximado NS-05 e divisor canonicamente zero).
void test_divisao_parametrica_adversarial_alg05() {
  const Expression pa = symbol("a"), pb = symbol("b");
  check(polynomial_quotient(pa * X() + pb, pa * X() - number(1), X()).is_null() &&
            polynomial_remainder(pa * X() + pb, pa * X() - number(1), X()).is_null(),
        "ALG-05 adversarial: divisor com líder 'a' anulável -> null honesto");
  check(polynomial_quotient(pa * pow(X(), 2), pa, X()).is_null(),
        "ALG-05 adversarial: divisor constante paramétrico 'a' -> null (a pode anular)");
  check(polynomial_quotient(pow(X(), 2) + number(1), X() + pa, Y()).is_null(),
        "ALG-05 adversarial: variável 'y' ausente do divisor -> null (domínio declarado não bate)");
  check(polynomial_quotient(sqrt(X()), X(), X()).is_null(),
        "ALG-05: sqrt(x) expoente fraco -> null (fora do domínio)");
  check(polynomial_remainder(approximate(Numeric{0.5}) * pow(X(), 2), X(), X()).is_null(),
        "ALG-05: coeficiente ~0.5 aproximado (NS-05) -> null (ausência, não arredondamento)");
  check(polynomial_quotient(pow(X(), 2) - pow(pa, 2), pa - pa, X()).is_null(),
        "ALG-05 regressão: divisor canonicamente zero (a-a) -> null");
}

// --- collect/coefficient paramétricos [ALG-04] --------------------------------------------------
// O comportamento auditado em docs/TODO.md §INT-PAR linhas 29–30 é DESIGN (corrigido na Fase 3);
// estes cenários PINAM o comportamento real atual como goldens de regressão.

void test_collect_coeficiente_parametrico_alg04() {
  const Expression pa = symbol("a"), pb = symbol("b");
  const Expression quad = pa * pow(X(), 2) + pb * X();
  const DegreeResult deg = degree(quad, X());
  check(deg.is_polynomial && !deg.is_zero && deg.degree == 2,
        "ALG-04: degree(a*x^2+b*x, x) == 2 apesar dos coeficientes simbólicos");
  // coefficient() devolve std::optional<Expression>: presença via has_value(), valor via .value().
  const auto coeff_x1 = coefficient(quad, X());
  check(coeff_x1.has_value() && equivalent(coeff_x1.value(), pb),
        "ALG-04: coefficient(a*x^2+b*x, x) == b (ordem default = x^1)");
  const auto coeff_x1_pos = coefficient(quad, X(), 1);
  check(coeff_x1_pos.has_value() && equivalent(coeff_x1_pos.value(), pb),
        "ALG-04: coefficient(..., x, 1) == b");
  const auto coeff_x2 = coefficient(quad, X(), 2);
  check(coeff_x2.has_value() && equivalent(coeff_x2.value(), pa),
        "ALG-04: coefficient(..., x, 2) == a (forma posicional com parâmetro)");
  check(!coefficient(quad, X(), 0).has_value(),
        "ALG-04: termo constante ausente em a*x^2+b*x -> nullopt, não zero fabricado");
  check(!coefficient(quad, X(), 3).has_value(), "ALG-04: ordem acima do grau -> ausência explícita");
  const std::vector<Pt> coeff_pts =
      {Pt{{"x", Rational(7)}, {"a", Rational(-3)}, {"b", Rational(5)}}};
  if (coeff_x2.has_value()) {
    check_pointwise(coeff_x2.value(), pa, coeff_pts,
                    "ALG-04 numérico: coeff(x^2) de a*x^2+b*x em a=-3,b=5,x=7 vale -3");
  } else {
    check(false, "ALG-04 numérico: coefficient(..., x, 2) deveria existir (ausência inesperada)");
  }
  check(coefficient_list(quad, X()).empty(),
        "ALG-04: coefficient_list(a*x^2+b*x, x) declara ausência (contrato univariado)");
}

void test_collect_parametrico_alg04() {
  const Expression pa = symbol("a"), pb = symbol("b");
  const Expression mixed = pa * pow(X(), 2) + pa * X() + pb * X();
  check(equivalent(collect(mixed, X()), pa * pow(X(), 2) + (pa + pb) * X()),
        "ALG-04: collect(a*x^2+a*x+b*x, x) == a*x^2+(a+b)*x (agrupamento por x)");
  check(equivalent(collect(pa * X() + pb * X(), X()), (pa + pb) * X()),
        "ALG-04: collect(a*x+b*x, x) == (a+b)*x (coeficientes paramétricos fundem)");
  check(equivalent(collect(pa * pow(X(), 2) + number(2) * pa * pow(X(), 2), X()),
                   number(3) * pa * pow(X(), 2)),
        "ALG-04: collect(a*x^2+2*a*x^2, x) == 3*a*x^2 (fusão numérica sobre átomo-symbol)");
  check(equivalent(collect((pa + pb) * X() - pb * X(), X()), pa * X()),
        "ALG-04: collect((a+b)*x-b*x, x) == a*x (cancelamento canônico paramétrico)");
  check(equivalent(collect(pa * X() + Y(), X()), pa * X() + Y()),
        "ALG-04: collect(a*x+y, x) preserva o termo livre y");
  check(equivalent(collect(pa / X(), X()), pa / X()),
        "ALG-04: collect(a/x, x) devolve a entrada (não-polinomial, identidade honesta)");
  const std::vector<Pt> pts = {Pt{{"x", Rational(2)}, {"a", Rational(3)}, {"b", Rational(-1)}},
                               Pt{{"x", Rational(-5)}, {"a", Rational(1)}, {"b", Rational(4)}}};
  check_pointwise(collect(mixed, X()), pa * pow(X(), 2) + (pa + pb) * X(), pts,
                  "ALG-04 numérico exato: collect agrupa sem alterar valores em 2 pontos");
}

// --- Together / Apart (A05, A06, RF-06) ---------------------------------------------------------
// A assertion 'equivalent-on-original-domain' do CSV vira igualdade numérica exata nos pontos do
// domínio comum. Recusas estruturais são identity-by-refusal formal (Classe R des12 §2.1); o canal
// melhor para quem precisa de domínio é GuardedExpression/cancel_with_domain.
void test_together_apart() {
  const Expression combined = together(number(1) / X() + number(1) / Y());
  const Expression target = (X() + Y()) / (X() * Y());          // A05: (x+y)/(xy)
  check_pointwise(combined, target,
                  {point_xy(2, 3), point_xy(3, 7), point_xy(5, -2), point_xy(1, 1)},
                  "A05/RF-04: together(1/x+1/y) == (x+y)/(xy) em todo domínio comum");
  check(together(number(1) / (number(1) / X())) == X(), "RF-06: 1/(1/x) achata para x");
  const Expression simple = number(1) / (X() * (X() + number(1)));
  const Expression decomposed = apart(simple, X());
  const Expression ref = number(1) / X() - number(1) / (X() + number(1));
  const std::vector<Pt> samples = {{Pt{{"x", Rational(2)}}}, {Pt{{"x", Rational(-3)}}},
                                   {Pt{{"x", Rational(1, 2)}}}, {Pt{{"x", Rational(7)}}}};
  check_pointwise(decomposed, ref, samples, "A06: apart(1/(x(x+1))) == 1/x - 1/(x+1) exato");
  check(apart(simple) == decomposed, "apart sem variável detecta a única variável e coincide");
}

// [C-F20 FU] fu: soma de frações de nível superior sobre denominador comum,
// sem cancelamento; guarda de domínio via fu_with_domain.
void test_fu() {
  const Expression sum = number(1) / X() + number(1) / Y();
  check_pointwise(fu(sum), (X() + Y()) / (X() * Y()),
                  {point_xy(2, 3), point_xy(3, 7), point_xy(5, -2)},
                  "[C-F20 FU] fu(1/x+1/y) == (x+y)/(xy) em domínio comum");
  check(fu(sum) == together(sum), "[C-F20 FU] fu coincide com together neste padrão");
  const Expression weighted = number(2) / (X() + number(1)) + number(1) / (X() - number(1));
  check_pointwise(fu(weighted), (number(3) * X() - number(1)) / (pow(X(), 2) - number(1)),
                  {point_xy(2, 0), point_xy(3, 0), point_xy(-2, 0)},
                  "[C-F20 FU] fu(2/(x+1)+1/(x-1)) == (3x-1)/(x^2-1)");
  check(fu(X() + Y()) == X() + Y(), "[C-F20 FU] sem frações: identidade honesta");
  check(fu(number(1) / X() + Y()) == number(1) / X() + Y(),
        "[C-F20 FU] só uma fração: identidade honesta (mínimo duas)");
  check(fu(Expression()) == Expression(), "[C-F20 FU] entrada nula entra e sai nula");
  const GuardedExpression guarded = fu_with_domain(sum);
  check(guarded.expression == fu(sum) && guarded.conditions.has_nonzero(X()) &&
            guarded.conditions.has_nonzero(Y()),
        "[C-F20 FU] fu_with_domain publica Nonzero(x) e Nonzero(y) junto da forma");
  const GuardedExpression plain = fu_with_domain(X() + Y());
  check(plain.expression == X() + Y() && plain.conditions.items().empty(),
        "[C-F20 FU] sem reescrita: fu_with_domain sem condições inventadas");
  bool candidate_present = false;
  for (const Expression& form : candidate_forms(sum, Assumptions{}, SimplifyOptions{}))
    if (form == fu(sum)) candidate_present = true;
  check(candidate_present, "[C-F20 FU] forma juntada aparece em candidate_forms (candidata)");
// REVIEW(contract)[LIKELY]: only != fu(sum) is asserted, so any other simplify result (including a wrong one) passes; expected a pin of the actual simplify form claimed by the comment.
  check(simplify(sum) != fu(sum),
        "[C-F20 FU] simplify(1/x+1/y) segue na forma Pow(-1) por custo (contrato C-F21)");
}

void test_together_apart_recusas() {
  const Expression irreducible = number(1) / (pow(X(), 2) + number(1));
  check(apart(irreducible, X()) == irreducible,
        "Classe R: apart recusa denominador quadrático irredutível (gap documentado)");
  const Expression multivariate = number(1) / (X() * Y());
  check(apart(multivariate, X()) == multivariate,
        "apart não resolve factorização multivariada: identidade honesta");
  check_pointwise(apart(pow(X(), 2) + number(1), X()), pow(X(), 2) + number(1),
                  {point_xy(4, 0)}, "apart de polinômio próprio mantém a forma");
}

// --- Cancel + domínio (A07, RF-01/02/03/07, D01/S05) --------------------------------------------
// GuardedExpression carrega Assumptions: 'x != 1' vira Nonzero(x-1) — a restrição viaja JUNTO da
// forma, exatamente como o header declara.
void test_cancel_forms() {
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  check(equivalent(cancel(fraction), X() + number(1)), "A07/RF-01: cancel((x^2-1)/(x-1)) == x+1");
  check_pointwise(cancel(fraction), X() + number(1), points_x({5, -4}),
                  "A07 numérico exato fora do polo: o valor coincide com x+1");
  check(cancel((number(2) * X() + number(2)) / (X() + number(1))) == number(2),
        "cancel absorve conteúdo: (2x+2)/(x+1) == 2");
}

void test_domain_guards() {
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  const GuardedExpression guarded = cancel_with_domain(fraction);
  check(equivalent(guarded.expression, X() + number(1)),
        "A07: cancel_with_domain devolve a forma simplificada x+1");
  bool nonzero_x_minus_1 = false;
  for (const Assumption& item : guarded.conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, X() - number(1)))
      nonzero_x_minus_1 = true;
  check(nonzero_x_minus_1, "A07/RF-01: a condição Nonzero(x-1) viaja no GuardedExpression");
  bool has_guard = false;
  for (const DomainRestriction& restriction : domain_restrictions(fraction))
    if (expr_equal(restriction.condition, cond_not_equal(X(), number(1)))) has_guard = true;
  check(has_guard, "A07: domain_restrictions reporta explicitamente x != 1");
}

// D01/S05: x/x NÃO vale 1 em todo domínio — o witness x != 0 é reportável; simplify SEM hipóteses
// mantém x/x; refine só cancela sob Nonzero declarado; sem hipótese nada de guard inventado.
void test_domain_guards_x_over_x() {
  bool zero_guard = false;
  for (const DomainRestriction& restriction : domain_restrictions(X() / X()))
    if (expr_equal(restriction.condition, cond_not_equal(X(), number(0)))) zero_guard = true;
  check(zero_guard, "D01/S05: x/x carrega o witness de domínio x != 0");
  check(simplify(X() / X()) == (X() / X()),
        "S05: simplify SEM hipóteses mantém x/x (nenhuma validade nova silenciosa)");
  check(refine(X() / X(), assumptions({nonzero(X())})) == number(1),
        "RF-02/03: sob Nonzero(x), o cancelamento entra e x/x == 1");
  check(refine(X() / X(), Assumptions()) == (X() / X()),
        "refine sem hipótese: ausência honesta, nada de guard inventado nem cancelado");
}

// F4/F5: condições de domínio registradas E pipeline expand∘factor∘simplify não-vazio. GAP F4
// fixado: substitute/simplify tomam Expression puro — o guard não tem onde chegar a jusante.
void test_gr_f4_f5_pipeline_nao_vazio() {
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  const GuardedExpression guarded = cancel_with_domain(fraction);
  check(!guarded.conditions.items().empty(),
        "gr-F4: cancel_with_domain SEMPRE registra restrição (stub antigo devolvia vazio)");
  check(substitute(guarded.expression, X(), number(2)) == substitute(X() + number(1), X(), number(2)),
        "GAP F4 fixado: consumidor a jusante recebe só a expressão; condição viaja à mão");
  const Expression cubed = pow(make_add({X(), number(1)}), 3);
  const Expression expanded = expand(cubed);
  check(expanded != cubed, "gr-F5: expand REALMENTE expande (x+1)³ — pipeline não fecha por vacuidade");
  check(equivalent(simplify(expanded), expanded) && expand(factor(expanded)) == expanded,
        "gr-F5: simplify preserva o valor e expand(factor(p))==p para polinômio concreto");
  const Expression difference = pow(make_add({X(), Y()}), 2) - pow(Y(), 2);
  const Expression factored = factor(difference);
  check(!factored.is_null() && factored != difference,
        "gr-F5: factor devolve forma diferente da entrada (não-muda em silêncio)");
}

// --- Simplify: S01 + corpus de folding (expression_simplify_tests portado) -----------------------
// Cada assert valida VALOR/FORMA canônica, não fidelidade de stub.
void test_simplify_foldings_aritmetica() {
  check(simplify(X() + number(0)) == X(), "x+0 == x");
  check(simplify(number(0) * X()) == number(0), "0*x == 0");
  check(simplify(number(1) * X()) == X(), "1*x == x");
  check(simplify(pow(X(), number(1))) == X(), "x^1 == x");
  check(simplify(number(2) + number(3)) == number(5), "folding: 2+3 == 5");
  check(simplify(number(2) - number(3)) == number(-1), "folding: 2-3 == -1");
  check(simplify(-(number(-1))) == number(1), "folding: -(-1) == 1");
  check(simplify(pow(pow(X(), 2), 3)) == pow(X(), 6), "(x^2)^3 == x^6");
  check_pointwise(simplify(number(2) * X() * (number(4) * X())), number(8) * pow(X(), 2),
                  points_x({3}), "(2x)(4x) == 8x^2 valor exato em x=3");
  check(equivalent(simplify(number(3) * X() * X()), number(3) * pow(X(), 2)),
        "3*x*x == 3x^2 por equivalência canônica");
}

// [DEC-09=A docs/TODO.md §DEC-09] Pins do expoente zero: simplify dobra x^0 -> 1 (medido
// contra build/libsymmath.a), com e sem nonzero(x) declarado.
void dec09_simplify_foldings_pins() {
  check(simplify(pow(X(), number(0))) == number(1), "DEC-09=A: simplify(x^0) == 1 (sem hypothesis)");
  check(simplify(pow(X(), number(0)), assumptions({nonzero(X())})) == number(1),
        "DEC-09=A: simplify(x^0, nonzero(x)) == 1");
}

// Candidatas 'integration-pending': exercitam o parceiro algebra-expand-factor (A01/A02/A03);
// cada forma equivalente deve existir na lista de candidatas. abs(x) permanece sem hipóteses.
void test_simplify_candidatas_integration_pending() {
  const auto expanded_forms = candidate_forms((X() + number(1)) * (X() + number(2)),
                                              Assumptions(), SimplifyOptions{});
  check(any_candidate_equivalent(expanded_forms, pow(X(), 2) + number(3) * X() + number(2)),
        "integration-pending/A01: candidata equivalente a x^2+3x+2 existe na lista");
  const auto binomial_forms = candidate_forms(pow(X() + number(1), 3), Assumptions(),
                                              SimplifyOptions{});
  check(any_candidate_equivalent(binomial_forms,
                                 pow(X(), 3) + number(3) * pow(X(), 2) + number(3) * X() + number(1)),
        "integration-pending/A02: candidata equivalente ao binômio expandido existe");
  const auto factored_forms = candidate_forms(pow(X(), 2) - number(5) * X() + number(6),
                                              Assumptions(), SimplifyOptions{});
  check(any_candidate_equivalent(factored_forms, (X() - number(2)) * (X() - number(3))),
        "integration-pending/A03: candidata fatorada (x-2)(x-3) existe na lista");
  check(simplify(abs(X())) == abs(X()),
        "sem hipóteses abs(x) permanece (|x| != x em geral — honestidade)");
}

void test_simplify_identidades() {
  check(simplify(X() + X() + number(2) * X()) == number(4) * X(),
        "S01: x+x+2*x -> 4*x (forma canônica coletada)");
  // Sign e Abs sobre bases distintas não fundem, mesmo com nonzero(x):
  // |y|^-1 * Sign(x) permanece intacto (ordem Abs antes de Sign).
  const Expression sign_abs_distintas =
      make_mul({make_pow(make_fn(FnKind::Abs, {Y()}), number(-1)),
                make_fn(FnKind::Sign, {X()})});
  check(simplify(sign_abs_distintas, assumptions({nonzero(X())})) == sign_abs_distintas,
        "simplify(|y|^-1*Sign(x), nonzero(x)) intacto (bases distintas)");
  // Controle: mesma base com guarda dobrar para x^-1.
  const Expression sign_abs_mesma =
      make_mul({make_pow(make_fn(FnKind::Abs, {X()}), number(-1)),
                make_fn(FnKind::Sign, {X()})});
  check(expr_equal(simplify(sign_abs_mesma, assumptions({nonzero(X())})), make_pow(X(), number(-1))),
        "simplify(|x|^-1*Sign(x), nonzero(x)) == x^-1 (mesma base)");
  // log|(x+1)/(x-1)| sem prova de |x| < 1: full_simplify preserva log|·|,
  // não vira 2*arctanh(x) (ramo principal ganha parte imaginária p/ |x| >= 1).
  const Expression log_quotiente =
      make_fn(FnKind::Log,
              {make_fn(FnKind::Abs,
                       {make_mul({add({X(), number(1)}),
                                  make_pow(add({X(), number(-1)}), number(-1))})})});
  check(full_simplify(log_quotiente) == log_quotiente,
        "full_simplify(log|(x+1)/(x-1)|) intacto (sem cota |x|<1 provada)");
  dec09_simplify_foldings_pins();
  test_simplify_foldings_aritmetica();
  test_simplify_candidatas_integration_pending();
}

// Transformação identidade como função livre (RewriteFunctor{fn, ctx}): um lambda não
// converte para vector<RewriteFunctor>; a face sem captura vira apenas `call`.
Expression identity_rewrite(__attribute__((unused)) const Expression& expression,
                            __attribute__((unused)) void* context) {
  return expression;
}

// Critério injetável, determinismo C1, cortes por orçamento e presets por escopo.
void test_candidatos_presets_escopo() {
  check(std::string(transformation_scope_name(TransformationScope::Automatic)) == "automatic",
        "escopo Automatic tem nome diagnosticável");
  check(!default_transformations(TransformationScope::Automatic).empty(),
        "preset Automatic agora traz transformações REAIS (não mais vazio de stub)");
  check(default_transformations(TransformationScope::Extended).size() >
            default_transformations(TransformationScope::Automatic).size(),
        "preset Extended é o superset usado por full_simplify");
}

void test_candidatos_ordem_limites() {
  const Expression source = X() + X() + number(2) * X();
  const auto first = candidate_forms(source, Assumptions(), SimplifyOptions{});
  const auto second = candidate_forms(source, Assumptions(), SimplifyOptions{});
// REVIEW(defect)[LIKELY]: first.front() is accessed without checking first is non-empty after the preceding check only records a failure; expected a size guard, otherwise .front() on an empty vector is UB.
  check(first.size() == second.size() && first.front() == second.front(),
        "geração de candidatas é determinística (contrato C1)");
  check(!first.empty() && first.front() == number(4) * X(),
        "candidatas ordenadas por custo crescente; a melhor vence o critério");
  const Expression canonical = number(4) * X();
  check(best_candidate(canonical, Assumptions(), SimplifyOptions{}) == canonical,
        "sem forma melhor, a entrada vence (nada de reordenação arbitrária)");
  SimplifyOptions tight;
  tight.limits.max_nodes = 4;
  check(candidate_forms((X() + number(1)) * (X() + number(2)), Assumptions(), tight).size() == 1,
        "limites cortam candidatas acima do orçamento de nós");
  SimplifyOptions custom;
  // [ROM-PAS-2] Migracao da face de transformacoes: a lista propria agora e vector<RewriteFunctor>
  // (funcao livre + contexto opaco) em vez de vector<ExprFunction>. Semantica preservada: uma
  // identidade como unica transformacao nao produz candidata nova, logo o preset e substituido.
  custom.transformations = {RewriteFunctor{&identity_rewrite, nullptr}};
  check(simplify(pow(X() + number(1), 3), Assumptions(), custom) == pow(X() + number(1), 3),
        "lista própria de transformações SUBSTITUI o preset (opções viajam puras)");
  SimplifyOptions leafy;
  leafy.cost = leaf_count_cost();
  check(best_candidate(source, Assumptions(), leafy) == number(4) * X(),
        "critério alternativo (leaf count) também escolhe 4*x");
}

// Refine sob hipóteses (S03/S04/RF-07): regras seguras só quando declaradas.
void test_refine_hipoteses() {
  check(refine(abs(X()), assumptions({positive(X())})) == X(), "S03: refine(abs(x), positive(x)) == x");
  check(refine(sqrt(pow(X(), 2)), assumptions({positive(X())})) == X(),
        "S04: refine(sqrt(x^2), positive(x)) == x");
  check(refine(sqrt(pow(X(), 2)), Assumptions()) == sqrt(pow(X(), 2)),
        "sem positive(x), sqrt(x^2) == |x| != x: a hypothesis é OBRIGATÓRIA");
  check(refine(abs(X()), Assumptions()) == abs(X()),
        "refine sem hipóteses não inventa simplificação");
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  check(refine(fraction, assumptions({nonzero(X() - number(1))})) == (X() + number(1)),
        "RF-07: sob Nonzero(x-1), refine reduz (x^2-1)/(x-1) para x+1");
  check(refine(fraction, Assumptions()) != (X() + number(1)),
        "RF-01 sem hipótese: a forma NÃO pode perder a restrição de domínio");
}

// ROAD-001 (triagem roadmap v0.4 §2.1): sqrt(x·x) → x sob positive(x) na forma PRODUTO. Esperado
// construído POR DEFINIÇÃO (x>0 ⇒ raiz principal de x² é x), nunca da saída do motor; recusas
// honestas entram como igualdade com a entrada.
void test_refine_produto_quadrado_road001() {
  check(refine(sqrt(X() * X()), assumptions({positive(X())})) == X(),
        "R01: refine(sqrt(x*x), positive(x)) == x (forma produto)");
  check(refine(sqrt(Y() * Y()), assumptions({positive(Y())})) == Y(),
        "R02: outra variável — a família, não só o caso pinado");
  check(refine(number(2) * sqrt(X() * X()), assumptions({positive(X())})) == number(2) * X(),
        "R03: escala por fora — 2·sqrt(x*x) = 2x sob positive(x)");
  check(refine(sqrt(X() * X()), Assumptions()) == sqrt(X() * X()),
        "R04 sem positive(x): permanece a entrada (o certo seria |x| — ausência honesta)");
  check(refine(sqrt(X() * Y()), assumptions({positive(X()), positive(Y())})) == sqrt(X() * Y()),
        "R05 produto não-quadrado perfeito: recusa honesta");
  check(refine(sqrt(X() * X() * X()), assumptions({positive(X())})) == sqrt(X() * X() * X()),
        "R06 expoente ímpar não colapsa — recusa honesta");
}

// T02/COR-03 (D7): inteiro grande atravessa n_evaluate EXATO — a politicização numérica
// nunca contamina Rational com double, mesmo fora do intervalo de long long.
void test_avaliacao_numerica_grande_d7() {
  const Integer big = Integer::from_decimal("12345678901234567890123456789");
  const Expression square = n_evaluate(mul({number(big), number(big)}));
  check(square.type() == identity_of(NumericNodeType::Rational) && !is_approximate(square),
        "big·big permanece Rational (sem decimal — D29)");
  check(square == number(big * big), "independente: big·big == big*big calculado à parte");
  check(n_evaluate(pow(number(big), N(2)) - mul({number(big), number(big)})) == number(0),
        "big²−big² = 0 EXATO via n_evaluate (tolerância zero, mission §7)");
}

}  // namespace

namespace {

// --- DEC-01(B): rational_equivalent ----------------------------------------------------------
// Prova por FUNÇÃO RACIONAL no domínio comum, com restrições publicadas; dupla verificação —
// (i) TRUE pelo canal guardado e (ii) avaliação numérica EXATA nos pontos racionais definidos.
// D01/D04 permanecem NÃO-provados no equivalent() BOOL público (pinado em core_integrity_test);
// este canal é porta ADICIONAL, nunca substituição.
void test_rat_equiv_directas_a05_a06() {
  // A05: PROVADO publicamente pela primeira vez (COR-04 destravado).
  const Expression lhs = number(1) / X() + number(1) / Y();
  const Expression rhs = (X() + Y()) / (X() * Y());
  const auto a05 = rational_equivalent(lhs, rhs);
  check(a05 && expr_equal(a05->expression, lhs),
        "A05: 1/x+1/y ≡ (x+y)/(xy) provado pelo canal racional-guardado");
  check(a05 && a05->conditions.has_nonzero(X()) && a05->conditions.has_nonzero(Y()),
        "A05: o dominio comum é publicado — Nonzero(x) e Nonzero(y) viajam na condicao");
  check_pointwise(lhs, rhs,
                  {point_xy(2, 3), point_xy(-5, 2), point_xy(1, 7), point_xy(3, -4)},
                  "A05 segunda verificação: avaliação exata coincide em pontos racionais definidos");
  // A06: vale fora dos polos x ∈ {0, −1}; Nonzero(x)/Nonzero(x+1) publicados.
  const Expression a06_lhs = number(1) / (X() * (X() + number(1)));
  const Expression a06_rhs = number(1) / X() - number(1) / (X() + number(1));
  const auto a06 = rational_equivalent(a06_lhs, a06_rhs);
  check(a06 && a06->conditions.has_nonzero(X()) && a06->conditions.has_nonzero(X() + number(1)),
        "A06: prova vale fora dos polos; Nonzero(x) e Nonzero(x+1) são publicados");
  check_pointwise(a06_lhs, a06_rhs,
                  {Pt{{"x", Rational(2)}}, Pt{{"x", Rational(-3)}},
                   Pt{{"x", Rational(1, 2)}}, Pt{{"x", Rational(7)}}},
                  "A06 segunda verificação: apart/cancel independente coincide em pontos exatos");
}

void test_rat_equiv_dominio_d01_d04() {
  // A07 no canal novo: a cancelação publica a restrição original como condição.
  const Expression fraction = (pow(X(), 2) - number(1)) / (X() - number(1));
  const auto a07 = rational_equivalent(fraction, X() + number(1));
  check(a07 && a07->conditions.has_nonzero(X() - number(1)),
        "A07/RF-01: (x^2-1)/(x-1) ≡ x+1 sob a condição Nonzero(x-1) publicada");
  check_pointwise(fraction, X() + number(1), points_x({5, -4}),
                  "A07 segunda verificação: valores coincidem fora do polo x=1");
  // D01 no canal guardado: x/x ≡ 1 COMO FUNÇÃO RACIONAL com Nonzero(x) publicado; o BOOL segue false.
  const auto d01 = rational_equivalent(X() / X(), number(1));
  check(d01 && d01->conditions.has_nonzero(X()),
        "D01-canal-novo: x/x ≡ 1 é provado NO DOMINIO COMUM com Nonzero(x) publicado");
  check(!equivalent(X() / X(), number(1)),
        "D01-BOOL intacto: equivalent() público continua sem prova (contrato estrito)");
  // D04: 0·(1/x) ≡ 0 só sob x≠0 — a restrição nunca some.
  const auto d04 = rational_equivalent(mul({number(0), number(1) / X()}), number(0));
  check(d04 && d04->conditions.has_nonzero(X()),
        "D04-canal-novo: 0*(1/x) ≡ 0 vale no domínio comum com Nonzero(x) publicado");
  check(!equivalent(mul({number(0), number(1) / X()}), number(0)),
        "D04-BOOL intacto: equivalent() público não deixa o zero absorver 1/x");
}

void test_rat_equiv_ausencias_dec01() {
  check(!rational_equivalent(approximate(Numeric{0.5}), rational(1, 2)),
        "NS-05 ausente: Numeric aproximado está fora do domínio racionalizável");
  check(!rational_equivalent(Expression{}, number(1)) &&
            !rational_equivalent(number(1), Expression{}),
        "entrada malformada (Expressão nula) vira ausência explícita, sem exceção");
  check(!rational_equivalent(number(1) / X(), number(1) / (X() + number(1))),
        "funções genuinamente distintas: 1/x vs 1/(x+1) NÃO são provadas (ausência)");
  check(!rational_equivalent(pow(sin(X()), 2) + pow(cos(X()), 2), number(1)),
        "identidade transcendental (sen²+cos²≡1) exige trig_identities — ausência aqui");
  // Átomos opacos entram no canon: s/s≡1 é SOUND sobre o átomo s=sin(x); a nulabilidade do próprio
  // átomo é justamente a condição publicada.
  const auto opaque = rational_equivalent(sin(X()) / sin(X()), number(1));
  check(opaque && opaque->conditions.has_nonzero(sin(X())),
        "átomo opaco: sin(x)/sin(x) ≡ 1 sob Nonzero(sin(x)) — domínio publicado, não silencioso");
  // Premissa do chamador entra na conjunção SEM duplicar a restrição detectada (dedup).
  const auto under_premise =
      rational_equivalent(X() / X(), number(1), assumptions({nonzero(X())}));
  check(under_premise && under_premise->conditions.size() == 1 &&
            under_premise->conditions.has_nonzero(X()),
        "premissas propagam sem duplicação: condições = premissa ∪ restrições (dedup)");
}

// --- Canal guardado [DEC-05 fase 1 / COR-05] ---------------------------------------------------
// substitute/simplify ACEITAM GuardedExpression, CONSUMEM as condições e REPROPAGAM a restrição
// na saída. Cada golden leva dupla verificação: conteúdo REAL das condições + contraste numérico-
// exato ou com o caminho sem hypothesis.
Expression cor05_fraction() {
  return (pow(X(), 2) - number(1)) / (X() - number(1));
}

void test_cor05_substitute_viaja() {
  const GuardedExpression guarded = cancel_with_domain(cor05_fraction());   // {x+1, Nonzero(x-1)}
  const GuardedExpression moved = substitute(guarded, X(), Y());
  check(moved.expression == (Y() + number(1)), "COR-05: substitute aplica la forma y+1");
  check(moved.conditions.has_nonzero(Y() - number(1)),
        "COR-05(i): Nonzero(x-1) se repropaga como Nonzero(y-1) bajo x->y");
  // Independente: valor exato em ponto permitido coincide entre forma substituída e fração original.
  const auto moved_value = evaluate_exact(moved.expression, {{"y", Rational(4)}});
  const auto origin_value = evaluate_exact(cor05_fraction(), {{"x", Rational(4)}});
  check(moved_value && origin_value && *moved_value == *origin_value && *moved_value == Rational(5),
        "COR-05(ii): y=4 da exactamente 5 — igual que (x^2-1)/(x-1) en x=4");
  // Contraste: o caminho puro produz a mesma forma e NÃO tem onde porter o domínio.
  const Expression bare = substitute(cancel(cor05_fraction()), X(), Y());
  check(expr_equal(bare, moved.expression),
        "COR-05 contraste: el camino puro produce la misma forma y NO puede portar el dominio");
}

void test_cor05_substitute_adversarial() {
  const GuardedExpression banned = substitute(cancel_with_domain(cor05_fraction()), X(), number(1));
  check(banned.expression.is_null() && banned.conditions.empty(),
        "COR-05 adversarial: x=1 bajo Nonzero(x-1) => ausencia explicita (Nonzero(0) colapsa)");
  const GuardedExpression renamed =
      substitute(GuardedExpression{cancel(X() / X()), assumptions({nonzero(X())})}, X(), Y());
  check(renamed.expression == number(1) && renamed.conditions.has_nonzero(Y()),
        "COR-05: x/x bajo Nonzero(x) conserva Nonzero(y) tras x->y");
  const GuardedExpression inverted =
      substitute(GuardedExpression{X() / X(), assumptions({nonzero(X())})}, X(), number(1) / Y());
  check(inverted.conditions.has_nonzero(Y()),
        "COR-05: x->1/y registra Nonzero(y) del denominador nuevo en la salida");
}

void test_cor05_simplify_consume() {
  const GuardedExpression raw{cor05_fraction(), assumptions({nonzero(X() - number(1))})};
  const GuardedExpression simplified = simplify(raw);
  check(equivalent(simplified.expression, X() + number(1)),
        "COR-05: simplify consume Nonzero(x-1) como premisa y admite el cancelamento");
  check(simplified.conditions.has_nonzero(X() - number(1)),
        "COR-05(i): el witness Nonzero(x-1) viaja hasta la salida de simplify");
  // O witness sobrevive a um SEGUNDO estágio guardado (rename x→z): não se descarta na cadeia.
  const GuardedExpression chained = substitute(simplified, X(), symbol("z"));
  check(chained.conditions.has_nonzero(symbol("z") - number(1)),
        "COR-05(i): Nonzero viaja por dos estagios guardados seguidos (rename x->z)");
}

void test_cor05_simplify_adversarial() {
  // Guard SEM condição ⇒ cancelamento vedado (S05/D01), mas a saída PUBLICA o denominador-testemunho.
  const GuardedExpression unsimplified = simplify(GuardedExpression{cor05_fraction(), Assumptions()});
  check(!expr_equal(unsimplified.expression, X() + number(1)),
        "COR-05 adversarial: sin hypothesis simplify NO publica x+1 (S05 intacto)");
  bool denominator_published = false;
  for (const Assumption& item : unsimplified.conditions.items())
    if (item.kind == PredicateKind::Nonzero && !item.subject.is_null()) denominator_published = true;
  check(denominator_published,
        "COR-05: incluso la forma no-cancelada publica su denominador en la salida");
  check(!equivalent(X() / X(), number(1)), "D01-BOOL intacto tras COR-05");
  check(!equivalent(mul({number(0), number(1) / X()}), number(0)), "D04-BOOL intacto tras COR-05");
  // GAP honesto fixado: consumidores PUROS a jusante (expand/compose/apply) não recebem o guard —
  // transporte end-to-end é FASE 2 de DEC-05 (não se finge suporte).
  const Expression dropped = expand(cancel_with_domain(cor05_fraction()).expression);
  check(expr_equal(dropped, make_add({number(1), X()})),
        "GAP fijado (DEC-05 fase 2): expand sobre .expression recibe solo la forma pura");
}

// --- [COR-02] Fronteira: quando a operação NÃO decide, o canal tem que DIZER isso --------------
// collect() com variável que não canonicaliza a um átomo devolve AUSÊNCIA (alinhando com as irmãs
// coefficient()/exponent()); simplify/full_simplify/best_candidate sob ResourceLimits que CORTOU
// candidatas devolvem ausência em vez da entrada disfarçada. A política anterior ("identidade
// honesta": a/x, apart/factor fora do domínio) NÃO muda.
Expression parametric_polynomial() {
  return mul({symbol("a"), pow(X(), 2)}) + mul({symbol("b"), X()});   // a·x² + b·x
}

void test_cor02_collect_variavel_invalida() {
  const Expression polynomial = parametric_polynomial();
  check(collect(polynomial, X() + number(1)).is_null(),
        "COR-02: collect quanto a x+1 ⇒ AUSÊNCIA (antes identidade muda; coefficient já devolvia null)");
  check(collect(polynomial, list({X()})).is_null(),
        "COR-02: collect quanto a uma LISTA ⇒ AUSÊNCIA determinística");
  check(collect(polynomial, Expression()).is_null(),
        "COR-02: variável nula ⇒ AUSÊNCIA (mesma política das irmãs)");
  // CONTROLE 1: variável atômica continua COLETANDO (nenhuma regressão funcional).
  const Expression gathered = collect(polynomial, X());
  check(!gathered.is_null() && equivalent(gathered, polynomial) && terms_list(gathered).size() == 2,
        "COR-02 controle: collect(a·x²+b·x, x) segue agrupando por x (equivalente, 2 termos)");
  // CONTROLE 2 (independente): avaliação racional EXATA em pontos — nada numérico foi perdido.
  bool points_exact = true;
  for (const Pt& point : std::vector<Pt>{Pt{{"x", Rational(3)}, {"a", Rational(2)}, {"b", Rational(-1)}},
                                         Pt{{"x", Rational(-2)}, {"a", Rational(1)}, {"b", Rational(5)}}}) {
    const auto collected_value = evaluate_exact(gathered, point);
    const auto original_value = evaluate_exact(polynomial, point);
    points_exact = points_exact && collected_value && original_value &&
                   *collected_value == *original_value;
  }
  check(points_exact, "COR-02 controle nº2: collect preserva o VALOR em pontos racionais exatos");
  check(collect(symbol("a") / X(), X()) == symbol("a") * pow(X(), -1),
        "PIN intacto: collect(a/x, x) continua devolvendo a identidade ('identidade honesta')");
}

void test_cor02_simplify_truncamento_mascarado() {
  const Expression source = pow(X() + number(1), number(8));
  SimplifyOptions tight;
  tight.limits.max_nodes = 6;   // orçamento que CORTA candidatas (medido: 4 → 2 formas)
  check(candidate_forms(source, Assumptions{}, tight).size() <
            candidate_forms(source, Assumptions{}, SimplifyOptions{}).size(),
        "evidência do corte: o orçamento REALMENTE derruba candidatas (API de lista segue pinada)");
  check(simplify(source, Assumptions{}, tight).is_null(),
        "COR-02: simplify com busca truncada ⇒ AUSÊNCIA, nunca a entrada como resposta final");
  check(full_simplify(source, Assumptions{}, tight).is_null() &&
            best_candidate(source, Assumptions{}, tight).is_null(),
        "COR-02: full_simplify/best_candidate propagam a mesma ausência (mesmo motor de escolha)");
  const Expression converged = simplify(source);
  const Pt point{{"x", Rational(2)}};
  check(!converged.is_null() && equivalent(converged, source) &&
            evaluate_exact(converged, point) == evaluate_exact(source, point),
        "COR-02 controle: com orçamento padrão simplify converge e mantém o valor em x=2 EXATO");
  check(simplify(source, Assumptions{}, tight).is_null() &&
            simplify(source, Assumptions{}, tight).is_null(),
        "COR-02: o contrato é puro e determinístico (duas chamadas idênticas)");
}

// --- [DES12-F] Relatórios de fronteira: collect + simplify --------------------------------------
// O canal adjunto *_report devolve o MESMO resultado da API pura (delegação pinada) + motivo
// NOMEADO sob recusa; pins negativos mantêm o contrato R antigo EXPLICITAMENTE.
void frontier_collect_des12f() {
  const Expression poly = number(3) * pow(X(), 2) + number(2) * X() * Y() + number(5) * X();
  const FrontierReport ok = collect_report(poly, X());
  check(!ok.failed() && ok.reason == FailureDetail::None && ok.expression == collect(poly, X()),
        "[DES12-F] collect_report sucesso: forma identica a API pura");
  const Expression approx_frac = approximate(Numeric{0.5}) * (pow(X(), 2) + number(1));
  const FrontierReport domain = collect_report(approx_frac, X());
  check(domain.failed() && domain.failure == FailureKind::InvalidArgument &&
            domain.reason == FailureDetail::OutsidePolynomialDomain &&
            domain.expression == approx_frac,
        "[DES12-F] collect_report fora-do-dominio: 'outside_polynomial_domain' + eco da entrada");
  check(collect(approx_frac, X()) == approx_frac,
        "[DES12-F] PIN NEGATIVO: collect antiga mantém identidade honesta (contrato R vivo)");
}

void frontier_collect_variavel_invalida_des12f() {
  const Expression poly = number(3) * pow(X(), 2) + number(5) * X();
  const FrontierReport composed = collect_report(poly, X() + number(1));
  check(composed.failed() && composed.reason == FailureDetail::NonAtomicVariable &&
            composed.expression == poly,
        "[DES12-F] collect_report variavel composta: 'non_atomic_variable' nomeado");
  check(collect(poly, X() + number(1)).is_null(),
        "[DES12-F] PIN NEGATIVO COR-02: variavel composta continua AUSÊNCIA na API pura");
}

void frontier_simplify_des12f() {
  const Expression expanded_sq = expand(pow(X() + number(1), number(2)));
  const FrontierReport ok = simplify_report(expanded_sq);
  check(!ok.failed() && ok.expression == simplify(expanded_sq),
        "[DES12-F] simplify_report sucesso espelha a API pura (L legitimo permanece None)");
  SimplifyOptions tight;
  tight.limits.max_nodes = 6;   // mesmo orçamento que COR-02 mediu como CORTADOR
  const Expression src8 = pow(X() + number(1), number(8));
  const FrontierReport cut = simplify_report(src8, Assumptions{}, tight);
  check(cut.failed() && cut.failure == FailureKind::ResourceLimit &&
            cut.reason == FailureDetail::CandidateSearchTruncated && cut.expression == src8,
        "[DES12-F] corte de orçamento NAMED: ResourceLimit 'candidate_search_truncated'");
  check(simplify(src8, Assumptions{}, tight).is_null(),
        "[DES12-F] PIN NEGATIVO COR-02: truncate segue Ausência explícita na API pura");
}

void frontier_simplify_ausencias_des12f() {
  const FrontierReport nul = simplify_report(Expression());
  check(nul.failed() && nul.failure == FailureKind::InvalidArgument &&
            nul.reason == FailureDetail::NullExpression && nul.expression.is_null(),
        "[DES12-F] simplify_report entrada nula: InvalidArgument 'null_expression'");
  const Expression square = pow(X() + number(1), number(2));
  const FrontierReport full = full_simplify_report(square);
  check(!full.failed() && !full.expression.is_null() && full.expression == full_simplify(square),
        "[DES12-F] full_simplify_report converge sem recusa (espelha a API pura)");
}

void test_frontier_reports_collect_simplify_des12f() {
  frontier_collect_des12f();
  frontier_collect_variavel_invalida_des12f();
  frontier_simplify_des12f();
  frontier_simplify_ausencias_des12f();
}

// --- [DES12-F] Relatórios de fronteira: racionais (together/cancel/apart) -----------------------
// Sucesso: failure==None + forma IDÊNTICA à API pura (delegação pinada); recusas com reason
// literal + eco da entrada RECEBIDA (precedência D14).
void frontier_sucesso_together_cancel_des12f() {
  const Expression frac = (pow(X(), 2) - number(1)) / (X() - number(1));
  const FrontierReport together_ok = together_report(frac);
  check(!together_ok.failed() && together_ok.failure == FailureKind::None &&
            together_ok.reason == FailureDetail::None && together_ok.expression == together(frac),
        "[DES12-F] together_report sucesso: None + forma identica a API pura");
  const FrontierReport cancel_ok = cancel_report(frac);
  check(!cancel_ok.failed() && equivalent(cancel_ok.expression, X() + number(1)),
        "[DES12-F] cancel_report((x^2-1)/(x-1)) == x+1 sem recusar");
}

// Gap medido no contrato RESOLVIDO pela fatoração sobre Q (regressão API-apart 35eaba5): desde
// DEC-12 a decomposição é COMPLETA e inclui o quociente Q(x) (repin autorizado — forms antigas
// cristalizavam Q descartado, ALGN-R01/R02).
void frontier_apart_gap_resolvido_des12f() {
  const Expression gap_input = (pow(X(), 2) + number(1)) / (pow(X(), 2) + X());
  const FrontierReport apart_ok = apart_report(gap_input);
  check(!apart_ok.failed() && apart_ok.reason == FailureDetail::None &&
            apart_ok.expression == apart(gap_input),
        "[DES12-F] apart_report((x^2+1)/(x^2+x)): sucesso None + forma identica a API pura");
  check_dump(apart_ok.expression, "add(1,add(pow(x,-1),mul(-2,pow(add(1,x),-1))))",
             "[DEC-12] forma decomposta EXATA COMPLETA: 1 + 1/x - 2/(x+1) (Q=1 incluído)");
  const std::vector<Pt> samples = {{Pt{{"x", Rational(2)}}}, {Pt{{"x", Rational(-3)}}},
                                   {Pt{{"x", Rational(1, 2)}}}};
  const Expression ref = number(1) + number(1) / X() - number(2) / (X() + number(1));
  check_pointwise(apart_ok.expression, ref, samples,
                  "[DEC-12] valores EXATOS vs 1 + 1/x - 2/(x+1) (x=2: 5/6 = original)");
}

void frontier_recusas_dominio_des12f() {
  const Expression approx_frac = approximate(Numeric{0.5}) * (pow(X(), 2) + number(1));
  const FrontierReport domain_refusal = together_report(approx_frac);
  check(domain_refusal.failed() && domain_refusal.failure == FailureKind::InvalidArgument &&
            domain_refusal.reason == FailureDetail::NotRationalizable &&
            domain_refusal.expression == approx_frac,
        "[DES12-F] together_report fora-do-dominio: 'not_rationalizable' + eco da entrada");
  check(together(approx_frac) == approx_frac,
        "[DES12-F] PIN NEGATIVO: together antiga mantem identidade honesta (contrato R vivo)");
  const Expression two_vars = number(1) / (X() + Y());
  const FrontierReport symbol_refusal = apart_report(two_vars);
  check(symbol_refusal.failed() && symbol_refusal.reason == FailureDetail::NoUniqueSymbol &&
            symbol_refusal.expression == two_vars,
        "[DES12-F] apart_report(1/(x+y)): 'no_unique_symbol' nomeado");
  check(apart(two_vars) == two_vars,
        "[DES12-F] PIN NEGATIVO: apart antiga mantem identidade honesta");
}

void frontier_recusas_apart_sitos_des12f() {
  const FrontierReport univariate_refusal =
      apart_report((X() * Y() + X()) / (pow(X(), 2) - number(1)), X());
  check(univariate_refusal.failed() &&
            univariate_refusal.reason == FailureDetail::NumeratorNotUnivariate,
        "[DES12-F] apart_report numerador multivariado: 'numerator_not_univariate'");
  const FrontierReport pole_refusal = apart_report(number(1) / pow(X() - number(1), 2), X());
  check(pole_refusal.failed() && pole_refusal.reason == FailureDetail::PoleShapeUnsupported,
        "[DES12-F] apart_report polo repetido: 'pole_shape_unsupported' (mesma dobra de sempre)");
  const FrontierReport absent_var_refusal =
      apart_report(number(1) / (pow(X(), 2) - number(1)), Y());
  check(absent_var_refusal.failed() &&
            absent_var_refusal.reason == FailureDetail::VariableAbsentFromDenominator,
        "[DES12-F] apart_report variavel ausente do denominador: nomeado");
  const FrontierReport cancel_refusal =
      cancel_report(approximate(Numeric{0.5}) * (pow(X(), 2) + number(1)));
  check(cancel_refusal.failed() && cancel_refusal.reason == FailureDetail::NotRationalizable,
        "[DES12-F] cancel_report fora-do-dominio: 'not_rationalizable'");
}

void test_frontier_reports_racionais_des12f() {
  frontier_sucesso_together_cancel_des12f();
  frontier_apart_gap_resolvido_des12f();
  frontier_recusas_dominio_des12f();
  frontier_recusas_apart_sitos_des12f();
}

// --- [regressão API-collect / API-apart] ---------------------------------------------------------
// Casos nomeados pelo usuário ("pelo menos as APIs devem funcionar, como o collect/apart"), com
// vizinhos anti-SOLV-003. Dupla verificação: pin estrutural (dump onde a forma É o contrato) +
// valor racional EXATO.
void test_api_collect_agrupamento_real() {
  const Expression demo = collect(number(3) * pow(X(), 2) + number(2) * X() * Y() + number(5) * X(), X());
  check_dump(demo, "add(mul(3,pow(x,2)),mul(add(mul(2,y),5),x))",
             "API-collect: 3x^2+2xy+5x agrupa em x*(2y+5)+3x^2 (dump = contrato)");
  const Expression pa = symbol("a"), pb = symbol("b");
  check_dump(collect(pa * X() + pb * X(), X()), "mul(add(b,a),x)",
             "API-collect: a*x+b*x -> x*(a+b) (coeficientes parametricos fundem)");
  check_dump(collect(pa * pow(X(), 2) + X(), X()), "add(mul(a,pow(x,2)),x)",
             "API-collect: coeficiente unitario omitido (a*x^2+x, sem mul(1,x))");
  const Expression cubic = collect(pow(X(), 3) - pow(X(), 2) + number(2) * X(), X());
  const std::vector<Pt> samples = {{Pt{{"x", Rational(2)}}}, {Pt{{"x", Rational(-3)}}},
                                   {Pt{{"x", Rational(1, 2)}}}};
  check_pointwise(cubic, pow(X(), 3) - pow(X(), 2) + number(2) * X(), samples,
                  "API-collect: grau 3 preserva valores EXATOS nos tres pontos");
  check(collect(pa / X(), X()) == (pa / X()),
        "API-collect: a/x continua identidade honesta (fora do dominio)");
}

void test_api_apart_fatoracao_q() {
  const Expression quad = apart(number(1) / (pow(X(), 2) - number(1)), X());
  check_dump(quad, "add(mul(1/2,pow(add(-1,x),-1)),mul(-1/2,pow(add(1,x),-1)))",
             "API-apart: 1/(x^2-1) decompoe em polos simples via fatoracao sobre Q");
  const std::vector<Pt> samples = {{Pt{{"x", Rational(2)}}}, {Pt{{"x", Rational(-3)}}},
                                   {Pt{{"x", Rational(1, 2)}}}};
  const Expression ref = number(1) / (number(2) * (X() - number(1))) -
                         number(1) / (number(2) * (X() + number(1)));
  check_pointwise(quad, ref, samples, "API-apart: valores EXATOS vs 1/(2(x-1))-1/(2(x+1))");
  // Vizinho 1: numerador não-trivial (2x+3)/(x²−1) = 5/(2(x−1)) − 1/(2(x+1)).
  const Expression lin = apart((number(2) * X() + number(3)) / (pow(X(), 2) - number(1)), X());
  const Expression lin_ref = number(5) / (number(2) * (X() - number(1))) +
                             number(-1) / (number(2) * (X() + number(1)));
  check_pointwise(lin, lin_ref, samples, "API-apart: numerador linear tambem decompoe EXATO");
  // Vizinho 2: grau 3 com TRÊS polos (x³−x = x(x−1)(x+1)); amostras fora dos polos.
  const std::vector<Pt> three_samples = {{Pt{{"x", Rational(3)}}}, {Pt{{"x", Rational(2)}}},
                                         {Pt{{"x", Rational(-5)}}}};
  const Expression cubic = apart(number(1) / (pow(X(), 3) - X()), X());
  const Expression cubic_ref = number(-1) / X() + number(1) / (number(2) * (X() - number(1))) +
                               number(1) / (number(2) * (X() + number(1)));
  check_pointwise(cubic, cubic_ref, three_samples,
                  "API-apart: 1/(x^3-x) fecha em 3 polos lineares EXATO");
  check(apart(number(1) / pow(X() - number(1), 2), X()) == (number(1) / pow(X() - number(1), 2)),
        "API-apart: polo repetido (x-1)^2 segue identidade honesta (gap documentado)");
  check_pointwise(apart(number(1) / (number(2) * X() - number(2)), X()),
                  number(1) / (number(2) * X() - number(2)), three_samples,
                  "API-apart: denominador escalado (2x-2) mantem valor EXATO");
}

// --- [DEC-12] Decomposição completa Q(x) + Σ Kᵢ/(x−rᵢ) -------------------------------------------
// Esperado calculado À MÃO por cover-up em racionais exatos (M1, independente do motor):
// den=(x−1)(x−2)(x+3)=x³−7x+6; num−den=9x−5 ⇒ Q=1, R=9x−5;
// K(1)=(9−5)/((1−2)(1+3))=−1; K(2)=(18−5)/((2−1)(2+3))=13/5; K(−3)=(−27−5)/((−3−1)(−3−2))=−8/5.
// Conferência externa: x=4 ⇒ 1−1/3+13/10−8/35=73/42 = original.
void test_dec12_apart_quociente_cubico() {
  const Expression e = (pow(X(), number(3)) + number(2) * X() + number(1)) /
                       ((X() - number(1)) * (X() - number(2)) * (X() + number(3)));
  const Expression ref = number(1) - number(1) / (X() - number(1)) +
                         number(13) / (number(5) * (X() - number(2))) -
                         number(8) / (number(5) * (X() + number(3)));
  const std::vector<Pt> samples = {{Pt{{"x", Rational(4)}}}, {Pt{{"x", Rational(5)}}},
                                   {Pt{{"x", Rational(-1)}}}, {Pt{{"x", Rational(0)}}},
                                   {Pt{{"x", Rational(7, 3)}}}};
  check_pointwise(apart(e), ref, samples,
                  "[DEC-12] (x^3+2x+1)/((x-1)(x-2)(x+3)) = 1 - 1/(x-1) + 13/(5(x-2)) - "
                  "8/(5(x+3)) EXATO nas amostras (Q=1 incluído)");
  check_dump(apart(e),
             "add(1,add(mul(-1,pow(add(x,mul(-1,1)),-1)),"
             "mul(13/5,pow(add(x,mul(-1,2)),-1)),mul(-8/5,pow(add(x,3),-1))))",
             "[DEC-12] dump canônico da decomposição completa (pino do dump REAL)");
}

// Resto-zero e quociente negativo: (x²−1)/(x−1) ⇒ só Q=x+1; (−2x²+3x)/(x²−1): q=−2, R=3x−2,
// K(1)=1/2, K(−1)=5/2 ⇒ −2 + 1/(2(x−1)) + 5/(2(x+1)); conferência x=2 ⇒ −2/3.
void test_dec12_apart_divisao_exata_e_negativa() {
  check_pointwise(apart((pow(X(), number(2)) - number(1)) / (X() - number(1))),
                  X() + number(1), points_x({3, -2, 0}),
                  "[DEC-12] divisão exata (resto zero): apart((x^2-1)/(x-1)) = x+1 sem resíduo");
  const Expression neg = (number(-2) * pow(X(), number(2)) + number(3) * X()) /
                         (pow(X(), number(2)) - number(1));
  const Expression ref = number(-2) + number(1) / (number(2) * (X() - number(1))) +
                         number(5) / (number(2) * (X() + number(1)));
  check_pointwise(apart(neg), ref, points_x({2, 5, -4}),
                  "[DEC-12] quociente NEGATIVO: (-2x^2+3x)/(x^2-1) = -2 + 1/(2(x-1)) + "
                  "5/(2(x+1)) EXATO (x=2: -2/3)");
}

// Guards de não-regressão: fração PRÓPRIA segue idêntica ao comportamento anterior (cover-up:
// 5/(3(x−1)) + 4/(3(x+2)), nenhum Q inventado); overload de variável; numerador nulo mantém a
// recusa anterior (identidade da entrada recebida).
void test_dec12_apart_propria_inalterada() {
  const Expression proper = (number(3) * X() + number(2)) / ((X() - number(1)) * (X() + number(2)));
  const Expression ref = number(5) / (number(3) * (X() - number(1))) +
                         number(4) / (number(3) * (X() + number(2)));
  check_pointwise(apart(proper), ref, points_x({0, 3, -5}),
                  "[DEC-12] fração própria SEM quociente inalterada: 5/(3(x-1)) + 4/(3(x+2))");
  const Expression y_case = (pow(Y(), number(2)) + number(1)) / (pow(Y(), number(2)) + Y());
  const Expression y_ref = number(1) + number(1) / Y() - number(2) / (Y() + number(1));
  check_pointwise(apart(y_case, Y()), y_ref,
                  {{Pt{{"y", Rational(2)}}}, {Pt{{"y", Rational(-3)}}}},
                  "[DEC-12] overload de variável (y): (y^2+1)/(y^2+y) = 1 + 1/y - 2/(y+1)");
  const Expression null_num = number(0) / (X() - number(1));
  check(apart(null_num) == null_num,
        "[DEC-12] numerador nulo mantém a recusa anterior (identidade da entrada recebida)");
}

// --- Paridade de abstrações [ABSTRACT / QV2-8 / ABSTRACT-S2F] -----------------------------------
// Fatia QV2-8 (DEC-C=C1): paridade sob hypothesis no canal refine/hypothesis_rule e predicados
// even/odd/periodic. Sem hypothesis NADA acontece (D-honesto: nenhuma propriedade é presumida).
void test_parity_even_fase1() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), X()})});   // f(-x) medido
  check(refine(fx_neg, Assumptions{value_of(even(abstract_function(f)))}) == custom_function(f, {X()}),
        "[ABSTRACT] even(f): refine f(-x) → f(x) via regra de paridade");
  // [ABSTRACT-S2F P4] odd AGORA FLIPEA EXATO: a transformação sancionada pela hypothesis vence
  // empate de custo (decisão humana do revisor sobre c19c8ff; preferência é LOCAL ao refine).
  check(refine(fx_neg, Assumptions{value_of(odd(abstract_function(f)))}) ==
            mul({number(-1), custom_function(f, {X()})}),
        "[ABSTRACT] odd(f): refine f(-x) → -f(x) EXATO (hypothesis-sancionada vence empate)");
}

void test_parity_inercia_fase1() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), X()})});
  check(refine(fx_neg, Assumptions{}) == fx_neg &&
            refine(fx_neg, Assumptions{positive(X())}) == fx_neg,
        "[ABSTRACT] sem hipótese de paridade: f(-x) permanece INERTE (D-honesto)");
  check(refine(make_fn(FnKind::Sin, {mul({number(-1), X()})}),
               Assumptions{real(X())}) == make_fn(FnKind::Sin, {mul({number(-1), X()})}),
        "[ABSTRACT] regra de paridade NÃO vaza para funções nativas (sin(-x) intocado)");
  check(format(value_of(even(abstract_function(f)))) == "even(f())" &&
            format(value_of(odd(custom_function(f, {X()})))) == "odd(f(x))" &&
            format(value_of(periodic(abstract_function(f), number(2)))) == "periodic(f(),2)",
        "[ABSTRACT] dump determinístico dos predicados QV2-8 (canal de reparse futuro fiel)");
}

void test_periodic_fold_s2f() {
  const Identifier f{"f"};
  const Assumptions per{value_of(periodic(abstract_function(f), number(2)))};
  check(refine(custom_function(f, {add({X(), number(2)})}), per) == custom_function(f, {X()}),
        "[ABSTRACT-S2F] periodic(f,2): refine f(x+2) → f(x) (T exato declarado)");
  check(refine(custom_function(f, {add({number(2), X()})}), per) == custom_function(f, {X()}),
        "[ABSTRACT-S2F] fold estrutural em qualquer ordem de operandos (C1 determinístico)");
  // T/2 NÃO muda e múltiplos n·T seguem AUSENTES até existir prova integer(n) — jamais fabricado.
  check(refine(custom_function(f, {add({X(), number(1)})}), per) ==
            custom_function(f, {add({X(), number(1)})}),
        "[ABSTRACT-S2F] f(x+T/2) não muda (tabela do usuário)");
  check(refine(custom_function(f, {add({X(), number(4)})}), per) ==
            custom_function(f, {add({X(), number(4)})}),
        "[ABSTRACT-S2F] f(x+2T) ausente: fold de múltiplo exige prova integer(n) (gap honesto)");
}

void test_parity_conflict_s2f() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), X()})});
  const Assumptions both{value_of(even(abstract_function(f))), value_of(odd(abstract_function(f)))};
  check(refine(fx_neg, both) == fx_neg,
        "[ABSTRACT-S2F] even+odd juntos: paridade fica INERTE — nenhum fold escolhido em silêncio");
  const FrontierReport report = simplify_report(fx_neg, both);
  check(report.failed() && report.failure == FailureKind::InvalidArgument &&
            report.reason == FailureDetail::ParityConflictEvenOdd,
        "[ABSTRACT-S2F] contradião DECLARADA no canal adjunto (reason nomeado, não silêncio)");
}

// --- [BUG-19..BUG-22] Regressões dos bloqueadores upstream das EDOs com raízes -------------------
// Cada bug traz controles negativos provando onde a regra NÃO pode publicar.
void bug19_simplify_expoente_fracionario() {
  const Expression y = Y();
  const Expression half_inv = pow(y, rational(-1, 2));
  check(full_simplify(pow(X(), rational(1, 2)) - pow(X(), rational(1, 2))) == number(0),
        "BUG-19: x^(1/2)-x^(1/2) -> 0 (expoente fracionário reduz como inteiro)");
  check(full_simplify(half_inv - half_inv) == number(0), "BUG-19: p-p -> 0 para p=y^(-1/2)");
  check(full_simplify(mul({number(2), mul({rational(1, 2), half_inv})}) - half_inv) == number(0),
        "BUG-19: 2*(1/2*p)-p -> 0 (coeficiente racional aninhado fecha em Q exato)");
  check(full_simplify(pow(X(), rational(1, 2)) - pow(X(), rational(1, 3))) != number(0),
        "BUG-19 CONTROLE NEGATIVO: x^(1/2)-x^(1/3) NÃO zero (átomos opacos distintos)");
}

void bug20_pow_aninhado_canonico() {
  const Expression y = Y();
  check(expr_equal(full_simplify(number(1) / sqrt(y)), pow(y, rational(-1, 2))),
        "BUG-20: 1/sqrt(y) -> pow(y,-1/2) (torre (y^(1/2))^-1 funde com expoente inteiro)");
  check(!expr_equal(full_simplify(pow(pow(y, rational(1, 2)), rational(1, 2))),
                    pow(y, rational(1, 4))),
        "BUG-20 CONTROLE NEGATIVO: (y^(1/2))^(1/2) permanece ANINHADA sem positive(y)");
  check(refine(pow(pow(y, rational(1, 2)), 2), Assumptions{}.with(positive(y))) == y,
        "BUG-20 CONTROLE: refine((sqrt(y))^2, positive(y)) == y preservado (caminho antigo)");
}

// BUG-21: fusão base^a·base^b → base^{a+b} com expoentes RACIONAIS SOMENTE sob positive(base)
// declarado (dentro de ℝ⁺ todas as convenções coincidem — identidade incondicional no domínio).
void bug21_fusao_positivos() {
  const Expression x = X(), y = Y();
  const auto pos_x = Assumptions().with(positive(x));
  const auto pos_y = Assumptions().with(positive(y));
  const Expression root_sq = make_mul({pow(x, rational(1, 2)), pow(x, rational(1, 2))});
  check(expr_equal(full_simplify(root_sq, pos_x), x),
        "BUG-21: x^(1/2)*x^(1/2) -> x SOB positive(x) (identidade confirmada por mpmath dps60)");
  check(expr_equal(full_simplify(make_add({root_sq, make_mul({number(-1), x})}), pos_x), number(0)),
        "BUG-21: x^(1/2)*x^(1/2) - x -> 0 SOB positive(x) (prova fechada)");
  check(expr_equal(full_simplify(make_mul({pow(y, rational(1, 3)), pow(y, rational(2, 3))}), pos_y), y),
        "BUG-21: y^(1/3)*y^(2/3) -> y SOB positive(y) (denominadores distintos fundem)");
  check(expr_equal(full_simplify(
            make_mul({number(2), pow(x, rational(1, 3)), pow(x, rational(2, 3))}), pos_x),
            make_mul({number(2), x})),
        "BUG-21: 2*x^(1/3)*x^(2/3) -> 2*x SOB positive(x) (coeficiente racional intacto)");
  check(expr_equal(full_simplify(
            make_mul({pow(x, rational(1, 2)), pow(x, rational(-1, 2))}), pos_x), number(1)),
        "BUG-21: x^(1/2)*x^(-1/2) -> 1 SOB positive(x) (soma zero; x>0 ⇒ x≠0)");
  check_pointwise(full_simplify(root_sq, pos_x), x, points_x({4}),
                  "numeric-evidence: valor da forma fundida em x=4 (raiz exata 2·2=4)");
}

// CONTROLES NEGATIVOS: onde a fusão NÃO pode publicar — sem hypothesis, bases distintas, expoente
// simbólico, base negativa e o canal nonzero puro (DEC-09=A intocado — assimetria deliberada).
void bug21_fusao_controles_negativos() {
  const Expression x = X(), y = Y();
  const auto pos_x = Assumptions().with(positive(x));
  const Expression root_sq = make_mul({pow(x, rational(1, 2)), pow(x, rational(1, 2))});
  check(!expr_equal(full_simplify(root_sq), x),
        "BUG-21 CONTROLE NEGATIVO: SEM hypothesis x^(1/2)*x^(1/2) NÃO funde (ramos/convenções)");
  check(!expr_equal(full_simplify(make_mul({pow(x, rational(1, 2)), pow(y, rational(1, 2))}),
                                  pos_x.with(positive(y))),
                    make_mul({x, y})),
        "BUG-21 CONTROLE NEGATIVO: bases DISTINTAS jamais fundem (√x·√y ≠ x·y)");
  check(!expr_equal(full_simplify(make_mul({pow(make_mul({number(-1), x}), rational(1, 2)),
                                            pow(make_mul({number(-1), x}), rational(1, 2))}),
                                  pos_x),
                    make_mul({number(-1), x})),
        "BUG-21 CONTROLE NEGATIVO: base (-x) com expoente 1/2 NÃO funde sob positive(x)");
  check(!expr_equal(full_simplify(make_mul({pow(x, symbol("n")), pow(x, symbol("m"))}), pos_x),
                    pow(x, make_add({symbol("n"), symbol("m")}))),
        "BUG-21 CONTROLE NEGATIVO: expoente SIMBÓLOCO (não-racional) nunca funde");
  check(!expr_equal(full_simplify(root_sq, Assumptions().with(nonzero(x))), x),
        "BUG-21 CONTROLE NEGATIVO: canal nonzero(puro) NÃO reabre a fusão (DEC-09=A intacto)");
}

// BUG-22: fold LITERAL pow(0,r)=0 para r RACIONAL > 0 (incondicional, qualquer ramo). Controles:
// expoente ≤ 0 NÃO folda (0^0 é DEC-13 recusado em toda parte; 0^{-n} permanece ausência).
void bug22_fold_literal_zero() {
  check(expr_equal(full_simplify(pow(number(0), rational(1, 2))), number(0)),
        "BUG-22: pow(0,1/2) -> 0 (fold literal sound para expoente racional positivo)");
  check(expr_equal(full_simplify(pow(number(0), rational(3, 2))), number(0)),
        "BUG-22: pow(0,3/2) -> 0 (numerador positivo também)");
  check(!expr_equal(full_simplify(pow(number(0), number(-1))), number(0)) &&
            !expr_equal(full_simplify(pow(number(0), number(-1))), number(1)),
        "BUG-22 CONTROLE NEGATIVO: pow(0,-1) NÃO publica valor (ausência honesta mantida)");
  check(!expr_equal(full_simplify(pow(number(0), number(0))), number(1)),
        "BUG-22 CONTROLE NEGATIVO: pow(0,0) NÃO colapsa p/ 1 (DEC-13: 0^0 recusado em toda parte)");
  check(!expr_equal(full_simplify(pow(Y(), number(0))), number(1)),
        "BUG-22 CONTROLE NEGATIVO: pow(u,0) com u livre segue intacto (pin DEC-09=A)");
}

// --- Specs pendentes [SHC-108-prep / SHC-111] ---------------------------------------------------
// Padrões-canônicos ESPERADO-FALHAR-ATE-LAND. Medição pré-lote: substituir raiz quadrática em
// polinômio deixa pow(√d)² NÃO-canonicalizado num único passe — PASSO-ÚNICO mantém o residual
// aberto (equivalent(residual,0)=FALSE, honesto hoje) e PASSO-DOIS já fecha em 0; o fold existe,
// falta normalizar-antes-de-dobrar na rota poly_canon. A flag torna (i)/(ii) pendentes: imprimem
// PENDENTE e NUNCA falham; no commit da arbitragem flipam e viram assert-duro automaticamente.
// LANDED: comportamento provado como asserts duros em tests/algebra_trig_structural_test.cpp
// (shc108_pow_zero_literal_fold + shc108_residuo_radical, suíte built math_algebra_trig_structural).
// Este arquivo é órfão (não compila contra a API atual); o flip sincroniza o marcador, não é prova.
constexpr bool kShc108FoldLandado = true;

void pending_radical_fold_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kShc108FoldLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-108 (esperado-falhar-ate-land; fila-normal do card): "
            << description << "\n";
}

struct RadicalRootCase { long long m; long long s; long long d; };   // raiz r = m + s·√d

Expression x_sym() { return symbol("x"); }

// mínimo-monico sobre Q de m+s√d: x² − 2m·x + (m² − s²d) (montado À MÃO; residual devia 0 em Q).
Expression minimal_quadratic(long long m, long long s, long long d) {
  return expand(make_add({make_pow(x_sym(), number(2)), make_mul({number(-2 * m), x_sym()}),
                         number(m * m - s * s * d)}));
}

void shc108prep_residuo_de_substituicao() {
  group("shc108prep_residuo");
  static const RadicalRootCase corpus[] = {{0, 1, 2}, {0, 1, 33}, {2, 1, 5}, {-3, 1, 7},
                                           {5, 1, 33}, {1, 2, 2}, {0, 3, 5}};
  for (const RadicalRootCase& c : corpus) {
    const Expression raiz = make_add({number(c.m), make_mul({number(c.s), sqrt(number(c.d))})});
    const Expression residual =
        full_simplify(substitute(minimal_quadratic(c.m, c.s, c.d), {{x_sym(), raiz}}));
    // (i)+(ii) num único assert por linha: substituição-de-raiz-colapsa-a-zero EM UM PASSE.
    pending_radical_fold_check(equivalent(static_cast<const Expression&>(residual), number(0)),
        "[SHC-108-prep (i)/(ii)] raiz " + std::to_string(c.m) + "+" + std::to_string(c.s) + "√" +
            std::to_string(c.d) + " substituía dá residual EXATO-0 num passe (hoje: torre aberta)");
  }
}

void shc108prep_honestidade_e_determinismo() {
  group("shc108prep_honestidade");
  const Expression raiz = (number(5) + sqrt(number(33))) / number(2);   // caso-central do card
  const Expression residual =
      static_cast<const Expression&>(full_simplify(substitute(minimal_quadratic(5, 1, 33),
                                                              {{x_sym(), raiz}})));
  // (iii) ASSERT-DURO durável: o residual jamais afirma valor-FALSO (verde hoje-com-torre-aberta
  // E pós-land-com-zero — ausência > suposição, DEC-04/DEC-10).
  bool claim_insound = false;
  for (long long candidato : {1LL, -1LL, 2LL, 66LL})
    claim_insound = claim_insound ||
                    equivalent(static_cast<const Expression&>(residual), number(candidato));
  check(!claim_insound,
      "[SHC-108-prep (iii)] HONESTIDADE: residual jamais afirma valor-falso enquanto o fold não "
      "fecha (ausência>suposição DEC-04/DEC-10)");
  // (iv) ASSERT-DURO: determinismo C1 repetido (mesma entrada → mesma forma publicada).
  const auto forma = [&]() {
    return format(static_cast<const Expression&>(full_simplify(
        substitute(minimal_quadratic(5, 1, 33), {{x_sym(), raiz}}))));
  };
  check(forma() == forma(),
      "[SHC-108-prep (iv)] DETERMINISMO C1: chamadas repetidas → MESMA forma (vale em qualquer estado)");
}

// Reproduz as medições do auditor ciclo-18: (C18-02) residual-charpoly de UMA passada mantém
// pow(pow(33,1/2),2) aberto; (C18-03) full_simplify NÃO-IDEMPOTENTE (¹=residual, ²=0); paridade
// quebrada: o publicador colapsa (√33)²→33 enquanto equivalent((√33)²,33)=FALSE (relação-D8).
void shc111prep_idempotencia_e_paridade() {
  group("shc111prep_idempotencia");
  const Expression raiz_mais = (number(5) + sqrt(number(33))) / number(2);
  const Expression polinomio = expand(make_add({make_pow(x_sym(), number(2)),
                                               make_mul({number(-5), x_sym()}), number(-2)}));
  const Expression resid1 = static_cast<const Expression&>(
      full_simplify(substitute(polinomio, {{x_sym(), raiz_mais}})));
  const Expression resid2 = static_cast<const Expression&>(full_simplify(resid1));
  pending_radical_fold_check(expr_equal(resid1, resid2) ||
                                 equivalent(static_cast<const Expression&>(resid1), resid2),
      "[SHC-108-prep/SHC-111 (i)] IDEMPOTÊNCIA-de-full_simplify no residual-medido (hoje ¹≠² medido)");
  pending_radical_fold_check(equivalent(resid1, number(0)),
      "[SHC-108-prep/SHC-111 (C18-02)] residual-charpoly fecha EXATO-0 numa única passada");
  for (long long d : {2LL, 33LL}) {
    const Expression torre = make_pow(sqrt(number(d)), number(2));
    const Expression publicada = static_cast<const Expression&>(full_simplify(torre));
    pending_radical_fold_check(equivalent(static_cast<const Expression&>(torre), publicada),
        "[SHC-108-prep/SHC-111 (ii)] PARIDADE: publish((√" + std::to_string(d) +
            ")²)=" + format(publicada) + " e equivalent prova a MESMA igualdade (D8-paridade)");
  }
}

void shc111prep_honestidade_determinismo() {
  group("shc111prep_honestidade_c111");   // rótulo impresso histórico preservado (R1)
  const Expression raiz_menos = (number(5) - sqrt(number(33))) / number(2);
  const Expression polinomio = expand(make_add({make_pow(x_sym(), number(2)),
                                               make_mul({number(-5), x_sym()}), number(-2)}));
  const Expression resid = static_cast<const Expression&>(
      full_simplify(substitute(polinomio, {{x_sym(), raiz_menos}})));
  bool claim_insound = false;
  for (long long candidato : {1LL, -1LL, 33LL, 66LL})
    claim_insound = claim_insound ||
                    equivalent(static_cast<const Expression&>(resid), number(candidato));
  check(!claim_insound,
      "[SHC-108-prep/SHC-111 (iii)] HONESTIDADE: residual jamais afirma valor-falso enquanto o "
      "fold-pré-dobra não existe (ausência>suposição DEC-04/DEC-10)");
  const auto cadeia = [&]() {
    return format(static_cast<const Expression&>(full_simplify(
        substitute(polinomio, {{x_sym(), raiz_menos}}))));
  };
  check(cadeia() == cadeia(),
      "[SHC-108-prep/SHC-111 (iv)] DETERMINISMO C1: cadeia repetida → MESMA forma (vale sempre)");
}

// sqrt(e^2) -> Abs(e) (fold em fold_rational_powers, primeira transformacao
// de simplify): expoente exatamente 1/2 sobre base ao quadrado. Real fechado
// com sinal decidivel resolve para +-e; literal gaussiano segue o ramo
// principal (Re<0 inverte); complexo simbolico e 0^0 (DEC-13) ficam intactos.
void test_sqrt_of_square_fold() {
  const Expression sqrt2 = sqrt(number(2));
  const Expression sqrt3 = sqrt(number(3));
  check(simplify(sqrt(make_pow(X(), number(2)))) == abs(X()),
        "sqrt(x^2) -> Abs(x) (real, sem hipotese de sinal)");
  const Expression diff = add({sqrt2, make_mul({number(-1), sqrt3})});
  const Expression resolved = add({sqrt3, make_mul({number(-1), sqrt2})});
  check(equivalent(simplify(sqrt(make_pow(diff, number(2)))), resolved),
        "sqrt((sqrt(2)-sqrt(3))^2) -> sqrt(3)-sqrt(2) (sinal fechado decidivel)");
  check(simplify(make_add({sqrt(make_pow(diff, number(2))), diff})) == number(0),
        "sqrt((sqrt(2)-sqrt(3))^2) + (sqrt(2)-sqrt(3)) -> 0");
  const auto gauss = [](long long re, long long im) {
    return add({number(re), make_mul({number(im), imaginary_unit()})});
  };
  check(equivalent(simplify(sqrt(make_pow(gauss(-2, 3), number(2)))),
                   complex_number(number(2), number(-3))),
        "sqrt((-2+3I)^2) -> 2-3I (ramo principal: Re<0 inverte)");
  check(equivalent(simplify(sqrt(make_pow(gauss(2, 3), number(2)))),
                   complex_number(number(2), number(3))),
        "sqrt((2+3I)^2) -> 2+3I (ramo principal: Re>=0 mantem)");
  check(equivalent(simplify(sqrt(make_pow(gauss(-2, -3), number(2)))),
                   complex_number(number(2), number(3))),
        "sqrt((-2-3I)^2) -> 2+3I (ramo principal: Re<0 inverte)");
  const Expression symbolic_complex = add({X(), make_mul({number(2), imaginary_unit()})});
  const Expression kept_complex = simplify(sqrt(make_pow(symbolic_complex, number(2))));
  check(kept_complex.type() == identity_of(AlgebraicNodeType::Pow) &&
            kept_complex.args().size() == 2 &&
            kept_complex.args()[1].try_rational() == std::optional<Rational>{Rational{1, 2}} &&
            kept_complex != abs(symbolic_complex),
        "sqrt((x+2I)^2) fica intacto (complexo simbolico: Abs seria real-only)");
  const Expression zero_zero_square = sqrt(make_pow(make_pow(number(0), number(0)), number(2)));
  const Expression kept_zero_zero = simplify(zero_zero_square);
  check(kept_zero_zero.type() == identity_of(AlgebraicNodeType::Pow) &&
            kept_zero_zero.args().size() == 2 &&
            kept_zero_zero.args()[1].try_rational() == std::optional<Rational>{Rational{1, 2}} &&
            kept_zero_zero != abs(make_pow(number(0), number(0))),
        "DEC-13: sqrt((0^0)^2) nao dobra para Abs(0^0) (0^0 permanece recusado)");
}

}  // namespace

static int symmath_suite_algebra_simplify_rational() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-simplify-rational\n";
  // Núcleo polinomial legado (ordem legada preservada; agrupado para caber no teto de linhas).
  scenario("polinomios_grau_expoente", test_degree_e_exponente);
  scenario("coeficientes_regras", []() {
    test_coeficientes_univariados();
    test_coeficientes_multivariados();
  });
  scenario("collect_formas_e_sinais", test_collect_formas_e_sinais);
  scenario("divisao_polimonial_e_gcd", []() {
    test_divisao_polimonial();
    test_gcd_poly();
  });
  scenario("gcd_parametrico_alg02", test_gcd_parametrico_alg02);
  scenario("divisao_exata_parametrica_alg05", test_divisao_exata_parametrica_alg05);
  scenario("divisao_resto_nao_nulo_alg05", test_divisao_resto_nao_nulo_alg05);
  scenario("divisao_constante_alg05", test_divisao_constante_alg05);
  scenario("divisao_parametrica_adversarial_alg05", test_divisao_parametrica_adversarial_alg05);
  scenario("collect_coeficiente_parametrico_alg04", test_collect_coeficiente_parametrico_alg04);
  scenario("collect_parametrico_alg04", test_collect_parametrico_alg04);
  scenario("together_apart", []() {
    test_together_apart();
    test_together_apart_recusas();
    test_fu();
  });
  scenario("cancel_formas", test_cancel_forms);
  scenario("dominio_guards", []() {
    test_domain_guards();
    test_domain_guards_x_over_x();
  });
  scenario("simplify_identidades", test_simplify_identidades);
  scenario("candidatos_criterio", []() {
    test_candidatos_presets_escopo();
    test_candidatos_ordem_limites();
  });
  scenario("refine_hipoteses", test_refine_hipoteses);
  scenario("refine_produto_quadrado_road001", test_refine_produto_quadrado_road001);
  scenario("gr_f4_f5_pipeline_nao_vazio", test_gr_f4_f5_pipeline_nao_vazio);
  scenario("avaliacao_numerica_grande_d7", test_avaliacao_numerica_grande_d7);
  scenario("rational_equivalent_dec01", test_rat_equiv_directas_a05_a06);
  scenario("rational_equivalent_dominio_dec01", test_rat_equiv_dominio_d01_d04);
  scenario("rational_equivalent_ausencias_dec01", test_rat_equiv_ausencias_dec01);
  scenario("cor05_substitute_viaja", test_cor05_substitute_viaja);
  scenario("cor05_substitute_adversarial", test_cor05_substitute_adversarial);
  scenario("cor05_simplify_consume", test_cor05_simplify_consume);
  scenario("cor05_simplify_adversarial", test_cor05_simplify_adversarial);
  scenario("cor02_collect_variavel_invalida", test_cor02_collect_variavel_invalida);
  scenario("frontier_reports_collect_simplify_des12f", test_frontier_reports_collect_simplify_des12f);
  scenario("cor02_simplify_truncamento_mascarado", test_cor02_simplify_truncamento_mascarado);
  scenario("shc108prep_residuo", shc108prep_residuo_de_substituicao);
  scenario("shc108prep_honestidade", shc108prep_honestidade_e_determinismo);
  scenario("shc111prep_idempotencia", shc111prep_idempotencia_e_paridade);
  scenario("shc111prep_honestidade", shc111prep_honestidade_determinismo);
  scenario("api_collect_agrupamento_real", test_api_collect_agrupamento_real);
  scenario("api_apart_fatoracao_q", test_api_apart_fatoracao_q);
  scenario("frontier_reports_racionais_des12f", test_frontier_reports_racionais_des12f);
  scenario("dec12_apart_quociente_cubico", test_dec12_apart_quociente_cubico);
  scenario("dec12_apart_divisao_exata_e_negativa", test_dec12_apart_divisao_exata_e_negativa);
  scenario("dec12_apart_propria_inalterada", test_dec12_apart_propria_inalterada);
  scenario("abstract_paridade_even_fase1", test_parity_even_fase1);
  scenario("abstract_paridade_inercia_fase1", test_parity_inercia_fase1);
  scenario("abstract_s2f_periodic_fold", test_periodic_fold_s2f);
  scenario("abstract_s2f_parity_conflict", test_parity_conflict_s2f);
  scenario("bug19_simplify_expoente_fracionario", bug19_simplify_expoente_fracionario);
  scenario("bug20_pow_aninhado_canonico", bug20_pow_aninhado_canonico);
  scenario("bug21_fusao_positivos", bug21_fusao_positivos);
  scenario("bug21_fusao_controles_negativos", bug21_fusao_controles_negativos);
  scenario("bug22_fold_literal_zero", bug22_fold_literal_zero);
  scenario("sqrt_of_square_fold", test_sqrt_of_square_fold);
  return report("algebra-simplify-rational valida");
}

SYM_MATH_REGISTER("algebra_simplify_rational", "algebra_orphans", symmath_suite_algebra_simplify_rational)