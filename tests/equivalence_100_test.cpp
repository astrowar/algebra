// CONV-100a/100b — suite de conformidade derivada de docs/reference/provas_100_expressoes.md.
//
// Escopo: os casos [P] polinomiais puros e [Q] aritmetica racional literal, que o
// nucleo prova HOJE pelo equivalent() booleano publico, mais os 6 CONTROLES NEGATIVOS da spec
// (que DEVEM continuar false — contrato da casa D3/D01/D04: ausencia de prova != palpite).
// Os capitulos [R] (83-92, funcoes racionais) sao cobertos pela fase CONV-100b via canal
// DEC-01=B rational_equivalent (GuardedExpression + Assumptions Nonzero): cada item tem dupla
// verificacao — (i) prova guardada com as condicoes do polo conferidas explicitamente e
// (ii) avaliacao exata em pontos racionais definidos (tolerancia zero). O equivalent() BOOL
// segue false para esses itens por contrato D01/D04 e isso fica pinado como contraste no
// proprio cenario. Os capitulo [sqrt] (93-100, exige regras de radicais DEC-05) continuam
// ausencias honestas documentadas no fim do arquivo, nunca assert TRUE aspiracional.
//
// Tolerancia: ZERO em todo o modulo. O nucleo e EXATO ate a fronteira opt-in de double (D7),
// entao racionais sao comparados por canonicalizacao exata e os decimais da spec entram como
// fracao literal (item 25 e teste de honestidade numerica — ver comentario no proprio caso).
#include "harness.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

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

// ============================================================================
// CONV-100b — Cap. 8 itens 83-92 [R]: funcoes racionais via canal DEC-01=B
// rational_equivalent (include/symmath/algebra/rational.hpp). Dupla verificacao
// obrigatoria por item: (i) prova guardada TRUE com as condicoes Nonzero do polo
// conferidas EXPLICITAMENTE no conteudo de GuardedExpression.conditions; (ii)
// avaliacao exata em pontos racionais onde ambos os lados sao definidos
// (tolerancia zero, mission §7 — aritmetica de Integer arbitrario).
// O equivalent() BOOL segue false para todos estes itens (contrato D01/D04,
// pinado em core_integrity_test); o contraste e fixado no proprio helper.
// ============================================================================

using Pt = std::map<std::string, Rational>;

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

// Igualdade NUMERICA exata em cada ponto: qualquer lado nao avaliável reprova
// (tolerância zero — mission §7, racional exato).
void check_pointwise(const Expression& left, const Expression& right,
                     const std::vector<Pt>& points, const std::string& description) {
  bool ok = true;
  for (const auto& point : points) {
    const auto lv = evaluate_exact(left, point);
    const auto rv = evaluate_exact(right, point);
    ok = ok && lv && rv && *lv == *rv;
  }
  check(ok, description);
}

Pt pt_x(long long v) { return {{"x", Rational(v)}}; }
Pt pt_xy(long long xv, long long yv) {
  return {{"x", Rational(xv)}, {"y", Rational(yv)}};
}
std::vector<Pt> points_x(std::initializer_list<long long> values) {
  std::vector<Pt> result;
  for (long long value : values) result.push_back(pt_x(value));
  return result;
}

// Prova um item [R] da spec: canal guardado + condicoes do polo conferidas uma a uma +
// contraste BOOL D01/D04 + segunda verificacao por avaliacao exata nos pontos definidos.
void proves_R(int id, const char* spec_condition, const Expression& lhs, const Expression& rhs,
              const std::vector<Expression>& required_nonzero, const std::vector<Pt>& points) {
  const auto guarded = rational_equivalent(lhs, rhs);
  const std::string base = "prova #" + std::to_string(id) + " [R] " + format(lhs) +
                           " == " + format(rhs) + ": ";
  check(guarded.has_value(), base + "TRUE pelo canal racional-guardado (DEC-01=B)");
  for (const Expression& pole : required_nonzero)
    check(guarded && guarded->conditions.has_nonzero(pole),
          base + "condicao publicada explicitamente: Nonzero(" + format(pole) + ") " +
              spec_condition);
  check(!equivalent(lhs, rhs),
        base + "contraste fixado: equivalent() BOOL permanece false por contrato D01/D04");
  check_pointwise(lhs, rhs, points,
                  base + "verificacao independente: avaliacao exata em pontos racionais "
                         "definidos (tolerancia zero)");
}

// Cap. 8 itens 83-84: cancelamento direto e diferenca de quadrados com polo publicado.
void rational_cancellation_83_84() {
  const Expression x = X();
  // #83 [x≠0]: x/x ≡ 1 sob Nonzero(x) — mesma fronteira que o controle negativo D01 sem condicao.
  proves_R(83, "[x≠0]", x / x, N(1), {X()}, points_x({2, -3, 7}));
  // #84 [x≠1]: (x^2-1)/(x-1) ≡ x+1 — o polo SIMBOLICO x-1 (nao x) e a condicao publicada.
  proves_R(84, "[x≠1]", (power(x, 2) - N(1)) / (x - N(1)), x + N(1),
           {X() - N(1)}, points_x({5, -4, 2, 3}));
}

// Cap. 8 itens 86-87: expoentes com cancelar de grau e trinomio fatoravel.
void rational_exponent_and_factor_86_87() {
  const Expression x = X();
  // #86 [x≠0]: o motor publica Nonzero(x^2) — restricao literal do denominador,
  // equivalente a x≠0 em R mas SEM inferencia (assumptions sao declaracao direta, sem motor).
  proves_R(86, "[x≠0] (publicada como Nonzero(x^2), forma literal do denominador)",
           power(x, 5) / power(x, 2), power(x, 3), {power(X(), 2)}, points_x({2, -3, 4, 1}));
  // #87 [x≠-2]: x^2+5x+6 = (x+2)(x+3); o polo e exatamente o denominador simbolico x+2.
  proves_R(87, "[x≠-2]", (power(x, 2) + N(5) * x + N(6)) / (x + N(2)), x + N(3),
           {X() + N(2)}, points_x({1, -1, 0, 5}));
}

// Cap. 8 itens 85 e 88: combinacao de recíprocos (soma e diferenca) sobre xy.
void rational_reciprocal_sums_85_88() {
  const Expression x = X(), y = Y();
  // #85 [x≠0,y≠0]: além das duas premissas o canal publica Nonzero(x*y) — sombreada pelas
  // duas (xy≠0 segue de x≠0 ∧ y≠0, mas sem inferencia o motor publica a restricao literal).
  const std::vector<Pt> xy_points = {pt_xy(2, 3), pt_xy(-5, 2), pt_xy(1, 7), pt_xy(3, -4)};
  proves_R(85, "[x≠0,y≠0]", number(1) / x + number(1) / y, (x + y) / (x * y),
           {X(), Y(), X() * Y()}, xy_points);
  // #88 [x≠0,y≠0]: mesma familia, lado direito (y-x)/(xy) — diferenca dos recíprocos.
  proves_R(88, "[x≠0,y≠0]", number(1) / x - number(1) / y, (y - x) / (x * y),
           {X(), Y(), X() * Y()}, xy_points);
}

// Cap. 8 item 89: divisao de fracoes simbolicas — o canal publica a restricao literal de
// CADA denominador sintatico: Nonzero(b), Nonzero(c/d), Nonzero(d) e Nonzero(b*c).
// A spec pede [b,c,d≠0]: c entra via Nonzero(c/d) ∧ Nonzero(d) (nao ha inferencia c≠0),
// o que basta para soundness no dominio comum — documentado, nao e gap.
void rational_fraction_division_89() {
  const Expression a = AA, b = BB, c = symbol("c"), d = symbol("d");
  const auto q = [](long long av, long long bv, long long cv, long long dv) {
    return Pt{{"a", Rational(av)}, {"b", Rational(bv)}, {"c", Rational(cv)}, {"d", Rational(dv)}};
  };
  proves_R(89, "[b,c,d≠0] (canal publica b, d, c/d e b*c)", (a / b) / (c / d),
           (a * d) / (b * c), {BB, symbol("d"), symbol("c") / symbol("d"), BB * symbol("c")},
           {q(1, 2, 3, 4), q(-1, 2, -3, 4), q(5, 1, 2, -2), q(3, -2, 4, 5)});
}

// Cap. 8 itens 90-91: produto de polos (x²-1=(x-1)(x+1)) e composto 1±1/x — o canal
// publica cada denominador sintatico de ambos os lados, sem inferência entre eles.
void rational_pole_products_90_91() {
  const Expression x = X(), one = N(1);
  // #90 [x≠±1]: publica Nonzero(x-1), Nonzero(x+1) E Nonzero(x^2-1) (denominador literal do
  // lado direito) — cobertura completa do par de polos exigido pela spec.
  proves_R(90, "[x≠±1]", one / (x - one) + one / (x + one),
           N(2) * x / (power(x, 2) - one),
           {X() - one, X() + one, power(X(), 2) - one}, points_x({2, 5, -3, 4}));
  // #91 [x≠0,x≠1]: publica Nonzero(x), Nonzero(1-1/x) e Nonzero(x-1) — o denominador
  // composto 1-1/x≠0 é a fronteira real da divisão externa; a spec pede x≠0 e x≠1 cobertos.
  proves_R(91, "[x≠0,x≠1]", (one + one / x) / (one - one / x),
           (x + one) / (x - one),
           {X(), one - one / X(), X() - one}, points_x({2, -3, 5, 7}));
}

// Cap. 8 item 92: denominador quadrado perfeito x^2+4x+4=(x+2)^2 — o canal prova sem
// precisar fatorar: publica Nonzero(x^2+4x+4) E Nonzero(x+2) (restricoes literais dos dois
// lados), e [x≠-2] esta coberto pela restricao do denominador simples x+2.
void rational_perfect_square_denominator_92() {
  const Expression x = X(), two = N(2), four = N(4);
  proves_R(92, "[x≠-2] (canal publica x^2+4x+4 e x+2)",
           (power(x, 2) - four) / (power(x, 2) + four * x + four),
           (x - two) / (x + two),
           {power(X(), 2) + four * X() + four, X() + two}, points_x({0, 1, 5, -3, 2}));
}

// CONTROLES NEGATIVOS que DEVEM permanecer apos CONV-100b: a porta BOOL estrita continua
// intacta (D01/D04), e o comportamento HONESTO do canal guardado SEM premissa publica do
// chamador e registrado aqui: ele NAO devolve nullopt para x/x — publica Nonzero(x)
// automaticamente a partir do denominador sintatico (contrato de dominio do header
// rational.hpp: premissas dadas ∪ restricoes dos denominadores, dedup). Nada foi ajustado
// para forcar verde: este eh o comportamento observado e pinado.
void rational_controls_without_premise() {
  const Expression x = X(), zero = N(0);
  check(!equivalent(x / x, N(1)),
        "controle negativo preservado: equivalent(x/x, 1) BOOL = false (D01, contrato estrito)");
  check(!equivalent(zero * (N(1) / x), zero),
        "controle negativo preservado: equivalent(0*(1/x), 0) BOOL = false (D04)");
  const auto auto_cond = rational_equivalent(x / x, N(1));
  check(auto_cond && auto_cond->conditions.has_nonzero(X()),
        "sem premissa pública: rational_equivalent(x/x,1) NOT nullopt — publica Nonzero(x) "
        "automaticamente (comportamento honesto documentado, DEC-01=B)");
  const auto auto_d04 = rational_equivalent(zero * (N(1) / x), zero);
  check(auto_d04 && auto_d04->conditions.has_nonzero(X()),
        "sem premissa pública: rational_equivalent(0*(1/x),0) também expõe Nonzero(x) — "
        "o domínio nunca some silenciosamente (D04 no canal guardado)");
}

// AUSÊNCIAS HONESTAS (nao assertivas): o capitulo [sqrt] depende de decisao pendente.
// [sqrt] 93-100 (radicais) exige regra de radicais + hipoteses (DEC-05): sqrt(n) e construido como
// pow(n, 1/2) (src/core/expression.cpp:378) e poly_canon recusa expoente nao-inteiro-nao-negativo
// (src/internal/poly_canon.cpp, pow_normalized/rat_is_nonneg_integer), portanto o atom permanece
// opaco e equivalent() retorna false para todos. Cobertura proper: agenda CONV-100c.
// (Os items [R] 83-92 sairam deste bloco na fase CONV-100b: agora sao provados pelo canal
// guarded rational_equivalent — ver cenarios "Cap.8 racionais ..." acima.)
//
// Este bloco NAO emite verificacoes de proposito: um check(true) seria cobertura fingida, e asserir
// o comportamento atual documentaria ausencia como se fosse contrato matemático. A evidencia de que
// o capitulo continua nao provado vive nos controles sqrt sem hipotese acima.
void documented_absences() { group("ausencias_documentadas_sqrt_fora_desta_fase"); }

// [ABSTRACT] Funções abstratas (Fase 1, docs/TODO.md §DEC QV2-7..10): identidade por nome é
// INJETIVA na equivalência — f≠g e f(x)≠f(y) como átomos; a fusão f+f→2f já vale hoje.
void abstract_function_identity_goldens() {
  const Identifier f{"f"}, g{"g"};
  const Expression fx = custom_function(f, {X()});
  const Expression gx = custom_function(g, {X()});
  const Expression fy = custom_function(f, {Y()});
  check(!equivalent(fx, gx), "[ABSTRACT] T8: equivalent(f(x), g(x)) = false — nomes distintos");
  check(!equivalent(fx, fy), "[ABSTRACT] T9: equivalent(f(x), f(y)) = false — args distintos");
  check(equivalent(add({fx, fx}), mul({N(2), fx})),
        "[ABSTRACT] canon: f(x)+f(x) ≡ 2·f(x) — chave de átomo injetiva permite fusão");
  check(!equivalent(mul({fx, fy}), pow(fx, N(2))),
        "[ABSTRACT] canon: f(x)·f(y) NÃO colapsa em f(x)² (átomos opacos distintos)");
}

}  // namespace

// --- [PREP-mesa SHC-171] Paridade-divergente dos comparadores canônicos p/ payload ±0.0 --------
// Medido pelo auditor c30 (tmp/briefs/reports/shc_cycle_030_core_foundation_map.md §Técnica-1) e
// REPRODUZIDO por mim antes deste pin (§7, tmp/exec-prep/repro_all.cpp lib-pristina):
// expr_equal(approx(+0.0), approx(−0.0))=FALS (bits distintos, expression.cpp:434) MAS
// structural_order=0 (compare_double declara "+0.0 e −0.0 continuam iguais", equivalence.cpp).
// O header equivalence.hpp:52-54 PROMETE o acoplamento "'mesma árvore?' responde junto com
// structural_order==0" — para este par o acoplamento FALHA: consumidores-keyed-por-order fundem
// ±0 (uso-declarado: candidate_forms/dedup); keyed-por-== mantém ambos. Insumo-SHC-100-canon-(c).
// Protocolo-de-flip: vencedor-A (alinhar compare_double-a-bits OU normalizar ±0) ⇒ flag=true e a
// propriedade-consistente abaixo vira assert-duro; vencedor-B (declarar-exceção-no-header) ⇒ flag
// true + SUBSTITUIR a condição pela divergência-DECLARADA e mover a nota-contratual para
// equivalence.hpp (flag-sozinha não basta — registrado honestamente aqui).
constexpr bool kShc171ParidadeLandada = false;

void shc171_prep_paridade_payload_numericico() {
  group("shc171prep_paridade_payload");
  const Expression pz = approximate(Numeric{0.0});
  const Expression nz = approximate(Numeric{-0.0});
  const bool equal_now = expr_equal(pz, nz);
  const bool ordered_together = structural_order(pz, nz) == 0;
  if (!kShc171ParidadeLandada) {
    check(!equal_now && ordered_together,
          "SHC-171 registro-MEDIDO-HOJE (§7 reproduzido): paridade-DIVERGENTE eq=F ∧ order=0"
          " p/ par ±0.0 — drift-AQUI-visible quando a arbitragem SHC-171/100-c landear");
  } else {
    check(equal_now == ordered_together,
          "SHC-171 LANDADO: comparadores canônicos CONSISTENTES no par ±0.0"
          " (eq ⇔ order=0 sob a política arbitrada)");
  }
}

static int symmath_suite_equivalence_100() {
  scenario("abstract_identidade_de_funcoes_abstratas", abstract_function_identity_goldens);
  scenario("1_9_propriedades_dos_reais_p", real_properties);
  scenario("cap_1_aritmetica_literal_q", rational_arithmetic_first_half);
  scenario("cap_1_aritmetica_literal_q_item_25", rational_arithmetic_second_half);
  scenario("cap_2_3_distributiva_i_p", distributive_terms_first_half);
  scenario("cap_2_3_distributiva_ii_p", distributive_terms_second_half);
  scenario("cap_6_polinominos_i_p", polynomial_products_first_half);
  scenario("cap_6_polinominos_ii_p", polynomial_products_second_half);
  scenario("cap_6_expoentes_i_p", polynomial_powers_and_combinations);
  scenario("cap_6_diferencas_de_quadrados_p", polynomial_difference_squares);
  scenario("cap_7_fatoracao_i_p", factorization_small);
  scenario("cap_7_fatoracao_ii_p", factorization_composed);
  scenario("cap_3_5_aplicacoes_p", applications);
  scenario("cap_3_5_mistura_p", mixture_problem);
  scenario("cap_10_completar_quadrado_p", completing_square);
  scenario("controles_negativos_spec", negative_controls_without_hypotheses);
  scenario("cap_8_racionais_83_84_cancelamento_r", rational_cancellation_83_84);
  scenario("cap_8_racionais_86_87_expoente_fatoracao_r", rational_exponent_and_factor_86_87);
  scenario("cap_8_racionais_85_88_reciprocos_r", rational_reciprocal_sums_85_88);
  scenario("cap_8_racional_89_divisao_de_fracoes_r", rational_fraction_division_89);
  scenario("cap_8_racionais_90_91_produto_de_polos_r", rational_pole_products_90_91);
  scenario("cap_8_racional_92_quadrado_perfeito_r", rational_perfect_square_denominator_92);
  scenario("controles_racionais_sem_premissa_r", rational_controls_without_premise);
  documented_absences();
  scenario("shc171prep_paridade_payload", shc171_prep_paridade_payload_numericico);   // [PREP-mesa]
  return report("OK: 100-expressoes conv100a ([P]+[Q]+negativos)+conv100b ([R] 83-92) verde");
}

SYM_MATH_REGISTER("equivalence_100", "adversarial", symmath_suite_equivalence_100)
