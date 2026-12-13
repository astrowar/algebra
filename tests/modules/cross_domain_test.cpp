// Módulo CROSS-DOMAIN — auditoria das MISTURAS MATEMÁTICAS entre domínios: derivada de
// vetores/matrizes, matrizes construídas de integrais, complexos consumindo solve, integrais
// aninhados em integrais, séries de composições transcendentes, limites sobre estruturas,
// numérico sobre simbólico, otimização/LP sobre resultados de integrate e matrizes paramétricas.
// Complementa docs/module_interaction_findings.md (que cobriu INTERFACES) sem duplicá-lo.
//
// IDs dourados gr-X01..X05 citam os bugs sonoros corrigidos nesta missão (docs/cross_domain_report.md):
//   gr-X01 slot im de complex_number guarda coeficiente REAL (solve_detail/cardano_detail);
//   gr-X02 testemunha raiz-complexa zera a equação via substitute(vector)+complex_expand;
//   gr-X03 ponte SolutionSet→substitute (sobrecarga vetorial aditiva em structural.hpp);
//   gr-X04 integrate_iterated fecha faixas ANINHADAS (∫₀¹[∫₀ˣ t dt]dx = 1/6 exato);
//   gr-X05 compose_series usa a escala composta no residual O((g)^order).
// Tolerâncias da spec: racional/exato zero tolerância; numérico-integral 1e-7; ponto de mínimo
// 1e-6; comparação por janelas RACIONAIS exatas (precedente numeric_solver_test.cpp).
#include "../harness.hpp"

#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression X() { return symbol("x"); }

IntegrateOptions no_const() {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  return options;
}

// Aritmética racional EXATA do teste (cross-multiply; mesmo padrão de numeric_solver_test).
Rational rat_add(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() + b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

Rational rat_sub(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.denominator() - b.numerator() * a.denominator(),
                  a.denominator() * b.denominator());
}

bool is_exact(const Expression& expression, const Rational& expected) {
  const auto value = expression.try_rational();
  return value.has_value() && *value == expected;
}

bool contains_root(const std::vector<std::vector<Replacement>>& solutions,
                   const Expression& target) {
  for (const std::vector<Replacement>& assignment : solutions)
    if (!assignment.empty() && expr_equal(assignment.front().to, target)) return true;
  return false;
}

Matrix component_derivative(const Matrix& matrix, const Expression& variable) {
  std::vector<Vector> rows(matrix.rows());
  for (long long r = 1; r <= matrix.rows(); ++r)
    for (long long c = 1; c <= matrix.cols(); ++c)
      rows[r - 1].push_back(differentiate(matrix.at(r, c), variable));
  return Matrix::from_rows(rows);
}

// Nó BigO da árvore: (base do termo, ordem declarada via Pow(termo, ordem)).
std::optional<std::pair<Expression, long long>> find_bigo(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  if (expression.type() == NodeType::Fn && expression.fn_kind() == FnKind::BigO) {
    const auto args = expression.args();
    if (args.size() == 1 && args[0].type() == NodeType::Pow) {
      const auto power = args[0].args()[1].try_rational();
      if (power && power->is_integer() && power->numerator().fits_long_long())
        return std::make_pair(args[0].args()[0], power->numerator().to_long_long());
    }
    return std::nullopt;
  }
  for (const Expression& arg : expression.args())
    if (const auto found = find_bigo(arg)) return found;
  return std::nullopt;
}

}  // namespace

// ---------- XD1: DIFFERENTIVE × LINALG -------------------------------------

namespace {

void test_diferenciada_componente_a_componente() {
  const Vector components{make_pow(X(), number(2)), sin(X()), make_add({X(), number(1)})};
  const Vector expected{make_mul({number(2), X()}), cos(X()), number(1)};
  for (std::size_t i = 0; i < components.size(); ++i)
    check(expr_equal(differentiate(components[i], X()), expected[i]),
          "derivada componente-a-componente do vetor (x², sen x, x+1) sai exata");

  const Matrix mixed = Matrix::from_rows({{sin(X()), make_pow(X(), number(2))},
                                          {exp(X()), X()}});
  const Matrix derived = component_derivative(mixed, X());
  check(expr_equal(derived.at(1, 1), cos(X())) && expr_equal(derived.at(1, 2), make_mul({number(2), X()})) &&
            expr_equal(derived.at(2, 1), exp(X())) && expr_equal(derived.at(2, 2), number(1)),
        "matriz de funções deriva entrada a entrada sem perda estrutural");

  // Ausência honesta: List não é descendido por differentiate (gap formal registrado; sem palpite).
  check(differentiate(list({make_pow(X(), number(2)), X()}), X()).is_null(),
        "differentiate(List) permanece AUSÊNCIA estruturada (canal de vetor = loop do consumidor)");
}

void test_leibniz_matricial_completa() {
  // Regra do produto completa nas três parcelas: d/dt[(Mv)·w] = (M'v)·w + (Mv')·w + (Mv)·w'.
  const Expression t = symbol("tt");
  const Matrix m = Matrix::from_rows({{make_pow(t, number(2)), sin(t)},
                                      {number(3), make_mul({t, exp(t)})}});
  const Vector v{t, number(1)};
  const Vector w{number(1), t};
  const Expression left = differentiate(dot(matvec(m, v), w), t);
  const Expression right = dot(matvec(component_derivative(m, t), v), w) +
                            dot(matvec(m, {number(1), number(0)}), w) +
                            dot(matvec(m, v), {number(0), number(1)});
  check(expr_equal(expand(left), expand(right)),
        "XD1 leibniz matricial: derivada do produto interno fecha com as TRÊS parcelas (provado)");
}

}  // namespace

// ---------- XD2: INTEGRAL × LINALG -----------------------------------------

namespace {

void test_matriz_construida_de_integrais() {
  const Expression t = symbol("t");
  const IntegrationResult i_t2 = integrate(make_pow(t, number(2)), t, no_const());
  const IntegrationResult i_cos = integrate(cos(t), t, no_const());
  const IntegrationResult i_sin = integrate(sin(t), t, no_const());
  check(i_t2.resolved() && expr_equal(i_t2.value, make_mul({rational(1, 3), make_pow(t, number(3))})) &&
            expr_equal(i_cos.value, sin(t)) && expr_equal(i_sin.value, make_mul({number(-1), cos(t)})),
        "integrais por elemento alimentam a matriz com forma exata (t³/3, sen t, −cos t)");

  const Matrix antiderivadas =
      Matrix::from_rows({{i_t2.value, i_cos.value}, {i_sin.value, make_mul({number(3), t})}});
  const Vector constantes{number(1), number(2)};
  const Vector pesos{number(3), number(4)};
  const Expression derivado = differentiate(dot(matvec(antiderivadas, constantes), pesos), t);
  const Matrix integrandos = Matrix::from_rows({{make_pow(t, number(2)), cos(t)},
                                                {sin(t), make_mul({number(3), number(1)})}});
  check(equivalent(derivado, dot(matvec(integrandos, constantes), pesos)),
        "d/dt[dot(matvec(M,v),w)] ≡ dot(matvec(N,v),w): derivada atravessa a matriz de integrais");
}

// Cadeia EXATA ponta a ponta: definidas racionais → matriz → Bareiss fracionário exato.
void test_cadeia_integral_para_bareiss() {
  const IntegrationResult f1 = integrate_definite(make_pow(X(), number(2)), IteratedRange{X(), number(0), number(1)});
  const IntegrationResult f2 =
      integrate_definite(make_add({make_mul({number(2), X()}), number(1)}), IteratedRange{X(), number(0), number(2)});
  check(is_exact(f1.value, Rational{1, 3}) && is_exact(f2.value, Rational{6}),
        "definidas elementares feed exatas: ∫₀¹x² = 1/3 e ∫₀²(2x+1) = 6");
  const Matrix mat_racional = Matrix::from_rows({{f1.value, number(2)}, {number(4), f2.value}});
  const DetResult determinante = determinant(mat_racional);
  check(is_exact(determinante.value, Rational{-6}),
        "det([[1/3,2],[4,6]]) = -6 EXATO por Bareiss fracionário (integral→linalg sem float)");

  const auto recuperada = try_matrix(to_expression(mat_racional));
  check(recuperada.has_value() && recuperada->at(2, 2) == f2.value && recuperada->at(1, 1) == f1.value,
        "ponte AST round-trip preserva entradas vindas de integrate");
}

}  // namespace

// ---------- XD3: SOLVE × COMPLEX (gr-X01/X02/X03) --------------------------

namespace {

void test_raizes_complexas_repr_correcta() {
  // gr-X01: o slot im guarda o COEFICIENTE REAL — antes ia constant("i") ('0+ii', |i|=sqrt(i²)).
  const SolutionSet solved =
      solve({cond_equal(make_add({make_pow(X(), number(2)), number(1)}), number(0))}, {X()});
  check(solved.size() == 2 &&
            contains_root(solved.solutions, complex_number(number(0), number(1))) &&
            contains_root(solved.solutions, complex_number(number(0), rational(-1, 1))),
        "gr-X01: raízes de x²+1 são complex_number(0, ±1) — im é coeficiente REAL canônico");
}

void test_par_cardano_e_discriminante_nao_quadrado() {
  // Caminho Cardano (append_imaginary_pair): par puro ±2i também em coeficiente real.
  SolveOptions radicais;
  radicais.closed_form = ClosedFormPolicy::Radicals;
  const Expression quartica =
      make_add({make_pow(X(), number(4)), make_mul({number(3), make_pow(X(), number(2))}), number(-4)});
  const SolutionSet biquadrada = solve({cond_equal(quartica, number(0))}, {X()}, Assumptions{}, radicais);
  check(contains_root(biquadrada.solutions, complex_number(number(0), number(2))) &&
            contains_root(biquadrada.solutions, complex_number(number(0), rational(-2, 1))) &&
            contains_root(biquadrada.solutions, number(1)) && contains_root(biquadrada.solutions, number(-1)),
        "gr-X01b: par Cardano ±2i em coeficiente real + raízes reais ±1 completas");

  // Discriminante negativo NAO quadrado: coeficiente imaginário real canônico √2 (ALG-03;
  // a forma antiga (1/2)√8 agora se colapsa na construção do radical).
  const SolutionSet irreal = solve({cond_equal(make_add({make_pow(X(), number(2)), number(2)}), number(0))},
                                   {X()}, Assumptions{}, radicais);
  const Expression coeficiente = sqrt(number(2));
  bool viu_par = false;
  for (const std::vector<Replacement>& assignment : irreal.solutions) {
    const Expression& root = assignment.front().to;
    if (!is_complex_number(root)) continue;
    const Expression im = complex_imaginary_part(root);
    viu_par = viu_par || expr_equal(im, coeficiente) || expr_equal(im, -coeficiente);
  }
  check(viu_par, "gr-X01c/ALG-03: x²+2 tem par ±√2·i com slot im REAL (não i dentro do par)");
}

void test_testemunha_complexa_zera_equacao() {
  // gr-X02/X03:SolutionSet → substitute(vector<Replacement>) → complex_expand ⇒ ZERO EXATO em Q(i).
  const Expression polinomio = make_add({make_pow(X(), number(2)), number(1)});
  const SolutionSet solved = solve({cond_equal(polinomio, number(0))}, {X()});
  check(solved.size() == 2, "pré-condição: duas soluções ligadas presentes");
  for (const std::vector<Replacement>& assignment : solved.solutions) {
    const Expression aplicada = substitute(polinomio, assignment);   // PONTE NOVA (gr-X03)
    const Expression fechada = complex_expand(aplicada);
    check(is_exact(fechada, Rational{}),
          "gr-X02: substituir a raiz na equação e complex_expand zera EXATO (zero tolerância)");
  }
}

void test_identidades_modulo_conjugado() {
  const Expression i_positivo = complex_number(number(0), number(1));
  check(expr_equal(complex_abs(i_positivo), number(1)), "|i| = 1 EXATO após gr-X01 (antes: sqrt(i²))");
  const Expression produto = complex_expand(make_mul({i_positivo, complex_conjugate(i_positivo)}));
  check(is_exact(produto, Rational{1}), "z·z̄ = |z|² = 1 exato em Q(i) para a raiz do solve");
  check(expr_equal(complex_abs(complex_conjugate(i_positivo)), complex_abs(i_positivo)),
        "|z̄| = |z| preservado pela identidade cruzada");
}

}  // namespace

// ---------- XD4: INTEGRAL × INTEGRAL (gr-X04) ------------------------------

namespace {

void test_faixas_aninhadas_exatas() {
  // gr-X04: o valor intermediário Expressão alimenta a faixa externa — 1/6 EXATO, status Closed.
  const Expression t = symbol("t");
  const IntegrationResult aninhado =
      integrate_iterated(t, {IteratedRange{X(), number(0), number(1)}, IteratedRange{t, number(0), X()}});
  check(aninhado.resolved() && aninhado.status == IntegrationStatus::Closed &&
            is_exact(aninhado.value, Rational{1, 6}),
        "gr-X04: ∫₀¹[∫₀ˣ t dt]dx = 1/6 EXATO via integrate_iterated aninhado");

  // Rota alternativa documentada (pipeline manual substitute+FTC) converge ao MESMO valor.
  const IntegrationResult interna = integrate(t, t, no_const());
  const Expression meio = substitute(interna.value, t, X());
  const IntegrationResult externa = integrate_definite(meio, IteratedRange{X(), number(0), number(1)});
  check(is_exact(externa.value, Rational{1, 6}),
        "pipeline manual (integrate→substitute→FTC) reproduce 1/6 — mesma verdade pelas duas rotas");

  // Borda inferior SIMBÓLICA também: ∫₀¹[∫ₓ¹ y dy]dx = ∫₀¹ (1−x²)/2 dx = 1/3.
  const Expression y = symbol("y");
  const IntegrationResult outra_ordem =
      integrate_iterated(y, {IteratedRange{X(), number(0), number(1)}, IteratedRange{y, X(), number(1)}});
  check(outra_ordem.resolved() && outra_ordem.status == IntegrationStatus::Closed &&
            is_exact(outra_ordem.value, Rational{1, 3}),
        "gr-X04b: borda inferior dependente fecha 1/3 exato");

  // ORDEM literalmente respeitada: faixas trocadas dão OUTRO valor (x²/2), não 1/6.
  const IntegrationResult trocado =
      integrate_iterated(t, {IteratedRange{t, number(0), X()}, IteratedRange{X(), number(0), number(1)}});
  check(trocado.resolved() && !expr_equal(trocado.value, number(0)) &&
            equivalent(trocado.value, make_mul({rational(1, 2), make_pow(X(), number(2))})),
        "ordem das faixas importa: permutação produz x²/2 ≠ 1/6 (semântica do header preservada)");
}

void test_aninhamento_honesto_e_limites() {
  const Expression y = symbol("y");
  // Interno não-elementar (e^{y²}): ausência STRUCTURED propaga — nunca palpite externo.
  const IntegrationResult nao_elementar = integrate_iterated(
      make_fn(FnKind::Exp, {make_pow(y, number(2))}),
      {IteratedRange{X(), number(0), number(1)}, IteratedRange{y, number(0), X()}});
  check(nao_elementar.value.is_null() && nao_elementar.failure == FailureKind::NotSupported,
        "aninhamento com integrando não-elementar propaga NotSupported estruturado");

  // Borda externa ainda simbólica: forma FORMAL ConditionalUnchecked (convergência assumida).
  const IntegrationResult tres_niveis =
      integrate_iterated(y, {IteratedRange{X(), number(0), X()}, IteratedRange{y, number(0), X()}});
  check(tres_niveis.status == IntegrationStatus::ConditionalUnchecked &&
            equivalent(tres_niveis.value, make_mul({rational(1, 6), make_pow(X(), number(3))})),
        "faixa externa com borda simbólica devolve forma FORMAL ConditionalUnchecked (x³/6)");

  const IntegrationResult vazias = integrate_iterated(y, {});
  check(vazias.failure == FailureKind::InvalidArgument && vazias.value.is_null(),
        "ranges vazias = InvalidArgument estruturado (ausência ≠ sucesso silencioso)");
}

}  // namespace

// ---------- XD5: SERIES × TRANSCENDENTAIS (gr-X05) -------------------------

namespace {

void test_series_de_composicoes() {
  // Composição real: sen(x²) truncada em ordem 7 retém x² − x⁶/6 + O(x⁷).
  const SeriesData composta = taylor(sin(make_pow(X(), number(2))), X(), 7);
  check(has_residual_term(composta.expression) &&
            equivalent(normal_series(composta),
                       make_add({make_pow(X(), number(2)),
                                 make_mul({rational(-1, 6), make_pow(X(), number(6))})})),
        "taylor sen(x²): corpo x²−x⁶/6 com residual tipado (composição via derivação formal)");
  const auto residuo = find_bigo(composta.expression);
  check(residuo.has_value() && residuo->second == 7 && expr_equal(residuo->first, X()),
        "residual O(x)^7 visível na árvore da composição");

  // Produto transcendental: x·ln(1+x) = x² − x³/2 + x⁴/3 + O(x⁵).
  const SeriesData produto = taylor(make_mul({X(), log(make_add({number(1), X()}))}), X(), 5);
  check(equivalent(normal_series(produto),
                   make_add({make_pow(X(), number(2)), make_mul({rational(-1, 2), make_pow(X(), number(3))}),
                             make_mul({rational(1, 3), make_pow(X(), number(4))})})),
        "taylor x·log(1+x): x²−x³/2+x⁴/3 exatos");
}

void test_truncate_preserva_residual_em_vetor() {
  const Vector componentes{truncate_to_order(sin(X()), X(), 5), truncate_to_order(cos(X()), X(), 4)};
  bool todos_tipados = true;
  for (const Expression& componente : componentes) todos_tipados = todos_tipados && has_residual_term(componente);
  check(todos_tipados, "O(...) tipado atravessa COMPONENTES de vetor truncado");
}

void test_derivada_consistente_com_serie() {
  // d/dx Normal(série truncada de sen) ≡ Normal(série de cos) na mesma ordem — coerência D×series.
  const Expression derivada = differentiate(normal_series(taylor(sin(X()), X(), 5)), X());
  check(equivalent(derivada, normal_series(taylor(cos(X()), X(), 4))),
        "derivar a série truncada coincide com a série da derivada (1−x²/2)");
}

void test_compose_series_escala_composta() {
  // gr-X05: sen∘x² com interna SEM residual declara O((x²)^5) — corpo legítimo sob essa escala.
  const Expression composed = compose_series(taylor(sin(X()), X(), 5).expression, make_pow(X(), number(2)));
  const auto residual = find_bigo(composed);
  check(residual.has_value() && residual->second == 5 && expr_equal(residual->first, make_pow(X(), number(2))),
        "gr-X05: residual da composição vive na escala composta O((x²)^5), não O(x)^5");

  // Regressão do contrato antigo (internas COM resíduos permanecem min-order sobre o termo interno).
  const Expression antiga = compose_series(make_add({X(), big_o(X(), 3)}),
                                           make_add({make_pow(X(), number(2)), big_o(X(), 5)}));
  check(equivalent(antiga, make_add({make_pow(X(), number(2)), big_o(X(), 3)})),
        "compose_series(x+O(x³), x²+O(x⁵)) = x²+O(x³) — semantics anterior intacta");
}

}  // namespace

// ---------- XD6: LIMIT × ESTRUTURAS ----------------------------------------

namespace {

void test_limite_sobre_list_ausencia_honesta() {
  const LimitResult sobre_lista = limit(list({make_pow(X(), number(2)), sin(X())}),
                                        limit_point(X(), number(1)));
  check(sobre_lista.value.is_null() && sobre_lista.status != LimitStatus::Exists,
        "limite de List devolve AUSÊNCIA estruturada (canal público inexistente — gap XDO formal)");
  const LimitResult controle = limit(make_pow(X(), number(2)), limit_point(X(), number(3)));
  check(is_exact(controle.value, Rational{9}) && controle.status == LimitStatus::Exists,
        "controle: limite escalar continua exato (9 em x→3)");
}

}  // namespace

// ---------- XD7: NUMÉRICO × SIMBÓLICO --------------------------------------

namespace {

void test_numerico_sobre_complexos_e_integrais() {
  const Approximation complexo = n_value(complex_number(number(3), number(4)), 16);
  check(!complexo.trustworthy(), "n_value(3+4i): AUSÊNCIA honesta — ilha aproximada não cobre ℂ (CPL-04)");

  const RootsResult raizes = nroots(make_add({make_pow(X(), number(2)), number(1)}), X());
  // NUM-04/D-complex-2 FECHADO no caminho numérico: o par conjugado de x²+1 agora sai por
  // fórmula fechada (√(-disc) ∈ Q) como testemunhas EXATAS ±i; a grade real continua cega —
  // quem fecha é append_quadratic_pair em src/numeric/roots.cpp.
  check(raizes.roots.size() == 2 && raizes.complete,
        "nroots(x²+1): par ±i fecha por fórmula, completude alegada (Σ multiplicidades == grau)");
  bool viu_mais_i = false;
  bool viu_menos_i = false;
  for (const auto& raiz : raizes.roots) {
    check(raiz.re.value.is_zero() && raiz.re.error.is_zero() && raiz.im.error.is_zero() &&
              raiz.re.bound == BoundKind::Rigorous && raiz.im.bound == BoundKind::Rigorous,
          "nroots(x²+1): partes re/im EXATAS com cota Rigorous (forma complex_number(0,±1))");
    if (raiz.im.value == Rational(1)) viu_mais_i = true;
    if (raiz.im.value == Rational(-1)) viu_menos_i = true;
  }
  check(viu_mais_i && viu_menos_i,
        "nroots(x²+1): testemunhas ∓i EXATAS coerentes com o nó Complex da frente-D");

  const FindRootResult bissecao =
      find_root_bracketed(make_add({complex_number(number(0), number(1)), X()}), X(),
                          Rational{-2}, Rational{2});
  check(bissecao.failure == FailureKind::NotSupported,
        "bisseção exige amostrável: expressão com Complex cai em NotSupported estruturado");

  const IntegrationResult com_simbolo = integrate(make_pow(X(), number(2)), X(), no_const());
  check(!n_value(com_simbolo.value, 16).trustworthy(),
        "n_value de resultado com símbolo livre: sem rastreio (correto — símbolo não é número)");
}

void test_validacao_cruzada_simbolico_numerico() {
  // A primitiva SAÍDA de integrate vale como integrando numérico: ∫₀¹ x³/3 = 1/12 within cota.
  const IntegrationResult primitiva = integrate(make_pow(X(), number(2)), X(), no_const());
  const NIntegrationResult numerica =
      nintegrate(primitiva.value, {IteratedRange{X(), number(0), number(1)}});
  check(numerica.status == NumericStatus::Converged &&
            rat_sub(Rational{1, 12}, numerica.value.value) <= numerica.value.error &&
            rat_sub(numerica.value.value, Rational{1, 12}) <= numerica.value.error,
        "Simpson confirma 1/12 dentro da cota reportada (tolerância do próprio bound)");
  const Rational largura = Rational(Integer(1), Integer(10000000));   // 1e-7 da spec
  check(rat_sub(Rational{1, 12}, largura) <= numerica.value.value &&
            numerica.value.value <= rat_add(Rational{1, 12}, largura),
        "Simpson vs FTC simbólico: |valor−1/12| ≤ 1e-7 (tolerância explícita da spec)");
}

void test_otimizacao_consome_resultado_de_integrate() {
  // x²/2 − 2x (resultado de integrate): mínimo em x=2, cota nunca Rigorous por amostragem.
  const IntegrationResult primitiva = integrate(make_add({X(), make_mul({number(-1), number(2)})}), X(), no_const());
  const OptimizationResult minimo = n_minimize(primitiva.value, {X()});
  check(minimo.status == NumericStatus::Converged && minimo.failure == FailureKind::None &&
            !minimo.point.empty() &&
            rat_sub(Rational{2}, Rational(1, 1000000)) <= minimo.point[0].re.value &&
            minimo.point[0].re.value <= rat_add(Rational{2}, Rational(1, 1000000)),
        "n_minimize sobre resultado de integrate fecha x*=2 em 1e-6");
  check(minimo.value.bound != BoundKind::Rigorous,
        "otimização por amostragem jamais alega otimalidade Rigorosa (contrato do header)");
}

}  // namespace

// ---------- XD8: OPTIMIZE/LP × INTEGRAIS -----------------------------------

namespace {

void test_lp_rejeita_objetivo_simbolico_de_integrate() {
  LinearProgram program;
  const IntegrationResult com_livre = integrate(make_pow(X(), number(2)), X(), no_const());
  program.cost = {com_livre.value, number(1)};
  program.constraints = Matrix::from_rows({{number(1), number(1)}});
  program.rhs = {number(2)};
  program.senses = {ConstraintSense::AtLeast};
  const LpResult resultado = linear_programming(program);
  check(resultado.status != LpStatus::Optimal && resultado.failure == FailureKind::NotSupported,
        "LP com objetivo-contendo-símbolo (resultado de integrate): NotSupported estruturado (MAT-02)");

  LinearProgram limpo;
  limpo.cost = {number(1), number(1)};
  limpo.constraints = Matrix::from_rows({{number(1), number(1)}});
  limpo.rhs = {number(2)};
  limpo.senses = {ConstraintSense::AtLeast};
  const LpResult controle = linear_programming(limpo);
  check(controle.status == LpStatus::Optimal && is_exact(controle.objective, Rational{2}),
        "controle: LP puramente racional segue exato (objetivo 2)");
}

}  // namespace

// ---------- XD9: MATRIZES × PARAMÉTRICOS -----------------------------------

namespace {

void test_parametrico_ausencia_e_racional_exato() {
  const Matrix simbolica = Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}});
  const EigenResult autovalores = eigensystem(simbolica);
  // MAT-05 fechou o gap: triangular paramétrica agora PUBLICA a base com prova simbólica
  // A·v − λ·v ≡ 0 (antes: ausência NotSupported "sem palpite"). Sem segunda verdade aqui:
  // os goldens completos (dupla verificação) vivem em tests/modules/linalg_test.cpp.
  check(autovalores.pairs.size() == 2 && autovalores.failure == FailureKind::None &&
            expr_equal(autovalores.pairs[0].value, symbol("a")) &&
            expr_equal(autovalores.pairs[1].value, symbol("b")),
        "eigen com símbolos livres (triangular): FECHA via MAT-05 — autovalores a, b provados");
  check(autovalores.pairs.size() == 2 &&
            expr_equal(autovalores.pairs[1].eigenspace_basis[0][0], number(1)) &&
            expr_equal(autovalores.pairs[1].eigenspace_basis[0][1], symbol("b") - symbol("a")),
        "MAT-05: autovetor de b é (1, b−a) verificado por substituição canônica");
  check(characteristic_polynomial(simbolica, X()).is_null(),
        "charpoly com símbolos livres: AUSÊNCIA honesta (não fabrica coeficiente)");

  const Matrix diagonal = Matrix::from_rows({{number(7), number(0)}, {number(0), number(3)}});
  check(equivalent(characteristic_polynomial(diagonal, X()),
                   make_add({make_pow(X(), number(2)), make_mul({number(-10), X()}), number(21)})),
        "charpoly diag(7,3) = x²−10x+21 exato (caminho racional end-to-end)");
  const EigenResult casais = eigensystem(diagonal);
  bool viu_tres = false, viu_sete = false;
  for (const Eigenpair& par : casais.pairs) {
    viu_tres = viu_tres || expr_equal(par.value, number(3));
    viu_sete = viu_sete || expr_equal(par.value, number(7));
  }
  check(viu_tres && viu_sete && casais.failure == FailureKind::None,
        "autovalores {3,7} completos com multiplicity no caminho racional");
}

void test_sistema_linear_alimentado_por_integral() {
  // ∫₀²x³ dx = 4 vira entrada de sistema: Gauss exato + testemunha A·x = b por substituição direta.
  const IntegrationResult entrada =
      integrate_definite(make_pow(X(), number(3)), IteratedRange{X(), number(0), number(2)});
  const Matrix sistema = Matrix::from_rows({{entrada.value, number(1)}, {number(1), number(2)}});
  const LinearSolution solucao = linear_solve(sistema, {number(5), number(3)});
  check(solucao.consistency == Consistency::Consistent && solucao.unique() &&
            solucao.particular.size() == 2 &&
            expr_equal(solucao.particular[0], number(1)) &&
            expr_equal(solucao.particular[1], number(1)),
        "sistema com entrada de integral (=4) resolve (1,1) EXATO com unicidade provada");
}

}  // namespace

int main() {
  scenario("xd1-diferenciada-componente-a-componente", test_diferenciada_componente_a_componente);
  scenario("xd1-leibniz-matricial", test_leibniz_matricial_completa);
  scenario("xd2-matriz-construida-de-integrais", test_matriz_construida_de_integrais);
  scenario("xd2-cadeia-integral-bareiss", test_cadeia_integral_para_bareiss);
  scenario("xd3-raizes-complexas-repr-correta-grX01", test_raizes_complexas_repr_correcta);
  scenario("xd3-par-cardano-e-disc-nao-quadrado", test_par_cardano_e_discriminante_nao_quadrado);
  scenario("xd3-testemunha-zera-equacao-grX02X03", test_testemunha_complexa_zera_equacao);
  scenario("xd3-identidades-modulo-conjugado", test_identidades_modulo_conjugado);
  scenario("xd4-faixas-aninhadas-exatas-grX04", test_faixas_aninhadas_exatas);
  scenario("xd4-aninhamento-honesto-e-limites", test_aninhamento_honesto_e_limites);
  scenario("xd5-series-de-composicoes", test_series_de_composicoes);
  scenario("xd5-truncate-residual-em-vetor", test_truncate_preserva_residual_em_vetor);
  scenario("xd5-derivada-consistente-com-serie", test_derivada_consistente_com_serie);
  scenario("xd5-compose-series-escala-composta-grX05", test_compose_series_escala_composta);
  scenario("xd6-limite-sobre-list-ausencia", test_limite_sobre_list_ausencia_honesta);
  scenario("xd7-numerico-sobre-complexos-e-integrais", test_numerico_sobre_complexos_e_integrais);
  scenario("xd7-validacao-cruzada-simpson-ftc", test_validacao_cruzada_simbolico_numerico);
  scenario("xd7-otimizacao-consome-integrate", test_otimizacao_consome_resultado_de_integrate);
  scenario("xd8-lp-rejeita-objetivo-simbolico", test_lp_rejeita_objetivo_simbolico_de_integrate);
  scenario("xd9-parametrico-ausencia-e-racional-exato", test_parametrico_ausencia_e_racional_exato);
  scenario("xd9-sistema-linear-alimentado-por-integral", test_sistema_linear_alimentado_por_integral);
  return report("cross-domain valida");
}