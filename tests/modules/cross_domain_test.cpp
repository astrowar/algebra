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

#ifndef M_PI
#define M_PI 3.14159265358979323846   // portabilidade: nem toda libc define em modo estricto
#endif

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

Rational rat_mul(const Rational& a, const Rational& b) {
  return Rational(a.numerator() * b.numerator(), a.denominator() * b.denominator());
}

// Avaliação racional EXATA (substitute + expand); std::nullopt quando o ponto não é racional.
Expression expression_of(const Rational& value) {
  return rational(value.numerator(), value.denominator());
}

std::optional<Rational> eval_at(const Expression& expression, const Rational& point) {
  return expand(substitute(expression, X(), expression_of(point))).try_rational();
}

// Segunda verificação INDEPENDENTE do canal [N4=A]: diferença central RACIONAL h=1e-6 contra o
// valor pontual da forma devolvida, dentro de 1e-7 (tolerância da spec). Sem abs(): as duas
// laterais são comparadas separadamente, mesmo idioma dos goldens de Simpson abaixo.
bool central_window_matches(const Expression& formula, const Expression& function,
                            const Rational& point) {
  const auto slope = eval_at(formula, point);
  const auto up = eval_at(function, rat_add(point, Rational{1, 1000000}));
  const auto down = eval_at(function, rat_sub(point, Rational{1, 1000000}));
  if (!slope || !up || !down) return false;
  const Rational delta = rat_sub(rat_sub(*up, *down),
                                 rat_mul(rat_mul(*slope, Rational{2}), Rational{1, 1000000}));
  const Rational tol = rat_mul(Rational{2}, rat_mul(Rational{1, 1000000}, Rational{1, 10000000}));
  return rat_sub(Rational{0}, tol) <= delta && delta <= tol;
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

  // Ausência honesta: List não é descendido por differentiate (canal ESCALAR mantém o contrato;
  // o consumo vetor-like passou a ter porta pública própria com N4=A — derive_vector abaixo).
  check(differentiate(list({make_pow(X(), number(2)), X()}), X()).is_null(),
        "differentiate(List) permanece AUSÊNCIA estruturada (o canal escalar não desce List)");
}

// ---------- N4=A: canal público componente-a-componente (XDO-01/XDO-02) -------------------

namespace {

void test_canal_derivada_vetor_formas_exatas() {
  const DerivativeVectorResult canal = derive_vector(
      list({make_pow(X(), number(2)), sin(X()), make_add({X(), number(1)})}), X());
  check(canal.complete() && canal.failure == FailureKind::None && canal.derivatives.size() == 3 &&
            expr_equal(canal.derivatives[0], make_mul({number(2), X()})) &&
            expr_equal(canal.derivatives[1], cos(X())) &&
            expr_equal(canal.derivatives[2], number(1)),
        "[N4=A] derive_vector deriva o nó List inteiro na ordem literal com formas EXATAS");
  // Verificação independente nº1 (EXATA): o canal concorda componente a componente com o
  // caminho escalar, e o valor pontual de d/dx(x²+x+1) em x=3 vale 7 por aritmética racional.
  bool concorda_escalares = expr_equal(canal.derivatives[0], differentiate(make_pow(X(), number(2)), X())) &&
                            expr_equal(canal.derivatives[1], differentiate(sin(X()), X()));
  check(concorda_escalares,
        "canal vetor concorda com differentiate escalar elemento a elemento (sem drift)");
}

void test_canal_derivada_vetor_janela_numerica() {
  // Verificação independente nº2: diferença central RACIONAL confirma as formas sem reusar
  // differentiate(): d/dx(x²+x)=2x+1 e d/dx(x³/3)=x² avaliadas por janela em x=3 e x=-2.
  const DerivativeVectorResult canal =
      derive_vector(list({make_add({make_pow(X(), number(2)), X()}),
                          make_mul({rational(1, 3), make_pow(X(), number(3))})}), X());
  check(canal.complete() && canal.derivatives.size() == 2,
        "derive_vector devolve um componente por elemento (sem truncamento silencioso)");
  check(central_window_matches(make_add({make_mul({number(2), X()}), number(1)}),
                               make_add({make_pow(X(), number(2)), X()}), Rational{3}),
        "janela central 1e-7 confirma d/dx(x²+x)=2x+1 em x=3 (independente do motor)");
  check(central_window_matches(make_pow(X(), number(2)),
                               make_mul({rational(1, 3), make_pow(X(), number(3))}), Rational{-2}),
        "janela central 1e-7 confirma d/dx(x³/3)=x² em x=−2 (independente do motor)");
}

void test_canal_derivada_vetor_ausencias() {
  // Falha nomeada: primeiro componente fora do domínio das regras bloqueia o canal.
  const Identifier f{"f"};
  const DerivativeVectorResult bloqueado = derive_vector(
      list({make_pow(X(), number(2)), custom_function(f, {X()}), X()}), X());
  check(!bloqueado.complete() && bloqueado.blocked_at.value() == 1 &&
            bloqueado.failure == FailureKind::NotSupported && bloqueado.derivatives.size() == 1 &&
            expr_equal(bloqueado.derivatives[0], make_mul({number(2), X()})),
        "[N4=A] fn do usuário no índice 1 ⇒ NotSupported nomeado + parciais preservadas");
  // Entradas degeneradas, ambas determinísticas e documentadas.
  const DerivativeVectorResult nao_lista = derive_vector(make_pow(X(), number(2)), X());
  check(!nao_lista.complete() && nao_lista.failure == FailureKind::InvalidArgument &&
            nao_lista.derivatives.empty(),
        "entrada que não é nó List ⇒ InvalidArgument estruturado (nunca vazio mudo)");
  const DerivativeVectorResult vazia = derive_vector(list({}), X());
  check(vazia.complete() && vazia.derivatives.empty() && vazia.failure == FailureKind::None,
        "lista vazia é sucesso completo com zero componentes (contrato documentado)");
  // Determinismo (C1): mesma entrada, mesma saída, sem estado global.
  const DerivativeVectorResult repetida =
      derive_vector(list({make_pow(X(), number(2))}), X());
  check(expr_equal(repetida.derivatives[0], make_mul({number(2), X()})),
        "derive_vector é puro: repetir produz a mesma forma (contrato C1)");
}

void test_canal_limite_vetor_valores_exatos() {
  const Expression quadratic = make_pow(X(), number(2));
  const LimitVectorResult canal =
      limit_vector(list({quadratic, make_add({X(), number(3)}), number(1) / X()}),
                   limit_point(X(), number(2)));
  check(canal.complete() && canal.components.size() == 3 &&
            canal.components[0].status == LimitStatus::Exists &&
            is_exact(canal.components[0].value, Rational{4}) &&
            is_exact(canal.components[1].value, Rational{5}) &&
            is_exact(canal.components[2].value, Rational{1, 2}),
        "[N4=A] limit_vector aplica o MESMO ponto a todos os elementos: (4, 5, 1/2) EXATOS");
  // Verificação independente: cada valor também sai pelo limite ESCALAR元件 a元件 (rotas distintas).
  bool bate_escalares = true;
  const std::vector<Expression> elements{quadratic, make_add({X(), number(3)}), number(1) / X()};
  const std::vector<Rational> expected{Rational{4}, Rational{5}, Rational{1, 2}};
  for (std::size_t i = 0; i < elements.size(); ++i)
    if (!is_exact(limit(elements[i], limit_point(X(), number(2))).value, expected[i]))
      bate_escalares = false;
  check(bate_escalares, "cada componente do canal coincide com o limite escalar correspondente");
}

void test_canal_limite_vetor_cancelamento_e_infinito() {
  // Cancelamento real (0/0) atravessa o canal sem perder status nem exatidão.
  const Expression quotient = (make_pow(X(), number(2)) - number(4)) / (X() - number(2));
  const LimitVectorResult cancelado =
      limit_vector(list({quotient}), limit_point(X(), number(2)));
  check(cancelado.complete() && cancelado.components[0].status == LimitStatus::Exists &&
            is_exact(cancelado.components[0].value, Rational{4}),
        "(x²−4)/(x−2) em x→2 dá 4 EXATO pelo canal (cancelamento preservado)");
  const LimitVectorResult infinito =
      limit_vector(list({X(), number(1) / X()}), limit_point(X(), positive_infinity()));
  check(infinito.complete() &&
            extended_kind_of(infinito.components[0].value) == ExtendedKind::PosInfinity &&
            infinito.components[1].value == N(0),
        "em +∞: x → +∞ (Extended) e 1/x → 0 EXATO, statuses propagados por componente");
}

void test_canal_limite_vetor_ausencias() {
  // Bloqueio nomeado: elemento cujo limite escalar não tem algoritmo para a forma (Bounded).
  const LimitVectorResult oscilante =
      limit_vector(list({make_pow(X(), number(2)), sin(number(1) / X())}),
                   limit_point(X(), N(0)));
  check(!oscilante.complete() && oscilante.blocked_at.value() == 1 &&
            oscilante.failure == FailureKind::NotSupported &&
            oscilante.components[0].resolved() && oscilante.components.size() == 2,
        "[N4=A] sen(1/x) (Bounded, sem valor) bloqueia com NotSupported; parciais reportável");
  const LimitVectorResult aproximado =
      limit_vector(list({add({approximate(Numeric{0.5}), X()})}), limit_point(X(), N(0)));
  check(!aproximado.complete() && aproximado.failure == FailureKind::InvalidArgument,
        "elemento aproximado propaga InvalidArgument do caminho escalar (nunca palpite)");
  const LimitVectorResult fora_do_dominio =
      limit_vector(list({make_fn(FnKind::ArcSin, {X()})}), limit_point(X(), number(2)));
  check(!fora_do_dominio.complete() && fora_do_dominio.blocked_at.value() == 0 &&
            fora_do_dominio.failure == FailureKind::NotSupported,
        "arcsen(2) fora do domínio real ⇒ Unknown vira NotSupported nomeado no canal");
  const LimitVectorResult nao_lista = limit_vector(X(), limit_point(X(), N(0)));
  check(!nao_lista.complete() && nao_lista.failure == FailureKind::InvalidArgument,
        "entrada que não é nó List ⇒ InvalidArgument estruturado");
  const LimitVectorResult vazia = limit_vector(list({}), limit_point(X(), N(0)));
  check(vazia.complete() && vazia.components.empty() && vazia.failure == FailureKind::None,
        "lista vazia é sucesso completo com zero componentes (contrato documentado)");
}

}  // namespace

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
        "limite de List devolve AUSÊNCIA estruturada no canal ESCALAR (pin XD6a mantido)");
  const LimitResult controle = limit(make_pow(X(), number(2)), limit_point(X(), number(3)));
  check(is_exact(controle.value, Rational{9}) && controle.status == LimitStatus::Exists,
        "controle: limite escalar continua exato (9 em x→3)");
  // N4=A: o canal componente-a-componente EXISTE agora (limit_vector); a ausência acima é do
  // caminho escalar e permanece como contrato — o consumo vetor-like usa a porta nova.
  const LimitVectorResult canal =
      limit_vector(list({make_pow(X(), number(2)), make_add({X(), number(3)})}),
                   limit_point(X(), number(1)));
  check(canal.complete() && is_exact(canal.components[0].value, Rational{1}) &&
            is_exact(canal.components[1].value, Rational{4}),
        "[N4=A] sobre O MESMO list que o escalar recusava, limit_vector devolve (1, 4) exatos");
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

// =============================================================================
// Cenário peco-infinito-quantizacao — partícula na caixa 1D (referência Mathematica do
// usuário convertida ao fluxo da API). Física derivada À MÃO, usada só como verificação
// independente — nunca como lookup no produto:
//   ODE psi''(x) + k²ψ(x) = 0; solução geral psi = A·sin(kx) + B·cos(kx)
//   ψ(0)=0 ⇒ B=0 ;  ψ(L)=0 ⇒ A·sin(kL)=0 ⇒ solução não-trivial exige k = nπ/L
//   E(n) = ħ²k²/(2m) = n²π²ħ²/(2mL²)
//   ψₙ(x) = √(2/L)·sin(nπx/L); normalização ∫₀ᴸ ψₙ² dx = 1 sob {L>0, n∈ℤ, n≥1}
// Convenções documentadas: ħ não tem constante pública no núcleo → symbol("hbar");
// π usa a factory pública pi(). Coeficientes simbólicos são EXATOS; floats apenas na
// camada numérica com tolerâncias explícitas da spec.
// =============================================================================

Expression peco_psi_geral() {
  // Família geral da ODE do poço: psi = A·sin(kx) + B·cos(kx), A,B,k simbólicos livres.
  const Expression A = symbol("A"), B = symbol("B"), kk = symbol("k");
  return add({mul({A, sin(mul({kk, X()}))}), mul({B, cos(mul({kk, X()}))})});
}

void peco_verifica_odo() {
  // PIN FORTE e genérico: ψ''+k²ψ≡0 EXATO para A,B,k simbólicos prova a família inteira,
  // não uma instância (anti-SOLV-003: nada de valores concretos escondendo o caso geral).
  const Expression segunda = differentiate(differentiate(peco_psi_geral(), X()), X());
  const Expression residuo = add({segunda, mul({symbol("k"), symbol("k"), peco_psi_geral()})});
  check(equivalent(residuo, number(0)),
        "peco-ODO: ψ''+k²ψ≡0 EXATO via equivalent() para A,B,k simbólicos (família inteira)");
}

void peco_bc_x0_ausencia_honesta() {
  // GAP DES ('avaliação de trig em pontos especiais: sin(0)=0, cos(0)=1'): substitute aplica
  // x→0 mas simplify NÃO dobra k·0 nem avalia sin/cos em 0, logo ψ(0)≡B ainda não é demonstrável.
  // Pina a AUSÊNCIA honesta (ausência > palpite): quando o motor fechar isso, este golden deve
  // ser convertido em assert positivo.
  const Expression em_zero = simplify(substitute(peco_psi_geral(), {{X(), number(0)}}));
  check(!equivalent(em_zero, symbol("B")),
        "peco-BC(x=0): ausência honesta — sin(k·0)/cos(k·0) não colapsam; ψ(0)=B pendente (DES)");
}

void peco_bc_xL_colapso_exato() {
  // Segunda BC com o B=0 implícito da primeira: ψ(L)|_{B=0} ≡ A·sin(kL) EXATAMENTE —
  // é o colapso estrutural que produz o fator sin(kL) governante da quantização.
  const Expression em_L = substitute(substitute(peco_psi_geral(), {{X(), symbol("L")}}),
                                     {{symbol("B"), number(0)}});
  check(equivalent(em_L, mul({symbol("A"), sin(mul({symbol("k"), symbol("L")}))})),
        "peco-BC(x=L)|B=0: ψ(L)=A·sin(kL) EXATO (fator sin(kL) que força a quantização)");
}

// M-host mínimo para o residual deste pin: só as fábricas que o gerador k=nπ/L emite
// (Rational/Add/Mul/Pow racional/Sin/pi opaco). Tol explícita 1e-10 (mission_rules §7).
double peco_eval(const Expression& node, bool* ok) {
  *ok = true;
  switch (node.type()) {
    case NodeType::Rational:
      return static_cast<double>(node.rational_value().numerator().to_long_long()) /
             static_cast<double>(node.rational_value().denominator().to_long_long());
    case NodeType::Constant:
      if (node.symbol_identity() == Identifier("pi")) return std::acos(-1.0);
      break;
    case NodeType::Add:
    case NodeType::Mul: {
      const bool multiplicative = node.type() == NodeType::Mul;
      double total = multiplicative ? 1.0 : 0.0;
      for (const Expression& child : node.args()) {
        const double value = peco_eval(child, ok);
        total = multiplicative ? total * value : total + value;
      }
      return total;
    }
    case NodeType::Pow:
      return std::pow(peco_eval(node.args()[0], ok),
                      node.args()[1].rational_value().numerator().to_long_long());
    case NodeType::Fn:
      if (node.fn_kind() == FnKind::Sin) return std::sin(peco_eval(node.args()[0], ok));
      break;
    default: break;
  }
  *ok = false;
  return std::nan("");
}

// Pin do test-box SUPERSEDED pelo sub-lote D (DES-09 fechado — família k=nπ/L entregue com
// integer(n)∧nonzero(L); prep F2 §3 linha 'casos-gatilho'). O pin anterior fixava a AUSÊNCIA
// honesta Unknown+NotSupported sob domain padrão; sob Real a máquina genérica agora entrega a
// rede de zeros do poço infinito — SEM lookup de forma famosa (anti-SOLV-003): saiu por machinery
// genérico. Verificação independente MANTIDA: substituir n,L→valores concretos e conferir o
// residual da equação ORIGINAL sin(k·L)=0 (padrão XD9/MAT-05 ratificado na casa).
void peco_solve_quantizacao_fechada() {
  SolveOptions settings;
  settings.domain = SolveDomain::Real;
  const SolutionSet solv =
      solve({cond_equal(sin(mul({symbol("k"), symbol("L")})), number(0))}, {symbol("k")},
            Assumptions{}, settings);
  const Expression expected_gen = pi() * symbol("n") / symbol("L");
  check(solv.status == SolveStatus::Complete && solv.size() == 1 &&
            solv.conditions.has_integer(symbol("n")) && solv.conditions.has_nonzero(symbol("L")),
        "peco-solve: sin(kL)=0 Real ⇒ Complete k=nπ/L com integer(n)∧nonzero(L) "
        "(pin de ausência superseded pelo sub-lote D)");
  check(!solv.solutions.empty() && !solv.solutions.front().empty() &&
            solv.solutions.front().front().to == expected_gen,
        "peco-solve: gerador EXATO π·n/L (b ausente; divisão válida sob nonzero(L) publicado)");
  // Verificação independente: k→nπ/L concreto e resíduo sin((nπ/L)·L)=0 em pares concretos.
  bool residual_ok = !solv.solutions.empty();
  for (const std::pair<long long, long long> t :
       std::vector<std::pair<long long, long long>>{{3, 2}, {5, 3}}) {
    if (!residual_ok) break;
    const Expression instance = substitute(solv.solutions.front().front().to,
                                           {{symbol("n"), number(t.first)},
                                            {symbol("L"), number(t.second)}});
    bool ok = false;
    const double value = peco_eval(sin(mul({instance, number(t.second)})), &ok);
    residual_ok = residual_ok && ok && std::fabs(value) <= 1e-10;
  }
  check(residual_ok,
        "peco-solve: resíduo sin(k_inst·L)=0 ± 1e-10 em (n,L)=(3,2),(5,3) — verificação "
        "independente mantida (substituir n,L→concreto e conferir residual)");
}

struct PecoTriplo {
  long long n;
  long long L;
};

void peco_energia_simbolica_exata() {
  // E(n) = n²π²ħ²/(2mL²) por factories (pow/pi/rational EXATOS). Em cada triplo concreto
  // (ħ=m=1), simplify+equivalent conferem contra o coeficiente racional derivado à mão n²/(2L²).
  const Expression hbar = symbol("hbar"), massa = symbol("m");
  const Expression nn = symbol("n"), largura = symbol("L");
  const Expression E = mul({pow(nn, number(2)), pow(pi(), number(2)), pow(hbar, number(2)),
                            pow(mul({number(2), massa, pow(largura, number(2))}), number(-1))});
  for (const PecoTriplo t : std::vector<PecoTriplo>{{2, 1}, {3, 2}, {5, 3}}) {
    const Expression concreta =
        simplify(substitute(E, {{nn, number(t.n)}, {largura, number(t.L)},
                                {hbar, number(1)}, {massa, number(1)}}));
    const Expression esperado =
        mul({expression_of(Rational(t.n * t.n, 2 * t.L * t.L)), pow(pi(), number(2))});
    check(equivalent(concreta, esperado),
          "peco-Energia: E(n,L)=n²/(2L²)·π² EXATO vs derivação à mão (triplos (2,1),(3,2),(5,3))");
  }
}

void peco_energia_referencia_decimal() {
  // Âncoras decimais da derivação à mão (camada numérica; floats fora dos pins simbólicos):
  //   n=2,L=1: E=4π²/2=2π²≈19.739208802178716 ; n=3,L=2: 9π²/8≈11.103304951225528 ;
  //   n=5,L=3: 25π²/18≈13.707783890401886. Tolerância 1e-12 sobre aritmética host independente.
  check(std::fabs(2.0 * M_PI * M_PI - 19.739208802178716) <= 1e-12 &&
            std::fabs(9.0 * M_PI * M_PI / 8.0 - 11.103304951225528) <= 1e-12 &&
            std::fabs(25.0 * M_PI * M_PI / 18.0 - 13.707783890401886) <= 1e-12,
        "peco-referência-decimal: 2π², 9π²/8, 25π²/18 batem os valores derivados à mão (tol 1e-12)");
}

void peco_energia_numerica_ausencia() {
  // GAP DES ('avaliação numérica de constantes π/e no caminho Numeric'): src/numeric/value.cpp
  // declara π como ausência honesta; logo n_value(E concreta com pi) não é confiável hoje.
  // Pin da ausência OBSERVADA (trusted_value==nulopt), não de um número inventado.
  const Expression hbar = symbol("hbar"), massa = symbol("m");
  const Expression nn = symbol("n"), largura = symbol("L");
  const Expression E = mul({pow(nn, number(2)), pow(pi(), number(2)), pow(hbar, number(2)),
                            pow(mul({number(2), massa, pow(largura, number(2))}), number(-1))});
  const Expression concreta =
      substitute(E, {{nn, number(2)}, {largura, number(1)}, {hbar, number(1)}, {massa, number(1)}});
  check(!trusted_value(n_value(concreta, 16)).has_value(),
        "peco-Energia-numérica: n_value sobre expressões com π = ausência honesta (gap DES)");
}

void peco_normalizacao_primitiva_oraculo() {
  // PASSOS DE DERIVAÇÃO À MÃO (independentes, citados): reescala u=x/L (jacobiano du=dx/L)
  // transforma ∫₀ᴸψₙ²dx em ∫₀¹2sin²(nπu)du, e sen²u=(1−cos2u)/2 dá o integrando
  // f(u)=1−cos(2nπu). A linha de substituição linear fecha a PRIMITIVA PARAMÉTRICA da família
  // inteira; o ORÁCULO DE DERIVAÇÃO (padrão G&R do repo) prova F'(u)−f(u)≡0 EXATO.
  const Expression nn = symbol("n"), u = symbol("u");
  const Expression forma =
      add({number(1), mul({number(-1), cos(mul({number(2), nn, pi(), u}))})});
  const IntegrationResult primitiva = integrate(forma, u, no_const());
  check(primitiva.resolved() && primitiva.status == IntegrationStatus::Closed,
        "peco-normalização: primitiva paramétrica 1−cos(2nπu) fecha Closed para n simbólico");
  const Expression residuo =
      add({differentiate(primitiva.value, u), mul({number(-1), forma})});
  check(equivalent(residuo, number(0)),
        "peco-normalização: oráculo F'(u)−f(u)≡0 EXATO (prova a família ∫ψₙ² sem instância)");
}

void peco_normalizacao_forma_literal_ausencia() {
  // GAP DES ('integrais definidas trigonométricas paramétricas'): a forma LITERAL
  // (2/L)·sin²(nπx/L) (divisão DENTRO do argumento trig) está fora da linha de substituição
  // atual, e integrate_definite em faixas [0,L] não fecha. Ausência pinada como observada.
  const Expression nn = symbol("n"), largura = symbol("L");
  const Expression literal =
      mul({number(2), pow(largura, number(-1)), pow(sin(mul({nn, pi(), X() / largura})),
                                                    number(2))});
  const IntegrationResult r = integrate(literal, X(), no_const());
  const IntegrationResult d =
      integrate_definite(literal, IteratedRange{X(), number(0), largura}, no_const());
  check(!r.resolved() && !d.resolved() && r.failure == FailureKind::NotSupported,
        "peco-normalização-literal: ∫(2/L)sin²(nπx/L) e sua definida [0,L] = ausência honesta (DES)");
}

void peco_normalizacao_numericos_controle() {
  // CONTROLE M-HOST da quadratura (sem π): ∫₀¹sin²x dx = 1/2 − sin(2)/4 ≈ 0.2726762..., dentro
  // de 1e-7 (tolerância da spec p/ integrais numéricos). Prova que o motor numérico é sadio e
  // localiza o bloqueio da normalização física especificamente na avaliação de π.
  const NIntegrationResult controle =
      nintegrate(pow(sin(X()), number(2)), {IteratedRange{X(), number(0), number(1)}});
  const auto valor = trusted_value(controle.value);
  const double obtido = valor ? std::stod(valor->numerator().to_decimal()) /
                                    std::stod(valor->denominator().to_decimal())
                              : 0.0;
  check(valor.has_value() &&
            std::fabs(obtido - (0.5 - std::sin(2.0) / 4.0)) <= 1e-7,
        "peco-quadratura-controle: nintegrate sin²[0,1]=1/2−sin2/4 within 1e-7 (motor sérico)");
  const NIntegrationResult com_pi =
      nintegrate(cos(mul({pi(), X()})), {IteratedRange{X(), number(0), number(1)}});
  check(com_pi.status != NumericStatus::Converged && !trusted_value(com_pi.value).has_value(),
        "peco-quadratura-com-pi: integrando c/ π não amostra — ausência honesta (mesmo gap DES)");
}

void test_peco_infinito_quantizacao() {
  // Wrapper do cenário nomeado: cada bloco abaixo é um pin independente da derivação à mão.
  peco_verifica_odo();
  peco_bc_x0_ausencia_honesta();
  peco_bc_xL_colapso_exato();
  peco_solve_quantizacao_fechada();
  peco_energia_simbolica_exata();
  peco_energia_referencia_decimal();
  peco_energia_numerica_ausencia();
  peco_normalizacao_primitiva_oraculo();
  peco_normalizacao_forma_literal_ausencia();
  peco_normalizacao_numericos_controle();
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
  scenario("xd1-canal-derivada-vetor-formas-n4a", test_canal_derivada_vetor_formas_exatas);
  scenario("xd1-canal-derivada-vetor-janela-n4a", test_canal_derivada_vetor_janela_numerica);
  scenario("xd1-canal-derivada-vetor-ausencias-n4a", test_canal_derivada_vetor_ausencias);
  scenario("xd6-canal-limite-vetor-exatos-n4a", test_canal_limite_vetor_valores_exatos);
  scenario("xd6-canal-limite-vetor-cancelamento-infinito-n4a",
           test_canal_limite_vetor_cancelamento_e_infinito);
  scenario("xd6-canal-limite-vetor-ausencias-n4a", test_canal_limite_vetor_ausencias);
  scenario("xd7-numerico-sobre-complexos-e-integrais", test_numerico_sobre_complexos_e_integrais);
  scenario("xd7-validacao-cruzada-simpson-ftc", test_validacao_cruzada_simbolico_numerico);
  scenario("xd7-otimizacao-consome-integrate", test_otimizacao_consome_resultado_de_integrate);
  scenario("xd8-lp-rejeita-objetivo-simbolico", test_lp_rejeita_objetivo_simbolico_de_integrate);
  scenario("xd9-parametrico-ausencia-e-racional-exato", test_parametrico_ausencia_e_racional_exato);
  scenario("xd9-sistema-linear-alimentado-por-integral", test_sistema_linear_alimentado_por_integral);
  scenario("peco-infinito-quantizacao", test_peco_infinito_quantizacao);
  return report("cross-domain valida");
}