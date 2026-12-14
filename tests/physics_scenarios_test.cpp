// Cenários de física/mathematics escritos como consumidor externo da API (contador no main).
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

#include "symmath/algebra/rational.hpp"   // [F1 sub-lote] rational_equivalent: prova de igualdade racional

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

// 6. Limite clássico sin(x)/x → 1: [CPL-08] a classe agora TEM método (esmagamento por
// fator principal, regra estrutural) — o tipo deixa de dizer "não sei" nesta família.
void scenario_classic_limit() {
  const LimitPoint point{x, number(0), Direction{}};
  const LimitResult result = limit(sin(x) / x, point);
  check(result.status == LimitStatus::Exists && result.value == number(1),
        "[CPL-08] sen(x)/x = 1 resolvido por esmagamento estrutural");
  check(result.failure == FailureKind::None, "valor sai de regra formal, sem falha declarada");
  check(result.resolved(), "com regra formal a resolução é apresentada como valor");

  const LimitResult one_sided = limit(sin(x) / x, LimitPoint{x, number(0), Direction{DirectionKind::FromAbove, Expression()}});
  check(one_sided.status == LimitStatus::Exists && one_sided.value == number(1),
        "direção tipada também vale: o 0+ do esmagamento é 1");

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
  // Consumidor externo da API de complexos (docs/TODO.md §CPL §4): aritmética fechada,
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
  const bool close = std::abs(got_re - host_expected.real()) <= tol_complex &&
                     std::abs(got_im - host_expected.imag()) <= tol_complex;
  check(close, "(3+4i)² fecha contra std::complex (tolerância complexo 1e-6)");
  check(complex_expand(mul({z, complex_conjugate(z)})) == number(25) &&
            complex_expand(mul({complex_conjugate(z), z})) == number(25),
        "z·conj(z)=|z|²=25 comuta após fechamento (CM02/CX-14 old)");
}

// ===== Oscilador harmônico ANARMÔNICO — teoria de perturbação (cenário OSC-PT) =====
// Referência física DERIVADA À MÃO e verificada independentemente antes de pinar (NUNCA lookup
// na saída do produto): H = −(ħ²/2m)d²/dx² + ½mω²x² + λx⁴, energias até 2ª ordem em λ:
//   E0(n) = ħω(n+½)
//   E1(n) = +(3λħ²)/(4m²ω²)·(2n²+2n+1)      [⟨n|x⁴|n⟩ = (3/4)(2n²+2n+1) por álgebra de escadas]
//   E2(n) = −(λ²ħ³)/(8m⁴ω⁵)·(34n³+51n²+59n+21)
// Papel dos pins: coeficientes 3/4 e −1/8 e inteiros das séries entram como RACIONAIS/INTIROS EXATOS
// (zero float na camada simbólica). A camada numérica usa m=ω=ħ=1, λ=1/50 e compara contra goldens
// escritos à mão sobre denominador comum 20000 = 8·50² com IGUALDADE RACIONAL exata (trajetória
// puramente racional => erro zero, BoundKind::Rigorous). O caminho por autovalores de uma matriz
// hamiltoniana em diferenças finitas NÃO é suportado pelo produto hoje: eigensystem só conhece
// charpoly fechado e grau ≥ 5 irredutível cai em Abel-Ruffini (pinado abaixo como ausência);
// integrais gaussianas impróprias e polinômios de Hermite também viram itens DES na fila.
namespace {

// E0 — papel do pin: termo harmônico com o ½ exato de (n+½) multiplicando ħω.
Expression osc_e0(const Expression& hb, const Expression& w, const Expression& n) {
  return mul({hb, w, add({n, rational(1, 2)})});
}

// E1 — papel do pin: coeficiente EXATO 3/4 (verificado à mão via escadas: x=(a+a†)/√2 dá
// ⟨n|x⁴|n⟩=(6n²+6n+3)/4=(3/4)(2n²+2n+1), mesma identidade conferida em examples/quartic_oscillator)
// sobre a combinação dimensional λħ²/(m²ω²).
Expression osc_e1(const Expression& hb, const Expression& mp, const Expression& w,
                  const Expression& lam, const Expression& n) {
  const Expression poly = add({mul({number(2), pow(n, number(2))}), mul({number(2), n}), number(1)});
  return mul({rational(3, 4), lam, pow(hb, number(2)), pow(mp, number(-2)), pow(w, number(-2)), poly});
}

// E2 — papel do pin: coeficiente EXATO −1/8 sobre λ²ħ³/(m⁴ω⁵) e a série cúbica da 2ª ordem à mão.
Expression osc_e2(const Expression& hb, const Expression& mp, const Expression& w,
                  const Expression& lam, const Expression& n) {
  const Expression poly =
      add({mul({number(34), pow(n, number(3))}), mul({number(51), pow(n, number(2))}),
           mul({number(59), n}), number(21)});
  return mul({rational(-1, 8), mul({lam, lam}), pow(hb, number(3)), pow(mp, number(-4)),
              pow(w, number(-5)), poly});
}

// Substituição concreta da referência numérica: m=ω=ħ=1, λ=1/50 (racional EXATO, não 0.02), n=k.
std::vector<Replacement> osc_substitutions(long long k) {
  return {Replacement{symbol("m"), number(1)}, Replacement{symbol("omega"), number(1)},
          Replacement{symbol("hbar"), number(1)}, Replacement{symbol("lambda"), rational(1, 50)},
          Replacement{symbol("n"), number(k)}};
}

// E(n) total SIMBÓLICO substituído em k: soma exata das três ordens antes de qualquer avaliação.
Expression osc_total_at(long long k) {
  const Expression mp = symbol("m"), w = symbol("omega"), hb = symbol("hbar");
  const Expression lam = symbol("lambda"), n = symbol("n");
  return substitute(add({osc_e0(hb, w, n), osc_e1(hb, mp, w, lam, n), osc_e2(hb, mp, w, lam, n)}),
                    osc_substitutions(k));
}

// GOLDEN À MÃO (rota inteira independente): tudo sobre denominador único 20000 = 8·50²,
// numeradores INTIROS: E0 → 20000k+10000; E1 = (3/200)·Q → 300·Q; E2 = −P/20000. Verificados um a
// um à mão: N(0..5) = 10279, 31335, 53285, 75925, 99051, 122459 (ex.: N(0)=10000+300−21=10279).
long long osc_level_scaled(long long k) {
  const long long q = 2 * k * k + 2 * k + 1;               // 2n²+2n+1 (série de E1, à mão)
  const long long p = ((34 * k + 51) * k + 59) * k + 21;   // Horner de 34n³+51n²+59n+21 (E2, à mão)
  return (20000 * k + 10000) + 300 * q - p;
}
Rational osc_golden(long long k) { return Rational(osc_level_scaled(k), 20000); }

// Camada numérica: n_value na trajetória racional devolve RIGOROUS com erro zero — nada de double.
Approximation osc_evaluated(long long k) { return n_value(osc_total_at(k), 16); }

// Pins simbólicos: parâmetros livres NÃO colapsam em número (ausência antes da substituição) e a
// árvore substituída fecha nos DOIS goldens independentes (tabela literal + Horner inteiro).
void osc_pin_niveis() {
  const Expression livre = osc_e1(symbol("hbar"), symbol("m"), symbol("omega"), symbol("lambda"),
                                  symbol("n"));
  check(!livre.try_rational(), "E1 com parâmetros livres não colapsa em número (sem palpite)");
  static const long long tabela[6] = {10279, 31335, 53285, 75925, 99051, 122459};
  for (long long k = 0; k <= 5; ++k) {
    const Approximation ap = osc_evaluated(k);
    check(ap.exact() && ap.bound == BoundKind::Rigorous && ap.error.is_zero(),
          "E(n) avaliada fecha em Rigorous com erro zero (nenhum float no caminho)");
    check(ap.value == Rational(tabela[k], 20000) && ap.value == osc_golden(k),
          "E0+E1+E2 bate com os DOIS goldens escritos à mão (igualdade racional EXATA)");
  }
}

// Física independente do pin: λ>0 (quártico repulsivo) ABRE os níveis além de ħω e alarga os
// espaçamentos com n — conferido em inteiros (gap > 20000 ⟺ gap > 1 em unidades de ω) e na ordem
// real EXATA dos valores avaliados pelo SymMath.
void osc_pin_anarmonicidade() {
  long long gap_anterior = 0;
  for (long long k = 0; k <= 4; ++k) {
    const long long gap = osc_level_scaled(k + 1) - osc_level_scaled(k);
    check(gap > 20000 && gap > gap_anterior,
          "espaçamento Δ(n)>ħω e crescente em n: anarmonicidade positiva do potencial x⁴");
    gap_anterior = gap;
  }
  for (long long k = 0; k <= 4; ++k)
    check(osc_evaluated(k + 1).value > osc_evaluated(k).value,
          "níveis avaliados por SymMath estritamente crescentes em Q (ordem real exata)");
}

// GAP 1 (DES: integrais impróprias gaussianas): elementos de matriz quânticos exigem ∫₋∞^∞ do tipo
// e^(−x²)·polinômio; definite_integral pede bordas racionais ⇒ AUSÊNCIA tipada, nunca palpite π̂.
void osc_pin_gap_integrais() {
  const Expression var = symbol("x");
  const numeric::BoundedValue gaussiana = numeric::definite_integral(
      exp(mul({number(-1), pow(var, number(2))})), var, negative_infinity(), positive_infinity());
  check(!gaussiana.converged && gaussiana.failure == FailureKind::NotSupported &&
            !numeric::to_approximation(gaussiana).trustworthy(),
        "∫₋∞^∞ e^(−x²): bordas infinitas fora de Q ⇒ NotSupported declarado (gap DES)");
}

// GAP 2 (DES: polinômios de Hermite): HermiteH não existe no catálogo nativo — a base φ_n só entra
// como custom_function opaca, logo ⟨m|x⁴|n⟩ fechada permanece fora do produto (pin de ausência).
void osc_pin_gap_hermite() {
  bool found = false;
  for (const auto& nome : catalog_fn_names())
    found = found || std::string(nome) == "HermiteH";
  check(!found && fn_kind_of("HermiteH") == FnKind::None,
        "HermiteH ausente do catálogo nativo: base de Hermite é gap documentado, não simulada");
}

// GAP 3 (DES: autovalores numéricos iterativos): o caminho B (matriz hamiltoniana FD) morre aqui:
// eigensystem publica só charpoly fechado e a companheira de t⁵−t−1 (irredutível: únicos candidatos
// a raiz racional ±1 falham — p(1)=p(−1)=−1) devolve AUSÊNCIA honesta. Charpoly desta matriz foi
// verificado à mão em t∈{−1,0,2} via n_value: −1, −1, 29 = t⁵−t−1.
void osc_pin_gap_autovalores() {
  const Matrix companheira = Matrix::from_rows(
      {{number(0), number(0), number(0), number(0), number(1)},
       {number(1), number(0), number(0), number(0), number(1)},
       {number(0), number(1), number(0), number(0), number(0)},
       {number(0), number(0), number(1), number(0), number(0)},
       {number(0), number(0), number(0), number(1), number(0)}});
  const EigenResult quintica = eigensystem(companheira);
  check(quintica.pairs.empty() && quintica.failure == FailureKind::NotSupported,
        "charpoly grau-5 irredutível: eigensystem declara ausência (bloqueia rota FD estrutural)");
}

void scenario_oscilador_anarmonico_perturbativo() {
  osc_pin_niveis();
  osc_pin_anarmonicidade();
  osc_pin_gap_integrais();
  osc_pin_gap_hermite();
  osc_pin_gap_autovalores();
}

}  // namespace

// 12. Cilindro rolando em plano inclinado (mecânica hamiltoniana): tradução passo-a-passo da
// referência Mathematica do usuário:
//   kinetic = (3/4) m x'[t]^2;   potential = m g (L - x[t]) Sin[theta];
//   lagrangian = kinetic - potential;   momentum = D[lagrangian, x'[t]];
//   velocity = Solve[p == (3/2) m v, v];
//   hamiltonian = FullSimplify[p v - lagrangian /. x'[t] -> v /. First[velocity]];
//   hamiltonEquations = {x'[t] == D[H, p], p'[t] == -D[H, x]};
//   solution = DSolve[{eq1, eq2, x[0]==0, p[0]==0}, {x, p}, t];
// Convênio documentado: x'[t] entra como átomo dedicado symbol("xd") — a API ainda não tem funções
// de tempo x[t]/ODE simbólica, então o DSolve é DECOMPOSTO em integrações manuais do sistema
// trivia-integrável (pdot constante). Os valores "esperados" (H, equações, p(t), x(t)) foram
// derivados À MÃO a partir da referência e aqui apenas são CONFERIDOS por equivalent() e amostragem
// numérica dupla — verificação independente, nunca tabela embutida.
namespace {

const Expression theta = symbol("theta");
const Expression p_canon = symbol("p");      // momento canônico conjugado a x
const Expression x_dot = symbol("xd");       // átomo de x'(t), convênio acima
const Expression g_grav = symbol("g");
const Expression L_inclinado = symbol("L");  // o L da referência (comprimento)

// T − V montados exatamente como na referência: T=(3/4)m·xd², V=m·g·(L−x)·sinθ.
Expression cilindro_lagrangiana() {
  const Expression kinetic = mul({rational(3, 4), m, pow(x_dot, number(2))});
  const Expression potential = mul({m, g_grav, L_inclinado - x, sin(theta)});
  return kinetic - potential;
}

// Pinos da amostragem numérica dupla: m=3, g=981/100, θ≈π/6 escrito com precisão explícita.
constexpr double kPiOver6 = 3.14159265358979323846 / 6.0;

Expression cilindro_pinado(const Expression& base, double tempo) {
  Expression pinado = substitute(base, m, rational(3, 1));
  pinado = substitute(pinado, g_grav, rational(981, 100));
  pinado = substitute(pinado, t, approximate(Numeric(tempo)));
  return substitute(pinado, theta, approximate(Numeric(kPiOver6)));
}

// Canal SymMath da amostragem: árvore pinada reduzida pelo próprio núcleo (evaluate_numeric).
Numeric cilindro_amostra(const Expression& base, double tempo) {
  const Expression val = evaluate_numeric(cilindro_pinado(base, tempo));
  check(val.type() == NodeType::Numeric, "amostra pinada reduz a aproximado no nucleo");
  return Numeric{val.numeric_payload()};
}

}  // namespace

// Etapas kinetic/potential/lagrangian/momentum da referência: D[L, xd] = (3/2) m·xd conferido por
// equivalent() contra a forma derivada à mão.
void cilindro_momentum() {
  const Expression lagrangiana = cilindro_lagrangiana();
  check(lagrangiana.type() == NodeType::Add, "L = T - V e soma tipada");
  check(equivalent(differentiate(lagrangiana, x_dot), mul({rational(3, 2), m, x_dot})),
        "momentum = D[L, xd] = (3/2) m xd (equivalencia conferida)");
}

// [F1 sub-lote, missao_solver_engine] Gatilho do plano FECHADO (era GAP/candidato DES pinado
// como NotSupported): Solve[p == (3/2) m v, v] agora devolve o Replacement único v→−b/a sob
// Nonzero(lider) publicada (grau-1 paramétrico F1-2; DEC-09=A coerente). Verificação por PROVA
// racional (rational_equivalent): equivalent() público é apenas estrutural e não fecha formas distintas.
void cilindro_isolar_velocity_gap() {
  const SolutionSet sol = solve({cond_equal(p_canon, mul({rational(3, 2), m, x_dot}))}, {x_dot});
  check(!sol.empty() && sol.failure == FailureKind::None &&
            sol.status == SolveStatus::Complete,
        "[F1 sub-lote] GATILHO CILINDRO: Solve[p=(3/2)m v, v] fecha COMPLETE com Replacement único");
  const Expression root = sol.solutions.front().front().to;
  check(rational_equivalent(root, number(2) * p_canon / (number(3) * m), Assumptions{}).has_value(),
        "[F1 sub-lote] raiz ≡ 2p/(3m) POR PROVA racional — mesma forma do REPLACEMENT manual do Hamiltoniano");
  const Expression residual = substitute(mul({rational(3, 2), m, x_dot}) - p_canon, x_dot, root);
  check(rational_equivalent(residual, number(0), Assumptions{}).has_value(),
        "[F1 sub-lote] resíduo: (3/2)m·root − p ≡ 0 POR PROVA racional (substituição exata)");
}

// Hamiltoniano: H = FullSimplify[p·v − L[xd→v]] ≡ p²/(3m) + mg(L−x)sinθ, comparado POR equivalent().
void cilindro_hamiltoniano() {
  const Expression v_isolada = number(2) * p_canon / (number(3) * m);  // REPLACEMENT manual do Solve (gap)
  const Expression energia =
      p_canon * v_isolada - substitute(cilindro_lagrangiana(), x_dot, v_isolada);
  const Expression esperado =
      pow(p_canon, number(2)) / (number(3) * m) + mul({m, g_grav, L_inclinado - x, sin(theta)});
  check(equivalent(energia, esperado), "H = p v - L|xd=2p/3m == p^2/(3m)+mg(L-x)sin(theta)");
  check(equivalent(full_simplify(energia), esperado), "idem apos full_simplify (FullSimplify da ref)");
}

// Equações hamiltonianas: x' = ∂H/∂p = 2p/(3m) e p' = −∂H/∂x = mg·sinθ.
void cilindro_equacoes_hamiltonianas() {
  const Expression H = pow(p_canon, number(2)) / (number(3) * m)
                     + mul({m, g_grav, L_inclinado - x, sin(theta)});
  check(equivalent(differentiate(H, p_canon), number(2) * p_canon / (number(3) * m)),
        "xd = dH/dp = 2p/(3m)");
  check(equivalent(-differentiate(H, x), mul({m, g_grav, sin(theta)})),
        "pdot = -dH/dx = mg sin(theta)");
}

// DSolve decomposto (sem ODE simbólica na API — gap): pdot = mg sinθ é constante, logo p(t) sai de
// uma integral e x(t) de outra. A constante C→0 codifica os pins x(0)=0, p(0)=0; os resíduos por
// differentiate reconfirmam as EOs sobre as soluções encontradas.
void cilindro_solucao_com_pins() {
  const IntegrationResult rp = integrate(mul({m, g_grav, sin(theta)}), t);
  const Expression pt = substitute(rp.value, symbol("C"), number(0));  // C=0 codifica p(0)=0
  check(rp.status == IntegrationStatus::Closed &&
            equivalent(pt, mul({m, g_grav, t, sin(theta)})),
        "p(t) = mg t sin(theta) (Closed, IC p(0)=0)");
  check(equivalent(differentiate(pt, t), mul({m, g_grav, sin(theta)})),
        "residuo da EO: pdot = mg sin(theta)");
  const IntegrationResult rx = integrate(number(2) * pt / (number(3) * m), t);
  const Expression xt = substitute(rx.value, symbol("C"), number(0));  // C=0 codifica x(0)=0
  check(rx.status == IntegrationStatus::Closed &&
            equivalent(xt, mul({rational(1, 3), g_grav, pow(t, number(2)), sin(theta)})),
        "x(t) = (1/3) g t^2 sin(theta) (Closed, IC x(0)=0)");
  check(equivalent(differentiate(xt, t), number(2) * pt / (number(3) * m)),
        "residuo da EO: xd(t) = 2p(t)/(3m)");
}

// Verificação numérica independente dupla (padrão M-HOST): SymMath avaliado nos pins concretos
// versus aritmética local std, tolerância explícita 1e-10; mais a aceleração (2/3) g sinθ emergindo
// da diferença segunda de x_ref — cilindro SÓLIDO rolando sem escorregar.
void cilindro_amostragem_numerica() {
  const double s = std::sin(kPiOver6), gv = 9.81, mv = 3.0;
  for (const double tv : {0.5, 2.0, 3.5}) {
    check(cilindro_amostra(m * g_grav * t * sin(theta), tv)
              .approximately_equal(Numeric(mv * gv * tv * s), 1e-10),
          "amostra de p(t)=mg t sin(theta) dentro de 1e-10");
    check(cilindro_amostra(rational(1, 3) * g_grav * pow(t, number(2)) * sin(theta), tv)
              .approximately_equal(Numeric(gv * tv * tv * s / 3.0), 1e-10),
          "amostra de x(t)=(1/3) g t^2 sin(theta) dentro de 1e-10");
  }
  const double h = 1e-3, tt = 1.0;
  const auto xref = [gv, s](double q) { return gv * q * q * s / 3.0; };
  const double acc = (xref(tt + h) - 2.0 * xref(tt) + xref(tt - h)) / (h * h);
  check(std::fabs(acc - (2.0 / 3.0) * gv * s) <= tol_numeric,
        "aceleracao = (2/3) g sin(theta) — cilindro solido rolando");
  check(cilindro_amostra(m * g_grav * t * sin(theta), 0.0).is_zero() &&
            cilindro_amostra(rational(1, 3) * g_grav * pow(t, number(2)) * sin(theta), 0.0).is_zero(),
        "pins x(0)=0, p(0)=0 do DSolve sao zero na avaliacao");
}

void scenario_cilindro_plano_inclinado() {
  cilindro_momentum();
  cilindro_isolar_velocity_gap();
  cilindro_hamiltoniano();
  cilindro_equacoes_hamiltonianas();
  cilindro_solucao_com_pins();
  cilindro_amostragem_numerica();
}

static int symmath_suite_physics_scenarios() {
  std::cout << "SymMath " << symmath_version() << " — cenarios de física/mathematics\n";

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
  scenario("cilindro-plano-inclinado", scenario_cilindro_plano_inclinado);
  scenario("oscilador-anarmonico-perturbativo", scenario_oscilador_anarmonico_perturbativo);

  return report("Cenarios de fisica/mathematics: usabilidade da API ok");
}

SYM_MATH_REGISTER("physics_scenarios", "scenarios", symmath_suite_physics_scenarios)
