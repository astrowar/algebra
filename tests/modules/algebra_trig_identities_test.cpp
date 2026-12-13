// Módulo transcendentes (camadas fábricas+identidades+expansões): testes DOURADOS da
// especificação docs/proposta_suite_matematica.md nível T com VERIFICAÇÃO DUPLA:
//   (a) asserts simbólicos via equivalent()/igualdade estrutural/check_dump;
//   (b) verificação numérica independente contra std::sin/cos/tanh/... do host (tol 1e-10,
//       padrão da tabela de tolerâncias da spec).
// Origem dos casos: matriz old FORMULA_MANIPULATION_TEST_MATRIX.csv (T01, S02) e níveis
// 04/10 da proposta adaptada. Tolerâncias SEMPRE explícitas (regra 7 das mission_rules).
#include "../harness.hpp"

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

constexpr double kTrigTol = 1e-10;   // tolerância decimal/trig da spec

void check_numeric(const double obtained, const double expected, const std::string& what) {
  const double error = std::fabs(obtained - expected);
  check(error <= kTrigTol, what + " — erro=" + std::to_string(error));
}

// Pontos racionais seguros para cada família (domínios respeitados).
std::vector<double> safe_points() { return {0.3, -1.1, 2.0}; }

// --- grupo 1: fábricas públicas -------------------------------------------------

void test_fabricas_publicas() {
  group("fabricas-transcendentes");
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
  group("valores-especiais");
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
  group("trg05-pitagorica-hyperbolica");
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
  group("identidades-log");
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
  group("inversas-trig");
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
  group("dominio-recusas");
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

}  // namespace

int main() {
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
  return report("MÓDULO TRANSCENDENTES OK");
}