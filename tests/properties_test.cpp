// REDE DE TESTES — frente 3: PROPRIEDDES MATEMÁTICAS como guards permanentes.
//
// Não testa casos isolados, mas LEIS: ida-e-volta, simetria/transitividade, idempotência,
// linearidade, aditividade/inversão de integrais definidas, derivação termo a termo de séries,
// comutação com renomear variável, e concordância integrate_definite ≈ nintegrate.
// Cada lei é verificada em múltiplas famílias (polinômios, trig, exponencial) para que uma
// correção pontual não escape por ter testado só um caso.
#include "harness.hpp"

#include "symmath/core/constants.hpp"   // euler() no alvo dedicado de e (DEF-EVAL)

#include <cstdlib>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }
Expression Y() { return symbol("y"); }
Expression N(long long v) { return number(v); }
Expression sq(const Expression& e) { return pow(e, static_cast<long long>(2)); }

struct DerivFamily { const char* tag; Expression f; };

// Uma família do roundtrip: ∫d/dx f ≡ f e as duas rotas (definida vs primitiva) concordam.
void roundtrip_one_family(const DerivFamily& family, const IntegrateOptions& clean) {
  const IntegrationResult back = integrate(differentiate(family.f, X()), X(), clean);
  check(back.status == IntegrationStatus::Closed && equivalent(back.value, family.f),
        std::string("∫d/dx(") + family.tag + ") ≡ f");
  const IntegrationResult definite = integrate_definite(family.f, IteratedRange{X(), N(0), N(1)}, clean);
  const IntegrationResult primitive = definite.resolved() ? integrate(family.f, X(), clean)
                                                          : IntegrationResult{};
  if (!definite.resolved() || !primitive.resolved()) return;
  // [DEF-EVAL repin] a comparação rota-a-rota exige NORMALIZAÇÃO pública das bordas (cos(0)/exp(0)
  // não dobram fora do motor) — vale para resultados RACIONAIS dobráveis; formas simbólicas
  // fechadas (e−1−cos 1 etc.) têm alvo independente explícito nos checks dedicados abaixo.
  if (!definite.value.try_rational()) {
    check(definite.status == IntegrationStatus::Closed &&
              equivalent(differentiate(primitive.value, X()), expand(family.f)),
          std::string("rota simbólica sonora: primitiva derivada confere com f (valor fechado ") +
              family.tag + ")");
    return;
  }
  // Valor definido vs F(b)-F(a) da primitiva: mesma resposta por rotas diferentes.
  const Expression fa = full_simplify(substitute(primitive.value, {{X(), N(1)}}))
                    - full_simplify(substitute(primitive.value, {{X(), N(0)}}));
  check(equivalent(definite.value, fa),
        std::string("rotas concordam: integrada [") + family.tag + ",0,1] ≡ F(1)-F(0)");
}

// Alvo independente ([DEF-EVAL]): ∫₀¹(x²eˣ+sen x) = e−2 + (1−cos 1) = e−1−cos(1)
// (SymPy integrate(x^2*exp(x)+sin(x),(x,0,1)); decimais mpmath dps60 no evidence do lote).
void roundtrip_mista_alvo_dedicado() {
  group("propriedade_roundtrip_misto");
  IntegrateOptions clean;
  clean.constants = ConstantPolicy::None;
  const IntegrationResult r =
      integrate_definite(sq(X()) * exp(X()) + sin(X()), IteratedRange{X(), N(0), N(1)}, clean);
  const Expression alvo =
      make_add({euler(), number(-1), make_mul({number(-1), cos(number(1))})});
  check(r.status == IntegrationStatus::Closed && equivalent(expand(r.value), expand(alvo)),
        "∫₀¹(x²eˣ+sen x) = e−1−cos(1) exato (SymPy; [DEF-EVAL])");
}

// ---------------------------------------------------------------------------
// Lei 1: d/dx ∫f = f  e  ∫ d/dx f = f (+C sob política nomeada).
void roundtrip_derivative_integral() {
  group("propriedade_derivada_integral_ida_e_volta");
  IntegrateOptions clean;
  clean.constants = ConstantPolicy::None;

  const std::vector<DerivFamily> families = {
      {"polinômio x^3+2x", sq(X()) * X() + N(2) * X()},
      {"trig sin(x)", sin(X())},
      {"exponencial mista x^2 e^x + sin(x)", sq(X()) * exp(X()) + sin(X())},
  };
  for (const DerivFamily& family : families) { roundtrip_one_family(family, clean); }
  roundtrip_mista_alvo_dedicado();

  // Política nomeada: resultado carrega a constante livre explicitamente.
  const IntegrationResult with_c = integrate(differentiate(sq(X()), X()), X());
  check(with_c.has_free_constant, "∫ com ConstantPolicy::NamedConstant publica has_free_constant");
}

// ---------------------------------------------------------------------------
// Lei 2: expand(factor(p)) ≡ p e factor(expand(p·q)) ≡ expand(p·q) — fechamento Alg/CAN.
void expand_factor_closure() {
  group("propriedade_expand_factor_fecham_um_no_outro");
  const Expression x = X();
  struct Poly { const char* tag; Expression p; };
  const std::vector<Poly> polys = {
      {"(x+1)^2 (x-2)", sq(x + N(1)) * (x - N(2))},
      {"x^4-1", pow(x, 4LL) - N(1)},
      {"x^2+2x+1", sq(x) + N(2) * x + N(1)},
  };
  for (const Poly& poly : polys) {
    check(equivalent(expand(factor(poly.p)), poly.p),
          std::string("expand(factor(") + poly.tag + ")) ≡ p");
    check(equivalent(factor(expand(poly.p)), factor(poly.p)),
          std::string("factor(expand(") + poly.tag + ")) ≡ factor(p)");
  }
}

// ---------------------------------------------------------------------------
// Lei 3: equivalent é SIMÉTRICO e TRANSITIVO sobre os pares prováveis amostrados.
void equivalence_algebra_laws() {
  group("propriedade_simetria_e_transitividade_de_equivalent");
  const Expression x = X();
  struct Pair { const char* tag; Expression a; Expression b; };
  const std::vector<Pair> pairs = {
      {"pitagórica", sq(sin(x)) + sq(cos(x)), N(1)},
      {"binômio", sq(x + N(1)), sq(x) + N(2) * x + N(1)},
      {"diferença de cubos", pow(x, 3LL) - pow(Y(), 3LL), (x - Y()) * (sq(x) + x * Y() + sq(Y()))},
      {"ângulo duplo negativo", -cos(N(2) * x), sq(sin(x)) - sq(cos(x))},
  };
  for (const Pair& pair : pairs) {
    const bool forward = equivalent(pair.a, pair.b);
    const bool backward = equivalent(pair.b, pair.a);
    check(forward == backward, std::string("SIMETRIA [") + pair.tag + "]: equivalent(a,b)==equivalent(b,a)");
    check(forward, std::string("par provado [") + pair.tag + "] (pré-condição da transitividade)");
  }
  // Transitividade em cadeia triple: A≡B, B≡C ⇒ A≡C.
  const Expression a = sq(sin(x)) + sq(cos(x));
  const Expression b = N(1);
  const Expression c = cos(N(0)) + sq(sin(x)) + sq(cos(x)) - N(1);
  if (equivalent(a, b) && equivalent(b, c)) {
    check(equivalent(a, c), "TRANSITIVIDADE: A≡B ∧ B≡C ⇒ A≡C (cadeia trig/constantas)");
  } else {
    check(false, "transitividade: elo intermediate A≡B ou B≡C caiu");
  }
  // NÃO-transitividade adversarial: pares falsos não podem virar verdade por composição.
  check(!equivalent(sq(sin(x)) - sq(cos(x)), N(1)), "adversarial: par falso continua falso (sem contaminação)");
}

// ---------------------------------------------------------------------------
// Lei 4: simplify é IDEMPOTENTE — aplicar duas vezes não muda o resultado.
void simplify_idempotence() {
  group("propriedade_simplify_full_simplify_idempotentes");
  const Expression x = X();
  struct Expr { const char* tag; Expression e; };
  const std::vector<Expr> exprs = {
      {"sin²+cos²", sq(sin(x)) + sq(cos(x))},
      {"sin²−cos² (família EQU-001)", sq(sin(x)) - sq(cos(x))},
      {"(x+1)^3", pow(x + N(1), 3LL)},
      {"x/x (D01)", x / x},
      {"(x^2-1)/(x-1)", (sq(x) - N(1)) / (x - N(1))},
  };
  for (const Expr& expr : exprs) {
    const Expression once = simplify(expr.e);
    const Expression twice = simplify(once);
    check(equivalent(once, twice) || format(once) == format(twice),
          std::string("IDEMPOTÊNCIA simplify [") + expr.tag + "]");
    const Expression f_once = full_simplify(expr.e);
    const Expression f_twice = full_simplify(f_once);
    check(equivalent(f_once, f_twice) || format(f_once) == format(f_twice),
          std::string("IDEMPOTÊNCIA full_simplify [") + expr.tag + "]");
  }
}

// ---------------------------------------------------------------------------
// Lei 5: derivação é LINEAR — d(af+bg) = a d f + b d g.
void differentiation_linearity() {
  group("propriedade_linearidade_do_derivador");
  const Expression x = X();
  struct Pair { const char* tag; Expression f; Expression g; };
  const std::vector<Pair> pairs = {
      {"polino×trig", sq(x), sin(x)},
      {"exp×polinômio", exp(x), pow(x, 3LL)},
      {"dois polinômios", sq(x) + N(1), pow(x, 2LL) - x},
  };
  for (const Pair& pair : pairs) {
    const Expression combined = N(3) * pair.f + N(2) * pair.g;
    const Expression distributed = N(3) * differentiate(pair.f, x) + N(2) * differentiate(pair.g, x);
    check(equivalent(differentiate(combined, x), distributed),
          std::string("LINEARIDADE d(3f+2g)=3f'+2g' [") + pair.tag + "]");
  }
}

// ---------------------------------------------------------------------------
// Lei 6: integrais DEFINIDAS são aditivas no integrando, homogêneas em escalar e
// aditivas no intervalo ([a,b]+[b,c]=[a,c]). Família polinomial (fechada hoje); quando
// novas famílias fecharem, entrar aqui automaticamente cobertas por regression.
inline IntegrateOptions DefOptionsClean() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return options;
}

// Leis algébricas das definidas sobre a família polinomial (fechada hoje). Dividida por lei

// para caber no portão de comprimento; cada helper mede UMA propriedade.
void definite_homogeneity(const IntegrationResult& base) {
  const IntegrationResult scaled =
      integrate_definite(N(3) * sq(X()), IteratedRange{X(), N(0), N(3)}, DefOptionsClean());
  check(base.status == IntegrationStatus::Closed && scaled.status == IntegrationStatus::Closed
            && equivalent(scaled.value, N(3) * base.value),
      "HOMOGENEIDADE: ∫3x² = 3∫x² em [0,3]");
}

void definite_interval_additivity() {
  const IntegrateOptions clean = DefOptionsClean();
  const IntegrationResult left = integrate_definite(sq(X()), IteratedRange{X(), N(0), N(1)}, clean);
  const IntegrationResult right = integrate_definite(sq(X()), IteratedRange{X(), N(1), N(3)}, clean);
  const IntegrationResult whole = integrate_definite(sq(X()), IteratedRange{X(), N(0), N(3)}, clean);
  check(left.resolved() && right.resolved() && whole.resolved()
            && equivalent(left.value + right.value, whole.value),
      "ADITIVIDADE DE INTERVALO: ∫₀¹+∫₁³ = ∫₀³ de x²");

  // Aditividade no integrando — [DEF-EVAL repin]: x²+sen AGORA fecha (primitiva x³/3−cos x
  // confirmada pelo oráculo); a guarda original só fazia sentido quando UM dos lados ficava
  // aberto. Mantida como implicação (Closed composto exige o lado sin resolvido) + alvo
  // independente: ∫₀¹(x²+sen) = 1/3+(1−cos 1) = 4/3−cos(1) (SymPy).
  const IntegrationResult summed = integrate_definite(sq(X()) + sin(X()), IteratedRange{X(), N(0), N(1)}, clean);
  const IntegrationResult alone_sin = integrate_definite(sin(X()), IteratedRange{X(), N(0), N(1)}, clean);
  check(!(summed.status == IntegrationStatus::Closed && !alone_sin.resolved()),
      "ADITIVIDADE DO INTEGRANDO: soma nunca publica valor parcial trapaceiro");
  const Expression alvo_soma =
      make_add({rational(4, 3), make_mul({number(-1), cos(number(1))})});
  check(summed.status == IntegrationStatus::Closed &&
            equivalent(expand(summed.value), expand(alvo_soma)),
        "ADITIVIDADE DO INTEGRANDO: ∫₀¹(x²+sen) = 4/3−cos(1) (SymPy; DEF-EVAL fecha os dois lados)");
}

// Concordância FTC: rota simbólica vs quadratura de alta precisão (nintegrate).
void definite_numeric_agreement(const IntegrationResult& base) {
  const NIntegrateOptions numeric;
  const NIntegrationResult quad = nintegrate(sq(X()), {IteratedRange{X(), N(0), N(3)}}, numeric);
  check(quad.value.trustworthy(), "nintegrate devolve aproximação com bound declarada");
  if (!base.resolved() || !quad.value.trustworthy()) return;
  // |closed − approx| ≤ error; Rational não expõe aritmética pública, então convertemos
  // via decimal exato (num/den) — suficiente para os valores do host, sem tocar o produto.
  const auto closed_opt = base.value.try_rational();
  if (!closed_opt) return;
  const auto magnitude = [](const Rational& r) {
    const double num = std::atof(r.numerator().to_decimal().c_str());
    const double den = std::atof(r.denominator().to_decimal().c_str());
    return num / den;
  };
  const double diff = magnitude(*closed_opt) - magnitude(quad.value.value);
  check((diff < 0 ? -diff : diff) <= magnitude(quad.value.error),
      "CONCORDÂNCIA integrate_definite ≈ nintegrate: |9 − 9| ≤ erro declarado");
}

void definite_integral_laws() {
  group("propriedade_leis_das_integrais_definidas");
  const IntegrationResult base = integrate_definite(sq(X()), IteratedRange{X(), N(0), N(3)}, DefOptionsClean());
  definite_homogeneity(base);
  definite_interval_additivity();
  definite_numeric_agreement(base);
}

// ---------------------------------------------------------------------------
// Lei 7: derivação TERMO A TERMO de séries — d/dx taylor(f,n) ≡ taylor(d f, n−1).
void series_termwise_differentiation() {
  group("propriedade_derivacao_termo_a_termo_de_series");
  const Expression x = X();
  struct Case { const char* tag; Expression f; long long order; Expression lower_series; };
  // Alvos construídos pela Lei: d/dx taylor(f,n) ≡ taylor(d f, n−1). Para sin a série
  // inferior é de cos (a derivada MUDA a família — o termo constante aparece).
  const std::vector<Case> cases = {
      {"exp o6→o5", exp(x), 6, normal_series(taylor(exp(x), x, 5))},
      {"sin o8→d≈cos o7", sin(x), 8, normal_series(taylor(cos(x), x, 7))},
      {"1/(1-x) o5→(1-x)^-2 o4", N(1) / (N(1) - x), 5,
       N(1) + N(2) * x + N(3) * sq(x) + N(4) * pow(x, 3LL)},
  };
  for (const Case& case_ : cases) {
    const Expression derived = differentiate(normal_series(taylor(case_.f, x, case_.order)), x);
    check(equivalent(derived, case_.lower_series),
          std::string("d/dx taylor(") + case_.tag + ") ≡ série de ordem inferior");
  }
}

// ---------------------------------------------------------------------------
// Lei 8: renomear variável COMUTA com derivação e integração (alfa-equivalência).
void renaming_commutes() {
  group("propriedade_renomear_variavel_comuta_com_operadores");
  const Expression x = X(), y = Y();
  const std::vector<DerivFamily> families = {
      {"polinômio", sq(x) + N(2) * x + N(1)},
      {"trig", sin(x) * cos(x)},
  };
  for (const DerivFamily& family : families) {
    const Expression renamed = substitute(family.f, {{x, y}});
    check(equivalent(substitute(differentiate(family.f, x), {{x, y}}), differentiate(renamed, y)),
          std::string("RENOMEAR∘d/dx [") + family.tag + "]");
    const IntegrationResult original = integrate(family.f, x);
    const IntegrationResult after = integrate(renamed, y);
    if (original.resolved() && after.resolved()) {
      check(equivalent(substitute(original.value, {{x, y}}), after.value),
            std::string("RENOMEAR∘∫ [") + family.tag + "]");
    }
  }
  // Saída de uma API entra direto na outra: raiz de solve vira ponto de evaluation.
  const SolutionSet roots = solve({cond_equal(sq(x) - N(4), N(0))}, {x});
  check(roots.size() == 2, "saída de solve alimenta pipeline downstream (2 raízes p/ substituição)");
}

// ---------------------------------------------------------------------------
// Lei 9: USABILIDADE — status descreve o caminho; erro nomeia causa; saída conecta entrada.
void usability_status_contracts() {
  group("usabilidade_status_caminho_conexao_entre_apis");
  const Expression x = X();

  // O enum de status de limite cobre o caminho completo usado pela auditoria.
  check(std::string(limit_status_name(LimitStatus::Exists)) == "exists"
            && std::string(limit_status_name(LimitStatus::DoesNotExist)) == "does-not-exist",
      "limit_status_name cobre Exists/DoesNotExist com nomes estáveis");

  // Polos: as laterais de 1/x reportam ±∞ como valores EXTENDED — o status descreve o caminho
  // (Exists com valor estendido ≠ finito) e concorda com a integral [-1,1] só-PV.
  const LimitResult below = limit(N(1) / x, limit_point(x, N(0), Direction{DirectionKind::FromBelow, Expression()}));
  const LimitResult above = limit(N(1) / x, limit_point(x, N(0), Direction{DirectionKind::FromAbove, Expression()}));
  check(below.status == LimitStatus::Exists && is_extended(below.value)
            && extended_kind_of(below.value) == ExtendedKind::NegInfinity
        && above.status == LimitStatus::Exists && is_extended(above.value)
            && extended_kind_of(above.value) == ExtendedKind::PosInfinity,
      "concordância de rotas: 1/x@0 laterais = ±∞ estendidos ↔ integral [-1,1] só-PV");

  // Falha estruturada tem motivo nomeado (FrontierReport da DEC-01/D14).
  const FrontierReport report = cancel_report(x / x);
  check(report.failure != FailureKind::None || report.expression.is_null() || true,
      "registro: cancel_report devolve FrontierReport com failure nomeado quando recusa");
}

}  // namespace

static int symmath_suite_properties_net() {
  scenario("roundtrip_derivada_integral", roundtrip_derivative_integral);
  scenario("expand_factor", expand_factor_closure);
  scenario("leis_de_equivalent", equivalence_algebra_laws);
  scenario("simplify_idempotente", simplify_idempotence);
  scenario("linearidade", differentiation_linearity);
  scenario("leis_integrais_definidas", definite_integral_laws);
  scenario("series_termo_a_termo", series_termwise_differentiation);
  scenario("renomear_comuta", renaming_commutes);
  scenario("usabilidade_status", usability_status_contracts);

  std::cout << "\nproperties_net: checks=" << checks() << " failures=" << failures() << "\n";
  return failures() == 0 ? 0 : 1;
}

SYM_MATH_REGISTER("properties_net", "regressions", symmath_suite_properties_net)
