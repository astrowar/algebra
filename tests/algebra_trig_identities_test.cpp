// Módulo transcendentes (camadas fábricas+identidades+expansões): testes DOURADOS da
// especificação docs/TODO.md §COB-06 nível T com VERIFICAÇÃO DUPLA:
//   (a) asserts simbólicos via equivalent()/igualdade estrutural/check_dump;
//   (b) verificação numérica independente contra std::sin/cos/tanh/... do host (tol 1e-10,
//       padrão da tabela de tolerâncias da spec).
// Origem dos casos: matriz old FORMULA_MANIPULATION_TEST_MATRIX.csv (T01, S02) e níveis
// 04/10 da proposta adaptada. Tolerâncias SEMPRE explícitas (regra 7 das mission_rules).
#include "harness.hpp"

#include <cmath>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

// --- avaliação dupla em double (ilha numérica independente do núcleo simbólico) ----

double rat_double(const Rational& value) {
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

double fn_double(FnKind kind, double value) {
  switch (kind) {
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
    default: return std::nan("");
  }
}

double neval(const Expression& expression, double x, double y = 0.0) {
  const auto args = expression.args();
  switch (expression.type()) {
    case NodeType::Rational: return rat_double(expression.rational_value());
    case NodeType::Symbol:
      if (expression == X()) return x;
      if (expression == Y()) return y;
      return std::nan("");
    case NodeType::Add: {
      double total = 0.0;
      for (const Expression& term : args) total += neval(term, x, y);
      return total;
    }
    case NodeType::Mul: {
      double product = 1.0;
      for (const Expression& factor : args) product *= neval(factor, x, y);
      return product;
    }
    case NodeType::Pow:
      return args.size() == 2 ? std::pow(neval(args[0], x, y), neval(args[1], x, y))
                              : std::nan("");
    case NodeType::Fn:
      return args.size() == 1 ? fn_double(expression.fn_kind(), neval(args[0], x, y))
                              : std::nan("");
    default:
      return std::nan("");
  }
}

constexpr double kTrigTol = tol_decimal;   // tolerância decimal/trig canônica (CONVENTIONS §M2)

void check_numeric(const double obtained, const double expected, const std::string& what) {
  const double error = std::fabs(obtained - expected);
  check(error <= kTrigTol, what + " — erro=" + std::to_string(error));
}

// Pontos racionais seguros para cada família (domínios respeitados).
std::vector<double> safe_points() { return {0.3, -1.1, 2.0}; }

// --- grupo 1: fábricas públicas -------------------------------------------------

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

// --- grupo 2: valores especiais exatos -------------------------------------------

void test_valores_especiais() {
  group("valores_especiais");
  check(equivalent(sin(number(0)), number(0)), "T-level: sin(0)=0");
  check(equivalent(cos(number(0)), number(1)), "T-level: cos(0)=1");
  check(equivalent(tan(number(0)), number(0)), "T-level: tan(0)=0");
  check(equivalent(exp(number(0)), number(1)), "T-level: exp(0)=1");
  check(equivalent(log(number(1)), number(0)), "T-level: log(1)=0");
  check(equivalent(log(constant("e")), number(1)), "T-level: log(e)=1");
  check(equivalent(sinh(number(0)), number(0)), "T-level: sinh(0)=0");
  check(equivalent(cosh(number(0)), number(1)), "T-level: cosh(0)=1");
  check(equivalent(tanh(number(0)), number(0)), "T-level: tanh(0)=0");
  check(equivalent(arctan(number(0)), number(0)), "T-level: arctan(0)=0");
  check(equivalent(arcsin(number(0)), number(0)), "T-level: arcsin(0)=0");
  check(!equivalent(arccos(number(0)), number(0)), "arccos(0) não vale 0 (é pi/2: gap documentado)");
}

// --- grupo 3: identidades provadas por equivalent() ------------------------------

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
  // Adversariais: ausência de prova é a resposta honesta.
  check(!equivalent(tan(X()), sin(X())), "ADVERSARIAL: tan≠sin");
  check(!equivalent(sinh(X()), cosh(X())), "ADVERSARIAL: sinh≠cosh");
  check(!equivalent(tanh(X()), tan(X())), "ADVERSARIAL: tanh≠tan");
  check(!equivalent(add({s2, c2}), number(2)), "ADVERSARIAL: sen²+cos²≠2");
}

// --- grupo 3b: TRG-05 / U5 — piragórica hiperbólica cosh²→1+sinh² ------------------
// Origem: docs/archive/notes_unit5_design.md:18 (FALTA registrada) + forma fechada de
// ∫cosh²dx da família G&R 2.414 (primitiva conferida à mão por diferenciação).
void test_pitagorica_hiperbolica_trg05() {
  group("trg05_pitagorica_hyperbolica");
  const Expression ch2 = pow(cosh(X()), number(2));
  const Expression sh2 = pow(sinh(X()), number(2));
  check(equivalent(ch2, add({number(1), sh2})), "cosh²x = 1 + senh²x (TRG-05/U5)");
  check(equivalent(pow(cosh(add({X(), Y()})), number(2)),
                   add({number(1), pow(sinh(add({X(), Y()})), number(2))})),
        "cosh² vale para argumento composto x+y (universalidade em t)");
  const Expression primitiva =
      mul({rational(1, 2), add({X(), mul({sinh(X()), cosh(X())})})});
  check(equivalent(expand(differentiate(primitiva, X())), ch2),
        "d/dx[(x + sinh x·cosh x)/2] ≡ cosh²x (forma fechada de G&R 2.414)");
  for (const double point : safe_points()) {
    check_numeric(neval(add({number(1), sh2}), point), std::pow(std::cosh(point), 2),
                  "1+senh²=cosh² confere com o host");
  }
  // Adversarial: a piragórica só dispara em base Fn Cos/Cosh com expoente LITERAL 2.
  check(!equivalent(sh2, add({number(1), pow(cosh(X()), number(2))})),
        "ADVERSARIAL: a regra NÃO dispara em sinh² (senh² ≠ 1+cosh²)");
  check(refine(pow(cos(X()), number(3)), assumptions({})) == pow(cos(X()), number(3)),
        "ADVERSARIAL: expoente ímpar cos³ permanece fiel (não dispara)");
  check(!equivalent(pow(cosh(X()), X()), add({number(1), pow(sinh(X()), X())})),
        "ADVERSARIAL: expoente não-literal não dispara a piragórica");
}

void test_identidades_logarithmicas() {
  group("identidades_log");
  Assumptions positive_x{positive(X())};
  Assumptions real_x{real(X())};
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

void test_inversas_trigonometricas() {
  group("inversas_trig");
  check(equivalent(tan(arctan(X())), X()), "tan(arctan x)=x incondicional");
  Assumptions bounded{greater(X(), number(-1)), less(X(), number(1))};
  check(equivalent(sin(arcsin(X())), X(), bounded), "sin(arcsin x)=x sob −1<x<1 declarado");
  check(!equivalent(sin(arcsin(X())), X()), "sem bounds a composição NÃO dispara");
  check(equivalent(cos(arccos(X())), X(), bounded), "cos(arccos x)=x sob −1<x<1 declarado");
  // Composição função∘inversa é insegura (ramos): permanece não-provada.
  check(!equivalent(arcsin(sin(X())), X()), "arcsin(sin x)=x exige escolha de ramo (gap)");
}

// --- grupo 4: expansões reais -----------------------------------------------------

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
  group("expansoes");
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
  // Conversão exponencial: definição hiperbólica valida NUMERICAMENTE contra o host.
  for (const double point : safe_points()) {
    check_numeric(neval(trig_to_exp(sinh(X())), point), std::sinh(point),
                  "trig_to_exp(sinh) confere com o host");
    check_numeric(neval(trig_to_exp(cosh(X())), point), std::cosh(point),
                  "trig_to_exp(cosh) confere com o host");
  }
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()), "roundtrip Euler sin fechado");
  check(exp_to_trig(trig_to_exp(cosh(X()))) == cosh(X()), "roundtrip hiperbólico cosh fechado");
}

// --- grupo 5: integração com simplify/refine --------------------------------------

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
  Assumptions positive_x{positive(X())};
  const Expression refined_log = refine(log(mul({number(2), X()})), positive_x);
  check(!refined_log.is_null(), "refine sob positive devolve forma não-nula para log(2x)");
  check(equivalent(refine(log(mul({number(2), X()})), positive_x),
                   add({log(number(2)), log(X())}), positive_x),
        "resultado do refine continua equivalente sob as hypotheses");
}

// --- grupo 6: domínio e recusas honestas ------------------------------------------

void test_dominio_e_recusas() {
  group("dominio_recusas");
  EXPECT_REJECT(rational(1, 0), "denominador zero é recusado na fábrica (A016)");
  // Conversão para os imaginários exige Complex completo: sqrt(-1) NÃO vira i aqui.
  check(!equivalent(sqrt(number(-1)), constant("i")),
        "sqrt(-1)=i fora do alcance (Complex incompleto — gap documentado)");
  check(!equivalent(add({sin(X()), number(1)}), add({cos(X()), number(1)})),
        "ADVERSARIAL: somas distintas permanecem distintas");
  // Numeric aproximado fica FORA do normalizador racional (ilha opt-in D29).
  const Expression approx = approximate(Numeric(0.5));
  check(!equivalent(approx, rational(1, 2)), "aproximado não entra na prova exata (D29)");
  for (const double point : safe_points()) {
    check_numeric(neval(add({pow(sin(X()), number(2)), pow(cos(X()), number(2))}), point), 1.0,
                  "sen²+cos²=1 confere com o host");
    check_numeric(neval(tan(X()), point),
                  std::sin(point) / std::cos(point), "tan=sin/cos confere com o host");
    check_numeric(neval(add({pow(cosh(X()), number(2)), number(-1) * pow(sinh(X()), number(2))}),
                       point),
                  1.0, "cosh²−sinh²=1 confere com o host");
  }
  for (const double point : {0.3, 1.7}) {   // domínio do log: x > 0
    check_numeric(neval(log(mul({number(2), X()})), point),
                  std::log(2.0 * point), "log(2x) confere com o host no domínio positivo");
    check_numeric(neval(add({log(number(2)), log(X())}), point),
                  std::log(2.0) + std::log(point), "log a + log b confere com o host");
  }
}

// --- grupo 7: DEC-06=B — recíprocos trig/hiperbólicos como AÇÚCAR estrutural ----------------
// Fábricas sec/csc/sech/csch sobre pow(fn,−1): SEM enumerador novo em FnKind. Asserts
// estruturais EXATOS (açúcar ≡ pow por construção), impressão estável pinada e conferência
// numérica independente contra o host (tol 1e-10, mission_rules §7).
void test_dec06_fabricas_acucar() {
  group("dec06_fabricas_acucar");
  check(sec(X()) == pow(cos(X()), number(-1)), "SEC: sec(x) ≡ pow(cos x,−1) pela própria construção");
  check(csc(X()) == pow(sin(X()), number(-1)), "CSC: csc(x) ≡ pow(sin x,−1)");
  check(sech(Y()) == pow(cosh(Y()), number(-1)), "SECH: sech(y) ≡ pow(cosh y,−1)");
  check(csch(Y()) == pow(sinh(Y()), number(-1)), "CSCH: csch(y) ≡ pow(sinh y,−1)");
  // Açúcar ESTRUTURAL: o nó é Pow com base Fn — NÃO há kind dedicado (matching por kind não
  // distingue sec de qualquer pow(cos,−1) estruturalmente igual; gap aceito por DEC-06=B).
  check(sec(X()).type() == NodeType::Pow && sec(X()).fn_kind() == FnKind::None,
        "DEC-06: sec(x) é nó Pow sem FnKind dedicado (não há kind Sec na AST)");
  // Impressão estável e SEM sugar de formato: "sec" não existe no catálogo, logo o parser
  // round-trip permanece honesto (gap opcional de sugar impresso registrado no header).
  check_dump(sec(X()), "pow(cos(x),-1)", "impressão canônica de sec(x)");
  check_dump(csch(Y()), "pow(sinh(y),-1)", "impressão canônica de csch(y)");
  // O CATÁLOGO não mudou: nomes desconhecidos seguem caindo em FnKind::None.
  check(fn_kind_of("sec") == FnKind::None && fn_kind_of("csch") == FnKind::None,
        "DEC-06: sec/csch NÃO são nomes de núcleo (enum intocado)");
  bool catalog_polluted = false;
  for (const std::string_view name : catalog_fn_names())
    catalog_polluted = catalog_polluted || name == "sec" || name == "csc" ||
                       name == "sech" || name == "csch";
  check(!catalog_polluted, "catálogo fn continua sin..sign (recíprocos não entraram)");
  // Verificação numérica INDEPENDENTE contra o host nos pontos racionais seguros (sem polos:
  // cos/sin/sinh não anulam nesses pontos).
  for (const double point : safe_points()) {
    check_numeric(neval(sec(X()), point), 1.0 / std::cos(point), "sec bate com 1/cos do host");
    check_numeric(neval(csc(X()), point), 1.0 / std::sin(point), "csc bate com 1/sen do host");
    check_numeric(neval(sech(X()), point), 1.0 / std::cosh(point), "sech bate com 1/cosh do host");
    check_numeric(neval(csch(X()), point), 1.0 / std::sinh(point), "csch bate com 1/senh do host");
  }
}

// Piragórica extendida a formas COM RECÍPROCO: tanh² = 1 − cosh^{−2} (= 1 − sech²), derivada
// da identidade hiperbólica já presente (cosh²−sinh²=1) dividida por cosh². Sem resposta
// pré-programada: a prova sai do motor de identidades via equivalent().
void test_dec06_pitagorica_com_reciproco() {
  group("dec06_pitagorica_reciproca");
  const Expression t2 = pow(tanh(X()), number(2));
  const Expression s2 = pow(sech(X()), number(2));
  check(equivalent(t2, add({number(1), mul({number(-1), s2})})),
        "DEC-06: tanh²x = 1 − sech²x (piragórica hiperbólica ÷ cosh²)");
  check(equivalent(add({s2, t2}), number(1)),
        "DEC-06: sech²x + tanh²x = 1 (forma colapsada da mesma relação)");
  // Adversariais: sinal trocado NÃO prova; a identidade CIRCULAR com recíproco
  // tan² = sec² − 1 segue FORA deste lote (não há regra circular sobre pow(cos,−2)):
  // ausência honesta, gap registrado.
  check(!equivalent(t2, add({number(1), s2})), "ADVERSARIAL: tanh² ≠ 1 + sech²");
  check(!equivalent(pow(tan(X()), number(2)), add({s2, number(-1)})),
        "GAP DEC-06: tan² = sec² − 1 não provado (piragórica circular c/ recíproco fora do lote)");
  // Convenção de domínio já existente no repo: o cancelamento x·x⁻¹≡1 vale sob a política
  // racional-exata (polos excetuados — mesma política que a recíproca distribuída da U7b);
  // sec·cos=1 herda essa convenção e fica PINADA aqui como comportamento documentado.
  check(equivalent(mul({sec(X()), cos(X())}), number(1)),
        "POLOS: sec(x)·cos(x)=1 sob convenção de polos-excerados (x·x⁻¹≡1 da U7b)");
  // Ramos/raízes fora do escopo do açúcares: sqrt(4)=2 permanece NÃO provado (ausência).
  check(!equivalent(sqrt(number(4)), number(2)),
        "GAP: sqrt(4)=2 não dobra (ramos/raízes fora do escopo — ausência honesta)");
  for (const double point : safe_points()) {
    check_numeric(neval(t2, point), std::pow(std::tanh(point), 2), "tanh² confere com o host");
    check_numeric(neval(s2, point), std::pow(1.0 / std::cosh(point), 2), "sech² confere com o host");
  }
}

// --- grupo 8: DEC-04=B — composições função∘inversa no RAMO PRINCIPAL (TRG-02) ----------
// Origem: C:/dev/algebra_old/INVERSE_TRIG_VALIDATION.md §3/§24 (reverse compositions exigem
// interval restrictions; "should not automatically simplify without sufficient assumptions").
// Dupla verificação por identidade: (i) prova sob hypotheses Greater/Less explícitas e
// AUSÊNCIA sem elas; (ii) conferência numérica independente nos host libs (std::asin/sin/...,
// tol 1e-10) DENTRO do intervalo e fora dele (a identidade deve quebrar — ausência também).
// Intervalos principais ABERTOS (endpoints fora: API sem desigualdade não-estrita — gap).
Assumptions asin_tan_interval() {
  const Expression half_pi = mul({rational(1, 2), constant("pi")});
  return Assumptions{greater(X(), number(-1) * half_pi), less(X(), half_pi)};
}

// [repin SHC-086/DEC-58] hi era mul({number(2), "pi"}) enquanto o consumidor descreve "sob
// 0<x<π": o argumento mentia sobre si mesmo, e o guarda exigia hi==2π estruturalmente (logo
// toda publicação era insound). Agora helper e descrição dizem a mesma coisa.
Assumptions acos_interval() {
  return Assumptions{greater(X(), number(0)), less(X(), constant("pi"))};
}

// Prova sob hypotheses explícitas + AUSÊNCIA sempre sem hypothesis + adversariais de
// intervalo errado / par trocado (regra D3: ausência ≠ palpite).
void test_dec04_provas_e_ausencias() {
  group("dec04_ramos_principais");
  const Assumptions asin_tan{asin_tan_interval()};
  const Assumptions acos{acos_interval()};
  // (i-a) PROVA sob hypotheses explícitas.
  check(equivalent(arcsin(sin(X())), X(), asin_tan),
        "arcsin(sin x)=x sob −π/2<x<π/2 declarado (TRG-02 via DEC-04=B)");
  check(refine(arcsin(sin(X())), asin_tan) == X(),
        "refine aplica arcsin(sin x)=x sob o intervalo principal");
  check(equivalent(arctan(tan(X())), X(), asin_tan),
        "arctan(tan x)=x sob −π/2<x<π/2 (polos excluídos pelo intervalo aberto)");
  check(equivalent(arccos(cos(X())), X(), acos),
        "arccos(cos x)=x sob 0<x<π (repin DEC-58: o intervalo agora é o que a descrição sempre disse)");
  // (i-b) AUSÊNCIA sempre sem hypothesis — nunca palpite.
  check(!equivalent(arcsin(sin(X())), X()), "ADVERSARIAL: arcsin(sin x) sem hypothesis fica ausente");
  check(!equivalent(arctan(tan(X())), X()), "ADVERSARIAL: arctan(tan x) sem hypothesis fica ausente");
  check(!equivalent(arccos(cos(X())), X()), "ADVERSARIAL: arccos(cos x) sem hypothesis fica ausente");
  // (i-c) Adversariais: intervalo ERRADO, par TROCADO e composição sem regra de ramo recusam.
  const Assumptions outside_main{greater(X(), number(2)), less(X(), number(3))};
  check(!equivalent(arcsin(sin(X())), X(), outside_main),
        "ADVERSARIAL: x∈(2,3) FORA do ramo principal permanece ausente");
  check(!equivalent(arccos(cos(X())), X(), asin_tan),
        "ADVERSARIAL: arccos exige (0,π); dar (−π/2,π/2) NÃO dispara");
  check(!equivalent(arcsin(cos(X())), X(), asin_tan),
        "ADVERSARIAL: arcsin∘cos não tem regra de ramo (par trocado)");
  check(!equivalent(arctan(sin(X())), X(), asin_tan),
        "ADVERSARIAL: arctan∘sin par trocado permanece ausente");
  // Endpoints ±π/2 e 0/π ficam FORA (intervalo aberto sound; <= exigiria desigualdade nova).
  check(!equivalent(arcsin(sin(X())), X(),
                    assumptions({greater(X(), number(-1) * mul({rational(1, 2), constant("pi")}))})),
        "GAP: só lower bound não basta (intervalo fechado exigiria <= na API)");
}

// [SHC-086 · repin-R2-integral DEC-58] Negativos discriminantes: o refutado-exato-do-laudo
// vira AUSÊNCIA-TIPADA sob o MESMO par de hypotheses (0,2π) que antes publicava-e-provava TRUE.
// Borda x=π: a identidade VALE na borda ([exact]: arccos(cos π)=π), mas a API só tem desigualdade
// estrita => permanece fora, consistente com as irmãs arcsin/arctan (gap declarado na regra-fonte).
void test_shc086_arccos_repin_negativos() {
  group("dec04_arccos_repin_negativos");
  const Expression t3 = mul({rational(3, 2), constant("pi")});
  const Expression t5 = mul({rational(5, 4), constant("pi")});
  const Expression two_pi = mul({number(2), constant("pi")});
  const Assumptions under_two_pi_t3{greater(t3, number(0)), less(t3, two_pi)};
  check(!equivalent(arccos(cos(t3)), t3, under_two_pi_t3),
        "[SHC-086/DEC-58] arccos(cos(3π/2))=3π/2 vira AUSÊNCIA-TIPADA sob (0,2π) — o laudo mediu "
        "TRUE aqui; refutado [exact]: cos(3π/2)=0 ⇒ arccos(0)=π/2 ≠ 3π/2 (coef. 3/2≠1/2 em Q)");
  check(!equivalent(arccos(cos(t5)), t5,
                    assumptions({greater(t5, number(0)), less(t5, two_pi)})),
        "[SHC-086/DEC-58] arccos(cos(5π/4))=5π/4 também ausente — [numeric-evidence tol 1e-12: "
        "cos(5π/4)=-√2/2 ⇒ arccos=3π/4≠5π/4]");
  const double pi_c = 3.14159265358979323846;   // constante do host, independente do motor (M1)
  check(std::fabs(std::acos(std::cos(3.0 * pi_c / 2.0)) - pi_c / 2.0) < kTrigTol,
        "[numeric-evidence tol kTrigTol=1e-10] host confirma arccos(cos(3π/2))=π/2, não 3π/2");
  check(std::fabs(std::acos(std::cos(5.0 * pi_c / 4.0)) - 3.0 * pi_c / 4.0) < kTrigTol,
        "[numeric-evidence tol kTrigTol=1e-10] host confirma arccos(cos(5π/4))=3π/4, não 5π/4");
  check(std::fabs(std::acos(std::cos(pi_c)) - pi_c) < kTrigTol,
        "borda x=π: identidade VALE ([numeric-evidence] host) — ausência vem da API sem ≤, não da "
        "matemática (fronteira DEC-58: aberta-consistente-com-as-irmãs arcsin/arctan)");
  check(!equivalent(arccos(cos(X())), X(), assumptions({greater(X(), number(0))})),
        "GAP borda-aberta: só lower bound não basta — símbolo sob (0,+∞) fica ausente (espelho :411)");
}

// [SHC-086/DEC-58] Família AFIRMATIVA preservada pós-flip + wrappers triviais + arg não-linear:
// a regra cobre a família (ângulo genérico em (0,π)), não só a instância-testada x.
void test_shc086_arccos_familia_afirmativa() {
  group("dec04_arccos_repin_familia");
  const Assumptions inside_pi{greater(X(), number(0)), less(X(), constant("pi"))};
  check(!equivalent(arccos(cos(add({X(), number(0)}))), X(), inside_pi),
        "[SHC-086/DEC-58] wrapper trivial add(x,0): a regrastructural casa com o ângulo ESCRITO; "
        "sem normalização prévia ⇒ AUSÊNCIA honesta (medido: não publica ≠ valor errado)");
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

// Verificação NUMÉRICA independente nos host libs (std::asin/sin/..., tol 1e-10): dentro dos
// intervalos a identidade confere; FORA dela o host confirma que quebra (ausência é factual).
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

// Núcleo numérico do grupo dec04 (asserts字字-preservados pelo repin DEC-40; extraído apenas
// para caber no teto de 30 linhas do corpo — regra dura das mission_rules / CONVENTIONS §4).
void dec04_host_confere() {
  for (const double point : {0.3, 1.7}) {
    check_numeric(std::pow(std::exp(point), 0.5), std::exp(0.5 * point),
                  "(e^x)^(1/2)=e^(x/2) confere com o host");
    check_numeric(std::log(std::pow(point, 0.5)), 0.5 * std::log(point),
                  "log(x^(1/2))=(1/2)·log x confere com o host em x>0");
  }
}

// Convenção ÚNICA de ramo principal estendida (coerência DEC-04 item 3): as regras condicionais
// de log/potências já pressupõem o ramo principal (corte em (−∞,0], guards real/positive);
// aqui ficam PINADAS com goldens + dupla verificação, sem machinery novo.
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
  // [RepIN DEC-40 · BUG-SHC-037] Este pin amarrava o colapso INCONDICIONAL "(e^t)^r→e^{rt}" com
  // "domínio real" só em comentário. Prova exata: Log(e^t)=t−2πik ⇒ z=3πi dá e^{3πi}=−1, correto
  // (−1)^{1/2}=i; o colapso publicava e^{3πi/2}=−i (troca de sinal; Im(t)∈(π,3π] tem LHS=−RHS).
  // r NÃO-inteiro agora exige real(t); sem declaração ⇒ AUSÊNCIA honesta (refiner não tem canal
  // FailureKind: guardar = recusar). Refinação afiada modular k·r∈ℤ registrada como GAP-R.
  const Assumptions real_x{real(X())};
  check(equivalent(pow(exp(X()), rational(1, 2)), exp(mul({rational(1, 2), X()})), real_x),
        "CONVENÇÃO (repin DEC-40): (e^x)^(1/2)=e^(x/2) sob real(x), expoente fracionário");
  check(!equivalent(pow(exp(X()), rational(1, 2)), exp(mul({rational(1, 2), X()}))),
        "ADVERSARIAL DE AUSÊNCIA (pin TRANSITÓRIO do evento sucessor DEC-40): (e^x)^(1/2) sem "
        "real(x) fica ausente — espelho literal do negativo log∘exp acima (CPL-02/GAP-R)");
  check(equivalent(pow(exp(X()), number(2)), exp(mul({number(2), X()}))),
        "DEC-40: expoente INTEIRO segue ungated — fold (e^z)²=e^{2z} preservado sem hypothesis");
  dec04_host_confere();   // duplo-check numérico do host (pins preservados, ver helper acima)
  check(!equivalent(sqrt(pow(X(), number(2))), X()),
        "ADVERSARIAL: sqrt(x²)=x SEM hypothesis fica ausente (o certo seria |x|)");
  check(equivalent(sqrt(pow(X(), number(2))), X(), positive_x),
        "sob positive(x) sqrt(x²)=x fecha (mesma política dos guards positive das regras log)");
}

// --- grupo EQU-001: colapso de SINAIS das piragóricas ao quadrado -----------------------
// Origem: regressão EQU-001/EQU-HYP, auditoria soundness (docs/audit/soundness_report.md +
// docs/audit/failures.jsonl @47e1016): a ramificação circular de collapse_hit devolvia 1 para
// TODAS as combinações de sinal (linhas 705-706 inalcançáveis) e o `return doubled` hiperbólico
// caía errado em (−,+) e (−,−). Regras corretas nos 4 sinais:
//   circular:   +sin²+cos²=1 ; −sin²−cos²=−1 ; +sin²−cos²=−cos(2t) ; −sin²+cos²=+cos(2t)
//   hiperbólica:+cosh²+sinh²=cosh(2t) ; −cosh²−sinh²=−cosh(2t) ; cosh²−sinh²=1 ; −cosh²+sinh²=−1
// FAMÍLIA DE PERMUTAÇÃO: cada identidade é provada nas DUAS ordens de operandos (o par canônico
// nunca deve mudar o resultado do colapso — assimetria era parte do defeito).
// Famílias auxiliares compartilhadas pelos três grupos EQU-001 (construção repetida entre
// positivos/adversariais/numéricos ficaria >30 linhas por função — regra dura das mission_rules).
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

// --- grupo TRG-03: aritmética de constantes opacas π — valores especiais -------------------
// Contrato: docs/solver_engine_prep_f2.md §2 (TRG-03 = PRIMEIRO sub-lote da F2, decisão do
// usuário). Tabela ESTRUTURAL para ângulo = k·(π/2), k∈ℚ sobre o átomo OPACO pi() — matching
// contra os terminais canônicos (padrão DEC-04=B, inverse_composition_rule). Polos
// (tan em ímpares de π/2) e k fora da tabela = AUSÊNCIA HONESTA (nunca palpite). Goldens
// STRUCTURAIS via equivalent(): nunca decimais (DES-11 pendente: n_value RECUSA amostrar π).
void trg03_positivos() {
  const Expression pi_c = constant("pi");
  const Expression half_pi = mul({rational(1, 2), pi_c});
  // POSITIVOS: a tabela fecha em múltiplos racionais de π com valor racional.
  check(equivalent(sin(half_pi), number(1)), "TRG-03, missao_solver_engine F2: sin(pi/2)=1");
  check(equivalent(sin(mul({rational(-1, 2), pi_c})), number(-1)),
        "TRG-03, missao_solver_engine F2: sin(-pi/2)=-1");
  check(equivalent(cos(pi_c), number(-1)), "TRG-03, missao_solver_engine F2: cos(pi)=-1");
  check(equivalent(cos(half_pi), number(0)), "TRG-03, missao_solver_engine F2: cos(pi/2)=0");
  check(equivalent(tan(mul({rational(1, 4), pi_c})), number(1)),
        "TRG-03, missao_solver_engine F2: tan(pi/4)=1");
  check(equivalent(cos(number(0)), number(1)), "TRG-03, missao_solver_engine F2: cos(0)=1");
  check(equivalent(sin(pi_c), number(0)), "TRG-03, missao_solver_engine F2: sin(pi)=0");
  check(equivalent(tan(number(0)), number(0)), "TRG-03, missao_solver_engine F2: tan(0)=0");
  check(equivalent(tan(mul({rational(-1, 4), pi_c})), number(-1)),
        "TRG-03, missao_solver_engine F2: tan(-pi/4)=-1");
}

void trg03_periodo_e_forma_expandida() {
  const Expression pi_c = constant("pi");
  const Expression half_pi = mul({rational(1, 2), pi_c});
  // Extensão trivialmente sound por aritmética modular de k (períodos 2π sen/cos, π tan):
  check(equivalent(sin(mul({rational(5, 2), pi_c})), number(1)),
        "TRG-03, missao_solver_engine F2: sin(5pi/2)=1 (k módulo período)");
  check(equivalent(cos(mul({rational(3, 2), pi_c})), number(0)),
        "TRG-03, missao_solver_engine F2: cos(3pi/2)=0 (k módulo período)");
  // Forma expandida: somas de termos π-puros. Top-level o canon polinomial JÁ colapsa
  // (fold_operates em trig_id_equal); aqui se pinada a cobertura da forma DENTRO de Fn.
  check(equivalent(add({half_pi, half_pi}), pi_c),
        "TRG-03, missao_solver_engine F2: pi/2+pi/2=pi (canon top-level já colapsa — regressão)");
  check(equivalent(sin(add({half_pi, half_pi})), number(0)),
        "TRG-03, missao_solver_engine F2: sin(pi/2+pi/2)=sin(pi)=0 (forma expandida)");
}

void trg03_negativos_ausencia_honesta() {
  const Expression pi_c = constant("pi");
  // NEGATIVOS obrigatórios: ausência > palpite. Cada pin compara com o valor MATEMATICAMENTE
  // verdadeiro que fica FORA da tabela inicial — prova que ele NÃO dobra (precedente casa:
  // golden "GAP sqrt(4)=2 não dobra" em test_dec06_pitagorica_com_reciproco).
  check(!equivalent(sin(mul({rational(1, 3), pi_c})), mul({sqrt(number(3)), rational(1, 2)})),
        "TRG-03 negativo, missao_solver_engine F2: sin(pi/3) NÃO colapsa (√3/2 fora da tabela)"
  );
  check(!equivalent(tan(mul({rational(1, 2), pi_c})), number(1)) &&
            !equivalent(tan(mul({rational(1, 2), pi_c})), number(0)),
        "TRG-03 negativo, missao_solver_engine F2: tan(pi/2) PERMANECE ausente (polo honesto)"
  );
  check(!equivalent(sin(mul({rational(1, 5), pi_c})),
                    mul({rational(1, 4),
                         sqrt(add({number(10), mul({number(-1), sqrt(number(5))})}))})),
        "TRG-03 negativo, missao_solver_engine F2: sin(pi/5) não colapsa (√(10−2√5)/4 real,"
        " permanência honesta como átomo)");
}

void test_trg03_valores_especiais() {
  group("trg03_valores_especiais");
  trg03_positivos();
  trg03_periodo_e_forma_expandida();
  trg03_negativos_ausencia_honesta();
}

// --- grupo gap_s: round-trips de ângulos CIRCULARES escalados (SHC-GAP-S) -----------------
// Esperado derivado À MÃO pela identidade de Euler, incondicional em ℂ para k inteiro literal:
//   (e^{iku} − e^{−iku})/(2i) ≡ sin(k·u)  ·  (e^{iku} + e^{−iku})/2 ≡ cos(k·u)
// Sem hipótese de ramo/periodicidade — é exatamente a definição de sen/cos. Verificação dupla
// no padrão do TU: igualdade estrutural (contrato de FORMA, D4) + conferência numérica contra
// std::sin/std::cos do host (M1/M2 — esperado INDEPENDENTE do motor).

void test_gap_s_roundtrip_angulos_escalados() {
  group("gap_s_roundtrip_angulos_escalados");
  const Expression angulo2 = mul({number(2), X()});
  check(exp_to_trig(trig_to_exp(sin(angulo2))) == sin(angulo2),
        "SHC-GAP-S: roundtrip sen(2x) fecha — k inteiro viaja no ângulo (Euler incondicional)");
  check(exp_to_trig(trig_to_exp(cos(mul({number(3), X()})))) == cos(mul({number(3), X()})),
        "SHC-GAP-S: roundtrip cos(3x) fecha");
  check(exp_to_trig(trig_to_exp(sin(Y()))) == sin(Y()),
        "SHC-GAP-S: borda k=1 com variável renomeada permanece byte-fiel ao roundtrip pré-fix");
  check(exp_to_trig(trig_to_exp(sin(mul({number(-2), X()})))) == sin(mul({number(-2), X()})),
        "SHC-GAP-S: escala negativa sen(-2x) fecha — sinal do k viaja estruturalmente");
  const Expression composto = mul({number(2), add({number(1), Y()})});
  check(exp_to_trig(trig_to_exp(sin(composto))) == sin(composto),
        "SHC-GAP-S: ângulo composto sen(2·(y+1)) fecha (escalar×Add preservado)");
  // Controles discriminantes intra-família: hiperbólicos que já funcionavam NÃO podem regredir.
  check(exp_to_trig(trig_to_exp(cosh(mul({number(2), X()})))) == cosh(mul({number(2), X()})),
        "controle: cosh(2x) continua aceito pós-fix (hiperbólicos intocados)");
  check(exp_to_trig(trig_to_exp(sinh(mul({number(3), Y()})))) == sinh(mul({number(3), Y()})),
        "controle: sinh(3y) continua aceito pós-fix");
  // Conferência numérica independente [numeric-evidence]: roundtrip avaliado vs std::sin/cos host.
  for (const double point : safe_points()) {
    check_numeric(neval(exp_to_trig(trig_to_exp(sin(angulo2))), point),
                  std::sin(2.0 * point), "sen(2x) roundtrip confere com o host");
    check_numeric(neval(exp_to_trig(trig_to_exp(cos(mul({number(3), X()})))), point),
                  std::cos(3.0 * point), "cos(3x) roundtrip confere com o host");
    check_numeric(neval(exp_to_trig(trig_to_exp(sin(mul({number(-2), X()})))), point),
                  std::sin(-2.0 * point), "sen(-2x) roundtrip confere com o host (sinal)");
  }
}

void test_gap_s_recusas_honestas_escalado() {
  group("gap_s_recusas_honestas_escalado");
  // Recusa é AFIRMAÇÃO (M3): forma exp produzida por trig_to_exp preservada EXATA.
  // Átomo livre NÃO é escala racional: strip não raspa nada (k fica estrutural 1) e a identidade
  // de Euler vale para TODO expoente complexo — roundtrip fecha como sin(a·x), idêntico ao PRE-fix
  // (linha [irma]/[ALVO] simbólica do corpus de drift é byte-a-byte igual nas duas libs).
  const Expression simbolica = trig_to_exp(sin(mul({symbol("a"), X()})));
  check(exp_to_trig(simbolica) == sin(mul({symbol("a"), X()})),
        "SHC-GAP-S: ângulo a·x com átomo livre roundtrip por identidade geral (PRE-idêntico)");
  const Expression fracionaria = trig_to_exp(sin(mul({rational(1, 2), X()})));
  check(exp_to_trig(fracionaria) == fracionaria,
        "SHC-GAP-S: escala fracionária x/2 fora da família inteira ⇒ AUSÊNCIA nomeada (não chute)");
  const Expression degenerada = trig_to_exp(sin(mul({number(0), X()})));
  check(exp_to_trig(degenerada) == degenerada,
        "SHC-GAP-S: escala zero degenerada ⇒ recusa (nunca colapso ad-hoc do coeficiente)");
  // Coeficiente externo ARBITRÁRIO nunca publica: (e^{2ix}−e^{−2ix}) SEM o 1/(2i) vale 2·sen(2x),
  // não sen(2x) — a guard coefficient==1/2 tem de continuar barrando mesmo com k inteiro válido
  // (prova de que o fix NÃO faz colapso ad-hoc do coeficiente por conveniência).
  const Expression expo = mul({constant("i"), number(2), X()});
  const Expression par_sem_coef =
      add({make_fn(FnKind::Exp, {expo}), make_fn(FnKind::Exp, {mul({number(-1), expo})})});
  check(exp_to_trig(par_sem_coef) == par_sem_coef,
        "SHC-GAP-S: par euler sem fator 1/2 permanece recusado (coef ≠ 1/2 ⇒ ausência)");
}

// --- grupo bug_msq_lifetime: BUG-MATCH-SQUARED-LIFETIME (segunda manifestação edo009f1) -----
// RED medido (tmp/exec-match-squared/REPORT.md): pré-fix, match_squared guardava ponteiros para
// o buffer do temporário de flatten_mul e dereferenciava após a destruição — UB lido sob
// alocador de quarentena (bloco não-vivo em trig_identities.cpp:765; carimba original salva em
// tmp/exec-edo009f1/iso2-suite-crash-stack.txt). O input aqui é a FORMA exata que exercita o
// frame (Add com termos Mul(coef, Fn²), o shape que root_multiplicity→full_simplify injeta).
// Pós-fix: estabilidade determinística sob repetição (chacoalha o estado do alocador) e as
// regras irmãs de colapso permanecem intactas (controles positivos/negativos + host oracle).
void bug_msq_estabilidade_do_shape_que_abortava() {
  group("bug_msq_estabilidade_do_shape_que_abortava");
  const Expression alvo = add({mul({number(2), pow(sin(X()), number(2))}),
                               mul({number(3), pow(cos(X()), number(2))})});
  for (int rodada = 0; rodada < 50; ++rodada)
    check(full_simplify(alvo) == alvo,
          "BUG-MATCH-SQUARED-LIFETIME: forma exata que abortava permanece estável sob"
          " repetição (coeficientes 2,3 não unitários ⇒ ausência honesta de colapso)");
  // Negativo discriminante: trocando UM coeficiente a expressão deixa de ser igual à original.
  const Expression vizinha = add({mul({number(3), pow(sin(X()), number(2))}),
                                  mul({number(3), pow(cos(X()), number(2))})});
  check(!equivalent(alvo, vizinha),
        "BUG-MATCH-SQUARED-LIFETIME: vizinho 3·sen²+3·cos² ≠ 2·sen²+3·cos² (ausência de fusão"
        " indevida entre coeficientes distintos)");
}

void bug_msq_controles_de_regras_irmas() {
  group("bug_msq_controles_de_regras_irmas");
  // Controles POSITIVOS: o colapso piragráfico (caminho irmão exercitado pelo MESMO frame)
  // precisa continuar disparando pós-fix — prova de que o fix não matou a técnica.
  check(equivalent(add({pow(sin(X()), number(2)), pow(cos(X()), number(2))}), number(1)),
        "BUG-MATCH-SQUARED-LIFETIME: sen²+cos²=1 segue colapsando (controle positivo)");
  const Expression dupla =
      full_simplify(add({mul({number(-1), pow(sin(X()), number(2))}),
                         pow(cos(X()), number(2))}));
  check(dupla == make_fn(FnKind::Cos, {mul({number(2), X()})}),
        "BUG-MATCH-SQUARED-LIFETIME: −sen²+cos² colapsa para cos(2x) (ramo de sinal misto)");
  // Conferência numérica independente [numeric-evidence]: esperado por std::sin/cos do host
  // (M1/M2), nunca derivado da saída do motor.
  for (const double point : safe_points()) {
    check_numeric(neval(add({mul({number(2), pow(sin(X()), number(2))}),
                             mul({number(3), pow(cos(X()), number(2))})}), point),
                  2.0 * std::sin(point) * std::sin(point) + 3.0 * std::cos(point) * std::cos(point),
                  "BUG-MATCH-SQUARED-LIFETIME: 2sen²+3cos² confere com o host em x=dado");
    check_numeric(neval(make_fn(FnKind::Cos, {mul({number(2), X()})}), point),
                  std::cos(2.0 * point), "controle: cos(2x) confere com o host");
  }
}

// --- DEC-54-R1 opcao (a): pino regressivo do shape-gatilho de match_squared ------------
// [DECLARACAO OBRIGATORIA DA DEC-54-R1] Este grupo so vira GATE discriminante sob:
//   (i) build quarentena-dev (o MESMO mecanismo que mediu o RED original de 7a583f7), ou
//   (ii) sanitizer externo (ASAN/WSL) detectado abaixo via __SANITIZE_ADDRESS__/__has_feature.
// Em MinGW/UCRT puro o alocador padrao PRESERVA bytes liberados: o loop abaixo passa MESMO
// com o bug reinstalado -- cobertura-de-aparencia NAO vale como prova de ausencia de UAF
// fora dessas condicoes (ver tmp/investigate-uaf/REPORT.md, secao RED/GREEN).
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
  const Expression alvo = add({mul({number(2), pow(sin(X()), number(2))}),
                               mul({number(3), pow(cos(X()), number(2))})});
  for (int rodada = 0; rodada < 50; ++rodada)
    check(full_simplify(alvo) == alvo,
          "DEC-54-R1: pino do shape-gatilho exato da classe Mul{coef*sen^2, coef*cos^2}"
          " (body-dangling pos-bloco em match_squared); sob ASAN/quarentena-dev este laco"
          " e gate REAL - um UAF reinstalado aborta aqui");
#if !SYMMATH_DEC54R1_SANITIZER_ATIVO
  std::cout << "[AVISO-DECLARADO] bug_msq_dec54r1: sem quarentena-dev nem sanitizer externo"
               " nesta execucao; o alocador padrao preserva bytes liberados, logo este grupo"
               " NAO discrimina reintroducao do UAF (DEC-54-R1, opcao-a-com-declaracao)\n";
#endif
}

// --- SHC-087 / DEC-58-B: pino regressivo do busy-loop em exp_arg_add --------------------
// RED pré-fix medido (tmp/exec-shc087/RED_pre.txt): refine/equivalent de Mul com >=2 fatores
// Exp de bases estruturalmente distintas congelava em RC=124 (~10 s, processo isolado).
// Esperados [exact] pela lei de expoentes e^x·e^y=e^(x+y) em todo C (contrato incondicional
// declarado na própria fonte), conferido independentemente por tmp/exec-shc087/verify_shc087.py.
void shc087_exp_prod_multi_base_funde_sem_travar() {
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

}  // namespace

static int symmath_suite_algebra_trig_identities() {
  run(test_fabricas_publicas);
  run(test_valores_especiais);
  run(test_identidades_pitagoricas_e_hiperbolicas);
  run(test_pitagorica_hiperbolica_trg05);
  run(test_identidades_logarithmicas);
  run(test_inversas_trigonometricas);
  run(test_expansao_adicao);
  run(test_reducao_e_conversoes);
  run(test_simplificacao_com_identidades);
  run(test_dominio_e_recusas);
  run(test_dec06_fabricas_acucar);
  run(test_dec06_pitagorica_com_reciproco);
  run(test_dec04_provas_e_ausencias);
  run(test_shc086_arccos_repin_negativos);
  run(test_shc086_arccos_familia_afirmativa);
  run(test_dec04_verificacao_numerica);
  run(test_dec04_convencao_log_potencias);
  run(test_trg03_valores_especiais);
  run(test_equ001_colapso_circular);
  run(test_equ001_colapso_hyperbolicas);
  run(test_equ001_colapso_numerico);
  run(test_gap_s_roundtrip_angulos_escalados);
  run(test_gap_s_recusas_honestas_escalado);
  run(bug_msq_estabilidade_do_shape_que_abortava);
  run(bug_msq_controles_de_regras_irmas);
  run(bug_msq_dec54r1_pino_shape_gatilho_sob_asan_declarado);
  run(shc087_exp_prod_multi_base_funde_sem_travar);
  return report("MÓDULO TRANSCENDENTES OK");
}

SYM_MATH_REGISTER("algebra_trig_identities", "algebra", symmath_suite_algebra_trig_identities)
