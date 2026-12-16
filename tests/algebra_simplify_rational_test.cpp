// Módulo algebra-simplify-rational: goldens matemáticos REAIS sobre a camada canônica
// compartilhada (internal/poly_canon). Fontes dos casos:
//   * FORMULA_MANIPULATION_TEST_MATRIX.csv: A05, A06, A07, S01, S05, P01–P05 (na medida do possível);
//   * C:/dev/algebra_old/algebra/tests: expression_collect_factor_tests (E6-07/R30 sinais),
//     expression_simplify_tests (identidades/folding), equality_rational_tests (RF-01/02/06/07);
//   * validação INDEPENDENTE por substituição numérica com aritmética racional EXATA
//     (tolerância zero — inteiro/racional exato, conforme mission_rules §7).
//
// Casos marcados 'integration-pending' exercitam o módulo paralelo algebra-expand-factor
// (expand/factor, API pública declarada): permanecem como asserts matemáticos; se falharem,
// a causa é o parceiro em voo — reportar ao orquestrador, nunca desabilitar o assert.
#include "harness.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression Xs() { return X(); }
Expression Ys() { return Y(); }
Expression Zs() { return symbol("z"); }

// --- Avaliação racional EXATA (validação independente por substituição) ------------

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
  if (!value || value->is_zero()) return value;
  Rational acc(1);
  const long long count = exponent < 0 ? -exponent : exponent;
  for (long long i = 0; i < count; ++i) acc = bmul(acc, *value);
  if (exponent < 0) return bdiv(Rational(1), acc);
  return acc;
}

std::optional<Rational> evaluate_exact(const Expression& expr,
                                       const std::map<std::string, Rational>& env) {
  if (expr.is_null()) return std::nullopt;
  switch (expr.type()) {
    case NodeType::Rational:
      return expr.rational_value();
    case NodeType::Symbol: {
      const auto found = env.find(std::string(expr.symbol_identity().text()));
      return found == env.end() ? std::nullopt : std::optional<Rational>(found->second);
    }
    case NodeType::Add: {
      std::optional<Rational> acc;
      for (const Expression& term : expr.args()) {
        const auto part = evaluate_exact(term, env);
        if (!part) return std::nullopt;
        acc = acc ? std::optional<Rational>(badd(*acc, *part)) : part;
      }
      return acc;
    }
    case NodeType::Mul: {
      std::optional<Rational> acc;
      for (const Expression& factor : expr.args()) {
        const auto part = evaluate_exact(factor, env);
        if (!part) return std::nullopt;
        acc = acc ? std::optional<Rational>(bmul(*acc, *part)) : part;
      }
      return acc;
    }
    case NodeType::Pow: {
      const auto args = expr.args();
      if (args.size() != 2 || args[1].type() != NodeType::Rational ||
          !args[1].rational_value().is_integer() ||
          !args[1].rational_value().numerator().fits_long_long())
        return std::nullopt;
      return pow_at(args[0], args[1].rational_value().numerator().to_long_long(), env);
    }
    default:
      return std::nullopt;
  }
}

// Igualdade NUMÉRICA exata em cada ponto: qualquer lado não avaliável ou valor
// divergente reprova (tolerância zero — aritmética de Integer arbitrário).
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

using Pt = std::map<std::string, Rational>;

std::map<std::string, Rational> point_xy(long long xv, long long yv) {
  return {{"x", Rational(xv)}, {"y", Rational(yv)}};
}

std::vector<Pt> points_x(const std::initializer_list<long long>& values) {
  std::vector<Pt> result;
  for (long long value : values) result.push_back(Pt{{"x", Rational(value)}});
  return result;
}

// Candidatas contêm alguma forma EQUIVALENTE a `target` (prova por diferença canônica)?
bool any_candidate_equivalent(const std::vector<Expression>& forms, const Expression& target) {
  for (const Expression& form : forms)
    if (equivalent(form, target)) return true;
  return false;
}

void test_simplify_foldings();
void test_candidatos_ordem_limites();

// ---------------------------------------------------------------------------
// DegreeResult honesto: três significados distintos, nenhum grau fabricado.
// ---------------------------------------------------------------------------

void test_degree_e_exponente() {
  const DegreeResult transcendental = degree(sin(Xs()) + Xs(), Xs());   // P05
  check(!transcendental.is_polynomial && transcendental.degree == -1,
        "P05: sin(x)+x nao e polinomio — flag honesta, sem grau fabricado");
  const DegreeResult cubic = degree(pow(Xs(), 3) + Xs(), Xs());
  check(cubic.is_polynomial && !cubic.is_zero && cubic.degree == 3,
        "degree(x^3+x, x) == 3");
  const DegreeResult zero = degree(number(0), Xs());
  check(zero.is_polynomial && zero.is_zero && zero.degree == -1,
        "polinomio zero eh declarado is_zero (grau invalido, nao zero magico)");
  const DegreeResult radical = degree(sqrt(Xs()), Xs());
  check(!radical.is_polynomial, "sqrt(x) tem expoente fraco: fora do dominio polinomial");
  check(exponent(pow(Xs(), 3) + Xs(), Xs()) == number(3), "exponent(x^3+x, x) == 3");
  check(exponent(number(7), Xs()).is_null(), "exponent de constante sem x: ausencia explicita");
}

// ---------------------------------------------------------------------------
// Coefficient / coefficient_list / coefficient_rules (P01, P02 + multivariado).
// ---------------------------------------------------------------------------

void test_coeficientes() {
  const Expression polynomial = number(3) * pow(Xs(), 2) + number(2) * Xs() + number(1);
  check(coefficient(polynomial, Xs(), 2) == number(3), "P01: coeficiente de x^2 eh 3");
  const std::vector<Expression> list = coefficient_list(polynomial, Xs());
  check(list.size() == 3 && list[0] == number(1) && list[1] == number(2) && list[2] == number(3),
        "P02: coefficient_list(3x^2+2x+1, x) == [1, 2, 3]");
  check(coefficient(polynomial, Xs()) == number(2), "coefficient(..., x) == coeficiente de x^1");
  check(coefficient(number(3) * pow(Xs(), 2) + number(1), Xs()).is_null(),
        "coeficiente ausente devolve NULL, nao zero magico");
  // Outros simbolos sao COEFICIENTES (semântica Coefficient): coeff de x em xy+xz = y+z.
  const Expression mixed = Xs() * Ys() + Zs() * Xs();
  check(equivalent(coefficient(mixed, Xs()), Ys() + Zs()),
        "coefficient(xy+xz, x) == y+z (demais simbolos viram coeficiente)");
  const auto rules = coefficient_rules(polynomial);
  bool p01_rule = false;
  for (const CoefficientRule& rule : rules)
    if (rule.exponents == std::vector<long long>{2} && rule.coefficient == number(3)) p01_rule = true;
  check(rules.size() == 3 && p01_rule,
        "coefficient_rules: uma regra por monomio, expoentes alinhados à lista ordenada");
  check(coefficient_list(Xs() * Ys(), Xs()).empty(),
        "lista de coeficientes multivariada declara ausencia (vazia)");
}

// ---------------------------------------------------------------------------
// Collect: agrupamento canônico + preservação de sinal (E6-07, R30 do suite antigo).
// ---------------------------------------------------------------------------

void test_collect() {
  const Expression grouped = collect(Xs() * Ys() + Zs() * Xs(), Xs());
  check(equivalent(grouped, Xs() * (Ys() + Zs())),
        "E6-07: collect(x*y+x*z, x) agrupa os termos por x (equivalência por diferença canônica)");
  check(equivalent(collect(Xs() + number(3) * Xs(), Xs()), number(4) * Xs()),
        "collect funde termos semelhantes: x+3x == 4x");
  // R30: -(x^2+1) deve continuar negativo; o sinal atravessa a forma coletada.
  const Expression negated = collect(-(pow(Xs(), 2) + number(1)), Xs());
  check(equivalent(negated, -(pow(Xs(), 2) + number(1))),
        "R30: collect preserva o sinal de -(x^2+1)");
  check_pointwise(negated, -(pow(Xs(), 2) + number(1)), {point_xy(3, 0), point_xy(-2, 0)},
                  "R30 numérico exato em x=3 e x=-2: o sinal sobrevive");
  // Fora do domínio polinomial: identidade honesta. O exemplo antigo era -(x^2+1)/2, que deixou de
  // ser fora do domínio depois da politicização exata de pow(literal, inteiro) em poly_canon (divisão
  // por literal é aritmética em Q): agora usa-se a fronteira APROXIMADA (Numeric), que o normalizador
  // recusa por contrato — ausência != palpite.
  const Expression fraction = approximate(Numeric{0.5}) * (pow(Xs(), 2) + number(1));
  // [DES-12] Classe R do contrato docs/reference/contrato_des12_identidade_vs_ausencia.md §2.3:
  // identidade como RECUSA formalmente declarada (fora do domínio polinomial); variável inválida
  // e falha de renderização seguem Ausência explícita — ver a tabela-síntese do contrato.
  check(collect(fraction, Xs()) == fraction,
        "collect recusa forma não-polinomial (~0.5*(x^2+1)) e devolve a entrada");
  // Efeito colateral ASSUMIDO e matematicamente correto: (x^2+1)/2 É polinômio sobre Q, então collect
  // passa a recolhê-lo; a forma coletada continua equivalente à original pelo canal público vigente.
  const Expression half_fraction = (pow(Xs(), 2) + number(1)) / number(2);
  check(equivalent(collect(half_fraction, Xs()), half_fraction),
        "collect((x^2+1)/2, x) recolhe e a forma coletada é equivalente à original");
  check(terms_list(pow(Xs(), 3) + Xs()).size() == 2, "terms_list acha os dois termos somados");
  check(monomial_list(pow(Xs(), 3) + Xs()).size() == 2,
        "monomial_list lista os monômios não-constantes");
}

// ---------------------------------------------------------------------------
// Divisão polinomial exata (P04) e gcd (P03).
// ---------------------------------------------------------------------------

void test_divisao_e_gcd() {
  const Expression quotient =
      polynomial_quotient(pow(Xs(), 2) + number(1), Xs() + number(1), Xs());
  const Expression remainder =
      polynomial_remainder(pow(Xs(), 2) + number(1), Xs() + number(1), Xs());
  check(equivalent(quotient, Xs() - number(1)), "P04: quociente de (x^2+1)/(x+1) eh x-1");
  check(remainder == number(2), "P04: resto de (x^2+1)/(x+1) eh 2");
  check(equivalent(polynomial_quotient(pow(Xs(), 3), Xs(), Xs()), pow(Xs(), 2)),
        "x^3 / x == x^2 (divisão exata)");
  check(polynomial_remainder(pow(Xs(), 3), Xs(), Xs()) == number(0),
        "resto ZERO eh resposta legítima (não ausência) quando a divisão é exata");
  check(polynomial_quotient(sin(Xs()), Xs(), Xs()).is_null() &&
        polynomial_remainder(sin(Xs()), Xs(), Xs()).is_null(),
        "divisor não-polinomial: par null consistente (ausência, nunca lixo)");
  check(polynomial_quotient(pow(Xs(), 2), number(0), Xs()).is_null(),
        "divisão por zero polinomial declara ausência");
  check(equivalent(polynomial_gcd(pow(Xs(), 2) - number(1),
                                  pow(Xs(), 2) - number(2) * Xs() + number(1)),
                   Xs() - number(1)),
        "P03: gcd(x^2-1, x^2-2x+1) == x-1 (normalizado mônico)");
  check(equivalent(polynomial_gcd(pow(Xs(), 2), Xs()), Xs()), "gcd(x^2, x) == x");
  check(polynomial_gcd(sin(Xs()), Xs()).is_null(), "gcd com operando não-polinomial: ausência");
}

// ---------------------------------------------------------------------------
// [ALG-02] gcd paramétrico sobre Q(parâmetros)[x]: coeficientes em Fração canônica
// de átomos livres; normalização MÔNICA na variável principal; constantes/coprimos
// -> null honesto. Fontes: docs/TODO.md §INT-PAR linha gcd + contrato ALG-02.
// ---------------------------------------------------------------------------

void test_gcd_parametrico() {
  const Expression parameter = symbol("a");
  check(equivalent(polynomial_gcd(pow(Xs(), 2) - pow(parameter, 2), Xs() - parameter),
                   Xs() - parameter),
        "ALG-02: gcd(x^2-a^2, x-a) == x-a (gcd mônico em x sobre Q(a)[x])");
  check(equivalent(polynomial_gcd(number(3) * (Xs() - parameter),
                                  number(2) * (Xs() - parameter)),
                   Xs() - parameter),
        "ALG-02: gcd(3*(x-a), 2*(x-a)) == x-a (conteúdo racional cai sob a convenção mônica)");
  check(equivalent(polynomial_gcd(pow(Xs(), 2) - pow(parameter, 2),
                                  pow(Xs(), 2) - parameter * Xs()),
                   Xs() - parameter),
        "ALG-02: gcd(x^2-a^2, x^2-a*x) == x-a");
  check(equivalent(polynomial_gcd(parameter * pow(Xs(), 2) - parameter,
                                  Xs() - number(1)),
                   Xs() - number(1)),
        "ALG-02: gcd(a*x^2-a, x-1) == x-1 (parâmetro como conteúdo, gcd mônico coerente)");
  check(polynomial_gcd(pow(Xs(), 2) + number(1), Xs() - parameter).is_null(),
        "ALG-02: coprimos gcd(x^2+1, x-a) -> null (ausência honesta de gcd não trivial)");
  check(polynomial_gcd(pow(Xs(), 2) - pow(parameter, 2), Xs() - symbol("b")).is_null(),
        "ALG-02: parâmetros sem divisor comum gcd(x^2-a^2, x-b) -> null");
}

// ---------------------------------------------------------------------------
// [ALG-04] collect/coefficient sob coeficientes paramétricos simples: o comportamento
// auditado em docs/TODO.md §INT-PAR linhas 29-30 é DESIGN (corrigido na Fase 3);
// este cenário PINA o comportamento real atual como goldens de regressão.
// ---------------------------------------------------------------------------

void test_collect_coeficiente_parametrico() {
  const Expression pa = symbol("a");
  const Expression pb = symbol("b");
  const Expression quad = pa * pow(Xs(), 2) + pb * Xs();            // a·x² + b·x
  const Expression mixed = pa * pow(Xs(), 2) + pa * Xs() + pb * Xs();  // a·x²+a·x+b·x

  // degree independente dos coeficientes simbólicos (audit linha 29).
  const DegreeResult deg = degree(quad, Xs());
  check(deg.is_polynomial && !deg.is_zero && deg.degree == 2,
        "ALG-04: degree(a*x^2+b*x, x) == 2 apesar dos coeficientes simbólicos");

  // coefficient sem ordem == coeficiente de x^1; posicional n==2 devolve a (audit linha 30).
  check(equivalent(coefficient(quad, Xs()), pb),
        "ALG-04: coefficient(a*x^2+b*x, x) == b (ordem default = x^1)");
  check(equivalent(coefficient(quad, Xs(), 1), pb),
        "ALG-04: coefficient(a*x^2+b*x, x, 1) == b");
  check(equivalent(coefficient(quad, Xs(), 2), pa),
        "ALG-04: coefficient(a*x^2+b*x, x, 2) == a (forma posicional com parâmetro)");
  check(coefficient(quad, Xs(), 0).is_null(),
        "ALG-04: termo constante ausente em a*x^2+b*x -> NULL, não zero fabricado");
  check(coefficient(quad, Xs(), 3).is_null(),
        "ALG-04: ordem acima do grau -> ausência explícita");
  // Validação numérica independente por substituição exata nos parâmetros.
  const std::vector<Pt> coeff_pts = {Pt{{"x", Rational(7)}, {"a", Rational(-3)}, {"b", Rational(5)}}};
  check_pointwise(coefficient(quad, Xs(), 2), pa, coeff_pts,
                  "ALG-04 numérico: coeff(x^2) de a*x^2+b*x em a=-3,b=5,x=7 vale -3");

  // coefficient_list mantém o perímetro univariado declarado: símbolos livres extras
  // declaram ausência (mesma convenção do golden multivariado acima).
  check(coefficient_list(quad, Xs()).empty(),
        "ALG-04: coefficient_list(a*x^2+b*x, x) declara ausência (contrato univariado)");
}

void test_collect_parametrico_alg04() {
  const Expression pa = symbol("a");
  const Expression pb = symbol("b");
  const Expression mixed = pa * pow(Xs(), 2) + pa * Xs() + pb * Xs();  // a·x²+a·x+b·x

  // collect: agrupamento canônico sob coeficientes simbólicos.
  check(equivalent(collect(mixed, Xs()), pa * pow(Xs(), 2) + (pa + pb) * Xs()),
        "ALG-04: collect(a*x^2+a*x+b*x, x) == a*x^2+(a+b)*x (agrupamento por x)");
  check(equivalent(collect(pa * Xs() + pb * Xs(), Xs()), (pa + pb) * Xs()),
        "ALG-04: collect(a*x+b*x, x) == (a+b)*x (coeficientes paramétricos fundem)");
  check(equivalent(collect(pa * pow(Xs(), 2) + number(2) * pa * pow(Xs(), 2), Xs()),
                   number(3) * pa * pow(Xs(), 2)),
        "ALG-04: collect(a*x^2+2*a*x^2, x) == 3*a*x^2 (fusão numérica sobre átomo-symbol)");
  check(equivalent(collect((pa + pb) * Xs() - pb * Xs(), Xs()), pa * Xs()),
        "ALG-04: collect((a+b)*x-b*x, x) == a*x (cancelamento canônico paramétrico)");
  check(equivalent(collect(pa * Xs() + Ys(), Xs()), pa * Xs() + Ys()),
        "ALG-04: collect(a*x+y, x) preserva o termo livre y");
  // Fora do domínio polinomial: identidade honesta (a/x não é polinômio em x).
  check(equivalent(collect(pa / Xs(), Xs()), pa / Xs()),
        "ALG-04: collect(a/x, x) devolve a entrada (não-polinomial, identidade honesta)");
  const std::vector<Pt> pts = {Pt{{"x", Rational(2)}, {"a", Rational(3)}, {"b", Rational(-1)}},
                               Pt{{"x", Rational(-5)}, {"a", Rational(1)}, {"b", Rational(4)}}};
  check_pointwise(collect(mixed, Xs()), pa * pow(Xs(), 2) + (pa + pb) * Xs(), pts,
                  "ALG-04 numérico exato: collect agrupa sem alterar valores em 2 pontos");
}

// ---------------------------------------------------------------------------
// Together / Apart (A05, A06, RF-06) — validação por substituição EXATA.
// Assertion 'equivalent-on-original-domain' do CSV vira: igualdade numérica exata
// nos pontos do domínio comum (denominadores não anulados).
// ---------------------------------------------------------------------------

void test_together_apart() {
  const Expression combined = together(number(1) / Xs() + number(1) / Ys());
  const Expression target = (Xs() + Ys()) / (Xs() * Ys());          // A05: (x+y)/(xy)
  check_pointwise(combined, target,
                  {point_xy(2, 3), point_xy(3, 7), point_xy(5, -2), point_xy(1, 1)},
                  "A05/RF-04: together(1/x+1/y) == (x+y)/(xy) em todo domínio comum");
  check(together(number(1) / (number(1) / Xs())) == Xs(),
        "RF-06: 1/(1/x) achata para x");
  // A06: 1/(x(x+1)) = 1/x - 1/(x+1), válido fora de x ∈ {0, -1}.
  const Expression simple = number(1) / (Xs() * (Xs() + number(1)));
  const Expression decomposed = apart(simple, Xs());
  const Expression ref = number(1) / Xs() - number(1) / (Xs() + number(1));
  const std::vector<std::map<std::string, Rational>> samples = {
      {{"x", Rational(2)}}, {{"x", Rational(-3)}}, {{"x", Rational(1, 2)}}, {{"x", Rational(7)}}};
  check_pointwise(decomposed, ref, samples, "A06: apart(1/(x(x+1))) == 1/x - 1/(x+1) exato");
  check(apart(simple) == decomposed, "apart sem variável detecta a única variável e coincide");
  // [DES-12] Classe R declarada no contrato des12 §2.1: recusas estruturais de apart (quadrática
  // irredutível / multivariado) são identity-by-refusal formal, não lacuna não-declarada; o canal
  // melhor para quem precisa de domínio é GuardedExpression/cancel_with_domain.
  check(apart(number(1) / (pow(Xs(), 2) + number(1)), Xs()) ==
            (number(1) / (pow(Xs(), 2) + number(1))),
        "apart recusa denominador quadrático irredutível estruturalmente (gap documentado)");
  check(apart(number(1) / (Xs() * Ys()), Xs()) == (number(1) / (Xs() * Ys())),
        "apart não resolve factorização multivariada: identidade honesta");
  check_pointwise(apart(pow(Xs(), 2) + number(1), Xs()), pow(Xs(), 2) + number(1),
                  {point_xy(4, 0)}, "apart de polinômio próprio mantém a forma");
}

// ---------------------------------------------------------------------------
// Cancel + domínio (A07, RF-01/02/03/07, D01/D02 na medida da API atual).
// GuardedExpression carrega Assumptions: 'x != 1' vira Nonzero(x-1) — a condição
// viaja JUNTO da forma, exatamente como o header declara.
// ---------------------------------------------------------------------------

void test_cancel_forms() {
  const Expression fraction = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  check(equivalent(cancel(fraction), Xs() + number(1)), "A07/RF-01: cancel((x^2-1)/(x-1)) == x+1");
  check_pointwise(cancel(fraction), Xs() + number(1), points_x({5, -4}),
                  "A07 numérico exato fora do polo: o valor coincide com x+1");
  check(cancel((number(2) * Xs() + number(2)) / (Xs() + number(1))) == number(2),
        "cancel absorve conteúdo: (2x+2)/(x+1) == 2");
}

void test_domain_guards() {
  const Expression fraction = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  // A07 guard: a restrição original x != 1 viaja junto da forma.
  const GuardedExpression guarded = cancel_with_domain(fraction);
  check(equivalent(guarded.expression, Xs() + number(1)),
        "A07: cancel_with_domain devolve a forma simplificada x+1");
  bool nonzero_x_minus_1 = false;
  for (const Assumption& item : guarded.conditions.items())
    if (item.kind == PredicateKind::Nonzero && expr_equal(item.subject, Xs() - number(1)))
      nonzero_x_minus_1 = true;
  check(nonzero_x_minus_1, "A07/RF-01: a condição Nonzero(x-1) viaja no GuardedExpression");

  const std::vector<DomainRestriction> restrictions = domain_restrictions(fraction);
  bool has_guard = false;
  for (const DomainRestriction& restriction : restrictions)
    if (expr_equal(restriction.condition, cond_not_equal(Xs(), number(1)))) has_guard = true;
  check(has_guard, "A07: domain_restrictions reporta explicitamente x != 1");

  // D01/S05: x/x NÃO vale 1 em todo domínio — a restrição x != 0 é reportável.
  bool zero_guard = false;
  for (const DomainRestriction& restriction : domain_restrictions(Xs() / Xs()))
    if (expr_equal(restriction.condition, cond_not_equal(Xs(), number(0)))) zero_guard = true;
  check(zero_guard, "D01/S05: x/x carrega o witness de domínio x != 0");
  check(simplify(Xs() / Xs()) == (Xs() / Xs()),
        "S05: simplify SEM hipóteses mantém x/x (nenhuma validade nova silenciosa)");
  check(refine(Xs() / Xs(), assumptions({nonzero(Xs())})) == number(1),
        "RF-02/03: sob Nonzero(x), o cancelamento entra e x/x == 1");
  check(refine(Xs() / Xs(), Assumptions()) == (Xs() / Xs()),
        "refine sem hipótese: ausência honesta, nada de guard inventado nem cancelado");
}

// F4/F5: condições de domínio registradas E um pipeline expand∘factor∘simplify não-vazio —
// o que segue exige decisão de API (consumidor de GuardedExpression) fica como GAP fixado.
void test_gr_f4_f5_pipeline_nao_vazio() {
  const Expression fraction = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  const GuardedExpression guarded = cancel_with_domain(fraction);
  check(!guarded.conditions.items().empty(),
        "gr-F4: cancel_with_domain SEMPRE registra restrição (stub antigo devolvia vazio)");
  // GAP F4 (decisão adiada): substitute/evaluate_numeric/simplify tomam Expression puro —
  // não existe ponto onde o GuardedExpression possa ser re-aplicado a jusante sem política nova.
  check(substitute(guarded.expression, Xs(), number(2)) ==
            substitute(Xs() + number(1), Xs(), number(2)),
        "GAP F4 fixado: consumidor a jusante recebe só a expressão; condição viaja à mão");
  // F5: hoje expand/factor/simplify são REAIS — idempotência do trio tem conteúdo verificável.
  const Expression poly = make_add({Xs(), number(1)});
  const Expression cubed = pow(poly, 3);
  const Expression expanded = expand(cubed);
  check(expanded != cubed, "gr-F5: expand REALMENTE expande (x+1)³ — pipeline não fecha por vacuidade");
  check(equivalent(simplify(expanded), expanded) && expand(factor(expanded)) == expanded,
        "gr-F5: simplify preserva o valor e expand(factor(p))==p para polinômio concreto");
  const Expression difference = pow(make_add({Xs(), Y()}), 2) - pow(Y(), 2);
  const Expression factored = factor(difference);
  check(!factored.is_null() && factored != difference,
        "gr-F5: factor devolve forma diferente da entrada (não-muda em silêncio)");
}

// ---------------------------------------------------------------------------
// Simplify: S01 + corpus de identidades/folding portado de expression_simplify_tests.
// Cada assert valida VALOR/FORMA canônica, não fidelidade de stub.
// ---------------------------------------------------------------------------

void test_simplify_identidades() {
  check(simplify(Xs() + Xs() + number(2) * Xs()) == number(4) * Xs(),   // S01
        "S01: x+x+2*x -> 4*x (forma canônica coletada)");
  test_simplify_foldings();
}

// [BUG-19] Cancelamento estrutural com expoente FRACIONÁRIO: antes, full_simplify reduzia
// inteiros (x-x→0) mas devolvia a entrada para p-p quando p tinha expoente fracionário —
// a candidata canônica só passava pela camada POLINOMIAL, que recusa potências fracas.
// A correção rota pela forma racional canônica (canon_rational_form): átomos OPAcos +
// homomorfismo de substituição provam zero estrutural SEM hipótese alguma (sound).
void bug19_simplify_expoente_fracionario() {
  const Expression y = Ys();
  const Expression half_inv = pow(y, rational(-1, 2));
  check(full_simplify(pow(Xs(), rational(1, 2)) - pow(Xs(), rational(1, 2))) == number(0),
        "BUG-19: x^(1/2)-x^(1/2) -> 0 (expoente fracionário reduz como inteiro)");
  check(full_simplify(half_inv - half_inv) == number(0), "BUG-19: p-p -> 0 para p=y^(-1/2)");
  check(full_simplify(mul({number(2), mul({rational(1, 2), half_inv})}) - half_inv) == number(0),
        "BUG-19: 2*(1/2*p)-p -> 0 (coeficiente racional aninhado fecha em Q exato)");
  check(full_simplify(pow(Xs(), rational(1, 2)) - pow(Xs(), rational(1, 3))) != number(0),
        "BUG-19 CONTROLE NEGATIVO: x^(1/2)-x^(1/3) NÃO zero (átomos opacos distintos)");
}

// [BUG-20] Normalização de torre de potências: 1/sqrt(y) canoniza para pow(y,-1/2) porque o
// expoente externo é INTEIRO (fusão ((u^r)^n→u^{r·n}) sound sem hipótese — regra já ratificada
// na camada rat_of_pow). CONTROLES: expoente externo fracionário NÃO funde sem positive(base)
// (falsificável em ramos: ((-2)^2)^(1/2)=2≠-2); e refine sob hipótese continua como antes.
void bug20_pow_aninhado_canonico() {
  const Expression y = Ys();
  check(expr_equal(full_simplify(number(1) / sqrt(y)), pow(y, rational(-1, 2))),
        "BUG-20: 1/sqrt(y) -> pow(y,-1/2) (torre (y^(1/2))^-1 funde com expoente inteiro)");
  check(!expr_equal(full_simplify(pow(pow(y, rational(1, 2)), rational(1, 2))),
                    pow(y, rational(1, 4))),
        "BUG-20 CONTROLE NEGATIVO: (y^(1/2))^(1/2) permanece ANINHADA sem positive(y)");
  check(refine(pow(pow(y, rational(1, 2)), 2), Assumptions{}.with(positive(y))) == y,
        "BUG-20 CONTROLE: refine((sqrt(y))^2, positive(y)) == y preservado (caminho antigo)");
}

// [BUG-21] Fusão base^a·base^b → base^{a+b} com expoentes RACIONAIS — SOMENTE sob a hipótese
// DECLARADA positive(base) (canal Assumptions; dentro de ℝ⁺ todas as convenções de potência
// coincidem, logo a identidade é incondicional no domínio declarado).
void bug21_fusao_positivos() {
  const Expression x = Xs();
  const Expression y = Ys();
  const auto pos_x = Assumptions().with(positive(x));
  const auto pos_y = Assumptions().with(positive(y));
  // POSITIVOS: fusão com soma exata via canon_rat_add (numerically-evidence: em x=4, √x·√x=4).
  const Expression root_sq = make_mul({pow(x, rational(1, 2)), pow(x, rational(1, 2))});
  check(expr_equal(full_simplify(root_sq, pos_x), x),
        "BUG-21: x^(1/2)*x^(1/2) -> x SOB positive(x) (identidade confirmada por mpmath dps60)");
  check(expr_equal(full_simplify(make_add({root_sq, make_mul({number(-1), x})}), pos_x),
                   number(0)),
        "BUG-21: x^(1/2)*x^(1/2) - x -> 0 SOB positive(x) (prova fechada)");
  check(expr_equal(full_simplify(
            make_mul({pow(y, rational(1, 3)), pow(y, rational(2, 3))}), pos_y),
            y), "BUG-21: y^(1/3)*y^(2/3) -> y SOB positive(y) (denominadores distintos fundem)");
  check(expr_equal(full_simplify(
            make_mul({number(2), pow(x, rational(1, 3)), pow(x, rational(2, 3))}), pos_x),
            make_mul({number(2), x})),
        "BUG-21: 2*x^(1/3)*x^(2/3) -> 2*x SOB positive(x) (coeficiente racional intacto)");
  check(expr_equal(full_simplify(
            make_mul({pow(x, rational(1, 2)), pow(x, rational(-1, 2))}), pos_x),
            number(1)), "BUG-21: x^(1/2)*x^(-1/2) -> 1 SOB positive(x) (soma zero; x>0 ⇒ x≠0)");
  check_pointwise(full_simplify(root_sq, pos_x), x, points_x({4}),
                  "numeric-evidence: valor da forma fundida em x=4 (raiz exata 2·2=4)");
}

// CONTROLES NEGATIVOS do BUG-21: onde a fusão NÃO pode publicar — sem hypothesis, bases
// distintas, expoente simbólico, base negativa e o canal nonzero puro (DEC-09=A intocado —
// assimetria deliberada: nonzero NÃO reabre a fusão).
void bug21_fusao_controles_negativos() {
  const Expression x = Xs();
  const Expression y = Ys();
  const auto pos_x = Assumptions().with(positive(x));
  const Expression root_sq = make_mul({pow(x, rational(1, 2)), pow(x, rational(1, 2))});
  check(!expr_equal(full_simplify(root_sq), x),
        "BUG-21 CONTROLE NEGATIVO: SEM hypothesis x^(1/2)*x^(1/2) NÃO funde (ramos/convenções)");
  check(!expr_equal(
            full_simplify(make_mul({pow(x, rational(1, 2)), pow(y, rational(1, 2))}),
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

// [DEC-09=A docs/TODO.md §DEC §DEC-09] Pin extraído p/ helper (função ≤30 linhas).
// Antes: simplify(pow(x,0)) == number(1) sem hipótese. Sem Nonzero(x) o kernel devolve AUSÊNCIA
// e a forma canônica não colapsa (honestidade). Com nonzero(x) o par é PROVADO via equivalent
// (EQ-28b em core_integrity); simplify ainda não o colapsa porque collect_canonical_transformation
// fixa Assumptions() vazias (canal de hypotheses de entrada — gap pré-existente ligado a DEC-05;
// pin honesto até lá, não enfraquecido para passar).
void dec09_simplify_foldings_pins() {
  check(simplify(pow(Xs(), number(0))) != number(1),
        "DEC-09=A: x^0 sem hypothesis NÃO colapsa para 1 (ausência honesta)");
  check(simplify(pow(Xs(), number(0)), assumptions({nonzero(Xs())})) != number(1),
        "DEC-09=A: x^0 com nonzero(x) segue ≠1 em simplify hoje (gap canal Assumptions; ver EQ-28b)");
}

void test_simplify_foldings() {
  check(simplify(Xs() + number(0)) == Xs(), "x+0 == x");
  check(simplify(number(0) * Xs()) == number(0), "0*x == 0");
  check(simplify(number(1) * Xs()) == Xs(), "1*x == x");
  check(simplify(pow(Xs(), number(1))) == Xs(), "x^1 == x");
  dec09_simplify_foldings_pins();   // pins DEC-09=A do expoente zero
  check(simplify(number(2) + number(3)) == number(5), "folding: 2+3 == 5");
  check(simplify(number(2) - number(3)) == number(-1), "folding: 2-3 == -1");
  check(simplify(-(number(-1))) == number(1), "folding: -(-1) == 1");
  check(simplify(pow(pow(Xs(), 2), 3)) == pow(Xs(), 6), "(x^2)^3 == x^6");
  check_pointwise(simplify(number(2) * Xs() * (number(4) * Xs())), number(8) * pow(Xs(), 2),
                  points_x({3}), "(2x)(4x) == 8x^2 valor exato em x=3");
  check(equivalent(simplify(number(3) * Xs() * Xs()), number(3) * pow(Xs(), 2)),
        "3*x*x == 3x^2 por equivalência canônica");
  // integration-pending (algebra-expand-factor): candidatas expandida/fatorada reais.
  const auto expanded_forms = candidate_forms((Xs() + number(1)) * (Xs() + number(2)),
                                              Assumptions(), SimplifyOptions{});
  check(any_candidate_equivalent(expanded_forms, pow(Xs(), 2) + number(3) * Xs() + number(2)),
        "integration-pending/A01: candidata equivalente a x^2+3x+2 existe na lista");
  const auto binomial_forms = candidate_forms(pow(Xs() + number(1), 3), Assumptions(),
                                              SimplifyOptions{});
  check(any_candidate_equivalent(binomial_forms,
                                 pow(Xs(), 3) + number(3) * pow(Xs(), 2) +
                                     number(3) * Xs() + number(1)),
        "integration-pending/A02: candidata equivalente ao binômio expandido existe");
  const auto factored_forms = candidate_forms(pow(Xs(), 2) - number(5) * Xs() + number(6),
                                              Assumptions(), SimplifyOptions{});
  check(any_candidate_equivalent(factored_forms, (Xs() - number(2)) * (Xs() - number(3))),
        "integration-pending/A03: candidata fatorada (x-2)(x-3) existe na lista");
  check(simplify(abs(Xs())) == abs(Xs()),
        "sem hipóteses abs(x) permanece (|x| != x em geral — honestidade)");
}

// ---------------------------------------------------------------------------
// Critério injetável, determinismo, limites e presets por escopo.
// ---------------------------------------------------------------------------

void test_candidatos_criterio() {
  check(std::string(transformation_scope_name(TransformationScope::Automatic)) == "automatic",
        "escopo Automatic tem nome diagnosticável");
  check(!default_transformations(TransformationScope::Automatic).empty(),
        "preset Automatic agora traz transformações REAIS (não mais vazio de stub)");
  check(default_transformations(TransformationScope::Extended).size() >
            default_transformations(TransformationScope::Automatic).size(),
        "preset Extended é o superset usado por full_simplify");
  test_candidatos_ordem_limites();
}

void test_candidatos_ordem_limites() {
  const Expression source = Xs() + Xs() + number(2) * Xs();
  const auto first = candidate_forms(source, Assumptions(), SimplifyOptions{});
  const auto second = candidate_forms(source, Assumptions(), SimplifyOptions{});
  check(first.size() == second.size() && first.front() == second.front(),
        "geração de candidatas é determinística (contrato C1)");
  check(!first.empty() && first.front() == number(4) * Xs(),
        "candidatas ordenadas por custo crescente; a melhor vence o critério");
  const Expression canonical = number(4) * Xs();
  check(best_candidate(canonical, Assumptions(), SimplifyOptions{}) == canonical,
        "sem forma melhor, a entrada vence (nada de reordenação arbitrária)");

  SimplifyOptions tight;
  tight.limits.max_nodes = 4;
  check(candidate_forms((Xs() + number(1)) * (Xs() + number(2)), Assumptions(), tight).size() == 1,
        "limites cortam candidatas acima do orçamento de nós");

  SimplifyOptions custom;
  custom.transformations = {[](const Expression& expression) { return expression; }};
  check(simplify(pow(Xs() + number(1), 3), Assumptions(), custom) == pow(Xs() + number(1), 3),
        "lista própria de transformações SUBSTITUI o preset (opções viajam puras)");

  SimplifyOptions leafy;
  leafy.cost = leaf_count_cost();
  check(best_candidate(source, Assumptions(), leafy) == number(4) * Xs(),
        "critério alternativo (leaf count) também escolhe 4*x");
}

// ---------------------------------------------------------------------------
// Refine sob hipóteses (S03, S04, RF-07): regras seguras só quando declaradas.
// ---------------------------------------------------------------------------

void test_refine_hipoteses() {
  check(refine(abs(Xs()), assumptions({positive(Xs())})) == Xs(),       // S03
        "S03: refine(abs(x), positive(x)) == x");
  check(refine(sqrt(pow(Xs(), 2)), assumptions({positive(Xs())})) == Xs(),   // S04
        "S04: refine(sqrt(x^2), positive(x)) == x");
  check(refine(sqrt(pow(Xs(), 2)), Assumptions()) == sqrt(pow(Xs(), 2)),
        "sem positive(x), sqrt(x^2) == |x| != x: a hypothesis é OBRIGATÓRIA");
  check(refine(abs(Xs()), Assumptions()) == abs(Xs()),
        "refine sem hipóteses não inventa simplificação");
  // RF-07: sob a hipótese declarada x != 1, o cancelamento deixa de ampliar domínio.
  const Expression fraction = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  check(refine(fraction, assumptions({nonzero(Xs() - number(1))})) ==
            (Xs() + number(1)),
        "RF-07: sob Nonzero(x-1), refine reduz (x^2-1)/(x-1) para x+1");
  check(refine(fraction, Assumptions()) != (Xs() + number(1)),
        "RF-01 sem hipótese: a forma NÃO pode perder a restrição de domínio");
}

// ROAD-001 (triagem roadmap v0.4 §2.1): sqrt(x·x) -> x sob positive(x) na forma PRODUTO.
// Esperado construído por definição (x>0 ⇒ raiz quadrada principal de x² é x), nunca da saída
// do motor; casos onde a resposta correta é RECUSAR entram como igualdade com a entrada.
void test_refine_produto_quadrado_road001() {
  check(refine(sqrt(Xs() * Xs()), assumptions({positive(Xs())})) == Xs(),
        "R01: refine(sqrt(x*x), positive(x)) == x (forma produto, resíduo do tour)");
  check(refine(sqrt(Ys() * Ys()), assumptions({positive(Ys())})) == Ys(),
        "R02: outra variável — a família, não só o caso pinado");
  check(refine(number(2) * sqrt(Xs() * Xs()), assumptions({positive(Xs())})) ==
            number(2) * Xs(),
        "R03: escala por fora — 2·sqrt(x*x) = 2x sob positive(x)");
  check(refine(sqrt(Xs() * Xs()), Assumptions()) == sqrt(Xs() * Xs()),
        "R04 sem positive(x): permanece a entrada (o certo seria |x| — ausência honesta)");
  check(refine(sqrt(Xs() * Ys()), assumptions({positive(Xs()), positive(Ys())})) ==
            sqrt(Xs() * Ys()),
        "R05 produto não-quadrado perfeito: recusa honesta");
  check(refine(sqrt(Xs() * Xs() * Xs()), assumptions({positive(Xs())})) ==
            sqrt(Xs() * Xs() * Xs()),
        "R06 expoente ímpar não colapsa — recusa honesta");
}

// T02/COR-03 (D7): inteiro grande atravessa evaluate_numeric EXATO — a politicização
// numérica nunca contamina Rational com double, mesmo fora do intervalo de long long.
void test_avaliacao_numerica_grande_d7() {
  const Integer big = Integer::from_decimal("12345678901234567890123456789");
  const Expression square = evaluate_numeric(mul({number(big), number(big)}));
  check(square.type() == NodeType::Rational && !is_approximate(square),
        "big·big permanece Rational (sem decimal — D29)");
  // Independente: bate com a multiplicação Integer feita diretamente no teste.
  check(square == number(big * big), "independente: big·big == big*big calculado à parte");
  // Diferença exata por outro caminho: big² − big·big = 0 sem arredondamento.
  check(evaluate_numeric(pow(number(big), N(2)) - mul({number(big), number(big)})) ==
            number(0),
        "big²−big² = 0 EXATO via evaluate_numeric (tolerância zero, mission §7)");
}

// ---------------------------------------------------------------------------
// DEC-01(B): rational_equivalent — prova por FUNÇÃO RACIONAL no dominio comum,
// com as restricoes de dominio publicadas (canal GuardedExpression/Assumptions).
// DUPLA verificacao por identidade provada: (i) TRUE pelo canal guardado e
// (ii) avaliacao numerica EXATA nos pontos racionais onde ambos os lados sao
// definidos (tolerancia zero, mission §7). D01/D04 permanecem NAO-provados no
// equivalent() BOOL publico — pinado em core_integrity_test; este canal e porta
// ADICIONAL, nunca substituição.
// ---------------------------------------------------------------------------

void test_rat_equiv_directas_a05_a06() {
  // A05: 1/x+1/y ≡ (x+y)/(xy) — PROVADO publicamente pela primeira vez (COR-04 destravado).
  const Expression a05_lhs = number(1) / Xs() + number(1) / Ys();
  const Expression a05_rhs = (Xs() + Ys()) / (Xs() * Ys());
  const auto a05 = rational_equivalent(a05_lhs, a05_rhs);
  check(a05 && expr_equal(a05->expression, a05_lhs),
        "A05: 1/x+1/y ≡ (x+y)/(xy) provado pelo canal racional-guardado");
  check(a05 && a05->conditions.has_nonzero(Xs()) && a05->conditions.has_nonzero(Ys()),
        "A05: o dominio comum é publicado — Nonzero(x) e Nonzero(y) viajam na condicao");
  check_pointwise(a05_lhs, a05_rhs,
                  {point_xy(2, 3), point_xy(-5, 2), point_xy(1, 7), point_xy(3, -4)},
                  "A05 segunda verificação: avaliação exata coincide em pontos racionais definidos");

  // A06: 1/(x(x+1)) ≡ 1/x − 1/(x+1), válido fora de x ∈ {0, −1}.
  const Expression a06_lhs = number(1) / (Xs() * (Xs() + number(1)));
  const Expression a06_rhs = number(1) / Xs() - number(1) / (Xs() + number(1));
  const auto a06 = rational_equivalent(a06_lhs, a06_rhs);
  check(a06 && a06->conditions.has_nonzero(Xs()) &&
            a06->conditions.has_nonzero(Xs() + number(1)),
        "A06: prova vale fora dos polos; Nonzero(x) e Nonzero(x+1) são publicados");
  check_pointwise(a06_lhs, a06_rhs,
                  {Pt{{"x", Rational(2)}}, Pt{{"x", Rational(-3)}},
                   Pt{{"x", Rational(1, 2)}}, Pt{{"x", Rational(7)}}},
                  "A06 segunda verificação: apart/cancel independente coincide em pontos exatos");
}

void test_rat_equiv_dominio_d01_d04() {
  // A07 no canal novo: cancelação publica a restricao original como condição.
  const Expression fraction = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  const auto a07 = rational_equivalent(fraction, Xs() + number(1));
  check(a07 && a07->conditions.has_nonzero(Xs() - number(1)),
        "A07/RF-01: (x^2-1)/(x-1) ≡ x+1 sob a condição Nonzero(x-1) publicada");
  check_pointwise(fraction, Xs() + number(1), points_x({5, -4}),
                  "A07 segunda verificação: valores coincidem fora do polo x=1");

  // D01 no canal guardado: x/x ≡ 1 como FUNÇÃO RACIONAL, mas com restrição x≠0 publicada
  // (não é um true silencioso); o equivalent() BOOL permanece false — as duas portas coexistem.
  const auto d01 = rational_equivalent(Xs() / Xs(), number(1));
  check(d01 && d01->conditions.has_nonzero(Xs()),
        "D01-canal-novo: x/x ≡ 1 é provado NO DOMINIO COMUM com Nonzero(x) publicado");
  check(!equivalent(Xs() / Xs(), number(1)),
        "D01-BOOL intacto: equivalent() público continua sem prova (contrato estrito)");

  // D04 no canal guardado: 0*(1/x) ≡ 0 só sob x≠0 — a restrição nunca some.
  const auto d04 = rational_equivalent(mul({number(0), number(1) / Xs()}), number(0));
  check(d04 && d04->conditions.has_nonzero(Xs()),
        "D04-canal-novo: 0*(1/x) ≡ 0 vale no domínio comum com Nonzero(x) publicado");
  check(!equivalent(mul({number(0), number(1) / Xs()}), number(0)),
        "D04-BOOL intacto: equivalent() público não deixa o zero absorver 1/x");
}

void test_rat_equiv_ausencias() {
  // Ausências HONESTAS do canal novo: cada caso devolve nullopt explícito.
  check(!rational_equivalent(approximate(Numeric{0.5}), rational(1, 2)),
        "NS-05 ausente: Numeric aproximado está fora do domínio racionalizável");
  check(!rational_equivalent(Expression{}, number(1)) &&
            !rational_equivalent(number(1), Expression{}),
        "entrada malformada (Expressão nula) vira ausência explícita, sem exceção");
  check(!rational_equivalent(number(1) / Xs(), number(1) / (Xs() + number(1))),
        "funções genuinamente distintas: 1/x vs 1/(x+1) NÃO são provadas (ausência)");
  check(!rational_equivalent(pow(sin(Xs()), 2) + pow(cos(Xs()), 2), number(1)),
        "identidade transcendental (sen²+cos²≡1) exige trig_identities — ausência aqui");

  // Átomos transcendentes entram opacos no canon: s/s≡1 continua SOUND sobre o átomo
  // s=sin(x), e a condição publicada inclui justamente a nulabilidade do próprio átomo.
  const auto opaque = rational_equivalent(sin(Xs()) / sin(Xs()), number(1));
  check(opaque && opaque->conditions.has_nonzero(sin(Xs())),
        "átomo opaco: sin(x)/sin(x) ≡ 1 sob Nonzero(sin(x)) — domínio publicado, não silencioso");

  // Premissa do chamador entra na conjunção SEM duplicar a restrição detectada.
  const auto under_premise =
      rational_equivalent(Xs() / Xs(), number(1), assumptions({nonzero(Xs())}));
  check(under_premise && under_premise->conditions.size() == 1 &&
            under_premise->conditions.has_nonzero(Xs()),
        "premissas propagam sem duplicação: condições = premissa ∪ restrições (dedup)");
}

// ---------------------------------------------------------------------------
// [DEC-05 fase 1 / COR-05] Canal duplo: substitute/simplify ACEITAM GuardedExpression,
// CONSUMEM as condiciones e REPROPAGAN a restriccion na saida. Cada golden lleva dupla
// verificacion: (i) contenido REAL de las conditions y (ii) contraste numerico-exacto o
// con el camino sin hypothesis.
// ---------------------------------------------------------------------------

Expression cor05_fraction() {
  return (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
}

void test_cor05_substitute_viaja() {
  const GuardedExpression guarded = cancel_with_domain(cor05_fraction());   // {x+1, Nonzero(x-1)}

  // (i) La condicion NO se descarta: viaja por el reemplazo x->y como Nonzero(y-1).
  const GuardedExpression moved = substitute(guarded, Xs(), Ys());
  check(moved.expression == (Ys() + number(1)), "COR-05: substitute aplica la forma y+1");
  check(moved.conditions.has_nonzero(Ys() - number(1)),
        "COR-05(i): Nonzero(x-1) se repropaga como Nonzero(y-1) bajo x->y");

  // (ii) Verificacion independiente por aritmetica racional EXACTA: el valor en un punto
  // permitido coincide entre la forma sustituida y la fraccion original.
  const auto moved_value = evaluate_exact(moved.expression, {{"y", Rational(4)}});
  const auto origin_value = evaluate_exact(cor05_fraction(), {{"x", Rational(4)}});
  check(moved_value && origin_value && *moved_value == *origin_value && *moved_value == Rational(5),
        "COR-05(ii): y=4 da exactamente 5 - igual que (x^2-1)/(x-1) en x=4");

  // Contraste con el camino SIN hypothesis: forma estructural identica (misma cancelacion)
  // pero al ser un Expression puro no hay lugar donde la condition pueda viajar.
  const Expression bare = substitute(cancel(cor05_fraction()), Xs(), Ys());
  check(expr_equal(bare, moved.expression),
        "COR-05 contraste: el camino puro produce la misma forma y NO puede portar el dominio");
}

void test_cor05_substitute_adversarial() {
  // Adversarial de soundness: el punto sustituido cae DENTRO del dominio vetado.
  const GuardedExpression banned =
      substitute(cancel_with_domain(cor05_fraction()), Xs(), number(1));
  check(banned.expression.is_null() && banned.conditions.empty(),
        "COR-05 adversarial: x=1 bajo Nonzero(x-1) => ausencia explicita (Nonzero(0) colapsa)");

  // x/x bajo Nonzero(x): el witness sobrevive al renombrar; la condicion no se pierde.
  const GuardedExpression renamed =
      substitute(GuardedExpression{cancel(Xs() / Xs()), assumptions({nonzero(Xs())})}, Xs(), Ys());
  check(renamed.expression == number(1) && renamed.conditions.has_nonzero(Ys()),
        "COR-05: x/x bajo Nonzero(x) conserva Nonzero(y) tras x->y");

  // Denominador NUEVO introducido por la sustitucion queda registrado (x -> 1/y obliga y != 0).
  const GuardedExpression inverted =
      substitute(GuardedExpression{Xs() / Xs(), assumptions({nonzero(Xs())})}, Xs(),
                 number(1) / Ys());
  check(inverted.conditions.has_nonzero(Ys()),
        "COR-05: x->1/y registra Nonzero(y) del denominador nuevo en la salida");
}

void test_cor05_simplify_consume() {
  // simplify consume el guard como PREMISA (el cancelamiento guardado entra, S05) y lo
  // repropaga en la salida.
  const GuardedExpression raw{cor05_fraction(), assumptions({nonzero(Xs() - number(1))})};
  const GuardedExpression simplified = simplify(raw);
  check(equivalent(simplified.expression, Xs() + number(1)),
        "COR-05: simplify consume Nonzero(x-1) como premisa y admite el cancelamento");
  check(simplified.conditions.has_nonzero(Xs() - number(1)),
        "COR-05(i): el witness Nonzero(x-1) viaja hasta la salida de simplify");

  // El witness sobrevive a un SEGUNDO estagio del canal guardado (rename x->z):
  // substitute(simplify(guarded)) repropaga de nuevo, no lo descarta en la cadena.
  const GuardedExpression chained = substitute(simplified, Xs(), Zs());
  check(chained.conditions.has_nonzero(Zs() - number(1)),
        "COR-05(i): Nonzero viaja por dos estagios guardados seguidos (rename x->z)");
}

void test_cor05_simplify_adversarial() {
  // Adversarial de soundness: guard SIN condicion => el cancelamento sigue vedado (S05/D01)
  // y aun asi la salida PUBLICA el denominador como testigo (kind Nonzero presente).
  const GuardedExpression unsimplified = simplify(GuardedExpression{cor05_fraction(), Assumptions()});
  check(!expr_equal(unsimplified.expression, Xs() + number(1)),
        "COR-05 adversarial: sin hypothesis simplify NO publica x+1 (S05 intacto)");
  bool denominator_published = false;
  for (const Assumption& item : unsimplified.conditions.items())
    if (item.kind == PredicateKind::Nonzero && !item.subject.is_null()) denominator_published = true;
  check(denominator_published,
        "COR-05: incluso la forma no-cancelada publica su denominador en la salida");

  // D01/D04 permanecen FALSE en equivalent() bool: contrato estricto intacto.
  check(!equivalent(Xs() / Xs(), number(1)), "D01-BOOL intacto tras COR-05");
  check(!equivalent(mul({number(0), number(1) / Xs()}), number(0)), "D04-BOOL intacto tras COR-05");

  // GAP honesto fijado: consumidores PUROS aguas abajo (expand/compose/apply) siguen sin
  // recibir el guard - la condicion se pierde ahi por diseno de la superficie actual.
  // Comportamiento presente pinado (expand reordena la suma y devuelve Expression puro);
  // el transporte end-to-end por pipelines largos es FASE 2 de DEC-05 (no se finge soporte).
  const Expression dropped = expand(cancel_with_domain(cor05_fraction()).expression);
  check(expr_equal(dropped, make_add({number(1), Xs()})),
        "GAP fijado (DEC-05 fase 2): expand sobre .expression recibe solo la forma pura");
}

// ---------------------------------------------------------------------------
// [ALG-05] Quotient/remainder PARAMÉTRICO em Q(átomos-livres)[x]: símbolos livres extras
// entram como COEFICIENTES (gate "só x" relaxado; canon MonoKey/atom_key).
// DUPLA verificação por caso: (i) identidade euclidiana num = q*den + r provada por
// canonicalização exata (equivalent = diferença canônica nula); (ii) substituição racional
// EXATA nos parâmetros com tolerância zero (mission §7). Leading coefficient do divisor
// possivelmente nulo ou forma fora do domínio => AUSENÇA honesta (null): a assinatura pública
// não transporta Assumptions e ausência > palpite condicional.
// ---------------------------------------------------------------------------

// Identidade de divisão verificada DOS DOIS JEITOS: diferença canônica + pontos racionais.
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

void test_quociente_diferenca_quadrados_alg05() {
  const Expression pa = symbol("a");

  // Caso da spec: (x^2-a^2)/(x-a) -> x+a, resto ZERO (divisão EXATA paramétrica).
  const Expression sq_diff = pow(Xs(), 2) - pow(pa, 2);
  const Expression linear = Xs() - pa;
  const Expression q1 = polynomial_quotient(sq_diff, linear, Xs());
  const Expression r1 = polynomial_remainder(sq_diff, linear, Xs());
  check(equivalent(q1, Xs() + pa), "ALG-05: quociente de (x^2-a^2)/(x-a) == x+a");
  check(r1 == number(0), "ALG-05: resto da divisão exata é 0 legítimo (não ausência)");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(5)}, {"a", Rational(3)}}},
                               Pt{{"x", Rational(-2)}, {"a", Rational(7)}},
                               Pt{{"x", Rational(1, 2)}, {"a", Rational(-4)}}};
  check_division_identity(sq_diff, linear, q1, r1, pts,
                          "ALG-05: (x^2-a^2) = (x-a)*(x+a) + 0");
}

void test_divisao_resto_nao_nulo_alg05() {
  const Expression pb = symbol("b");
  const Expression pc = symbol("c");

  // Resto NÃO-nulo paramétrico: (x^3+b)/(x-c) -> q=x^2+cx+c^2, r=b+c^3.
  const Expression cubic_plus_b = pow(Xs(), 3) + pb;
  const Expression x_minus_c = Xs() - pc;
  const Expression q2 = polynomial_quotient(cubic_plus_b, x_minus_c, Xs());
  const Expression r2 = polynomial_remainder(cubic_plus_b, x_minus_c, Xs());
  check(equivalent(q2, make_add({pow(Xs(), 2), pc * Xs(), pow(pc, 2)})),
        "ALG-05: quociente de (x^3+b)/(x-c) == x^2+c*x+c^2");
  check(equivalent(r2, make_add({pb, pow(pc, 3)})),
        "ALG-05: resto de (x^3+b)/(x-c) == b+c^3");
  const DegreeResult rem_degree = degree(r2, Xs());
  check(rem_degree.is_polynomial && !rem_degree.is_zero && rem_degree.degree == 0,
        "ALG-05: grau_x(resto)=0 < grau_x(divisor)=1 (contrato euclidiano)");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(4)}, {"b", Rational(2)}, {"c", Rational(-1)}}},
                               Pt{{"x", Rational(-3)}, {"b", Rational(5, 2)}, {"c", Rational(2)}}};
  check_division_identity(cubic_plus_b, x_minus_c, q2, r2, pts,
                          "ALG-05: (x^3+b) = (x-c)*(x^2+cx+c^2) + (b+c^3)");
}

void test_divisao_constante_alg05() {
  const Expression pa = symbol("a");

  // Divisor constante com líder RACIONAL (não anulável): (2*a*x^2+4*a*x+6)/2.
  const Expression doubled =
      number(2) * pa * pow(Xs(), 2) + number(4) * pa * Xs() + number(6);
  const Expression q3 = polynomial_quotient(doubled, number(2), Xs());
  const Expression r3 = polynomial_remainder(doubled, number(2), Xs());
  check(equivalent(q3, pa * pow(Xs(), 2) + number(2) * pa * Xs() + number(3)),
        "ALG-05: quociente de (2ax^2+4ax+6)/2 == a*x^2+2ax+3");
  check(r3 == number(0), "ALG-05: resto da divisão por constante inteira é 0");
  const std::vector<Pt> pts = {{Pt{{"x", Rational(3)}, {"a", Rational(-5)}}},
                               Pt{{"x", Rational(-1, 3)}, {"a", Rational(7)}}};
  check_division_identity(doubled, number(2), q3, r3, pts,
                          "ALG-05: 2ax^2+4ax+6 = 2*(ax^2+2ax+3) + 0");
}

void test_divisao_parametrica_adversarial_alg05() {
  const Expression pa = symbol("a");
  const Expression pb = symbol("b");

  // Leading coefficient POSSIVELMENTE nulo: (a*x+b)/(a*x-1) só divide sob a != 0; sem canal
  // público de Assumptions na assinatura, a resposta honesta é AUSENÇA (nunca condição muda).
  check(polynomial_quotient(pa * Xs() + pb, pa * Xs() - number(1), Xs()).is_null() &&
        polynomial_remainder(pa * Xs() + pb, pa * Xs() - number(1), Xs()).is_null(),
        "ALG-05 adversarial: divisor com líder 'a' anulável -> null honesto (condição não publicada)");
  // Divisor CONSTANTE paramétrico (líder 'a'): mesma fronteira — anulação destrói o resultado.
  check(polynomial_quotient(pa * pow(Xs(), 2), pa, Xs()).is_null(),
        "ALG-05 adversarial: divisor constante paramétrico 'a' -> null (a pode anular)");
  // Variável declarada fora dos operandos: divisor efetivamente constante em x... mas o
  // líder vira o polinômio inteiro em coeficiente — ausência honesta também aqui.
  check(polynomial_quotient(pow(Xs(), 2) + number(1), Xs() + pa, Ys()).is_null(),
        "ALG-05 adversarial: variável 'y' ausente do divisor -> null (domínio declarado não bate)");

  // Fora do domínio polinomial: Expoente fraco e Complex aproximado NS-05 seguem barrados.
  check(polynomial_quotient(sqrt(Xs()), Xs(), Xs()).is_null(),
        "ALG-05: sqrt(x) expoente fraco -> null (fora do domínio, fronteira intacta)");
  check(polynomial_remainder(approximate(Numeric{0.5}) * pow(Xs(), 2), Xs(), Xs()).is_null(),
        "ALG-05: coeficiente ~0.5 aproximado (NS-05) -> null (ausência, não arredondamento)");

  // Regressão estrutural: nulidade segue nula com átomos livres presentes.
  check(polynomial_quotient(pow(Xs(), 2) - pow(pa, 2), pa - pa, Xs()).is_null(),
        "ALG-05 regressão: divisor canonicamente zero (a-a) -> null");
}

}  // namespace

// ---------------------------------------------------------------------------
// [COR-02] Fronteira das APIs que devolvem Expression puro: quando a operação NÃO decide,
// o canal tem que DIZER isso. Dois cortes sound desta onda (ver docs/TODO.md COR-02):
//   * collect() com variável que não canonicaliza a um átomo passa a devolver AUSÊNCIA, em vez
//     da identidade silenciosa — alinhando com as irmãs coefficient()/exponent();
//   * simplify/full_simplify/best_candidate sob ResourceLimits que CORTOU candidatas devolvem
//     ausência em vez da entrada disfarçada de resposta convergida.
// A política pinada anterior ("identidade honesta": a/x, apart/factor fora do domínio) NÃO muda.
// Dupla verificação: forma canônica + avaliação racional EXATA por substituição (§7).
// ---------------------------------------------------------------------------

namespace {

Expression parametric_polynomial() {
  return mul({symbol("a"), pow(Xs(), 2)}) + mul({symbol("b"), Xs()});   // a·x² + b·x
}

void test_cor02_collect_variavel_invalida() {
  const Expression polynomial = parametric_polynomial();
  // ADVERSARIAIS: variável composta/lista/nula eram identidade muda; agora são ausência nomeada.
  check(collect(polynomial, Xs() + number(1)).is_null(),
        "COR-02: collect quanto a x+1 ⇒ AUSÊNCIA (antes identidade muda; coefficient já devolvia null)");
  check(collect(polynomial, list({Xs()})).is_null(),
        "COR-02: collect quanto a uma LISTA ⇒ AUSÊNCIA determinística");
  check(collect(polynomial, Expression()).is_null(),
        "COR-02: variável nula ⇒ AUSÊNCIA (mesma política das irmãs)");
  // CONTROLE 1: variável atômica continua COLETANDO (nenhuma regressão funcional).
  const Expression gathered = collect(polynomial, Xs());
  check(!gathered.is_null() && equivalent(gathered, polynomial) && terms_list(gathered).size() == 2,
        "COR-02 controle: collect(a·x²+b·x, x) segue agrupando por x (equivalente, 2 termos)");
  // CONTROLE 2 (independente): avaliação racional EXATA em pontos — nada numérico foi perdido.
  bool points_exact = true;
  for (const Pt& point : std::vector<Pt>{Pt{{"x", Rational(3)}, {"a", Rational(2)}, {"b", Rational(-1)}},
                                         Pt{{"x", Rational(-2)}, {"a", Rational(1)}, {"b", Rational(5)}}}) {
    const auto collected_value = evaluate_exact(gathered, point);
    const auto original_value = evaluate_exact(polynomial, point);
    points_exact = points_exact && collected_value && original_value && *collected_value == *original_value;
  }
  check(points_exact, "COR-02 controle nº2: collect preserva o VALOR em pontos racionais exatos");
  // PIN INTACTO: recusa por forma fora do domínio continua sendo identidade (decisão humana/DES).
  check(collect(symbol("a") / Xs(), Xs()) == symbol("a") * pow(Xs(), -1),
        "PIN intacto: collect(a/x, x) continua devolvendo a identidade ('identidade honesta')");
}

void test_cor02_simplify_truncamento_mascarado() {
  const Expression source = pow(Xs() + number(1), number(8));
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
  // CONTROLE: sem aperto o caminho converge e o valor é preservado (equivalência + ponto exato).
  const Expression converged = simplify(source);
  const Pt point{{"x", Rational(2)}};
  check(!converged.is_null() && equivalent(converged, source) &&
            evaluate_exact(converged, point) == evaluate_exact(source, point),
        "COR-02 controle: com orçamento padrão simplify converge e mantém o valor em x=2 EXATO");
  // Determinismo (C1): repetir produz a MESMA ausência/forma, sem estado global.
  check(simplify(source, Assumptions{}, tight).is_null() &&
            simplify(source, Assumptions{}, tight).is_null(),
        "COR-02: o contrato é puro e determinístico (duas chamadas idênticas)");
}

// [ABSTRACT] Fatia QV2-8 (DEC-C=C1): paridade sob hypothesis — canal refine/hypothesis_rule.
// Sem hypothesis NADA acontece (D-honesto: nenhuma propriedade é presumida).
void test_parity_even_fase1() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), Xs()})});   // f(-x) medido
  check(refine(fx_neg, Assumptions{even(abstract_function(f))}) == custom_function(f, {Xs()}),
        "[ABSTRACT] even(f): refine f(-x) → f(x) via regra de paridade");
  // [ABSTRACT-S2F P4] Caso odd AGORA FLIPEA EXATO: a transformação sancionada pela hypothesis
  // vence empate de custo (decisão humana do revisor sobre c19c8ff — substitui o pin antigo
  // de manutenção-canônica; ordenamento canônico global intocado, preferência é local ao refine).
  check(refine(fx_neg, Assumptions{odd(abstract_function(f))}) ==
            mul({number(-1), custom_function(f, {Xs()})}),
        "[ABSTRACT] odd(f): refine f(-x) → -f(x) EXATO (hypothesis-sancionada vence empate)");
}

void test_parity_inercia_fase1() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), Xs()})});
  check(refine(fx_neg, Assumptions{}) == fx_neg &&
            refine(fx_neg, Assumptions{positive(Xs())}) == fx_neg,
        "[ABSTRACT] sem hipótese de paridade: f(-x) permanece INERTE (D-honesto)");
  check(refine(make_fn(FnKind::Sin, {mul({number(-1), Xs()})}),
               Assumptions{real(Xs())}) == make_fn(FnKind::Sin, {mul({number(-1), Xs()})}),
        "[ABSTRACT] regra de paridade NÃO vaza para funções nativas (sin(-x) intocado)");
  check(format(even(abstract_function(f))) == "even(f())" &&
            format(odd(custom_function(f, {Xs()}))) == "odd(f(x))" &&
            format(periodic(abstract_function(f), number(2))) == "periodic(f(),2)",
        "[ABSTRACT] dump determinístico dos predicados QV2-8 (canal de reparse futuro fiel)");
}

// [ABSTRACT-S2F P4] Tabela do usuário: fold periódico exato + contradição even+odd DECLARADA.
void test_periodic_fold_s2f() {
  const Identifier f{"f"};
  const Assumptions per{periodic(abstract_function(f), number(2))};
  check(refine(custom_function(f, {add({Xs(), number(2)})}), per) == custom_function(f, {Xs()}),
        "[ABSTRACT-S2F] periodic(f,2): refine f(x+2) → f(x) (T exato declarado)");
  check(refine(custom_function(f, {add({number(2), Xs()})}), per) == custom_function(f, {Xs()}),
        "[ABSTRACT-S2F] fold estrutural em qualquer ordem de operandos (C1 determinístico)");
  // T/2 NÃO muda e múltiplos n·T seguem AUSENTES até existir prova integer(n) — jamais fabricado.
  check(refine(custom_function(f, {add({Xs(), number(1)})}), per) ==
            custom_function(f, {add({Xs(), number(1)})}),
        "[ABSTRACT-S2F] f(x+T/2) não muda (tabela do usuário)");
  check(refine(custom_function(f, {add({Xs(), number(4)})}), per) ==
            custom_function(f, {add({Xs(), number(4)})}),
        "[ABSTRACT-S2F] f(x+2T) ausente: fold de múltiplo exige prova integer(n) (gap honesto)");
}

// [ABSTRACT-S2F P4] Contradição even(f)+odd(f): na API pura fica INERTE (nenhum comportamento
// único silencioso); o canal adjunto simplify_report publica a contradição NAMED.
void test_parity_conflict_s2f() {
  const Identifier f{"f"};
  const Expression fx_neg = custom_function(f, {mul({number(-1), Xs()})});
  const Assumptions both{even(abstract_function(f)), odd(abstract_function(f))};
  check(refine(fx_neg, both) == fx_neg,
        "[ABSTRACT-S2F] even+odd juntos: paridade fica INERTE — nenhum fold escolhido em silêncio");
  const FrontierReport report = simplify_report(fx_neg, both);
  check(report.failed() && report.failure == FailureKind::InvalidArgument &&
            std::string(report.reason) == "parity_conflict_even_odd",
        "[ABSTRACT-S2F] contradião DECLARADA no canal adjunto (reason nomeado, não silêncio)");
}

}  // namespace

// ---------------------------------------------------------------------------
// [regressão API-collect / API-apart] Agrupamento REAL por potência + fatoração sobre Q
// de polos simples. Casos nomeados pelo usuário ("pelo menos as APIs devem funcionar,
// como o collect/apart"); vizinhos anti-SOLV-003 com coeficientes/graus/ordens variados.
// Dupla verificação: pin estrutural (dump) onde a forma é o contrato + valor racional EXATO.
// ---------------------------------------------------------------------------

namespace {

void test_api_collect_agrupamento_real() {
  const Expression demo = collect(number(3) * pow(Xs(), 2) + number(2) * Xs() * Ys() +
                                  number(5) * Xs(), Xs());
  check_dump(demo, "add(mul(3,pow(x,2)),mul(add(mul(2,y),5),x))",
             "API-collect: 3x^2+2xy+5x agrupa em x*(2y+5)+3x^2 (dump = contrato)");
  const Expression pa = symbol("a");
  const Expression pb = symbol("b");
  check_dump(collect(pa * Xs() + pb * Xs(), Xs()), "mul(add(b,a),x)",
             "API-collect: a*x+b*x -> x*(a+b) (coeficientes parametricos fundem)");
  check_dump(collect(pa * pow(Xs(), 2) + Xs(), Xs()), "add(mul(a,pow(x,2)),x)",
             "API-collect: coeficiente unitario omitido (a*x^2+x, sem mul(1,x))");
  // Vizinho anti-SOLV-003: grau 3 com termo ausente; valores preservados EXATOS.
  const Expression cubic = collect(pow(Xs(), 3) - pow(Xs(), 2) + number(2) * Xs(), Xs());
  const std::vector<std::map<std::string, Rational>> samples = {
      {{"x", Rational(2)}}, {{"x", Rational(-3)}}, {{"x", Rational(1, 2)}}};
  check_pointwise(cubic, pow(Xs(), 3) - pow(Xs(), 2) + number(2) * Xs(), samples,
                  "API-collect: grau 3 preserva valores EXATOS nos tres pontos");
  // Fora do domínio polinomial: identidade honesta mantida (pin antigo NÃO muda).
  check(collect(pa / Xs(), Xs()) == (pa / Xs()),
        "API-collect: a/x continua identidade honesta (fora do dominio)");
}

void test_api_apart_fatoracao_q() {
  const Expression quad = apart(number(1) / (pow(Xs(), 2) - number(1)), Xs());
  check_dump(quad, "add(mul(1/2,pow(add(-1,x),-1)),mul(-1/2,pow(add(1,x),-1)))",
             "API-apart: 1/(x^2-1) decompoe em polos simples via fatoracao sobre Q");
  const std::vector<std::map<std::string, Rational>> samples = {
      {{"x", Rational(2)}}, {{"x", Rational(-3)}}, {{"x", Rational(1, 2)}}};
  const Expression ref = number(1) / (number(2) * (Xs() - number(1))) -
                         number(1) / (number(2) * (Xs() + number(1)));
  check_pointwise(quad, ref, samples, "API-apart: valores EXATOS vs 1/(2(x-1))-1/(2(x+1))");
  // Vizinho 1: numerador nao-trivial (2x+3)/(x^2-1) = 5/(2(x-1)) - 1/(2(x+1)).
  const Expression lin = apart((number(2) * Xs() + number(3)) / (pow(Xs(), 2) - number(1)), Xs());
  const Expression lin_ref = number(5) / (number(2) * (Xs() - number(1))) +
                             number(-1) / (number(2) * (Xs() + number(1)));
  check_pointwise(lin, lin_ref, samples, "API-apart: numerador linear tambem decompoe EXATO");
  // Vizinho 2: grau 3 com TRES polos (x^3-x = x(x-1)(x+1)); amostras fora dos polos.
  const std::vector<std::map<std::string, Rational>> three_samples = {
      {{"x", Rational(3)}}, {{"x", Rational(2)}}, {{"x", Rational(-5)}}};
  const Expression cubic = apart(number(1) / (pow(Xs(), 3) - Xs()), Xs());
  const Expression cubic_ref = number(-1) / Xs() + number(1) / (number(2) * (Xs() - number(1))) +
                               number(1) / (number(2) * (Xs() + number(1)));
  check_pointwise(cubic, cubic_ref, three_samples,
                  "API-apart: 1/(x^3-x) fecha em 3 polos lineares EXATO");
  // Polo REPETIDO fica fora da dobra de polos SIMPLES: identidade honesta (não finge).
  check(apart(number(1) / pow(Xs() - number(1), 2), Xs()) ==
            (number(1) / pow(Xs() - number(1), 2)),
        "API-apart: polo repetido (x-1)^2 segue identidade honesta (gap documentado)");
  // Conteudo racional (2x-2): dobrado no fator — valor EXATO preservado.
  check_pointwise(apart(number(1) / (number(2) * Xs() - number(2)), Xs()),
                  number(1) / (number(2) * Xs() - number(2)), three_samples,
                  "API-apart: denominador escalado (2x-2) mantem valor EXATO");
}

// ---------------------------------------------------------------------------
// [DES12-F] Sinalizacao ESTRUTURADA na fronteira racional: o canal adjunto *_report devolve
// o MESMO resultado da API pura (delegacao pinada) + motivo NOMEADO sob recusa.
// Pins negativos mantêm o contrato R antigo EXPLICITO enquanto as APIs puras viverem.
// Origem dos casos: sitos de recusa catalogados no contrato §2.1 (docs/reference/
// contrato_des12_identidade_vs_ausencia.md); valores conferidos por probe antes do pin.
// ---------------------------------------------------------------------------

void frontier_sucesso_together_cancel_des12f() {
  const Expression frac = (pow(Xs(), 2) - number(1)) / (Xs() - number(1));
  // Sucesso: failure==None e a forma e IDENTICA a da API pura antiga (delegacao pinada).
  const FrontierReport together_ok = together_report(frac);
  check(!together_ok.failed() && together_ok.failure == FailureKind::None &&
            together_ok.reason == nullptr && together_ok.expression == together(frac),
        "[DES12-F] together_report sucesso: None + forma identica a API pura");
  const FrontierReport cancel_ok = cancel_report(frac);
  check(!cancel_ok.failed() && equivalent(cancel_ok.expression, Xs() + number(1)),
        "[DES12-F] cancel_report((x^2-1)/(x-1)) == x+1 sem recusar");
}

// O gap medido no contrato foi RESOLVIDO pela fatoracao sobre Q (regressao API-apart 35eaba5);
// DESDE DEC-12 a decomposicao é COMPLETA: inclui o quociente Q(x) (repin autorizado no lote
// da correção — forms antigas cristalizavam Q descartado, S1 medido em ALGN-R01/R02).
void frontier_apart_gap_resolvido_des12f() {
  const Expression gap_input = (pow(Xs(), 2) + number(1)) / (pow(Xs(), 2) + Xs());
  const FrontierReport apart_ok = apart_report(gap_input);
  check(!apart_ok.failed() && apart_ok.reason == nullptr &&
            apart_ok.expression == apart(gap_input),
        "[DES12-F] apart_report((x^2+1)/(x^2+x)): sucesso None + forma identica a API pura "
        "(gap do contrato resolvido via fatoracao Q)");
  check_dump(apart_ok.expression, "add(1,add(pow(x,-1),mul(-2,pow(add(1,x),-1))))",
             "[DEC-12] forma decomposta EXATA COMPLETA: 1 + 1/x - 2/(x+1) (Q=1 incluído)");
  const std::vector<std::map<std::string, Rational>> samples = {
      {{"x", Rational(2)}}, {{"x", Rational(-3)}}, {{"x", Rational(1, 2)}}};
  const Expression ref = number(1) + number(1) / Xs() - number(2) / (Xs() + number(1));
  check_pointwise(apart_ok.expression, ref, samples,
                  "[DEC-12] valores EXATOS vs 1 + 1/x - 2/(x+1) em amostras fora dos polos"
                  " (x=2: 5/6 = original (x^2+1)/(x^2+x))");
}

// [DEC-12] Decomposição COMPLETA Q(x)+Σ Kᵢ/(x−rᵢ). Esperado calculado À MÃO por cover-up em
// racionais exatos (independente do motor): den=(x−1)(x−2)(x+3)=x³−7x+6; num−den=9x−5 ⇒
// Q=1, R=9x−5; K(1)=(9−5)/((1−2)(1+3))=−1; K(2)=(18−5)/((2−1)(2+3))=13/5;
// K(−3)=(−27−5)/((−3−1)(−3−2))=−8/5. Conferência externa: x=4 ⇒ 1−1/3+13/10−8/35=73/42
// = original (73/42) — igualdade EXATA em cada amostra abaixo.
void test_dec12_apart_quociente_cubico() {
  const Expression e = (pow(Xs(), number(3)) + number(2) * Xs() + number(1)) /
                       ((Xs() - number(1)) * (Xs() - number(2)) * (Xs() + number(3)));
  const Expression ref = number(1) - number(1) / (Xs() - number(1)) +
                         number(13) / (number(5) * (Xs() - number(2))) -
                         number(8) / (number(5) * (Xs() + number(3)));
  const std::vector<Pt> samples = {
      {{"x", Rational(4)}}, {{"x", Rational(5)}}, {{"x", Rational(-1)}},
      {{"x", Rational(0)}}, {{"x", Rational(7, 3)}}};
  check_pointwise(apart(e), ref, samples,
                  "[DEC-12] (x^3+2x+1)/((x-1)(x-2)(x+3)) = 1 - 1/(x-1) + 13/(5(x-2)) - "
                  "8/(5(x+3)) EXATO nas amostras (Q=1 incluído)");
  check_dump(apart(e),
             "add(1,add(mul(-1,pow(add(x,mul(-1,1)),-1)),"
             "mul(13/5,pow(add(x,mul(-1,2)),-1)),mul(-8/5,pow(add(x,3),-1))))",
             "[DEC-12] dump canônico da decomposição completa (pino do dump REAL)");
}

// [DEC-12] Resto-zero e quociente negativo: família inteira da divisão polinomial.
// (x²−1)/(x−1): divisão exata ⇒ só Q=x+1 (sem parcela fracionária restante).
// (−2x²+3x)/(x²−1): q=−2 (pois −2x²+3x = −2(x²−1) + 3x−2), R=3x−2; K(1)=(3−2)/2=1/2;
// K(−1)=(−3−2)/(−2)=5/2 ⇒ −2 + 1/(2(x−1)) + 5/(2(x+1)). Conferência: x=2 ⇒ −2/3 = original.
void test_dec12_apart_divisao_exata_e_negativa() {
  check_pointwise(apart((pow(Xs(), number(2)) - number(1)) / (Xs() - number(1))),
                  Xs() + number(1), points_x({3, -2, 0}),
                  "[DEC-12] divisão exata (resto zero): apart((x^2-1)/(x-1)) = x+1 sem resíduo");
  const Expression neg = (number(-2) * pow(Xs(), number(2)) + number(3) * Xs()) /
                         (pow(Xs(), number(2)) - number(1));
  const Expression ref = number(-2) + number(1) / (number(2) * (Xs() - number(1))) +
                         number(5) / (number(2) * (Xs() + number(1)));
  check_pointwise(apart(neg), ref, points_x({2, 5, -4}),
                  "[DEC-12] quociente NEGATIVO: (-2x^2+3x)/(x^2-1) = -2 + 1/(2(x-1)) + "
                  "5/(2(x+1)) EXATO (x=2: -2/3)");
}

// [DEC-12] Guards de não-regressão: fração PRÓPRIA segue idêntica ao comportamento anterior
// ((3x+2)/((x−1)(x+2)) = 5/(3(x−1)) + 4/(3(x+2)) por cover-up; nenhum Q inventado) e a
// recusa anterior de numerador nulo permanece (sem peça ⇒ identidade da entrada recebida).
void test_dec12_apart_propria_inalterada() {
  const Expression proper = (number(3) * Xs() + number(2)) /
                            ((Xs() - number(1)) * (Xs() + number(2)));
  const Expression ref = number(5) / (number(3) * (Xs() - number(1))) +
                         number(4) / (number(3) * (Xs() + number(2)));
  check_pointwise(apart(proper), ref, points_x({0, 3, -5}),
                  "[DEC-12] fração própria SEM quociente inalterada: 5/(3(x-1)) + 4/(3(x+2))");
  const Expression y_case = (pow(Ys(), number(2)) + number(1)) / (pow(Ys(), number(2)) + Ys());
  const Expression y_ref = number(1) + number(1) / Ys() - number(2) / (Ys() + number(1));
  check_pointwise(apart(y_case, Ys()), y_ref, {{Pt{{"y", Rational(2)}}}, {Pt{{"y", Rational(-3)}}}},
                  "[DEC-12] overload de variável (y): (y^2+1)/(y^2+y) = 1 + 1/y - 2/(y+1)");
  const Expression null_num = number(0) / (Xs() - number(1));
  check(apart(null_num) == null_num,
        "[DEC-12] numerador nulo mantém a recusa anterior (identidade da entrada recebida)");
}

// Recusas NAMED: InvalidArgument + reason literal + .expression ecoa a entrada RECEBIDA
// (regra de precedencia D14: sob recusa so failure/reason sao significativos).
void frontier_recusas_dominio_des12f() {
  const Expression approx_frac = approximate(Numeric{0.5}) * (pow(Xs(), 2) + number(1));
  const FrontierReport domain_refusal = together_report(approx_frac);
  check(domain_refusal.failed() && domain_refusal.failure == FailureKind::InvalidArgument &&
            std::string(domain_refusal.reason) == "not_rationalizable" &&
            domain_refusal.expression == approx_frac,
        "[DES12-F] together_report fora-do-dominio: 'not_rationalizable' + eco da entrada");
  // PIN NEGATIVO old-contract: a API pura antiga segue devolvendo identidade (classe R viva).
  check(together(approx_frac) == approx_frac,
        "[DES12-F] PIN NEGATIVO: together antiga mantem identidade honesta (contrato R vivo)");
  const Expression two_vars = number(1) / (Xs() + Ys());
  const FrontierReport symbol_refusal = apart_report(two_vars);
  check(symbol_refusal.failed() && std::string(symbol_refusal.reason) == "no_unique_symbol" &&
            symbol_refusal.expression == two_vars,
        "[DES12-F] apart_report(1/(x+y)): 'no_unique_symbol' nomeado");
  check(apart(two_vars) == two_vars,
        "[DES12-F] PIN NEGATIVO: apart antiga mantem identidade honesta");
}

void frontier_recusas_apart_sitos_des12f() {
  const FrontierReport univariate_refusal =
      apart_report((Xs() * Ys() + Xs()) / (pow(Xs(), 2) - number(1)), Xs());
  check(univariate_refusal.failed() &&
            std::string(univariate_refusal.reason) == "numerator_not_univariate",
        "[DES12-F] apart_report numerador multivariado: 'numerator_not_univariate'");
  const FrontierReport pole_refusal = apart_report(number(1) / pow(Xs() - number(1), 2), Xs());
  check(pole_refusal.failed() && std::string(pole_refusal.reason) == "pole_shape_unsupported",
        "[DES12-F] apart_report polo repetido: 'pole_shape_unsupported' (mesma dobra de sempre)");
  const FrontierReport absent_var_refusal =
      apart_report(number(1) / (pow(Xs(), 2) - number(1)), Ys());
  check(absent_var_refusal.failed() &&
            std::string(absent_var_refusal.reason) == "variable_absent_from_denominator",
        "[DES12-F] apart_report variavel ausente do denominador: nomeado");
  const FrontierReport cancel_refusal =
      cancel_report(approximate(Numeric{0.5}) * (pow(Xs(), 2) + number(1)));
  check(cancel_refusal.failed() && std::string(cancel_refusal.reason) == "not_rationalizable",
        "[DES12-F] cancel_report fora-do-dominio: 'not_rationalizable'");
}

void test_frontier_reports_racionais_des12f() {
  frontier_sucesso_together_cancel_des12f();
  frontier_apart_gap_resolvido_des12f();
  frontier_recusas_dominio_des12f();
  frontier_recusas_apart_sitos_des12f();
}

// ---------------------------------------------------------------------------
// [DES12-F] Canal adjunto para collect (3 frentes silenciosas: variável não-atômica,
// fora do domínio polinomial, renderização) e simplify/full_simplify (corte de orçamento
// COR-02 + identidade legítima classe-L). Cases conferidos por probe antes do pin.
// ---------------------------------------------------------------------------

void frontier_collect_des12f() {
  const Expression poly = number(3) * pow(Xs(), 2) + number(2) * Xs() * Ys() + number(5) * Xs();
  const FrontierReport ok = collect_report(poly, Xs());
  check(!ok.failed() && ok.reason == nullptr && ok.expression == collect(poly, Xs()),
        "[DES12-F] collect_report sucesso: forma identica a API pura (caso nomeado pelo usuario)");
  const Expression approx_frac = approximate(Numeric{0.5}) * (pow(Xs(), 2) + number(1));
  const FrontierReport domain = collect_report(approx_frac, Xs());
  check(domain.failed() && domain.failure == FailureKind::InvalidArgument &&
            std::string(domain.reason) == "outside_polynomial_domain" &&
            domain.expression == approx_frac,
        "[DES12-F] collect_report fora-do-dominio: 'outside_polynomial_domain' + eco da entrada");
  // PIN NEGATIVO old-contract: identidade honesta classe R segue viva na API pura.
  check(collect(approx_frac, Xs()) == approx_frac,
        "[DES12-F] PIN NEGATIVO: collect antiga mantém identidade honesta (contrato R vivo)");
}

void frontier_collect_variavel_invalida_des12f() {
  const Expression poly = number(3) * pow(Xs(), 2) + number(5) * Xs();
  const FrontierReport composed = collect_report(poly, Xs() + number(1));
  check(composed.failed() && std::string(composed.reason) == "non_atomic_variable" &&
            composed.expression == poly,
        "[DES12-F] collect_report variavel composta: 'non_atomic_variable' nomeado");
  // PIN NEGATIVO old-contract COR-02: a ausência mudo-explícita segue no canal antigo.
  check(collect(poly, Xs() + number(1)).is_null(),
        "[DES12-F] PIN NEGATIVO COR-02: variavel composta continua AUSÊNCIA na API pura");
}

void frontier_simplify_des12f() {
  const Expression expanded_sq = expand(pow(Xs() + number(1), number(2)));
  const FrontierReport ok = simplify_report(expanded_sq);
  check(!ok.failed() && ok.expression == simplify(expanded_sq),
        "[DES12-F] simplify_report sucesso espelha a API pura (L legitimo permanece None)");
  SimplifyOptions tight;
  tight.limits.max_nodes = 6;   // mesmo orçamento que COR-02 mediu como CORTADOR
  const Expression src8 = pow(Xs() + number(1), number(8));
  const FrontierReport cut = simplify_report(src8, Assumptions{}, tight);
  check(cut.failed() && cut.failure == FailureKind::ResourceLimit &&
            std::string(cut.reason) == "candidate_search_truncated" && cut.expression == src8,
        "[DES12-F] corte de orçamento NAMED: ResourceLimit 'candidate_search_truncated'");
  // PIN NEGATIVO old-contract COR-02: truncamento continua ausência muda na API pura.
  check(simplify(src8, Assumptions{}, tight).is_null(),
        "[DES12-F] PIN NEGATIVO COR-02: truncate segue Ausência explícita na API pura");
}

void frontier_simplify_ausencias_des12f() {
  const FrontierReport nul = simplify_report(Expression());
  check(nul.failed() && nul.failure == FailureKind::InvalidArgument &&
            std::string(nul.reason) == "null_expression" && nul.expression.is_null(),
        "[DES12-F] simplify_report entrada nula: InvalidArgument 'null_expression'");
  const FrontierReport full = full_simplify_report(pow(Xs() + number(1), number(2)));
  check(!full.failed() && !full.expression.is_null() && full.expression == full_simplify(
            pow(Xs() + number(1), number(2))),
        "[DES12-F] full_simplify_report converge sem recusa (espelha a API pura)");
}

void test_frontier_reports_collect_simplify_des12f() {
  frontier_collect_des12f();
  frontier_collect_variavel_invalida_des12f();
  frontier_simplify_des12f();
  frontier_simplify_ausencias_des12f();
}

}  // namespace
// [BUG-22] Fold LITERAL pow(0, r) = 0 para r RACIONAL > 0 na forma racional canônica:
// 0^{p/q}=0 é incondicional p/ p/q>0 (qualquer ramo). CONTROLES: expoente <= 0 NÃO folda
// (0^0 pertence a DEC-09/DEC-13 — recusado em toda parte; 0^{-n} permanece ausência honesta);
// base simbólica não é tocada pelo fold.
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
  check(!expr_equal(full_simplify(pow(Ys(), number(0))), number(1)),
        "BUG-22 CONTROLE NEGATIVO: pow(u,0) com u livre segue intacto (pin DEC-09=A)");
}

// [BUG-19/BUG-20/BUG-21] Cenários de regressão dos bloqueadores upstream das EDOs com raízes.
void cenarios_bug1920() {
  scenario("bug19_simplify_expoente_fracionario", bug19_simplify_expoente_fracionario);
  scenario("bug20_pow_aninhado_canonico", bug20_pow_aninhado_canonico);
  scenario("bug21_fusao_positivos", bug21_fusao_positivos);
  scenario("bug21_fusao_controles_negativos", bug21_fusao_controles_negativos);
  scenario("bug22_fold_literal_zero", bug22_fold_literal_zero);
}

void cenarios_regressao_api() {
  scenario("api_collect_agrupamento_real", test_api_collect_agrupamento_real);
  scenario("api_apart_fatoracao_q", test_api_apart_fatoracao_q);
  scenario("frontier_reports_racionais_des12f", test_frontier_reports_racionais_des12f);
  scenario("dec12_apart_quociente_cubico", test_dec12_apart_quociente_cubico);
  scenario("dec12_apart_divisao_exata_e_negativa", test_dec12_apart_divisao_exata_e_negativa);
  scenario("dec12_apart_propria_inalterada", test_dec12_apart_propria_inalterada);
  scenario("abstract_paridade_even_fase1", test_parity_even_fase1);      // QV2-8
  scenario("abstract_paridade_inercia_fase1", test_parity_inercia_fase1); // QV2-8
  scenario("abstract_s2f_periodic_fold", test_periodic_fold_s2f);
  scenario("abstract_s2f_parity_conflict", test_parity_conflict_s2f);
  cenarios_bug1920();   // [BUG-19/BUG-20] regressão dos bloqueadores upstream das EDOs
}

// Ordem dos cenarios legados preservada; so cabe em funcao propria para o portão de comprimento.
void cenarios_polinomios_legados() {
  scenario("polinomios_grau_expoente", test_degree_e_exponente);
  scenario("coeficientes_regras", test_coeficientes);
  scenario("collect_formas_e_sinais", test_collect);
  scenario("divisao_polimonial_e_gcd", test_divisao_e_gcd);
  scenario("gcd_parametrico_alg02", test_gcd_parametrico);
}

// --- [SHC-108-prep] SPECS canônico-independentes do residual-fold-de-radical ---------------------
// Card SHC-108 (QA-s097, PRÉ-existente byte-idêntico pre/post-lotes): substitute de raiz
// quadrática em polinômio deixa pow(√d)² NÃO-canonicalizado num único passe de simplify.
// Medido neste lote (probe tmp/probe_shc108b.*): PASSO-ÚNICO mantém o residual aberto com a torre
// E equivalent(residual,0)=FALSE (honesto hoje); PASSO-DOIS JÁ fecha em 0 — o fold existe, falta
// normalizar-antes-de-dobrar na rota poly_canon (informação land-ready registrada no PACKAGE).
// Marcador canônico ESPERADO-FALHAR-ATE-LAND desde o início: (i)/(ii) pendentes; flip-de-flag torna
// assert-duro automaticamente. SUB-DECISÃO de domínio/ramo listada NO fragmento (não presumida):
// fecho-(√d)² uncondicional vale para d≥0-exato por corolário SER-HANG (expoente externo INTEIRO);
// bases-símbolo/negativas pertencem à arbitragem DEC-40/exp_power_rule-ciclo-6 — fora deste corpus.
constexpr bool kShc108FoldLandado = false;

void pending_radical_fold_check(bool condition, const std::string& description) {
  ++checks();
  if (condition || kShc108FoldLandado) {
    check(condition, description);
    return;
  }
  std::cout << "  PENDENTE-SHC-108 (esperado-falhar-ate-land; fila-normal do card): "
            << description << "\n";
}

struct RadicalRootCase { long long m; long long s; long long d; };  // raiz r = m + s·√d

Expression x_sym() { return symbol("x"); }

Expression minimal_quadratic(long long m, long long s, long long d) {
  // mínimo-monico sobre Q de m+s√d: x² − 2m·x + (m² − s²d) (à mão; residual devia 0 em Q).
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
  // (iii) ASSERT-DURO durável entre estados: o residual nunca se declara igual a literal-NÃO-ZERO
  // (verde hoje-com-torre-aberta E pós-land-com-zero — nenhum claim-insound em nenhuma fronteira).
  bool claim_insound = false;
  for (long long candidato : {1LL, -1LL, 2LL, 66LL})
    claim_insound = claim_insound || equivalent(static_cast<const Expression&>(residual),
                                                number(candidato));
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



// --- [SHC-108-prep/SHC-111] specs canônico-independentes da fatia NORMALIZAR-ANTES-DE-DOBRAR ----
// Medições-do-auditor-ciclo-18 REPRODUZIDAS localmente pré-spec (probe tmp/probe_shc111.*, HEAD
// atual): (C18-02) residual-charpoly de UMA passada mantém pow(pow(33,1/2),2) aberto e
// equivalent(res¹,0)=FALSE; (C18-03/probe4-D5) full_simplify NÃO-IDEMPOTENTE (¹=residual, ²=0);
// paridade-quebrada: publicador colapsa "(√33)²"→33 enquanto equivalent((√33)²,33)=FALSE
// (oráculo-equivalent só-porta-poly, equivalence.cpp:34-41, sistematicamente MAIS-FRACO que o
// publicador simplify-rat — relação-D8-do-c18). MESMA flag-de-land do lote-SHC-108-prep acima:
// a fatia-futura (wiring-normalizar-pré-dobra + idempotência-oráculo) satisfaz ambas as
// propriedades sem reedição deste TU sob QUALQUER implementação-arbitrada.
void shc111prep_idempotencia_e_paridade() {
  group("shc111prep_idempotencia");
  const Expression raiz_mais = (number(5) + sqrt(number(33))) / number(2);
  const Expression polinomio = expand(make_add({make_pow(x_sym(), number(2)),
                                               make_mul({number(-5), x_sym()}), number(-2)}));
  const Expression resid1 = static_cast<const Expression&>(
      full_simplify(substitute(polinomio, {{x_sym(), raiz_mais}})));
  const Expression resid2 = static_cast<const Expression&>(full_simplify(resid1));
  // (i) IDEMPOTÊNCIA: simplificar-duas-veses ≡ simplificar-uma (estrutura OU equivalent).
  pending_radical_fold_check(expr_equal(resid1, resid2) ||
                                 equivalent(static_cast<const Expression&>(resid1), resid2),
      "[SHC-108-prep/SHC-111 (i)] IDEMPOTÊNCIA-de-full_simplify no residual-medido (hoje ¹≠² medido)");
  // residual-fechando-a-zero-numa-passada (família C18-02; gemela do corpus-shc108 anterior).
  pending_radical_fold_check(equivalent(resid1, number(0)),
      "[SHC-108-prep/SHC-111 (C18-02)] residual-charpoly fecha EXATO-0 numa única passada");
  // (ii) PARIDADE-oráculo-vs-publicador: o que o publicador COLAPSA deve ser PROVÁVEL pelo oráculo.
  for (long long d : {2LL, 33LL}) {
    const Expression torre = make_pow(sqrt(number(d)), number(2));
    const Expression publicada = static_cast<const Expression&>(full_simplify(torre));
    pending_radical_fold_check(equivalent(static_cast<const Expression&>(torre), publicada),
        "[SHC-108-prep/SHC-111 (ii)] PARIDADE: publish((√" + std::to_string(d) +
            ")²)=" + format(publicada) + " e equivalent prova a MESMA igualdade (D8-paridade)");
  }
}

void shc111prep_honestidade_determinismo() {
  group("shc111prep_honestidade_c111");
  const Expression raiz_menos = (number(5) - sqrt(number(33))) / number(2);
  const Expression polinomio = expand(make_add({make_pow(x_sym(), number(2)),
                                               make_mul({number(-5), x_sym()}), number(-2)}));
  const Expression resid = static_cast<const Expression&>(
      full_simplify(substitute(polinomio, {{x_sym(), raiz_menos}})));
  // (iii) ASSERT-DURO durável entre estados: o oráculo nunca afirma valor-FALSO no residual
  // (verde hoje-com-torre-aberta E pós-land-com-zero — ambos os estados mantêm ≠ aos errados).
  bool claim_insound = false;
  for (long long candidato : {1LL, -1LL, 33LL, 66LL})
    claim_insound = claim_insound || equivalent(static_cast<const Expression&>(resid),
                                                number(candidato));
  check(!claim_insound,
      "[SHC-108-prep/SHC-111 (iii)] HONESTIDADE: residual jamais afirma valor-falso enquanto o "
      "fold-pré-dobra não existe (ausência>suposição DEC-04/DEC-10)");
  // (iv) ASSERT-DURO: determinismo C1 repetido (mesma cadeia → mesma forma publicada).
  const auto cadeia = [&]() {
    return format(static_cast<const Expression&>(full_simplify(
        substitute(polinomio, {{x_sym(), raiz_menos}}))));
  };
  check(cadeia() == cadeia(),
      "[SHC-108-prep/SHC-111 (iv)] DETERMINISMO C1: cadeia repetida → MESMA forma (vale sempre)");
}


static int symmath_suite_algebra_simplify_rational() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-simplify-rational\n";
  cenarios_polinomios_legados();
  scenario("divisao_exata_parametrica_alg05", test_quociente_diferenca_quadrados_alg05);
  scenario("divisao_resto_nao_nulo_alg05", test_divisao_resto_nao_nulo_alg05);
  scenario("divisao_constante_alg05", test_divisao_constante_alg05);
  scenario("divisao_parametrica_adversarial_alg05", test_divisao_parametrica_adversarial_alg05);
  scenario("collect_coeficiente_parametrico_alg04", test_collect_coeficiente_parametrico);
  scenario("collect_parametrico_alg04", test_collect_parametrico_alg04);
  scenario("together_apart", test_together_apart);
  scenario("cancel_formas", test_cancel_forms);
  scenario("dominio_guards", test_domain_guards);
  scenario("simplify_identidades", test_simplify_identidades);
  scenario("candidatos_criterio", test_candidatos_criterio);
  scenario("refine_hipoteses", test_refine_hipoteses);
  scenario("refine_produto_quadrado_road001", test_refine_produto_quadrado_road001);
  scenario("gr_f4_f5_pipeline_nao_vazio", test_gr_f4_f5_pipeline_nao_vazio);
  scenario("avaliacao_numerica_grande_d7", test_avaliacao_numerica_grande_d7);
  scenario("rational_equivalent_dec01", test_rat_equiv_directas_a05_a06);
  scenario("rational_equivalent_dominio_dec01", test_rat_equiv_dominio_d01_d04);
  scenario("rational_equivalent_ausencias_dec01", test_rat_equiv_ausencias);
  scenario("cor05_substitute_viaja", test_cor05_substitute_viaja);
  scenario("cor05_substitute_adversarial", test_cor05_substitute_adversarial);
  scenario("cor05_simplify_consume", test_cor05_simplify_consume);
  scenario("cor05_simplify_adversarial", test_cor05_simplify_adversarial);
  scenario("cor02_collect_variavel_invalida", test_cor02_collect_variavel_invalida);
  scenario("frontier_reports_collect_simplify_des12f",
           test_frontier_reports_collect_simplify_des12f);
  scenario("cor02_simplify_truncamento_mascarado", test_cor02_simplify_truncamento_mascarado); scenario("shc108prep_residuo", shc108prep_residuo_de_substituicao); scenario("shc108prep_honestidade", shc108prep_honestidade_e_determinismo); scenario("shc111prep_idempotencia", shc111prep_idempotencia_e_paridade); scenario("shc111prep_honestidade", shc111prep_honestidade_determinismo);   // [SHC-108-prep/SHC-111] specs junto daqui: main respeita o teto
  cenarios_regressao_api();
  return report("algebra-simplify-rational valida");
}

SYM_MATH_REGISTER("algebra_simplify_rational", "algebra", symmath_suite_algebra_simplify_rational)
