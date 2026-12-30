// algebra_trig_identities — família "algebra".
// Espelho estrutural de docs/tests/algebra.md §tests/algebra_trig_identities_test.cpp: camadas de
// fábricas + identidades + expansões transcendentes (testes DOURADOS da especificação §COB-06 nível
// T) com VERIFICAÇÃO DUPLA — (a) asserts simbólicos via equivalent()/igualdade estrutural/
// check_dump e (b) verificação numérica independente contra std::sin/cos/tanh/... do host com
// kTrigTol = tol_decimal (M2). Ilha numérica independente: neval(expr,x,y) avalia em double;
// safe_points() são os pontos racionais seguros por família (domínios respeitados). Cada bloco roda
// por run(fn) e chama group(...) próprio. Regras: tests/CONVENTIONS.md.
#include "harness.hpp"

#include <cmath>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- avaliação dupla em double (ilha numérica independente do núcleo simbólico) ----------------

double rat_double(const Rational& value) {
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

// REVIEW(defect)[CONFIRMED]: fn_double(kind, value) -> case labels with no switch(kind) and a stray '} else' (g++-13 -fsyntax-only fails); expected switch(kind) with default returning nan.
double fn_double(FnKind kind, double value) {
  
    case FnKind::Sin: return std::sin(value);
    case FnKind::Cos: return std::cos(value);
    case FnKind::Tan: return std::tan(value);
    case FnKind::Exp: return std::exp(value);
    case FnKind::Log: return std::log(value);
    case FnKind::ArcSin: return std::asin(value);
    case FnKind::ArcCos: return std::acos(value);
    case FnKind::ArcTan: return std::atan(value);
    case FnKind::Sinh: return std::sinh(value);
    case FnKind::Cosh: return std::cosh(value);
    case FnKind::Tanh: return std::tanh(value);
    
  } else { return std::nan("");
  
  }
}

double neval(const Expression& expression, double x, double y = 0.0) {
  const auto args = expression.args();
  
    
  if (is_kind(expression.type(), NumericNodeType::Rational)) { return rat_double(expression.rational_value());
    
  }
  else if (is_kind(expression.type(), AtomicNodeType::Symbol)) {
      if (expression == X()) return x;
      if (expression == Y()) return y;
      return std::nan("");
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Add)) { {
      double total = 0.0;
      for (const Expression& term : args) total += neval(term, x, y);
      return total;
    }
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Mul)) { {
      double product = 1.0;
      for (const Expression& factor : args) product *= neval(factor, x, y);
      return product;
    }
    
  }
  else if (is_kind(expression.type(), AlgebraicNodeType::Pow)) {
      return args.size() == 2 ? std::pow(neval(args[0], x, y), neval(args[1], x, y))
                              : std::nan("");
    
  }
  else if (is_kind(expression.type(), FunctionalNodeType::Fn)) {
      return args.size() == 1 ? fn_double(expression.fn_kind(), neval(args[0], x, y))
                              : std::nan("");
    
  } else {
      return std::nan("");
  
  }
}

constexpr double kTrigTol = tol_decimal;   // tolerância decimal/trig canônica (M2)

void check_numeric(const double obtained, const double expected, const std::string& what) {
  const double error = std::fabs(obtained - expected);
  check(error <= kTrigTol, what + " — erro=" + std::to_string(error));
}

std::vector<double> safe_points() { return {0.3, -1.1, 2.0}; }   // domínios respeitados por família

// --- grupo: fábricas públicas transcendentais --------------------------------------------------

void test_fabricas_publicas() {
  group("fabricas_transcendentes");
  check(sinh(X()) == make_fn(FnKind::Sinh, {X()}), "fábrica sinh produz Fn(Sinh)");
  check(cosh(X()) == make_fn(FnKind::Cosh, {X()}), "fábrica cosh produz Fn(Cosh)");
  check(tanh(X()) == make_fn(FnKind::Tanh, {X()}), "fábrica tanh produz Fn(Tanh)");
  check(arcsin(X()) == make_fn(FnKind::ArcSin, {X()}), "fábrica arcsin produz Fn(ArcSin)");
  check(arccos(X()) == make_fn(FnKind::ArcCos, {X()}), "fábrica arccos produz Fn(ArcCos)");
  check(arctan(X()) == make_fn(FnKind::ArcTan, {X()}), "fábrica arctan produz Fn(ArcTan)");
  check_dump(sinh(X()), "sinh(x)", "formatador usa o nome de catálogo sinh");
  check_dump(arctan(Y()), "arctan(y)", "formatador usa o nome de catálogo arctan");
  check(fn_kind_of("sinh") == FnKind::Sinh && fn_kind_of("arcsin") == FnKind::ArcSin,
        "catálogo fecha ida e volta nas novas fábricas");
}

void test_fabricas_vs_host() {
  for (const double point : safe_points()) {
    check_numeric(neval(sinh(X()), point), std::sinh(point), "sinh bate com o host");
    check_numeric(neval(cosh(X()), point), std::cosh(point), "cosh bate com o host");
    check_numeric(neval(tanh(X()), point), std::tanh(point), "tanh bate com o host");
  }
  for (const double point : {-0.5, 0.3}) {   // domínio de arcsin: |x| < 1
    check_numeric(neval(arcsin(X()), point), std::asin(point), "arcsin bate com o host");
    check_numeric(neval(arctan(X()), point), std::atan(point), "arctan bate com o host");
  }
}

// --- grupo: valores especiais exatos ------------------------------------------------------------
// Tabela provada via equivalent(); gap honesto explícito: arccos(0) ≠ 0 (valor é π/2 e a tabela
// estrutural ainda não cobre esse ponto).
void test_valores_especiais() {
  group("valores_especiais");
  struct SpecialCase { const char* label; Expression input; Expression expected; };
  const std::vector<SpecialCase> casos = {
      {"sin(0)=0", sin(number(0)), number(0)},       {"cos(0)=1", cos(number(0)), number(1)},
      {"tan(0)=0", tan(number(0)), number(0)},       {"exp(0)=1", exp(number(0)), number(1)},
      {"log(1)=0", log(number(1)), number(0)},       {"log(e)=1", log(constant("e")), number(1)},
      {"sinh(0)=0", sinh(number(0)), number(0)},     {"cosh(0)=1", cosh(number(0)), number(1)},
      {"tanh(0)=0", tanh(number(0)), number(0)},     {"arctan(0)=0", arctan(number(0)), number(0)},
      {"arcsin(0)=0", arcsin(number(0)), number(0)},
  };
  for (const SpecialCase& c : casos)
    check(equivalent(c.input, c.expected), std::string("T-level: ") + c.label);
  check(!equivalent(arccos(number(0)), number(0)),
        "arccos(0) não vale 0 (é pi/2: gap documentado)");
}

// --- grupo: identidades piragóricas e relações básicas ------------------------------------------
// Positivos provados por equivalent(); adversariais: ausência de prova é resposta honesta.
void test_identidades_pitagoricas_e_hiperbolicas() {
  group("identidades");
  const Expression s2 = pow(sin(X()), number(2));
  const Expression c2 = pow(cos(X()), number(2));
  check(equivalent(add({s2, c2}), number(1)), "T008: sen²x+cos²x=1");
  check(equivalent(s2, add({number(1), number(-1) * c2})), "sen²x=1−cos²x");
  check(equivalent(tan(X()), mul({sin(X()), pow(cos(X()), number(-1))})),
        "tan=x/sen/cos (destrava o gap de ∫tan)");
  check(equivalent(add({pow(cosh(X()), number(2)), number(-1) * pow(sinh(X()), number(2))}),
                   number(1)),
        "cosh²x−sinh²x=1");
  check(equivalent(tanh(X()), mul({sinh(X()), pow(cosh(X()), number(-1))})), "tanh=sinh/cosh");
  check(equivalent(sinh(X()), mul({rational(1, 2), exp(X()) - exp(mul({number(-1), X()}))})),
        "sinh pelas definições exponenciais");
  check(equivalent(cosh(X()), mul({rational(1, 2), exp(X()) + exp(mul({number(-1), X()}))})),
        "cosh pelas definições exponenciais");
  check(!equivalent(tan(X()), sin(X())), "ADVERSARIAL: tan≠sin");
  check(!equivalent(sinh(X()), cosh(X())), "ADVERSARIAL: sinh≠cosh");
  check(!equivalent(tanh(X()), tan(X())), "ADVERSARIAL: tanh≠tan");
  check(!equivalent(add({s2, c2}), number(2)), "ADVERSARIAL: sen²+cos²≠2");
}

// --- TRG-05/U5: piragórica hiperbólica cosh²→1+sinh² -------------------------------------------
// Origem: docs/archive/notes_unit5_design.md:18 (falta registrada) + forma fechada de ∫cosh²dx da
// família G&R 2.414 (primitiva conferida à mão por diferenciação). Adversariais delimitam a regra:
// só dispara em base Fn Cos/Cosh com expoente LITERAL 2.
void test_pitagorica_hiperbolica_trg05() {
  group("trg05_pitagorica_hyperbolica");
  const Expression ch2 = pow(cosh(X()), number(2));
  const Expression sh2 = pow(sinh(X()), number(2));
  check(equivalent(ch2, add({number(1), sh2})), "cosh²x = 1 + senh²x (TRG-05/U5)");
  check(equivalent(pow(cosh(add({X(), Y()})), number(2)),
                   add({number(1), pow(sinh(add({X(), Y()})), number(2))})),
        "cosh² vale para argumento composto x+y (universalidade em t)");
  const Expression primitiva = mul({rational(1, 2), add({X(), mul({sinh(X()), cosh(X())})})});
  check(equivalent(expand(differentiate(primitiva, X())), ch2),
        "d/dx[(x + sinh x·cosh x)/2] ≡ cosh²x (forma fechada de G&R 2.414)");
  for (const double point : safe_points())
    check_numeric(neval(add({number(1), sh2}), point), std::pow(std::cosh(point), 2),
                  "1+senh²=cosh² confere com o host");
  check(!equivalent(sh2, add({number(1), pow(cosh(X()), number(2))})),
        "ADVERSARIAL: a regra NÃO dispara em sinh² (senh² ≠ 1+cosh²)");
  check(refine(pow(cos(X()), number(3)), assumptions({})) == pow(cos(X()), number(3)),
        "ADVERSARIAL: expoente ímpar cos³ permanece fiel (não dispara)");
  check(!equivalent(pow(cosh(X()), X()), add({number(1), pow(sinh(X()), X())})),
        "ADVERSARIAL: expoente não-literal não dispara a piragórica");
}

// Regras logarítmicas condicionais — cada uma dispara somente sob a hypothesis declarada; base
// negativa nunca decompõe (domínio honesto).
void test_identidades_logarithmicas() {
  group("identidades_log");
  const Assumptions positive_x{positive(X())};
  const Assumptions real_x{real(X())};
  const Expression product_log = log(mul({number(2), X()}));
  const Expression split_log = add({log(number(2)), log(X())});
  check(equivalent(product_log, split_log, positive_x), "log(ab)=log a+log b sob positive(b)");
  check(!equivalent(product_log, split_log), "sem hypothesis a decomposição NÃO dispara");
  check(equivalent(log(pow(X(), number(3))), mul({number(3), log(X())}), positive_x),
        "log(a^r)=r·log a sob positive(a)");
  check(equivalent(log(exp(X())), X(), real_x), "log(exp x)=x sob real(x)");
  check(!equivalent(log(exp(X())), X()), "sem real(x) a regra NÃO dispara");
  check(equivalent(exp(log(X())), X(), positive_x), "exp(log x)=x sob positive(x)");
  check(!equivalent(exp(log(X())), X()), "sem positive(x) a regra NÃO dispara");
  check(!equivalent(log(mul({number(-2), X()})), add({log(number(-2)), log(X())}),
                    assumptions({})),
        "base negativa nunca decompõe (domínio honesto)");
}

// Composições diretas versus reversas: as diretas são incondicionais ou semi-condicionais; as
// reversas exigem escolha de ramo (tratado no grupo DEC-04 abaixo).
void test_inversas_trigonometricas() {
  group("inversas_trig");
  check(equivalent(tan(arctan(X())), X()), "tan(arctan x)=x incondicional");
  const Assumptions bounded{greater(X(), number(-1)), less(X(), number(1))};
  check(equivalent(sin(arcsin(X())), X(), bounded), "sin(arcsin x)=x sob −1<x<1 declarado");
  check(!equivalent(sin(arcsin(X())), X()), "sem bounds a composição NÃO dispara");
  check(equivalent(cos(arccos(X())), X(), bounded), "cos(arccos x)=x sob −1<x<1 declarado");
  check(!equivalent(arcsin(sin(X())), X()), "arcsin(sin x)=x exige escolha de ramo (gap)");
}

// --- expansões reais (dois blocos com o mesmo rótulo impresso "expansoes") -----------------------
void test_expansao_adicao() {
  group("expansoes");
  const Expression expanded = trig_expand(sin(add({X(), Y()})));
  check(expanded == add({mul({sin(X()), cos(Y())}), mul({cos(X()), sin(Y())})}),
        "T01: sin(x+y) expandido na forma exata");
  for (const double point : safe_points()) {
    check_numeric(neval(expanded, point, point + 0.4), std::sin(2.0 * point + 0.4),
                  "T01 confere com o host em (x,y)");
    check_numeric(neval(trig_expand(cos(add({X(), Y()}))), point, point + 0.4),
                  std::cos(2.0 * point + 0.4), "cos(x+y) confere com o host");
    check_numeric(neval(trig_expand(sinh(add({X(), Y()}))), point, point + 0.4),
                  std::sinh(2.0 * point + 0.4), "sinh(a+b) confere com o host");
  }
  check(trig_expand(gamma(X())) == gamma(X()), "especiais permanecem fiéis (fora da fórmula)");
}

void test_reducao_e_conversoes() {
  group("expansoes");   // rótulo impresso histórico idêntico ao bloco irmão
  const Expression reduced = trig_reduce(pow(sin(X()), number(2)));
  check(reduced == mul({rational(1, 2), add({number(1), number(-1) * cos(mul({number(2), X()}))})}),
        "sen²x=(1−cos2x)/2 na forma exata");
  for (const double point : safe_points()) {
    check_numeric(neval(reduced, point), std::pow(std::sin(point), 2), "sen²x confere com o host");
    check_numeric(neval(trig_reduce(pow(sinh(X()), number(2))), point),
                  std::pow(std::sinh(point), 2), "sinh²x=(cosh2x−1)/2 confere com o host");
  }
  check(trig_reduce(pow(sin(X()), number(3))) == pow(sin(X()), number(3)),
        "expoente ímpar permanece fiel");
  for (const double point : safe_points()) {
    check_numeric(neval(trig_to_exp(sinh(X())), point), std::sinh(point),
                  "trig_to_exp(sinh) confere com o host");
    check_numeric(neval(trig_to_exp(cosh(X())), point), std::cosh(point),
                  "trig_to_exp(cosh) confere com o host");
  }
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()), "roundtrip Euler sin fechado");
  check(exp_to_trig(trig_to_exp(cosh(X()))) == cosh(X()), "roundtrip hiperbólico cosh fechado");
}

// Integração identities↔simplify/refine: o critério de custo decide quando a identidade vale.
void test_simplificacao_com_identidades() {
  group("simplificacao");
  check(simplify(add({pow(sin(X()), number(2)), pow(cos(X()), number(2))})) == number(1),
        "S02: simplify(sen²+cos²)=1 (custo menor vence)");
  check(simplify(add({pow(cosh(X()), number(2)), number(-1) * pow(sinh(X()), number(2))})) ==
            number(1),
        "simplify(cosh²−sinh²)=1");
  check(simplify(tan(X())) == tan(X()), "tan permanece: sin/cos custaria mais (node_count)");
  check(refine(log(exp(X())), assumptions({real(X())})) == X(),
        "refine aplica log(exp x)=x sob real(x)");
  const Assumptions positive_x{positive(X())};
  const Expression refined_log = refine(log(mul({number(2), X()})), positive_x);
  check(!refined_log.is_null(), "refine sob positive devolve forma não-nula para log(2x)");
  check(equivalent(refined_log, add({log(number(2)), log(X())}), positive_x),
        "resultado do refine continua equivalente sob as hypotheses");
}

// Fronteira de domínio e recusas honestas: fábrica recusa denominador zero (A016, EXPECT_REJECT/A2);
// sqrt(-1)≠i aqui (gap Complex incompleto); aproximado fora do normalizador racional (D29).
void test_dominio_recusas_simbolicas() {
  group("dominio_recusas");
  EXPECT_REJECT(rational(1, 0), "denominador zero é recusado na fábrica (A016)");
  check(!equivalent(sqrt(number(-1)), constant("I")),
        "sqrt(-1)=i fora do alcance (Complex incompleto — gap documentado)");
  check(!equivalent(add({sin(X()), number(1)}), add({cos(X()), number(1)})),
        "ADVERSARIAL: somas distintas permanecem distintas");
  check(!equivalent(approximate(Numeric(0.5)), rational(1, 2)),
        "aproximado não entra na prova exata (D29)");
}

void test_dominio_recusas_host() {
  for (const double point : safe_points()) {
    check_numeric(neval(add({pow(sin(X()), number(2)), pow(cos(X()), number(2))}), point), 1.0,
                  "sen²+cos²=1 confere com o host");
    check_numeric(neval(tan(X()), point), std::sin(point) / std::cos(point),
                  "tan=sin/cos confere com o host");
    check_numeric(neval(add({pow(cosh(X()), number(2)), number(-1) * pow(sinh(X()), number(2))}),
                       point),
                  1.0, "cosh²−sinh²=1 confere com o host");
  }
  for (const double point : {0.3, 1.7}) {   // domínio do log: x > 0
    check_numeric(neval(log(mul({number(2), X()})), point), std::log(2.0 * point),
                  "log(2x) confere com o host no domínio positivo");
    check_numeric(neval(add({log(number(2)), log(X())}), point),
                  std::log(2.0) + std::log(point), "log a + log b confere com o host");
  }
}

// --- DEC-06=B: recíprocos trig/hiperbólicos como AÇÚCAR estrutural -------------------------------
// Fábricas sec/csc/sech/csch sobre pow(fn,−1): SEM enumerador novo em FnKind. Asserts estruturais
// EXATOS (açúcar ≡ pow por construção), impressão estável pinada e conferência numérica host.
void test_dec06_fabricas_acucar() {
  group("dec06_fabricas_acucar");
  check(sec(X()) == pow(cos(X()), number(-1)), "SEC: sec(x) ≡ pow(cos x,−1) pela própria construção");
  check(csc(X()) == pow(sin(X()), number(-1)), "CSC: csc(x) ≡ pow(sin x,−1)");
  check(sech(Y()) == pow(cosh(Y()), number(-1)), "SECH: sech(y) ≡ pow(cosh y,−1)");
  check(csch(Y()) == pow(sinh(Y()), number(-1)), "CSCH: csch(y) ≡ pow(sinh y,−1)");
  check(sec(X()).type() == identity_of(AlgebraicNodeType::Pow) && sec(X()).fn_kind() == FnKind::None,
        "DEC-06: sec(x) é nó Pow sem FnKind dedicado (não há kind Sec na AST)");
  check_dump(sec(X()), "pow(cos(x),-1)", "impressão canônica de sec(x)");
  check_dump(csch(Y()), "pow(sinh(y),-1)", "impressão canônica de csch(y)");
  check(fn_kind_of("sec") == FnKind::None && fn_kind_of("csch") == FnKind::None,
        "DEC-06: sec/csch NÃO são nomes de núcleo (enum intocado)");
  bool catalog_polluted = false;
  for (const std::string_view name : catalog_fn_names())
    catalog_polluted = catalog_polluted || name == "sec" || name == "csc" ||
                       name == "sech" || name == "csch";
  check(!catalog_polluted, "catálogo fn continua sin..sign (recíprocos não entraram)");
}

void test_dec06_fabricas_host() {
  for (const double point : safe_points()) {   // sem polos nos pontos seguros
    check_numeric(neval(sec(X()), point), 1.0 / std::cos(point), "sec bate com 1/cos do host");
    check_numeric(neval(csc(X()), point), 1.0 / std::sin(point), "csc bate com 1/sen do host");
    check_numeric(neval(sech(X()), point), 1.0 / std::cosh(point), "sech bate com 1/cosh do host");
    check_numeric(neval(csch(X()), point), 1.0 / std::sinh(point), "csch bate com 1/senh do host");
  }
}

// Piragórica EXTENDIDA a formas COM RECÍPROCO (cosh²−sinh²=1 dividida por cosh²): prova sai do
// motor via equivalent(), sem resposta pré-programada. GAP DEC-06: tan²=sec²−1 NÃO é provado
// (piragórica circular com recíproco fora do lote). Convenção de polos-excerados pinada.
// [A2] sqrt(4)=2 DOBRA desde a dobra de potências racionais exatas (fold_rational_powers /
// pré-passo de equivalent) — o pin negativo histórico foi invertido abaixo.
void test_dec06_pitagorica_reciproca() {
  group("dec06_pitagorica_reciproca");
  const Expression t2 = pow(tanh(X()), number(2));
  const Expression s2 = pow(sech(X()), number(2));
  check(equivalent(t2, add({number(1), mul({number(-1), s2})})),
        "DEC-06: tanh²x = 1 − sech²x (piragórica hiperbólica ÷ cosh²)");
  check(equivalent(add({s2, t2}), number(1)),
        "DEC-06: sech²x + tanh²x = 1 (forma colapsada da mesma relação)");
  check(!equivalent(t2, add({number(1), s2})), "ADVERSARIAL: tanh² ≠ 1 + sech²");
  check(!equivalent(pow(tan(X()), number(2)), add({s2, number(-1)})),
        "GAP DEC-06: tan² = sec² − 1 não provado (piragórica circular c/ recíproco fora do lote)");
// REVIEW(contract)[CONFIRMED]: equivalent(sec(x)*cos(x), 1) with no assumptions -> true in build/libsymmath.a; expected a stated pole-exclusion convention or a nonzero(cos(x)) guard, since cos(x)=0 makes sec(x) undefined.
  check(equivalent(mul({sec(X()), cos(X())}), number(1)),
        "POLOS: sec(x)·cos(x)=1 sob convenção de polos-excerados (x·x⁻¹≡1 da U7b)");
  check(equivalent(sqrt(number(4)), number(2)),
        "[A2] sqrt(4)=2 dobra (potência perfeita racional exata)");
  check(!equivalent(sqrt(number(2)), number(2)),
        "[A2 adversarial] sqrt(2) não é 2 (potência perfeita exigida — ausência honesta)");
  check(equivalent(sqrt(number(-1)), constant("I")),
        "[A5] sqrt(-1)=I no ramo principal");
  check(equivalent(exp(mul({rational(1, 2), constant("I"), constant("pi")})), constant("I")),
        "[A5] exp(I·pi/2)=I (Euler, ramo principal)");
  check(!equivalent(exp(mul({rational(1, 3), constant("I"), constant("pi")})), constant("I")),
        "[A5 adversarial] exp(I·pi/3) não é I (fora da grade pi/2 — ausência honesta)");
  for (const double point : safe_points()) {
    check_numeric(neval(t2, point), std::pow(std::tanh(point), 2), "tanh² confere com o host");
    check_numeric(neval(s2, point), std::pow(1.0 / std::cosh(point), 2),
                  "sech² confere com o host");
  }
}

// --- DEC-04=B/TRG-02: composições função∘inversa no RAMO PRINCIPAL ------------------------------
// Origem: INVERSE_TRIG_VALIDATION.md §3/§24 ("should not automatically simplify without sufficient
// assumptions"). Intervalos principais ABERTOS (endpoints fora: API sem desigualdade não-estrita —
// gap). Dupla verificação: prova sob hypotheses explícitas + AUSÊNCIA sem elas; adversariais de
// intervalo errado/par trocado (regra D3).
Assumptions asin_tan_interval() {
  const Expression half_pi = mul({rational(1, 2), constant("pi")});
  return Assumptions{greater(X(), number(-1) * half_pi), less(X(), half_pi)};
}

// [repin SHC-086/DEC-58] hi era 2π enquanto o consumidor descreve "sob 0<x<π": helper e descrição
// agora dizem a mesma coisa (publicações anteriores eram INSOUND).
Assumptions acos_interval() {
  return Assumptions{greater(X(), number(0)), less(X(), constant("pi"))};
}

void test_dec04_provas_e_ausencias() {
  group("dec04_ramos_principais");
  const Assumptions asin_tan{asin_tan_interval()};
  const Assumptions acos{acos_interval()};
  check(equivalent(arcsin(sin(X())), X(), asin_tan),
        "arcsin(sin x)=x sob −π/2<x<π/2 declarado (TRG-02 via DEC-04=B)");
  check(refine(arcsin(sin(X())), asin_tan) == X(),
        "refine aplica arcsin(sin x)=x sob o intervalo principal");
  check(equivalent(arctan(tan(X())), X(), asin_tan),
        "arctan(tan x)=x sob −π/2<x<π/2 (polos excluídos pelo intervalo aberto)");
  check(equivalent(arccos(cos(X())), X(), acos),
        "arccos(cos x)=x sob 0<x<π (repin DEC-58: intervalo = descrição do consumidor)");
}

void test_dec04_ausencias_e_adversariais() {
  group("dec04_ramos_principais");   // mesmo rótulo do bloco irmão (família de branches)
  // AUSÊNCIA sempre sem hypothesis — nunca palpite.
  check(!equivalent(arcsin(sin(X())), X()), "ADVERSARIAL: arcsin(sin x) sem hypothesis fica ausente");
  check(!equivalent(arctan(tan(X())), X()), "ADVERSARIAL: arctan(tan x) sem hypothesis fica ausente");
  check(!equivalent(arccos(cos(X())), X()), "ADVERSARIAL: arccos(cos x) sem hypothesis fica ausente");
  // Intervalo ERRADO, par TROCADO e composição sem regra de ramo recusam.
  const Assumptions outside_main{greater(X(), number(2)), less(X(), number(3))};
  check(!equivalent(arcsin(sin(X())), X(), outside_main),
        "ADVERSARIAL: x∈(2,3) FORA do ramo principal permanece ausente");
  check(!equivalent(arccos(cos(X())), X(), asin_tan_interval()),
        "ADVERSARIAL: arccos exige (0,π); dar (−π/2,π/2) NÃO dispara");
  const Assumptions pare_trocado{asin_tan_interval()};
  check(!equivalent(arcsin(cos(X())), X(), pare_trocado),
        "ADVERSARIAL: arcsin∘cos não tem regra de ramo (par trocado)");
  check(!equivalent(arctan(sin(X())), X(), pare_trocado),
        "ADVERSARIAL: arctan∘sin par trocado permanece ausente");
  check(!equivalent(arcsin(sin(X())), X(),
                    assumptions({greater(X(), number(-1) * mul({rational(1, 2), constant("pi")}))})),
        "GAP: só lower bound não basta (intervalo fechado exigiria <= na API)");
}

// [SHC-086 · repin-R2-integral DEC-58] Negativos discriminantes: o refutado-exato-do-laudo vira
// AUSÊNCIA-TIPADA sob o MESMO par de hypotheses (0,2π). Conferência com o host usando π do host
// (constante independente do motor — M1). Borda x=π: identidade VALE na borda; a ausência vem da
// API sem ≤, não da matemática.
void test_shc086_arccos_repin_negativos() {
  group("dec04_arccos_repin_negativos");
  const Expression t3 = mul({rational(3, 2), constant("pi")});
  const Expression t5 = mul({rational(5, 4), constant("pi")});
  const Expression two_pi = mul({number(2), constant("pi")});
  const Assumptions under_two_pi_t3{greater(t3, number(0)), less(t3, two_pi)};
  check(!equivalent(arccos(cos(t3)), t3, under_two_pi_t3),
        "[SHC-086/DEC-58] arccos(cos(3π/2))=3π/2 vira AUSÊNCIA-TIPADA sob (0,2π) — refutado "
        "[exact]: cos(3π/2)=0 ⇒ arccos(0)=π/2 ≠ 3π/2 (coef. 3/2≠1/2 em Q)");
  check(!equivalent(arccos(cos(t5)), t5,
                    assumptions({greater(t5, number(0)), less(t5, two_pi)})),
        "[SHC-086/DEC-58] arccos(cos(5π/4))=5π/4 também ausente — [numeric-evidence: "
        "cos(5π/4)=-√2/2 ⇒ arccos=3π/4≠5π/4]");
  const double pi_c = 3.14159265358979323846;   // constante do host, independente do motor (M1)
  check(std::fabs(std::acos(std::cos(3.0 * pi_c / 2.0)) - pi_c / 2.0) < kTrigTol,
        "[numeric-evidence tol kTrigTol] host confirma arccos(cos(3π/2))=π/2, não 3π/2");
  check(std::fabs(std::acos(std::cos(5.0 * pi_c / 4.0)) - 3.0 * pi_c / 4.0) < kTrigTol,
        "[numeric-evidence tol kTrigTol] host confirma arccos(cos(5π/4))=3π/4, não 5π/4");
  check(std::fabs(std::acos(std::cos(pi_c)) - pi_c) < kTrigTol,
        "borda x=π: identidade VALE ([numeric-evidence] host) — ausência vem da API sem ≤, não da "
        "matemática (fronteira DEC-58: aberta-consistente-com-as-irmãs arcsin/arctan)");
  check(!equivalent(arccos(cos(X())), X(), assumptions({greater(X(), number(0))})),
        "GAP borda-aberta: só lower bound não basta — símbolo sob (0,+∞) fica ausente");
}

// Família AFIRMATIVA pós-flip: a regra cobre o ângulo GENÉRICO em (0,π), não só a instância-x;
// wrapper trivial add(x,0) segue AUSÊNCIA honesta (medido: não publica ≠ valor errado).
void test_shc086_arccos_repin_familia() {
  group("dec04_arccos_repin_familia");
  const Assumptions inside_pi{greater(X(), number(0)), less(X(), constant("pi"))};
  check(!equivalent(arccos(cos(add({X(), number(0)}))), X(), inside_pi),
        "[SHC-086/DEC-58] wrapper trivial add(x,0): a regra estructural casa com o ângulo ESCRITO; "
        "sem normalização prévia ⇒ AUSÊNCIA honesta (medido)");
  const Expression sq = pow(X(), number(2));
  check(equivalent(arccos(cos(sq)), sq,
                   assumptions({greater(sq, number(0)), less(sq, constant("pi"))})),
        "[SHC-086/DEC-58] arg-não-linear x² fecha sob hipótese ACERCA do próprio ângulo (família)");
  check(!equivalent(arccos(cos(sq)), sq, inside_pi),
        "[SHC-086/DEC-58] hipóteses em x NÃO bastam para ângulo x² (alvo trocado fica ausente)");
  check(!equivalent(arccos(cos(X())), X()),
        "[SHC-086/DEC-58] símbolo-sem-hypothesis permanece ausente (ausência ≠ palpite, D3)");
  const Expression two_pi = mul({number(2), constant("pi")});
  check(!equivalent(arccos(cos(two_pi)), two_pi),
        "[SHC-086/DEC-58] múltiplo-de-2π concreto nunca fecha por esta regra (corpus de borda)");
}

// Conferência numérica independente nos host libs: dentro dos intervalos confere; FORA dela o host
// confirma que quebra (a ausência é factual, não conveniência).
void test_dec04_verificacao_numerica() {
  group("dec04_verificacao_numerica");
  for (const double point : {-1.4, -0.3, 0.7, 1.4}) {   // pontos em (−π/2, π/2)
    check_numeric(std::asin(std::sin(point)), point, "arcsin(sin x)=x confere com o host dentro");
    check_numeric(std::atan(std::tan(point)), point, "arctan(tan x)=x confere com o host dentro");
  }
  for (const double point : {0.4, 1.5, 2.9}) {          // pontos em (0, π)
    check_numeric(std::acos(std::cos(point)), point, "arccos(cos x)=x confere com o host dentro");
  }
  check(std::fabs(std::asin(std::sin(3.0)) - 3.0) > kTrigTol,
        "fora: arcsin(sin 3)≠3 porque 3 ∉ (−π/2,π/2) — confere com o host");
  check(std::fabs(std::acos(std::cos(3.5)) - 3.5) > kTrigTol,
        "fora: arccos(cos 3.5)≠3.5 porque 3.5 > π — confere com o host");
  check(std::fabs(std::atan(std::tan(3.5)) - 3.5) > kTrigTol,
        "fora: atan(tan 3.5)≠3.5 (pole em π/2) — confere com o host");
}

// Convenção ÚNICA de ramo principal estendida (coerência DEC-04 item 3): regras condicionais de
// log/potências pressupõem o ramo principal (corte em (−∞,0]); pins com goldens + dupla verificação.
void dec04_host_confere() {
  for (const double point : {0.3, 1.7}) {
    check_numeric(std::pow(std::exp(point), 0.5), std::exp(0.5 * point),
                  "(e^x)^(1/2)=e^(x/2) confere com o host");
    check_numeric(std::log(std::pow(point, 0.5)), 0.5 * std::log(point),
                  "log(x^(1/2))=(1/2)·log x confere com o host em x>0");
  }
}

// [RepIN DEC-40 · BUG-SHC-037] Log(e^t)=t−2πik: z=3πi dá e^{3πi}=−1, correto ((−1)^{1/2}=i); o
// colapso INCONDICIONAL publicava e^{3πi/2}=−i (troca de sinal). r NÃO-inteiro agora exige real(t);
// sem declaração ⇒ AUSÊNCIA honesta. Expoente INTEIRO segue ungated ((e^z)²=e^{2z}).
void test_dec04_convencao_log_potencias() {
  group("dec04_convencao_log_potencias");
  const Assumptions positive_x{positive(X())};
  check(equivalent(log(exp(X())), X(), assumptions({real(X())})),
        "CONVENÇÃO: log(exp x)=x sob real(x) (ramo principal do log)");
  check(!equivalent(log(exp(X())), X()),
        "ADVERSARIAL: log(exp x) sem real(x) fica ausente (ramo complexo é CPL-02)");
  check(equivalent(exp(log(X())), X(), positive_x),
        "CONVENÇÃO: exp(log x)=x sob positive(x) (mesmo ramo principal)");
  check(equivalent(log(pow(X(), rational(1, 2))), mul({rational(1, 2), log(X())}), positive_x),
        "CONVENÇÃO: log(a^r)=r·log a sob positive(a) (expoente fracionário)");
  const Assumptions real_x{real(X())};
  check(equivalent(pow(exp(X()), rational(1, 2)), exp(mul({rational(1, 2), X()})), real_x),
        "CONVENÇÃO (repin DEC-40): (e^x)^(1/2)=e^(x/2) sob real(x), expoente fracionário");
  check(!equivalent(pow(exp(X()), rational(1, 2)), exp(mul({rational(1, 2), X()}))),
        "ADVERSARIAL DE AUSÊNCIA (pin TRANSITÓRIO do evento sucessor DEC-40): (e^x)^(1/2) sem "
        "real(x) fica ausente (CPL-02/GAP-R)");
  check(equivalent(pow(exp(X()), number(2)), exp(mul({number(2), X()}))),
        "DEC-40: expoente INTEIRO segue ungated — fold (e^z)²=e^{2z} preservado sem hypothesis");
  dec04_host_confere();
  check(!equivalent(sqrt(pow(X(), number(2))), X()),
        "ADVERSARIAL: sqrt(x²)=x SEM hypothesis fica ausente (o certo seria |x|)");
  check(equivalent(sqrt(pow(X(), number(2))), X(), positive_x),
        "sob positive(x) sqrt(x²)=x fecha (mesma política dos guards positive das regras log)");
}

// --- TRG-03: aritmética de constantes opacas π — valores especiais -------------------------------
// Contrato: docs/solver_engine_prep_f2.md §2 (PRIMEIRO sub-lote da F2). Tabela ESTRUTURAL para
// ângulo k·(π/2), k∈ℚ, sobre o átomo OPACO pi(). Polos e k fora da tabela = AUSÊNCIA HONESTA.
// Goldens STRUCTURAIS via equivalent(): nunca decimais (DES-11: n_value recusa amostrar π).
void trg03_positivos() {
  const Expression pi_c = constant("pi");
  const Expression half_pi = mul({rational(1, 2), pi_c});
  check(equivalent(sin(half_pi), number(1)), "TRG-03 F2: sin(pi/2)=1");
  check(equivalent(sin(mul({rational(-1, 2), pi_c})), number(-1)), "TRG-03 F2: sin(-pi/2)=-1");
  check(equivalent(cos(pi_c), number(-1)), "TRG-03 F2: cos(pi)=-1");
  check(equivalent(cos(half_pi), number(0)), "TRG-03 F2: cos(pi/2)=0");
  check(equivalent(tan(mul({rational(1, 4), pi_c})), number(1)), "TRG-03 F2: tan(pi/4)=1");
  check(equivalent(cos(number(0)), number(1)), "TRG-03 F2: cos(0)=1");
  check(equivalent(sin(pi_c), number(0)), "TRG-03 F2: sin(pi)=0");
  check(equivalent(tan(number(0)), number(0)), "TRG-03 F2: tan(0)=0");
  check(equivalent(tan(mul({rational(-1, 4), pi_c})), number(-1)), "TRG-03 F2: tan(-pi/4)=-1");
}

// Extensão sound por aritmética modular de k (períodos 2π sen/cos, π tan) + cobertura da forma
// expandida DENTRO de Fn (top-level o canon polinomial já colapsa — regressão pinada).
void trg03_periodo_e_forma_expandida() {
  const Expression pi_c = constant("pi");
  const Expression half_pi = mul({rational(1, 2), pi_c});
  check(equivalent(sin(mul({rational(5, 2), pi_c})), number(1)),
        "TRG-03 F2: sin(5pi/2)=1 (k módulo período)");
  check(equivalent(cos(mul({rational(3, 2), pi_c})), number(0)),
        "TRG-03 F2: cos(3pi/2)=0 (k módulo período)");
  check(equivalent(add({half_pi, half_pi}), pi_c),
        "TRG-03 F2: pi/2+pi/2=pi (canon top-level já colapsa — regressão)");
  check(equivalent(sin(add({half_pi, half_pi})), number(0)),
        "TRG-03 F2: sin(pi/2+pi/2)=sin(pi)=0 (forma expandida dentro de Fn)");
}

// NEGATIVOS obrigatórios: cada pin compara com o valor MATEMATICAMENTE verdadeiro que fica FORA
// da tabela inicial — prova que ele NÃO dobra (precedente: "sqrt(4)=2 não dobra").
void trg03_negativos_ausencia_honesta() {
  const Expression pi_c = constant("pi");
  check(!equivalent(sin(mul({rational(1, 3), pi_c})), mul({sqrt(number(3)), rational(1, 2)})),
        "TRG-03 negativo F2: sin(pi/3) NÃO colapsa (√3/2 fora da tabela)");
  check(!equivalent(tan(mul({rational(1, 2), pi_c})), number(1)) &&
            !equivalent(tan(mul({rational(1, 2), pi_c})), number(0)),
        "TRG-03 negativo F2: tan(pi/2) PERMANECE ausente (polo honesto)");
  check(!equivalent(sin(mul({rational(1, 5), pi_c})),
                    mul({rational(1, 4),
                         sqrt(add({number(10), mul({number(-1), sqrt(number(5))})}))})),
        "TRG-03 negativo F2: sin(pi/5) não colapsa (√(10−2√5)/4 real, permanência honesta)");
}

void test_trg03_valores_especiais() {
  group("trg03_valores_especiais");
  trg03_positivos();
  trg03_periodo_e_forma_expandida();
  trg03_negativos_ausencia_honesta();
}

// --- SHC-GAP-S: round-trips de ângulos CIRCULARES escalados -------------------------------------
// Esperado derivado À MÃO pela identidade de Euler, incondicional em ℂ para k inteiro literal:
// (e^{iku}−e^{−iku})/(2i) ≡ sin(k·u) e (e^{iku}+e^{−iku})/2 ≡ cos(k·u). Verificação dupla:
// igualdade estrutural (contrato de FORMA, D4) + conferência numérica contra o host (M1/M2).
void test_gap_s_roundtrip_angulos_escalados() {
  group("gap_s_roundtrip_angulos_escalados");
  const Expression angulo2 = mul({number(2), X()});
  check(exp_to_trig(trig_to_exp(sin(angulo2))) == sin(angulo2),
        "SHC-GAP-S: roundtrip sen(2x) fecha — k inteiro viaja no ângulo (Euler incondicional)");
  check(exp_to_trig(trig_to_exp(cos(mul({number(3), X()})))) == cos(mul({number(3), X()})),
        "SHC-GAP-S: roundtrip cos(3x) fecha");
  check(exp_to_trig(trig_to_exp(sin(Y()))) == sin(Y()),
        "SHC-GAP-S: borda k=1 com variável renomeada byte-fiel ao roundtrip pré-fix");
  check(exp_to_trig(trig_to_exp(sin(mul({number(-2), X()})))) == sin(mul({number(-2), X()})),
        "SHC-GAP-S: escala negativa sen(-2x) fecha — sinal do k viaja estruturalmente");
  const Expression composto = mul({number(2), add({number(1), Y()})});
  check(exp_to_trig(trig_to_exp(sin(composto))) == sin(composto),
        "SHC-GAP-S: ângulo composto sen(2·(y+1)) fecha (escalar×Add preservado)");
  check(exp_to_trig(trig_to_exp(cosh(mul({number(2), X()})))) == cosh(mul({number(2), X()})),
        "controle: cosh(2x) continua aceito pós-fix (hiperbólicos intocados)");
  check(exp_to_trig(trig_to_exp(sinh(mul({number(3), Y()})))) == sinh(mul({number(3), Y()})),
        "controle: sinh(3y) continua aceito pós-fix");
}

void test_gap_s_conferencia_host() {
  group("gap_s_roundtrip_angulos_escalados");
  for (const double point : safe_points()) {
    check_numeric(neval(exp_to_trig(trig_to_exp(sin(mul({number(2), X()})))), point),
                  std::sin(2.0 * point), "sen(2x) roundtrip confere com o host");
    check_numeric(neval(exp_to_trig(trig_to_exp(cos(mul({number(3), X()})))), point),
                  std::cos(3.0 * point), "cos(3x) roundtrip confere com o host");
    check_numeric(neval(exp_to_trig(trig_to_exp(sin(mul({number(-2), X()})))), point),
                  std::sin(-2.0 * point), "sen(-2x) roundtrip confere com o host (sinal)");
  }
}

// Recusas (M3 — recusa é AFIRMAÇÃO): átomo livre NÃO é escala racional (strip não raspa nada e a
// identidade geral fecha); escala fracionária ⇒ AUSÊNCIA nomeada; escala zero ⇒ recusa; par euler
// SEM o fator 1/2 vale 2·sen(2x), logo a guard coefficient==1/2 continua barrando (fix NÃO faz
// colapso ad-hoc por conveniência).
void test_gap_s_recusas_honestas_escalado() {
  group("gap_s_recusas_honestas_escalado");
  const Expression simbolica = trig_to_exp(sin(mul({symbol("a"), X()})));
  check(exp_to_trig(simbolica) == sin(mul({symbol("a"), X()})),
        "SHC-GAP-S: ângulo a·x com átomo livre roundtrip por identidade geral (PRE-idêntico)");
// REVIEW(contract)[LIKELY]: fracionaria check only asserts exp_to_trig returns the input, not a named refusal; expected a *_report/reason assertion for the 'absence' claimed in the description.
  const Expression fracionaria = trig_to_exp(sin(mul({rational(1, 2), X()})));
  check(exp_to_trig(fracionaria) == fracionaria,
        "SHC-GAP-S: escala fracionária x/2 fora da família inteira ⇒ AUSÊNCIA nomeada (não chute)");
  const Expression degenerada = trig_to_exp(sin(mul({number(0), X()})));
  check(exp_to_trig(degenerada) == degenerada,
        "SHC-GAP-S: escala zero degenerada ⇒ recusa (nunca colapso ad-hoc do coeficiente)");
  const Expression expo = mul({constant("I"), number(2), X()});
  const Expression par_sem_coef =
      add({make_fn(FnKind::Exp, {expo}), make_fn(FnKind::Exp, {mul({number(-1), expo})})});
  check(exp_to_trig(par_sem_coef) == par_sem_coef,
        "SHC-GAP-S: par euler sem fator 1/2 permanece recusado (coef ≠ 1/2 ⇒ ausência)");
}

// --- BUG-MATCH-SQUARED-LIFETIME (segunda manifestação de edo009f1) ------------------------------
// RED medido (evidence/exec-match-squared/REPORT.md): pré-fix, match_squared guardava ponteiros para o
// buffer do temporário de flatten_mul e dereferenciava após a destruição — UB lido sob alocador de
// quarentena. O input é a FORMA exata que exercita o frame (Add com termos Mul(coef, Fn²)).
Expression bug_msq_shape_alvo() {
  return add({mul({number(2), pow(sin(X()), number(2))}), mul({number(3), pow(cos(X()), number(2))})});
}

void bug_msq_estabilidade_do_shape_que_abortava() {
  group("bug_msq_estabilidade_do_shape_que_abortava");
  const Expression alvo = bug_msq_shape_alvo();
  for (int rodada = 0; rodada < 50; ++rodada)
    check(full_simplify(alvo) == alvo,
          "BUG-MATCH-SQUARED-LIFETIME: forma exata que abortava permanece estável sob repetição "
          "(coeficientes 2,3 não unitários ⇒ ausência honesta de colapso)");
  const Expression vizinha = add({mul({number(3), pow(sin(X()), number(2))}),
                                  mul({number(3), pow(cos(X()), number(2))})});
  check(!equivalent(alvo, vizinha),
        "BUG-MATCH-SQUARED-LIFETIME: vizinho 3·sen²+3·cos² ≠ 2·sen²+3·cos² (ausência de fusão "
        "indevida entre coeficientes distintos)");
}

void bug_msq_controles_de_regras_irmas() {
  group("bug_msq_controles_de_regras_irmas");
  check(equivalent(add({pow(sin(X()), number(2)), pow(cos(X()), number(2))}), number(1)),
        "BUG-MATCH-SQUARED-LIFETIME: sen²+cos²=1 segue colapsando (controle positivo)");
  const Expression dupla = full_simplify(add({mul({number(-1), pow(sin(X()), number(2))}),
                                              pow(cos(X()), number(2))}));
  check(dupla == make_fn(FnKind::Cos, {mul({number(2), X()})}),
        "BUG-MATCH-SQUARED-LIFETIME: −sen²+cos² colapsa para cos(2x) (ramo de sinal misto)");
  for (const double point : safe_points()) {
    check_numeric(neval(bug_msq_shape_alvo(), point),
                  2.0 * std::sin(point) * std::sin(point) + 3.0 * std::cos(point) * std::cos(point),
                  "BUG-MATCH-SQUARED-LIFETIME: 2sen²+3cos² confere com o host em x=dado");
    check_numeric(neval(make_fn(FnKind::Cos, {mul({number(2), X()})}), point),
                  std::cos(2.0 * point), "controle: cos(2x) confere com o host");
  }
}

// [DEC-54-R1 opção (a)] Declaração OBRIGATORIA de alcance: este grupo só vira GATE discriminante
// sob (i) build quarentena-dev ou (ii) sanitizer externo detectado abaixo. Em MinGW/UCRT puro o
// alocador padrão PRESERVA bytes liberados: o loop passa MESMO com o bug reinstalado —
// cobertura-de-aparencia NÃO vale como prova de ausência de UAF fora dessas condições.
#if defined(__SANITIZE_ADDRESS__)
#  define SYMMATH_DEC54R1_SANITIZER_ATIVO 1
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define SYMMATH_DEC54R1_SANITIZER_ATIVO 1
#  endif
#endif
#ifndef SYMMATH_DEC54R1_SANITIZER_ATIVO
#  define SYMMATH_DEC54R1_SANITIZER_ATIVO 0
#endif

void bug_msq_dec54r1_pino_shape_gatilho_sob_asan_declarado() {
  group("bug_msq_dec54r1_pino_discrimina_apenas_com_quarentena_dev_ou_asan");
  const Expression alvo = bug_msq_shape_alvo();
  for (int rodada = 0; rodada < 50; ++rodada)
    check(full_simplify(alvo) == alvo,
          "DEC-54-R1: pino do shape-gatilho exato da classe Mul{coef*sen^2, coef*cos^2}"
          " (body-dangling pos-bloco em match_squared); sob ASAN/quarentena-dev este laco"
          " e gate REAL — um UAF reinstalado aborta aqui");
#if !SYMMATH_DEC54R1_SANITIZER_ATIVO
  std::cout << "[AVISO-DECLARADO] bug_msq_dec54r1: sem quarentena-dev nem sanitizer externo"
               " nesta execucao; o alocador padrao preserva bytes liberados, logo este grupo"
               " NAO discrimina reintroducao do UAF (DEC-54-R1, opcao-a-com-declaracao)\n";
#endif
}

// --- SHC-087/DEC-58-B: pino regressivo do busy-loop em exp_arg_add ------------------------------
// RED pré-fix medido: refine/equivalent de Mul com ≥2 fatores Exp de bases estruturalmente
// distintas congelava em RC=124 (~10 s). Esperados [exact] pela lei e^x·e^y=e^{x+y} em todo ℂ.
void shc087_exp_prod_multi_base_funde_sem_busy_loop() {
  group("shc087_exp_prod_multi_base_funde_sem_busy_loop");
  const Expression y = symbol("y");
  check(refine(mul({exp(X()), exp(y)}), assumptions({})) == exp(add({X(), y})),
        "SHC-087/DEC-58-B: refine(e^x·e^y) fecha em e^(x+y) — pré-fix era busy-loop RC=124");
  check(equivalent(mul({exp(X()), exp(y)}), exp(add({X(), y}))),
        "SHC-087/DEC-58-B: equivalent() PROVA a identidade verdadeira (rota trig_id_rewrite"
        " tambem congelava pre-fix)");
  check(!equivalent(mul({exp(X()), exp(y)}), exp(add({X(), mul({number(-1), y})}))),
        "SHC-087/DEC-58-B: negativo discriminante — e^x·e^y≠e^(x−y); a fusao NÃO prova"
        " igualdade falsa vizinha");
  check(refine(mul({exp(X()), exp(X()), exp(y)}), assumptions({})) ==
            exp(add({mul({number(2), X()}), y})),
        "SHC-087/DEC-58-B: tripla mista e^x·e^x·e^y fecha em e^(2x+y) (coeficientes somam)");
  check(refine(mul({exp(X()), exp(mul({rational(1, 2), X()}))}), assumptions({})) ==
            exp(mul({rational(3, 2), X()})),
        "SHC-087/DEC-58-B: coeficiente fracionário e^x·e^(x/2)=e^(3x/2) continua fechando");
  check(refine(mul({exp(X()), exp(X())}), assumptions({})) == exp(mul({number(2), X()})),
        "SHC-087/DEC-58-B: controle mesma-base drift-zero — e^x·e^x segue publicando e^(2x)");
  check(refine(add({exp(X()), exp(y)}), assumptions({})) == add({exp(X()), exp(y)}),
        "SHC-087/DEC-58-B: ADD-no-topo intocado (fora da regra de produto)");
}

// --- Grupo EQU-001: colapso de SINAIS das piragóricas ao quadrado --------------------------
// Origem: regressão EQU-001/EQU-HYP, auditoria soundness (docs/audit/failures.jsonl @47e1016): a
// ramificação circular devolvia 1 para TODAS as combinações de sinal e o `return doubled`
// hiperbólico caía errado em (−,+) e (−,−). Regras corretas nos 4 sinais; FAMÍLIA DE PERMUTAÇÃO:
// cada identidade é provada nas DUAS ordens de operandos (assimetria era parte do defeito).
struct Equ001Atoms {
  Expression s2 = pow(sin(X()), number(2));
  Expression c2 = pow(cos(X()), number(2));
  Expression ch2 = pow(cosh(X()), number(2));
  Expression sh2 = pow(sinh(X()), number(2));
  Expression ns2 = mul({number(-1), s2});
  Expression nc2 = mul({number(-1), c2});
  Expression nch2 = mul({number(-1), ch2});
  Expression nsh2 = mul({number(-1), sh2});
};

void test_equ001_colapso_circular() {
  group("equ001_colapso_circular");
  const Equ001Atoms a;
  const Expression cos2x = make_fn(FnKind::Cos, {mul({number(2), X()})});
  const auto negated = [](const Expression& e) { return mul({number(-1), e}); };
  // POSITIVOS nas duas ordens de operandos (família de permutação):
  check(equivalent(add({a.s2, a.c2}), number(1)) && equivalent(add({a.c2, a.s2}), number(1)),
        "EQU-001: sen²+cos²≡1 nas duas ordens");
  check(equivalent(add({a.ns2, a.nc2}), number(-1)) &&
            equivalent(add({a.nc2, a.ns2}), number(-1)),
        "EQU-001: −sen²−cos²≡−1 nas duas ordens");
  check(equivalent(add({a.s2, a.nc2}), negated(cos2x)) &&
            equivalent(add({a.nc2, a.s2}), negated(cos2x)),
        "EQU-001: sen²−cos²≡−cos(2t) nas duas ordens");
  check(equivalent(add({a.ns2, a.c2}), cos2x) && equivalent(add({a.c2, a.ns2}), cos2x),
        "EQU-001: −sen²+cos²≡+cos(2t) nas duas ordens");
  // ADVERSARIAIS: nenhuma combinação mista pode reclamar 1 (bug EQU-001 original).
  check(!equivalent(add({a.s2, a.nc2}), number(1)), "ADVERSARIAL: sen²−cos²≢1 (bug EQU-001)");
  check(!equivalent(add({a.ns2, a.c2}), number(1)), "ADVERSARIAL: −sen²+cos²≢1 (bug EQU-001)");
  check(!equivalent(add({a.ns2, a.nc2}), number(1)), "ADVERSARIAL: −sen²−cos²≢1 (bug EQU-001)");
}

void test_equ001_colapso_hyperbolicas() {
  group("equ001_colapso_hiperbolicas");
  const Equ001Atoms a;
  const Expression cosh2x = make_fn(FnKind::Cosh, {mul({number(2), X()})});
  const auto negated = [](const Expression& e) { return mul({number(-1), e}); };
  check(equivalent(add({a.ch2, a.sh2}), cosh2x) && equivalent(add({a.sh2, a.ch2}), cosh2x),
        "EQU-HYP: cosh²+sinh²≡cosh(2t) nas duas ordens");
  check(equivalent(add({a.nch2, a.nsh2}), negated(cosh2x)) &&
            equivalent(add({a.nsh2, a.nch2}), negated(cosh2x)),
        "EQU-HYP: −cosh²−sinh²≡−cosh(2t) nas duas ordens");
  check(equivalent(add({a.ch2, a.nsh2}), number(1)) && equivalent(add({a.nsh2, a.ch2}), number(1)),
        "EQU-HYP: cosh²−sinh²≡1 nas duas ordens");
  check(equivalent(add({a.nch2, a.sh2}), number(-1)) &&
            equivalent(add({a.sh2, a.nch2}), number(-1)),
        "EQU-HYP: −cosh²+sinh²≡−1 nas duas ordens");
  check(!equivalent(add({a.nch2, a.sh2}), number(1)), "ADVERSARIAL: −cosh²+sinh²≢1 (bug EQU-HYP)");
  check(!equivalent(add({a.nch2, a.nsh2}), number(1)), "ADVERSARIAL: −cosh²−sinh²≢1 (bug EQU-HYP)");
}

void test_equ001_colapso_numerico() {
  group("equ001_colapso_numerico");
  const Equ001Atoms a;
  for (const double point : safe_points()) {
    check_numeric(neval(add({a.s2, a.nc2}), point), -std::pow(std::cos(point), 2) +
                   std::pow(std::sin(point), 2), "sen²−cos² confere com o host");
    check_numeric(neval(add({a.ns2, a.c2}), point), std::pow(std::cos(point), 2) -
                   std::pow(std::sin(point), 2), "−sen²+cos² confere com o host");
    check_numeric(neval(add({a.ns2, a.nc2}), point), -1.0, "−sen²−cos² confere com o host");
    check_numeric(neval(add({a.ch2, a.sh2}), point), std::cosh(2.0 * point),
                  "cosh²+sinh² confere com o host");
    check_numeric(neval(add({a.nch2, a.nsh2}), point), -std::cosh(2.0 * point),
                  "−cosh²−sinh² confere com o host");
    check_numeric(neval(add({a.nch2, a.sh2}), point), -1.0, "−cosh²+sinh² confere com o host");
  }
}

}  // namespace

static int symmath_suite_algebra_trig_identities() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-trig-identities\n";
  run([]() {
    test_fabricas_publicas();
    test_fabricas_vs_host();
  });
  run(test_valores_especiais);
  run(test_identidades_pitagoricas_e_hiperbolicas);
  run(test_pitagorica_hiperbolica_trg05);
  run(test_identidades_logarithmicas);
  run(test_inversas_trigonometricas);
  run(test_expansao_adicao);
  run(test_reducao_e_conversoes);
  run(test_simplificacao_com_identidades);
  run([]() {
    test_dominio_recusas_simbolicas();
    test_dominio_recusas_host();
  });
  run([]() {
    test_dec06_fabricas_acucar();
    test_dec06_fabricas_host();
  });
  run(test_dec06_pitagorica_reciproca);
  run([]() {
    test_dec04_provas_e_ausencias();
    test_dec04_ausencias_e_adversariais();
  });
  run(test_shc086_arccos_repin_negativos);
  run(test_shc086_arccos_repin_familia);
  run(test_dec04_verificacao_numerica);
  run(test_dec04_convencao_log_potencias);
  run(test_trg03_valores_especiais);
  run(test_equ001_colapso_circular);
  run(test_equ001_colapso_hyperbolicas);
  run(test_equ001_colapso_numerico);
  run([]() {
    test_gap_s_roundtrip_angulos_escalados();
    test_gap_s_conferencia_host();
  });
  run(test_gap_s_recusas_honestas_escalado);
  run(bug_msq_estabilidade_do_shape_que_abortava);
  run(bug_msq_controles_de_regras_irmas);
  run(bug_msq_dec54r1_pino_shape_gatilho_sob_asan_declarado);
  run(shc087_exp_prod_multi_base_funde_sem_busy_loop);
  return report("MÓDULO TRANSCENDENTES OK");
}

SYM_MATH_REGISTER("algebra_trig_identities", "algebra", symmath_suite_algebra_trig_identities)