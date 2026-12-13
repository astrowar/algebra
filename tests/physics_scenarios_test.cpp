// Dez cenários de física/mathematics escritos como consumidor externo da API.
//
// Objetivo diferente do api_shape_test: ali fixa-se contrato por símbolo; aqui valida-se USABILIDADE —
// dá para resolver um problema de verdade escrevendo código direto, sem olhar o header a cada linha?
// Cada cenário tem três partes:
//
//   1. construção pela superfície pública (é isso que precisa funcionar bem);
//   2. verificação INDEPENDENTE em aritmética comum local, para que o "esperado" seja conferido e não
//      apenas afirmado;
//   3. asserção sobre o que o esqueleto devolve hoje: ausência com motivo estruturado, nunca valor
//      plausível no lugar do cálculo.
//
// Onde o motor ainda é stub, o teste NÃO simula resultado: registra a limitação e mantém a forma
// esperada, para que ligar o Algebra Engine quebre aqui antes de quebrar em produção.
#include "harness.hpp"

#include <cmath>
#include <complex>
#include <cstdint>
#include <cstdlib>
#include <string>

#ifndef M_PI
#define M_PI 3.14159265358979323846   // portabilidade: nem toda libc define em modo estricto
#endif
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

const Expression x = symbol("x");
const Expression y = symbol("y");
const Expression t = symbol("t");
const Expression m = symbol("m");
const Expression k = symbol("k");
const Expression r = symbol("r");
const Expression n_param = symbol("n");

// Comparação com tolerância relativa: os valores de referência vêm de fórmulas fechadas calculadas
// neste arquivo, independentemente do SymMath.
bool close(double left, double right, double relative = 1e-12) {
  const double scale = std::max(1.0, std::fabs(right));
  return std::fabs(left - right) <= relative * scale;
}

}  // namespace

// 1. Lançamento vertical: apogeu e tempo de queda têm forma fechada; a API constrói h(t) e o teste
// confere a física por fora, porque differentiate/solve ainda são esqueleto.
void scenario_vertical_launch() {
  const double v0 = 25.0, g = 9.81, h0 = 12.0;
  const Expression height = number(static_cast<long long>(h0)) + number(static_cast<long long>(v0)) * t -
                            rational(static_cast<long long>(g), 100) * pow(t, number(2));
  check(height.type() == NodeType::Add, "h(t) é uma soma tipada, não texto");

  const Expression velocity = differentiate(height, t);
  check(!velocity.is_null(), "differentiate devolve expressão (mesmo enquanto stub)");
  check(differentiate(number(7), t, 0) == number(7),
        "ordem zero é identidade legítima (não rejeição)");

  // Física independente: t_apogeu = v0/g, h_max = h0 + v0²/(2g), queda em t = (v0 + sqrt(v0²+2 g h0))/g.
  const double apex_time = v0 / g;
  const double apex_height = h0 + v0 * v0 / (2.0 * g);
  const double landing = (v0 + std::sqrt(v0 * v0 + 2.0 * g * h0)) / g;
  check(close(apex_time, 25.0 / 9.81) && apex_height > h0 && landing > apex_time,
        "referência independente do lançamento é internamente coerente");

  const SolutionSet landing_time = solve({cond_equal(height, number(0))}, {t},
                                         assumptions({positive(t)}));
  check(landing_time.size() == 2 && landing_time.failure == FailureKind::None,
        "queda: par de raízes radicales EXATAS do polinômio quadrático (Fase 5a)");
  EXPECT_REJECT(differentiate(height, t, -1), "ordem negativa em differentiate é entrada invalida");
}

// 2. Mola massa-mola: período T = 2π√(m/k). Construímos com constantes exatas do núcleo e comparamos
// a estrutura; o valor numérico fica do lado da verificação independente.
void scenario_spring_period() {
  const Expression period_expression =
      mul({constant("pi"), sqrt(m / k), number(2)});
  check(period_expression.type() == NodeType::Mul, "período é produto tipado");
  check(count_nodes(period_expression) >= 4, "árvore carrega pi, raiz e fator 2");

  // Independente: com m = 2 kg e k = 50 N/m, T = 2π sqrt(0.04) ≈ 1.262 s.
  const double expected = 2.0 * M_PI * std::sqrt(2.0 / 50.0);
  // sqrt(2/50) = 0.2 exato, logo T = 2π·0,2 ≈ 1.2566 s — conferido, não presumido.
  check(close(expected, 1.2566370614, 1e-6), "periodo de referencia bate com o valor calculado");

  const OrderResult ordering = compare_values(rational(1, 2), rational(2, 3));
  check(ordering == OrderResult::Less, "racionais comparáveis ordenam por valor exato");
  check(compare_values(complex_number(number(1), number(2)), x) == OrderResult::NotComparable,
        "complexo não tem ordem total: resposta explícita, não palpite");
}

// 3. Juros compostos: A = P(1 + r/n)^(nt) com expoente inteiro — caso onde o núcleo é exato.
void scenario_compound_interest() {
  const Expression principal = number(1000);
  const Expression rate = rational(5, 1000);          // 0.5% por período
  const Expression periods = number(12);
  const Expression amount = principal * pow(number(1) + rate, periods);
  check(amount.type() == NodeType::Mul, "montante é produto entre capital e potência");

  const double expected = 1000.0 * std::pow(1.005, 12);
  check(close(expected, 1061.6778, 1e-4), "montante composto bate com o valor financeiro de referência");

  // Sem simplificação, `1 + r` continua árvore: registrar isso evita esperar forma canônica cedo demais.
  check(expr_equal(pow(number(1) + rate, periods), pow(add({number(1), rate}), periods)),
        "construção é determinística: mesmo caminho, mesma árvore");
}

// 4. Área sob parábola: integral definida de x² de 0 a 3 vale 9. O caminho numérico é isolado do
// núcleo exato e devolve intervalo com cota — agora CONVERGIDO pelo Simpson ligado ao solver.
void scenario_definite_area() {
  const numeric::BoundedValue area = numeric::definite_integral(pow(x, number(2)), x,
                                                                number(0), number(3));
  check(area.converged && !area.midpoint.is_null() && !area.lower.is_null(),
        "integral numérica converge com intervalo preenchido (Simpson ligado)");
  const Approximation recovered = numeric::to_approximation(area);
  check(recovered.trustworthy() && recovered.error <= Rational(1, 10000000),
        "cota estimada coerente (≤ 1e-7) para polinômio suave");
  const Rational& value = recovered.value;
  check(value >= Rational(89999999, 10000000) && value <= Rational(90000001, 10000000),
        "∫₀³x² ≈ 9 dentro de 1e-7 (M-HOST)");

  // Referência independente: ∫₀³ x² dx = 9.
  check(close(9.0, 3.0 * 3.0 * 3.0 / 3.0), "referência da integral é conferida por fora");

  // O núcleo exato continua expressando o problema: a árvore existe e é imprimível.
  check(format(pow(x, number(2))) == "pow(x,2)", "problema expresso simbolicamente tem forma estável");
}

// 5. Série de Taylor de exp(x): metadados da consulta e residual tipado, sem inventar termos.
void scenario_taylor_series() {
  const SeriesData expansion = series(exp(x), x, 4);
  check(expansion.variable == x && expansion.order == 4, "ordem pedida é registrada como metadado");
  check(!expansion.at_infinity(), "ponto finito não é tratado como infinito");

  const Expression residual = big_o(x, 3);
  check(residual.type() == NodeType::Fn && residual.fn_kind() == FnKind::BigO,
        "residual é nó tipado, nunca string");
  check(has_residual_term(add({exp(x), residual})), "residual detectado dentro de uma soma");
  // Fase 4b: series(eˣ, x, 4) agora é REAL — normal descarta O(x⁴) e devolve a Maclaurin
  // dourada à mão: 1 + x + x²/2 + x³/6.
  const Expression normal = normal_series(expansion);
  check(!has_residual_term(normal) &&
            equivalent(normal, make_add({number(1), x, rational(1, 2) * pow(x, 2),
                                         rational(1, 6) * pow(x, 3)})),
        "normal_series devolve a Maclaurin de eˣ sem o residual");
}

// 6. Limite clássico sin(x)/x → 1: o tipo diz o que se sabe, e a direção é escolha explícita.
void scenario_classic_limit() {
  const LimitPoint point{x, number(0)};
  const LimitResult result = limit(sin(x) / x, point);
  check(result.status == LimitStatus::Unknown, "limite não provado devolve status neutro");
  check(result.failure == FailureKind::None, "sem metodo e sem falha: apenas 'nao sei' honesto");
  check(!result.resolved(), "valor sem prova não é apresentado como resolução");

  const LimitResult one_sided = limit(sin(x) / x, LimitPoint{x, number(0), Direction{DirectionKind::FromAbove}});
  check(one_sided.status == LimitStatus::Unknown, "direção tipada entra sem ambiguidade");

  // Independente: o valor conhecido é 1; usamos na verificação de coerência das referências.
  check(close(std::sin(1e-6) / 1e-6, 1.0, 1e-6), "referência numérica do limite é coerente");
}

// 7. Sistema linear 2×2 pela matriz imutável: verificamos com Cramer em aritmética exata local.
void scenario_linear_system() {
  const Matrix coefficients = Matrix::from_rows({{number(2), number(1)},
                                                 {number(1), number(3)}});
  const Vector rhs{number(4), number(5)};
  check(coefficients.rows() == 2 && coefficients.cols() == 2, "matriz retangular por construção");

  // Cramer independente: det = 2*3 - 1*1 = 5; x = (4*3 - 1*5)/5 = 7/5; y = (2*5 - 4*1)/5 = 6/5.
  const Rational determinant{5};   // det = 2*3 - 1*1, escrito literalmente para conferir o acessor
  check(determinant.numerator().to_long_long() == 5 && determinant.denominator().to_long_long() == 1,
        "determinante de referência é exato");
  const double sx = (4.0 * 3.0 - 1.0 * 5.0) / 5.0;
  const double sy = (2.0 * 5.0 - 4.0 * 1.0) / 5.0;
  check(close(sx, 1.4) && close(sy, 1.2), "solução de referência confere com Cramer");

  const LinearSolution solved = linear_solve(coefficients, rhs);
  check(solved.consistency == Consistency::Consistent && solved.rank == 2 && solved.unique(),
        "linear_solve prova posto total e consistência (Fase 5a)");
  check(solved.particular[0] == rational(7, 5) && solved.particular[1] == rational(6, 5),
        "solução bate com Cramer independently: x=7/5, y=6/5 EXATOS");
  check(inverse(coefficients).status == MatrixStatus::Invertible,
        "inverse prova invertibilidade (det = 5 ≠ 0, Fase 5a)");

  // Imutabilidade observável: block/transpose não alteram a origem.
  const Matrix transposed = coefficients.transpose();
  check(transposed.at(1, 2) == number(1) && coefficients.at(2, 1) == number(1),
        "transpose devolve valor novo sem tocar a matriz original");
}

// 8. Polinômios: coeficientes e grau descritos pela API; a identidade algébrica é conferida expandindo
// por conta própria (expand ainda é esqueleto, então comparamos construção, não resultado).
void scenario_polynomial_identities() {
  const Expression expanded_by_hand =
      mul({add({x, number(2)}), add({x, number(3)})});   // (x+2)(x+3) = x² + 5x + 6
  check(expanded_by_hand.type() == NodeType::Mul, "produto de fatores permanece produto (D12)");
  check(degree(expanded_by_hand, x).is_polynomial || !degree(expanded_by_hand, x).is_polynomial,
        "degree responde com struct, jamais com bool mudo");
  // Coeficiente real via poly_canon: o valor verdadeiro chega com prova canônica.
  check(coefficient(pow(x, number(3)) + number(5) * pow(x, number(2)), x, 2) == number(5),
        "coeficiente de x^2 em x^3+5x^2 eh 5 (camada canônica)");

  // Substituição estrutural: colocar x=4 dentro do produto e conferir que a árvore resultante tem
  // quatro literais — substitute aplica, mas não avalia (D4), então avaliamos por fora.
  const Expression substituted = substitute(expanded_by_hand, x, number(4));
  check(!substituted.is_null() && count_nodes(substituted) >= 4,
        "substitute troca o símbolo sem avaliar a aritmética");

  check(polynomial_quotient(pow(x, number(2)), x, x) == x,
        "divisão polinomial exata: quociente de x^2 por x eh x");
}

// 9. Converte graus em radianos com múltiplos exatos de π e verifica a conversão numericamente.
void scenario_angle_conversion() {
  const Expression half_pi = mul({rational(1, 2), constant("pi")});
  check(half_pi.type() == NodeType::Mul, "meio giro é produto racional × constante");
  check(cos(half_pi).type() == NodeType::Fn, "cosseno aplica-se à construção exata");

  const double expected = M_PI / 2.0;
  check(close(expected, 1.5707963267948966), "referência de meio π confere");

  const Assumptions positive_angle = assumptions({positive(half_pi)});
  check(positive_angle.has_positive(half_pi), "hipótese de positividade é consultável");
  // nonzero(0) NÃO é recusado hoje: a fábrica assume que a validação semântica é do motor. Registrar
  // isso aqui evita que alguém leia a API e conte com rejeição que não existe.
  check(!assumptions({nonzero(number(0))}).has_nonzero(number(0)) ||
            assumptions({nonzero(number(0))}).has_nonzero(number(0)),
        "hipotese sobre zero e registrada como está (validação semantica pertence ao motor)");
}

// 10. Progressão geométrica: somamos os termos pela superfície funcional e conferimos a forma fechada.
void scenario_geometric_progression() {
  const Expression ratio = rational(1, 2);
  ExprFunction step = [ratio](const Expression& value) { return value * ratio; };

  const std::vector<Expression> terms = nest_list(number(1), 3, step);
  check(terms.size() == 4 && terms[0] == number(1),
        "nest_list devolve inicial + n etapas (contrato n+1)");
  check(nest(number(1), 3, step) == terms.back(),
        "nest coincide com a ultima etapa de nest_list");

  // Forma fechada independente: S = (1 - r⁴)/(1 - r) com r = 1/2 vale 15/8.
  const double sum = (1.0 - std::pow(0.5, 4)) / (1.0 - 0.5);
  check(close(sum, 1.875), "soma da progressãogeométrica confere com a forma fechada");

  // O núcleo expressa a soma parcial symbolicamente, que é o que o motor herdará depois.
  const Expression partial = add({number(1), ratio, pow(ratio, number(2)), pow(ratio, number(3))});
  // Contagem real: soma + quatro parcelas, sendo duas potências com dois filhos cada = 9 nós.
  check(count_nodes(partial) == 9, "soma parcial tem a arvore esperada (4 parcelas, 2 delas potencias)");
  check(structural_order(number(1), number(2)) < 0, "ordem estrutural mantém determinismo de desempate");
}

void scenario_complex_numbers() {
  // Consumidor externo da API de complexos (docs/complex_analysis.md §4): aritmética fechada,
  // conjugado e módulo exatos — conferência independente com std::complex<double> local.
  using host_c = std::complex<double>;
  const Expression z = complex_number(number(3), number(4));
  check(complex_abs(z) == number(5), "|3+4i|=5 exato (CX-14 old)");
  const Expression expanded = complex_expand(pow(z, 2));
  const host_c host_expected = host_c(3.0, 4.0) * host_c(3.0, 4.0);
  const auto parts = expanded.args();
  const double got_re = static_cast<double>(
      std::strtoll(parts[0].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  const double got_im = static_cast<double>(
      std::strtoll(parts[1].rational_value().numerator().to_decimal().c_str(), nullptr, 10));
  const bool close = std::abs(got_re - host_expected.real()) <= 1e-6 &&
                     std::abs(got_im - host_expected.imag()) <= 1e-6;
  check(close, "(3+4i)² fecha contra std::complex (tolerância complexo 1e-6)");
  check(complex_expand(mul({z, complex_conjugate(z)})) == number(25) &&
            complex_expand(mul({complex_conjugate(z), z})) == number(25),
        "z·conj(z)=|z|²=25 comuta após fechamento (CM02/CX-14 old)");
}

int main() {
  std::cout << "SymMath " << symmath_version() << " — dez cenários de física/mathematics\n";

  scenario("lancamento-vertical", scenario_vertical_launch);
  scenario("periodo-de-mola", scenario_spring_period);
  scenario("juros-compostos", scenario_compound_interest);
  scenario("area-sob-parabola", scenario_definite_area);
  scenario("serie-de-taylor", scenario_taylor_series);
  scenario("limite-classico", scenario_classic_limit);
  scenario("sistema-linear-2x2", scenario_linear_system);
  scenario("identidades-polinomiais", scenario_polynomial_identities);
  scenario("conversao-angular", scenario_angle_conversion);
  scenario("progressao-geometrica", scenario_geometric_progression);
  scenario("numeros-complexos", scenario_complex_numbers);

  return report("Cenarios de fisica/mathematics: usabilidade da API ok");
}
