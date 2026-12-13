// CONV-100a — suite de conformidade derivada de docs/reference/provas_100_expressoes.md.
//
// Escopo desta fase: os casos [P] polinomiais puros e [Q] aritmetica racional literal, que o
// nucleo prova HOJE pelo equivalent() booleano publico, mais os 6 CONTROLES NEGATIVOS da spec
// (que DEVEM continuar false — contrato da casa D3/D01/D04: ausencia de prova != palpite).
// Os capitulos [R] (83-92, exige dominio DEC-01=B) e [sqrt] (93-100, exige regras de radicais
// DEC-05) NAO sao implementados aqui: ficam como ausencias honestas documentadas no fim do
// arquivo, nunca como assert TRUE aspiracional.
//
// Tolerancia: ZERO em todo o modulo. O nucleo e EXATO ate a fronteira opt-in de double (D7),
// entao racionais sao comparados por canonicalizacao exata e os decimais da spec entram como
// fracao literal (item 25 e teste de honestidade numerica — ver comentario no proprio caso).
#include "../harness.hpp"

#include <string>

using namespace symmath;
using namespace symmath::testing;

namespace {

// Asercao positiva: a spec garante que o motor PROVA esta igualdade hoje.
void proves(int id, const char* tag, const Expression& lhs, const Expression& rhs) {
  check(equivalent(lhs, rhs),
        "prova #" + std::to_string(id) + " [" + tag + "] " + format(lhs) + " == " + format(rhs));
}

// Asercao negativa: controle da spec — o motor nao tem prova e deve dizer false.
void refuses(const char* id, const Expression& lhs, const Expression& rhs) {
  check(!equivalent(lhs, rhs),
        std::string("controle #") + id + " " + format(lhs) + " != " + format(rhs));
}

Expression power(const Expression& base, long long exponent) { return pow(base, number(exponent)); }

// Simbolos usados pelos capaitulos aplicados (identidades de usuario comuns).
const Expression Z = symbol("z");
const Expression AA = symbol("a");
const Expression BB = symbol("b");
const Expression RR = symbol("r");
const Expression TT = symbol("t");
const Expression X1 = symbol("x1");
const Expression X2 = symbol("x2");

// Cap. 1.9 itens 1-15: propriedades dos reais (anel comutativo puro).
void real_properties() {
  const Expression x = X(), y = Y();
  proves(1, "P", x * y - y * x, number(0));     // comutatividade da multiplicacao
  proves(2, "P", x + y, y + x);                 // comutatividade da adicao
  proves(3, "P", x * y, y * x);
  proves(4, "P", (x + y) + Z, x + (y + Z));     // associatividade da adicao
  proves(5, "P", (x * y) * Z, x * (y * Z));     // associatividade da multiplicacao
  proves(6, "P", x * (y + Z), x * y + x * Z);   // distributiva a esquerda
  proves(7, "P", (x + y) * Z, x * Z + y * Z);   // distributiva a direita
  proves(8, "P", x + number(0), x);             // elemento neutro da adicao
  proves(9, "P", x * N(1), x);                  // elemento neutro da multiplicacao
  proves(10, "P", x + (-x), number(0));         // inversao aditiva
  proves(11, "P", x * number(0), number(0));    // anulamento
  proves(12, "P", -(-x), x);                    // involucao do sinal
  proves(13, "P", -(x + y), (-x) - y);          // sinal sobre soma
  proves(14, "P", -(x - y), y - x);             // sinal sobre diferenca
  proves(15, "P", N(-1) * x, -x);               // (-1)*x ≡ -x
}

// Cap. 1 itens 16-25: aritmetica literal EXATA em Q (fracoes por construcao, sem double).
void rational_arithmetic_first_half() {
  proves(16, "Q", rational(1, 2) + rational(1, 3), rational(5, 6));
  proves(17, "Q", rational(3, 4) - rational(1, 6), rational(7, 12));
  proves(18, "Q", rational(2, 3) * rational(9, 10), rational(3, 5));
  proves(20, "Q", N(-3) * N(-4), N(12));        // produto de inteiros negativos
  proves(21, "Q", N(-5) + N(8), N(3));
  proves(22, "Q", power(N(-2), 3), N(-8));      // potencia de base negativa, expoente impar
  proves(24, "Q", power(N(2), 3) * power(N(2), 4), power(N(2), 7));  // mesma base: expoentes somam
}

// Itens 19 e 23 (divisao literal / expoente negativo): antes desta fase os dois devolviam false
// (pow(b,-1) nao era canonicizavel); depois do fold de pow(literal, inteiro) em poly_canon provam —
// aritmetica exata em Q, SEM hipotese de dominio (decisao registrada pelo orquestrador).
void rational_arithmetic_second_half() {
  proves(19, "Q", rational(1, 2) / rational(3, 4), rational(2, 3));   // divisao de fracoes
  proves(23, "Q", power(N(2), -3), rational(1, 8));                   // expoente negativo literal
  proves(25, "Q", rational(1, 10) + rational(2, 10), rational(3, 10));
  // #25 e teste de HONESTIDADE NUMERICA: 0.1+0.2==0.3 e VERDADEIRO porque o nucleo guarda Q exato
  // (1/10 + 2/10 = 3/10 normalizado). Em double daria falso — e core_numbers_test ja asseriu isso
  // para Numeric (~0.1 + ~0.2 != ~0.3). Aqui nao ha arredondamento nenhum: tolerancia zero.
  check(!equivalent(approximate(Numeric{0.1}) + approximate(Numeric{0.2}),
                    approximate(Numeric{0.3})),
        "#25 lado oposto: na fronteira aproximada (Numeric/double) a igualdade NAO e provada");
}

// Cap. 2 e 3 itens 26-31: distributiva e termos semelhantes (parte 1).
void distributive_terms_first_half() {
  const Expression x = X();
  proves(26, "P", N(2) * (x + N(3)), N(2) * x + N(6));
  proves(27, "P", N(3) * (N(2) * x - N(1)) - N(6) * x, N(-3));
  proves(28, "P", (x + N(1)) + (x - N(1)), N(2) * x);
  proves(29, "P", N(5) * (x - N(2)) - N(3) * (x - N(2)), N(2) * x - N(4));
  proves(30, "P", N(4) * (x + N(2)) - N(2) * (x - N(1)), N(2) * x + N(10));
  proves(31, "P", N(-3) * (x - N(4)), N(-3) * x + N(12));
}

// Cap. 2 e 3 itens 32-35: distributiva e termos semelhantes (parte 2).
void distributive_terms_second_half() {
  const Expression x = X();
  proves(32, "P", N(2) * (N(3) * x + N(1)) + N(4) * (x - N(2)), N(10) * x - N(6));
  proves(33, "P", N(7) * x - N(3) * (x + N(1)), N(4) * x - N(3));
  proves(34, "P", x + x + x, N(3) * x);
  proves(35, "P", N(2) * (AA + BB) - N(2) * BB, N(2) * AA);
}

// Cap. 6 itens 36-40: produtos notaveis basicos.
void polynomial_products_first_half() {
  const Expression x = X(), y = Y();
  proves(36, "P", (x + N(1)) * (x - N(1)), power(x, 2) - N(1));    // diferenca de quadrados
  proves(37, "P", power(x + y, 2), power(x, 2) + N(2) * x * y + power(y, 2));
  proves(38, "P", power(x - y, 2), power(x, 2) - N(2) * x * y + power(y, 2));
  proves(39, "P", (x + N(2)) * (x + N(3)), power(x, 2) + N(5) * x + N(6));
  proves(40, "P", (N(2) * x + N(1)) * (x - N(3)),
        N(2) * power(x, 2) - N(5) * x - N(3));
}

// Cap. 6 itens 41-45: cubos, telescópio e trinômio ao quadrado.
void polynomial_products_second_half() {
  const Expression x = X(), y = Y();
  proves(41, "P", power(x + N(1), 3),
        power(x, 3) + N(3) * power(x, 2) + N(3) * x + N(1));       // binomio ao cubo
  proves(42, "P", power(x - N(1), 3),
        power(x, 3) - N(3) * power(x, 2) + N(3) * x - N(1));
  proves(43, "P", (power(x, 2) + x + N(1)) * (x - N(1)), power(x, 3) - N(1));  // telescopico
  proves(44, "P", (AA + BB) * (power(AA, 2) - AA * BB + power(BB, 2)), power(AA, 3) + power(BB, 3));
  proves(45, "P", power(x + y + Z, 2),
        power(x, 2) + power(y, 2) + power(Z, 2)
            + N(2) * x * y + N(2) * x * Z + N(2) * y * Z);
}

// Cap. 6 itens 46-51: combinacao de coeficientes e leis de expoentes.
void polynomial_powers_and_combinations() {
  const Expression x = X(), y = Y();
  proves(46, "P", (power(x, 2) + N(3) * x - N(2)) + (N(2) * power(x, 2) - x + N(5)),
        N(3) * power(x, 2) + N(2) * x + N(3));
  proves(47, "P", (N(5) * power(x, 2) - N(3) * x + N(1)) - (N(2) * power(x, 2) + x - N(4)),
        N(3) * power(x, 2) - N(4) * x + N(5));
  proves(48, "P", power(x, 2) * power(x, 3), power(x, 5));         // x^2 * x^3 = x^5
  proves(49, "P", power(power(x, 2), 3), power(x, 6));             // (x^2)^3 = x^6
  proves(50, "P", power(x * y, 3), power(x, 3) * power(y, 3));     // (xy)^3 = x^3 y^3
  proves(51, "P", power(N(2) * x, 4), N(16) * power(x, 4));        // coeficiente elevado
}

// Cap. 6 itens 52-55: diferencas de quadrados e produto linear triplo.
void polynomial_difference_squares() {
  const Expression x = X(), y = Y();
  proves(52, "P", power(x + N(2), 2) - power(x - N(2), 2), N(8) * x);
  proves(53, "P", power(x + y, 2) - power(x - y, 2), N(4) * x * y);
  proves(54, "P", (x + N(1)) * (x + N(2)) * (x + N(3)),
        power(x, 3) + N(6) * power(x, 2) + N(11) * x + N(6));
  proves(55, "P", (power(x, 2) - N(1)) * (power(x, 2) + N(1)), power(x, 4) - N(1));
}

// Cap. 7 itens 56-63: forma fatorada == expandida (quadrados, soma e diferenca de cubos).
void factorization_small() {
  const Expression x = X();
  proves(56, "P", power(x, 2) + N(5) * x + N(6), (x + N(2)) * (x + N(3)));
  proves(57, "P", power(x, 2) + x - N(12), (x + N(4)) * (x - N(3)));
  proves(58, "P", N(2) * power(x, 2) + N(7) * x + N(3),
        (N(2) * x + N(1)) * (x + N(3)));                           // lider composto
  proves(59, "P", N(6) * power(x, 2) - N(5) * x - N(6),
        (N(2) * x - N(3)) * (N(3) * x + N(2)));
  proves(60, "P", power(x, 2) - N(49), (x - N(7)) * (x + N(7)));
  proves(61, "P", N(4) * power(x, 2) - N(12) * x + N(9), power(N(2) * x - N(3), 2));
  proves(62, "P", power(x, 3) + N(8), (x + N(2)) * (power(x, 2) - N(2) * x + N(4)));
  proves(63, "P", N(8) * power(x, 3) + N(1),
        (N(2) * x + N(1)) * (N(4) * power(x, 2) - N(2) * x + N(1)));
}

// Cap. 7 itens 64-70: fatoracoes compostas e por agrupamento.
void factorization_composed() {
  const Expression x = X(), y = Y();
  proves(64, "P", power(x, 4) - N(16),
        (x - N(2)) * (x + N(2)) * (power(x, 2) + N(4)));
  proves(65, "P", N(6) * power(x, 2) + N(9) * x, N(3) * x * (N(2) * x + N(3)));  // fator comum
  proves(66, "P", power(x, 3) + N(2) * power(x, 2) + N(3) * x + N(6),
        (x + N(2)) * (power(x, 2) + N(3)));                          // agrupamento simples
  proves(67, "P", x * y + N(2) * x + N(3) * y + N(6), (x + N(3)) * (y + N(2)));  // bilinear
  proves(68, "P", power(x, 4) - N(5) * power(x, 2) + N(4),
        (x - N(1)) * (x + N(1)) * (x - N(2)) * (x + N(2)));         // quartica biquadrada
  proves(69, "P", N(2) * power(x, 3) - N(8) * x,
        N(2) * x * (x - N(2)) * (x + N(2)));                        // fator comum + diferenca
  proves(70, "P", power(x + y, 2) - N(9), (x + y - N(3)) * (x + y + N(3)));
}

// Cap. 3 a 5 itens 71-75 e 77-78: retas, eliminacao e aplicacoes.
void applications() {
  const Expression x = X(), y = Y();
  proves(71, "P", y - N(3) - N(2) * (x - N(1)), y - N(2) * x - N(1));   // ponto-inclinacao
  proves(72, "P", (N(2) * x + N(3) * y) - N(2) * (x + y), y);           // eliminacao de x
  proves(73, "P", N(2) * (x + y) + (x - y), N(3) * x + y);
  proves(74, "P", N(3) * (N(2) * y + N(1)) - N(2) * y, N(4) * y + N(3));
  proves(75, "P", power(AA + BB, 2) - N(2) * AA * BB, power(AA, 2) + power(BB, 2));  // Pitagoras
  proves(77, "P", (RR + N(2)) * TT - RR * TT, N(2) * TT);              // movimento uniforme
  proves(78, "P", power(X1 - X2, 2), power(X2 - X1, 2));               // distancia simetrica
}

// Item 76 (mistura): coeficientes racionais literais, tudo em Q exato.
void mixture_problem() {
  const Expression x = X();
  proves(76, "P", rational(1, 4) * x + rational(1, 10) * (N(100) - x),
        rational(3, 20) * x + N(10));
}

// Cap. 10 itens 79-82: completar quadrado (forma canonica vs forma de vertice).
void completing_square() {
  const Expression x = X();
  proves(79, "P", power(x, 2) + N(6) * x + N(5), power(x + N(3), 2) - N(4));
  proves(80, "P", power(x, 2) - N(8) * x + N(3), power(x - N(4), 2) - N(13));
  proves(81, "P", N(2) * power(x, 2) + N(4) * x + N(5),
        N(2) * power(x + N(1), 2) + N(3));
  // #82 e o caso GENERICO com b simbolico: as fracoes 1/2 e 1/4 chegam como pow(literal,-1) dentro de
  // mul(), e so provam porque o fold de base literal fecha esse caminho.
  proves(82, "P", power(x, 2) + BB * x, power(x + BB / N(2), 2) - power(BB, 2) / N(4));
}

// Controles negativos da spec: sem hipotese nada e provado (D3 — ausencia != palpite).
void negative_controls_without_hypotheses() {
  const Expression x = X(), y = Y();
  refuses("D01", x / x, N(1));                          // x/x so vale com x != 0
  refuses("D04", N(0) * (N(1) / x), N(0));              // 0*(1/x) nao e 0 sem dominio
  refuses("-", power(x + y, 2), power(x, 2) + power(y, 2));   // linearidade falsa do quadrado
  refuses("-", sqrt(power(x, 2)), x);                   // falta hipotese x >= 0
  refuses("-", power(sqrt(x), 2), x);                   // falta hipotese x >= 0
  refuses("-", power(x, 2), x);                         // identidade falsa (so vale em {0,1})
}

// AUSÊNCIAS HONESTAS (nao assertivas): capitulos [R] e [sqrt] dependem de decisoes pendentes.
// [R] 83-92 (funcoes racionais) exigem dominio/explicitacao de nonzero (DEC-01 opcao B); hoje o
// equivalent() booleano devolve false por contrato — ver controles D01/D04 acima, que sao exatamente
// os itens 83-86 da spec SEM a condicao. Cobertura proper: agenda CONV-100b.
// [sqrt] 93-100 (radicais) exige regra de radicais + hipoteses (DEC-05): sqrt(n) e construido como
// pow(n, 1/2) (src/core/expression.cpp:378) e poly_canon recusa expoente nao-inteiro-nao-negativo
// (src/internal/poly_canon.cpp, pow_normalized/rat_is_nonneg_integer), portanto o atom permanece
// opaco e equivalent() retorna false para todos. Cobertura proper: agenda CONV-100c.
//
// Este bloco NAO emite verificacoes de proposito: um check(true) seria cobertura fingida, e asserir
// o comportamento atual documentaria ausencia como se fosse contrato matemático. A evidencia de que
// os capitulos continuam nao provados vive nos controles D01/D04 acima (itens 83-86 sem condicao).
void documented_absences() { group("Ausencias documentadas [R]/[sqrt] - fora desta fase"); }

}  // namespace

int main() {
  scenario("1.9 propriedades dos reais [P]", real_properties);
  scenario("Cap.1 aritmetica literal [Q]", rational_arithmetic_first_half);
  scenario("Cap.1 aritmetica literal [Q] item 25", rational_arithmetic_second_half);
  scenario("Cap.2-3 distributiva I [P]", distributive_terms_first_half);
  scenario("Cap.2-3 distributiva II [P]", distributive_terms_second_half);
  scenario("Cap.6 polinominos I [P]", polynomial_products_first_half);
  scenario("Cap.6 polinominos II [P]", polynomial_products_second_half);
  scenario("Cap.6 expoentes I [P]", polynomial_powers_and_combinations);
  scenario("Cap.6 diferencas de quadrados [P]", polynomial_difference_squares);
  scenario("Cap.7 fatoracao I [P]", factorization_small);
  scenario("Cap.7 fatoracao II [P]", factorization_composed);
  scenario("Cap.3-5 aplicacoes [P]", applications);
  scenario("Cap.3-5 mistura [P]", mixture_problem);
  scenario("Cap.10 completar quadrado [P]", completing_square);
  scenario("Controles negativos (spec)", negative_controls_without_hypotheses);
  documented_absences();
  return report("OK: 100-expressoes conv100a ([P]+[Q]+negativos) verde");
}