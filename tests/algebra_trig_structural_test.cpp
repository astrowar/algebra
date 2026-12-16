// Módulo algebra-trig-structural: trigometria/complexos como transformações e a camada
// estrutural (numerator/denominator/part/substitute/evaluate_numeric).
#include "harness.hpp"

#include <cmath>
#include <complex>
#include <cstdlib>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

void test_transformacoes_trig() {
  const Expression angle = add({X(), Y()});
  // T01 da matriz old (FORMULA_MANIPULATION_TEST_MATRIX.csv): expansão REAL de argumento soma.
  check(trig_expand(sin(angle)) ==
            add({mul({sin(X()), cos(Y())}), mul({cos(X()), sin(Y())})}),
        "trig_expand: sin(x+y) = sin x cos y + cos x sin y (T01)");
  check(trig_expand(cos(angle)) ==
            add({mul({cos(X()), cos(Y())}), mul({number(-1), sin(X()), sin(Y())})}),
        "trig_expand: cos(x+y) = cos x cos y − sin x sin y");
  check(trig_expand(sinh(angle)) ==
            add({mul({sinh(X()), cosh(Y())}), mul({cosh(X()), sinh(Y())})}),
        "trig_expand hiperbólico: sinh(a+b) = sinh a cosh b + cosh a sinh b");
  // trig_factor segue stub fiel; reduce é fiel fora de potências pares.
  check(trig_factor(sin(angle)) == sin(angle), "trig_factor permanece fiel (fora do escopo)");
  check(trig_reduce(sin(angle)) == sin(angle), "trig_reduce fiél fora de potências pares");
  // Senha²→ângulo duplo: sen²x=(1−cos2x)/2 e sinh²x=(cosh2x−1)/2 (S02-family).
  const Expression half_cos =
      mul({rational(1, 2), add({number(1), number(-1) * cos(mul({number(2), X()}))})});
  check(trig_reduce(pow(sin(X()), 2)) == half_cos,
        "trig_reduce: sen²x = (1−cos2x)/2");
  check(trig_reduce(pow(sinh(X()), 2)) ==
            mul({rational(1, 2), add({cosh(mul({number(2), X()})), number(-1)})}),
        "trig_reduce: senha²x = (cosh2x−1)/2");
  // Conversões exponenciais REAIS: roundtrip Euler fecha estruturalmente nos dois sentidos.
  check(exp_to_trig(trig_to_exp(sin(X()))) == sin(X()), "roundtrip Euler sin∘cos fechado");
  check(exp_to_trig(trig_to_exp(sinh(X()))) == sinh(X()), "roundtrip hiperbólico sinh fechado");
  check(exp_to_trig(exp(X())) == exp(X()), "exp puro não é reconhecido (ausência honesta)");
  check(function_expand(gamma(X())) == gamma(X()), "function_expand cobre especiais sem reclamação");
}

// TRG-01/T03 goldens: expansao de potencias GUARDADA por hypotheses demonstradas; sem
// prova, ausencia honesta (entrada intacta). Helper para manter o corpo do teste sob 30 linhas.
namespace {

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
                     assumptions({positive(X()), positive(Y())})) ==
            mul({sqrt(X()), sqrt(Y())}),
        "power_expand: (x·y)^½=√x·√y sob positive&&positive");
}

void check_power_absence_goldens() {
  const Expression xy = mul({X(), Y()});
  // Sem hipoteses NENHuma das regras dispara: expoentes nao inteiros e bases negativas
  // permanecem FIÉIS entrada (decide somente a guarda positiva/inteira).
  check(power_expand(pow(mul({number(-1), Y()}), symbol("a")), assumptions({})) ==
            pow(mul({number(-1), Y()}), symbol("a")),
        "power_expand: (-1·y)^a intacto sem hipóteses");
  check(power_expand(pow(xy, rational(1, 2)), assumptions({})) == pow(xy, rational(1, 2)),
        "power_expand: (x·y)^½ intacto sem hipóteses");
  // Adversarial determinístico: o expoente literal 2 É inteiro demonstrável, logo a guarda
  // inteira dispara mesmo sem positivity ((−1·y)²=(−1)²·y² é sound para todo y). Via colecao
  // explicita de hipóteses (o overload booleano de um argumento permanece fiel por contrato).
  check(power_expand(pow(mul({number(-1), Y()}), 2), assumptions({})) ==
            mul({pow(number(-1), 2), pow(Y(), 2)}),
        "power_expand: expoente inteiro literal decide sozinho (-1 pinado)");
  // (x^m)^n -> x^(m·n): politica conservadora exige Positive(x); sem ela permanece formal.
  check(power_expand(pow(pow(X(), 2), 3), assumptions({})) == pow(pow(X(), 2), 3),
        "power_expand: (x²)³ intacto sem positive(x) (ausência honesta)");
  check(power_expand(pow(pow(X(), 2), 3), assumptions({positive(X())})) == pow(X(), 6),
        "power_expand: (x²)³=x⁶ sob positive(x)");
}

}  // namespace

void test_power_e_complex() {
  const Expression root = sqrt(pow(X(), 2));
  check(power_expand(root, assumptions({})) == root, "power_expand aceita hipóteses");
  check(power_expand(root, false) == root, "variante booleana recusa condicional por padrão");
  check_power_guarded_goldens();
  check_power_absence_goldens();
  const Expression value = complex_number(number(3), number(4));
  check(complex_expand(value) == value, "complex_expand fiel");
  check(complex_expand(value, assumptions({real(X())})) == value, "hipóteses viajam sem efeito colateral");
}

// --- Goldens de Complex (fonte: C:/dev/algebra_old/COMPLEX_VALIDATION.md, IDs citados por assert).
// Convenção de saída pinada em src/algebra/complex.cpp: im!=0 vira complex_number(re, im) com im o
// COEFICIENTE — mesma forma de partes de quadratic_roots (src/solver/solve_detail.cpp:94-107).
namespace {

// complex_number canônico a partir de pares inteiros (forma de partes).
Expression cz(long long real_part, long long imaginary_part) {
  return complex_number(number(real_part), number(imaginary_part));
}

bool close_1e6(double left, double right) {   // tolerância complexo 1e-6 da spec da missão
  const double difference = left - right;
  return (difference <= tol_complex) && (-difference <= tol_complex);
}

}  // namespace

void test_complex_aritmetica_literal() {
  // CA01–CA03: soma/subtração/produto de literais fecham componentwise ((ac−bd)+(ad+bc)i).
  check(complex_expand(cz(3, 2) + cz(1, -4)) == cz(4, -2), "CA01: (3+2i)+(1-4i)=4-2i");
  check(complex_expand(cz(3, 2) - cz(1, -4)) == cz(2, 6), "CA02: (3+2i)-(1-4i)=2+6i");
  check(complex_expand(cz(3, 2) * cz(1, -4)) == cz(11, -10), "CA03: (3+2i)(1-4i)=11-10i");
  // CA04: divisão racionalizada exata ((ac+bd)/(c²+d²)) + ((bc−ad)/(c²+d²))i.
  check(complex_expand(cz(3, 2) / cz(1, -4)) ==
            complex_number(rational(-5, 17), rational(14, 17)),
        "CA04: (3+2i)/(1-4i)=-5/17+14i/17");
  // CA07–CA10: unidade e inversos (também REP05: i+i=2i).
  check(complex_expand(add({constant("i"), constant("i")})) == cz(0, 2), "CA07/REP05: i+i=2i");
  check(complex_expand(pow(constant("i"), 2)) == number(-1), "CA08/REP07: i²=-1");
  check(complex_expand(number(1) / constant("i")) == mul({number(-1), constant("i")}),
        "CA09: 1/i=-i");
  check(complex_expand(cz(1, 1) * cz(1, -1)) == number(2), "CA10: (1+i)(1-i)=2");
  // CD03: (1+i)/(1-i)=i — roundtrip da divisão via conj/norm².
  check(complex_expand(cz(1, 1) / cz(1, -1)) == constant("i"), "CD03: (1+i)/(1-i)=i");
  check(complex_expand(cz(3, 0)) == number(3), "REP01: coerção real→complex colapsa 3+0i para 3");
}

void test_complex_potencias_e_simplificacao() {
  // CA06/CP05/CP07: potências inteiras por quadrados binários e expoente negativo via inversão.
  check(complex_expand(pow(cz(3, 2), 2)) == cz(5, 12), "CA06: (3+2i)²=5+12i");
  check(complex_expand(pow(cz(1, 1), 10)) == cz(0, 32), "CP05: (1+i)^10=32i (correção old)");
  check(complex_expand(pow(cz(1, 1), -10)) ==
            complex_number(number(0), rational(-1, 32)),
        "CP07: (1+i)^-10=-i/32 (correção old)");
  // CP01–CP04: ciclo de potências de i fecha exato em expoentes grandes.
  check(complex_expand(pow(constant("i"), 1000)) == number(1), "CP01: i^1000=1");
  check(complex_expand(pow(constant("i"), 1001)) == constant("i"), "CP02: i^1001=i");
  check(complex_expand(pow(constant("i"), 1002)) == number(-1), "CP03: i^1002=-1");
  check(complex_expand(pow(constant("i"), 1003)) == mul({number(-1), constant("i")}),
        "CP04: i^1003=-i");
  // CS01/CS02 (correções old): i²+i⁴+i⁶+i⁸=(-1)+1+(-1)+1=0; (1+i)²−2i=(2i)−2i=0.
  check(complex_expand(add({pow(constant("i"), 2), pow(constant("i"), 4),
                            pow(constant("i"), 6), pow(constant("i"), 8)})) == number(0),
        "CS01: i²+i⁴+i⁶+i⁸=0 (correção old)");
  check(complex_expand(pow(cz(1, 1), 2) - cz(0, 2)) == number(0),
        "CS02: (1+i)²-2i=0 (correção old)");
  // INT03 (old Parte I): substituir x=2i em x²+1 dá −3 após fechamento.
  check(complex_expand(substitute(make_pow(X(), number(2)) + number(1), X(), cz(0, 2))) ==
            number(-3),
        "INT03: x²+1 com x=2i vale -3");
}

void test_complex_conjugado() {
  // CM01 (§7 old): conjugado duplo e inversão de sinal da parte imaginária.
  check(complex_conjugate(cz(3, 4)) == cz(3, -4), "CM01: conj(3+4i)=3-4i");
  check(complex_conjugate(complex_conjugate(cz(3, 4))) == cz(3, 4), "CM01: conj(conj(z))=z");
  // Coerção real→complex (CONV/REP): conj de real é o próprio; 3+0i colapsa para 3.
  check(complex_conjugate(number(5)) == number(5), "coerção: conj(5)=5 (parte imag nula)");
  check(complex_conjugate(cz(3, 0)) == number(3), "REP01/CMP07: conj(3+0i)=3");
  check(complex_expand(cz(3, 0)) == number(3), "REP01: 3+0i colapsa para 3");
  // Conjugado da constante i.
  check(complex_conjugate(constant("i")) == mul({number(-1), constant("i")}), "conj(i)=-i");
  // CM04/CM05: distribuição sobre soma e produto quando nem tudo é literal fechável;
  // o caso 100% literal fecha direto no escalar (conj(4−2i)=4+2i).
  check(complex_conjugate(add({cz(1, 2), cz(3, -4)})) == cz(4, 2),
        "CM04: conj((1+2i)+(3-4i))=conj(4-2i)=4+2i");
  check(complex_conjugate(add({pow(cz(1, 1), 2), constant("i")})) ==
            add({pow(cz(1, -1), 2), mul({number(-1), constant("i")})}),
        "CM04: conj((1+i)²+i)=(1-i)²-i (distribuição)");
  check(complex_conjugate(mul({pow(cz(2, 1), 3), constant("i")})) ==
            mul({pow(cz(2, -1), 3), mul({number(-1), constant("i")})}),
        "CM05: conj((2+i)³·i)=(2-i)³·(-i) (distribuição)");
  // Ausência honesta fora do alcance: sem representação inerte de conj, nada é fabricado.
  check(complex_conjugate(X()).is_null(), "conj(x) fora do alcance = ausencia");
  check(complex_abs(X()).is_null(), "|x| fora do alcance = ausencia");
}

void test_complex_modulo() {
  check(complex_abs(number(-5)) == number(5), "|−5|=5 exato (módulo de real)");
  // CX-14/§7 old: |3+4i|=5 EXATO (quadrado perfeito); CM02: z·conj(z)=|z|²=25.
  check(complex_abs(cz(3, 4)) == number(5), "CX-14: |3+4i|=5 exato");
  check(complex_expand(mul({cz(3, 4), complex_conjugate(cz(3, 4))})) == number(25),
        "CM02: z·conj(z)=a²+b²=25");
  check(complex_abs(cz(1, 1)) == sqrt(number(2)), "|1+i|=sqrt(2) (forma simbólica exata)");
  check(complex_abs(constant("i")) == number(1), "|i|=1");
  // Definição simbólica |x+iy|=sqrt(x²+y²) sob a confiança D28 (par declarado real pelo chamador).
  check(complex_abs(complex_number(X(), Y())) ==
            sqrt(add({make_pow(X(), number(2)), make_pow(Y(), number(2))})),
        "|x+iy|=sqrt(x²+y²) (definição clássica do módulo)");
}

void test_complex_hospital_host() {
  // CP10 old (CORRIGIDO no preâmblo do doc old: componentes não se trocam):
  // (2+3i)^5 = 122 − 597i. Validação DUPLA: forma exata + conferência HOST contra
  // std::complex<double> com a tolerância complexo 1e-6 da spec da missão.
  const Expression result = complex_expand(pow(cz(2, 3), 5));
  check(result == cz(122, -597), "CP10: (2+3i)^5=122-597i (correção old)");
  using host_c = std::complex<double>;
  const host_c host_expected = host_c(2.0, 3.0) * host_c(2.0, 3.0) * host_c(2.0, 3.0) *
                               host_c(2.0, 3.0) * host_c(2.0, 3.0);
  const auto parts = result.args();
  const double got_re = static_cast<double>(
      std::strtoll(parts[0].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  const double got_im = static_cast<double>(
      std::strtoll(parts[1].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  check(close_1e6(got_re, host_expected.real()) && close_1e6(got_im, host_expected.imag()),
        "CP10 host: partes batem com std::complex<double> dentro de 1e-6");
}

// Goldens de extração REAL de fração (T01/F3b) isoladas para manter o corpo ≤30 linhas.
void test_extracao_fracao_goldens() {
  const Expression zz = symbol("z");
  // Cancelamento canônico ACEITÁVEL: o gcd monico (rf_reduce) cancela (x²−4)/(x−2) em x+2;
  // deterministicamente o denominador vira 1 — a fração só sobrevive quando NÃO há átomo comum.
  check(numerator((pow(X(), 2) - 4) / (X() - 2)) == (X() + 2) &&
            denominator((pow(X(), 2) - 4) / (X() - 2)) == number(1),
        "golden: (x²−4)/(x−2) canonicamente cancela -> numerator=x+2, denominator=1");
  // F3b exige que denominator devolva UM FATOR DO DENOMINADOR quando a forma sobrevive:
  // (x+y)/(x+z) não tem cancelamento possível -> os fatores originais voltam inteiros.
  check(equivalent(numerator((X() + Y()) / (X() + zz)), Y() + X()) &&
            equivalent(denominator((X() + Y()) / (X() + zz)), zz + X()),
        "golden: (x+y)/(x+z) sobrevive -> denominator devolve o FATOR x+z, não a fração toda");
  check(numerator(rational(1, 2)) == rational(1, 2) && denominator(rational(1, 2)) == number(1),
        "constante rational 1/2: numerator=1/2 e denominator=1");
}

void test_partes_estruturais() {
  const Expression expression = add({X(), Y()});
  // [ALG-01/T01 · GAP F3b] EXTRAÇÃO REAL: num/den saem do normalizador único
  // (poly_canon/rf_from_expr+rf_reduce+render_poly). Polinômio é fração E/1 exata;
  // fora do domínio racional -> NULL honesto (política F3c), nunca identidade disfarçada.
  check(equivalent(numerator(expression), expression) && denominator(expression) == number(1),
        "polynômio x+y: numerator=x+y e denominator=1 (E/1 é exato, não palpite)");
  check(numerator(sin(X()) + 1).is_null() && denominator(sin(X()) + 1).is_null(),
        "sin(x)+1 fora do domínio de fração -> NULL honesto (F3c), não identidade");
  // Golden F3b item #3 'numerator_denominator_true_extraction': símbolos puros.
  check(numerator(X() / Y()) == X() && denominator(X() / Y()) == Y(),
        "golden: numerator(x/y)==x e denominator(x/y)==y (fatores reais)");
  test_extracao_fracao_goldens();
  // gr-F3: contrato de index.hpp honrado — dentro do alcance SEMPRE sai parte.
  check(part(expression, position(1)) == X() && part(expression, position(2)) == Y(),
        "gr-F3: part extrai operandos dentro do alcance");
  check(first(expression) == X() && last(expression) == Y(), "first/last extraem extremos reais");
  check(part(expression, position(9)).is_null(), "fora do alcance = ausencia estruturada");
  EXPECT_REJECT(part(expression, position(0)), "índice inválido lança na fábrica, não no uso");
  const Expression nested = list({list({X(), Y()}), symbol("z")});
  check(part_path(nested, {position(1), position(2)}) == Y(), "caminho aninhado extrai em profundidade");
  check(part_path(expression, {position(1), position(1)}).is_null(),
        "caminho que atinge nó atômico termina em ausência");
}

void test_comprimento_e_substituicao() {
  const Expression list_node = list({X(), Y()});
  check(length(list_node) == 2, "length conta os operandos diretos");
  check(length(X()) == 0, "nó atômico tem comprimento zero");
  // Roundtrip length↔part sobre lista concreta: a promessa de length() nunca falha (F3).
  const Expression triple = list({symbol("a"), symbol("b"), symbol("c")});
  bool roundtrip = length(triple) == 3;
  for (long long i = 1; i <= length(triple); ++i) roundtrip = roundtrip && !part(triple, position(i)).is_null();
  check(roundtrip, "gr-F3: todo índice 1..length devolve parte não-nula");
  check(part(triple, span(2, 3)) == list({symbol("b"), symbol("c")}) &&
            part(triple, from_end(1)) == symbol("c"), "span inclusivo e from_end reais");
  check(part(triple, span(3, 2)) == list({}), "span invertido = seleção vazia tipada");
  // gr-F8: substitute REAL, sem avaliação implícita; expand fecha o cálculo.
  const Expression source = add({X(), N(1)});
  check(substitute(source, X(), Y()) == add({Y(), N(1)}), "substitute aplica Replacement profundo");
  const Replacement replacement{X(), Y()};
  check(substitute(source, {replacement}) == add({Y(), N(1)}),
        "forma com lista de Replacement é executável");
  check(substitute(add({make_pow(X(), number(2)), number(-1)}), X(), number(1)) ==
            add({make_pow(number(1), number(2)), number(-1)}),
        "substituição preserva forma sem avaliar (pureza)");
  // Multiplas substituicoes simultaneas: x→y vale sobre o X ORIGINAL e y→z sobre o Y original;
  // o resultado de uma troca nunca e re-substituido na mesma passada (sem corrente x→y→z).
  check(substitute(add({X(), Y()}), {{X(), Y()}, {Y(), symbol("z")}}) ==
            add({Y(), symbol("z")}),
        "replacements aplicam simultaneamente (sem corrente x→y→z)");
  // Payloads discriminantes sobrevivem a rebuild da substituicao (F1 integrado).
  Identifier f{"f"};
  const Expression applied = custom_function(f, {X()});
  check(substitute(add({applied, X()}), X(), Y()) == add({custom_function(f, {Y()}), Y()}),
        "substitute preserva fn_identity do no funcional");
}

void test_avaliacao_inerte() {
  const Expression wrapped = hold(HoldKind::All, {X()});
  check(evaluate_numeric(wrapped) == wrapped, "avaliação não atravessa a forma inerte");
  check(evaluate_numeric(add({X(), N(1)})) == add({X(), N(1)}),
        "símbolos livres permanecem simbólicos (sem estado global puxando valores)");
  check(evaluate_numeric(add({X(), N(1)}), assumptions({real(X())})) == add({X(), N(1)}),
        "hipóteses não mutam o comportamento observável do stub");
}

// ---------------------------------------------------------------------------
// T02/COR-03 goldens: evaluate_numeric REAL. Política completa documentada em
// src/algebra/structural.cpp. Cada caso numérico novo traz (a) assert exato quando
// inteiro/racional e (b) verificação INDEPENDENTE (partição alternativa, valor de tabela
// documentado à mão ou série calculada dentro do próprio teste). Tolerâncias: mission_rules §7
// — decimal/trig 1e-10; inteiros/racionais SEMPRE exatos.
// ---------------------------------------------------------------------------
namespace {

// Série de Taylor LOCAL (caminho independente da libm): x − x³/3! + … até x¹⁷/17!.
double taylor_sin_local(double x) {
  double sum = 0.0;
  double term = x;
  for (int k = 0; k < 9; ++k) {
    sum += term;
    term *= -(x * x) / ((2.0 * k + 2.0) * (2.0 * k + 3.0));
  }
  return sum;
}

// Σ xⁿ/n!, n = 0..14 — para x=1 o resíduo é < 1e-11 (15!/15! termo).
double taylor_exp_local(double x) {
  double sum = 0.0;
  double term = 1.0;
  for (int n = 0; n < 15; ++n) {
    sum += term;
    term *= x / (n + 1);
  }
  return sum;
}

bool near_approx(const Expression& value, double expected, double tol = tol_decimal) {
  return is_approximate(value) && std::fabs(value.numeric_payload() - expected) <= tol;
}

void test_avaliacao_inteiros_exactos() {
  // Origem: C:/dev/algebra_old/algebra/tests/expression_evaluate_tests.cpp (expect_eval).
  check(evaluate_numeric(add({N(1), N(1)})) == N(2), "old '1+1' → 2 EXATO");
  check(evaluate_numeric(add({N(2), mul({N(3), N(4)})})) == N(14),
        "old '2*3+4'→10 generalizado: 2+3·4 = 14 à mão, EXATO (precedência real)");
  check(evaluate_numeric(mul({N(-1), mul({N(-1), N(-1)})})) == N(-1),
        "old '-(-(-1))' → −1 EXATO");
  check(evaluate_numeric(add({N(2), mul({N(-1), N(-1)})})) == N(3),
        "old '2--1'→3: 2−(−1) = 3 à mão, EXATO");
  // VERIFICAÇÃO INDEPENDENTE: mesma soma por partição alternativa (caminho diferente).
  check(evaluate_numeric(add({N(2), N(3)})) == evaluate_numeric(add({N(1), N(4)})),
        "independente: (2+3) e (1+4) convergem ao MESMO Rational exato");
  // Sobrecarga com Assumptions dobra literal puro igual (política F4 adiada, ver comentário
  // na implementação).
  check(evaluate_numeric(add({N(2), N(2)}), assumptions({real(X())})) == N(4),
        "overload Assumptions: literal puro dobra; símbolo livre segue pinado");
}

void test_avaliacao_fracoes_exactas() {
  // 1/2 · 2/3 = 2/6 = 1/3 à mão; redução gcd canônica exige denominador 3.
  check(evaluate_numeric(mul({rational(1, 2), rational(2, 3)})) == rational(1, 3),
        "1/2 · 2/3 = 1/3 EXATO (à mão), sem decimal");
  // Independente: produto de inversos exatos fecha em 1.
  check(evaluate_numeric(mul({rational(2, 5), rational(5, 2)})) == N(1),
        "independente: (2/5)·(5/2) = 1 EXATO");
  // Divisão aninhada: 1/(3/4) = 4/3 à mão.
  check(evaluate_numeric(number(1) / (number(3) / number(4))) == rational(4, 3),
        "1/(3/4) = 4/3 EXATO (à mão)");
  check(evaluate_numeric(pow(rational(2, 3), N(3))) == rational(8, 27),
        "(2/3)³ = 8/27 EXATO (à mão)");
  check(evaluate_numeric(pow(pow(N(2), N(3)), N(2))) == number(64),
        "(2³)² = 64 EXATO — torre dobrada bottom-up");
  check(evaluate_numeric(pow(N(2), N(10))) == number(1024), "2¹⁰ = 1024 EXATO (à mão)");
  check(!is_approximate(evaluate_numeric(pow(N(2), N(10)))),
        "inteiro jamais vira decimal: tipo permanece Rational (D29)");
  // Expoente negativo: (1/2)^-2 = 4 à mão; 2^-2 = 1/4 à mão.
  check(evaluate_numeric(pow(rational(1, 2), N(-2))) == number(4),
        "(1/2)⁻² = 4 EXATO (à mão)");
  check(evaluate_numeric(pow(N(2), N(-2))) == rational(1, 4),
        "2⁻² = 1/4 EXATO (à mão)");
}

void test_avaliacao_especiais_exactos() {
  // sign/floor não têm fábrica pública dedicada: constroem-se via make_fn (API pública).
  check(evaluate_numeric(make_fn(FnKind::Sign, {N(-5)})) == N(-1),
        "sign(−5) = −1 EXATO (à mão)");
  check(evaluate_numeric(symmath::abs(rational(-7, 2))) == rational(7, 2),
        "|−7/2| = 7/2 EXATO (à mão)");
  // Adversarial ao truncamento: floor(−3.5) = −4 (truncate daria −3); floor(3.5) = 3.
  check(evaluate_numeric(make_fn(FnKind::Floor, {number(-7) / number(2)})) == N(-4),
        "floor(−7/2) = −4 EXATO — piso, não truncate (adversarial)");
  // Independente: mesma quantidade por árvore estruturalmente DIFERENTE.
  check(evaluate_numeric(make_fn(FnKind::Floor, {number(-14) / number(4)})) == N(-4),
        "independente: floor(−14/4) (árvore outra) = −4 também");
  check(evaluate_numeric(make_fn(FnKind::Floor, {number(7) / number(2)})) == N(3),
        "floor(7/2) = 3 EXATO");
  // Determinismo C1: idempotência sobre árvore composta (1+2)³·2 = 54 à mão.
  const Expression tree = mul({pow(add({N(1), N(2)}), N(3)), N(2)});
  const Expression once = evaluate_numeric(tree);
  check(once == N(54), "(1+2)³·2 = 54 EXATO (à mão)");
  check(evaluate_numeric(once) == once, "C1: ev(ev(t)) == ev(t) (puro e determinístico)");
}

void test_avaliacao_aproximada_1e10() {
  // sin(1): referência de tabela documentada à mão 0.8414709848078965 + série local.
  const Expression s = evaluate_numeric(sin(N(1)));
  check(near_approx(s, 0.8414709848078965), "sin(1) ≈ tabela, |Δ| ≤ 1e-10");
  check(near_approx(s, taylor_sin_local(1.0)),
        "independente: sin(1) confere com Taylor calculado no teste (libm não é testemunha)");
  const Expression e_expr = evaluate_numeric(exp(N(1)));
  check(near_approx(e_expr, 2.718281828459045), "exp(1) ≈ e de tabela, |Δ| ≤ 1e-10");
  check(near_approx(e_expr, taylor_exp_local(1.0)),
        "independente: exp(1) confere com Σ1/n! local");
}

void test_avaliacao_promocao_e_sqrt() {
  // Exato⊗aproximado promove para approx explícito: 1 + approx(0.5) = approx(1.5).
  const Expression mixed = evaluate_numeric(add({N(1), approximate(Numeric{0.5})}));
  check(is_approximate(mixed) && near_approx(mixed, 1.5),
        "1 + approx(0.5) = approx(1.5) ± 1e-10 (nó DISTINCT, nunca Rational)");
  // √2 via PROPRIEDADE (verificação independente): o quadrado devolve 2 na tolerância.
  const Expression root = evaluate_numeric(sqrt(number(2)));
  check(near_approx(root, 1.4142135623730951), "√2 ≈ valor de tabela ± 1e-10");
  check(near_approx(evaluate_numeric(mul({root, root})), 2.0),
        "independente: (√2)² = 2 ± 1e-10 (checagem por propriedade)");
  // Parte complexa dobra por dentro: (1+2) + 4i reconstrói como 3 + 4i EXATO.
  const Expression cz = evaluate_numeric(complex_number(add({N(1), N(2)}), N(4)));
  check(cz == complex_number(N(3), N(4)), "complex(1+2, 4) = 3+4i EXATO (à mão)");
}

void test_avaliacao_ausencias_honestas() {
  // Divisão por zero e domínio violado: AUSÊNCIA (Expression()), nunca exceção nem palpite.
  check(evaluate_numeric(number(5) / number(0)).is_null(), "5/0 → ausência honesta (null)");
  check(evaluate_numeric(log(number(0))).is_null(), "log(0) fora do domínio → ausência");
  check(evaluate_numeric(log(number(-1))).is_null(), "log(−1) fora do domínio real → ausência");
  check(evaluate_numeric(arcsin(number(2))).is_null(), "arcsin(|x|>1) → ausência");
  // Árvore com símbolo livre é IDENTIDADE por mais literais que contenha.
  const Expression symbolic = add({sin(X()), N(2)});
  check(evaluate_numeric(symbolic) == symbolic, "símbolo livre ⇒ identidade (nunca avalia)");
}

void test_avaliacao_formas_intactas() {
  // Constante pi: sem valor conhecido no núcleo → folha INTACTA dentro da árvore.
  const Expression with_pi = add({constant("pi"), N(1)});
  check(evaluate_numeric(with_pi) == with_pi, "pi permanece intacta (não se fabrica valor)");
  // Formas opacas não são atravessadas MESMO puramente literais (segurança/inércia).
  const Expression held = hold(HoldKind::All, {add({N(1), N(2)})});
  check(evaluate_numeric(held) == held, "Hold nunca é atravessado, mesmo puro");
  check(evaluate_numeric(gamma(N(3))) == gamma(N(3)),
        "Gamma adiada (gap registrado): permanece intacta mesmo sabendo que Γ(3)=2");
  check(evaluate_numeric(pow(N(0), N(0))) == pow(N(0), N(0)),
        "0⁰ decisão adiada (gap): intacto, nada de 1 silencioso");
}

// DEC-06=B goldens estruturais dos recíprocos-açúcar: sec/csc/sech/csch são NÓS POW com
// base Fn — consequência documentada para matching/patterns é que um padrão por kind NÃO
// os vê como família própria (não existe FnKind::Sec; fn_kind() devolve None).
void test_dec06_acucar_sem_kind() {
  const Expression s = sec(X());
  const Expression c = csc(Y());
  const Expression sh = sech(X());
  const Expression ch = csch(Y());
  check(s.type() == NodeType::Pow && s.fn_kind() == FnKind::None,
        "DEC-06: sec(x) é Pow(cos x,-1) — matching por kind não distingue (gap aceito)");
  check(c == pow(sin(Y()), number(-1)) && sh == pow(cosh(X()), number(-1)) &&
            ch == pow(sinh(Y()), number(-1)),
        "DEC-06: csc/sech/csch seguem a MESMA convenção açúcar-over-reciprocal");
  // O expoente canônico é EXATAMENTE −1 ( Rational ), estável sob reconstruções.
  check(s.args()[1] == number(-1), "DEC-06: expoente do açúcar é Rational(-1) estável");
  // Recíprocos permanecem fora da piragórica quadrática: sec² não dispara regra alguma
  // (ausência honesta — só cos²/cosh²/tanh² casam na piragórica do motor).
  check(!equivalent(pow(s, number(2)), add({number(1), pow(tan(X()), number(2))})),
        "ADVERSARIAL: sec²−tan²≠1 não provado (regra circular c/ recíproco fora do lote)");
}

}  // namespace — fecha o bloco T02/COR-03
}  // namespace

// ---------------------------------------------------------------------------
// TRG-04: trig_factor (fatoração de anel sobre átomos trig) e function_expand (expansão
// real via machinery compartilhado). Dupla verificação por golden: estrutura canônica
// pinada + verificação independente (expander pelo caminho distinto ou avaliação HOST
// com tolerância 1e-10 da spec §7).
// ---------------------------------------------------------------------------
namespace {

// Avaliação no host (<cmath>) para árvores limitadas a Symbol/Add/Mul/Pow(int)/Fn trig;
// qualquer forma fora do alcance devolve NaN (o chamador trata NaN como ausência).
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
    case FnKind::Sin:   return std::sin(value);
    case FnKind::Cos:   return std::cos(value);
    case FnKind::Tan:   return std::tan(value);
    case FnKind::Sinh:  return std::sinh(value);
    case FnKind::Cosh:  return std::cosh(value);
    case FnKind::Tanh:  return std::tanh(value);
    default:            return NAN;   // especiais (gamma...) fora do alcance: honesto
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
  switch (expression.type()) {
    case NodeType::Symbol:
      return std::string(expression.symbol_identity().text()) == "x"
                 ? xv
                 : (std::string(expression.symbol_identity().text()) == "y" ? yv : NAN);
    case NodeType::Rational: {
      const auto rat = expression.rational_value();
      const double num = std::strtod(rat.numerator().to_decimal().c_str(), nullptr);
      const double den = std::strtod(rat.denominator().to_decimal().c_str(), nullptr);
      return den == 0.0 ? NAN : num / den;
    }
    case NodeType::Add: return eval_fold(expression, true, xv, yv);
    case NodeType::Mul: return eval_fold(expression, false, xv, yv);
    case NodeType::Pow:
      return eval_host_pow(expression, xv, yv);
    case NodeType::Fn: return eval_host_fn(expression, xv, yv);
    default:           return NAN;
  }
}

// Tolerância §7 para decimal/trig: 1e-10 explícito.
bool close_1e10(double got, double expected) {
  return got == got && std::fabs(got - expected) <= tol_decimal;
}

Expression trg_x2_minus_s2() { return pow(cos(X()), 2) - pow(sin(X()), 2); }

void check_trg04_factor_pins() {
  check(trig_factor(trg_x2_minus_s2()) ==
            mul({add({sin(X()), cos(X())}), add({number(-1) * sin(X()), cos(X())})}),
        "TRG-04: cos²x−sin²x = (sin x+cos x)(cos x−sin x) (diferença de quadrados)");
  check(trig_factor(mul({sin(X()), cos(X())}) + pow(sin(X()), 2)) ==
            mul({sin(X()), add({sin(X()), cos(X())})}),
        "TRG-04: sen x·cos x+sen²x = sen x·(sen x+cos x) (gcd de monômios) ");
  check(trig_factor(pow(sinh(X()), 2) - pow(cosh(X()), 2)) ==
            mul({add({sinh(X()), cosh(X())}), add({sinh(X()), number(-1) * cosh(X())})}),
        "TRG-04: senha²−cosh² = (sinh+cosh)(sinh−cosh)");
  check(trig_factor(pow(tan(X()), 2) - number(1)) ==
            mul({add({number(-1), tan(X())}), add({number(1), tan(X())})}),
        "TRG-04: tan²x−1 = (tan x−1)(tan x+1) (raiz racional ±1)");
  check(trig_factor(number(3) * (sin(X()) + cos(X()))) ==
            mul({number(3), add({sin(X()), cos(X())})}),
        "TRG-04: conteúdo de Gauss preservado: 3(sen x+cos x)");
}

void check_trg04_factor_independent() {
  const Expression source = trg_x2_minus_s2();
  check(expand(trig_factor(source)) == expand(source),
        "TRG-04 caminho distinto: expand(factor(p))==expand(p) (mesmo polinômio canônico)");
  const Expression factored = trig_factor(source);
  check(close_1e10(eval_host(factored, 0.7, 0), std::pow(std::cos(0.7), 2) - std::pow(std::sin(0.7), 2)) &&
            close_1e10(eval_host(factored, 1.9, 0), std::pow(std::cos(1.9), 2) - std::pow(std::sin(1.9), 2)),
        "TRG-04 host 1e-10: cos²−sen² fatorado bate com std trig em x=0.7 e 1.9");
  // Identidade por caminho Distinto: senha²−cosh² = −1 (definição cosh²−senha²=1):
  const Expression hyperbolic = trig_factor(pow(sinh(X()), 2) - pow(cosh(X()), 2));
  check(close_1e10(eval_host(hyperbolic, 1.1, 0), -1.0) &&
            close_1e10(eval_host(hyperbolic, -2.5, 0), -1.0),
        "TRG-04 identidade distinta: o produto fatorado vale −1 em dois pontos (cosh²−sinh²=1)");
}

void check_trg04_factor_adversarial() {
  const Expression sum = sin(X()) + cos(X());
  check(trig_factor(sum) == sum, "TRG-04 ausencia: sen x+cos x é irredutível -> fiel");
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
}

void check_trg04_contrast_product_vs_collapse() {
  // ARBITRAGEM registrada (decisão A): a forma sai como PRODUTO de anel e NÃO colapsa.
  // O colapso de ângulo-duplo tem porta estabelecida em simplify/trig_reduce/refine;
  // trig_factor não cria segunda porta para a mesma identidade (documentado no código).
  check(trig_factor(trg_x2_minus_s2()) != number(-1) * cos(number(2) * X()),
        "TRG-04 arbitrado A: cos²−sen² sai como PRODUTO, nunca como −cos 2x nesta porta");
  check(trig_reduce(pow(sin(X()), 2)) ==
            mul({rational(1, 2), add({number(1), number(-1) * cos(number(2) * X())})}),
        "referência: o colapso de ângulo-duplo vive estabelecido em trig_reduce");
}

void check_trg04_function_expand_pins() {
  const Expression product = sin(add({X(), Y()})) * cos(add({X(), Y()}));
  check(function_expand(product) ==
            add({mul({number(-1), sin(X()), pow(sin(Y()), 2), cos(X())}),
                 mul({sin(X()), cos(X()), pow(cos(Y()), 2)}),
                 mul({number(-1), pow(sin(X()), 2), sin(Y()), cos(Y())}),
                 mul({sin(Y()), pow(cos(X()), 2), cos(Y())})}),
        "TRG-04: sen(x+y)·cos(x+y) expande por fórmulas de adição + distribuição");
  check(function_expand(sin(add({X(), Y()}))) ==
            add({mul({sin(X()), cos(Y())}), mul({sin(Y()), cos(X())})}),
        "TRG-04: sen(x+y) = sen x cos y + cos x sen y via machinery local");
  check(function_expand(pow(cos(X()) + sin(X()), 2)) ==
            add({mul({number(2), sin(X()), cos(X())}), pow(sin(X()), 2), pow(cos(X()), 2)}),
        "TRG-04: (cos x+sen x)² distribui sobre a forma expandida");
}

void check_trg04_function_expand_independent() {
  const Expression product = sin(add({X(), Y()})) * cos(add({X(), Y()}));
  const double got = eval_host(function_expand(product), 0.3, 0.7);
  check(close_1e10(got, std::sin(1.0) * std::cos(1.0)),
        "TRG-04 host 1e-10: sen(1)·cos(1) bate com a expansão em (x,y)=(0.3,0.7)");
  const double square = eval_host(function_expand(pow(cos(X()) + sin(X()), 2)), 0.4, 0);
  const double host_square = std::pow(std::cos(0.4) + std::sin(0.4), 2);
  check(close_1e10(square, host_square),
        "TRG-04 host 1e-10: (cos+sen)² expandido bate com o host em x=0.4");
}

void check_trg04_function_expand_adversarial() {
  check(function_expand(gamma(X())) == gamma(X()),
        "TRG-04 ausencia: especiais permanecem fiéis (sem tabela pronta nem palpite)");
  const Expression quad = pow(X(), 2) - pow(Y(), 2);
  check(function_expand(quad) == quad,
        "TRG-04 gate: sem superfície trig a expansão fica fiel (distribuição genérica não é contrato aqui)");
  const Expression root = sqrt(sin(X()));
  check(function_expand(root) == root,
        "TRG-04 ausencia: sqrt(sin x) fora do domínio polynomial -> intacto");
  const Expression symbolic = pow(mul({sin(X()), cos(X())}), symbol("a"));
  check(function_expand(symbolic) == symbolic,
        "TRG-04 adversarial DEC-09: expoente simbólico NÃO se expande sem hypothesis");
}

}  // namespace

void test_trg04_factor_real() {
  check_trg04_factor_pins();
  check_trg04_factor_independent();
}

void test_trg04_factor_adversarial() {
  check_trg04_factor_adversarial();
  check_trg04_contrast_product_vs_collapse();
}

void test_trg04_function_expand_real() {
  check_trg04_function_expand_pins();
  check_trg04_function_expand_independent();
}

void test_trg04_function_expand_adversarial() {
  check_trg04_function_expand_adversarial();
}

// ---------- COR-02: truncamento de complex_expand NÃO publica normalização parcial ---------

namespace {

// i² no fundo de uma pilha de `depth` multiplicações por x: a profundidade controla se o
// percurso alcança o nó antes do teto de 128 níveis.
Expression i_squared_under(int depth) {
  Expression inner = pow(constant("i"), number(2));
  for (int level = 0; level < depth; ++level) inner = mul({inner, X()});
  return inner;
}

// Expectativa escrita À MÃO: i² vale -1, então a pilha de n fatores é (-1)·x·…·x (montada sem
// usar complex_expand — comparação estrutural independente da operação sob teste).
Expression negative_product(int factors) {
  Expression product = number(-1);
  for (int level = 0; level < factors; ++level) product = mul({product, X()});
  return product;
}

std::size_t count_unreduced_i_squares(const Expression& expression) {
  std::size_t found = expression.type() == NodeType::Pow && expression.args().size() == 2 &&
                              expression.args()[0] == constant("i")
                          ? 1
                          : 0;
  for (const Expression& child : expression.args()) found += count_unreduced_i_squares(child);
  return found;
}

void test_cor02_complex_expand_truncamento() {
  // CONTROLE dentro do orçamento: fecha i²=-1 e devolve -x^5 EXATO (comparação estrutural).
  check(complex_expand(i_squared_under(5)) == negative_product(5),
        "COR-02 controle: dentro do orçamento complex_expand fecha i²=-1 ⇒ -x·x·x·x·x exato");
  // Oráculo independente nº2: equivalência matemática (não só forma) na pilha de 20 níveis.
  check(equivalent(complex_expand(i_squared_under(20)), negative_product(20)),
        "COR-02 controle nº2: equivalência matemática em profundidade 20 (oráculo independente)");
  check(count_unreduced_i_squares(complex_expand(i_squared_under(20))) == 0,
        "controle: nenhum i² sobrevive quando o percurso cabe no orçamento");
  // ADVERSARIAL: acima do teto o percurso é INTERROMPIDO — antes publicava a árvore com i² ainda
  // não reduzido (medido: 1 nó Pow por reduzir em profundidade 140 e 200); agora AUSÊNCIA.
  check(complex_expand(i_squared_under(140)).is_null(),
        "COR-02: cap de profundidade (140 > 128) ⇒ AUSÊNCIA, nunca subárvore por reduzir");
  check(complex_expand(i_squared_under(200)).is_null(),
        "COR-02: mesma ausência determinística em profundidade 200 (puro, C1)");
  check(complex_expand(Expression()).is_null(),
        "entrada nula segue sendo ausência (contrato pré-existente intacto)");
}

// ---------------------------------------------------------------------------
// [regressão API-trig_reduce] Recomposição de somas pós-redução: cada potência par vira
// meia-ângulo e a SOMA é recomposta via normalização canônica sobre átomos opacos, só quando
// o nó-count cai estritamente (princípio candidata-menor). Vizinhos anti-colapso-falso:
// ângulos DISTINTOS não dobram; sinais/hiperbólicas seguem as identidades corretas.
// ---------------------------------------------------------------------------

void test_trg_recomposicao_pitagorica() {
  const Expression angle = mul({number(2), X()});
  // Caso nomeado pelo usuário (demo): sin²x + cos²x fecha EXATAMENTE em 1.
  check(trig_reduce(pow(sin(X()), 2) + pow(cos(X()), 2)) == number(1),
        "API-trig_reduce: sen^2x+cos^2x recomposta em 1 EXATO");
  check(trig_reduce(pow(cos(X()), 2) - pow(sin(X()), 2)) == cos(angle),
        "API-trig_reduce: cos^2x-sen^2x recomposta em cos(2x)");
  // Hiperbólicas: as mesma regra de sinal vale (EQU-HYP família).
  check(trig_reduce(pow(sinh(X()), 2) - pow(cosh(X()), 2)) == number(-1),
        "API-trig_reduce: sinh^2x-cosh^2x recomposta em -1");
  check(trig_reduce(pow(sinh(X()), 2) + pow(cosh(X()), 2)) == cosh(angle),
        "API-trig_reduce: sinh^2x+cosh^2x recomposta em cosh(2x)");
  // Vizinho anti-colapso-falso: ângulos distintos NÃO podem dobrar em escalar.
  const Expression distinct = trig_reduce(pow(sin(X()), 2) + pow(cos(Y()), 2));
  check(distinct != number(1),
        "API-trig_reduce: angulos distintos nao colapsam (ausencia honesta, nao palpite)");
  check_dump(distinct, "add(mul(1/2,cos(mul(2,y))),mul(-1/2,cos(mul(2,x))),1)",
             "API-trig_reduce: forma recomposta canonica com os dois atomos preservados");
  // Controle: potências ISOLADAS mantêm a forma meia-ângulo pinada (recomposição so toca somas).
  check(trig_reduce(pow(sin(X()), 2)) ==
            mul({rational(1, 2), add({number(1), number(-1) * cos(angle)})}),
        "API-trig_reduce controle: sen^2x isolado permanece (1-cos2x)/2");
}

}  // namespace

// --- [SHC-093A-prep] SPECS canônico-independentes do COLAPSO-de-aritmética-complexa ------------
// Serve BOTH vencedores da arbitragem pendente (fatia-i opção-A do SHC-093 E R2/S2 do design
// SHC-103). RED próprio medido pré-spec (probe tmp/probe_shc093a.*): HOJE os Complex nodes são
// OPACOS À EXPANSÃO GERAL MESMO COM PARTES RACIONAIS — (1+i)+(1−i) NÃO fecha e
// equivalent((1+i)(1−i),2)=FALSE; com radicais idem. Esperados INDEPENDENTES por caso: fórmula
// à mão validada em python/Fraction — z=a+b√d·i ⇒ z+c̄z=2a EXATO e z·c̄z=a²+d·b² EXATO (zero
// estimativa flutuante). Marcador canônico ESPERADO-FALHAR-ATE-LAND desde o início (padrão
// instituído no fix-forward de ba34044/SHC-104): hoje imprime PENDENTE e nunca falha; no MESMO
// commit do colapso arbitrado a flag flipa e vira assert-duro automaticamente. SOME-asymptotics
// NÃO specado aqui (política-de-domínio pode preceder o colapso — fronteira S1 exp_power_rule do
// ciclo-6): limitação-known registrada no PACKAGE; casos assintóticos fora deste lote.
constexpr bool kComplexCollapseLandado = false;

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
    const Expression z = complex_number(number(c.real), make_mul({number(c.coef), sqrt(number(c.rad))}));
    const Expression conj_z = complex_conjugate(z);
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

void shc093a_prep_honestidade_enquanto_opaco() {
  group("shc093a_prep_honestidade");
  const Expression z = complex_number(number(1), sqrt(number(2)));
  const Expression sum = full_simplify(make_add({z, complex_conjugate(z)}));
  const Expression prod = make_mul({z, complex_conjugate(z)});
  // Enquanto opaco (ESTADO-intermediário sob QUALQUER rota): nenhum claim-FALSO — valores
  // ERRADOS candidatos seguem NÃO-iguais hoje E depois do land (durável entre vencedores).
  check(!equivalent(sum, number(3)) && !equivalent(prod, number(4)),
        "[SHC-093A-prep (iii)] HONESTIDADE: nenhuma publicação afirma valor-FALSO enquanto não "
        "colapsa (claim-correto ≠ claim-errado em qualquer estado)");
  // O truncamento-de-orçamento NÃO é re-pinado aqui (anti-duplicação): COR-02 já o pina no
  // cenário-irmão cor02_complex_expand_truncamento acima nesta mesma suíte — cite-o, não o reafirme.
  check(!equivalent(full_simplify(prod), make_mul({z, z})),
        "[SHC-093A-prep (iii)] produto-conjugado nunca se confunde com z·z (claim-FALSO durável)");
}

void shc093a_prep_determinismo() {
  group("shc093a_prep_determinismo");
  const Expression z = complex_number(number(2), sqrt(number(3)));
  const auto formas = [](const Expression& w) {
    return format(full_simplify(make_add({w, complex_conjugate(w)}))) + "|" +
           format(expand(make_mul({w, complex_conjugate(w)})));
  };
  const std::string primeira = formas(z);
  bool igual = true;
  for (int repeticao = 0; repeticao < 3; ++repeticao)
    igual = igual && formas(z) == primeira;
  check(igual,
      "[SHC-093A-prep (iv)] DETERMINISMO C1: chamadas repetidas → MESMAS formas (assert-duro; "
      "vale hoje e sob qualquer vencedor do colapso)");
}


static int symmath_suite_algebra_trig_structural() {
  std::cout << "SymMath " << symmath_version() << " — modulo algebra-trig-structural\n";
  scenario("transformacoes_trig", test_transformacoes_trig);
  scenario("power_e_complex", test_power_e_complex);
  scenario("complex_aritmetica_literal", test_complex_aritmetica_literal);
  scenario("complex_potencias_e_simpl", test_complex_potencias_e_simplificacao);
  scenario("complex_conjugado", test_complex_conjugado);
  scenario("complex_modulo", test_complex_modulo);
  scenario("complex_hospital_host", test_complex_hospital_host);
  scenario("partes_estruturais", test_partes_estruturais);
  scenario("comprimento_e_substituicao", test_comprimento_e_substituicao);
  scenario("avaliacao_inerte", test_avaliacao_inerte);
  scenario("avaliacao_inteiros_exatos", test_avaliacao_inteiros_exactos);
  scenario("avaliacao_fracoes_exatas", test_avaliacao_fracoes_exactas);
  scenario("avaliacao_especiais_exatos", test_avaliacao_especiais_exactos);
  scenario("avaliacao_aproximada_1e10", test_avaliacao_aproximada_1e10);
  scenario("avaliacao_promocao_sqrt", test_avaliacao_promocao_e_sqrt);
  scenario("avaliacao_ausencias", test_avaliacao_ausencias_honestas);
  scenario("avaliacao_formas_intactas", test_avaliacao_formas_intactas);
  scenario("dec06_acucar_sem_kind", test_dec06_acucar_sem_kind);
  scenario("trg04_factor_real", test_trg04_factor_real);
  scenario("trg04_factor_adversarial", test_trg04_factor_adversarial);
  scenario("trg04_function_expand_real", test_trg04_function_expand_real);
  scenario("trg04_function_expand_adversarial", test_trg04_function_expand_adversarial);
  scenario("cor02_complex_expand_truncamento", test_cor02_complex_expand_truncamento); scenario("shc093a_prep_colapso", shc093a_prep_fecho_aditivo_e_norma); scenario("shc093a_prep_honestidade", shc093a_prep_honestidade_enquanto_opaco); scenario("shc093a_prep_determinismo", shc093a_prep_determinismo);   // [SHC-093A-prep] specs junto daqui: main respeita o teto
  scenario("trg_recomposicao_pitagorica", test_trg_recomposicao_pitagorica);
  return report("algebra-trig-structural valida");
}

SYM_MATH_REGISTER("algebra_trig_structural", "algebra", symmath_suite_algebra_trig_structural)
