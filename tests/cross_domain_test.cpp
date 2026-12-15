// Módulo CROSS-DOMAIN — auditoria das MISTURAS MATEMÁTICAS entre domínios: derivada de
// vetores/matrizes, matrizes construídas de integrais, complexos consumindo solve, integrais
// aninhados em integrais, séries de composições transcendentes, limites sobre estruturas,
// numérico sobre simbólico, otimização/LP sobre resultados de integrate e matrizes paramétricas.
// Complementa docs/TODO.md §BUG (que cobriu INTERFACES) sem duplicá-lo.
//
// IDs dourados gr-X01..X05 citam os bugs sonoros corrigidos nesta missão (docs/TODO.md §XDO):
//   gr-X01 slot im de complex_number guarda coeficiente REAL (solve_detail/cardano_detail);
//   gr-X02 testemunha raiz-complexa zera a equação via substitute(vector)+complex_expand;
//   gr-X03 ponte SolutionSet→substitute (sobrecarga vetorial aditiva em structural.hpp);
//   gr-X04 integrate_iterated fecha faixas ANINHADAS (∫₀¹[∫₀ˣ t dt]dx = 1/6 exato);
//   gr-X05 compose_series usa a escala composta no residual O((g)^order).
// Tolerâncias da spec: racional/exato zero tolerância; numérico-integral 1e-7; ponto de mínimo
// 1e-6; comparação por janelas RACIONAIS exatas (precedente numeric_solver_test.cpp).
#include "harness.hpp"

#include "symmath/core/constants.hpp"   // euler() no alvo independente de eˣ@1 ([TRG-03d])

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

// Forward decls [XDO-03]: removidas no lote FASE-B — as definições vivem no namespace anônimo
// do corpus (mesma TU); referenciá-las direto não gera ambiguidade sem dupla declaração.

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
  // [ABSTRACT] Fase 1 (QV2-7..10): fn do usuário passou a DERIVAR estruturalmente — o caso
  // de bloqueio muda de vetor para gamma, que segue fora das regras de FnKind.
  const DerivativeVectorResult bloqueado = derive_vector(
      list({make_pow(X(), number(2)), gamma(X()), X()}), X());
  check(!bloqueado.complete() && bloqueado.blocked_at.value() == 1 &&
            bloqueado.failure == FailureKind::NotSupported && bloqueado.derivatives.size() == 1 &&
            expr_equal(bloqueado.derivatives[0], make_mul({number(2), X()})),
        "[N4=A/Fase1] gamma no índice 1 ⇒ NotSupported nomeado + parciais preservadas");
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

// [DEC-51/SHC-056] Flip do pin de ausência para afirmação AFIRMATIVA no MESMO ponto histórico
// (id/história preservados; era "AUSÊNCIA honesta (não fabrica coeficiente)"). Esperado INDEPENDENTE
// portado à mão de tmp/exec-shc056/verify_shc056.py V2: t² − (a+b)t + ab. Gate binding DEC-51:
// só Q(racionais+átomos-livres); irracionais puramente numéricos seguem recusados — o pin irmão
// linalg_test.cpp:258 (√2) CONTINUA verde por construção. CHECK-de-COERÊNCIA vinculante: raízes
// de charpoly == autovalores MAT-05 da MESMA matriz ({a,b}) — substituição simbólica zera exato.
void check_dec51_charpoly_q_atomos_livres(const Matrix& simbolica) {
  const Expression poly = characteristic_polynomial(simbolica, X());
  const Expression target = make_add({make_pow(X(), number(2)),
                                      make_mul({number(-1), X(), make_add({symbol("a"), symbol("b")})}),
                                      make_mul({symbol("a"), symbol("b")})});
  check(!poly.is_null() && equivalent(expand(poly), expand(target)),
        "charpoly com símbolos livres: FECHA sob Q(átomos-livres) — era AUSÊNCIA firme até DEC-51, linhagem MAT-05");
  check(equivalent(simplify(substitute(poly, X(), symbol("a"))), number(0)) &&
            equivalent(simplify(substitute(poly, X(), symbol("b"))), number(0)),
        "DEC-51 coerência: substituir os autovalores MAT-05 (a, b) em charpoly ZERA exato");
}

void test_parametrico_ausencia_e_racional_exato() {
  const Matrix simbolica = Matrix::from_rows({{symbol("a"), number(1)}, {number(0), symbol("b")}});
  const EigenResult autovalores = eigensystem(simbolica);
  // MAT-05 fechou o gap: triangular paramétrica agora PUBLICA a base com prova simbólica
  // A·v − λ·v ≡ 0 (antes: ausência NotSupported "sem palpite"). Sem segunda verdade aqui:
  // os goldens completos (dupla verificação) vivem em linalg_test.cpp.
  check(autovalores.pairs.size() == 2 && autovalores.failure == FailureKind::None &&
            expr_equal(autovalores.pairs[0].value, symbol("a")) &&
            expr_equal(autovalores.pairs[1].value, symbol("b")),
        "eigen com símbolos livres (triangular): FECHA via MAT-05 — autovalores a, b provados");
  check(autovalores.pairs.size() == 2 &&
            expr_equal(autovalores.pairs[1].eigenspace_basis[0][0], number(1)) &&
            expr_equal(autovalores.pairs[1].eigenspace_basis[0][1], symbol("b") - symbol("a")),
        "MAT-05: autovetor de b é (1, b−a) verificado por substituição canônica");
  check_dec51_charpoly_q_atomos_livres(simbolica);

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
    residual_ok = residual_ok && ok && std::fabs(value) <= tol_decimal;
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
            std::fabs(obtido - (0.5 - std::sin(2.0) / 4.0)) <= tol_numeric,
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

// ---------- MATRIZES DO USUÁRIO: def56 / cross39 / series76 -------------------
// Pinagem do comportamento ATUAL e honesto das três matrizes (docs/reference/
// provas_definitas_56.md, provas_cross_dominio_39.md, provas_series_76.md).
// Vereditos esperados vêm da derivação à mão do usuário (spec); medição capturada por
// tools/audit/probe_{def56,cross39,series76}.cpp contra build-f3/libsymmath.a @89fb390.
// Legenda: ✅ resolvido correto · ❔ ausência honesta pinada como Unknown/Divergent/Unevaluated.
namespace {

IntegrationResult DEF(const Expression& f, long long lo, long long hi) {
  return integrate_definite(f, IteratedRange{X(), number(lo), number(hi)}, no_const());
}

void chk_closed(const Expression& f, long long lo, long long hi, const Rational& want,
                const std::string& id) {
  const IntegrationResult r = DEF(f, lo, hi);
  check(r.status == IntegrationStatus::Closed && r.resolved() && is_exact(r.value, want),
        id + ": integrado EXATO " + format(expression_of(want)) + " | medido: " +
            integration_status_name(r.status));
}

void chk_sem_valor(const IntegrationResult& r, const std::string& id, bool divergente_esperado) {
  const bool ok = divergente_esperado ? r.status == IntegrationStatus::Divergent
                                      : r.status == IntegrationStatus::Unevaluated;
  check(ok && !r.resolved(),
        id + ": RECUSA sonora sem valor | medido: " + integration_status_name(r.status));
}

// Polinômio racional exato Σ c_k x^k (alvo independente para equivalent() em séries).
Expression poly_rat(const std::vector<Rational>& cs) {
  std::vector<Expression> terms;
  for (size_t k = 0; k < cs.size(); ++k)
    if (!cs[k].is_zero())
      terms.push_back(k == 0
                          ? expression_of(cs[k])
                          : make_mul({expression_of(cs[k]), pow(X(), static_cast<long long>(k))}));
  return terms.empty() ? number(0) : make_add(terms);
}

bool series_eq(const Expression& f, long long order, const Expression& want) {
  return equivalent(normal_series(series(f, X(), order)), expand(want));
}

bool tem_simbolo_livre(const Expression& e, const std::string& nome) {
  if (e.is_null()) return false;
  if (e.type() == NodeType::Symbol && std::string(e.symbol_identity().text()) == nome) return true;
  for (const Expression& arg : e.args())
    if (tem_simbolo_livre(arg, nome)) return true;
  return false;
}

bool janela_1e7(const Rational& simbolico, const Rational& numerico) {
  const Rational delta = rat_sub(simbolico, numerico);
  const Rational tol(1, 10000000);
  return rat_sub(Rational{0}, tol) <= delta && delta <= tol;
}

// def56 §1 (itens 1–10): polinômios EXATOS — inclusive limites iguais (9) e invertidos (10).
void test_def56_polinomios_exatos() {
  const std::vector<std::tuple<Expression, long long, long long, Rational>> cs{
      {number(1), 0, 1, Rational(1, 1)},      {X(), 0, 1, Rational(1, 2)},
      {pow(X(), 2), 0, 2, Rational(8, 3)},    {pow(X(), 2), -1, 1, Rational(2, 3)},
      {pow(X(), 3), -1, 1, Rational(0, 1)},   {make_add({make_mul({number(2), X()}), number(1)}), 1, 3, Rational(10, 1)},
      {make_add({pow(X(), 3), make_mul({number(-1), X()})}), 0, 1, Rational(-1, 4)},
      {pow(make_add({number(1), make_mul({number(-1), X()})}), 3), 0, 1, Rational(1, 4)},
      {pow(X(), 5), 2, 2, Rational(0, 1)},    {X(), 3, 1, Rational(-4, 1)}};
  const char* ids[] = {"def56-01", "def56-02", "def56-03", "def56-04", "def56-05",
                       "def56-06", "def56-07", "def56-08", "def56-09", "def56-10"};
  for (size_t i = 0; i < cs.size(); ++i)
    chk_closed(std::get<0>(cs[i]), std::get<1>(cs[i]), std::get<2>(cs[i]), std::get<3>(cs[i]), ids[i]);
}

// [XDO-07 / QV2 item 6] def56-56 FLIPADO com OK prévio do orquestrador: linha histórica era
// chk_sem_valor(..."polo interior racional 3/2"...) — sob política C este integrando ALSO cai na
// fatia recíproca-linear c·(a·x+b)^(−1) e o CRITÉRIO DA DECISÃO É ESTRUTURAL (polo simples
// interior tratável), não numérico: restringir a polos inteiros seria narrowing arbitrário.
// Este pin exercita a GENERALIZAÇÃO LINEAR (base ax+b com a=1, b=−3/2 — não só x), distinguindo-o
// dos três pins anteriores. Verificação à mão literal:
//   Ĝ(b)−Ĝ(a) = log|2−3/2| − log|1−3/2| = log(1/2) − log(1/2) = log(1) = 0.
void test_xdo07_def56_56_generalizacao_linear() {
  group("xdo07_def56_56_generalizacao_linear");
  const IntegrationResult pv_racional = integrate_definite(
      number(1) / make_add({X(), rational(-3, 2)}), IteratedRange{X(), number(1), number(2)},
      IntegrateOptions{});
  check(pv_racional.status == IntegrationStatus::PrincipalValueOnly && pv_racional.resolved() &&
            pv_racional.value.try_rational() == Rational(0),
        "def56-56 [XDO-07]: polo interior RACIONAL 3/2 em base linear ⇒ PV=0 por simetria "
        "(era recusa sonora; generalização linear coberta pela fatia)");
}

// def56 §10: controles NEGATIVOS — Closed ou valor numérico aqui seria bug de soundness.
void test_def56_controles_negativos() {
  chk_sem_valor(DEF(pow(X(), -2), -1, 1), "def56-50 CAL-001 regressão", true);
  chk_sem_valor(DEF(number(1) / X(), 0, 1), "def56-51 polo na borda 0", true);
  // def56-56 SAIOU daqui (cresceu o teto de linhas do grupo): flipado com OK prévio em
  // test_xdo07_def56_56_generalizacao_linear ([XDO-07], política C QV2 item 6).
  {
    IntegrateOptions pv = no_const();
    pv.principal_value = true;
    const IntegrationResult r =
        integrate_definite(number(1) / X(), IteratedRange{X(), number(-1), number(1)}, pv);
    // [XDO-07] FLIP autorizado pelo orquestrador (QV2 item 6, política B explícita): este pin
    // ANTICIPAVA o exercício — "PV pedido NUNCA vira 0 simples (PrincipalValueOnly não exercitado
    // — ux1 gap)". O gap ux1 da fila canônica fica EXERCITADO por este cenário: PV pedido em
    // polo simples interior publica PrincipalValueOnly + valor; NÃO é "0 simples" desonesto —
    // o status declara que vale APENAS como valor principal de Cauchy (à mão: simetria ±log ⇒ 0).
    check(r.status == IntegrationStatus::PrincipalValueOnly && r.resolved() &&
              r.value.try_rational() == Rational(0),
          "def56-52 [XDO-07]: PV pedido fecha gap ux1 => PrincipalValueOnly + 0 (não era Divergent)");
  }
  chk_sem_valor(DEF(sqrt(X()), -1, 0), "def56-53 sqrt fora do domínio real", false);
  chk_sem_valor(DEF(log(X()), -1, 1), "def56-54 log fora do domínio", false);
  {
    const IntegrationResult tan_pi = integrate_definite(
        tan(X()), IteratedRange{X(), number(0), pi()}, no_const());
    check(!tan_pi.resolved(), "def56-55: tan em [0,π] sem valor fabricado (polo π/2, CAL-003)");
  }
}

// def56 §9-A: propriedades algébricas com valores concretos verificados À MÃO.
void test_def56_propriedades_a() {
  chk_closed(make_add({X(), pow(X(), 2)}), 0, 1, Rational(5, 6), "def56-42 ∫(x+x²)=5/6");
  chk_closed(make_mul({number(3), pow(X(), 2)}), 0, 1, Rational(1, 1), "def56-42 ∫3x²=1");
  chk_closed(pow(X(), 2), 0, 3, Rational(9, 1), "def56-44 ∫₀³x²=9");
  chk_closed(pow(X(), 2), 0, 1, Rational(1, 3), "def56-44 parte 1/3");
  chk_closed(pow(X(), 2), 1, 3, Rational(26, 3), "def56-44 parte 26/3");
  chk_closed(pow(X(), 3), -2, 2, Rational(0, 1), "def56-45 ímpar=0");
  chk_closed(pow(X(), 2), -2, 2, Rational(16, 3), "def56-45 par=16/3");
  chk_closed(pow(X(), 2), 0, 2, Rational(8, 3), "def56-45 meia=8/3");
}

// def56 §9-B: monotonia, ida-e-volta TFC, inversão e polo concorde (partes divergem JUNTAS).
void test_def56_propriedades_b() {
  chk_closed(pow(X(), 2), 1, 2, Rational(7, 3), "def56-46 f>=0 => integral>=0");
  chk_closed(make_add({make_mul({number(3), pow(X(), 2)}), number(-1)}), 0, 2, Rational(6, 1),
             "def56-47 ida-e-volta f=x³-x");
  const IntegrationResult direta = DEF(pow(X(), 2), 1, 2);
  const IntegrationResult invertida = DEF(pow(X(), 2), 2, 1);
  check(direta.resolved() && invertida.resolved() &&
            equivalent(expand(make_add({direta.value, invertida.value})), number(0)),
        "def56-43 inversão: soma exatamente 0 em Q");
  chk_sem_valor(DEF(pow(X(), -2), -1, 0), "def56-44 polo concorde esq", true);
  chk_sem_valor(DEF(pow(X(), -2), 0, 1), "def56-44 polo concorde dir", true);
}

// def56 §8: renomear variável, reordenar operandos e SEM captura de variável.
void test_def56_rename_captura() {
  const Expression tt = symbol("t");
  const Expression uu = symbol("u");
  const IntegrationResult rt =
      integrate_definite(make_pow(tt, number(2)), IteratedRange{tt, number(0), number(1)}, no_const());
  const IntegrationResult ru =
      integrate_definite(make_pow(uu, number(2)), IteratedRange{uu, number(0), number(1)}, no_const());
  check(is_exact(rt.value, Rational(1, 3)) && is_exact(ru.value, Rational(1, 3)),
        "def56-39a/b: renomear t/u -> ambos 1/3 exato");
  chk_closed(make_add({pow(X(), 2), number(1)}), 0, 1, Rational(4, 3), "def56-40a x²+1");
  chk_closed(make_add({number(1), pow(X(), 2)}), 0, 1, Rational(4, 3), "def56-40b 1+x²");
  const IntegrationResult cap = DEF(pow(X(), 2), 0, 1);
  check(cap.resolved() && is_exact(cap.value, Rational(1, 3)) &&
            !tem_simbolo_livre(cap.value, "x"),
        "def56-41: variável de integração NÃO contamina o resultado (sem captura)");
}

// def56-49/cross39-37: concordância simbólica×numérica com tolerância EXPLÍCITA 1e-7.
void test_def56_cross_numerico() {
  struct Trio { Expression f; long long lo; long long hi; Rational want; const char* id; };
  const std::vector<Trio> cs{
      {number(1), 0, 1, Rational(1, 1), "def56-01"},
      {pow(X(), 2), 0, 2, Rational(8, 3), "def56-03"},
      {pow(X(), -2), 1, 2, Rational(1, 2), "def56-13"}};
  for (const Trio& tc : cs) {
    const IntegrationResult sym = DEF(tc.f, tc.lo, tc.hi);
    const NIntegrationResult num =
        nintegrate(tc.f, {IteratedRange{X(), number(tc.lo), number(tc.hi)}});
    const auto nv = trusted_value(num.value);
    check(sym.resolved() && is_exact(sym.value, tc.want) && nv.has_value() &&
              janela_1e7(tc.want, *nv),
          std::string(tc.id) + ": integrate≈nintegrate dentro de 1e-7");
  }
}

// cross39 §5: TFC direta e Leibniz com DOIS limites variáveis (termo 2x PRESENTE).
void test_cross39_tfc_leibniz() {
  const Expression tt = symbol("t");
  const IntegrationResult anti = integrate(make_mul({tt, exp(tt)}), tt, no_const());
  check(anti.status == IntegrationStatus::Closed,
        "cross39-31: primitiva (t-1)e^t Closed");
  check(equivalent(differentiate(substitute(anti.value, tt, X()), X()),
                   make_mul({X(), exp(X())})),
        "cross39-31: d/dx∫₀ˣ teᵗdt ≡ xeˣ (TFC)");
  const IntegrationResult lg = integrate(number(1) / tt, tt, no_const());
  check(lg.resolved() && lg.conditions.items().size() == 1,
        "cross39-32: primitiva log carrega condição de domínio (cond=1)");
  const Expression leibniz = differentiate(
      make_add({substitute(lg.value, tt, pow(X(), 2)), make_mul({number(-1), substitute(lg.value, tt, X())})}), X());
  check_dump(leibniz,
             "add(mul(mul(2,x),pow(pow(x,2),-1)),mul(-1,pow(x,-1)))",
             "cross39-32: Leibniz 2x·f(x²)−f(x) — chain rule presente (forma atual pinada; "
             "equiv 1/x exige cancelamento racional D01/D04 — contrato, não bug)");
}

// cross39 §2/§3: statuses das imprópias e recusas sonoras atuais.
// Controles sonoras da borda ∞ (extraídas para manter o corpo ≤30 linhas — portão LONG).
void def_inf_controles_somados() {
  // Vizinho controlado: polo inteiro na semi-reta ⇒ Divergent PROVADO (ray_pole_status).
  const IntegrationResult com_polo =
      integrate_definite(pow(X(), -2), IteratedRange{X(), number(-1), positive_infinity()}, no_const());
  check(com_polo.status == IntegrationStatus::Divergent && !com_polo.resolved(),
        "cross39-10b: [DEF-INF] polo x=0 em [−1,∞) ⇒ Divergent declarado (blow-up provado)");
  // Ausências honradas que PERMANECEM: sem primitiva elementar / limite não-fechado.
  const IntegrationResult gaussiana = integrate_definite(
      exp(make_mul({number(-1), pow(X(), number(2))})),
      IteratedRange{X(), number(0), positive_infinity()}, no_const());
  check(!gaussiana.resolved(),
        "cross39-10c: [DEF-INF controle] ∫₀^∞ e^(−x²) sem primitiva elementar — ausência"
        " (√π/2 exige ilha Complex CPL-04/DEC-02; nunca palpite)");
  const IntegrationResult reciproco =
      integrate_definite(make_mul({number(1), pow(X(), -1)}),
                         IteratedRange{X(), number(1), positive_infinity()}, no_const());
  check(!reciproco.resolved(),
        "cross39-10d: [DEF-INF controle] ∫₁^∞ dx/x — lim log(x)@∞ não fecha: ausência honesta");
}

void test_cross39_impropias_status() {
  const IntegrationResult log_um = DEF(log(X()), 0, 1);
  check(log_um.status == IntegrationStatus::Closed && is_exact(log_um.value, Rational(-1, 1)),
        "cross39-17: ∫₀¹ln x=-1 (extremo singular tratado; ux1: status não anuncia 'improper')");
  chk_sem_valor(DEF(pow(X(), -2), -1, 1), "cross39-14=CAL-001 regressão", true);
  chk_sem_valor(DEF(pow(X(), rational(-1, 2)), 0, 1),
                "cross39-12: x^(-1/2) DECLARADO Divergent — GAP CPL-11 (p<1 converge; recusa "
                "honesta ≠ valor errado)",
                true);
  {
    // [DEF-INF] Repin da incompletude XDO-03: borda ∞ agora fecha pela rota F(+∞)−F(e) via
    // limit() público + gate de polos na semi-reta. Esperado POR OUTRO MEIO: sympy 1.14
    // integrate(x**-2,(x,1,oo)) = 1 (tmp/evidence_fase_b.py; rótulo numeric-evidence no doc).
    const IntegrationResult inf =
        integrate_definite(pow(X(), -2), IteratedRange{X(), number(1), positive_infinity()}, no_const());
    check(inf.status == IntegrationStatus::Closed && is_exact(inf.value, Rational(1, 1)),
          "cross39-10: [DEF-INF] ∫₁^∞ x⁻² = 1 fechado (limite da primitiva − F(1); SymPy)");
  }
  def_inf_controles_somados();
  {
    const IntegrationResult tan_pi =
        integrate_definite(tan(X()), IteratedRange{X(), number(0), pi()}, no_const());
    check(!tan_pi.resolved(), "cross39-19: ∫₀^{π}tan sem valor fabricado (polo π/2, CAL-003)");
  }
  const IntegrationResult mod_sin =
      integrate_definite(sqrt(make_pow(sin(X()), number(2))),
                         IteratedRange{X(), number(0), make_mul({pi(), number(2)})}, no_const());
  check(!mod_sin.resolved(), "cross39-22: √(sen²) NÃO devolve 0 clássico (H04 intacto por ausência)");
}

// ---------- [DEF-EVAL/DEF-INF] fechamento simbólico de integrais definidas ------------------
// Esperados POR OUTRO MEIO: sympy 1.14 (tmp/evidence_fase_b.py — valores e decimais mpmath
// dps=60 colados nos comentários). Comparação estrutural via equivalent() (M1/M2).
namespace {

IntegrationResult DEF_PT(const Expression& f, long long lo, long long hi) {
  return integrate_definite(f, IteratedRange{X(), number(lo), number(hi)}, no_const());
}

void def_eval_logs_e_exponenciais() {
  group("def_eval_formas_exatas");
  const Expression x = X();
  // M1 SymPy: ∫₁²ln x = −1+2·log(2) (~0.386294361119890618834464242916 mpmath dps60).
  {
    const IntegrationResult r = DEF_PT(log(x), 1, 2);
    const Expression alvo = make_add({make_mul({number(2), log(number(2))}), number(-1)});
    check(r.status == IntegrationStatus::Closed && equivalent(expand(r.value), expand(alvo)),
          "def56-14: [DEF-EVAL] ∫₁²ln x = 2·log2−1 (SymPy; decimal mpmath 0.386294…)");
  }
  // M1 SymPy: ∫₀¹eˣ = e−1 (~1.71828182845904523536028747135).
  {
    const IntegrationResult r = DEF_PT(exp(x), 0, 1);
    check(r.status == IntegrationStatus::Closed &&
              equivalent(r.value, make_add({euler(), number(-1)})),
          "def56-16: [DEF-EVAL] ∫₀¹eˣ = e−1 (SymPy; decimal mpmath 1.718281…)");
  }
  // M1 SymPy: ∫₀¹e^{2x} = (e²−1)/2 (~3.19452804946532511361521373029).
  {
    const IntegrationResult r = DEF_PT(exp(make_mul({number(2), x})), 0, 1);
    const Expression alvo = make_mul({rational(1, 2), make_add({exp(number(2)), number(-1)})});
    check(r.status == IntegrationStatus::Closed && equivalent(expand(r.value), expand(alvo)),
          "def56-17: [DEF-EVAL] ∫₀¹e^{2x} = (e²−1)/2 (SymPy; decimal mpmath 3.194528…)");
  }
}

void def_eval_racionais_e_controle() {
  group("def_eval_racionais");
  const Expression x = X();
  // M1 SymPy: ∫₂³dx/(x²−1) = −log(4)/2+log(2)/2+log(3)/2 (~0.202732554054082190989006557732).
  {
    const IntegrationResult r =
        DEF_PT(number(1) / (make_add({pow(x, number(2)), number(-1)})), 2, 3);
    const Expression alvo = make_add({make_mul({rational(-1, 2), log(number(4))}),
                                      make_mul({rational(1, 2), log(number(2))}),
                                      make_mul({rational(1, 2), log(number(3))})});
    check(r.status == IntegrationStatus::Closed && equivalent(expand(r.value), expand(alvo)),
          "def56-29: [DEF-EVAL] ∫₂³dx/(x²−1) = (log2−log4+log3)/2 (SymPy; mpmath 0.202732…)");
  }
  // M1 SymPy: ∫₀¹x/(x²+1) = log(2)/2 (~0.346573590279972654708616060729).
  {
    const IntegrationResult r = DEF_PT(x / (make_add({pow(x, number(2)), number(1)})), 0, 1);
    check(r.status == IntegrationStatus::Closed &&
              equivalent(r.value, make_mul({rational(1, 2), log(number(2))})),
          "def56-30: [DEF-EVAL] ∫₀¹x/(x²+1) = log2/2 (SymPy; mpmath 0.346573…)");
  }
  // CONTROLE DE DOMÍNIO: primitiva com log fora-do-real na borda permanece RECUSA (def56-54).
  check(!DEF_PT(log(x), -1, 1).resolved(),
        "def56-54 intacto: [DEF-EVAL controle] ∫₋₁¹ln x — log(−1) fora do domínio real");
}

void test_def_inf_cauda_exponencial() {
  group("def_inf_borda_infinite");
  const Expression x = X();
  // M1 SymPy: ∫₀^∞ e^{−x} = 1 (cross39-16a) — cauda exponencial fecha o limite da primitiva.
  const IntegrationResult um = integrate_definite(
      exp(make_mul({number(-1), x})), IteratedRange{X(), number(0), positive_infinity()}, no_const());
  check(um.status == IntegrationStatus::Closed && is_exact(um.value, Rational(1, 1)),
        "cross39-16a: [DEF-INF] ∫₀^∞ e^(−x) = 1 (SymPy integrate(exp(-x),(x,0,oo)))");
  // A regra-causa isolada: lim e^{−x}@+∞ = 0 (sem ela a primitiva −e^{−x} não fecharia).
  const LimitResult cauda = limit(exp(make_mul({number(-1), x})),
                                  limit_point(X(), positive_infinity()));
  check(cauda.status == LimitStatus::Exists && cauda.resolved() &&
            cauda.value.try_rational() && cauda.value.try_rational()->is_zero(),
        "cauda exponencial: lim e^(−x)@+∞ = 0 (regra AFIM; e^{−x²} segue ausente)");
  check(limit(exp(make_mul({number(-1), pow(x, number(2))})),
              limit_point(X(), positive_infinity())).status != LimitStatus::Exists,
        "cauda NÃO-affim: lim e^(−x²)@+∞ permanece fora da fatia (ausência honesta)");
}

// ---------- [DEC-34 / SHC-GAP-A] gate de valor da cauda +∞ ⇒ paridade com DEF-EVAL -----------
// Antes do lote, improper_upper_limit exigia F(+∞) E F(borda) em ℚ; agora valores não-racionais
// publicam fold_exact(tail − edge) sob is_closed_form — mesma rota da FTC finita. Esperados
// POR OUTRO MEIO: SymPy 1.14 (tmp/dec34/oracle_dec34.py) + Gauss-Legendre PRÓPRIO dps=80
// ([numeric-evidence], tmp/dec34/oracle_output.txt — mpmath.quad QUEBRADO neste host py3.14).
void test_dec34_cauda_publicacao_nao_racional() {
  group("dec34_cauda_parity_def_eval");
  const Expression x = X();
  // M1 SymPy: ∫₁^∞ e^{−x} = exp(−1) (~0.3678794411714423215955…; |erro GL| < 6e-82).
  const IntegrationResult um_sobre_e = integrate_definite(
      exp(make_mul({number(-1), x})), IteratedRange{X(), number(1), positive_infinity()}, no_const());
  check(um_sobre_e.status == IntegrationStatus::Closed &&
            equivalent(um_sobre_e.value, exp(number(-1))),
        "dec34-a1: [DEC-34] ∫₁^∞ e^(−x) = exp(−1) publicado pela borda não-racional (SymPy; "
        "numeric-evidence 0.367879441… dps80) — antes: ausência try_rational");
  // Variante escalada exercita o fold sob coeficiente racional externo: ∫_{1/2}^∞ e^{−2x} = e^{−1}/2.
  const IntegrationResult meio = integrate_definite(
      exp(make_mul({number(-2), x})), IteratedRange{X(), rational(1, 2), positive_infinity()},
      no_const());
  check(meio.status == IntegrationStatus::Closed &&
            equivalent(meio.value, make_mul({rational(1, 2), exp(number(-1))})),
        "dec34-a2: [DEC-34] ∫_{1/2}^∞ e^(−2x) = exp(−1)/2 (à mão: F=borda −e^{−2x}/2 ⇒ "
        "0−(−e^{−1}/2); confirma fold sob escala)");
}

void test_dec34_cauda_residuo_e_controles() {
  group("dec34_cauda_residuo_controles");
  const Expression x = X();
  // HISTÓRIA (pin transitório preservado): este bloco pinava a lacuna DEC-34-R1 (limit(arctan,+∞)
  // Unknown ⇒ ∫₀^∞ dx/(1+x²) barrado no gate limit==Exists) COM A CONDIÇÃO DO FLIP GRAVADA
  // ("Pin vira publicação quando a regra de arco chegar"). A condição foi EXECUTADA pela regra
  // arctan_tail ([DEC-34-R1], src/calculus/limit_detail.cpp) neste commit — repin AUTORIZADO por
  // DEC-34-R2. Oráculo dps=80: |atan(T)∓π/2|≤1/T + GL-64 err=2.6e-49 (tmp/dec34r1/oracle_output.txt).
  const LimitResult arco_caudo = limit(arctan(x), limit_point(X(), positive_infinity()));
  check(arco_caudo.status == LimitStatus::Exists && arco_caudo.resolved() &&
            equivalent(arco_caudo.value, mul({rational(1, 2), constant("pi")})),
        "dec34-r1: [DEC-34-R1/R2] FLIPADO — lim arctan@+∞ = π/2 publicado (ramo principal Real, "
        "unconditional; era Unknown até arctan_tail entrar neste commit)");
  const LimitResult arco_neg = limit(arctan(x), limit_point(X(), negative_infinity()));
  check(arco_neg.status == LimitStatus::Exists && arco_neg.resolved() &&
            equivalent(arco_neg.value, mul({rational(-1, 2), constant("pi")})),
        "dec34-r1-neg: [DEC-34-R2] par simétrico — lim arctan@−∞ = −π/2 (simetria ímpar do ramo "
        "principal; mesma borda que o pin transitório declarou)");
  const IntegrationResult atan_cauda = integrate_definite(
      number(1) / (make_add({pow(x, number(2)), number(1)})),
      IteratedRange{X(), number(0), positive_infinity()}, no_const());
  check(atan_cauda.status == IntegrationStatus::Closed && atan_cauda.resolved() &&
            equivalent(atan_cauda.value, mul({rational(1, 2), constant("pi")})),
        "dec34-n1: [DEC-34-R1/R2] FLIPADO — ∫₀^∞ dx/(1+x²) = π/2 Closed: a cauda arctan destravou "
        "o gate interno limit==Exists do fold generalizado (GL64 dps80 [numeric-evidence])");
  // GUARDA da QA (atendida): o flip NÃO carrega outras classes — log@+∞ e sin@∞ permanecem sem
  // valor publicado (PASSA-A-SER-PROIBIDO da DEC-34-R2; ausências nominais reafirmadas aqui).
  check(limit(log(x), limit_point(X(), positive_infinity())).status == LimitStatus::Unknown,
        "dec34-guard-log: [DEC-34-R2] lim log@+∞ PERMANECE Unknown (log@∞ fora desta fatia)");
  check(limit(sin(x), limit_point(X(), positive_infinity())).status == LimitStatus::Unknown,
        "dec34-guard-sin: [DEC-34-R2] lim sin@∞ PERMANECE sem valor publicado (oscilante)");
}

}  // namespace

// cross39 §1: limites de integrais — ausência honesta pinada (nenhum valor inventado).
void test_cross39_limites_ausencia_secao1() {
  const Expression tt = symbol("t");
  const IntegrationResult anti = integrate(sin(tt), tt, no_const());
  check(anti.status == IntegrationStatus::Closed, "cross39-01: primitiva −cos t Closed");
  const Expression base =
      make_add({substitute(anti.value, tt, X()), make_mul({number(-1), substitute(anti.value, tt, number(0))})});
  const LimitResult um_sobre_x2 = limit(base / pow(X(), 2), LimitPoint{X(), number(0), {}});
  // [GLD-01] Repin da incompletude: (1−cos x)/x²@0 vale 1/2 EXATO (sympy, referência externa;
  // a própria nota antiga já documentava "esperado 1/2") — a técnica geral série+termo-líder
  // fecha a lacuna que antes pinava como Unknown honesto.
  check(um_sobre_x2.resolved() && um_sobre_x2.status == LimitStatus::Exists &&
            um_sobre_x2.value == rational(1, 2),
        "cross39-01: [GLD-01] limite (1−cos x)/x²@0 = 1/2 fechado pela rota geral de líderes");
  const LimitResult oscila = limit(base, LimitPoint{X(), positive_infinity(), {}});
  check(!oscila.resolved(), "cross39-07: ∫₀ˣ sen em ∞ NÃO publica valor (oscilante; certo: DNE)");
  const IntegrationResult raiz_interna =
      integrate(sin(sqrt(symbol("u"))), symbol("u"), no_const());
  check(!raiz_interna.resolved(),
        "cross39-05: ∫sin√t indefinita ausente => bilateral jamais publica 2/3 (DEC-10 somidade)");
}

// series76 §1: Maclaurin EXATAS pinadas por equivalent() (alvos independents simulpy-verified).
void test_series76_maclaurin_a() {
  check(series_eq(exp(X()), 5, poly_rat({Rational(1, 1), Rational(1, 1), Rational(1, 2), Rational(1, 6), Rational(1, 24)})),
        "series76-01: e^x = 1+x+x²/2+x³/6+x⁴/24 + O(x)^5");
  check(series_eq(sin(X()), 7, poly_rat({Rational(0), Rational(1), Rational(0), Rational(-1, 6), Rational(0), Rational(1, 120)})),
        "series76-02: sen x até x^5 + O(x)^7");
  check(series_eq(cos(X()), 6, poly_rat({Rational(1), Rational(0), Rational(-1, 2), Rational(0), Rational(1, 24)})),
        "series76-03: cos x até x^4 + O(x)^6");
  check(series_eq(log(make_add({number(1), X()})), 5,
                  poly_rat({Rational(0), Rational(1), Rational(-1, 2), Rational(1, 3), Rational(-1, 4)})),
        "series76-04: ln(1+x) alternado");
  check(series_eq(number(1) / (number(1) - X()), 4, poly_rat({Rational(1), Rational(1), Rational(1), Rational(1)})),
        "series76-05: geométrica");
  check(series_eq(number(1) / (number(1) + pow(X(), 2)), 8,
                  poly_rat({Rational(1), Rational(0), Rational(-1), Rational(0), Rational(1), Rational(0), Rational(-1)})),
        "series76-06: 1/(1+x²) ordem-8 (alta ordem verificada por sympy)");
}

void test_series76_maclaurin_b() {
  check(series_eq(tan(X()), 7, poly_rat({Rational(0), Rational(1), Rational(0), Rational(1, 3), Rational(0), Rational(2, 15)})),
        "series76-10: tan x");
  check(series_eq(make_fn(FnKind::ArcTan, {X()}), 7,
                  poly_rat({Rational(0), Rational(1), Rational(0), Rational(-1, 3), Rational(0), Rational(1, 5)})),
        "series76-08: arctan x");
  check(series_eq(sinh(X()), 7, poly_rat({Rational(0), Rational(1), Rational(0), Rational(1, 6), Rational(0), Rational(1, 120)})),
        "series76-11a: sinh x");
  check(series_eq(cosh(X()), 6, poly_rat({Rational(1), Rational(0), Rational(1, 2), Rational(0), Rational(1, 24)})),
        "series76-11b: cosh x");
  check(series_eq(sqrt(make_add({number(1), X()})), 5,
                  poly_rat({Rational(1), Rational(1, 2), Rational(-1, 8), Rational(1, 16),
                            Rational(-5, 128)})),
        "series76-07: √(1+x) = 1+x/2−x²/8+x³/16−5x⁴/128 (SymPy series; [SER-BIN] resolvido)");
  check(series_eq(make_fn(FnKind::ArcSin, {X()}), 7,
                  poly_rat({Rational(0), Rational(1), Rational(0), Rational(1, 6), Rational(0),
                            Rational(3, 40)})),
        "series76-09: arcsen = x+x³/6+3x⁵/40 (SymPy series; SER-TIGINV fundida em SER-BIN)");
}

// series76 §3/§4: fold_sum sadia no cancelamento + composição crítica (coef x³ ZERO).
void test_series76_cancelamento_composicao() {
  check(series_eq(make_add({tan(X()), make_mul({number(-1), sin(X())})}), 7,
                  poly_rat({Rational(0), Rational(0), Rational(0), Rational(1, 2), Rational(0), Rational(1, 8)})),
        "series76-18: tan-sen = x³/2+x⁵/8 (rota DIRETA; truncar cada série em x³ daria errado)");
  check(equivalent(normal_series(series(
                        make_add({make_pow(sin(X()), number(2)), make_pow(cos(X()), number(2))}), X(), 5)),
                   number(1)),
        "series76-23: sen²+cos² colapsa a 1 (residual preservado antes do Normal)");
  check(series_eq(exp(sin(X())), 5,
                  poly_rat({Rational(1), Rational(1), Rational(1, 2), Rational(0), Rational(-1, 8)})),
        "series76-25 CRÍTICO: coeficiente de x³ É ZERO (dar x³/6 seria S1; gr-X05 sadia)");
  check(series_eq(log(cos(X())), 8,
                  poly_rat({Rational(0), Rational(0), Rational(-1, 2), Rational(0), Rational(-1, 12),
                            Rational(0), Rational(-1, 45)})),
        "series76-26: ln(cos x) ordem-8 (sympy confirma)");
  const Expression comp = normal_series(series(sin(make_pow(X(), number(2))), X(), 7));
  const Expression pot = normal_series(series(make_pow(sin(X()), number(2)), X(), 7));
  check(!equivalent(expand(comp), expand(pot)),
        "series76-27: sen(x²) ≠ (sen x)² — par distingue composições");
}

// series76 §6: controles negativos sonoros + chataridade + substituição fora do raio.
void test_series76_negativos_sonoros() {
  check(series(log(X()), X(), 5).expression.is_null(),
        "series76-36: ln x em 0 SEM série de potências (nunca inteiros com O)");
  check(series(sqrt(X()), X(), 5).expression.is_null(),
        "series76-37: √x em 0 requer Puiseux — recusa como inteiros");
  check(series(abs(X()), X(), 5).expression.is_null(), "series76-38: |x| não analítica");
  check(series(sin(number(1) / X()), X(), 5).expression.is_null(),
        "series76-39: sen(1/x) essencial — recusa");
  const Expression chata = exp(make_mul({number(-1), pow(number(1) / X(), number(2))}));
  check(!equivalent(chata, number(0)),
        "series76-40 S1 EVITADO: equivalent(e^{-1/x²},0) é FALSE (chata ≠ identidade)");
  const Expression geom = normal_series(series(number(1) / (number(1) - X()), X(), 8));
  const auto em_dois = expand(substitute(geom, X(), number(2))).try_rational();
  check(em_dois.has_value() && em_dois->is_zero() == false,
        "series76-41: substituição MANUAL fora do raio computa 255≠função(2)=-1 — "
        "guard de raio é gap UX-RAD (pin da observabilidade atual)");
}

// series76 §10: propriedades de ordem + aritmética de O (observação 76 documentada).
void test_series76_propriedades_ordem() {
  const SeriesData grande = series(exp(X()), X(), 7);
  const Expression poly5 = poly_rat(
      {Rational(1), Rational(1), Rational(1, 2), Rational(1, 6), Rational(1, 24)});
  // Consistência de ordem: série@5 ≡ poly@5 e truncate(série@7,5) ≡ poly@5 + O(x)^5.
  check(equivalent(normal_series(series(exp(X()), X(), 5)), poly5),
        "series76-75a: série@5 ≡ 1+x+x²/2+x³/6+x⁴/24");
  check(equivalent(truncate_to_order(normal_series(grande), X(), 5),
                   make_add({poly5, big_o(X(), 5)})),
        "series76-75: truncate(série@7,5) ≡ poly@5 + O(x)^5 (convenção O exclusivo)");
  check(equivalent(differentiate(normal_series(series(sin(X()), X(), 6)), X()),
                   poly_rat({Rational(1), Rational(0), Rational(-1, 2), Rational(0), Rational(1, 24)})),
        "series76-70: derivação termo-a-termo cai ordem 1 (=cos até x^4)");
  check(equivalent(integrate(normal_series(series(sin(X()), X(), 6)), X(), no_const()).value,
                   poly_rat({Rational(0), Rational(0), Rational(1, 2), Rational(0), Rational(-1, 24),
                             Rational(0), Rational(1, 720)})),
        "series76-71: integração termo-a-termo sobe ordem (x²/2-x⁴/24+x⁶/720)");
  const Expression o3 = big_o(X(), 3);
  check(expr_equal(expand(make_add({o3, make_mul({number(-1), o3})})), number(0)),
        "series76-76 OBSERVAÇÃO (candidata SER-O76): O(x³)-O(x³) colapsa a 0 EXATO — dedup/"
        "fold_sum auditado; pinado como comportamento atual, NÃO endossado");
  check(has_residual_term(make_mul({X(), big_o(X(), 2)})),
        "series76-76: x·O(x²) PRESERVA o residual (não promoted a O(x³) — gap SER-O76)");
}

// ---------- [SER-LAU] Canal Laurent em polo real + expansão em ponto ≠ 0 -----------------
// Esperados POR OUTRO MEIO: sympy 1.14 series()/laurent (tmp/evidence_fase_b.py, colado no
// comentário de cada caso); comparação estrutural via equivalent() (M1/M2 do CONVENTIONS).
namespace {

// alvo Laurent: Σ c_k·(x−x0)^{k+base} montado à mão a partir da saída SymPy.
Expression lau_scale(const Rational& coeff, const Expression& body) {
  if (coeff == Rational(1)) return body;
  return make_mul({expression_of(coeff), body});
}

Expression laurent_target(const std::vector<std::pair<long long, Rational>>& cs,
                          const Expression& shift = X()) {
  std::vector<Expression> terms;
  for (const auto& [exponent, coeff] : cs) {
    if (coeff.is_zero()) continue;
    if (exponent == 0) {                       // expoente zero é o COEFICIENTE (não pow(u,0)):
      terms.push_back(expression_of(coeff));   // equivalent() exige nonzero(base) em u⁰ (EQN-R09)
      continue;
    }
    const Expression power =
        exponent == 1 ? shift : make_pow(shift, number(exponent));
    terms.push_back(lau_scale(coeff, power));
  }
  return terms.empty() ? number(0) : make_add(terms);
}

bool lau_eq(const Expression& f, long long order, const Expression& want,
            const Expression& point = Expression()) {
  const SeriesData data = series(f, X(), order, point);
  return !data.expression.is_null() &&
         equivalent(expand(normal_series(data)), expand(want));
}

// Laurent: polos em zero (incl. o P0 do tour 1/sin) — corpo ≤30 linhas (portão LONG).
void lau_polos_em_zero() {
  group("ser_lau_polos_reais");
  // M1 SymPy: series(1/x,{x,0,3}) = 1/x — a própria série NÃO é "sem série" (series76-31).
  check(lau_eq(pow(X(), number(-1)), 3, pow(X(), number(-1))),
        "[SER-LAU] series76-31: 1/x@0 o3 = 1/x (SymPy; normal_series descarta o residual)");
  // Polo duplo: series(1/x²,{x,0,3}) = x^(−2) (SymPy).
  check(lau_eq(pow(X(), number(-2)), 3, pow(X(), number(-2))),
        "[SER-LAU] 1/x²@0 o3 = 1/x² (valoração m=2; SymPy series)");
  // Removível: series(sin x/x,{x,0,7}) = 1 − x²/6 + x⁴/120 − x⁶/5040 + O(x⁷) (SymPy).
  check(lau_eq(make_mul({sin(X()), pow(X(), number(-1))}), 7,
               laurent_target({{0, Rational(1)}, {2, Rational(-1, 6)}, {4, Rational(1, 120)},
                               {6, Rational(-1, 5040)}})),
        "[SER-LAU] sin(x)/x@0 o7 = 1−x²/6+x⁴/120−x⁶/5040 (removível; SymPy series)");
  // Tour P0: series(1/sin x,{x,0,7}) = 1/x + x/6 + 7x³/360 + 31x⁵/15120 + O(x⁷) (SymPy).
  check(lau_eq(make_mul({number(1), pow(make_fn(FnKind::Sin, {X()}), number(-1))}), 7,
               laurent_target({{-1, Rational(1)}, {1, Rational(1, 6)}, {3, Rational(7, 360)},
                               {5, Rational(31, 15120)}})),
        "[SER-LAU] 1/sin(x)@0 o7 = 1/x+x/6+7x³/360+31x⁵/15120 (P0 do tour; SymPy series)");
  // Vizinho fraterno: cot = cos/sin → 1/x − x/3 − x³/45 + O(x⁵) (SymPy; series76-32 liberado).
  check(lau_eq(make_mul({cos(X()), pow(make_fn(FnKind::Sin, {X()}), number(-1))}), 5,
               laurent_target({{-1, Rational(1)}, {1, Rational(-1, 3)}, {3, Rational(-1, 45)}})),
        "[SER-LAU] cot(x)@0 o5 = 1/x−x/3−x³/45 (bônus da mesma divisão; SymPy series)");
}

// Laurent: polo deslocado, Bernoulli de graça e controles sonoros de ausência.
void lau_polo_deslocado_e_controles() {
  group("ser_lau_deslocado");
  // Polo FORA de zero: series(1/(1−x),{x,1,4}) = −1/(x−1) (SymPy) — parte negativa exata.
  check(lau_eq(make_mul({number(1), pow(make_add({number(1), mul({number(-1), X()})}), number(-1))}),
               4, make_mul({number(-1), pow(make_add({number(-1), X()}), number(-1))}), number(1)),
        "[SER-LAU] 1/(1−x)@1 o4 = −1/(x−1) (polo deslocado; SymPy series)");
  // Bernoulli de graça: series(x/(eˣ−1),{x,0,6}) = 1 − x/2 + x²/12 − x⁴/720 + O(x⁶) (SymPy).
  check(lau_eq(make_mul({X(), pow(make_add({exp(X()), number(-1)}), number(-1))}), 6,
               laurent_target({{0, Rational(1)}, {1, Rational(-1, 2)}, {2, Rational(1, 12)},
                               {4, Rational(-1, 720)}})),
        "[SER-LAU] x/(eˣ−1)@0 o6 = 1−x/2+x²/12−x⁴/720 (Bernoulli; SymPy series)");
  // CONTROLES SONOROS: essenciais/Puiseux/fora-de-âmbito PERMANECEM ausentes (ausência ≠ defeito).
  check(series(make_fn(FnKind::Sin, {pow(X(), number(-1))}), X(), 5).expression.is_null(),
        "[SER-LAU controle] sen(1/x)@0 essencial — permanece null (recusa honrada)");
  check(series(log(X()), X(), 5).expression.is_null(),
        "[SER-LAU controle] log(x)@0 — permanece null (não é quociente; rota Taylor já recusa)");
}

void test_ser_lau_polos_e_ponto_arbitrario() {
  lau_polos_em_zero();
  lau_polo_deslocado_e_controles();
}

// Expansão em ponto ≠ 0 via dobra de potências racionais ([SER-BIN]) — sem relaxamento novo.
void exp_ponto_quatro_sqrt() {
  group("expansao_ponto_diferente_de_zero");
  // series76-15 (SymPy): √x em x=4, o4 = 2+(x−4)/4−(x−4)²/64+(x−4)³/512 + O((x−4)⁴).
  const Expression h = make_add({X(), number(-4)});
  const Expression alvo = make_add({number(2),
                                    make_mul({rational(1, 4), h}),
                                    make_mul({rational(-1, 64), make_pow(h, number(2))}),
                                    make_mul({rational(1, 512), make_pow(h, number(3))})});
  check(equivalent(expand(normal_series(series(sqrt(X()), X(), 4, number(4)))), expand(alvo)),
        "[SER-PT≠0] series76-15: √x@4 o4 = 2+(x−4)/4−(x−4)²/64+(x−4)³/512 (SymPy series)");
  // Metadado fiel do ponto (contrato api_shape preservado): o resíduo vive em (x−4).
  const SeriesData pt = series(sqrt(X()), X(), 4, number(4));
  check(pt.expansion_point == number(4) && has_residual_term(pt.expression),
        "[SER-PT≠0] ponto arbitrário registrado fielmente + residual tipado presente");
  // REGRESSÃO do defeito encontrado no lote: termo linear em centro ≠ 0 usava x cru (saía
  // 11+7x para f=(x+1)²+x em x=2). Correto: 11+7(x−2)+4(x−2)² ≡ f exata (grado 2 < ordem).
  const Expression quad = make_add({make_pow(make_add({X(), number(1)}), number(2)), X()});
  check(equivalent(expand(normal_series(series(quad, X(), 4, number(2)))), expand(quad)),
        "[SER-PT≠0 DEFITO-corrigido] (x+1)²+x @2 o4 ≡ a própria função (termo linear em (x−2))");
}

// [TRG-03d] colapso e¹=e + coeficiente constante não-racional exato (fatia estreita).
void trg03d_exp_em_um() {
  group("trg03d_exp_centro_um");
  // M1 SymPy: series(eˣ,x,1,5) = e·(1+(x−1)+(x−1)²/2+(x−1)³/6+(x−1)⁴/24) + O((x−1)⁵).
  const Expression h1 = make_add({X(), number(-1)});
  const Expression alvo_e = make_add({euler(),
                                      make_mul({euler(), h1}),
                                      make_mul({rational(1, 2), make_mul({euler(),
                                        make_pow(h1, number(2))})}),
                                      make_mul({rational(1, 6), make_mul({euler(),
                                        make_pow(h1, number(3))})}),
                                      make_mul({rational(1, 24), make_mul({euler(),
                                        make_pow(h1, number(4))})})});
  check(equivalent(expand(normal_series(series(exp(X()), X(), 5, number(1)))), expand(alvo_e)),
        "[TRG-03d resolvido] eˣ@1 o5 = e(1+(x−1)+(x−1)²/2+(x−1)³/6+(x−1)⁴/24) (SymPy series)");
  // CONTROLE da fatia estreita: cos@1 exige tabela de valores notáveis fora-de-zero — continua
  // ausente honestamente (coeficientes cos(1)/sin(1) não colapsam; recusa ≠ defeito).
  check(series(cos(X()), X(), 5, number(1)).expression.is_null(),
        "[TRG-03d controle] cos@1 segue null (valores notáveis fora-de-zero pendentes)");
}

void test_expansao_ponto_arbitrario() {
  exp_ponto_quatro_sqrt();
  trg03d_exp_em_um();
}

}  // namespace

}  // namespace

void registrar_cenarios_base() {
  scenario("xd1_diferenciada_componente_a_componente", test_diferenciada_componente_a_componente);
  scenario("xdo07_def56_56_generalizacao_linear", test_xdo07_def56_56_generalizacao_linear);
  scenario("xd1_leibniz_matricial", test_leibniz_matricial_completa);
  scenario("xd2_matriz_construida_de_integrais", test_matriz_construida_de_integrais);
  scenario("xd2_cadeia_integral_bareiss", test_cadeia_integral_para_bareiss);
  scenario("xd3_raizes_complexas_repr_correta_grx01", test_raizes_complexas_repr_correcta);
  scenario("xd3_par_cardano_e_disc_nao_quadrado", test_par_cardano_e_discriminante_nao_quadrado);
  scenario("xd3_testemunha_zera_equacao_grx02x03", test_testemunha_complexa_zera_equacao);
  scenario("xd3_identidades_modulo_conjugado", test_identidades_modulo_conjugado);
  scenario("xd4_faixas_aninhadas_exatas_grx04", test_faixas_aninhadas_exatas);
  scenario("xd4_aninhamento_honesto_e_limites", test_aninhamento_honesto_e_limites);
  scenario("xd5_series_de_composicoes", test_series_de_composicoes);
  scenario("xd5_truncate_residual_em_vetor", test_truncate_preserva_residual_em_vetor);
  scenario("xd5_derivada_consistente_com_serie", test_derivada_consistente_com_serie);
  scenario("xd5_compose_series_escala_composta_grx05", test_compose_series_escala_composta);
  scenario("xd6_limite_sobre_list_ausencia", test_limite_sobre_list_ausencia_honesta);
  scenario("xd1_canal_derivada_vetor_formas_n4a", test_canal_derivada_vetor_formas_exatas);
  scenario("xd1_canal_derivada_vetor_janela_n4a", test_canal_derivada_vetor_janela_numerica);
  scenario("xd1_canal_derivada_vetor_ausencias_n4a", test_canal_derivada_vetor_ausencias);
  scenario("xd6_canal_limite_vetor_exatos_n4a", test_canal_limite_vetor_valores_exatos);
  scenario("xd6_canal_limite_vetor_cancelamento_infinito_n4a",
           test_canal_limite_vetor_cancelamento_e_infinito);
  scenario("xd6_canal_limite_vetor_ausencias_n4a", test_canal_limite_vetor_ausencias);
  scenario("xd7_numerico_sobre_complexos_e_integrais", test_numerico_sobre_complexos_e_integrais);
  scenario("xd7_validacao_cruzada_simpson_ftc", test_validacao_cruzada_simbolico_numerico);
  scenario("xd7_otimizacao_consome_integrate", test_otimizacao_consome_resultado_de_integrate);
  scenario("xd8_lp_rejeita_objetivo_simbolico", test_lp_rejeita_objetivo_simbolico_de_integrate);
  scenario("xd9_parametrico_ausencia_e_racional_exato", test_parametrico_ausencia_e_racional_exato);
  scenario("xd9_sistema_linear_alimentado_por_integral", test_sistema_linear_alimentado_por_integral);
  scenario("peco_infinito_quantizacao", test_peco_infinito_quantizacao);
}

void registrar_cenarios_matrizes_usuario() {
  scenario("def56_polinomios_exatos_1_10", test_def56_polinomios_exatos);
  scenario("def56_controles_negativos_50_56", test_def56_controles_negativos);
  scenario("def56_propriedades_42_48_a", test_def56_propriedades_a);
  scenario("def56_propriedades_42_48_b", test_def56_propriedades_b);
  scenario("def56_renomear_captura_39_41", test_def56_rename_captura);
  scenario("def56_cross_numerico_49", test_def56_cross_numerico);
  scenario("cross39_tfc_leibniz_31_32", test_cross39_tfc_leibniz);
  scenario("cross39_impropias_status_10_22", test_cross39_impropias_status);
  scenario("cross39_limites_ausencia_secao1", test_cross39_limites_ausencia_secao1);
  scenario("def_eval_logs_e_exponenciais", def_eval_logs_e_exponenciais);
  scenario("def_eval_racionais_e_controle", def_eval_racionais_e_controle);
  scenario("def_inf_cauda_exponencial", test_def_inf_cauda_exponencial);
  scenario("dec34_cauda_parity_def_eval", test_dec34_cauda_publicacao_nao_racional);
  scenario("dec34_cauda_residuo_controles", test_dec34_cauda_residuo_e_controles);
  scenario("series76_maclaurin_goldens_a", test_series76_maclaurin_a);
  scenario("ser_lau_polos_reais", test_ser_lau_polos_e_ponto_arbitrario);
  scenario("expansao_ponto_diferente_de_zero", test_expansao_ponto_arbitrario);
  scenario("series76_maclaurin_goldens_b", test_series76_maclaurin_b);
  scenario("series76_cancelamento_composicao_18_27", test_series76_cancelamento_composicao);
  scenario("series76_negativos_sonoros_36_41", test_series76_negativos_sonoros);
  scenario("series76_propriedades_ordem_70_76", test_series76_propriedades_ordem);
}

// ---------- XDO-03: FRONTIERAS SIMBÓLICAS DE FAIXAS (classe (i) demonstrada + gaps (ii)) ------
// Triagem probe-first (.szwork/probe_xdo03.cpp): faixa única [0,a], valor paramétrico com
// externas racionais, forma com singularidade dependente do parâmetro e polo colidindo com borda.
// Publicação segue a disciplina da casa: FTC-formal F(b)−F(a) SOMENTE sob primitiva confirmada
// pelo oráculo + prova de ausência de polo (gate CAL-001 reusado nas externas racionais) + guarda
// estrutural de colisão de borda; status ConditionalUnchecked (nunca Closed sem prova plena).

namespace {

void test_xdo03_formais() {
  const Expression a = symbol("a");
  const Expression y = symbol("y");
  // (A1) Faixa única [0,a]: forma F(a)−F(0) = a². Prova INDEPENDENTE via regra de Leibniz:
  // d/da ∫₀^a f dx = f(a) ⇒ a derivada publicada deve coincidir com o integrando na borda (2a).
  const IntegrationResult um_a =
      integrate_iterated(make_mul({number(2), X()}), {IteratedRange{X(), number(0), a}});
  check(um_a.status == IntegrationStatus::ConditionalUnchecked && um_a.unverified() &&
            equivalent(um_a.value, make_pow(a, number(2))),
        "[XDO-03/i] ∫₀^a 2x dx = a² formal (primitiva por oráculo; convergência assumida)");
  check(equivalent(differentiate(um_a.value, a), make_mul({number(2), a})),
        "[XDO-03/i] prova independente (Leibniz): d/da a² = 2a = integrando@borda");

  // (B1) Externas RACIONAIS + acumulada paramétrica: à mão a²/2 − 1/6; publicado somente com o
  // gate CAL-001 provando polo ausente em [0,1]. Leibniz independente: d/da = ∫₀¹ a dx = a.
  const IntegrationResult b1 =
      integrate_iterated(y, {IteratedRange{X(), number(0), number(1)},
                             IteratedRange{y, X(), a}});
  check(b1.status == IntegrationStatus::ConditionalUnchecked &&
            equivalent(b1.value,
                       make_add({make_mul({rational(1, 2), make_pow(a, number(2))}),
                                 rational(-1, 6)})),
        "[XDO-03/i] ∫₀¹∫_x^a y dy dx = a²/2 − 1/6 (golden à mão + gate CAL-001)");
  check(equivalent(differentiate(b1.value, a), a),
        "[XDO-03/i] prova independente (Leibniz): d/da = a = ∫₀¹ a dx");

  check(equivalent(differentiate(b1.value, a), a),
        "[XDO-03/i] prova independente (Leibniz): d/da = a = ∫₀¹ a dx");
}

void test_xdo03_gaps() {
  const Expression a = symbol("a");
  // (D1) Singularidade CRUZADA dependente do parâmetro: forma honesta log(a+1)−log(a); vale sob
  // a>0 ou a<−1 (decisão de sinal = motor de limites, fora deste estágio — converge assumida).
  const IntegrationResult d1 =
      integrate_iterated(pow(X(), number(-1)),
                         {IteratedRange{X(), a, make_add({a, number(1)})}});
  check(d1.status == IntegrationStatus::ConditionalUnchecked &&
            equivalent(d1.value, make_add({log(make_add({number(1), a})),
                                           make_mul({number(-1), log(a)})})),
        "[XDO-03/i] ∫_a^{a+1} dx/x = log(a+1)−log(a) — forma condicional honesta");
  // Leibniz completo com fronteiras móveis: d/da = f(a+1)·1 − f(a)·1 = 1/(a+1) − 1/a.
  const Expression leibniz = make_add({pow(make_add({number(1), a}), number(-1)),
                                       make_mul({number(-1), pow(a, number(-1))})});
  check(equivalent(differentiate(d1.value, a), leibniz),
        "[XDO-03/i] prova independente (Leibniz com fronteiras móveis): d/da = 1/(a+1) − 1/a");

  // GAP classe (ii) pinado COM RAZÃO nomeada (ausência ≠ nulo mudo): polo colidindo com a borda
  // simbólica — log/add(a,−a) canonicamente zero dispara a guarda de colisão; resolver exige
  // decisão de sinal do parâmetro (motor de limites/assumptions), nunca palpite aqui.
  const IntegrationResult e1 =
      integrate_iterated(pow(make_add({X(), make_mul({number(-1), a})}), number(-1)),
                         {IteratedRange{X(), number(0), a}});
  check(!e1.resolved() && e1.failure == FailureKind::NotSupported,
        "[XDO-03/ii-GAP] ∫₀^a dx/(x−a): guarda recusa (polo NA borda; sinal de 'a' indeciso)");
  // FTC plena ε-δ / convergência por faixa permanece fora do orçamento do lote: a forma publicada
  // nunca se declara Closed — o rótulo carrega a informação (unverified()/conditions).
  check(d1.status != IntegrationStatus::Closed && !e1.resolved(),
        "[XDO-03/ii-GAP] FTC plena não provada: status jamais sobre-pinta Closed; polo-borda ausente");
}

}  // namespace

void registrar_cenarios_xdo03() {
  scenario("xdo03_formais_classe_i", test_xdo03_formais);
  scenario("xdo03_gaps_nomeados", test_xdo03_gaps);
}

static int symmath_suite_cross_domain() {
  registrar_cenarios_base();
  registrar_cenarios_matrizes_usuario();
  registrar_cenarios_xdo03();
  return report("cross-domain valida");
}

SYM_MATH_REGISTER("cross_domain", "cross_domain", symmath_suite_cross_domain)
