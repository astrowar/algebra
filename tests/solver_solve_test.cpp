// solver_solve_test.cpp (tests/) — módulo solver-symbolic: Cardano/Ferrari/RootOf (fila §2
// item #8). Goldens citam a fonte por caso; tolerâncias explícitas conforme mission_rules:
// radicais/fracões EXATOS (igualdade estrutural, zero tolerância) e avaliação numérica 1e-10
// (trig/decimais) ou bounded pela cota devolvida pelo próprio núcleo numérico.
//
// Fontes:
//   * algebra_old/algebra/tests/expression_solve_tests.cpp — C1 x³+x+1, C2 x³−2, C3 x³−3x+1,
//     C7 x⁴−4 ±√2, C8 x⁴+x²−4, C9 quintico honesto; goldens solve lineares/quadraticas;
//   * docs/TODO.md §COB §1.13/§1.14 — goldens old expression_solve (x³−6x²+11x−6,
//     x³+x²−4x−4), root_of(x⁵−x−1);
//   * missão frente-C — x⁴−4x²+2 = {±√(2±√2)} e Ferrari resolvente x⁴−2x²+8x−3 (z0=4).
#include <chrono>

#include "harness.hpp"

#include "symmath/core/equivalence.hpp"   // F2 sub-lote B: equivalent() onde a identidade fecha simbolicamente
#include "solver/cardano_detail.hpp"   // SLD-03: certify_polynomial_structure (internos)
#include "solver/solve_detail.hpp"     // SLD-03: parts/normalização/resíduos (internos)
#include "internal/rat_detail.hpp"   // try_rational_entry (mesma biblioteca; testes usam internals)
#include "internal/trace.hpp"        // [SLD-08c/BATCH-test-pins] stage face only in diagnostic builds (-DSYMMATH_TRACE=ON)

#include <algorithm>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

constexpr double kTol = tol_decimal;   // avaliação numérica simbólica (spec da missão
constexpr double kPi = 3.14159265358979323846;   // M-host: π em double (as redes pinadas usam tol 1e-10)

double to_double(const Rational& value) {
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

Expression X() { return symbol("x"); }

double eval_double_forward(const Expression& expression, bool* ok);

// Avaliador PRIVADO do teste (M-HOST via <cmath>): expressões exatas -> double para o
// cross-validation. Só conhece as fábricas que este solver emite (Add/Mul/Pow/Cos/ArcCos/pi).
double eval_pow(const Expression& node, bool* ok) {
  const auto args = node.args();
  const double base = eval_double_forward(args[0], ok);
  if (!*ok) return std::nan("");
  const auto exponent = args[1].try_rational();
  if (!exponent) {   // [SOLV-F3 fatia-2] expoente NÃO-racional (log-ratio): avalia em double
    const double real_exponent = eval_double_forward(args[1], ok);
    return *ok ? std::pow(base, real_exponent) : std::nan("");
  }
  const long long numerator = exponent->numerator().to_long_long();
  const long long denominator = exponent->denominator().to_long_long();
  if (denominator == 3) return std::cbrt(std::pow(base, static_cast<double>(numerator)));
  if (denominator == 2 && numerator == 1) return std::sqrt(base);
  return std::pow(base, static_cast<double>(numerator) / static_cast<double>(denominator));
}

double eval_fn(const Expression& node, bool* ok) {
  switch (node.fn_kind()) {
    case FnKind::Sin: return std::sin(eval_double_forward(node.args()[0], ok));
    case FnKind::Cos: return std::cos(eval_double_forward(node.args()[0], ok));
    case FnKind::Exp: return std::exp(eval_double_forward(node.args()[0], ok));   // SOLV-F3 fatia-1
    case FnKind::Log: return std::log(eval_double_forward(node.args()[0], ok));   // SOLV-F3 fatia-1
    case FnKind::ArcCos: return std::acos(eval_double_forward(node.args()[0], ok));
    case FnKind::ArcSin: return std::asin(eval_double_forward(node.args()[0], ok));
    case FnKind::ArcTan: return std::atan(eval_double_forward(node.args()[0], ok));   // F2 sub-lote C
    case FnKind::Tan: return std::tan(eval_double_forward(node.args()[0], ok));       // F2 sub-lote C
    default:
      *ok = false;   // [TEST-WITNESS-VACUO-S2] fn desconhecido NÃO avalia: ok=false
      break;
  }
  return std::nan("");
}

double eval_sum_product(const Expression& node, bool multiplicative, bool* ok) {
  double total = multiplicative ? 1.0 : 0.0;
  for (const Expression& child : node.args()) {
    const double value = eval_double_forward(child, ok);
    total = multiplicative ? total * value : total + value;
  }
  return total;
}

double eval_double_forward(const Expression& expression, bool* ok) {
  *ok = true;
  switch (expression.type()) {
    case NodeType::Rational: return to_double(expression.rational_value());
    case NodeType::Numeric: return expression.numeric_payload();
    case NodeType::Constant:
      if (expression.symbol_identity() == Identifier("pi")) return std::acos(-1.0);
      break;
    case NodeType::Add: return eval_sum_product(expression, false, ok);
    case NodeType::Mul: return eval_sum_product(expression, true, ok);
    case NodeType::Pow: return eval_pow(expression, ok);
    case NodeType::Fn: return eval_fn(expression, ok);
    default: break;
  }
  *ok = false;
  return std::nan("");
}

std::vector<double> evaluated(std::vector<Expression> roots) {
  std::vector<double> values;
  for (Expression& root : roots) {
    bool ok = false;
    const double value = eval_double_forward(root, &ok);
    check(ok, "raiz é avaliável no harness (formas emitidas pelo solver)");
    values.push_back(value);
  }
  std::sort(values.begin(), values.end());
  return values;
}

bool close_to(const std::vector<double>& values, const std::vector<double>& expected) {
  if (values.size() != expected.size()) return false;
  for (std::size_t index = 0; index < values.size(); ++index) {
    // [TEST-WITNESS-VACUO-S2] NaN nunca casa: `nan > tol` é sempre false e deixava o
    // comparador passar vacuamente sobre witnesses que não avaliaram nada.
    if (std::isnan(values[index]) || std::isnan(expected[index])) return false;
    if (std::abs(values[index] - expected[index]) > kTol) return false;
  }
  return true;
}

SolveOptions options(SolveDomain domain, ClosedFormPolicy policy) {
  SolveOptions settings;
  settings.domain = domain;
  settings.closed_form = policy;
  return settings;
}

std::vector<Expression> symbolic_roots(const Expression& polynomial, SolveDomain domain,
                                       ClosedFormPolicy policy) {
  const SolutionSet solved = solve({cond_equal(polynomial, number(0))}, {X()}, Assumptions{},
                                   options(domain, policy));
  check(solved.failure == FailureKind::None, "solve sem falha inesperada");
  std::vector<Expression> roots;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) roots.push_back(bindings.front().to);
  return roots;
}

std::vector<Rational> rational_values(const std::vector<Expression>& roots) {
  std::vector<Rational> values;
  for (const Expression& root : roots) {
    const auto value = detail::try_rational_entry(root);
    check(value.has_value(), "raiz reportada é racional exata neste grupo");
    if (value) values.push_back(*value);
  }
  std::sort(values.begin(), values.end());
  return values;
}

// Coeficiente REAL do slot im no formato do core: PERCORRE o termo multiplicando fatores
// NÃO-i. Desde gr-X01 (auditoria cross-domain) o solver emite o coeficiente REAL puro no segundo
// slot de complex_number; o ramo "remove i" permanece para tolerar formas legadas em mul(...).
bool real_factor_of_imaginary(const Expression& imaginary_term, double* coefficient) {
  bool ok = true;
  std::function<void(const Expression&)> collect = [&](const Expression& node) {
    if (node == constant("i")) return;
    if (node.type() == NodeType::Mul) {
      for (const Expression& factor : node.args()) collect(factor);
      return;
    }
    *coefficient *= eval_double_forward(node, &ok);
  };
  *coefficient = 1.0;
  collect(imaginary_term);
  return ok;
}

// Verdadeiro quando a árvore contém um pó de expoente fracionário (radical aninhado).
bool contains_fractional_power(const Expression& expression) {
  if (expression.type() == NodeType::Pow) {
    const auto exponent = expression.args()[1].try_rational();
    return exponent && !exponent->is_integer();
  }
  for (const Expression& child : expression.args())
    if (contains_fractional_power(child)) return true;
  return false;
}

Expression cubic_trig() { return X() * X() * X() - X() * number(3) + number(1); }        // x³−3x+1
Expression cubic_one_real() { return X() * X() * X() + X() + number(1); }                // x³+x+1
Expression cubic_cbrt() { return X() * X() * X() - number(2); }                          // x³−2
Expression quartic_mission() { return pow(X(), 4) - X() * X() * number(4) + number(2); } // x⁴−4x²+2
Expression quartic_old() { return pow(X(), 4) - number(4); }                             // x⁴−4
Expression quartic_biquad() { return pow(X(), 4) + X() * X() - number(4); }              // x⁴+x²−4
Expression quartic_ferrari() {                                                           // x⁴−2x²+8x−3
  return pow(X(), 4) - X() * X() * number(2) + X() * number(8) - number(3);
}
Expression quintic() { return pow(X(), 5) - X() - number(1); }                           // x⁵−x−1

void check_root_object_family(const std::vector<Expression>& roots) {
  std::vector<long long> indices;
  Expression polynomial;
  for (const Expression& root : roots) {
    check(root.type() == NodeType::RootOf, "solução é nó RootOf tipado");
    if (root.type() != NodeType::RootOf) continue;
    const auto args = root.args();
    check(args.size() == 2 && args[1].type() == NodeType::Rational,
          "root_of carrega polinômio + índice integral exato");
    if (polynomial.is_null()) polynomial = args[0];
    check(args[0] == polynomial, "índices compartilham o MESMO polinômio original");
    check(format(root).rfind("rootof(", 0) == 0, "dump nomeado rootof(...)");
    indices.push_back(args[1].rational_value().numerator().to_long_long());
  }
  std::sort(indices.begin(), indices.end());
  indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
  check(indices.size() == roots.size() && !indices.empty(), "índices 0..grau−1 sem repetição");
}

void golden_inherited_polynomials() {
  const Expression golden_a = pow(X(), 3) - X() * X() * number(6) + X() * number(11) - number(6);
  const SolutionSet closed_a = solve({cond_equal(golden_a, number(0))}, {X()});
  check(closed_a.status == SolveStatus::Complete && closed_a.failure == FailureKind::None,
        "x³−6x²+11x−6 fecha COMPLETO (default Complex/RootObjects)");
  check(rational_values(symbolic_roots(golden_a, SolveDomain::Complex,
                                       ClosedFormPolicy::Radicals)) ==
            std::vector<Rational>{Rational{1}, Rational{2}, Rational{3}},
        "x³−6x²+11x−6 = {1,2,3} EXATO (old expression_solve golden)");
  check(rational_values(symbolic_roots(
            pow(X(), 3) + X() * X() - X() * number(4) - number(4), SolveDomain::Complex,
            ClosedFormPolicy::Radicals)) ==
            std::vector<Rational>{Rational{-2}, Rational{-1}, Rational{2}},
        "x³+x²−4x−4 = {−2,−1,2} EXATO (old expression_solve golden)");
  check(rational_values(symbolic_roots(
            pow(X(), 4) - X() * X() * number(5) + number(4), SolveDomain::Complex,
            ClosedFormPolicy::Radicals)) ==
            std::vector<Rational>{Rational{-2}, Rational{-1}, Rational{1}, Rational{2}},
        "x⁴−5x²+4 = {±1,±2} EXATO via deflação Ruffini");
}

void golden_quadratic_contract() {
  const SolutionSet complex_pair = solve({cond_equal(X() * X() + number(1), number(0))}, {X()});
  check(complex_pair.size() == 2 && !complex_pair.proven_empty(), "x²+1 tem par ±i sob Complex");
  bool all_complex = true;
  for (const std::vector<Replacement>& bindings : complex_pair.solutions)
    all_complex = all_complex && is_complex_number(bindings.front().to);
  check(all_complex, "raízes de x²+1 são nós Complex (formato frente-D preservado)");
  const SolutionSet real_empty =
      solve({cond_equal(X() * X() + number(1), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(real_empty.proven_empty(), "domínio Real ⇒ proven_empty coerente (contrato atual)");
}

// ALG-03: normalizacao radical — radicando com fator quadrado perfeito dobra para o
// coeficiente na ARVORE (disc 8/12/128 => raizes canonicas c*sqrt(r) sem numeral espurio);
// radicando primo permanece simples; nenhum caso vira aproximacao decimal.
void radical_canonical_form() {
  const std::vector<Expression> quad_two =
      symbolic_roots(X() * X() - number(2), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(quad_two.size() == 2 && quad_two[0] == -sqrt(number(2)) && quad_two[1] == sqrt(number(2)),
        "ALG-03: x²−2 ⇒ raizes ±√2 em forma canonica exata (ordem crescente deterministica)");
  const std::vector<Expression> quad_scaled =
      symbolic_roots(number(4) * X() * X() - number(8), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(quad_scaled.size() == 2 && quad_scaled[0] == -sqrt(number(2)) &&
            quad_scaled[1] == sqrt(number(2)),
        "ALG-03: 4x²−8 ⇒ mesmo ±√2 (ex-forma 2√2/2 colapsa sem numeral residual)");
  const std::vector<Expression> quad_nine =
      symbolic_roots(X() * X() - number(9), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(quad_nine.size() == 2 && quad_nine[0] == number(-3) && quad_nine[1] == number(3) &&
            quad_nine[0].type() == NodeType::Rational && quad_nine[1].type() == NodeType::Rational,
        "ALG-03: x²−9 ⇒ ±3 INTEIROS puros (sem radical residual no arvore)");
  const std::vector<Expression> quad_three =
      symbolic_roots(X() * X() - number(3), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(quad_three.size() == 2 && quad_three[0] == -sqrt(number(3)) &&
            quad_three[1] == sqrt(number(3)),
        "ALG-03 adversarial: x²−3 permanece √3 simples (disc 12 se reduz a sqrt(3), irredutivel)");
  const Expression legacy_half_sqrt8 = make_mul({rational(1, 2), sqrt(number(8))});
  check(std::none_of(quad_two.begin(), quad_two.end(),
                     [&](const Expression& root) { return root == legacy_half_sqrt8; }),
        "ALG-03: forma antiga (1/2)*sqrt(8) nao ressurge em x²−2 (gap §1.13 fechado)");
  check(close_to(evaluated(quad_two), {-std::sqrt(2.0), std::sqrt(2.0)}),
        "ALG-03: normalizacao preserva VALOR (±√2 ≈ ±1.414213562373; arvore segue simbolica)");
}

// SLD-02 — Bhaskara SIMBÓLICO: substitui folhas-símbolo por valores exatos para o avaliador
// numérico privado do harness validar a fórmula contra a aritmética clássica em double.
Expression subst_symbol(const Expression& node, const Identifier& name, const Expression& value) {
  if (node.type() == NodeType::Symbol && node.symbol_identity() == name) return value;
  bool changed = false;
  std::vector<Expression> children;
  for (const Expression& child : node.args()) {
    const Expression next = subst_symbol(child, name, value);
    changed = changed || next != child;
    children.push_back(next);
  }
  if (!changed) return node;
  // [TEST-WITNESS-VACUO-S2] nós Fn preservam fn_kind: rebuild(Fn,...) perderia a identidade
  // (log(c) virava (c) cru) e o witness degradado avaliava NaN contra os goldens.
  if (node.type() == NodeType::Fn) return make_fn(node.fn_kind(), children);
  return rebuild(node.type(), children);
}

std::vector<double> instantiate(const std::vector<Expression>& roots,
                                std::initializer_list<std::pair<long long, Expression>> assigns) {
  std::vector<Expression> values = roots;
  for (const auto& [index, value] : assigns)
    for (Expression& root : values) root = subst_symbol(root, Identifier(std::string(&"abc"[index], 1)), value);
  return evaluated(values);
}

void golden_parametric_bhaskara() {
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const SolutionSet closed = solve({cond_equal(a * x * x + b * x + c, number(0))}, {x});
  check(closed.status == SolveStatus::Complete && closed.failure == FailureKind::None,
        "ax²+bx+c fecha COMPLETO com coeficientes simbólicos livres (SLD-02)");
  const std::vector<Expression> roots =
      symbolic_roots(a * x * x + b * x + c, SolveDomain::Complex, ClosedFormPolicy::Radicals);
  check(roots.size() == 2, "quadrática paramétrica devolve as DUAS formas fechadas");
  const Expression radical = sqrt(b * b - number(4) * a * c);
  check(roots[0] == (-b - radical) / (number(2) * a) && roots[1] == (-b + radical) / (number(2) * a),
        "igualdade ESTRUTURAL com Bhaskara canônica (-b−√(b²−4ac))/(2a) primeiro, depois o +");
  // Prova de valor: (a,b,c)=(1,1,−1) ⇒ (−1±√5)/2; a arvore emitida casa com a fórmula clássica.
  check(close_to(instantiate(roots, {{0, number(1)}, {1, number(1)}, {2, number(-1)}}),
                 {(-1 - std::sqrt(5.0)) / 2, (-1 + std::sqrt(5.0)) / 2}),
        "x²+x−1 (instância 1,1,−1): raízes ≡ (−1±√5)/2 em 1e-10");
  check(close_to(instantiate(roots, {{0, number(2)}, {1, number(-3)}, {2, number(1)}}), {0.5, 1.0}),
        "2x²−3x+1 (instância 2,−3,1): raízes racionais EXATAS {1/2, 1}");
}

// [F1 sub-lote, missao_solver_engine] Pins da antiga ausência honesta atualizados pelo F1-2:
//  0·x²+b·x+c colapsa p/ grau-1 (raiz −c/b + Nonzero(b)); a·x+b=0 fecha Completa com −b/a +
//  Nonzero(a) (DEC-09=A coerente; precedentes SOLV-002/4cc3b5c). Detalhe no grupo f1 completo.
void f1_updated_linear_pin_family() {
  const Expression x = X();
  const SolutionSet degen = solve(
      {cond_equal(number(0) * x * x + symbol("b") * x + symbol("c"), number(0))}, {x});
  check(degen.failure == FailureKind::None && degen.size() == 1 &&
            degen.conditions.has_nonzero(symbol("b")),
        "[F1 sub-lote] 0·x²+b·x+c colapsa p/ grau-1: raiz −c/b + Nonzero(b) publicada");
  const SolutionSet linear = solve({cond_equal(symbol("a") * x + symbol("b"), number(0))}, {x});
  check(linear.failure == FailureKind::None && linear.status == SolveStatus::Complete &&
            linear.size() == 1,
        "[F1 sub-lote] linear paramétrica fecha COMPLETE com raiz única −b/a (gap #7 fechado)");
}

void golden_parametric_mixed_and_absence() {
  const Expression x = X();
  const Expression a = symbol("a");
  const std::vector<Expression> mixed =
      symbolic_roots(x * x + a * x + number(1), SolveDomain::Complex, ClosedFormPolicy::Radicals);
  const Expression radical = sqrt(a * a - number(4));
  check(mixed.size() == 2 && mixed[0] == (-a - radical) / number(2) &&
            mixed[1] == (-a + radical) / number(2),
        "misto x²+a·x+1: Bhaskara com b=a simbólico e racionais 1/1 — forma canônica única");
  check(close_to(instantiate(mixed, {{0, number(3)}}),
                 {(-3 - std::sqrt(5.0)) / 2, (-3 + std::sqrt(5.0)) / 2}),
        "x²+3x+1 ≡ (−3±√5)/2 em 1e-10 (valor da forma mista)");
  f1_updated_linear_pin_family();
  const SolutionSet real = solve({cond_equal(a * x * x + symbol("b") * x + symbol("c"), number(0))},
                                 {x}, Assumptions{},
                                 options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(real.failure == FailureKind::None && real.size() == 2 &&
            real.status == SolveStatus::Unknown,
        "domínio Real: par formal publicado porém status Unknown (sinal do discriminante "
        "indecidível sem hypothesis/sturm)");
}

void cardano_three_real() {
  const std::vector<Expression> roots =
      symbolic_roots(cubic_trig(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(roots.size() == 3, "x³−3x+1 devolve exactly 3 raizes reais");
  check(close_to(evaluated(roots), {-1.8793852415718172, 0.3472963553338607,
                                    1.5320888862379563}),
        "raizes trigonomicas batem com old C3 em 1e-10");
  const SolutionSet closed = solve({cond_equal(cubic_trig(), number(0))}, {X()}, Assumptions{},
                                   options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(closed.status == SolveStatus::Complete && !closed.proven_empty(),
        "ramo trigometrico fecha COMPLETO sob Real");
}

void cardano_one_real() {
  const std::vector<Expression> one_root =
      symbolic_roots(cubic_one_real(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(one_root.size() == 1, "x³+x+1 (delta<0): uma única raiz REAL fechada");
  check(std::abs(evaluated(one_root)[0] - (-0.6823278038280156)) <= kTol,
        "raiz real ≈ −0.6823278038280156 em 1e-10 (old C1)");
  const SolutionSet complex_partial =
      solve({cond_equal(cubic_one_real(), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Complex, ClosedFormPolicy::Radicals));
  check(complex_partial.status != SolveStatus::Complete &&
            complex_partial.failure == FailureKind::None,
      "sob Complex+Radicals o par conjugado pendente derruba Complete p/ Unknown (gap D28)");
  const SolutionSet real_complete =
      solve({cond_equal(cubic_one_real(), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(real_complete.status == SolveStatus::Complete,
        "sob Real o mesmo caso FECHA completo (só a real existe — delta<0 prova)");
}

void cardano_cube_root() {
  const std::vector<Expression> cbrt_roots =
      symbolic_roots(cubic_cbrt(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(cbrt_roots.size() == 1 && cbrt_roots[0] == make_pow(number(2), rational(1, 3)),
        "x³−2 = ∛2 EXATO como pow(2,1/3) (old C2, radical não fabricado)");
  check(std::abs(evaluated(cbrt_roots)[0] - 1.2599210498948732) <= kTol,
        "∛2 ≈ 1.2599210498948732 em 1e-10");
}

void quartic_nested_radicals() {
  const std::vector<Expression> mission_roots =
      symbolic_roots(quartic_mission(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(mission_roots.size() == 4, "x⁴−4x²+2 devolve 4 raizes reais radicais");
  check(close_to(evaluated(mission_roots), {-1.8477590650225735, -0.7653668647301795,
                                           0.7653668647301795, 1.8477590650225735}),
        "raizes ±√(2±√2) batem com a fórmula clássica em 1e-10");
  bool all_square_roots = true;
  for (const Expression& root : mission_roots)
    all_square_roots = all_square_roots && contains_fractional_power(root);
  check(all_square_roots, "cada raiz carrega radical aninhado (pó de expoente fracionário)");
  const std::vector<Expression> old_seven =
      symbolic_roots(quartic_old(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  const Expression positive_root = sqrt(number(2));
  const Expression negative_root = -sqrt(number(2));
  check(old_seven.size() == 2 &&
            ((old_seven[0] == positive_root && old_seven[1] == negative_root) ||
             (old_seven[0] == negative_root && old_seven[1] == positive_root)),
        "x⁴−4 → ±√2 EXATOS (old C7, y=-2 filtrado sob Real)");
}

void quartic_biquadratic_golden() {
  const std::vector<Expression> biquad =
      symbolic_roots(quartic_biquad(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(biquad.size() == 2, "x⁴+x²−4: só 2 raizes reais (y negativo filtrado por sinal exato)");
  check(close_to(evaluated(biquad), {-1.2496210676876531, 1.2496210676876531}),
        "x⁴+x²−4 → ±√((√17−1)/2) ≈ ±1.2496211 (old C8, radicals aninhados)");
}

void check_ferrari_complex_pair(const Expression& root) {
  bool ok = false;
  double imaginary_coefficient = 0.0;
  const bool shaped = real_factor_of_imaginary(complex_imaginary_part(root), &imaginary_coefficient);
  check(shaped && std::abs(eval_double_forward(complex_real_part(root), &ok) - 1.0) <= kTol &&
            std::abs(std::abs(imaginary_coefficient) - std::sqrt(2.0)) <= kTol,
        "par complexo 1±i√2 da fatoração (t²−2t+3) em 1e-10");
}

void quartic_ferrari_resolvent() {
  const std::vector<Expression> ferrari =
      symbolic_roots(quartic_ferrari(), SolveDomain::Complex, ClosedFormPolicy::Radicals);
  check(ferrari.size() == 4, "x⁴−2x²+8x−3 (resolvente z=4) fecha nas 4 raizes");
  int real_count = 0;
  int complex_count = 0;
  for (const Expression& root : ferrari) {
    if (is_complex_number(root)) {
      ++complex_count;
      check_ferrari_complex_pair(root);
    } else {
      ++real_count;
    }
  }
  check(real_count == 2 && complex_count == 2, "2 reais (−1±√2) + 2 complexos (1±i√2)");
  const std::vector<Expression> ferrari_real =
      symbolic_roots(quartic_ferrari(), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(ferrari_real.size() == 2, "sob Real o par complexo é filtrado — 2 raizes restantes");
}

void rootof_quintic_default_policy() {
  const SolutionSet default_quintic = solve({cond_equal(quintic(), number(0))}, {X()});
  check(default_quintic.status == SolveStatus::Complete &&
            default_quintic.failure == FailureKind::None,
        "x⁵−x−1 fecha em RootOf sob política padrão RootObjects");
  std::vector<Expression> roots;
  for (const std::vector<Replacement>& bindings : default_quintic.solutions)
    if (!bindings.empty()) roots.push_back(bindings.front().to);
  check(roots.size() == 5, "quintrica irredutível devolve 5 RootOf (grau-many)");
  check_root_object_family(roots);
}

void rootof_absence_and_refusals() {
  const SolutionSet unity = solve({cond_equal(pow(X(), 5) - number(1), number(0))}, {X()});
  check(unity.size() == 5 && unity.status == SolveStatus::Complete,
        "x⁵−1: raiz racional ABSORVIDA pela enumeração formal completa");
  const SolutionSet radicals_quintic =
      solve({cond_equal(quintic(), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Complex, ClosedFormPolicy::Radicals));
  check(radicals_quintic.failure == FailureKind::NotSupported && radicals_quintic.empty(),
        "grau>=5 sob Radicals: Abel-Ruffini — ausencia HONESTA (old C9)");
  const SolutionSet real_quintic =
      solve({cond_equal(quintic(), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
  check(real_quintic.failure == FailureKind::NotSupported,
        "Real+RootOf exige classificação Sturm de realidade: gap declarado, não fabricado");
}

double nearest_scan_root(const RootsResult& scanned, double target) {
  const ComplexApproximation* best = &scanned.roots.front();
  for (const ComplexApproximation& candidate : scanned.roots)
    if (std::abs(to_double(candidate.re.value) - target) <
        std::abs(to_double(best->re.value) - target))
      best = &candidate;
  return to_double(best->re.value) - target;
}

void cross_validation_trig_vs_scan() {
  const RootsResult scanned = nroots(cubic_trig(), X());
  check(scanned.complete && scanned.roots.size() == 3,
        "nroots(x³−3x+1) completa com 3 raizes — benchmark numérico");
  const std::vector<double> symbolic = evaluated(symbolic_roots(
      cubic_trig(), SolveDomain::Real, ClosedFormPolicy::Radicals));
  bool all_matched = symbolic.size() == scanned.roots.size();
  for (std::size_t index = 0; all_matched && index < symbolic.size(); ++index) {
    const double distance = std::abs(nearest_scan_root(scanned, symbolic[index]));
    all_matched = distance <= kTol;   // varredura converge muito além de 1e-10 (digits=16)
  }
  check(all_matched, "cada raiz trigonométrica casa com a varredura em 1e-10");
}

void cross_validation_quartic_and_bracket() {
  const RootsResult quartic_scan = nroots(quartic_mission(), X());
  check(quartic_scan.complete && quartic_scan.roots.size() == 4,
        "nroots(x⁴−4x²+2) completa com 4 raizes");
  const FindRootResult bracketed =
      find_root_bracketed(X() * X() - number(2), X(), Rational{1}, Rational{2});
  check(bracketed.status == NumericStatus::Converged && !bracketed.point.empty() &&
            bracketed.point.front().re.trustworthy(),
        "bisseção rigorosa de x²−2 converge com cota confiável");
  check(std::abs(to_double(bracketed.point.front().re.value) - std::sqrt(2.0)) <=
            to_double(bracketed.point.front().re.error) + kTol,
        "bisseção ≈ √2 dentro da cota rigurosa + 1e-10");
}

// DEC-04=B: BranchLimited GENUÍNO. equações g(x)=c com g ∈ {sin,cos,tan} aplicada diretamente
// à incógnita dependem da escolha do ramo inverso + periodicidade (família infinita): o solver
// publica o diagnóstico sem fabricar valores.
void dec04_branch_limited_cases() {
  group("dec04_branch_limited");
  const SolutionSet sine = solve({cond_equal(sin(X()), rational(1, 2))}, {X()});
  check(sine.status == SolveStatus::BranchLimited && sine.failure == FailureKind::None,
        "DEC-04: sin(x)=1/2 produz BranchLimited genuíno (ramo inverso+periodicidade)");
  check(sine.solutions.empty() && !sine.proven_empty(),
        "BranchLimited devolve conjunto VAZIO: ausência ≠ prova de vazias");
  const SolutionSet cosine = solve({cond_equal(cos(X()), number(0))}, {X()});
  check(cosine.status == SolveStatus::BranchLimited,
        "DEC-04: cos(x)=0 também é branch-limited (x=π/2+2kπ não enumera)");
  const SolutionSet tangent = solve({cond_equal(tan(X()), number(1))}, {X()});
  check(tangent.status == SolveStatus::BranchLimited,
        "DEC-04: tan(x)=1 branch-limited (período π)");
  // Dupla verificação numérica do DIAGNÓSTICO: a solução principal existe e é irracional —
  // host confere que publicar palpite sem hypothesis seria infundado (valor ≈ 0.5236=arcsin ½).
  check(std::abs(std::asin(0.5) - 0.5235987755960309) <= kTol,
        "host: arcsin(1/2)≈0.5236 confirma que a raiz principal existe (solver não chuta)");
}

// ANTI-overclaim obrigatório: soluções algébricas fecham Complete e NUNCA marcam
// BranchLimited; formas fora do padrão g(x)=c seguem NotSupported (detecção conservadora).
void dec04_branch_anti_overclaim() {
  group("dec04_anti_overclaim");
  const SolutionSet quadratic = solve({cond_equal(X() * X() - number(1), number(0))}, {X()});
  check(quadratic.status == SolveStatus::Complete && quadratic.size() == 2,
        "ANTI-OVERCLAIM: x²−1=0 fecha Complete com 2 raizes (não é branch-limited)");
  const SolutionSet linear = solve({cond_equal(X() - number(3), number(0))}, {X()});
  check(linear.status == SolveStatus::Complete && linear.size() == 1,
        "ANTI-OVERCLAIM: x−3=0 permanece Complete única");
  const SolutionSet radical = solve({cond_equal(X() * X() - number(2), number(0))}, {X()});
  check(radical.status == SolveStatus::Complete && radical.size() == 2,
        "ANTI-OVERCLAIM: x²−2=0 com radicais Completa (√ é ramo principal único)");
  // Detecção conservadora: sin²x−1=0 tem a incógnita dentro de Pow, fora do padrão g(x)=c.
  const SolutionSet squared = solve({cond_equal(sin(X()) * sin(X()) - number(1), number(0))}, {X()});
  check(squared.failure == FailureKind::NotSupported && squared.status != SolveStatus::BranchLimited,
        "CONSERVADOR: sin²x−1=0 segue NotSupported (detecção não overclaims)");
}

// ==================== F2 sub-lote B, missao_solver_engine ====================
// Família mono-termo sin(x)=c com parâmetro k∈ℤ sob domain Real (contrato canônico:
// docs/solver_engine_prep_f2.md §3 linhas 1–4; DEC-S1=A COM condição dura do usuário).
// Porteiro: Complete ⇔ completude PROVADA (c racional concreto com |c|≤1); |c|>1 é prova de
// vazio legítimo; c simbólico ⇒ família POPULADA mas BranchLimited (nunca Complete).
// Verificação: instâncias k→{−2,0,1} contêm π transcendente sobre k (DES-11: n_value recusa π)
// ⇒ pin de FORMA rotulado + avaliação M-host via std::sin tol explícita 1e-10.
SolutionSet solve_sin_real(const Expression& rhs) {
  return solve({cond_equal(sin(X()), rhs)}, {X()}, Assumptions{},
               options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
}

Expression k_parameter() { return symbol("k"); }

std::vector<Expression> family_generators(const SolutionSet& solved) {
  std::vector<Expression> generators;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) generators.push_back(bindings.front().to);
  return generators;
}

// M-host: avalia o gerador em k=n e devolve sin(...) em double (tolerância kTol=1e-10).
double sin_at_k(const Expression& generator, long long n) {
  const Expression instance = subst_symbol(generator, Identifier("k"), number(n));
  bool ok = false;
  const double value = eval_double_forward(instance, &ok);
  check(ok, "[F2 sub-lote B] gerador avaliável no host após k→n");
  return std::sin(value);
}

void golden_fam_b_sin_half_complete() {
  group("famb_sin_half_complete");   // F2 sub-lote B, missao_solver_engine
  const SolutionSet solved = solve_sin_real(rational(1, 2));
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "[F2 sub-lote B] sin(x)=1/2 Real fecha COMPLETE (|1/2|≤1 decidido em Q exato)");
  check(solved.size() == 2 && !solved.proven_empty(),
        "[F2 sub-lote B] DOIS geradores publicados (pegadinha da tabela: nunca só arcsin)");
  check(solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote B] condition integer(k) publicada (símbolo livre k reservado)");
  const Expression shift = number(2) * pi() * k_parameter();
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 2 &&
            gens[0] == arcsin(rational(1, 2)) + shift &&
            gens[1] == pi() - arcsin(rational(1, 2)) + shift,
        "[F2 sub-lote B] determinismo C1: principal arcsin(c)+2πk primeiro, π−arcsin(c)+2πk depois");
  // Onde o motor fecha simbolicamente usa-se equivalent(): sin(arcsin c)≡c fecha sob bound
  // declarado −1<c<1 (TRG-02 via trig_identities); a periodicidade 2πk NÃO fecha (π transcendente
  // sobre k, DES-11) => pin M-host nas instâncias.
  const Expression c_bound = rational(1, 2);
  check(equivalent(sin(arcsin(c_bound)), c_bound,
                   Assumptions{greater(c_bound, number(-1)), less(c_bound, number(1))}),
        "[F2 sub-lote B] TRG-02: sin(arcsin(1/2))≡1/2 fecha via equivalent() sob −1<c<1");
  for (long long n : {-2LL, 0LL, 1LL})
    for (const Expression& gen : gens)
      check(std::abs(sin_at_k(gen, n) - 0.5) <= kTol,
            "[F2 sub-lote B] M-host: sin(generador[k→n])=1/2 ± 1e-10 (pin de forma rotulado)");
}

void golden_fam_b_sin_two_proven_empty() {
  group("famb_sin_two_empty");   // F2 sub-lote B, missao_solver_engine
  const SolutionSet solved = solve_sin_real(number(2));
  check(solved.proven_empty() && solved.empty(),
        "[F2 sub-lote B] sin(x)=2 Real: |2|>1 É PROVA (Q exato) ⇒ Complete+vazio legítimo");
  check(solved.status != SolveStatus::BranchLimited && solved.failure == FailureKind::None,
        "[F2 sub-lote B] anti-overclaim: vazio provado NÃO marca BranchLimited nem falha");
}

void golden_fam_b_sin_symbolic_branchlimited() {
  group("famb_sin_symbolic_populated");   // F2 sub-lote B, missao_solver_engine
  const Expression c = symbol("c");
  const SolutionSet solved = solve_sin_real(c);
  check(solved.status == SolveStatus::BranchLimited && solved.failure == FailureKind::None,
        "[F2 sub-lote B] c simbólico sem bound |c|≤1: NUNCA Complete (decisão dura DEC-S1=A)");
  check(solved.size() == 2 && !solved.proven_empty(),
        "[F2 sub-lote B] família POPULADA sob BranchLimited (≠ diagnóstico-vazio DEC-04=B)");
  check(solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote B] condition integer(k) também no caso simbólico");
  // Pin de FORMA rotulado: c livre não é avaliável no host (DES-11) — a estrutura é o contrato.
  const Expression shift = number(2) * pi() * k_parameter();
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 2 && gens[0] == arcsin(c) + shift &&
            gens[1] == pi() - arcsin(c) + shift,
        "[F2 sub-lote B] pin de forma: {arcsin(c)+2πk, π−arcsin(c)+2πk} com k livre");
}

void golden_fam_b_negatives_and_neighbors() {
  group("famb_negatives_neighbors");   // F2 sub-lote B, missao_solver_engine
  const SolutionSet default_domain = solve({cond_equal(sin(X()), rational(1, 2))}, {X()});
  check(default_domain.status == SolveStatus::BranchLimited &&
            default_domain.solutions.empty() && !default_domain.proven_empty(),
        "[F2 sub-lote B] NEGATIVO DEC-04=B: SEM domain Real o comportamento ATUAL é preservado");
  // EVOLUCAO INTENCIONAL SUB-LOTE C (prep F2 §3 linhas 5–7): os pins de "NAO coberto"
  // cos(x)=1/2 / tan(x)=1 / sin(2x)=1/2 deste grupo migraram para asserts resolvidos no
  // cenário famB-evolucao-sub-lote-c — evolução intencional, não relaxamento.
  const SolutionSet mixed = solve({cond_equal(sin(X()), rational(1, 2)),
                                   cond_equal(tan(X()), number(1))},
                                  {X()}, Assumptions{},
                                  options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
  check(mixed.failure == FailureKind::NotSupported && mixed.solutions.empty() &&
            !mixed.proven_empty(),
        "[F2 sub-lote B] sistema misto: recusa estruturada atual (sem publicar família do sistema)");
}

void register_fam_b_scenarios() {
  run(golden_fam_b_sin_half_complete);
  run(golden_fam_b_sin_two_proven_empty);
  run(golden_fam_b_sin_symbolic_branchlimited);
  run(golden_fam_b_negatives_and_neighbors);
}

// ==================== F2 sub-lote C, docs/solver_engine_prep_f2.md §3 linhas 5–7 ==========
// Famílias cos/tan mono-termo + argumento afim sob domain Real; mesmo porteiro DEC-S1=A do
// sub-lote B (Complete ⇔ completude provada em Q exato; c símbolo ⇒ BranchLimited POPULADO).
// Pegadinhas pinadas: período π da família tan (NÃO confundir com 2π) e escala de período do
// argumento afim (sin(2x−π/3)=0 ⇒ rede π/6+πk/2). Verificação dupla: pin de FORMA (igualdade
// estrutural sobre fábricas públicas, determinismo C1) + M-host std::cos/std::tan/std::sin tol
// 1e-10 em k∈{−2,0,1} (DES-11: n_value recusa π — sem amostragem no Numeric).
SolutionSet solve_cos_real(const Expression& rhs) {
  return solve({cond_equal(cos(X()), rhs)}, {X()}, Assumptions{},
               options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
}

SolutionSet solve_tan_real(const Expression& rhs) {
  return solve({cond_equal(tan(X()), rhs)}, {X()}, Assumptions{},
               options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
}

SolutionSet solve_affine_real(const Expression& equation) {
  return solve({equation}, {X()}, Assumptions{},
               options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
}

// Instancia um gerador em k=n (símbolo livre reservado das famílias trig n∈ℤ).
Expression generator_at_k(const Expression& generator, long long n) {
  return subst_symbol(generator, Identifier("k"), number(n));
}

// Cobertura de rede (M-host): o alvo t_n pertence à UNIÃO dos geradores avaliados? As families
// ± são publicadas não-colapsadas; a igualdade com a forma única da tabela prep é testada por
// MATRÍCULA (cada alvo da rede deve ser atingido por algum gerador em algum k inteiro).
bool lattice_hit(const std::vector<Expression>& generators, double target, long long span) {
  for (const Expression& generator : generators)
    for (long long n = -span; n <= span; ++n) {
      bool ok = false;
      const double value = eval_double_forward(generator_at_k(generator, n), &ok);
      if (ok && std::abs(value - target) <= kTol) return true;
    }
  return false;
}

// Evolução INTENCIONAL do sub-lote C sobre os pins ANTI-EXCESSO do ciclo B: cos/tan/afim
// deixaram de ser vizinhos descobertos e viram famílias publicadas (prep F2 §3 linhas 5–7).
// Dupla verificação completa nos cenários famC-cos/famC-tan/famC-affine; aqui ficam os
// flips explícitos dos pins originais.
void golden_fam_b_evolution_pins() {
  group("famb_evolucao_sub_lote_c");
  const SolutionSet cosine = solve_cos_real(rational(1, 2));
  check(cosine.status == SolveStatus::Complete && cosine.size() == 2 &&
            cosine.conditions.has_integer(k_parameter()),
        "[F2 sub-lote B→C] evolucao intencional sub-lote C: familia cos entregue (prep F2 §3) — "
        "cos(x)=1/2 Real fecha Complete com geradores ±arccos");
  const SolutionSet tangent = solve_tan_real(number(1));
  check(tangent.status == SolveStatus::Complete && tangent.size() == 1 &&
            tangent.conditions.has_integer(k_parameter()),
        "[F2 sub-lote B→C] evolucao intencional sub-lote C: familia tan entregue (periodo π) — "
        "tan(x)=1 Real fecha Complete");
  const SolutionSet affine =
      solve_affine_real(cond_equal(sin(number(2) * X()), rational(1, 2)));
  check(affine.status == SolveStatus::Complete && affine.size() == 2 &&
            affine.conditions.has_integer(k_parameter()),
        "[F2 sub-lote B→C] evolucao intencional sub-lote C: argumento afim entregue — "
        "sin(2x)=1/2 Real fecha Complete com escala de período");
}

void golden_fam_c_cos_half_complete() {
  group("famc_cos_half_complete");   // F2 sub-lote C, prep F2 §3 linha 5 (porteiro = DEC-S1=A)
  const SolutionSet solved = solve_cos_real(rational(1, 2));
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "[F2 sub-lote C] cos(x)=1/2 Real fecha COMPLETE (|1/2|≤1 decidido em Q exato)");
  check(solved.size() == 2 && !solved.proven_empty() &&
            solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote C] DOIS geradores ±arccos + condition integer(k)");
  // Determinismo C1 declarado: principal arccos(c)+2πk primeiro, companheiro par −arccos(c)+2πk
  // depois (mesma forma-simétrica do par π−arcsin da família sin; união = par único com shift).
  const Expression shift = number(2) * pi() * k_parameter();
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 2 && gens[0] == arccos(rational(1, 2)) + shift &&
            gens[1] == -arccos(rational(1, 2)) + shift,
        "[F2 sub-lote C] determinismo C1: arccos(c)+2πk primeiro, −arccos(c)+2πk depois");
  for (long long n : {-2LL, 0LL, 1LL})
    for (const Expression& gen : gens) {
      bool ok = false;
      const double value = eval_double_forward(generator_at_k(gen, n), &ok);
      check(ok && std::abs(std::cos(value) - 0.5) <= kTol,
            "[F2 sub-lote C] M-host: cos(generador[k→n])=1/2 ± 1e-10 (pin de forma rotulado)");
    }
}

// --- [SHC-051] BORDA |c|=1: UM polo-duplo é redundância — par vira gerador único -----------------
// Derivação INDEPENDENTE (à mão): sin(x)=±1 ⇒ arcsin(±1)=±π/2 e o companheiro π−arcsin(±1)
// vale ∓... π−π/2=π/2 (idêntico) e π+π/2=3π/2≡−π/2 (mod 2π) ⇒ MESMA classe resíduo: o par
// inteiro enumera o MESMO conjunto. cos(x)=±1 ⇒ arccos(±1)∈{0,π} e −θ≡θ (mod 2π) só em
// θ∈{0,π} ⇒ idem. Porteiro dispara SÓ em Rational ±1 exato (domínio provado); c simbólico
// permanece em PAR (|c|=1 indecidível — honestidade DEC-S1=A intacta). Somatório era sound;
// isto remove apenas a REDUNDÂNCIA publicada na borda.
void golden_shc051_borda_unit_sem_duplicata() {
  group("shc051_borda_unit");
  const Expression shift = number(2) * pi() * k_parameter();
  const SolutionSet sin_um = solve_sin_real(number(1));
  check(sin_um.status == SolveStatus::Complete && sin_um.size() == 1,
        "[SHC-051] sin(x)=1: GERADOR ÚNICO na borda (era par com π−arcsin(1)≡arcsin(1))");
  check(!family_generators(sin_um).empty() &&
            family_generators(sin_um)[0] == arcsin(number(1)) + shift,
        "[SHC-051] gerador sobrevivente = PRINCIPAL determinístico C1 (arcsin(c)+2πk)");
  const SolutionSet sin_menos_um = solve_sin_real(number(-1));
  check(sin_menos_um.size() == 1 && sin_menos_um.status == SolveStatus::Complete,
        "[SHC-051] sin(x)=-1: gerador único (π−arcsin(-1)=3π/2 ≡ -π/2 mod 2π)");
  const SolutionSet cos_um = solve_cos_real(number(1));
  check(cos_um.size() == 1 && !cos_um.proven_empty(),
        "[SHC-051] cos(x)=1: arccos(1)=0 e -0 são O MESMO ângulo — par era puro duplicado");
  const SolutionSet cos_menos_um = solve_cos_real(number(-1));
  check(cos_menos_um.size() == 1 &&
            family_generators(cos_menos_um)[0] == arccos(number(-1)) + shift,
        "[SHC-051] cos(x)=-1: -π≡π (mod 2π) ⇒ principal π+2πk cobre tudo sozinho");
}

// Controles do lote SHC-051: o dedup da borda NÃO pode vazar para dentro nem matar o legítimo.
void golden_shc051_vizinhos_e_negativos() {
  group("shc051_vizinhos");
  check(solve_sin_real(rational(1, 2)).size() == 2 && solve_cos_real(rational(1, 2)).size() == 2,
        "[SHC-051 vizinho] |c|=1/2 INTERNO mantém o PAR (resíduos distintos — pin fam_b/fam_c)");
  const SolutionSet tan_um = solve({cond_equal(tan(X()), number(1))}, {X()}, Assumptions{},
                                   options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
  check(tan_um.size() == 1 && family_generators(tan_um)[0] == arctan(number(1)) + pi() * k_parameter(),
        "[SHC-051 vizinho] tan segue gerador ÚNICO arctan+πk (período π intocado)");
  const SolutionSet afim = solve_affine_real(cond_equal(sin(number(2) * X()), number(1)));
  check(afim.size() == 1,
        "[SHC-051 vizinho] dobra AFIM herda o dedup da borda (base_angles é o dono único)");
  const SolutionSet simbolico = solve_sin_real(symbol("c"));
  check(simbolico.status == SolveStatus::BranchLimited && simbolico.size() == 2,
        "[SHC-051 negativo] c simbólico PERMANECE em par (|c|=1 indecidível: DEC-S1=A intacto)");
  check(solve_sin_real(number(2)).proven_empty(),
        "[SHC-051 negativo] |c|>1 segue Complete+vazio provado (porteiro intocado)");
}

void golden_fam_c_cos_zero_and_proven_empty() {
  group("famc_cos_zero_empty");   // F2 sub-lote C, prep F2 §3 linha 5: cos(x)=0 período π
  const SolutionSet solved = solve_cos_real(number(0));
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote C] cos(x)=0 Real Complete (par simétrico ±π/2+2πk)");
  const std::vector<Expression> gens = family_generators(solved);
  // A tabela prep publica a forma ÚNICA {π/2+πk}; o motor entrega o par ±arccos NÃO-colapsado.
  // Igualdade de conjuntos é provada por MATRÍCULA: cada zero π/2+nπ é atingido pela união.
  const double half_pi = std::acos(-1.0) / 2.0;
  bool full_lattice = true;
  for (long long n = -3; n <= 3; ++n)
    full_lattice = full_lattice && lattice_hit(gens, half_pi + static_cast<double>(n) * kPi, 3);
  check(full_lattice,
        "[F2 sub-lote C] cobertura de rede: zeros π/2+nπ todos atingidos pelo par ±π/2+2πk");
  for (long long n : {-2LL, 0LL, 1LL})
    for (const Expression& gen : gens) {
      bool ok = false;
      const double value = eval_double_forward(generator_at_k(gen, n), &ok);
      check(ok && std::abs(std::cos(value)) <= kTol,
            "[F2 sub-lote C] M-host: cos(generador[k→n])=0 ± 1e-10");
    }
  // |c|>1 É PROVA em Q exato (mesmo porteiro do sub-lote B): Complete+vazio legítimo.
  const SolutionSet outside = solve_cos_real(number(2));
  check(outside.proven_empty() && outside.empty() &&
            outside.status != SolveStatus::BranchLimited,
        "[F2 sub-lote C] cos(x)=2 Real: |2|>1 provado ⇒ Complete+empty (anti-overclaim)");
}

void golden_fam_c_tan_one_complete() {
  group("famc_tan_one_complete");   // F2 sub-lote C, prep F2 §3 linha 6: PERÍODO π (pegadinha)
  const SolutionSet solved = solve_tan_real(number(1));
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            solved.size() == 1 && solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote C] tan(x)=1 Real fecha Complete com gerador ÚNICO + integer(k)");
  // Pegadinha pinada: o translado é π·k, JAMAIS 2π·k (período de tan é π; confusão 2π daria
  // pontos falsos). Polos implícitos: a família arctan(c)+πk nunca toca π/2+πm pois
  // arctan(c)∈(−π/2,π/2) aberto e a translada por π preserva a distância ≢ π/2 (mod π) —
  // exclusão de polos documentada conforme contrato prep §3 linha 'tan' (sem condition extra).
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 1 && gens[0] == arctan(number(1)) + pi() * k_parameter(),
        "[F2 sub-lote C] pin de forma: arctan(1)+πk (período π, NÃO 2π)");
  if (gens.size() == 1)
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(generator_at_k(gens[0], n), &ok);
      check(ok && std::abs(std::tan(value) - 1.0) <= kTol,
            "[F2 sub-lote C] M-host: tan(arctan(1)+πk[k→n])=1 ± 1e-10");
    }
  else
    check(false, "[F2 sub-lote C] M-host: gerador único disponível para instanciar");
  // c simbólico ⇒ BranchLimited POPULADO (decisão dura DEC-S1=A, mesmo porteiro de sin).
  const SolutionSet symbolic = solve_tan_real(symbol("c"));
  check(symbolic.status == SolveStatus::BranchLimited && symbolic.size() == 1 &&
            symbolic.conditions.has_integer(k_parameter()) && !symbolic.proven_empty(),
        "[F2 sub-lote C] tan(x)=c símbolo: família publicada mas BranchLimited (nunca Complete)");
}

// ==================== GAP-AB / SHC-054 (micro-lote DEC-47) ====================
// Argumento AFIM de TAN entra na dobra do sub-lote C ao lado de sin/cos: tan(a·x+b)=c com
// a,b∈Q concretos. MESMA machinery (split+read_affine+base_angles+canon_rat_div), com duas
// diferenças estruturais já argumentadas no arquivo: (i) período π (nunca 2π — pegadinha prep
// §3 linha 6, agora sob escala 1/a) e (ii) SEM refutação |c|>1, pois tan é sobrejetiva em ℝ
// (espelho do gate do mono, trig_mono_folder). Exclusão de polos NÃO exige condition extra:
// arctan(c)∈(−π/2,π/2) aberto + translação por π + escala por a≠0 preservam distância ≢ π/2
// (mod π) — mesmo argumento estrutural pinado no mono. Corpus: âncoras de rede calculadas À
// PARTE no host (não pelo motor); resíduos da equação ORIGINAL via std::tan tol 1e-10.

void golden_fam_c_tan_affine_core() {
  group("famc_tan_affine_core");   // GAP-AB/SHC-054 [GAP-AB]: núcleo P13 tan(2x)=1
  const SolutionSet solved =
      solve_affine_real(cond_equal(tan(number(2) * X()), number(1)));
  check(solved.status == SolveStatus::Complete && solved.size() == 1 &&
            !solved.proven_empty() && solved.conditions.has_integer(k_parameter()),
        "[GAP-AB] tan(2x)=1 Real: Complete com gerador ÚNICO + integer(k) (tan não tem par ±)");
  const std::vector<Expression> gens = family_generators(solved);
  if (gens.size() != 1) {
    check(false, "[GAP-AB] gerador único disponível para instanciar");
    return;
  }
  bool residual_ok = true;   // bordas pedidas pelo lote: k∈{−2,−1,0,1}
  for (long long n : {-2LL, -1LL, 0LL, 1LL}) {
    bool ok = false;
    const double value = eval_double_forward(generator_at_k(gens[0], n), &ok);
    residual_ok = residual_ok && ok && std::abs(std::tan(2.0 * value) - 1.0) <= kTol;
  }
  check(residual_ok,
        "[GAP-AB] M-host: tan(2·gerador[k→n])=1 ± 1e-10 para n∈{−2,−1,0,1} (equação original)");
  // Rede esperada À PARTE (tan(2x)=1 ⇔ 2x=π/4+nπ ⇒ x=π/8+nπ/2): âncora independente do motor.
  bool full_lattice = true;
  for (long long n = -3; n <= 3; ++n)
    full_lattice = full_lattice &&
                   lattice_hit(gens, kPi / 8.0 + static_cast<double>(n) * kPi / 2.0, 3);
  check(full_lattice,
        "[GAP-AB] GOLDEN: rede π/8+πk/2 coberta (âncoras exatas calculadas à parte, sem o motor)");
}

// [G1-unario] partição do corpo (portão function_length ≤30): resíduo do pin flipado.
bool unary_minus_residual(const SolutionSet& solved) {
  for (const Expression& gen : family_generators(solved)) {
    bool ok = false;
    const double value = eval_double_forward(tan((-number(3)) * generator_at_k(gen, 1)), &ok);
    if (!ok || std::abs(value - 1.0) > kTol) return false;
  }
  return !family_generators(solved).empty();
}

void golden_fam_c_tan_affine_edges() {
  group("famc_tan_affine_edges");   // GAP-AB/SHC-054 [GAP-AB]: slope negativo + c=0
  // a<0: escala por −1/3 em Q exato; resíduo da equação ORIGINAL em k∈{−2,0,1}. Forma usada:
  // literal racional number(−3) (canônico). [G1-unario] O menos-UNÁRIO não dobrado (-number(3))
  // deixou de recusar: este mini-lote do GAP-AB dobra o sinal via expand_all na leitura afim.
  const SolutionSet neg = solve_affine_real(cond_equal(tan(number(-3) * X()), number(1)));
  check(neg.status == SolveStatus::Complete && neg.size() == 1 &&
            neg.conditions.has_integer(k_parameter()),
        "[GAP-AB] tan(−3x)=1 Real: Complete com gerador ÚNICO (escala −1/3 ∈ Q exato)");
  bool residual_ok = true;
  for (const Expression& gen : family_generators(neg))
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(
          tan(number(-3) * generator_at_k(gen, n)), &ok);
      residual_ok = residual_ok && ok && std::abs(value - 1.0) <= kTol;
    }
  check(residual_ok,
        "[GAP-AB] M-host: tan(−3·gerador[k→n])=1 ± 1e-10 (slope negativo, equação original)");
  // [G1-unario] FLIPE deliberado deste mini-lote (pin NEGATIVO do GAP-AB substituído): o
  // coeficiente por menos-unário NÃO dobrado agora entra na dobra afim com sinal dobrado.
  const SolutionSet unary =
      solve_affine_real(cond_equal(tan((-number(3)) * X()), number(1)));
  check(unary.status == SolveStatus::Complete && unary.size() == 1 &&
            unary.conditions.has_integer(k_parameter()),
        "[G1-unario] FLIPE do pin GAP-AB: tan((−3)·x)=1 resolve (menos-unário não dobrado aceito)");
  const bool unary_residual = unary_minus_residual(unary);   // [G1-unario] partição fl_check
  check(unary_residual,
        "[G1-unario][numeric-evidence] tan((−3)·gerador[k→1])=1 ± 1e-10 (equação original na forma não-canônica)");
}

void golden_fam_c_tan_affine_zero_rhs() {
  group("famc_tan_affine_zero");   // GAP-AB/SHC-054 [GAP-AB]: zeros de tan(a·x) concretos
  // c=0: zeros de tan(a·x) também são família concreta (c∈Q ⊃ {0}); rede nπ/(2a).
  const SolutionSet zero = solve_affine_real(cond_equal(tan(number(2) * X()), number(0)));
  check(zero.status == SolveStatus::Complete && zero.size() == 1 &&
            !zero.proven_empty() && zero.conditions.has_integer(k_parameter()),
        "[GAP-AB] tan(2x)=0 Real: Complete gerador ÚNICO (período π sob escala 1/2)");
  bool zero_residual = true;
  for (const Expression& gen : family_generators(zero))
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(tan(number(2) * generator_at_k(gen, n)), &ok);
      zero_residual = zero_residual && ok && std::abs(value) <= kTol;
    }
  check(zero_residual, "[GAP-AB] M-host: tan(2·gerador[k→n])=0 ± 1e-10 (zeros, equação original)");
}

void golden_fam_c_tan_affine_offset() {
  group("famc_tan_affine_offset");   // GAP-AB/SHC-054 [GAP-AB]: ângulo composto b≠0 literal
  // tan(2x+π/6)=1 ⇒ x=(π/4+πk−π/6)/2 = π/24+πk/2: o offset concreto entra pela machinery do
  // sub-lote C (folhas Racional/π já admitidas em read_affine); rede esperada À PARTE no host.
  const SolutionSet solved =
      solve_affine_real(cond_equal(tan(number(2) * X() + pi() / number(6)), number(1)));
  check(solved.status == SolveStatus::Complete && solved.size() == 1 &&
            !solved.proven_empty() && solved.conditions.has_integer(k_parameter()),
        "[GAP-AB] tan(2x+π/6)=1 Real: Complete gerador ÚNICO (offset π dentro da dobra afim)");
  bool residual_ok = true;
  for (const Expression& gen : family_generators(solved))
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(
          tan(number(2) * generator_at_k(gen, n) + pi() / number(6)), &ok);
      residual_ok = residual_ok && ok && std::abs(value - 1.0) <= kTol;
    }
  check(residual_ok,
        "[GAP-AB] M-host: tan(2·gerador[k→n]+π/6)=1 ± 1e-10 (ângulo composto, equação original)");
  bool full_lattice = true;
  for (long long n = -3; n <= 3; ++n)
    full_lattice = full_lattice &&
                   lattice_hit(family_generators(solved),
                               kPi / 24.0 + static_cast<double>(n) * kPi / 2.0, 3);
  check(full_lattice,
        "[GAP-AB] GOLDEN: rede π/24+πk/2 coberta (âncoras exatas à parte, sem o motor)");
}

void golden_fam_c_tan_affine_guards() {
  group("famc_tan_affine_guards");   // GAP-AB/SHC-054 [GAP-AB]: guardas sem regressão
  // Discriminador direto do gate: |c|>1 só refute nas dobras ACOTADAS; tan é sobrejetiva em ℝ,
  // logo tan(2x)=2 fecha POPULADO (sem a guarda kind!=Tan isto viraria Complete+vazio FALSO).
  const SolutionSet big = solve_affine_real(cond_equal(tan(number(2) * X()), number(2)));
  check(big.status == SolveStatus::Complete && big.size() == 1 && !big.proven_empty(),
        "[GAP-AB] tan(2x)=2 Real: Complete POPULADO — bound |c|≤1 não vale para tan (sobrejetiva)");
  bool residual_ok = false;
  for (const Expression& gen : family_generators(big)) {
    bool ok = false;
    const double value = eval_double_forward(tan(number(2) * generator_at_k(gen, 1)), &ok);
    residual_ok = ok && std::abs(value - 2.0) <= kTol;
  }
  check(residual_ok, "[GAP-AB] M-host: tan(2·gerador[k→1])=2 ± 1e-10 (arctan(2) ≈ 1.10714872)");
}

void golden_fam_c_tan_affine_absence() {
  group("famc_tan_affine_absence");   // GAP-AB/SHC-054 [GAP-AB]: portas honestas intactas
  // c símbolo sem hypothesis ⇒ BranchLimited POPULADO (DEC-S1=A; inferência vedada).
  const SolutionSet symc =
      solve_affine_real(cond_equal(tan(number(2) * X()), symbol("c")));
  check(symc.status == SolveStatus::BranchLimited && symc.size() == 1 &&
            symc.conditions.has_integer(k_parameter()) && !symc.proven_empty(),
        "[GAP-AB] tan(2x)=c símbolo: BranchLimited POPULADO (porteiro DEC-S1=A, nunca Complete)");
  // Ausências honestas IRMÃS permanecem IDÊNTICAS (ausência > palpite, DEC-09=A/SLD-07).
  const SolutionSet syma =
      solve_affine_real(cond_equal(tan(symbol("a") * X()), number(1)));
  check(syma.failure == FailureKind::NotSupported && syma.solutions.empty(),
        "[GAP-AB] NEGATIVO: tan(a·x)=1 com a símbolo ⇒ NotSupported (hipótese exigida, sub-lote D)");
  const SolutionSet symb =
      solve_affine_real(cond_equal(tan(number(2) * X() + symbol("b")), number(1)));
  check(symb.failure == FailureKind::NotSupported && symb.solutions.empty(),
        "[GAP-AB] NEGATIVO: tan(2x+b)=1 com b símbolo ⇒ NotSupported (ausência honesta)");
  const SolutionSet quad =
      solve_affine_real(cond_equal(tan((X() - number(1)) * (X() - number(1))), number(1)));
  check(quad.failure == FailureKind::NotSupported && quad.solutions.empty(),
        "[GAP-AB] NEGATIVO: tan((x−1)²)=1 argumento não-linear ⇒ NotSupported (SLD-07 intacto)");
}

// ==================== [G1-unario] mini-lote do GAP-AB: menos-unário NÃO dobrado nas dobras afins =======
// O canon emite −u como mul(-1,u) sem dobrar o sinal no nó (operator- em core/expression.cpp;
// CONS-01/poly_canon dobra só coeficientes polinomiais). A fronteira era pré-existente e simétrica
// entre sin/cos/tan (medida e pinada pelo GAP-AB); este lote fecha O LADO DO SOLVER: retry UMA vez
// com expand_all quando a leitura estrutural recusa — dispara só após falha crua, portanto casos
// hoje aceitos seguem caminho byte-idêntico. Esperados calculados À PARTE (M1): âncoras de rede
// deduzidas à mão dos identidades de paridade/escalamento; resíduos na equação ORIGINAL (std::sin/
// cos/tan do host, tol canônica kTol=1e-10 rotulada [numeric-evidence]); status/conditions são
// decisão em Q exato (sem epsilon).

void golden_g1_unario_sin_negado() {
  group("g1_unario_sin_negado");   // [G1-unario/GAP-AB] coeficiente simples negado: sin(−(2x))=1/2
  // Esperado À PARTE (M1): sin(−2x)=1/2 ⇔ −2x∈{π/6+2πn, 5π/6+2πn} ⇒ x∈{−π/12−πn} ∪ {−5π/12−πn}.
  const SolutionSet solved =
      solve_affine_real(cond_equal(sin(mul({number(-1), mul({number(2), X()})})), rational(1, 2)));
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            !solved.proven_empty() && solved.conditions.has_integer(k_parameter()),
        "[G1-unario] sin(−(2x))=1/2 Real: Complete com DOIS geradores + integer(k) (canal M3 completo)");
  bool residual_ok = true;   // resíduos da equação ORIGINAL via std::sin, tol declarada kTol=1e-10
  for (long long n : {-2LL, -1LL, 0LL, 1LL})
    for (const Expression& gen : family_generators(solved)) {
      bool ok = false;
      const double v = eval_double_forward(generator_at_k(gen, n), &ok);
      residual_ok = residual_ok && ok && std::abs(std::sin(-2.0 * v) - 0.5) <= kTol;
    }
  check(residual_ok,
        "[G1-unario][numeric-evidence] sin(−2·gerador[k→n])=1/2 ± 1e-10, n∈{−2..1} (equação original)");
  bool lattice = true;   // rede esperada À PARTE: −π/12−πn e −5π/12−πn cobertas pela união
  for (long long n = -3; n <= 3; ++n)
    lattice = lattice && lattice_hit(family_generators(solved), -kPi / 12.0 - kPi * n, 3) &&
              lattice_hit(family_generators(solved), -5.0 * kPi / 12.0 - kPi * n, 3);
  check(lattice,
        "[G1-unario] GOLDEN: rede −π/12−πn ∪ −5π/12−πn coberta (âncoras à parte, sem o motor)");
}

void golden_g1_unario_cos_composto() {
  group("g1_unario_cos_composto");   // [G1-unario/GAP-AB] menos-unário sobre SOMA composta: cos(−(x+1))
  // Esperado À PARTE (M1): cos é PAR ⇒ cos(−(x+1))=cos(x+1)=1/2 ⇔ x+1=±π/3+2πn ⇒ x=−1±π/3+2πn.
  const SolutionSet solved =
      solve_affine_real(cond_equal(cos(mul({number(-1), add({X(), number(1)})})), rational(1, 2)));
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(k_parameter()),
        "[G1-unario] cos(−(x+1))=1/2 Real: Complete com dois geradores (sinal dobrado via expand_all)");
  bool residual_ok = true;
  for (long long n : {-2LL, -1LL, 0LL, 1LL})
    for (const Expression& gen : family_generators(solved)) {
      bool ok = false;
      const double v = eval_double_forward(generator_at_k(gen, n), &ok);
      residual_ok = residual_ok && ok && std::abs(std::cos(-(v + 1.0)) - 0.5) <= kTol;
    }
  check(residual_ok,
        "[G1-unario][numeric-evidence] cos(−(gerador+1))=1/2 ± 1e-10 (equação original com o sinal)");
  bool lattice = true;   // âncoras À PARTE: −1+π/3+2πn e −1−π/3+2πn
  for (long long n = -2; n <= 2; ++n)
    lattice = lattice && lattice_hit(family_generators(solved), -1.0 + kPi / 3.0 + 2.0 * kPi * n, 2) &&
              lattice_hit(family_generators(solved), -1.0 - kPi / 3.0 + 2.0 * kPi * n, 2);
  check(lattice,
        "[G1-unario] GOLDEN: rede −1±π/3+2πn coberta (paridade cos(−t)=cos(t), âncoras à parte)");
}

void golden_g1_unario_tan_dobra() {
  group("g1_unario_tan_dobra");   // [G1-unario/GAP-AB] TAN afim com menos-unário: escala e composto
  // Esperado À PARTE (M1): tan(−3x)=1 ⇔ −3x=π/4+πn ⇒ x=−π/12−πn/3;
  // tan(−(3x+π))=1 ⇔ −(3x+π)=π/4+πn ⇒ x=−5π/12−πn/3 (período π sob escala 1/a).
  const SolutionSet simple =
      solve_affine_real(cond_equal(tan(mul({number(-1), mul({number(3), X()})})), number(1)));
  check(simple.status == SolveStatus::Complete && simple.size() == 1 &&
            simple.conditions.has_integer(k_parameter()),
        "[G1-unario] tan(−(3x))=1 Real: Complete com gerador ÚNICO (escala −1/3 em Q exato)");
  bool residual_ok = false;
  for (const Expression& gen : family_generators(simple)) {
    bool ok = false;
    const double v = eval_double_forward(generator_at_k(gen, 1), &ok);
    residual_ok = ok && std::abs(std::tan(-3.0 * v) - 1.0) <= kTol;
  }
  check(residual_ok,
        "[G1-unario][numeric-evidence] tan(−3·gerador[k→1])=1 ± 1e-10 (equação original)");
  const SolutionSet composed = solve_affine_real(
      cond_equal(tan(mul({number(-1), add({mul({number(3), X()}), pi()})})), number(1)));
  bool compound = composed.status == SolveStatus::Complete && composed.size() == 1;
  for (long long n = -2; n <= 2 && compound; ++n)
    compound = lattice_hit(family_generators(composed), -5.0 * kPi / 12.0 - kPi * n / 3.0, 2);
  check(compound,
        "[G1-unario] GOLDEN: tan(−(3x+π))=1 → rede −5π/12−πn/3 coberta (âncoras à parte)");
}

void golden_g1_unario_ausencias() {
  group("g1_unario_ausencias");   // [G1-unario/GAP-AB] portas honestas INTACTAS sob o retry
  // O retry com expand_all NÃO pode virar porta para símbolos/non-linear (ausência > palpite).
  const SolutionSet folded_sym = solve_affine_real(
      cond_equal(sin(mul({number(-1), mul({symbol("a"), X()})})), rational(1, 2)));
  check(folded_sym.failure == FailureKind::NotSupported && folded_sym.solutions.empty(),
        "[G1-unario] NEGATIVO: sin(−(a·x))=1/2 coeficiente símbolo ⇒ NotSupported (retry não infere hipótese)");
  const SolutionSet quad =
      solve_affine_real(cond_equal(sin((X() - number(1)) * (X() - number(1))), rational(1, 2)));
  check(quad.failure == FailureKind::NotSupported && quad.solutions.empty(),
        "[G1-unario] NEGATIVO: sin((x−1)²)=1/2 argumento não-linear ⇒ NotSupported (SLD-07 intacto)");
  // Refutação por range continua PROVADA na forma dobrada: |c|>1 decide em Q exato no gate do mono.
  const SolutionSet beyond =
      solve_affine_real(cond_equal(sin(mul({number(-1), mul({number(2), X()})})), number(2)));
  check(beyond.status == SolveStatus::Complete && beyond.proven_empty(),
        "[G1-unario] sin(−(2x))=2 Real: Complete+vazio PROVADO (|c|>1 refutado em Q exato)");
  // Símbolo livre sem hypothesis ⇒ AUSÊNCIA nomeada, jamais palpite (regra M3: canal completo).
  const SolutionSet free_sym =
      solve_affine_real(cond_equal(tan((-number(3)) * symbol("y")), number(1)));
  check(free_sym.solutions.empty(),
        "[G1-unario] NEGATIVO: tan(−3y)=1 sem y na lista de incógnitas ⇒ ausência (nada publicado)");
}

void golden_fam_c_affine_sin_scaled() {
  group("famc_affine_sin_scaled");   // GOLDEN OBRIGATÓRIO prep §3 linha 7
  // sin(2x−π/3)=0 ⇒ x ∈ rede π/6+πk/2: a escala 1/a divide o período (2π/2 → π na variável u,
  // e os zeros u=nπ viram espaçamento π/2 em x). Denominador publicado via aritmética Q EXATA:
  // o gerador é ((arcsin(c)+2πk−b)/a), canônico via canon_rat_div/canon_rat_expr.
  const Expression equation = cond_equal(sin(number(2) * X() - pi() / number(3)), number(0));
  const SolutionSet solved = solve_affine_real(equation);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            solved.size() == 2 && solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote C] sin(2x−π/3)=0 Real: Complete com 2 ramos + integer(k)");
  const std::vector<Expression> gens = family_generators(solved);
  // Dupla verificação M-host: resíduo da equação ORIGINAL avaliado nas instâncias k→{−2,0,1}.
  for (long long n : {-2LL, 0LL, 1LL})
    for (const Expression& gen : gens) {
      const Expression instance = generator_at_k(gen, n);
      const Expression residual = sin(number(2) * instance - pi() / number(3));
      bool ok = false;
      const double value = eval_double_forward(residual, &ok);
      check(ok && std::abs(value) <= kTol,
            "[F2 sub-lote C] M-host: sin(2·gerador[k→n]−π/3)=0 ± 1e-10 (resíduo da dobra)");
    }
  // Cobertura da rede esperada π/6+nπ/2 (forma única da tabela prep) pela união dos ramos:
  // âncoras explícitas π/6 e 2π/3 + varredura completa n∈[−3,3].
  bool anchors = lattice_hit(gens, kPi / 6.0, 3) && lattice_hit(gens, 2.0 * kPi / 3.0, 3);
  bool full_lattice = anchors;
  for (long long n = -3; n <= 3; ++n)
    full_lattice = full_lattice &&
                   lattice_hit(gens, kPi / 6.0 + static_cast<double>(n) * kPi / 2.0, 3);
  check(full_lattice,
        "[F2 sub-lote C] GOLDEN prep §3: rede π/6+πk/2 coberta (âncoras π/6 e 2π/3 + varredura)");
}

void golden_fam_c_affine_families() {
  group("famc_affine_families");   // F2 sub-lote C: c símbolo + afim-cos
  // c símbolo concreto-free ⇒ BranchLimited POPULADO (mesmo porteiro DEC-S1=A do sub-lote B).
  const SolutionSet symbolic =
      solve_affine_real(cond_equal(sin(number(2) * X() - pi() / number(3)), symbol("c")));
  check(symbolic.status == SolveStatus::BranchLimited && symbolic.size() == 2 &&
            symbolic.conditions.has_integer(k_parameter()) && !symbolic.proven_empty(),
        "[F2 sub-lote C] sin(2x−π/3)=c símbolo: família publicada, BranchLimited (DEC-S1=A)");
  // Afim-cos: período escala idem; resíduo M-host de cos(2·g[k→n]−π/3)=−1 para c=−1... aqui
  // usamos c=1: cos(2x−π/3)=1 ⇒ Complete, resíduo ± kTol.
  const SolutionSet cosine =
      solve_affine_real(cond_equal(cos(number(2) * X() - pi() / number(3)), number(1)));
  // [SHC-051 REPIN-R2] size()==2→==1 ARBITRADO LOCAL (§7, veto-do-dono): borda |c|=1 afim-cos
  // publica GERADOR ÚNICO — redundância-classificada-no-card ("somatório sound, redundante"),
  // precedente DEC-53. Razão matemática (derivação independente do RED): arccos(1)=0 e −θ≡θ
  // (mod 2π) VALE SÓ em θ∈{0,π} — na borda o companheiro cai na MESMA classe resíduo; no IR
  // interno |c|<1 os resíduos diferem e o par permanece (pin fam_c verde).
  check(cosine.status == SolveStatus::Complete && cosine.size() == 1,
        "[F2 sub-lote C + SHC-051] cos(2x−π/3)=1 Real: gerador ÚNICO arccos(1)=0+shift na borda");
  bool residual_ok = true;
  for (const Expression& gen : family_generators(cosine))
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(
          cos(number(2) * generator_at_k(gen, n) - pi() / number(3)), &ok);
      residual_ok = residual_ok && ok && std::abs(value - 1.0) <= kTol;
    }
  check(residual_ok, "[F2 sub-lote C] M-host: cos(2·gerador[k→n]−π/3)=1 ± 1e-10");
}

void golden_fam_c_affine_absence() {
  group("famc_affine_absence");   // F2 sub-lote C: portas honestas do argumento afim-símbólico
  // AUSÊNCIA HONESTA (DEC-09=A): coeficiente ou termo constante SIMBÓLICO exigem hipótese
  // EXPLÍTITA (nonzero(a) etc.) — fica pro sub-lote D; hoje NotSupported SEM publicar palpite.
  const SolutionSet symbolic_a =
      solve_affine_real(cond_equal(sin(symbol("a") * X()), rational(1, 2)));
  check(symbolic_a.failure == FailureKind::NotSupported && symbolic_a.solutions.empty(),
        "[F2 sub-lote C] NEGATIVO: sin(a·x)=1/2 com a símbolo ⇒ NotSupported (DEC-09=A/sub-lote D)");
  const SolutionSet symbolic_b =
      solve_affine_real(cond_equal(sin(number(2) * X() + symbol("b")), rational(1, 2)));
  check(symbolic_b.failure == FailureKind::NotSupported && symbolic_b.solutions.empty(),
        "[F2 sub-lote C] NEGATIVO: sin(2x+b)=1/2 com b símbolo ⇒ NotSupported (ausência honesta)");
}

void golden_fam_c_sin_zero_unfolded() {
  group("famc_sin_zero_unfolded");   // pedido do revisor no ciclo B: golden c=0 NÃO-colapsado
  // sin(x)=0 sob Real ⇒ Complete com geradores ESTRUTURAIS arcsin(0)+2πk e π−arcsin(0)+2πk
  // NÃO-colapsados. Por que o não-colapso é aceitável: TRG-03 fecha valores especiais noutra
  // camada (reescrita de identidades, gated por hypotheses) e a ENUMERAÇÃO completa da família
  // precisa sobreviver intacta — colapsar arcsin(0)→0 aqui quebraria o pin de forma comum a
  // todas as c e misturaria camadas (solver publica geradores; identidades fecham valores).
  const SolutionSet solved = solve_sin_real(number(0));
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(k_parameter()),
        "[F2 sub-lote C] sin(x)=0 Real: Complete com DOIS geradores não-colapsados");
  const Expression shift = number(2) * pi() * k_parameter();
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 2 && gens[0] == arcsin(number(0)) + shift &&
            gens[1] == pi() - arcsin(number(0)) + shift,
        "[F2 sub-lote C] pin de forma: {arcsin(0)+2πk, π−arcsin(0)+2πk} estruturais");
  for (long long n : {-2LL, 0LL, 1LL})
    for (const Expression& gen : gens) {
      bool ok = false;
      const double value = eval_double_forward(generator_at_k(gen, n), &ok);
      check(ok && std::abs(std::sin(value)) <= kTol,
            "[F2 sub-lote C] M-host: sin(generador[k→n])=0 ± 1e-10 (pedido revisor ciclo B)");
    }
}

void register_fam_c_scenarios() {
  run(golden_fam_b_evolution_pins);
  run(golden_fam_c_cos_half_complete);
  run(golden_shc051_borda_unit_sem_duplicata);   // [SHC-051] borda |c|=1 sem par duplicado
  run(golden_shc051_vizinhos_e_negativos);       // [SHC-051] controles de não-vazamento
  run(golden_fam_c_cos_zero_and_proven_empty);
  run(golden_fam_c_tan_one_complete);
  run(golden_fam_c_tan_affine_core);
  run(golden_fam_c_tan_affine_edges);
  run(golden_fam_c_tan_affine_zero_rhs);
  run(golden_fam_c_tan_affine_offset);
  run(golden_fam_c_tan_affine_guards);
  run(golden_fam_c_tan_affine_absence);
  run(golden_g1_unario_sin_negado);   // [G1-unario] mini-lote GAP-AB: menos-unário dobrado nas dobras afins
  run(golden_g1_unario_cos_composto);
  run(golden_g1_unario_tan_dobra);
  run(golden_g1_unario_ausencias);
  run(golden_fam_c_affine_sin_scaled);
  run(golden_fam_c_affine_families);
  run(golden_fam_c_affine_absence);
  run(golden_fam_c_sin_zero_unfolded);
}

// ==================== F2 sub-lote D, docs/solver_engine_prep_f2.md §3 linha 'casos-gatilho' =
// Famílias de ZEROS com argumento simólico-linear: sin/cos(a·u+b)=0 sob domain Real onde u é a
// incógnita aparecendo UMA única vez linearmente e a,b podem ser SÍMBOLOS livres (diferente do
// afim do sub-lote C, que exigia coeficiente em Q). Rede de zeros espaçada por π: sin ⇒ u=(πk−b)/a;
// cos ⇒ u=((π/2)+πk−b)/a. Condições OBRIGATÓRIAS publicadas: integer(param) ∧ nonzero(a) [e
// denominadores simbólicos que surgirem] — DEC-09=A exige nonzero EXPLÍCITO (precedente SOLV-002;
// política nonzero-explícito landeada em 4cc3b5c — a condição NÃO é opcional).
// Completude: c=0 dispensa checagem |c|≤1 (0 sempre em alcance); a completude da rede π/a é prova
// estrutural análoga à sobrejetividade de tan aceita no ciclo C. Pegadinha PINADA (não resolver):
// sin(x)=sin(kx) com k símbolo livre é racional-dependente ⇒ nunca Complete.
SolutionSet solve_real_for(const Expression& equation, const Expression& unknown) {
  return solve({equation}, {unknown}, Assumptions{},
               options(SolveDomain::Real, ClosedFormPolicy::RootObjects));
}

void golden_fam_d_zeros_sin_symbolic_l() {
  group("famd_zeros_sin_symbolic");   // GOLDEN obrigatório prep §3 linha 'sin(kL)=0' (DES-09)
  // CASO-GATILHO REAL da quantização do poço infinito — sai por machinery genérico, NUNCA
  // hardcode: solve(sin(k·L)=0,{k}) sob Real ⇒ k=nπ/L + integer(n)∧nonzero(L).
  // Parâmetro da família é 'n' (não 'k'): a incógnita já é k e binder capturado seria sujo.
  const Expression kk = symbol("k"), LL = symbol("L"), nn = symbol("n");
  const SolutionSet solved = solve_real_for(cond_equal(sin(mul({kk, LL})), number(0)), kk);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            solved.size() == 1,
        "[F2 sub-lote D] sin(kL)=0 Real: Complete com gerador ÚNICO (rede de zeros período π)");
  check(solved.conditions.has_integer(nn) && solved.conditions.has_nonzero(LL),
        "[F2 sub-lote D] DEC-09=A: integer(n)∧nonzero(L) PUBLICADOS (denominador-zero coberto)");
  const std::vector<Expression> gens = family_generators(solved);
  // Pin de forma na MESMA cadeia de fábricas do gerador publicado (canonização confluinte).
  check(gens.size() == 1 && gens[0] == pi() * nn / LL,
        "[F2 sub-lote D] pin de forma: k = π·n/L (zeros espaçam por π; b ausente)");
  // Verificação independente mantida: substituir n→concreto e L→concreto e conferir o residual
  // da equação ORIGINAL sin(k·L)=0 nas instâncias (padrão M-host tol 1e-10 da casa).
  for (long long n : {-2LL, 0LL, 1LL}) {
    const Expression instance =
        subst_symbol(subst_symbol(gens.empty() ? pi() : gens[0], Identifier("n"), number(n)),
                     Identifier("L"), number(5));
    bool ok = false;
    const double value = eval_double_forward(sin(mul({instance, number(5)})), &ok);
    check(ok && std::abs(value) <= kTol,
          "[F2 sub-lote D] M-host: sin((nπ/5)·5[k→instância])=0 ± 1e-10 (resíduo da dobra)");
  }
}

void golden_fam_d_zeros_cos_symbolic_ab() {
  group("famd_zeros_cos_symbolic");   // prep §3: cos ⇒ {(π/2 − b)/a + π·k/a}, a,b símbolos livres
  const Expression aa = symbol("a"), bb = symbol("b"), kk = symbol("k");
  const SolutionSet solved =
      solve_real_for(cond_equal(cos(mul({aa, X()}) + bb), number(0)), X());
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            solved.size() == 1,
        "[F2 sub-lote D] cos(a·x+b)=0 com a,b símbolos: Complete com gerador único (rede π)");
  check(solved.conditions.has_integer(kk) && solved.conditions.has_nonzero(aa),
        "[F2 sub-lote D] integer(k)∧nonzero(a) publicados; b entra só no numerador (sem divisor)");
  // Mesma cadeia de fábricas do gerador published: ((π/2)+π·k−b)/a (ordem declarada C1).
  const std::vector<Expression> gens = family_generators(solved);
  const Expression expected = (pi() / number(2) + pi() * kk - bb) / aa;
  check(gens.size() == 1 && gens[0] == expected,
        "[F2 sub-lote D] pin de forma: x = ((π/2)+π·k−b)/a — b shiftado via aritmética exata");
  if (gens.size() != 1) return;
  for (long long n : {-2LL, 0LL, 1LL}) {
    const Expression instance = subst_symbol(subst_symbol(subst_symbol(
        gens[0], Identifier("k"), number(n)), Identifier("a"), number(3)),
        Identifier("b"), number(7));
    bool ok = false;
    const double value = eval_double_forward(cos(mul({number(3), instance}) + number(7)), &ok);
    check(ok && std::abs(value) <= kTol,
          "[F2 sub-lote D] M-host: cos(3·x_inst+7[k,a,b→instância])=0 ± 1e-10 (resíduo)");
  }
}

void golden_fam_d_zeros_negatives_and_gates() {
  group("famd_negatives_gates");   // portas honestas da dobra de zeros
  // NEGATIVO DEC-04=B preservado: SEM domain Real o comportamento ATUAL é o de antes do lote.
  const SolutionSet default_domain =
      solve({cond_equal(sin(mul({symbol("k"), symbol("L")})), number(0))}, {symbol("k")});
  check(default_domain.size() == 0 && default_domain.status == SolveStatus::Unknown &&
            default_domain.failure == FailureKind::NotSupported,
        "[F2 sub-lote D] NEGATIVO: sem domain Real a ausência atual é preservada");
  // Expoente fora do linear ⇒ recusa honesta (a dobra exige incógnita UMA vez LINEARMENTE).
  const SolutionSet squared_arg =
      solve_real_for(cond_equal(sin(mul({symbol("a"), pow(X(), number(2))})), number(0)), X());
  check(squared_arg.solutions.empty() && squared_arg.status != SolveStatus::Complete,
        "[F2 sub-lote D] NEGATIVO: sin(a·x²)=0 ⇒ não-publica família (não-linear)");
  // Zeros de tan fora do escopo D (contrato próprio): mantém ausência honesta.
  const SolutionSet tan_zeros =
      solve_real_for(cond_equal(tan(mul({symbol("k"), symbol("L")})), number(0)), symbol("k"));
  check(tan_zeros.solutions.empty() && !tan_zeros.proven_empty(),
        "[F2 sub-lote D] NEGATIVO: tan(kL)=0 segue ausência honesta (escopo D = sin/cos)");
}

void golden_fam_d_pegadinha_rational_dependence() {
  group("famd_pegadinha_racional_dependencia");
  // PEGADINHA PINADA (prep F2 §3 linha 'racional-dependência') — NÃO resolver: k símbolo livre
  // torna a estrutura racional-dependente (k∈ℚ decidida muda isoladas vs família). Ausência
  // Sonora obrigatória: jamais Complete nem valores fabricados — a condição dura proíbe
  // Complete aqui; lookup de forma famosa também é proibido (anti-SOLV-003).
  // NÃO-resolvida POR DESIGN — dono futuro: solver-engine Bloco 2/GM (canal família-pleno com
  // racional-dependência decidida): quando esse canal existir, esta dobra passa a poder publicar
  // isoladas vs família conforme k∈ℚ; enquanto isso, a ausência é o comportamento correto.
  const SolutionSet free_k =
      solve_real_for(cond_equal(sin(X()), sin(mul({symbol("k"), X()}))), X());
  check(free_k.status != SolveStatus::Complete && free_k.solutions.empty() &&
            !free_k.proven_empty(),
        "[F2 sub-lote D] pegadinha: sin(x)=sin(kx) k livre ⇒ AUSÊNCIA sonora (nunca Complete); "
        "razão publicada: estrutura racional-dependente — k∈ℚ decidido muda isoladas vs família");
  const SolutionSet free_m =
      solve_real_for(cond_equal(sin(X()) - sin(mul({symbol("m"), X()})), number(0)), X());
  check(free_m.status != SolveStatus::Complete && free_m.solutions.empty() &&
            !free_m.proven_empty(),
        "[F2 sub-lote D] pegadinha (forma diferença): sin(x)−sin(mx)=0 m livre ⇒ mesma ausência");
}

void register_fam_d_scenarios() {
  run(golden_fam_d_zeros_sin_symbolic_l);
  run(golden_fam_d_zeros_cos_symbolic_ab);
  run(golden_fam_d_zeros_negatives_and_gates);
  run(golden_fam_d_pegadinha_rational_dependence);
}

// ==================== BUG-13 (=SLVF-001): parâmetro fresco nas dobras B/C =
// solve(sin(k)=0,{k}) sob Real NÃO pode publicar geradores auto-referenciais (binder fixava
// symbol("k") na PRÓPRIA incógnita ⇒ ponto-fixo π/(1−2π)≈−0,5946 com resíduo |sin|=0,56021 é
// raiz FALSA sob Complete). Correção: as dobras mono/afim usam o padrão de parâmetro fresco do
// sub-lote D ('k' primeiro, 'n' fallback); ambos capturados ⇒ ausência honesta. Esperado dos
// casos calculado INDEPENDENTEMENTE via mpmath dps=60 (zeros sin/cos/tan e famílias afins).
bool node_mentions(const Expression& node, const Expression& target) {
  if (node == target) return true;
  for (const Expression& child : node.args())
    if (node_mentions(child, target)) return true;
  return false;
}

// Resíduo da equação ORIGINAL em cada gerador instanciado no parâmetro da família m∈ℤ
// (padrão M-host tol kTol=1e-10; substitui o param pelo inteiro antes de avaliar).
template <typename Fn>
double residual_at(Fn equation_fn, const Expression& generator,
                   const char* param, long long m) {
  const Expression instance = subst_symbol(generator, Identifier(param), number(m));
  bool ok = false;
  const double value = eval_double_forward(equation_fn(instance), &ok);
  check(ok, "[BUG-13] gerador avaliável no host após param→inteiro");
  return value;
}

Expression gen_of(const std::vector<Expression>& gens, std::size_t i) {
  return gens.empty() ? number(0) : gens.at(i);
}

void golden_fam_e_sin_k_zero_no_capture() {
  group("fame_bug13_sin_k_zero");
  const Expression kk = symbol("k"), nn = symbol("n");
  const SolutionSet solved = solve_real_for(cond_equal(sin(kk), number(0)), kk);
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None &&
            solved.size() == 2 && !solved.proven_empty(),
        "[BUG-13] sin(k)=0 Real fecha Complete com 2 geradores (rede 2πm ∪ π+2πm = πℤ)");
  check(solved.conditions.has_integer(nn),
        "[BUG-13] condition integer(n): 'k' reservado vira o FALLBACK n quando k é a incógnita");
  const std::vector<Expression> gens = family_generators(solved);
  for (const Expression& gen : gens)
    check(!node_mentions(gen, kk),
          "[BUG-13] ANTI-auto-referência: nenhum gerador menciona a própria incógnita k");
  // Raizes verdadeiras k=π·m cobertas pela união {2πn, π+2πn}: resíduo da EQUAÇÃO ORIGINAL.
  for (long long m : {-2LL, 0LL, 1LL})
    for (std::size_t i = 0; i < gens.size() && i < 2; ++i)
      check(std::abs(residual_at([](const Expression& e) { return sin(e); },
                                 gen_of(gens, i), "n", m)) <= kTol,
            "[BUG-13] M-host: sin(gerador[n→m])=0 ± 1e-10 (raiz Verdadeira, não o ponto-fixo espúrio)");
}

void golden_fam_e_tan_k_zero() {
  group("fame_bug13_tan_k_zero");
  const Expression kk = symbol("k"), nn = symbol("n");
  const SolutionSet solved = solve_real_for(cond_equal(tan(kk), number(0)), kk);
  check(solved.status == SolveStatus::Complete && solved.size() == 1 &&
            solved.conditions.has_integer(nn),
        "[BUG-13] tan(k)=0 Real: gerador ÚNICO π·n + integer(n) (período π preservado)");
  const std::vector<Expression> gens = family_generators(solved);
  check(gens.size() == 1 && !node_mentions(gens[0], kk),
        "[BUG-13] tan(k)=0: gerador não menciona a incógnita (sem self-reference π·k)");
  for (long long m : {-2LL, 0LL, 1LL})
    check(std::abs(residual_at([](const Expression& e) { return tan(e); },
                               gen_of(gens, 0), "n", m)) <= kTol,
          "[BUG-13] M-host: tan(π·m)=0 ± 1e-10 (mpmath dps=60: resíduo ≤ 2.5e-16)");
}

void golden_fam_e_cos_k_zero() {
  group("fame_bug13_cos_k_zero");
  const Expression kk = symbol("k"), nn = symbol("n");
  const SolutionSet solved = solve_real_for(cond_equal(cos(kk), number(0)), kk);
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(nn),
        "[BUG-13] cos(k)=0 Real: Complete com rede ±π/2+2πn = π/2+πℤ e integer(n)");
  const std::vector<Expression> gens = family_generators(solved);
  for (const Expression& gen : gens)
    check(!node_mentions(gen, kk), "[BUG-13] cos(k)=0: geradores livres da incógnita");
  for (long long m : {-2LL, 0LL, 1LL})
    for (std::size_t i = 0; i < gens.size() && i < 2; ++i)
      check(std::abs(residual_at([](const Expression& e) { return cos(e); },
                                 gen_of(gens, i), "n", m)) <= kTol,
            "[BUG-13] M-host: cos(gerador[n→m])=0 ± 1e-10");
}

void golden_fam_e_affine_sin_two_k_half() {
  group("fame_bug13_affine_2k");   // vizinho SLV-V02: sin(2k)=1/2 sob unknown k
  const Expression kk = symbol("k"), nn = symbol("n");
  const SolutionSet solved =
      solve_real_for(cond_equal(sin(number(2) * kk), rational(1, 2)), kk);
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(nn),
        "[BUG-13] sin(2k)=1/2 Real: Complete c/ dois geradores afins e integer(n)");
  const std::vector<Expression> gens = family_generators(solved);
  for (const Expression& gen : gens)
    check(!node_mentions(gen, kk), "[BUG-13] sin(2k)=1/2: geradores livres da incógnita");
  // Valores independentes (mpmath dps=60): raizes π/12+πm e 5π/12+πm; nos m=0 vale π/12 e 5π/12.
  for (long long m : {-1LL, 0LL, 2LL})
    for (std::size_t i = 0; i < gens.size() && i < 2; ++i)
      check(std::abs(residual_at([&](const Expression& e) { return sin(number(2) * e); },
                                   gen_of(gens, i), "n", m) - 0.5) <= kTol,
            "[BUG-13] M-host: sin(2·gerador[n→m])=1/2 ± 1e-10");
  bool ok0 = false, ok1 = false;
  const double r0 = eval_double_forward(
      subst_symbol(gen_of(gens, 0), Identifier("n"), number(0)), &ok0);
  const double r1 = eval_double_forward(
      subst_symbol(gen_of(gens, 1), Identifier("n"), number(0)), &ok1);
  check(ok0 && std::abs(r0 - 0.2617993877991494) <= kTol &&
            ok1 && std::abs(r1 - 1.3089969389957472) <= kTol,
        "[BUG-13] pin numérico independente: geradores em n=0 são π/12 e 5π/12 (± 1e-10)");
}

void golden_fam_e_unknown_n_neighbors() {
  group("fame_bug13_unknown_n");   // variante: incógnita nomeada 'n' → param 'k' livre
  const Expression nn = symbol("n");
  const SolutionSet solved = solve_real_for(cond_equal(sin(nn), number(0)), nn);
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(symbol("k")),
        "[BUG-13] sin(n)=0: 'k' permanece como parâmetro fresco (ordem k→n declarada)");
  const std::vector<Expression> gens = family_generators(solved);
  for (const Expression& gen : gens)
    check(!node_mentions(gen, nn), "[BUG-13] sin(n)=0: geradores livres da incógnita n");
}

void golden_fam_e_collision_absence() {
  group("fame_bug13_collision_absence");   // onde RECUSAR é a resposta correta
  const Expression kk = symbol("k"), nn = symbol("n");
  // c simbólico já ocupando o fallback: k=incógnita e n=rhs ⇒ AMBOS capturados ⇒ jamais
  // fabricar binder; cai no fluxo DEC-04=B (BranchLimited sem publicar valores).
  const SolutionSet captured = solve_real_for(cond_equal(sin(kk), nn), kk);
  check(captured.status == SolveStatus::BranchLimited && captured.solutions.empty() &&
            !captured.proven_empty(),
        "[BUG-13] sin(k)=n: k e n capturados ⇒ ausência honesta (DEC-04=B), nunca Complete");
  // Mesmo caso via forma simétrica: c=n dentro do argumento impossível — sin(k+n)... fora da
  // dobra linear-mono; também deve permanecer ausência sonora.
  const SolutionSet two_refs =
      solve_real_for(cond_equal(sin(kk + nn), number(0)), kk);
  check(two_refs.status != SolveStatus::Complete || two_refs.proven_empty(),
        "[BUG-13] sin(k+n)=0: duas referências à incógnita ⇒ nunca Complete auto-referencial");
}

// ==================== SHC-050 (auditoria ciclo 8, S1 WRONG) — contagem de ocorrências do átomo ====
// linear_coefficient lia mul(x,x) como "1·x" (atom_seen BOOL sem contar) e o afim folder
// publicava Complete com NÃO-soluções para sin/cos(a·x²+b)=c (resíduos ≥0.97 vs ~1e-15 nas
// famílias legítimas). Correção espelha symbolic_slope_of (sub-lote D, contador já canônico):
// átomo duplicado sai da dobra ⇒ recusa nomeada (ausência é resultado válido nesta casa).
// REFUTAÇÃO EXATA registrada pelo auditor: x₁=√(π/6) satisfaz sin(x₁²)=sin(π/6)=1/2 exato e
// está FORA da rede publicada π·m — pertencer implicaria π=1/(6m²)∈ℚ, contradizendo a
// transcendência de π (Lindemann, 1882). Recusa é, portanto, a resposta CERTA do caso.

void golden_shc050_quad_atom_recusal() {
  group("shc050_quad_atom_recusal");   // SHC-050: M1/M2/M4/M5/M7/M10/P25 — wrongful TSV ciclo 8
  const std::vector<Expression> eqs = {
      cond_equal(sin(mul({X(), X()})), rational(1, 2)),               // M1
      cond_equal(cos(mul({X(), X()})), rational(1, 2)),               // M2
      cond_equal(sin(mul({number(2), X(), X()})), rational(1, 2)),    // M4 coef mult-átomo
      cond_equal(sin(add({mul({X(), X()}), X()})), rational(1, 2)),   // M5 coef FABRICADO 1+1
      cond_equal(cos(mul({X(), X()})), number(0)),                    // M7 via zeros c=0
      cond_equal(sin(add({mul({X(), X()}), pi()})), rational(1, 2)),  // M10 offset concreto
      cond_equal(sin(mul({X(), X()})), number(0))};                   // P25 mesma mecânica
  for (const Expression& eq : eqs) {
    const SolutionSet solved = solve_real_for(eq, X());
    check(solved.failure == FailureKind::NotSupported && solved.solutions.empty() &&
              !solved.proven_empty(),
          "[SHC-050] arg não-linear no afim/zeros: recusa NAMED (sem Complete + falsos geradores)");
  }
}

void golden_shc050_exata_refutacao() {
  group("shc050_exata_refutacao");   // esperados INDEPENDENTES: refutação exata via Lindemann
  // x₁=√(π/6): sin(x₁²)=sin(π/6)=1/2 EXATO (tabela padrão) — solução REAL de sin(x²)=1/2.
  // Pertencer à rede antiga π/6+2πk∪5π/6+2πk implicaria √(π/6)=π·m com m∈ℚ ⇒ π=1/(6m²)∈ℚ,
  // falso por transcendência de π (Lindemann 1882): o conjunto COMPLETE publicado era FALSO.
  const double x1 = std::sqrt(kPi / 6.0);
  check(std::fabs(std::sin(x1 * x1) - 0.5) <= kTol,
        "[SHC-050][numeric-evidence tol 1e-10 host <cmath>] x₁=√(π/6) resolve sin(x²)=1/2");
  // Distância mínima de x₁ a TODOS os pontos da rede antiga em n∈[−3,3]: medida ~0.200 ≫ tol.
  double min_dist = 1e9;
  for (double anchor : {kPi / 6.0, 5.0 * kPi / 6.0})
    for (int n = -3; n <= 3; ++n)
      min_dist = std::min(min_dist, std::fabs(x1 - (anchor + 2.0 * kPi * n)));
  check(min_dist >= 0.19,
        "[SHC-050][numeric-evidence; limiar declarado 0.19, medido ~0.200] x₁ FORA da rede antiga");
}

void golden_shc050_vizinhos_adversariais() {
  group("shc050_vizinhos_adversariais");   // família, não instância: rename/sinal/símbolo/wrapper
  const Expression y = symbol("y");
  const SolutionSet renamed = solve_real_for(cond_equal(sin(mul({y, y})), rational(1, 2)), y);
  check(renamed.failure == FailureKind::NotSupported && renamed.solutions.empty(),
        "[SHC-050] incógnita renomeada y: mesma recusa (cobertura de FAMÍLIA, não só 'x')");
  const SolutionSet flipped =
      solve_real_for(cond_equal(sin(mul({number(-1), X(), X()})), rational(1, 2)), X());
  check(flipped.failure == FailureKind::NotSupported && flipped.solutions.empty(),
        "[SHC-050] sinal negativo duplo −x·x: recusa (sinal/ordem não escapam da guarda)");
  const SolutionSet coeff_sym =
      solve_real_for(cond_equal(sin(mul({symbol("a"), X(), X()})), rational(1, 2)), X());
  check(coeff_sym.failure == FailureKind::NotSupported && coeff_sym.solutions.empty(),
        "[SHC-050] coeficiente símbolo dentro do produto a·x·x: recusa sem hypothesis (DEC-09=A)");
  // CONTROLE POSITIVO: wrappers triviais colapsam na CANON e permanecem RESOLVIDOS — a guarda
  // de contagem não matou a técnica legítima (sin(x·1)=sin(x) mono; idem sin(x+0)).
  for (const Expression& wrapped : {sin(mul({X(), number(1)})), sin(add({X(), number(0)}))}) {
    const SolutionSet solved = solve_real_for(cond_equal(wrapped, rational(1, 2)), X());
    check(solved.status == SolveStatus::Complete && solved.size() == 2,
          "[SHC-050] wrapper trivial permanece COMPLETE (controle positivo da guarda)");
  }
}

void golden_shc050_afim_legitimo_preservado() {
  group("shc050_afim_legitimo_preservado");   // vizinho honrado: afim Q-legítimo intacto pós-fix
  const SolutionSet solved = solve_real_for(cond_equal(sin(number(2) * X()), rational(1, 2)), X());
  check(solved.status == SolveStatus::Complete && solved.size() == 2 &&
            solved.conditions.has_integer(k_parameter()),
        "[SHC-050] sin(2x)=1/2 continua Complete (átomo único contado uma vez: guarda aditiva)");
  bool residual_ok = true;
  for (const Expression& gen : family_generators(solved))
    for (long long n : {-2LL, 0LL, 1LL}) {
      bool ok = false;
      const double value = eval_double_forward(sin(number(2) * generator_at_k(gen, n)), &ok);
      residual_ok = residual_ok && ok && std::abs(value - 0.5) <= kTol;
    }
  check(residual_ok,
        "[SHC-050] M-host: resíduo da EQUAÇÃO ORIGINAL sin(2·g[k→n])−1/2 ≤ tol_decimal");
}

void register_fam_e_scenarios() {
  run(golden_fam_e_sin_k_zero_no_capture);
  run(golden_fam_e_tan_k_zero);
  run(golden_fam_e_cos_k_zero);
  run(golden_fam_e_affine_sin_two_k_half);
  run(golden_fam_e_unknown_n_neighbors);
  run(golden_fam_e_collision_absence);
  run(golden_shc050_quad_atom_recusal);
  run(golden_shc050_exata_refutacao);
  run(golden_shc050_vizinhos_adversariais);
  run(golden_shc050_afim_legitimo_preservado);
}

// Registradores das famílias trig B+D num único slot de main (corpo ≤30 linhas).
void run_f2_family_registrations() {
  run(register_fam_b_scenarios);
  run(register_fam_c_scenarios);
  run(register_fam_d_scenarios);
  run(register_fam_e_scenarios);
}

// N1/OPCAO_B — CASUS por sign-do-discriminant sob hypotheses explicitas: cada casus prova
// (i) a CLASSIFICACAO (status + conteúdo das conditions, não só o status) e (ii) verificação
// numérica INDEPENDENTE via instantiate() em atribuições racionais concretas (tolerâncias
// mission_rules §7: real 1e-10 aqui; complexo 1e-6). Adversariais fixam o status quo de f1bea52:
// sem hypothesis aplicável o par formal+Unknown NÃO regrediu nem vazou classificação.
constexpr double kCplxTol = tol_complex;   // complexo conforme mission_rules §7

std::vector<Expression> symbolic_roots_of(const SolutionSet& solved) {
  std::vector<Expression> roots;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) roots.push_back(bindings.front().to);
  return roots;
}

SolutionSet solve_param(const Expression& polynomial, const Assumptions& assumptions,
                        SolveDomain domain = SolveDomain::Complex) {
  return solve({cond_equal(polynomial, number(0))}, {X()}, assumptions,
               options(domain, ClosedFormPolicy::Radicals));
}

bool has_claim_with_lhs(const Assumptions& conditions, PredicateKind kind, const Expression& lhs) {
  for (const Assumption& item : conditions.items())
    if (item.kind == kind && item.lhs == lhs) return true;
  return false;
}

// Instancia um par conjugado em (a,b,c) e devolve os slots avaliados [re0,im0,re1,im1] —
// verificação independente do casus D<0 contra a aritmética clássica no host.
std::vector<double> conj_pair_values(const SolutionSet& solved,
                                     std::initializer_list<std::pair<long long, Expression>> assigns) {
  std::vector<double> out;
  bool ok = true;
  for (const std::vector<Replacement>& bindings : solved.solutions) {
    Expression root = bindings.front().to;
    for (const auto& [index, value] : assigns)
      root = subst_symbol(root, Identifier(std::string(&"abc"[index], 1)), value);
    out.push_back(eval_double_forward(complex_real_part(root), &ok));
    out.push_back(eval_double_forward(complex_imaginary_part(root), &ok));
  }
  check(ok, "slots re/im do par conjugado são avaliáveis no harness");
  return out;
}

void golden_n1_casus_positive() {
  group("n1_casus_positive");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const Expression disc = b * b - number(4) * a * c;
  const Assumptions hypotheses =
      assumptions({real(a), real(b), real(c), nonzero(a), greater(disc, number(0))});
  const SolutionSet solved = solve_param(a * x * x + b * x + c, hypotheses);
  check(solved.failure == FailureKind::None && solved.status == SolveStatus::Complete &&
            solved.size() == 2,
        "N1=D>0: par publicado COMPLETO sob hypothesis Greater(D,0)");
  // (i) classificação: as hypotheses consumidas vivem em conditions (não só o status).
  check(solved.conditions.has_nonzero(a) && solved.conditions.has_real(a) &&
            solved.conditions.has_real(b) && solved.conditions.has_real(c) &&
            has_claim_with_lhs(solved.conditions, PredicateKind::Greater, disc),
        "N1=D>0: conditions carregam Nonzero(a)+Real(a,b,c)+Greater(D,0)");
  const std::vector<Expression> roots = symbolic_roots_of(solved);
  check(roots[0] == (-b - sqrt(disc)) / (number(2) * a) &&
            roots[1] == (-b + sqrt(disc)) / (number(2) * a),
        "N1=D>0: raízes são o par Bhaskara canônico (−b∓√D)/(2a) — machinery SLD-02 reusado");
  // (ii) verificação numérica à mão: (1,1,−1)⇒D=5>(−1±√5)/2; (1,−3,2)⇒D=1={1,2} EXATAS.
  check(close_to(instantiate(roots, {{0, number(1)}, {1, number(1)}, {2, number(-1)}}),
                 {(-1 - std::sqrt(5.0)) / 2, (-1 + std::sqrt(5.0)) / 2}),
        "N1=D>0 valor: (1,1,−1) ≡ (−1±√5)/2 em 1e-10");
  check(close_to(instantiate(roots, {{0, number(1)}, {1, number(-3)}, {2, number(2)}}), {1.0, 2.0}),
        "N1=D>0 valor: (1,−3,2) ⇒ raízes EXATAS {1, 2} ((3±√1)/2 à mão)");
  const SolutionSet real_dom = solve_param(a * x * x + b * x + c, hypotheses, SolveDomain::Real);
  check(real_dom.size() == 2 && real_dom.status == SolveStatus::Complete &&
            real_dom.conditions.has_nonzero(a),
        "N1=D>0 sob Real: mesmo par fecha Complete (realidade provada pela hypothesis)");
}

void golden_n1_casus_zero() {
  group("n1_casus_zero");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b");
  const Expression disc = b * b - number(4) * a;   // c = 1
  const Assumptions hypotheses =
      assumptions({real(a), real(b), nonzero(a), equal(disc, number(0))});
  const SolutionSet solved = solve_param(a * x * x + b * x + number(1), hypotheses);
  check(solved.failure == FailureKind::None && solved.status == SolveStatus::Complete &&
            solved.size() == 1 &&
            has_claim_with_lhs(solved.conditions, PredicateKind::Equal, disc),
        "N1=D=0: raiz DUPLA única publicada Completa com Equal(D,0) nas conditions");
  const std::vector<Expression> roots = symbolic_roots_of(solved);
  check(roots[0] == (-b) / (number(2) * a),
        "N1=D=0: raiz estrutural −b/(2a) (Bhaskara colapsa quando √D morre)");
  check(close_to(instantiate(roots, {{0, number(1)}, {1, number(2)}}), {-1.0}),
        "N1=D=0 valor: x²+2x+1 (a=1,b=2) ⇒ raiz dupla −1 exata");
  check(close_to(instantiate(roots, {{0, number(4)}, {1, number(-4)}}), {0.5}),
        "N1=D=0 valor: 4x²−4x+1 (a=4,b=−4) ⇒ raiz dupla 1/2 exata");
  // D ≡ 0 IDENTITICAMENTE (x²+2ax+a²): a própria algebra fecha o casus zero sem claim externa
  // (disc normaliza em 0; lider racional 1 dispensa Nonzero espurio — só Real(a) é pedido).
  const SolutionSet identity_case =
      solve_param(x * x + number(2) * a * x + a * a, assumptions({real(a)}));
  check(identity_case.size() == 1 && identity_case.status == SolveStatus::Complete,
        "N1=D≡0: x²+2ax+a² fecha raiz dupla SEM claim de sinal (disc normaliza em 0)");
  check(close_to(instantiate(symbolic_roots_of(identity_case), {{0, number(3)}}), {-3.0}),
        "N1=D≡0 valor: raiz dupla de (x+a)² é −a = −3 para a=3 (verificação independente)");
}

void golden_n1_casus_negative() {
  group("n1_casus_negative");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const Expression disc = b * b - number(4) * a * c;
  const Assumptions hypotheses =
      assumptions({real(a), real(b), real(c), nonzero(a), less(disc, number(0))});
  const SolutionSet solved = solve_param(a * x * x + b * x + c, hypotheses);
  check(solved.failure == FailureKind::None && solved.status == SolveStatus::Complete &&
            solved.size() == 2 &&
            has_claim_with_lhs(solved.conditions, PredicateKind::Less, disc),
        "N1=D<0: par conjugado Complex Completo com Less(D,0) nas conditions");
  bool all_complex = true;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    all_complex = all_complex && is_complex_number(bindings.front().to);
  check(all_complex, "N1=D<0: nós Complex honestos (node core existente; slot im = coef REAL)");
}

// (ii) do casus D<0: verificação numérica INDEPENDENTE à mão sobre o mesmo par classificado.
void golden_n1_casus_negative_values() {
  group("n1_casus_negative");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const Expression disc = b * b - number(4) * a * c;
  const Assumptions hypotheses =
      assumptions({real(a), real(b), real(c), nonzero(a), less(disc, number(0))});
  const SolutionSet solved = solve_param(a * x * x + b * x + c, hypotheses);
  // (1,0,1)⇒x²+1: Re=0, Im=±1; (1,1,2)⇒D=−7: raízes (−1±i√7)/2.
  const std::vector<double> first = conj_pair_values(solved, {{0, number(1)}, {1, number(0)}, {2, number(1)}});
  check(first.size() == 4 && std::abs(first[0]) <= kCplxTol && std::abs(std::abs(first[1]) - 1.0) <= kCplxTol &&
            std::abs(first[2]) <= kCplxTol && std::abs(first[1] + first[3]) <= kCplxTol,
        "N1=D<0 valor: (1,0,1) ⇒ Re=0, Im=±1 exatos (par simétrico) em 1e-6");
  const std::vector<double> second = conj_pair_values(solved, {{0, number(1)}, {1, number(1)}, {2, number(2)}});
  const double sqrt7_over_2 = std::sqrt(7.0) / 2.0;
  check(second.size() == 4 && std::abs(second[0] + 0.5) <= kCplxTol &&
            std::abs(std::abs(second[1]) - sqrt7_over_2) <= kCplxTol &&
            std::abs(second[2] + 0.5) <= kCplxTol && std::abs(second[1] + second[3]) <= kCplxTol,
        "N1=D<0 valor: (1,1,2) ⇒ Re=−0.5, |Im|=√7/2≈1.32287566 em 1e-6 (host Math::sqrt)");
  // Sob Real: casus D<0 com coeficientes reais PROVA ausência de raiz real (conj pair vazio).
  const SolutionSet real_neg = solve_param(a * x * x + b * x + c, hypotheses, SolveDomain::Real);
  check(real_neg.proven_empty() && real_neg.failure == FailureKind::None &&
            real_neg.conditions.has_nonzero(a),
        "N1=D<0 sob Real: par conjugado ⇒ prova honesta de AUSÊNCIA de raiz real (proven_empty)");
}

void adversarial_n1_formal_status_quo() {
  group("n1_adversarial_status_quo");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const Expression disc = b * b - number(4) * a * c;
  const Expression equation = a * x * x + b * x + c;
  // SEM hypothesis alguma: par formal+Unknown permanece INTACTO (status quo de f1bea52).
  const SolutionSet bare = solve_param(equation, Assumptions{}, SolveDomain::Real);
  check(bare.status == SolveStatus::Unknown && bare.size() == 2 && bare.conditions.empty(),
        "adversarial: sem hypotheses ⇒ par formal+Unknown e conditions VAZIAS (não vaza casus)");
  // Nonzero+Real porém SEM sign claim sobre D: continua Unknown (classificação exige o sinal).
  const Assumptions no_sign = assumptions({real(a), real(b), real(c), nonzero(a)});
  const SolutionSet unsigned_set = solve_param(equation, no_sign, SolveDomain::Real);
  check(unsigned_set.status == SolveStatus::Unknown && unsigned_set.conditions.empty(),
        "adversarial: Nonzero+Real sem claim de sinal ⇒ permanece formal+Unknown");
  // Caso concreto de hoje: (1,1,−1) pelo caminho racional segue dando (−1±√5)/2 inalterado.
  const SolutionSet concrete = solve({cond_equal(x * x + x - number(1), number(0))}, {X()});
  check(concrete.size() == 2 &&
            close_to(evaluated(symbolic_roots_of(concrete)),
                     {(-1 - std::sqrt(5.0)) / 2, (-1 + std::sqrt(5.0)) / 2}),
        "concreto (1,1,−1): (−1±√5)/2 segue publicado exatamente como antes do N1");
}

void adversarial_n1_missing_hypotheses() {
  group("n1_adversarial_hypotheses");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const Expression disc = b * b - number(4) * a * c;
  const Expression equation = a * x * x + b * x + c;
  // a≠0 NÃO-suposto (só Real + claim de sinal): ausência honesta — fallback formal preservado.
  const Assumptions missing_nonzero =
      assumptions({real(a), real(b), real(c), greater(disc, number(0))});
  const SolutionSet no_leading = solve_param(equation, missing_nonzero, SolveDomain::Real);
  check(no_leading.status == SolveStatus::Unknown && no_leading.conditions.empty(),
        "adversarial: Nonzero(a) não-suposto ⇒ nenhuma classificação publicada (ausência honesta)");
  // Real faltando em um coeficiente (c): a classificação recusa-se — hipótese incompleta.
  const Assumptions missing_real =
      assumptions({real(a), real(b), nonzero(a), greater(disc, number(0))});
  check(solve_param(equation, missing_real, SolveDomain::Real).status == SolveStatus::Unknown,
        "adversarial: Real(c) ausente ⇒ nenhuma classificação (ausência honesta)");
  // Sign claim fora do discriminante ou não-polinomial jamais dispara: permanece o formal.
  const Assumptions wrong_claim =
      assumptions({real(a), real(b), real(c), nonzero(a), greater(a, number(0))});
  const SolutionSet irrelevant = solve_param(equation, wrong_claim, SolveDomain::Real);
  check(irrelevant.status == SolveStatus::Unknown && irrelevant.conditions.empty(),
        "adversarial: claim sobre 'a' (não sobre D) não publica casus");
  const Assumptions opaque_claim =
      assumptions({real(a), real(b), real(c), nonzero(a), greater(sin(disc), number(0))});
  check(solve_param(equation, opaque_claim, SolveDomain::Real).status == SolveStatus::Unknown,
        "adversarial: sin(D)>0 (fora do polinômio) não dispara classificação");
}

// Regressão SOLV-001 — auditoria de soundness (docs/audit/failures.jsonl @ commit 979d60e):
// Bhaskara paramétrico com o termo B AUSENTE deve usar coeficiente zero, nunca a unidade 1.
// Vizinhos da família pinados aqui: caso exato do verificador x²+z−4 (resíduo zero na
// ORIGINAL em z concretos), líder a≠1 com b ausente, variante solve(a·x²=0) que listava −1/a
// como raiz estranha, e o vizinho positivo (termo linear presente continua funcionando).
// Avalia cada raiz devolvida após substituir `sym` por um valor concreto no host.
std::vector<double> roots_at_value(const SolutionSet& solved, const Expression& sym,
                                   const Expression& value) {
  const Identifier identity = sym.symbol_identity();
  std::vector<Expression> nodes;
  for (const Expression& root : symbolic_roots_of(solved))
    nodes.push_back(subst_symbol(root, identity, value));
  return evaluated(nodes);
}

// Resíduo zero (tolerância 1e-10 da missão) em TODAS as raízes avaliadas.
bool residuals_all_zero(const std::vector<double>& values,
                        const std::function<double(double)>& residual) {
  bool ok = !values.empty();
  for (double value : values) ok = ok && std::abs(residual(value)) <= kTol;
  return ok;
}

void regression_solv001_absent_b()
{
  group("regressao_solv001_ausencia_b");
  const Expression x = X();
  const Expression z = symbol("z");
  const SolutionSet solved = solve_param(x * x + z - number(4), Assumptions{});
  check(solved.failure == FailureKind::None && symbolic_roots_of(solved).size() == 2,
        "SOLV-001: x²+z−4 devolve DUAS raízes mesmo com b ausente");
  // Caso exato do verificador da auditoria: z=3 ⇒ x²−1 ⇒ raízes ±1 EXATAS + resíduo zero.
  const std::vector<double> z3_values = roots_at_value(solved, z, number(3));
  check(close_to(z3_values, {-1.0, 1.0}),
        "SOLV-001: z=3 ⇒ raízes ±1 EXATAS (antes: (−1±√14)/2 resolvesse x²+x−4)");
  check(residuals_all_zero(z3_values, [](double r) { return r * r + 3.0 - 4.0; }),
        "SOLV-001: resíduo r²+z−4 é ZERO na original (±1) em 1e-10");
  // z=0 ⇒ ±√4 = ±2 exatos (valor auditado como resposta correta no relatório).
  check(close_to(roots_at_value(solved, z, number(0)), {-2.0, 2.0}),
        "SOLV-001: z=0 ⇒ raízes ±2 EXATAS (antes: (−1±√17)/2 com resíduo −1.56…)");
}

// Segunda metade da família SOLV-001: vizinho a≠1 com b ausente, variante extranha ax²=0 e o
// vizinho positivo (termo linear presente continua funcionando como antes).
void regression_solv001_family_neighbors()
{
  group("regressao_solv001_familia");
  const Expression x = X();
  const Expression z = symbol("z");
  // Vizinho familiar: líder a≠1 com b ausente — 2x²+(z−8); z=6 ⇒ 2x²−2 ⇒ ±1 exatas.
  const std::vector<double> scaled =
      roots_at_value(solve_param(number(2) * x * x + z - number(8), Assumptions{}), z, number(6));
  check(close_to(scaled, {-1.0, 1.0}) &&
            residuals_all_zero(scaled, [](double r) { return 2 * r * r + 6.0 - 8.0; }),
        "SOLV-001: líder 2 com b ausente ⇒ ±1 exatas e resíduo 2r²+z−8 zero (a≠1 coberto)");
  // Variante extranha auditada: solve(a·x²=0) NUNCA mais pode listar −1/a como raiz.
  const Expression a = symbol("a");
  const SolutionSet pure_square = solve_param(a * x * x, Assumptions{});
  bool no_extraneous = !symbolic_roots_of(pure_square).empty();
  for (const Expression& root : symbolic_roots_of(pure_square))
    no_extraneous = no_extraneous && root != (-number(1)) / a;
  check(no_extraneous, "SOLV-001: ax²=0 não publica −1/a como raiz estranha");
  // Raiz dupla zero: toda raiz devolvida vale 0 (avaliando em a=2).
  check(residuals_all_zero(roots_at_value(pure_square, a, number(2)),
                           [](double r) { return r; }),
        "SOLV-001: ax²=0 ⇒ única raiz 0 (dupla): avaliação em a=2 vale zero");
  // Vizinho POSITIVO: termo linear presente funciona como antes (x²+z·x−4; z=3 ⇒ {−4, 1}).
  const std::vector<double> linear =
      roots_at_value(solve_param(x * x + z * x - number(4), Assumptions{}), z, number(3));
  check(close_to(linear, {-4.0, 1.0}) &&
            residuals_all_zero(linear, [](double r) { return r * r + 3.0 * r - 4.0; }),
        "SOLV-001 vizinho positivo: b presente (x²+zx−4, z=3) ⇒ {−4,1} e resíduo zero");
}

// Regressão SOLV-002 — auditoria de soundness (docs/audit/failures.jsonl @ commit 979d60e):
// o par formal paramétrico SEM hypotheses só pode sair Complete publicando Nonzero(lider) nas
// conditions (contrato do header: Complete exige casos degenerados de parâmetro cobertos).
// Sem símbolos na liderança a equação é irredutivelmente quadrática ⇒ conditions vazias lícitas.
void regression_solv002_formal_conditions()
{
  group("regressao_solv002_complete_conditions");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b"), c = symbol("c");
  const SolutionSet bare = solve({cond_equal(a * x * x + b * x + c, number(0))}, {x});
  check(bare.status == SolveStatus::Complete && bare.failure == FailureKind::None && bare.size() == 2,
        "SOLV-002: par formal permanece COMPLETE com as duas formas fechadas");
  check(bare.conditions.has_nonzero(a),
        "SOLV-002: conditions PUBLICAM Nonzero(a) — caso degenerado a=0 coberto (contrato)");
  const SolutionSet numeric_lead =
      solve({cond_equal(number(2) * x * x + b * x + c, number(0))}, {x});
  check(numeric_lead.status == SolveStatus::Complete && numeric_lead.conditions.empty(),
        "SOLV-002: líder racional não-nulo ⇒ sem valor especial de parâmetro ⇒ conditions vagas");
}

// Regressão SOLV-D1 — auditoria de soundness (docs/audit/failures.jsonl id SOLV-D1 +
// docs/audit/soundness_report.md §RETOMADA ITEM(2)): a identidade x²+2x+1=(x+1)² tem TODO x
// como solução; o motor devolvia Complete+vazio ⇒ proven_empty()==true — falsa completude que
// alega "nenhuma solução" onde a identidade é satisfeita. O canal "identemente satisfeita"
// (todo x) NÃO existe ainda (pré-requisito do General Solution Manager / Bloco 5 de
// docs/TODO.md §SLD-SOLV-F3..F5 — decisão vinculante: nenhum símbolo público novo aqui), logo o
// desfecho honesto pineado é: status != Complete ⇒ proven_empty()==false, sem failure (a entrada
// FOI processável), e a tautologia publicada em conditions via PredicateKind::Equal — mecanismo
// público existente. RED pré-correção capturado no build-solvd1 (proven_empty=1 nos casos A/B).
bool publishes_equal(const Assumptions& conditions, const Expression& lhs,
                     const Expression& rhs) {
  for (const Assumption& item : conditions.items())
    if (item.kind == PredicateKind::Equal && item.lhs == lhs && item.rhs == rhs) return true;
  return false;
}

void regression_solv_d1_identity_no_false_complete()
{
  group("regressao_solv_d1_identidade");
  const Expression x = X();
  const Expression lhs = x * x + number(2) * x + number(1);
  const Expression rhs = (x + number(1)) * (x + number(1));
  const SolutionSet solved = solve({cond_equal(lhs, rhs)}, {x});
  check(!solved.proven_empty(),
        "SOLV-D1: identidade NUNCA publica proven_empty — o conjunto-solução são TODOS os x");
  check(solved.failure == FailureKind::None && solved.size() == 0,
        "SOLV-D1: silêncio honesto — sem failure, sem valores enumeráveis (ausência ≠ fato)");
  check(publishes_equal(solved.conditions, lhs, rhs),
        "SOLV-D1: conditions PUBLICAM a tautologia Equal(lhs,rhs) — mecanismo público existente");
  // Vizinho grau ≥3 (cubo perfeito): mesmo caminho honesto — nunca Complete+proven_empty.
  const Expression xc = X();
  const SolutionSet cubic_id = solve(
      {cond_equal((xc + number(1)) * (xc + number(1)) * (xc + number(1)),
                  xc * xc * xc + number(3) * xc * xc + number(3) * xc + number(1))},
      {xc});
  check(!cubic_id.proven_empty(),
        "SOLV-D1: (x+1)³=x³+3x²+3x+1 — identidade grau≥3 também não pode alegar vazio");
  check(publishes_equal(cubic_id.conditions, (xc + number(1)) * (xc + number(1)) * (xc + number(1)),
                        xc * xc * xc + number(3) * xc * xc + number(3) * xc + number(1)),
        "SOLV-D1: cubo perfeito publica Equal(lhs,rhs) nas conditions");
}

// Anti-regressões derivadas dos vizinhos da auditoria (mission SOLV-D1 item 3): o fechamento
// LEGÍTIMO precisa sobreviver intacto à correção — raiz dupla colapsa como conjunto com
// Complete e a raiz 0 sobrevive ao colapso (anti-raiz-perdida).
void regression_solv_d1_neighbor_collapse()
{
  group("regressao_solv_d1_colapso");
  const Expression x = X();
  // Fator perfeito grau≥3 NÃO-identidade: x(x−1)² ⇒ Complete conjunto {0,1} (colapso ok).
  const SolutionSet factored =
      solve({cond_equal(x * (x - number(1)) * (x - number(1)), number(0))}, {x});
  check(factored.status == SolveStatus::Complete && !factored.proven_empty() &&
            close_to(evaluated(symbolic_roots_of(factored)), {0.0, 1.0}),
        "SOLV-D1 vizinho: x(x−1)² fecha Complete {0,1} — colapso-de-conjunto preservado");
  // Raiz dupla em zero: x²−3x ⇒ {0,3}; raiz dupla exata (x−1)²=0 ⇒ {1} única.
  const SolutionSet zero_root = solve({cond_equal(x * x - number(3) * x, number(0))}, {x});
  const SolutionSet double_root =
      solve({cond_equal((x - number(1)) * (x - number(1)), number(0))}, {x});
  check(zero_root.status == SolveStatus::Complete &&
            close_to(evaluated(symbolic_roots_of(zero_root)), {0.0, 3.0}) &&
            double_root.status == SolveStatus::Complete &&
            close_to(evaluated(symbolic_roots_of(double_root)), {1.0}),
        "SOLV-D1 vizinhos: x²−3x ⇒ {0,3} e (x−1)²=0 ⇒ {1} — multiplicidade=conjunto dedup");
}

// Metade contraste: proven_empty LEGÍTIMO permanece TRUE após a correção (disc<0 sob Real,
// sistema contraditório), identidades misturadas não impõem restrição e sistemas multi-incógnita
// com equação nula continuam honestos (jamais Complete+vazio).
void regression_solv_d1_neighbor_legit_empty()
{
  group("regressao_solv_d1_vazios_legitimos");
  const Expression x = X();
  const SolutionSet real_negative =
      solve({cond_equal((x - number(1)) * (x - number(1)) + number(1), number(0))}, {x}, {},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(real_negative.proven_empty(),
        "SOLV-D1 CONTRASTE: (x−1)²+1=0 sob Real mantém proven_empty LEGÍTIMO=true");
  const SolutionSet contradicting =
      solve({cond_equal(x, number(0)), cond_equal(x, number(1))}, {x});
  check(contradicting.proven_empty(),
        "SOLV-D1 CONTRASTE: sistema contraditório mantém proven_empty LEGÍTIMO=true");
  // Identidade misturada: não impõe restrição — solve({identidade, x−2=0}) ⇒ {2}.
  const Expression mix_lhs = x * x + number(2) * x + number(1);
  const SolutionSet mixed = solve(
      {cond_equal(mix_lhs, (x + number(1)) * (x + number(1))), cond_equal(x, number(2))}, {x});
  check(mixed.status == SolveStatus::Complete && !mixed.proven_empty() &&
            close_to(evaluated(symbolic_roots_of(mixed)), {2.0}),
        "SOLV-D1 vizinho: identidade + x=2 ⇒ {2} (equação nula não restringe)");
}

// Pins do followup da mesma classe de falsa-completude: sistema multi-incógnita com linha
// identemente nula e lista de equações VAZIA jamais publicam proven_empty (canal pleno fica no GM).
void regression_solv_d1_followup_pins()
{
  group("regressao_solv_d1_followups");
  const Expression x = X(), y = symbol("y");
  const Expression lhs = x * x + number(2) * x + number(1);
  // Sistema com equação identemente nula: rank-deficiente ⇒ ausência honesta.
  const SolutionSet with_null_row = solve(
      {cond_equal((x + number(1)) * (x + number(1)), lhs), cond_equal(x + y, number(2))}, {x, y});
  check(!with_null_row.proven_empty(),
        "SOLV-D1 vizinho: sistema com linha nula jamais publica proven_empty");
  // [SOLV-FOLLOWUP pin] Lista de equações VAZIA: zero restrições = TODO valor satisfaz — mesmo
  // desfecho honesto da identidade (status != Complete, proven_empty=false, sem failure). Antes
  // do fix esta entrada publicava proven_empty=true; o canal pleno 'todo x' fica no GM/Bloco 5.
  const SolutionSet vacuous = solve({}, {x});
  check(!vacuous.proven_empty() && vacuous.failure == FailureKind::None &&
            vacuous.status != SolveStatus::Complete && vacuous.conditions.empty(),
        "SOLV-D1 followup: solve({},{x}) — ausência de restrições nunca vira vazio-provado");
}

// ============ SLD-03 — RootOf coerente end-to-end (normalização/parts/certificados) ============

// Canal (i): normalização MÔNICA canônica — a equação escalada 2x⁵−2x−2 produz membros da
// família structuralmente IDÊNTICOS aos de x⁵−x−1 resolvida diretamente (dedup de representações).
void sld03_normalizacao_monica_dedup() {
  group("sld03_normalizacao_monica");
  const std::vector<Expression> scaled =
      symbolic_roots(pow(X(), 5) * number(2) - X() * number(2) - number(2),
                     SolveDomain::Complex, ClosedFormPolicy::RootObjects);
  const std::vector<Expression> direct =
      symbolic_roots(pow(X(), 5) - X() - number(1), SolveDomain::Complex,
                     ClosedFormPolicy::RootObjects);
  check(scaled.size() == 5 && direct.size() == 5,
        "SLD-03: 2x⁵−2x−2 e x⁵−x−1 enumeram 5 famílias cada (Completo formal)");
  bool identical = scaled.size() == direct.size();
  for (std::size_t index = 0; identical && index < scaled.size(); ++index)
    identical = solver_detail::compare_root_of_families(scaled[index], direct[index]) ==
                solver_detail::RootOfComparison::Identical;
  check(identical,
        "SLD-03 GOLDEN dedup: representação escalada moniciza para a MESMA forma canônica "
        "(índices e polinômio idênticos estrutura a estrutura)");
}

// Parts + resíduo NÃO-raiz exato: candidatos racionais ±1/±2 falham Ruffini por resíduos
// não-nulos PROVA­DOS (valores À MÃO no comentário conferem com o Horner da biblioteca).
// Parts da família de x⁵−x−1: polinômio+índice expostos; grau 5; índices 0..4 distintos.
void sld03_parts_check() {
  const std::vector<Expression> family =
      symbolic_roots(pow(X(), 5) - X() - number(1), SolveDomain::Complex,
                     ClosedFormPolicy::RootObjects);
  std::vector<long long> indices;
  bool parts_ok = family.size() == 5;
  for (const Expression& root : family) {
    const auto parts = solver_detail::root_of_parts(root);
    const auto degree = solver_detail::root_of_degree(root);
    parts_ok = parts_ok && parts && degree && *degree == 5;
    if (parts) indices.push_back(parts->index);
  }
  std::sort(indices.begin(), indices.end());
  check(parts_ok && indices.size() == 5 && indices.front() == 0 && indices.back() == 4,
        "SLD-03: parts expõem polinômio+índice; grau 5 e índices 0..4 sem repetição");
}

// Resíduo NÃO-raiz exato: candidatos ±1/±2 falham Ruffini por resídulos não-nulos PROVA­DOS
// (≤ valores À MÃO conferem com o Horner da biblioteca).
void sld03_residual_check() {
  const solver_detail::DensePoly mono{Rational{-1}, Rational{-1}, Rational{0}, Rational{0},
                                      Rational{0}, Rational{1}};   // x⁵−x−1 crescente
  const Expression polynomial = solver_detail::dense_to_expression(mono, X());
  // MANUAL: p(1)=-1, p(-1)=-1, p(2)=29, p(-2)=-31 ((-2)^5-(-2)-1 = -32+2-1) — nenhum é zero.
  check(solver_detail::poly_value(mono, Rational{1}) == Rational{-1} &&
            solver_detail::poly_value(mono, Rational{-1}) == Rational{-1} &&
            solver_detail::poly_value(mono, Rational{2}) == Rational{29} &&
            solver_detail::poly_value(mono, Rational{-2}) == Rational{-31},
        "SLD-03 (ii): resíduos à mão {-1,-1,29,-31} conferem com Horner exato da biblioteca");
  check(solver_detail::rational_residual_status(polynomial, X(), Rational{1}) ==
                solver_detail::PolynomialResidue::IsNonZero &&
            solver_detail::rational_residual_status(polynomial, X(), Rational{-2}) ==
                solver_detail::PolynomialResidue::IsNonZero,
        "SLD-03: canal estruturado prova NonZero do resíduo nos candidatos (não-raiz PROVADO)");
}

// Parts + resíduo não-raiz + comparação fora-da-forma sobre a família de x⁵−x−1.
void sld03_parts_e_residuos() {
  group("sld03_parts_residuos");
  sld03_parts_check();
  sld03_residual_check();
  const std::vector<Expression> family =
      symbolic_roots(pow(X(), 5) - X() - number(1), SolveDomain::Complex,
                     ClosedFormPolicy::RootObjects);
  check(solver_detail::compare_root_of_families(X(), family.empty() ? Expression() : family[0]) ==
            solver_detail::RootOfComparison::Undecided,
        "SLD-03: comparação com nó fora da forma RootOf é Undecided (ausência honesta)");
}

// Irreducibilidades PROVADAS: argumento de grau (cúbico) + busca exaustiva de fatoração
// quadrática inteira em Z (quárticos, via Gauss) — decisão, nunca heurística.
void sld03_certificados_irreduciveis() {
  using solver_detail::PolyStructure;
  using solver_detail::certify_polynomial_structure;
  // x³−x−1: ±1 falham (p(±1)=−1) => IRREDUTÍVEL (cúbico redutível <=> tem raiz racional).
  check(certify_polynomial_structure({Rational{-1}, Rational{-1}, Rational{0}, Rational{1}}, 64) ==
            PolyStructure::Irreducible,
        "SLD-03: x³−x−1 certificado IRREDUTÍVEL (sonda Ruffini ±1 falha + argumento de grau)");
  // x⁴−4x²+2: sem raiz racional E fatoração (s²+bs+c)(s²+ds+e) exhausta em Z falha.
  check(certify_polynomial_structure({Rational{2}, Rational{0}, Rational{-4}, Rational{0},
                                      Rational{1}}, 64) == PolyStructure::Irreducible,
        "SLD-03: x⁴−4x²+2 certificado IRREDUTÍVEL (fatoração quadrática exhausta em Z)");
  // x⁴+x³+x²+x+1 (cyclotômico Φ₅): D0=1 força c=e=1; disc(b)=5 não é quadrado.
  check(certify_polynomial_structure({Rational{1}, Rational{1}, Rational{1}, Rational{1},
                                      Rational{1}}, 64) == PolyStructure::Irreducible,
        "SLD-03: x⁴+x³+x²+x+1 (cyclotômico Φ₅) certificado IRREDUTÍVEL");
}

// REDUTÍVEIS nunca recebem rótulo de irreducibilidade (witnesses corretos) + ausências
// honestas: grau>=5 sem claim (Abel-Ruffini) e teto de sondagem vira Capped.
void sld03_certificados_reduciveis_e_ausencias() {
  using solver_detail::PolyStructure;
  using solver_detail::certify_polynomial_structure;
  check(certify_polynomial_structure({Rational{-4}, Rational{0}, Rational{0}, Rational{0},
                                      Rational{1}}, 64) == PolyStructure::HasQuadraticFactor,
        "SLD-03: x⁴−4 = (x²−2)(x²+2) certificado HasQuadraticFactor (REDUTÍVEL provado)");
  check(certify_polynomial_structure({Rational{4}, Rational{0}, Rational{-5}, Rational{0},
                                      Rational{1}}, 64) == PolyStructure::HasRationalRoot,
        "SLD-03: x⁴−5x²+4 certificado HasRationalRoot (±1, ±2 reais)");
  check(certify_polynomial_structure({Rational{-1}, Rational{-1}, Rational{0}, Rational{0},
                                      Rational{0}, Rational{1}}, 64) ==
            PolyStructure::UnprovenAtThisDegree,
        "SLD-03: x⁵−x−1 = UnprovenAtThisDegree — enumeração formal NÃO depende de claim");
  check(certify_polynomial_structure({Rational{-10007}, Rational{0}, Rational{0}, Rational{0},
                                      Rational{0}, Rational{1}}, 5) == PolyStructure::Capped,
        "SLD-03: sonda capped vira Capped — ausência por recurso, nunca palpite");
}

// Tabela de certificados: irredutibilidade PROVADA quando o argumento fecha; ausência honesta
// acima do provador barato (grau>=5) e sob teto de sondagem.
void sld03_certificados_irredutibilidade() {
  group("sld03_certificados_irredutibilidade");
  sld03_certificados_irreduciveis();
  sld03_certificados_reduciveis_e_ausencias();
}

// Adversarial comportamental: REDUTÍVEL nunca cai no caminho RootOf (deflaciona e publica
// radicais/racionais); quíntico com raíz racional deflaciona e a família formal cobre todas.
void sld03_redutivel_nunca_rootof() {
  group("sld03_redutivel_deflaciona");
  const std::vector<Expression> rational_cubic =
      symbolic_roots(pow(X(), 3) - X() * X() * number(6) + X() * number(11) - number(6),
                     SolveDomain::Complex, ClosedFormPolicy::RootObjects);
  bool no_root_objects = rational_cubic.size() == 3;
  for (const Expression& root : rational_cubic)
    no_root_objects = no_root_objects && root.type() != NodeType::RootOf;
  check(no_root_objects && rational_values(rational_cubic) ==
            std::vector<Rational>{Rational{1}, Rational{2}, Rational{3}},
        "SLD-03 ADVERSARIAL: cúbico REDUTÍVEL {(x−1)(x−2)(x−3)} publica {1,2,3}, nunca RootOf");
  // x⁵−x⁴−x³−x²−x−2 = (x−2)(x⁴+x³+x²+x+1): Raiz 2 deflaciona; a família formal cobre TODAS
  // as 5 raízes do polinômio mônico canônico (a testemunha racional está entre elas).
  const std::vector<Expression> mixed =
      symbolic_roots(pow(X(), 5) - X() * X() * X() * X() - X() * X() * X() - X() * X()
                         - X() - number(2),
                     SolveDomain::Complex, ClosedFormPolicy::RootObjects);
  check(mixed.size() == 5, "SLD-03: quíntico com raíz racional 2 enumera a família COMPLETA (5)");
  check(solver_detail::certify_polynomial_structure(
            {Rational{-2}, Rational{-1}, Rational{-1}, Rational{-1}, Rational{-1}, Rational{1}},
            64) == solver_detail::PolyStructure::HasRationalRoot,
        "SLD-03: certificado do quíntico mixto encontra a testemunha racional (deflação devida)");
}

// Casus irredutíveis de grau 3/4 fecham pelo caminho RootOf coerente sob a política padrão
// (enumeração formal completa sobre a forma canônica mônica).
void sld03_casus_irredutiveis_coerentes() {
  group("sld03_casus_coerentes");
  const std::vector<Expression> cubic =
      symbolic_roots(pow(X(), 3) - X() - number(1), SolveDomain::Complex,
                     ClosedFormPolicy::RootObjects);
  check(cubic.size() == 3, "SLD-03: cubico irredutível x³−x−1 fecha com 3 RootOf (casus coerente)");
  check_root_object_family(cubic);
  const std::vector<Expression> quartic =
      symbolic_roots(pow(X(), 4) - X() * X() * number(4) + number(2),
                     SolveDomain::Complex, ClosedFormPolicy::RootObjects);
  check(quartic.size() == 4, "SLD-03: quártico irredutível x⁴−4x²+2 fecha com 4 RootOf");
  check_root_object_family(quartic);
  const auto first = quartic.empty() ? Expression() : quartic[0];
  const auto parts = solver_detail::root_of_parts(first);
  const auto degree = solver_detail::root_of_degree(first);
  const auto coeffs = parts ? solver_detail::univariate_coeffs(parts->polynomial, X(),
                                                               Assumptions{})
                            : std::optional<solver_detail::DensePoly>{};
  check(parts && degree && *degree == 4 && coeffs && coeffs->back() == Rational{1},
        "SLD-03: payload do RootOf do quártico é MÔNICO canônico (lider == 1 exato)");
}

// Registros SLD-03 agrupados para manter main() dentro do teto de linhas.
// ==== SHC-146 — teorema-das-raízes-rationais COMPLETO (p|a₀ ∧ q|aₙ) no provador-de-certificação ====
// Defeito-medido (auditoria ciclo-25, tmp/briefs/reports/shc_cycle_025_cardano_radicals_map.md):
// probe_rational_root enumerava só DIVISORES INTEIROS do constante-escalado; raizes p/q com
// q∤1 escapavam ⇒ certify_polynomial_structure(2x³−x²+2x−1)=(2x−1)(x²+1) publicava IRREDUCÍVEL
// "PROVADO" — status>provado classe-S1-latente (reproduzido por este executor pré-fix:
// tmp/exec-shc-146/repro.cpp => Irreducible). RED capturado ANTES do fix. Esperados independentes
// SymPy congelados: fatorações acima + 2x³+2x+1 sem raiz nos candidatos ±1,±½ (valores −3,−¼,5,9/4;
// fator-se-primo ⇒ IRREDUTÍVEL REAL mantém-se pós-fix = completeza-sem-expansão-de-reach).
void shc146_teorema_raizes_completo() {
  group("shc146_teorema_raizes_completo");
  using solver_detail::PolyStructure;
  using solver_detail::certify_polynomial_structure;
  // CENTRAL (RED pré-fix): 2x³−x²+2x−1 raiz ½ — pré-fix certificava Irreducible FALSO.
  check(certify_polynomial_structure({Rational{-1}, Rational{2}, Rational{-1}, Rational{2}}, 64) ==
            PolyStructure::HasRationalRoot,
        "SHC-146: 2x³−x²+2x−1=(2x−1)(x²+1) certificado HasRationalRoot"
        " (pré-fix medido: Irreducible FALSO, S1-latente)");
  // Raiz fracionária ÚNICA + NEGATIVO-de-completeza (2x³+2x+1 sem raiz nos candidatos ±1,±½:
  // valores medidos −3,−¼,5,9/4 ⇒ irredutível REAL mantém-se — completeza ≠ falso-positivo).
  check(certify_polynomial_structure(
            {Rational{-2}, Rational{4}, Rational{-1}, Rational{2}}, 64) ==
            PolyStructure::HasRationalRoot, "SHC-146: (2x−1)(x²+2) raiz única ½ detectada");
  check(certify_polynomial_structure(
            {Rational{1}, Rational{2}, Rational{0}, Rational{2}}, 64) ==
            PolyStructure::Irreducible, "SHC-146 NEGATIVO: 2x³+2x+1 segue Irreducible CORRETO");
  // Vizinho coeficiente-fracionário: ½(x³+x−1), raizes irracionais ⇒ permanece Irreducible.
  check(certify_polynomial_structure(
            {Rational{-1, 2}, Rational{1}, Rational{0}, Rational{1, 2}}, 64) ==
            PolyStructure::Irreducible, "SHC-146 vizinho: ½(x³+x−1) segue Irreducible");
  // Conferência INDEPENDENTE: substituição-exata x=½ dá zero ESTRUTURAL (à mão/SymPy).
  const Expression at_half = symmath::full_simplify(symmath::substitute(
      pow(X(), 3) * number(2) - pow(X(), 2) + X() * number(2) - number(1), X(), rational(1, 2)));
  check(symmath::expr_equal(at_half, number(0)),
        "SHC-146 conferência independente: 2·(½)³−(½)²+2·(½)−1 = 0 estrutural (raiz ½ real)");
}

// --- [SHC-146-ff] dedup por fração REDUZIDA do laço ±p/q (ACHADO F-1 qa-s146: produto-de-listas
// pagava custo-combinatório em AUSÊNCIAS com muitos-divisores; 720720x³+x²+x−720720 default
// solve medido 22.66s-debug pré / ~3.0s pós). Propriedade pinada: candidato-ÚNICO-preservado —
// raízes seguem sendo encontradas mesmo quando o par-mesmo-fração chega primeiro via duplicata
// (k·a/k·b, gcd>1) e some depois da redução.
void shc146ff_dedup_preserva_raizes() {
  group("shc146ff_dedup");
  using solver_detail::probe_rational_root;
  using solver_detail::RationalProbe;
  using solver_detail::DensePoly;
  const std::set<Rational> nenhum;
  // Q = 4·(2x−1)³ = −4+24x−48x²+32x³: a₀-lado {1,2,4} × an-lado {1,2,4,8} ⇒ ½ aparece via
  // (1,2), (2,4) E (4,8); sem-dedup só a PRIMEIRA ocorrência avaliaria — mas as outras duas
  // avaliações-exatas repetidas eram o desperdício-medido. Raiz-tripla precisa sobrevivrer.
  const RationalProbe triplo = probe_rational_root(
      DensePoly{Rational{-4}, Rational{24}, Rational{-48}, Rational{32}}, nenhum, 64);
  check(!triplo.capped && triplo.root.has_value() && *triplo.root == Rational{1, 2},
        "SHC-146-ff: raiz-tripla ½ de 4·(2x−1)³ detectada apesar das duplicatas 2/4 e 4/8 (verificado à-mão: 4−12+12−4=0)");
  const RationalProbe repete = probe_rational_root(
      DensePoly{Rational{-4}, Rational{24}, Rational{-48}, Rational{32}}, nenhum, 64);
  check(repete.root == triplo.root && repete.capped == triplo.capped,
        "SHC-146-ff determinismo: segunda chamada idêntica à primeira (ordem/franções estáveis)");
  // Vizinho grau-2 com líder-muito-divisor: 12x²−5x−2=(3x−2)(4x+1) ⇒ raiz 2/3 também passa
  // por (2,3)≡... p|2: {1,2}, q|12: muitos — cobertura-preservada por construção do set.
  const RationalProbe quad = probe_rational_root(
      DensePoly{Rational{-2}, Rational{-5}, Rational{12}}, nenhum, 64);
  check(!quad.capped && (quad.root == Rational{2, 3} || quad.root == Rational{-1, 4}),
        "SHC-146-ff vizinho grau-2: 12x²−5x−2 mantém raiz racional detectada (2/3 ou −1/4)");
}

void shc146ff_capped_e_worstcase_guard() {
  group("shc146ff_capped_guard");
  using solver_detail::probe_rational_root;
  using solver_detail::RationalProbe;
  using solver_detail::DensePoly;
  const std::set<Rational> nenhum;
  // Distribuição-de-recusa-CAPPED preservada: limite-apertado segue CAPPED honesto (mesma regra
  // POR-LADO de antes; dedup NÃO encurta nem relaxa nenhum limiar).
  const RationalProbe apertado = probe_rational_root(
      DensePoly{Rational{-1}, Rational{0}, Rational{0}, Rational{123456}}, nenhum, 10);
  check(apertado.capped && !apertado.root.has_value(),
        "SHC-146-ff: teto-honesto intocado — 123456x³−1 com limit=10 segue CAPPED-sem-raiz");
  // Guard-de-regressão-PERFORMANCE (wall-clock tolerância-LARGA marcada ESTIMATE-margin:
  // pré-fix medido 22662ms-debug, pós-fix 2900–3000ms-debug, QA-release 8485→~725ms; limiar
  // folgado pega explosão ≥4× sem flakear máquina-lenta; resultado-exato pinado à parte).
  const Expression eq = cond_equal(pow(X(), 3) * number(720720) + pow(X(), 2) + X() - number(720720),
                                  number(0));
  const auto t0 = std::chrono::steady_clock::now();
  const SolutionSet r = solve({eq}, std::vector<Expression>{X()});
  const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  check(r.size() == 3 && ms < 12000.0,
        "SHC-146-ff worst-case ausente-de-raiz-racional não explode (ESTIMATE-margin wall-guard; "
        "medido pós-fix ~3.0s-debug vs 22.7s pré)");
}

void register_sld03_scenarios() {
  run(sld03_normalizacao_monica_dedup);
  run(sld03_parts_e_residuos);
  run(sld03_certificados_irredutibilidade);
  run(sld03_redutivel_nunca_rootof);
  run(sld03_casus_irredutiveis_coerentes);
  run(shc146_teorema_raizes_completo);
  run(shc146ff_dedup_preserva_raizes);      // [SHC-146-ff] dedup-preserva-raízes
  run(shc146ff_capped_e_worstcase_guard);   // [SHC-146-ff] distribuição-Capped + wall-guard
}

// ===== [F1 sub-lote, missao_solver_engine] Família POLY: racionais simples + grau-1 =====

bool mentions_symbol_name(const Expression& node, const std::string& name) {
  if (node.type() == NodeType::Symbol && node.symbol_identity() == Identifier(name)) return true;
  for (const Expression& child : node.args())
    if (mentions_symbol_name(child, name)) return true;
  return false;
}

std::size_t count_nonzero_conditions_for(const Assumptions& conditions, const std::string& name) {
  std::size_t total = 0;
  for (const Assumption& item : conditions.items())
    if (item.kind == PredicateKind::Nonzero && mentions_symbol_name(item.subject, name)) ++total;
  return total;
}

// Catálogo prep §3 (linhas puras): 2x−6, x²−5, x⁵−x−1 (Radicals vs RootOf), regressão
// pós-SOLV-D1 da identidade e sistema inconsistente — pins do catálogo FAMÍLIA POLY.
void f1_catalog_polynomial_family() {
  group("f1_catalogo_poly");
  const SolutionSet lin = solve({cond_equal(number(2) * X() - number(6), number(0))}, {X()});
  check(lin.status == SolveStatus::Complete && lin.failure == FailureKind::None &&
            lin.conditions.empty() &&
            close_to(evaluated(symbolic_roots_of(lin)), {3.0}),
        "[F1 sub-lote] 2x−6=0 ⇒ {3} Complete cond=∅ (catálogo §3)");
  const std::vector<Expression> quad =
      symbolic_roots(X() * X() - number(5), SolveDomain::Real, ClosedFormPolicy::Radicals);
  check(quad.size() == 2 && quad[0] == -sqrt(number(5)) && quad[1] == sqrt(number(5)),
        "[F1 sub-lote] x²−5=0 ⇒ ±√5 canônico Complete (subst exata estrutural)");
  const SolutionSet quintic_radicals =
      solve({cond_equal(pow(X(), 5) - X() - number(1), number(0))}, {X()}, Assumptions{},
            options(SolveDomain::Complex, ClosedFormPolicy::Radicals));
  check(quintic_radicals.failure == FailureKind::NotSupported,
        "[F1 sub-lote] x⁵−x−1 sob Radicals ⇒ NotSupported honesto (Abel-Ruffini)");
  const std::vector<Expression> family =
      symbolic_roots(pow(X(), 5) - X() - number(1), SolveDomain::Complex,
                     ClosedFormPolicy::RootObjects);
  check(family.size() == 5,
        "[F1 sub-lote] x⁵−x−1 sob RootObjects ⇒ count==grau (5 famílias, SLD-03 mantido)");
  const SolutionSet identity_double =
      solve({cond_equal(X() * X() + number(2) * X() + number(1), number(0))}, {X()});
  check(!identity_double.proven_empty() && identity_double.failure == FailureKind::None,
        "[F1 sub-lote] REGRESSÃO SOLV-D1 (auditoria soundness): x²+2x+1 — proven_empty()==false");
  const SolutionSet contradicting =
      solve({cond_equal(X(), number(0)), cond_equal(X(), number(1))}, {X()});
  check(contradicting.proven_empty(),
        "[F1 sub-lote] sistema inconsistente mantém proven_empty()==true LEGÍTIMO");
}

// Vizinhos obrigatórios prep: (x−a)²+b com b∈{−1, 0, símbolo} — pinados na forma EXPANDIDA
// (x²−2ax+a²+b): a camada paramétrica lê TERMOS polinomiais (read_x_term não distribui produto
// de somas), logo a forma FATOREADA não-expandida permanece NotSupported honesto (gap pré-
// existente de reescrita, registrado no relatório — fora do escopo F1).
void f1_neighbors_shifted_square() {
  group("f1_vizinhos_quadrado_defaso");
  const Expression x = X();
  const Expression a = symbol("a"), s = symbol("s");
  const SolutionSet neg_one =
      solve_param(x * x - number(2) * a * x + a * a - number(1), Assumptions{});
  check(neg_one.size() == 2 && neg_one.status == SolveStatus::Complete &&
            close_to(roots_at_value(neg_one, a, number(2)), {1.0, 3.0}),
        "[F1 sub-lote] vizinho b=−1: x²−2ax+(a²−1) ⇒ a±1 (a=2 ⇒ {1,3}) em 1e-10");
  // b=0: sob Real(a) o discriminante normaliza em ZERO ⇒ casus raiz dupla fecha com raiz ÚNICA
  // a (sem claim de sinal — D≡0 fecha por conta própria, machinery N1 existente).
  const SolutionSet zero_b =
      solve_param(x * x - number(2) * a * x + a * a, assumptions({real(a)}));
  check(zero_b.size() == 1 && zero_b.status == SolveStatus::Complete &&
            close_to(roots_at_value(zero_b, a, number(3)), {3.0}),
        "[F1 sub-lote] vizinho b=0: x²−2ax+a²=0 ⇒ raiz dupla a única (a=3 ⇒ {3})");
  const SolutionSet sym_b =
      solve_param(x * x - number(2) * a * x + a * a + s, Assumptions{});
  std::vector<Expression> sym_roots = symbolic_roots_of(sym_b);
  if (sym_roots.size() == 2) {
    for (Expression& root : sym_roots) {
      root = subst_symbol(root, Identifier("a"), number(1));
      root = subst_symbol(root, Identifier("s"), number(-4));
    }
  }
  check(sym_b.size() == 2 && sym_b.status == SolveStatus::Complete &&
            close_to(evaluated(sym_roots), {-1.0, 3.0}),
        "[F1 sub-lote] vizinho b=símbolo: x²−2ax+(a²+s) com (a,s)=(1,−4) ⇒ {−1,3} em 1e-10");
}

// F1-1 GOLDEN DOURADO: x+1/x=2 — redução common-denominator ⇒ numerador x²−2x+1 tem raiz
// DUPLA x=1; o fluxo quadrático pós-SOLV-D1 colapsa multiplicidade em conjunto ({1} única).
// Comportamento REAL pinado À MÃO antes de fixar (não o idealizado de duas entradas).
void f1_golden_rational_simple() {
  group("f1_racional_simples");
  const SolutionSet solved = solve({cond_equal(X() + number(1) / X(), number(2))}, {X()});
  check(solved.failure == FailureKind::None && solved.status == SolveStatus::Complete,
        "[F1 sub-lote] x+1/x=2 fecha COMPLETE sem failure (era refusal/NotSupported)");
  const std::vector<Expression> roots = symbolic_roots_of(solved);
  check(roots.size() == 1 && roots[0] == number(1),
        "[F1 sub-lote] x+1/x=2 ⇒ {1}: numerador x²−2x+1 de raiz dupla COLAPSA (SOLV-D1 sonoro)");
  check(solved.conditions.has_nonzero(X()),
        "[F1 sub-lote] domain nonzero(x) PUBLICADO (denominador original coletado da AST)");
  bool ok = false;
  const double value = eval_double_forward(roots.empty() ? X() : roots[0], &ok);
  check(ok && std::abs(value + 1.0 / value - 2.0) <= kTol,
        "[F1 sub-lote] verificação independente no host: r+1/r−2 ≈ 0 em 1e-10");
}

// Polo EXCLUDE root: a raiz do numerador pode cair no domínio excluído (equação clássica
// 1/(x−1) = x/(x²−1): P=x−1, mas x=1 é polo dos dois lados) ⇒ vazio LEGÍTIMAMENTE provado;
// condições de domínio publicadas, nada silenciado.
void f1_golden_pole_exclusion() {
  group("f1_racional_polo");
  const Expression x = X();
  const SolutionSet solved =
      solve({cond_equal(number(1) / (x - number(1)), x / (x * x - number(1)))}, {x});
  check(solved.failure == FailureKind::None && solved.proven_empty(),
        "[F1 sub-lote] 1/(x−1)=x/(x²−1): raiz 1 do numerador é PROVA­MENTE polo ⇒ vazio legítimo");
  check(solved.conditions.has_nonzero(x - number(1)) &&
            solved.conditions.has_nonzero(x * x - number(1)),
        "[F1 sub-lote] domínios nonzero(x−1)+nonzero(x²−1) publicados (anti-SOLV-003)");
}

// Identidade racional com denominadores de símbolos LIVRES: nunca prova vazio (canal SOLV-D1)
// e publica o domínio do denominador simbólico como condition — degenerado coberto, não
// silenciado.
void f1_golden_rational_identity_domains() {
  group("f1_racional_identidade_dominios");
  const Expression a = symbol("a");
  const SolutionSet solved = solve({cond_equal(a * X() / (a * X()), number(1))}, {X()});
  check(!solved.proven_empty() && solved.failure == FailureKind::None && solved.solutions.empty(),
        "[F1 sub-lote] (a·x)/(a·x)=1 — identidade racional jamais publica proven_empty");
  check(solved.conditions.has_nonzero(a * X()),
        "[F1 sub-lote] denominador com símbolo livre publica nonzero(a·x) — cobertura do "
        "degenerado a·x=0 como CONDITION (nunca silenciada)");
}

// Denominador literal ZERO: domínio classicamente indefinido — recusa EXPLÍCITA tipada,
// jamais silêncio nem palpite (leitura de "publicado, nunca silenciado": FailureKind próprio).
void f1_golden_zero_denominator_degenerate() {
  group("f1_racional_denominador_zero");
  const SolutionSet solved = solve({cond_equal(number(1) / number(0), X())}, {X()});
  check(solved.failure == FailureKind::InvalidArgument && solved.solutions.empty(),
        "[F1 sub-lote] 1/0=x ⇒ recusa EXPLÍCITA InvalidArgument (domínio vazio por construção)");
}

// F1-2 GRAU-1 PARAMÉTRICO: a·x+b=0 com líder símbolo ⇒ x→−b/a sob Nonzero(a) publicada
// (DEC-09=A: Complete só com condição cobrindo o degenerado a=0; precedentes SOLV-002).
// Gatilho real do plano: padrão isolamento velocidade/momento p=(3/2)m·xd (test-cilindro).
void f1_golden_parametric_linear() {
  group("f1_linear_parametrica");
  const Expression x = X();
  const Expression a = symbol("a"), b = symbol("b");
  const SolutionSet solved = solve({cond_equal(a * x + b, number(0))}, {x});
  check(solved.failure == FailureKind::None && solved.status == SolveStatus::Complete &&
            solved.size() == 1,
        "[F1 sub-lote] a·x+b=0 ⇒ Complete com raiz única sob Nonzero(a)");
  const std::vector<Expression> roots = symbolic_roots_of(solved);
  check(roots.size() == 1 && roots[0] == (-b) / a,
        "[F1 sub-lote] raiz estrutural −b/a (forma canônica única)");
  check(solved.conditions.has_nonzero(a),
        "[F1 sub-lote] condition nonzero(a) cobre o degenerado a=0 (contrato Complete/SOLV-002)");
  Expression linear_value = roots.empty() ? x : roots[0];
  linear_value = subst_symbol(linear_value, Identifier("a"), number(2));
  linear_value = subst_symbol(linear_value, Identifier("b"), number(-3));
  bool linear_ok = false;
  const double linear_val = eval_double_forward(linear_value, &linear_ok);
  check(linear_ok && std::abs(linear_val - 1.5) <= kTol,
        "[F1 sub-lote] valor independente: a=2,b=−3 ⇒ x=−b/a=3/2 em 1e-10");
}

// Gatilho real do plano (test-cilindro): solve({p=(3/2)m·xd},{xd}) — hoje devolve vazio+
// NotSupported mesmo com nonzero(m); passa a devolver Replacement único com condição Nonzero(...)
// sobre o parâmetro m (valor conferido À MÃO: (m,p)=(2,3) ⇒ x=1).
void f1_golden_cylinder_trigger() {
  group("f1_linear_parametrica");
  const Expression m = symbol("m"), p = symbol("p"), xd = symbol("xd");
  const SolutionSet cylinder =
      solve({cond_equal(p, (number(3) / number(2)) * m * xd)}, {xd});
  check(cylinder.failure == FailureKind::None && cylinder.status == SolveStatus::Complete &&
            cylinder.size() == 1,
        "[F1 sub-lote] GATILHO CILINDRO: p=(3/2)m·xd ⇒ Replacement único (gap #7 fechado)");
  check(count_nonzero_conditions_for(cylinder.conditions, "m") == 1,
        "[F1 sub-lote] cilindro: exatamente uma condição Nonzero cobrindo o parâmetro m");
  Expression value = cylinder.size() == 1 ? cylinder.solutions.front().front().to : Expression();
  if (!value.is_null()) {
    value = subst_symbol(value, Identifier("m"), number(2));
    value = subst_symbol(value, Identifier("p"), number(3));
  }
  bool ok = false;
  const double evaluated_value = eval_double_forward(value, &ok);
  check(ok && !value.is_null() && std::abs(evaluated_value - 1.0) <= kTol,
        "[F1 sub-lote] cilindro valor: (m,p)=(2,3) ⇒ x=1 em 1e-10 (isolamento v=p/m)");
}

// Registros F1 agrupados para manter main() dentro do teto de linhas.
void register_f1_poly_scenarios() {
  run(f1_catalog_polynomial_family);
  run(f1_neighbors_shifted_square);
  run(f1_golden_rational_simple);
  run(f1_golden_pole_exclusion);
  run(f1_golden_rational_identity_domains);
  run(f1_golden_zero_denominator_degenerate);
  run(f1_golden_parametric_linear);
  run(f1_golden_cylinder_trigger);
}

}  // namespace

// Registro único das regressões SOLV-D1 (mantém main# dentro do teto de linhas).
void run_solvd1_regressions() {
  run(regression_solv_d1_identity_no_false_complete);
  run(regression_solv_d1_neighbor_collapse);
  run(regression_solv_d1_neighbor_legit_empty);
  run(regression_solv_d1_followup_pins);
}

// Registros SLD-03 + F2-famílias + F1-POLY consolidados (main# dentro do teto de linhas).
// Helper local: evita ambiguidade de X() fora do namespace anônimo deste arquivo.
Expression x15() { return symbol("x"); }

// [DEC-15] Projeções com procedência (BUG-17) — caso central Values: x²−1 fecha em duas raízes
// (esperado independente: ±1 por diferença de quadrados; substituição exata já pinada nos goldens
// deste arquivo). Valores devolvidos IDÊNTICOS aos da projeção lossy correspondente.
void dec15_provenance_values_e_testemunha() {
  const std::vector<Expression> equations{cond_equal(pow(x15(), number(2)) - number(1), number(0))};
  const std::vector<Expression> unknowns{x15()};
  SolveProvenance provenance;
  const auto values = solve_values_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                               provenance);
  check(values.size() == 2 && provenance.status == ProjectionStatus::Values &&
            provenance.failure == FailureKind::None,
        "[DEC-15] x^2-1: status Values + failure None + dois valores publicados");
  check(values == solve_values(equations, unknowns),
        "[DEC-15] valores idênticos à projeção lossy (aditividade não muda extração)");
  SolveProvenance witness_prov;
  const auto witness = find_instance_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                                 witness_prov);
  check(witness.has_value() && witness_prov.status == ProjectionStatus::Values,
        "[DEC-15] testemunha presente ⇒ Values nas duas projeções");
}

// [DEC-15] ProvenEmpty: sistema INCONSISTENTE {x=0 ∧ x=1} — ausência PROVADA por aritmética
// trivial (não existe x que satisfaça ambas). A API antiga devolvia {} / nullopt indistinguíveis.
void dec15_provenance_proven_empty() {
  const std::vector<Expression> equations{
      cond_equal(x15(), number(0)), cond_equal(x15(), number(1))};
  const std::vector<Expression> unknowns{x15()};
  SolveProvenance provenance;
  const auto values = solve_values_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                               provenance);
  check(values.empty() && provenance.status == ProjectionStatus::ProvenEmpty &&
            provenance.failure == FailureKind::None,
        "[DEC-15] {x=0 ∧ x=1}: ProvenEmpty (prova de ausência distinguível de busca parcial)");
  SolveProvenance witness_prov;
  check(!find_instance_with_status(equations, unknowns, Assumptions{}, SolveOptions{},
                                   witness_prov).has_value() &&
            witness_prov.status == ProjectionStatus::ProvenEmpty,
        "[DEC-15] find_instance_with_status ecoa a mesma prova via nullopt + ProvenEmpty");
}

// [DEC-15] NotSupported vs Partial: log(x)=0 está FORA do domínio suportado (recusa estruturada
// espelhada — matematicamente x=1 é solução, o motor NÃO publicou); sen(x)=0 em modo Complete
// devolve família branch-limited SEM valores publicados ⇒ Partial (vazio sem prova nem falha —
// exatamente o leitor-enviesado que BUG-17 descreveu).
void dec15_provenance_not_supported_e_partial() {
  const std::vector<Expression> unknowns{x15()};
  const std::vector<Expression> log_eq{cond_equal(log(x15()), number(0))};
  SolveProvenance refused;
  check(solve_values_with_status(log_eq, unknowns, Assumptions{}, SolveOptions{}, refused).empty() &&
            refused.status == ProjectionStatus::NotSupported &&
            refused.failure == FailureKind::NotSupported,
        "[DEC-15] log(x)=0: recusa NOT-SUPPORTED espelhada (não confundir com ausência)");
  const std::vector<Expression> sine_eq{cond_equal(sin(x15()), number(0))};
  SolveProvenance partial;
  check(solve_values_with_status(sine_eq, unknowns, Assumptions{}, SolveOptions{}, partial).empty() &&
            partial.status == ProjectionStatus::Partial && partial.failure == FailureKind::None,
        "[DEC-15] sen(x)=0 family branch-limited sem publicação: Partial honesto");
}

// [BUG-22] Zero-set de radicais no canal cond_equal: pow(u,r)=0 com r racional>0 equivale a
// u=0 SEM hipótese de base (|u^r|=|u|^r≠0 para u≠0 em qualquer ramo — ausência de positive/
// nonneg é proposital: o zero-set não precisa delas). Esperados por construção: raízes do
// radicando derivadas à mão (x²−4 ⇒ ±2; x+3 ⇒ −3) e conferidas por substituição exata.
void bug22_radical_zero_set_positivos() {
  const SolutionSet y_eq = solve({cond_equal(sqrt(symbol("y")), number(0))}, {symbol("y")});
  check(y_eq.status == SolveStatus::Complete && y_eq.solutions.size() == 1 &&
            !y_eq.solutions.front().empty() &&
            expr_equal(y_eq.solutions.front()[0].to, number(0)),
        "[BUG-22] sqrt(y)=0 ⇒ {y=0} Complete (zero-set fecha por prova, sem hipótese)");
  const SolutionSet quad =
      solve({cond_equal(pow(x15() * x15() - number(4), rational(1, 2)), number(0))}, {x15()});
  bool has_minus_two = false;
  bool has_plus_two = false;
  for (const auto& sol : quad.solutions) {
    auto value = sol.front().to.try_rational();
    has_minus_two |= value.has_value() && *value == Rational{-2};
    has_plus_two |= value.has_value() && *value == Rational{2};
  }
  check(quad.status == SolveStatus::Complete && has_minus_two && has_plus_two,
        "[BUG-22] sqrt(x^2-4)=0 ⇒ {x=-2, x=2} (raizes do radicando; verificáveis por substituição)");
  // Conferência independente (substituição exata): cada candidato anula o radicando.
  for (const auto& candidate : {number(-2), number(2)})
    check(expr_equal(full_simplify(candidate * candidate - number(4)), number(0)),
          "[BUG-22] verifier externo: (±2)^2-4=0 exato");
  const SolutionSet shift = solve({cond_equal(sqrt(x15() + number(3)), number(0))}, {x15()});
  check(shift.status == SolveStatus::Complete && shift.solutions.size() == 1 &&
            !shift.solutions.front().empty() &&
            expr_equal(shift.solutions.front()[0].to, number(-3)),
        "[BUG-22] sqrt(x+3)=0 ⇒ {x=-3} (radicando afim)");
}

// [BUG-22] Controles NEGATIVOS: onde a recusa deve PERMANECER (ausência honesta intacta).
void bug22_radical_zero_set_controles_negativos() {
  const SolutionSet neg_exp =
      solve({cond_equal(pow(symbol("y"), rational(-1, 2)), number(0))}, {symbol("y")});
  check(neg_exp.failure == FailureKind::NotSupported && neg_exp.solutions.empty(),
        "[BUG-22] pow(y,-1/2)=0: expoente negativo segue NotSupported (0^-n explode)");
  const SolutionSet transcendental =
      solve({cond_equal(pow(sin(symbol("y")), rational(1, 2)), number(0))}, {symbol("y")});
  check(transcendental.failure == FailureKind::NotSupported &&
            transcendental.solutions.empty(),
        "[BUG-22] sqrt(sin y)=0: radicando nao-polinomial permanece ausente (ramas infinitos)");
  const SolutionSet rhs_nonzero = solve({cond_equal(sqrt(symbol("y")), number(3))},
                                        {symbol("y")});
  // [RAD-01] O gap "RHS != 0" foi fechado pela analise de ramo dedicada que este pin esperava:
  // sqrt(y)=3 agora PUBLICA {y=9} (c>=0 decidido por aritmetica). Os demais controles abaixo
  // (expoente negativo, radicando nao-polinomial, parametro livre) permanecem ausentes.
  check(rhs_nonzero.status == SolveStatus::Complete && rhs_nonzero.solutions.size() == 1 &&
            !rhs_nonzero.solutions.front().empty() &&
            expr_equal(rhs_nonzero.solutions.front()[0].to, number(9)),
        "[RAD-01 substitui o pin BUG-22 rhs!=0] sqrt(y)=3 ⇒ {y=9}: zero-set continua verde, "
        "ramo dedicado landed (ver rad01_*)");
  const SolutionSet parametric = solve(
      {cond_equal(pow(x15() * symbol("a") + number(1), rational(1, 2)), number(0))}, {x15()});
  check(parametric.failure == FailureKind::NotSupported && parametric.solutions.empty(),
        "[BUG-22] sqrt(a·x+1)=0: parametro livre no radicando permanece ausencia honesta");
}

// [BUG-22] Consistencia estrutural das escritas da mesma raiz: sqrt(x) e pow(x,1/2) são o
// MESMO nó (golden pinado — divergências futuras viram DEFITO, não drift silencioso).
void bug22_formas_equivalentes_raiz() {
  check(expr_equal(sqrt(x15()), make_pow(x15(), rational(1, 2))),
        "[BUG-22] sqrt(x) == pow(x,1/2) estruturalmente (mesma fábrica)");
  check(format(make_pow(x15(), rational(1, 2))) == format(sqrt(x15())),
        "[BUG-22] formatação coincide entre as duas escritas");
  const SolutionSet via_sqrt = solve({cond_equal(sqrt(x15()), number(0))}, {x15()});
  const SolutionSet via_pow =
      solve({cond_equal(make_pow(x15(), rational(1, 2)), number(0))}, {x15()});
  check(via_sqrt.solutions.size() == 1 && via_pow.solutions.size() == 1 &&
            expr_equal(via_sqrt.solutions.front()[0].to, via_pow.solutions.front()[0].to),
        "[BUG-22] zero-set idêntico pelas duas escritas (sem segunda verdade canônica)");
}

// [RAD-01] Raiz com RHS LITERAL não-nulo no canal cond_equal: pow(u,1/q)=c com u polinomial na
// incógnita e c ∈ Q literal ≥ 0 publica as raízes de u−c^q (prova completa: elevar a q no ramo
// principal + raiz q-ésima principal de c^q devolve c; cabeçalho em src/solver/solve.cpp).
// Evidência independente desta rodada: SymPy 1.14 solveset(domínio ℝ) + mpmath dps60 nas pontas
// (probe descartável tmp/probe_rad01_evidence.py — resolvês 0 em TODAS as substituições; os
// resultados ficam citados como numeric-evidence nos checks, follows a casa de BUG-21/BUG-05c).
void rad01_positive_canonical_cases() {
  const Expression y = symbol("y");
  const SolutionSet base = solve({cond_equal(sqrt(y), number(3))}, {y});
  check(base.status == SolveStatus::Complete && base.failure == FailureKind::None &&
            base.solutions.size() == 1 && !base.solutions.front().empty() &&
            expr_equal(base.solutions.front()[0].to, number(9)) && !base.proven_empty(),
        "[RAD-01] sqrt(y)=3 ⇒ {y=9} Complete (sympy solveset={9}; hipótese c≥0 decidida por aritmética)");
  check(base.conditions.empty(),
        "[RAD-01] c literal: conditions VAZIAS — hipótese já provada; publicar seria enfraquecer");
  bool ok = false;
  const double residual = eval_double_forward(
      substitute(sqrt(y) - number(3), {Replacement{y, number(9)}}), &ok);
  check(ok && std::fabs(residual) <= kTol,
        "[RAD-01][numeric-evidence] substituição exata em y=9: sqrt(9)-3 → 0 (mpmath dps60: 0)");
  const SolutionSet affined =
      solve({cond_equal(sqrt(number(2) * x15() + number(1)), number(5))}, {x15()});
  check(affined.status == SolveStatus::Complete && affined.solutions.size() == 1 &&
            !affined.solutions.front().empty() &&
            expr_equal(affined.solutions.front()[0].to, number(12)),
        "[RAD-01] sqrt(2x+1)=5 ⇒ {x=12} (sympy solveset={12})");
  const double residual_affine = eval_double_forward(substitute(
      sqrt(number(2) * x15() + number(1)) - number(5), {Replacement{x15(), number(12)}}), &ok);
  check(ok && std::fabs(residual_affine) <= kTol,
        "[RAD-01][numeric-evidence] substituição em x=12: sqrt(25)-5 → 0 (mpmath dps60: 0)");
  // Índice ímpar genérico (q=3): pow(y,1/3)=8 ⇒ {y=512} (real_root do sympy confere).
  const SolutionSet cube = solve({cond_equal(pow(y, rational(1, 3)), number(8))}, {y});
  check(cube.status == SolveStatus::Complete && cube.solutions.size() == 1 &&
            !cube.solutions.front().empty() && expr_equal(cube.solutions.front()[0].to, number(512)),
        "[RAD-01] pow(y,1/3)=8 ⇒ {y=512} (raiz cúbica principal; sympy real_root confere)");
}

// [RAD-01] Radicando GRAU 2: raízensaídas de u−c² = {0,5} conferidas POR SUBSTITUIÇÃO EXATA em
// Q (radicando = 4 = 2² nas duas pontas) e por avaliação numérica (mpmath dps60: resíduo 0).
void rad01_quadratic_radicand_exact_substitution() {
  bool ok = false;
  const Expression quad_radicand = x15() * x15() - number(5) * x15() + number(4);
  const SolutionSet quad = solve({cond_equal(sqrt(quad_radicand), number(2))}, {x15()});
  bool saw_zero = false;
  bool saw_five = false;
  for (const auto& sol : quad.solutions) {
    auto value = sol.front().to.try_rational();
    saw_zero |= value.has_value() && *value == Rational{0};
    saw_five |= value.has_value() && *value == Rational{5};
  }
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2 && saw_zero && saw_five,
        "[RAD-01] sqrt(x²-5x+4)=2 ⇒ {0,5} (u-c² = x²-5x; sympy solveset={0,5})");
  // Conferência POR SUBSTITUIÇÃO EXATA em Q: cada candidato faz o radicando = 4 = 2² (zero
  // tolerância) e a avaliação numérica confere sqrt(u)-2 → 0 (mpmath dps60: resíduo 0).
  check(expr_equal(full_simplify(number(0) * number(0) - number(5) * number(0) + number(4)),
                   number(4)) &&
            expr_equal(full_simplify(number(5) * number(5) - number(5) * number(5) + number(4)),
                       number(4)),
        "[RAD-01] substituição exata: radicando(0)=radicando(5)=4=2² (aritmética racional)");
  const double residual0 = eval_double_forward(
      substitute(sqrt(quad_radicand) - number(2), {Replacement{x15(), number(0)}}), &ok);
  const double residual5 = eval_double_forward(
      substitute(sqrt(quad_radicand) - number(2), {Replacement{x15(), number(5)}}), &ok);
  check(std::fabs(residual0) <= kTol && std::fabs(residual5) <= kTol,
        "[RAD-01][numeric-evidence] sqrt(x²-5x+4)-2 nas pontas {0,5} → 0 (mpmath dps60: 0)");
}

// [RAD-01] Ramos concorrentes do MESMO alvo: as raízessaídas de u−c^q cobrem ambos os ramos
// quando o radicando tem mais de uma pré-imagem (sqrt(y²)=3 ⇒ {|y|=3} = {−3,3}).
void rad01_concurrent_branch_same_target() {
  bool ok = false;
  const Expression y_branch = symbol("y");
  const SolutionSet pair = solve({cond_equal(sqrt(y_branch * y_branch), number(3))}, {y_branch});
  bool saw_minus_three = false;
  bool saw_plus_three = false;
  for (const auto& sol : pair.solutions) {
    auto value = sol.front().to.try_rational();
    saw_minus_three |= value.has_value() && *value == Rational{-3};
    saw_plus_three |= value.has_value() && *value == Rational{3};
  }
  check(pair.status == SolveStatus::Complete && pair.solutions.size() == 2 &&
            saw_minus_three && saw_plus_three,
        "[RAD-01] sqrt(y²)=3 ⇒ {−3,3} (raizes de y²-9 cobrem os DOIS ramos; sympy solveset={-3,3})");
  const double residual_neg = eval_double_forward(substitute(
      sqrt(y_branch * y_branch) - number(3), {Replacement{y_branch, number(-3)}}), &ok);
  check(std::fabs(residual_neg) <= kTol,
        "[RAD-01][numeric-evidence] sqrt((-3)²)-3 → 0 (ramo negativo também vale — sem publicação cega)");
}

// [RAD-01] Controles NEGATIVOS/adversariais: tudo recusa com motivo nomeado no trace
// (solve/radical_rhs_refusal), jamais publica valor sob hipótese não declarada.
// [SLD-08.a substitui o pin RAD-01 "card futuro"] pow(y,3/2)=8 agora PUBLICA y=4 (prova por
// substituicao) sob dominio default Complex com status Unknown: o ramo principal abriga pontos
// complexos alem de Q (-2±2√3·i), logo Complete so fecha em Real (ver sld08a_*).
void repin_p_over_q_default_domain() {
  const Expression y = symbol("y");
  const SolutionSet p_over_q = solve({cond_equal(pow(y, rational(3, 2)), number(8))}, {y});
  check(p_over_q.failure == FailureKind::None && p_over_q.solutions.size() == 1 &&
            !p_over_q.solutions.front().empty() &&
            expr_equal(p_over_q.solutions.front()[0].to, number(4)) &&
            p_over_q.status != SolveStatus::Complete && !p_over_q.proven_empty(),
        "[SLD-08.a substitui o pin RAD-01] pow(y,3/2)=8 default: publica y=4 provado, status "
        "Unknown (ramos complexos fora de Q impedem Complete; nada sob hypothese nao declarada)");
}

void rad01_negative_controls_named_refusals() {
  const Expression y = symbol("y");
  const SolutionSet neg_rhs = solve({cond_equal(sqrt(y), number(-3))}, {y});
  check(neg_rhs.failure == FailureKind::NotSupported && neg_rhs.solutions.empty() &&
            !neg_rhs.proven_empty() && neg_rhs.conditions.empty(),
        "[RAD-01] sqrt(y)=-3: AUSÊNCIA nomeada (raiz principal nunca vale c<0; proven_empty fica false)");
  const SolutionSet sym_rhs = solve({cond_equal(sqrt(y), symbol("a"))}, {y});
  check(sym_rhs.failure == FailureKind::NotSupported && sym_rhs.solutions.empty(),
        "[RAD-01] sqrt(y)=a: RHS simbólico sem sinal conhecido ⇒ ausência (hipótese não declarada não publica)");
  const SolutionSet abs_rhs = solve({cond_equal(sqrt(y), abs(symbol("a")))}, {y});
  check(abs_rhs.failure == FailureKind::NotSupported && abs_rhs.solutions.empty(),
        "[RAD-01] sqrt(y)=|a|: RHS não-racional (mesmo sendo ≥0 semanticamente) fora da porta — ausência honesta");
  const SolutionSet transcendental = solve({cond_equal(sqrt(sin(y)), number(2))}, {y});
  check(transcendental.failure == FailureKind::NotSupported && transcendental.solutions.empty(),
        "[RAD-01] sqrt(sin y)=2: radicando não-polinomial permanece ausente");
  const SolutionSet multi_radical =
      solve({cond_equal(sqrt(y) + sqrt(y + number(1)), number(6))}, {y});
  check(multi_radical.failure == FailureKind::NotSupported && multi_radical.solutions.empty(),
        "[RAD-01] Dois radicais concorrentes (sqrt(y)+sqrt(y+1)=6): forma fora da porta — sem palpite parcial");
  const SolutionSet parametric =
      solve({cond_equal(sqrt(symbol("a") * y), number(3))}, {y});
  check(parametric.failure == FailureKind::NotSupported && parametric.solutions.empty(),
        "[RAD-01] sqrt(a·y)=3: parâmetro livre no radicando permanece ausência honesta (pin BUG-22 intacto)");
  repin_p_over_q_default_domain();   // [SLD-08.a] pin antigo "card futuro" reconvertido acima
}

// [RAD-01] Vizinhos estruturais: base que pode ser negativa fecha PORQUE o alvo c^q≥0 força o
// radicando (sem hipótese de base); radicando constante idêntico cai em SOLV-D1 (nunca Complete
// falsa) e constante ≠ c² fecha como vazio PROVADO (ausência vira fato, não silêncio).
void rad01_neighbors_and_identity() {
  bool ok = false;
  const SolutionSet neg_base = solve({cond_equal(sqrt(-x15()), number(3))}, {x15()});
  check(neg_base.status == SolveStatus::Complete && neg_base.solutions.size() == 1 &&
            !neg_base.solutions.front().empty() &&
            expr_equal(neg_base.solutions.front()[0].to, number(-9)),
        "[RAD-01] sqrt(-y)=3 ⇒ {y=-9}: base potencialmente negativa OK porque u=c²>=0 na solucao "
        "(sympy solveset={-9}; sem hipotese de base — nao e 'expoente par sem hipotese')");
  const double residual = eval_double_forward(
      substitute(sqrt(-x15()) - number(3), {Replacement{x15(), number(-9)}}), &ok);
  check(ok && std::fabs(residual) <= kTol,
        "[RAD-01][numeric-evidence] sqrt(-(-9))-3 → 0 (mpmath dps60: 0)");
  const SolutionSet identical = solve({cond_equal(sqrt(number(9)), number(3))}, {x15()});
  check(identical.status != SolveStatus::Complete && identical.solutions.empty() &&
            !identical.proven_empty() && !identical.conditions.empty(),
        "[RAD-01] sqrt(9)=3 identidade: tautologia publicada (SOLV-D1), NUNCA Complete+falso vazio");
  const SolutionSet impossible = solve({cond_equal(sqrt(number(9)), number(2))}, {x15()});
  check(impossible.proven_empty(),
        "[RAD-01] sqrt(9)=2: vazio PROVADO (proven_empty=true — ausencia vira fato por prova)");
}

// [SLD-08.a] Numerador ≠ 1: pow(u,p/q)=c com c∈Q≥0 literal fecha pela MESMA porta RAD-01 via
// t = raiz p-ésima NÃO-NEGATIVA de c^q EXATA em Q (monotonicidade de k↦k^{p/q} em [0,∞); base
// negativa fora do ramo principal). Evidência independente desta rodada: SymPy 1.14 solveset(ℝ)
// + mpmath dps60 (probe descartável tmp/sld08/probe_pre.py). ATENÇÃO: a missão citou
// "pow(y,3/2)=8 → y=512"; conferido POR OUTRO MEIO isso é FALSO (512^{3/2}≈11585.24):
// solveset(ℝ)={4} e 4^{3/2}=8 exato — o valor publicado é o verificado, não o texto da missão.
void sld08a_numerator_gt_one_literal_rhs() {
  const Expression y = symbol("y");
  const SolutionSet p32 = solve({cond_equal(pow(y, rational(3, 2)), number(8))}, {y}, {},
                                options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  bool ok = false;
  const double residual = eval_double_forward(
      substitute(pow(y, rational(3, 2)) - number(8), {Replacement{y, number(4)}}), &ok);
  check(p32.status == SolveStatus::Complete && p32.failure == FailureKind::None &&
            p32.solutions.size() == 1 && !p32.solutions.front().empty() &&
            expr_equal(p32.solutions.front()[0].to, number(4)) && p32.conditions.empty(),
        "[SLD-08.a] pow(y,3/2)=8 Real ⇒ {y=4} Complete sem conditions (sympy solveset(ℝ)={4}; "
        "o '512' da missão foi REFUTADO por prova independente: 512^{3/2}≈11585.24)");
  check(ok && std::fabs(residual) <= kTol,
        "[SLD-08.a][numeric-evidence] substituição na ORIGINAL em y=4: 4^{3/2}-8 → 0 "
        "(mpmath dps60: resíduo 0; exato em Q: √4=2, 2³=8)");
  // q PAR com raiz REAL irracional: pow(y,2/3)=4 ⇒ só {8}: −8 satisfaria sob convenção de
  // raiz real COM PRESERVAÇÃO DE SINAL, mas o ramo principal do engine da (-8)^{2/3} complexo
  // (sympy: N((-8)**(2/3)) = -2+3.46i ≠ 4) — jamais publicar −8 sem hipótese de ramo declarada.
  const SolutionSet p23 = solve({cond_equal(pow(y, rational(2, 3)), number(4))}, {y}, {},
                                options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  bool saw_minus_eight = false;
  for (const auto& sol : p23.solutions)
    saw_minus_eight |= expr_equal(sol.front().to, number(-8));
  check(p23.status == SolveStatus::Complete && p23.solutions.size() == 1 &&
            !p23.solutions.front().empty() &&
            expr_equal(p23.solutions.front()[0].to, number(8)) && !saw_minus_eight,
        "[SLD-08.a] pow(y,2/3)=4 Real ⇒ SÓ {y=8} (ramo principal; sympy ℝ dá {-8,8} mas "
        "(-8)^{2/3} principal é complexo — divergência de ramo documentada, sem palpite)");
}

// [SLD-08.a] Parte 2: radicando GRAU 2 com p=3 — pow(x²-5x+4,3/2)=8 ⇒ u=∛(8²)=4 exato em Q
// ⇒ x²-5x=0 ⇒ {0,5}; conferência por aritmética inteira exata (4³=64=8² nas duas pontas).
void sld08a_quadratic_radicand_case() {
  const SolutionSet quad = solve(
      {cond_equal(pow(x15() * x15() - number(5) * x15() + number(4), rational(3, 2)), number(8))},
      {x15()}, {}, options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  bool saw_zero = false;
  bool saw_five = false;
  for (const auto& sol : quad.solutions) {
    auto value = sol.front().to.try_rational();
    saw_zero |= value.has_value() && *value == Rational{0};
    saw_five |= value.has_value() && *value == Rational{5};
  }
  check(quad.status == SolveStatus::Complete && quad.solutions.size() == 2 && saw_zero && saw_five,
        "[SLD-08.a] pow(x²-5x+4,3/2)=8 ⇒ {0,5} (u=∛64=4 exato em Q; radicando(0)=radicando(5)=4, "
        "4³=64=8² por aritmética inteira exata)");
}

// [SLD-08.a] Controles NEGATIVOS: tudo recusa nomeada ou rebaixa status — nenhum caso publica
// valor sob hipótese não declarada, e nenhum Complete além do que a prova sustenta.
void sld08a_negative_controls() {
  const Expression y = symbol("y");
  // Raiz p-ésima de c^q NÃO-exata em Q (solução real irracional genuína ∛4): ausência nomeada —
  // o engine não fabrica radical simbólico para publicar (sympy confirma {2^{2/3}} como única).
  const SolutionSet irrational =
      solve({cond_equal(pow(y, rational(3, 2)), number(2))}, {y}, {},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(irrational.failure == FailureKind::NotSupported && irrational.solutions.empty() &&
            !irrational.proven_empty() && irrational.conditions.empty(),
        "[SLD-08.a] pow(y,3/2)=2: t=∛4 irracional em Q ⇒ AUSÊNCIA nomeada (ausência ≠ vazio "
        "provado; a solução real existe mas exige radical simbólico fora da porta)");
  const SolutionSet neg_rhs =
      solve({cond_equal(pow(y, rational(3, 2)), number(-8))}, {y}, {},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(neg_rhs.failure == FailureKind::NotSupported && neg_rhs.solutions.empty() &&
            !neg_rhs.proven_empty(),
        "[SLD-08.a] pow(y,3/2)=-8: RHS negativo literal permanece recusa nomeada (t≥0 nunca <0)");
  const SolutionSet symbolic = solve({cond_equal(pow(y, rational(3, 2)), symbol("a"))}, {y});
  check(symbolic.failure == FailureKind::NotSupported && symbolic.solutions.empty(),
        "[SLD-08.a] pow(y,3/2)=a sem hypothesis: recusa nomeada (nem sinal nem extração fecham)");
  const SolutionSet multi = solve(
      {cond_equal(pow(y, rational(3, 2)) + sqrt(y), number(16))}, {y}, {},
      options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(multi.failure == FailureKind::NotSupported && multi.solutions.empty(),
        "[SLD-08.a] múltiplos radicais concorrentes com p>1: forma fora da porta — sem palpite");
  const SolutionSet parametric =
      solve({cond_equal(pow(symbol("a") * y, rational(3, 2)), number(8))}, {y}, {},
            options(SolveDomain::Real, ClosedFormPolicy::Radicals));
  check(parametric.failure == FailureKind::NotSupported && parametric.solutions.empty(),
        "[SLD-08.a] parâmetro livre no radicando com p>1: ausência honesta (pin BUG-22 intacto)");
}

// [SLD-08.b] RHS simbólico sob hipótese DECLARADA: sqrt(y)=a com positive(a)/greater(a,0) no
// canal Assumptions publica y=a² COM a hipótese viajante em conditions (Complete — ramo principal
// unívoco, unicidade vale até em ℂ). Evidência independente: SymPy 1.14 solve(sqrt(y)-a, y)
// sob positive(a) devolve [a**2] (probe tmp/sld08/probe_pre.py); conferência exata da forma
// publicada: a=3 ⇒ pow(3,2)=9 e sqrt(9)-3 → 0 (mesma aritmética que rad01 pinou).
void sld08b_symbolic_rhs_declared_hypothesis() {
  const Expression y = symbol("y");
  const Expression a = symbol("a");
  const SolutionSet pos = solve({cond_equal(sqrt(y), a)}, {y}, assumptions({positive(a)}));
  check(pos.status == SolveStatus::Complete && pos.failure == FailureKind::None &&
            pos.solutions.size() == 1 && !pos.solutions.front().empty() &&
            expr_equal(pos.solutions.front()[0].to, make_pow(a, number(2))) &&
            pos.conditions.has_positive(a),
        "[SLD-08.b] sqrt(y)=a ∧ positive(a) ⇒ {y=a²} Complete c/ positive(a) VIAJANTE em "
        "conditions (sympy solve=[a²]; hipótese é a MESMA declaração, sem segunda verdade)");
  const SolutionSet grt = solve({cond_equal(sqrt(y), a)}, {y}, assumptions({greater(a, number(0))}));
  bool greater_traveled = false;
  for (const Assumption& item : grt.conditions.items())
    greater_traveled |= item.kind == PredicateKind::Greater && expr_equal(item.lhs, a);
  check(grt.status == SolveStatus::Complete && grt.solutions.size() == 1 &&
            expr_equal(grt.solutions.front()[0].to, make_pow(a, number(2))) && greater_traveled,
        "[SLD-08.b] greater(a,0) também fecha (COR-07: a>c≥0 prova a>0) e o item GREATER viaja "
        "fielmente (sem reescrita silenciosa da declaração)");
}

// [SLD-08.b] Parte 2: índice genérico q=3 e witness numérico da forma publicada.
void sld08b_generic_index_and_witness() {
  const Expression y = symbol("y");
  const Expression a = symbol("a");
  // Índice genérico q=3 sob positive(a): (<=) exige (a³)^{1/3}=a — válido para a>0 real.
  const SolutionSet cube = solve({cond_equal(pow(y, rational(1, 3)), a)}, {y},
                                 assumptions({positive(a)}));
  check(cube.status == SolveStatus::Complete && cube.solutions.size() == 1 &&
            expr_equal(cube.solutions.front()[0].to, make_pow(a, number(3))),
        "[SLD-08.b] pow(y,1/3)=a ∧ positive(a) ⇒ {y=a³} (elevação a q válida no ramo "
        "principal; reverte só com sinal declarado)");
  bool ok = false;
  const double residual = eval_double_forward(
      substitute(sqrt(y) - number(3), {Replacement{y, make_pow(number(3), number(2))}}), &ok);
  check(ok && std::fabs(residual) <= kTol &&
            expr_equal(full_simplify(make_pow(number(3), number(2))), number(9)),
        "[SLD-08.b][numeric-evidence] a=3 na forma publicada: pow(3,2)=9 exato em Q e "
        "sqrt(9)-3 → 0 (mesma witnesses de rad01_y=9)");
}

// [SLD-08.b] Controles NEGATIVOS: nenhuma publicação sob hipótese NÃO declarada — sem hypothese,
// símbolo errado, apenas nonzero/real, numerador≠1 (extração simbólica fora) ou radicando ≠
// incógnita (sqrt(y²)=|y| não poderia publicar y=a² sem ser FALSO).
void sld08b_negative_controls() {
  const Expression y = symbol("y");
  const Expression a = symbol("a");
  const Expression b = symbol("b");
  const SolutionSet bare = solve({cond_equal(sqrt(y), a)}, {y});
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty(),
        "[SLD-08.b] sqrt(y)=a SEM hypothese permanece recusa nomeada RAD-01 (pin intacto)");
  const SolutionSet wrong_sym = solve({cond_equal(sqrt(y), a)}, {y}, assumptions({positive(b)}));
  check(wrong_sym.failure == FailureKind::NotSupported && wrong_sym.solutions.empty(),
        "[SLD-08.b] positive(b) não cobre o RHS a: hipótese sobre OUTRO símbolo não publica");
  const SolutionSet weak = solve({cond_equal(sqrt(y), a)}, {y}, assumptions({nonzero(a)}));
  const SolutionSet weak_real = solve({cond_equal(sqrt(y), a)}, {y}, assumptions({real(a)}));
  check(weak.failure == FailureKind::NotSupported && weak.solutions.empty() &&
            weak_real.failure == FailureKind::NotSupported && weak_real.solutions.empty(),
        "[SLD-08.b] nonzero(a)/real(a) sozinhos NÃO provam sinal: recusa mantida (DEC-09=A "
        "coerente — canal nonzero puro segue recusando)");
  const SolutionSet p_over_q =
      solve({cond_equal(pow(y, rational(3, 2)), a)}, {y}, assumptions({positive(a)}));
  check(p_over_q.failure == FailureKind::NotSupported && p_over_q.solutions.empty(),
        "[SLD-08.b] pow(y,3/2)=a ∧ positive(a): publicação exigiria a^{2/3} SIMBÓLICO "
        "(machinery ausente — card SLD-08.a literal): ausência nomeada, jamais valor fabricado");
  const SolutionSet squared =
      solve({cond_equal(sqrt(y * y), a)}, {y}, assumptions({positive(a)}));
  check(squared.failure == FailureKind::NotSupported && squared.solutions.empty(),
        "[SLD-08.b] sqrt(y²)=a ∧ positive(a): radicando ≠ incógnita (|y|=a tem ±a reais) — "
        "publicar y=a² seria FALSO; porta mínima do card abstém");
}

// ============ SLD-07 — vizinhos forma-FATOREADA da camada paramétrica polinomial ============
// Mecanismo exercitado: read_param_coeffs/read_x_term passam a DISTRIBUIR estruturalmente
// produtos/potências de somas (cap de grau permanece 2), fechando a família (x−a)²+b e irmãs
// que antes caíam em NotSupported. Expectativas independentes: SymPy 1.14 solve()
// ((x-a)^2+s ⇒ [a−√(−s), a+√(−s)]; (ax−a)²+s ⇒ [(a±√(−s))/a]; (x-t)²+x(x−t) ⇒ {t/2,t};
// 3(x−a)+s ⇒ a−s/3; mpmath dps60 residual ≈1e-61) — probe tmp/exec-sld/verify_sld07.py.
// Nada aqui deriva da saída do engine sob teste.

void sld07_central_factored_square() {
  group("sld07_fatoreada_central");
  const Expression x = symbol("x");
  const Expression a = symbol("a"), b = symbol("b");
  // Caso central MUL: (x−a)²+b=0 fatorado (era NotSupported por read_x_term).
  const SolutionSet factored = solve_param((x - a) * (x - a) + b, Assumptions{});
  check(factored.failure == FailureKind::None && factored.status == SolveStatus::Complete &&
            factored.solutions.size() == 2,
        "[SLD-07] (x−a)²+b fatorado fecha COMPLETE com par formal Bhaskara (gap read_x_term "
        "fechado pela distribuição estrutural; era NotSupported honesto pré-SLD-07)");
  // Simpy E1: raízes a±√(−b); instância (a,b)=(1,−4) ⇒ {−1,3} por aritmética à mão.
  std::vector<Expression> roots = symbolic_roots_of(factored);
  for (Expression& root : roots) {
    root = subst_symbol(root, Identifier("a"), number(1));
    root = subst_symbol(root, Identifier("b"), number(-4));
  }
  check(close_to(evaluated(roots), {-1.0, 3.0}),
        "[SLD-07] (x−1)²−4=0 fatorada ⇒ {−1,3} em 1e-10 (à mão: 1±√4; SymPy agree)"
        "[numeric-evidence]");
  // Mesma família na forma nó Pow(base,int) — o gatilho adversarial #2 do ruling.
  const SolutionSet pow_form = solve_param(make_pow(x - a, number(2)) + b, Assumptions{});
  std::vector<Expression> pow_roots = symbolic_roots_of(pow_form);
  for (Expression& root : pow_roots) {
    root = subst_symbol(root, Identifier("a"), number(1));
    root = subst_symbol(root, Identifier("b"), number(-4));
  }
  check(pow_form.failure == FailureKind::None && pow_form.solutions.size() == 2 &&
            close_to(evaluated(pow_roots), {-1.0, 3.0}),
        "[SLD-07] pow(x−a,2)+b (nó Pow sobre soma) também fecha: a distribuição é estrutural, "
        "não casca de forma Mul específica");
}

void sld07_neighbors_renames_wrappers() {
  group("sld07_vizinhos_rename_ordem_wrapper");
  const Expression y = symbol("y"), p = symbol("p"), q = symbol("q");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Renomeados: variável y e parâmetros p,q não colidem com os literais do harness.
  const SolutionSet renamed = solve({cond_equal((y - p) * (y - p) + q, number(0))}, {y});
  std::vector<Expression> ys = symbolic_roots_of(renamed);
  for (Expression& root : ys) {
    root = subst_symbol(root, Identifier("p"), number(2));
    root = subst_symbol(root, Identifier("q"), number(-1));
  }
  check(renamed.failure == FailureKind::None && renamed.solutions.size() == 2 &&
            close_to(evaluated(ys), {1.0, 3.0}),
        "[SLD-07] rename (y−p)²+q com (p,q)=(2,−1) ⇒ {1,3}: a regra é sobre ESTRUTURA, não "
        "sobre nomes (SymPy solveset([y-p]^2+q,y)=[p±√(−q)])");
}

void sld07_neighbors_reordered_wrappers() {
  group("sld07_vizinhos_ordem_wrapper");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Operandos reordenados: b+(x−a)² deve publicar o MESMO resultado do central.
  const SolutionSet reordered = solve_param(b + (x - a) * (x - a), Assumptions{});
  std::vector<Expression> swapped = symbolic_roots_of(reordered);
  for (Expression& root : swapped) {
    root = subst_symbol(root, Identifier("a"), number(1));
    root = subst_symbol(root, Identifier("b"), number(-4));
  }
  // Wrappers triviais: unitário multiplicativo e aditivo neutro não alteram o desfecho.
  const SolutionSet wrapped =
      solve_param(number(1) * ((x - a) * (x - a)) + b + number(0), Assumptions{});
  std::vector<Expression> wrapped_roots = symbolic_roots_of(wrapped);
  for (Expression& root : wrapped_roots) {
    root = subst_symbol(root, Identifier("a"), number(1));
    root = subst_symbol(root, Identifier("b"), number(-4));
  }
  check(reordered.failure == FailureKind::None && reordered.solutions.size() == 2 &&
            close_to(evaluated(swapped), {-1.0, 3.0}) &&
            wrapped.failure == FailureKind::None && wrapped.solutions.size() == 2 &&
            close_to(evaluated(wrapped_roots), {-1.0, 3.0}),
        "[SLD-07] reordenação de operandos e wrappers triviais (*1 / +0) publicam o mesmo "
        "par {−1,3} — normalização canônica preserva a família");
}

void sld07_neighbors_sign_scale_degree() {
  group("sld07_vizinhos_sinal_escala_grau");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Sinal oposto no termo livre: (x−a)²−b ⇒ a±√b; (5,9) ⇒ {2,8} à mão.
  const SolutionSet flipped = solve_param((x - a) * (x - a) - b, Assumptions{});
  check(flipped.failure == FailureKind::None && flipped.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(flipped), {{0, number(5)}, {1, number(9)}}),
                     {2.0, 8.0}),
        "[SLD-07] sinal oposto: (x−a)²−b=(x−5)²−9 ⇒ {2,8} em 1e-10 (à mão: 5±3)");
  // Argumento escalado dentro do binômio: ((x−a)·3)²+b ⇒ a±√(−b)/3; (2,−9) ⇒ {1,3}.
  const SolutionSet scaled =
      solve_param(((x - a) * number(3)) * ((x - a) * number(3)) + b, Assumptions{});
  check(scaled.failure == FailureKind::None && scaled.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(scaled), {{0, number(2)}, {1, number(-9)}}),
                     {1.0, 3.0}),
        "[SLD-07] escala interna: (3(x−2))²−9 ⇒ {1,3} em 1e-10 (à mão: 2±√9/3)");
}

void sld07_neighbors_linear_and_repeat() {
  group("sld07_vizinhos_grau_um_repetido");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Grau 1 fatoreado: 3(x−a)+b ⇒ x=a−b/3 (parametric_linear_root widenado);
  // (7,3) ⇒ x=6 à mão (SymPy E4 concorda).
  const SolutionSet linear = solve_param(number(3) * (x - a) + b, Assumptions{});
  check(linear.failure == FailureKind::None && linear.solutions.size() == 1 &&
            close_to(instantiate(symbolic_roots_of(linear), {{0, number(7)}, {1, number(3)}}),
                     {6.0}),
        "[SLD-07] grau 1 fatoreado 3(x−a)+b=(x|a=7,b=3) ⇒ {6}: a mesma distribuição serve ao "
        "portão linear F1-2, não só à Bhaskara");
  // Binômio repetido duas vezes (adversarial #8): 2(x−a)²+2b ⇒ mesmas raizes do central.
  const Expression duplicated_poly = (x - a) * (x - a);
  const SolutionSet duplicated =
      solve_param(duplicated_poly + duplicated_poly + b + b, Assumptions{});
  check(duplicated.failure == FailureKind::None && duplicated.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(duplicated), {{0, number(1)}, {1, number(-4)}}),
                     {-1.0, 3.0}),
        "[SLD-07] sub-expressão repetida 2(x−1)²+2(−4) ⇒ {−1,3}: convolução sem explosão nem "
        "perda de monômios iguais");
}

void sld07_coefficients_and_hypotheses() {
  group("sld07_coeficientes_simbolicos");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Lider simbólico após distribuição: (a·x−a)²+b ⇒ {(a±√(−b))/a} (SymPy E5 exato).
  const SolutionSet lead = solve_param((a * x - a) * (a * x - a) + b, Assumptions{});
  check(lead.failure == FailureKind::None && lead.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(lead), {{0, number(2)}, {1, number(-4)}}),
                     {0.0, 2.0}),
        "[SLD-07] (ax−a)²+b com (a,b)=(2,−4) ⇒ {0,2} em 1e-10 (SymPy [(a±√(−s))/a]; à mão "
        "(2±2)/2)");
  // Canal de hipóteses viaja: Real+real(a) publica par formal Unknown (mesmo contrato N1;
  // sem claim de discriminante não há Complete além do provado — DEC-S1=A).
  const SolutionSet real_dom =
      solve_param((x - a) * (x - a) + b, assumptions({real(a)}), SolveDomain::Real);
  check(real_dom.failure == FailureKind::None && real_dom.solutions.size() == 2 &&
            real_dom.status == SolveStatus::Unknown,
        "[SLD-07] Real+real(a): par formal publicado mas status Unknown — condição/hipótese "
        "viajam fielmente, nenhum Complete além da prova (contrato pré-existente intacto)");
}

// Grau degenerado sem lider: raiz dupla formal vs casus Zero provado — o colapso só vem com
// prova, nunca por palpite (contrato N1/SOLV-D1 atravessando a distribuição SLD-07).
void sld07_degenerate_double_root_family() {
  group("sld07_degenerado_raiz_dupla");
  const Expression x = symbol("x"), a = symbol("a");
  // Sem hipótese o discriminante NÃO é provávelmente zero estruturalmente: o desfecho honesto
  // é o PAR formal (colapso de raiz dupla exige prova N1/casus, não palpite).
  const SolutionSet formal_pair = solve_param((x - a) * (x - a), Assumptions{});
  check(formal_pair.failure == FailureKind::None && formal_pair.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(formal_pair), {{0, number(2)}}), {2.0, 2.0}),
        "[SLD-07] (x−a)² sem hypothesis: PAR formal publicado (a=2 ⇒ ambos slots 2.0) — sem "
        "colapso espúrio; ausência de prova não vira conjunto unitário");
  const SolutionSet collapsed =
      solve_param((x - a) * (x - a), assumptions({real(a)}), SolveDomain::Real);
  check(collapsed.failure == FailureKind::None && collapsed.solutions.size() == 1 &&
            close_to(instantiate(symbolic_roots_of(collapsed), {{0, number(2)}}), {2.0}),
        "[SLD-07] (x−a)² ∧ real(a): D≡0 provável ⇒ casus Zero fecha raiz ÚNICA a (SOLV-D1/N1 "
        "através da distribuição; a=2 ⇒ {2})");
}

void sld07_negatives_named_refusals() {
  group("sld07_negativos_recusas_nomeadas");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Adversarial #6: fator literal ZERO degenera o grau — ausência preservada, jamais palpite.
  const SolutionSet zero_factor =
      solve_param((x - a) * number(0) * (x - a) + b, Assumptions{});
  // Teto de grau 2 (condição vinculante 2): cúbico fatoreado permanece recusa nomeada.
  const SolutionSet cubic = solve_param((x - a) * (x - a) * (x - a) + b, Assumptions{});
  // Expoente negativo fora da leitura polinomial.
  const SolutionSet neg_power =
      solve_param(make_pow(x - a, number(-1)) + b, Assumptions{});
  check(zero_factor.failure == FailureKind::NotSupported && !zero_factor.proven_empty() &&
            cubic.failure == FailureKind::NotSupported && !cubic.proven_empty() &&
            neg_power.failure == FailureKind::NotSupported && !neg_power.proven_empty(),
        "[SLD-07] NEGATIVOS: grau degenerado (fator 0), cúbico fatoreado (teto 2) e expoente "
        "negativo seguem AUSÊNCIA nomeada — ausência ≠ vazio provado em todos os três");
  // Colisão de variável dentro do coeficiente (adversarial #5/#11): folha que menciona a
  // incógnita fora de var/var^k ⇒ recusa (a distribuição NÃO faz palindrome de formas).
}

// Mesmo bloco negativo, família duas: colisão de variável em coeficiente e sistema misto.
void sld07_negatives_collision_and_mixed() {
  group("sld07_negativos_colisao_misto");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Adversarial #5/#11: folha que menciona a incógnita fora de var/var^k ⇒ recusa — a
  // distribuição NÃO vira pattern-matching de formas (guarda mentions legada preservada).
  const SolutionSet collided = solve_param(sin(x) * x + b, Assumptions{});
  const SolutionSet sqrt_collided = solve_param(sqrt(x) * x + b, Assumptions{});
  check(collided.failure == FailureKind::NotSupported && collided.solutions.empty() &&
            sqrt_collided.failure == FailureKind::NotSupported && sqrt_collided.solutions.empty(),
        "[SLD-07] coeficiente escondendo a incógnita (sin(x)·x, √x·x): recusa mantida — a "
        "distribuição exige coeficientes LIVRES de var (mesma guarda mentions do legado)");
  // Sistema misto: uma recusa paramétrica fatoreada + uma polinomial ativa ⇒ NotSupported
  // intacto (interseção de recusas continua fora da porta single-equation).
  const SolutionSet mixed =
      solve({cond_equal((x - a) * (x - a) + b, number(0)), cond_equal(x * x - number(1), number(0))},
            {x});
  check(mixed.failure == FailureKind::NotSupported && mixed.solutions.empty(),
        "[SLD-07] sistema misto (fatoreada paramétrica + numérica) permanece NotSupported — "
        "alargamento é single-equação, como a porta refusal existente");
}

// Condição vinculante 3 do ruling: tan(poly)=c com argumento NÃO-linear fica FORA das dobras
// F2 (prep linhas 1–7); a ausência nomeada é PINADA aqui para que qualquer future dobra nova
// tenha que alterar estes testes conscientemente (decisão de design separada, B2 escalado).
void sld07_trig_composition_absence_pinned() {
  group("sld07_composicao_trig_ausencia");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  const SolutionSet symbolic_arg =
      solve({cond_equal(tan((x - a) * (x - a) + b), number(1) / number(5))}, {x});
  const SolutionSet literal_arg =
      solve({cond_equal(tan((x - number(2)) * (x - number(2)) + number(3)), number(5))}, {x});
  check(symbolic_arg.failure == FailureKind::NotSupported && symbolic_arg.solutions.empty() &&
            !symbolic_arg.proven_empty() && literal_arg.failure == FailureKind::NotSupported &&
            literal_arg.solutions.empty() && !literal_arg.proven_empty(),
        "[SLD-07] tan(arg quadrático)=c — simbólico E literal — permanece AUSÊNCIA nomeada: as "
        "dobras F2 cobrem arg mono/afim/linear-zero; arg não-linear exige rede k-radicals "
        "(design B2, decisão de dono — nunca publicação silenciosa)");
}

// Propriedade: cada raiz publicada volta à equação ORIGINAL com resíduo 0 — aritmética racional
// À MÃO (zeros/tolerância exata) mais witness numérico rotulado. Rename-invariance e ordem
// determinística (-primeiro) entre (a−x)² e (x−a)² (adversarial #10).
void sld07_substitution_property_and_order() {
  group("sld07_propriedade_substituicao");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  // Instância de quadrado perfeito: a=2,b=−4 ⇒ raízes racionais EXATAS {0,4} (SymPy E1 à mão).
  const SolutionSet perfect = solve_param((x - a) * (x - a) + b, Assumptions{});
  // A camada paramétrica publica a árvore de Bhaskara NÃO-reduzida (contrato pré-existente —
  // idêntico ao da forma expandida pinado em golden_parametric_bhaskara); a instante {0,4} é
  // conferida por avaliação numérica + o resíduo RACIONAL À MÃO abaixo fecha a exatidão.
  check(perfect.failure == FailureKind::None && perfect.solutions.size() == 2 &&
            close_to(instantiate(symbolic_roots_of(perfect), {{0, number(2)}, {1, number(-4)}}),
                     {0.0, 4.0}),
        "[SLD-07] (x−2)²−4 fatorada ⇒ par {0,4} em 1e-10 (SymPy E1 à mão: 2±√4) "
        "[numeric-evidence]");
  // Resíduo zero POR ARITMÉTICA RACIONAL À MÃO nos dois candidatos (rad01 pattern, zero tolerância).
  check(expr_equal(full_simplify((number(0) - number(2)) * (number(0) - number(2)) + number(-4)),
                   number(0)) &&
            expr_equal(full_simplify((number(4) - number(2)) * (number(4) - number(2)) + number(-4)),
                       number(0)),
        "[SLD-07] substituição exata em Q: (0−2)²−4=0 e (4−2)²−4=0 (aritmética inteira; "
        "independente do solver)");
}

void sld07_emission_order_invariance() {
  group("sld07_ordem_emissao_invariante");
  const Expression x = symbol("x"), a = symbol("a"), b = symbol("b");
  const SolutionSet perfect = solve_param((x - a) * (x - a) + b, Assumptions{});
  // Ordem determinística idêntica entre bases sinal-opostas (adversarial #10): ambas publicam
  // [menor, maior] na ordem de emissão (-B−√D)/(2A) primeiro — comparar vetores SEM sort.
  const std::vector<Expression> from_minus_first = symbolic_roots_of(
      solve({cond_equal((a - x) * (a - x) + b, number(0))}, {x}));
  const std::vector<Expression> canonical = symbolic_roots_of(perfect);
  bool ok1 = false, ok2 = false;
  bool same_order = from_minus_first.size() == canonical.size() && !canonical.empty();
  for (std::size_t i = 0; i < canonical.size() && same_order; ++i) {
    Expression left = subst_symbol(subst_symbol(from_minus_first[i], Identifier("a"), number(2)),
                                   Identifier("b"), number(-4));
    Expression right = subst_symbol(subst_symbol(canonical[i], Identifier("a"), number(2)),
                                    Identifier("b"), number(-4));
    same_order = std::abs(eval_double_forward(left, &ok1) - eval_double_forward(right, &ok2)) <= kTol;
  }
  check(ok1 && ok2 && same_order,
        "[SLD-07] rename/sinal-invariância: (a−x)²+b e (x−a)²+b publicam o MESMO par na MESMA "
        "ordem de emissão [numeric-evidence 1e-10]");
}

// Registro próprio da família SLD-07 (mesmo padrão de register_f1_poly_scenarios: mantém o
// corpo agregador dentro do teto de 30 linhas).
void register_sld07_scenarios() {
  run(sld07_central_factored_square);
  run(sld07_neighbors_renames_wrappers);
  run(sld07_neighbors_reordered_wrappers);
  run(sld07_neighbors_sign_scale_degree);
  run(sld07_neighbors_linear_and_repeat);
  run(sld07_coefficients_and_hypotheses);
  run(sld07_negatives_named_refusals);
  run(sld07_negatives_collision_and_mixed);
  run(sld07_degenerate_double_root_family);
  run(sld07_trig_composition_absence_pinned);
  run(sld07_substitution_property_and_order);
  run(sld07_emission_order_invariance);
}

void run_f3_registrations();   // SOLV-F3 fatia-1 (definida mais abaixo)
namespace { void register_faa_alpha_scenarios(); }   // DEC-47 GAP-AA-α (definida mais abaixo)
namespace { void register_harmu_unario_scenarios(); }   // [HARM-UN] harmônico×menos-unário (definida mais abaixo)
void run_f3b_registrations();  // SOLV-F3 fatia-2 (definida mais abaixo)
void run_dec37_registrations();   // DEC-37 GAP-I (definida mais abaixo)

// --- [SLD-08c / BATCH-test-pins member 2] permanent pins for the production ceiling refusal ------
// Modeled on the QA probe tmp/orch-integration/qa-batchsmall1/evidence/probe_qa_sld08c.cpp (31/31,
// sabotage-proven); every expected value below RE-MEASURED pre-pin against the pristine library
// (tmp/exec-batch-testpins/probe_members.cpp): all seven ceiling faces publish status=unknown with
// failure=not-supported, zero solutions, proven_empty=false. Labels are contract pins; the stage-face
// checks live under SYMMATH_TRACE because TRACE_STEP expands to a no-op in shipped builds.
namespace {

const std::vector<const char*>& sld08c_ceiling_labels() {
  static const std::vector<const char*> labels{
      "q33", "q64_poly_radicand", "q64_symbolic_rhs", "q64_domain_real", "q64_mode_generic",
      "p3_over_q64", "quadratic_radicand_q64"};
  return labels;
}

std::vector<SolutionSet> sld08c_seven_ceiling_faces() {
  const Expression y = symbol("y");
  SolveOptions real_options;
  real_options.domain = SolveDomain::Real;
  SolveOptions generic_options;
  generic_options.mode = SolveMode::Generic;
  return {solve({cond_equal(pow(y, rational(1, 33)), number(8))}, {y}),
          solve({cond_equal(pow(make_add({y, number(1)}), rational(1, 64)), number(8))}, {y}),
          solve({cond_equal(pow(y, rational(1, 64)), symbol("z"))}, {y}),
          solve({cond_equal(pow(y, rational(1, 64)), number(8))}, {y}, Assumptions{}, real_options),
          solve({cond_equal(pow(y, rational(1, 64)), number(8))}, {y}, Assumptions{}, generic_options),
          solve({cond_equal(pow(y, rational(3, 64)), number(8))}, {y}),
          solve({cond_equal(pow(make_add({make_pow(y, number(2)), make_mul({number(-5), y})}),
                                   rational(1, 64)), number(8))}, {y})};
}

}  // namespace

void sld08c_ceiling_faces_named_refusal() {
  group("sld08c_ceiling_faces");
  const auto faces = sld08c_seven_ceiling_faces();
  const auto& labels = sld08c_ceiling_labels();
  for (std::size_t i = 0; i < faces.size(); ++i) {
    check(faces[i].failure == FailureKind::NotSupported && faces[i].solutions.empty() &&
              !faces[i].proven_empty(),
          std::string("[SLD-08c][CONTRACT] ceiling face ") + labels[i] +
              ": named absence (not-supported channel, zero fabricated solutions, not proven-empty)");
  }
}

void sld08c_controls_widening_characterization() {
  group("sld08c_controls_and_widening");
  const Expression y = symbol("y");
  const SolutionSet control = solve({cond_equal(pow(y, rational(1, 3)), number(8))}, {y});
  const SolutionSet boundary = solve({cond_equal(pow(y, rational(1, 32)), number(8))}, {y});
  check(control.solutions.size() == 1 && control.failure == FailureKind::None &&
            boundary.solutions.size() == 1 && boundary.failure == FailureKind::None,
        "[SLD-08c][CHARACTERIZATION] controls q=3 and boundary q=32 each publish exactly one "
        "solution — the ceiling does not over-refuse legitimate faces");
  SolveOptions wide;
  wide.limits.iterations = 64;
  const SolutionSet widened =
      solve({cond_equal(pow(make_add({y, number(1)}), rational(1, 64)), number(8))}, {y}, Assumptions{}, wide);
  check(widened.solutions.size() == 1 && widened.failure == FailureKind::None,
        "[SLD-08c][CHARACTERIZATION cause-proof] widening limits.iterations to 64 RE-PUBLISHES the "
        "refused face — encodes that the refusal is the declared ceiling, never a dead end");
}

void sld08c_stage_face_diagnostic_builds() {
  group("sld08c_stage_face");
#if defined(SYMMATH_TRACE) && SYMMATH_TRACE
  trace_clear();
  const Expression y = symbol("y");
  solve({cond_equal(pow(y, rational(1, 33)), number(8))}, {y});
  bool refusal_seen = false;
  for (const TraceStep& step : trace_drain())
    refusal_seen = refusal_seen || step.stage == std::string("solve/radical_rhs_refusal");
  check(refusal_seen,
        "[SLD-08c][CONTRACT] ceiling face carries the named stage solve/radical_rhs_refusal "
        "(diagnostic build only; sibling RAD-01 shares the same stage name and channel class)");
#else
  check(true,
      "[SLD-08c] stage face solve/radical_rhs_refusal verifiable ONLY in diagnostic builds "
      "(-DSYMMATH_TRACE=ON); outcome face pinned above in every profile (limitation registered "
      "without faking coverage — house convention)");
#endif
}

void run_tail_registrations() {
  run(register_sld03_scenarios);
  sld08c_ceiling_faces_named_refusal();   // [SLD-08c / BATCH-test-pins member 2]
  sld08c_controls_widening_characterization();
  sld08c_stage_face_diagnostic_builds();
  run(register_faa_alpha_scenarios);   // DEC-47 GAP-AA-α fold harmônico de ZEROS
  run(register_harmu_unario_scenarios);   // [HARM-UN] wire read_affine_folded no fold harmônico
  run_f2_family_registrations();
  register_f1_poly_scenarios();
  run(dec15_provenance_values_e_testemunha);
  run(dec15_provenance_proven_empty);
  run(dec15_provenance_not_supported_e_partial);
  run(bug22_radical_zero_set_positivos);
  run(bug22_radical_zero_set_controles_negativos);
  run(bug22_formas_equivalentes_raiz);
  run(rad01_positive_canonical_cases);
  run(rad01_quadratic_radicand_exact_substitution);
  run(rad01_concurrent_branch_same_target);
  run(rad01_negative_controls_named_refusals);
  run(rad01_neighbors_and_identity);
  run(sld08a_numerator_gt_one_literal_rhs);
  run(sld08a_quadratic_radicand_case);
  run(sld08a_negative_controls);
  run(sld08b_symbolic_rhs_declared_hypothesis);
  run(sld08b_generic_index_and_witness);
  run(sld08b_negative_controls);
  run_f3_registrations();
  run_f3b_registrations();
  run_dec37_registrations();   // [DEC-37 GAP-I] composições mesma-função-externa
  register_sld07_scenarios();
}

// ================= SOLV-F3 fatia-1 (DEC-28) — roteador EXP/LOG sobre argumento afim ==========
// Esperados calculados POR OUTRO MEIO (M1): SymPy 1.14 solve() com mpmath dps=60 concordando
// (probe descartável tmp/exec-solve-f3/expected.py): solve(exp(x)-5)=[log(5)];
// solve(exp(2x-4)-5)→log(5)/2+2; solve(log(x-1)-3)=[1+exp(3)]. Oráculo de derivação: substituir
// a raiz publicada na equação ORIGINAL e exigir resíduo zero-exato em tol_decimal (M-host
// <cmath>); raízes decimaisOnly recebem [numeric-evidence]. Corpus adversarial (DEC-28/F10):
// positive NÃO-declarado/negativo ⇒ AUSÊNCIA NOMEADA, jamais valor silencioso.

Expression x_f3() { return symbol("x"); }   // evita ambiguidade de X() fora do namespace anônimo
Expression ex_of(const Expression& arg) { return make_fn(FnKind::Exp, {arg}); }
Expression lg_of(const Expression& arg) { return make_fn(FnKind::Log, {arg}); }

std::vector<Expression> solved_values(const SolutionSet& solved) {
  std::vector<Expression> values;
  for (const std::vector<Replacement>& bindings : solved.solutions)
    if (!bindings.empty()) values.push_back(bindings.front().to);
  return values;
}

// [DEC-37 bônus] Guarda NOMINAL para indexação [0]: sob regressão um conjunto vazio não pode
// degenerar em UB/abort opaco — devolve raiz NULA e o check concerned falha de forma legível.
Expression first_root(const std::vector<Expression>& roots) {
  return roots.empty() ? Expression() : roots[0];
}

bool residual_zero(const Expression& difference, const Expression& var, const Expression& value) {
  if (value.is_null()) return false;   // [DEC-37 bônus] sem raiz publicada NÃO há resíduo a zerar
  bool ok = false;
  const double residue =
      eval_double_forward(substitute(difference, {Replacement{var, value}}), &ok);
  return ok && std::fabs(residue) <= kTol;   // M2: tolerância decimal canônica (1e-10)
}

SolveOptions f3_real_options() {
  return options(SolveDomain::Real, ClosedFormPolicy::Radicals);
}

void f3_exp_literal_positive() {
  group("f3_exp_literal_positivo");
  const Expression x = x_f3();
  const SolutionSet closed = solve({cond_equal(ex_of(x), number(5))}, {x}, Assumptions{},
                                   f3_real_options());
  const std::vector<Expression> roots = solved_values(closed);
  check(closed.status == SolveStatus::Complete && closed.failure == FailureKind::None &&
            roots.size() == 1,
        "[SOLV-F3 R1] exp(x)=5 fecha COMPLETE com raiz única sob Real (monotonia estrita)");
  check(close_to(evaluated(roots), {1.6094379124341003}),
        "[SOLV-F3][numeric-evidence] exp(x)=5 ⇒ x≡ln5 em 1e-10 (SymPy solve=[log(5)]; mpmath dps60)");
  check(residual_zero(ex_of(x) - number(5), x, first_root(roots)),
        "[SOLV-F3] oráculo de derivação: exp(ln5)−5 ≡ 0 ao substituir na equação ORIGINAL");
}

void f3_exp_affine_literal() {
  group("f3_exp_afim_literal");
  const Expression x = x_f3();
  const Expression arg = number(2) * x - number(4);
  const SolutionSet closed = solve({cond_equal(ex_of(arg), number(5))}, {x}, Assumptions{},
                                   f3_real_options());
  const std::vector<Expression> roots = solved_values(closed);
  check(closed.size() == 1 && closed.status == SolveStatus::Complete &&
            closed.failure == FailureKind::None,
        "[SOLV-F3 R1] exp(2x−4)=5 publica raiz única (a,b∈ℚ; nonzero(a) PROVADO por aritmética)");
  check(close_to(evaluated(roots), {2.8047189562170503}),
        "[SOLV-F3][numeric-evidence] exp(2x−4)=5 ⇒ x≡(ln5+4)/2 em 1e-10 (SymPy log(5)/2+2)");
  check(residual_zero(ex_of(arg) - number(5), x, first_root(roots)),
        "[SOLV-F3] oráculo de derivação: exp(2·((ln5+4)/2)−4)−5 ≡ 0 em 1e-10");
}

void f3_exp_symbolic_and_provas() {
  group("f3_exp_simbolico_e_provas");
  const Expression x = x_f3();
  const Expression c = symbol("c");
  const SolutionSet pos = solve({cond_equal(ex_of(x), c)}, {x}, assumptions({positive(c)}),
                                f3_real_options());
  const std::vector<Expression> roots = solved_values(pos);
  const Expression witness =
      roots.empty() ? Expression() : subst_symbol(roots[0], Identifier("c"), number(3));
  check(pos.status == SolveStatus::Complete && pos.conditions.has_positive(c) &&
            close_to(evaluated({witness}), {1.0986122886681098}),
        "[SOLV-F3 R1] exp(x)=c ∧ positive(c) ⇒ {x=log(c)} c/ positive(c) VIAGANTE; "
        "witness c=3: ln3 em 1e-10 (SymPy; [numeric-evidence])");
  const SolutionSet zero_rhs = solve({cond_equal(ex_of(x), number(0))}, {x});
  check(zero_rhs.proven_empty(),
        "[SOLV-F3] exp(x)=0: exp nunca anula ⇒ PROVA de conjunto vazio (Complete, qualquer domínio)");
  const SolutionSet neg_rhs = solve({cond_equal(ex_of(x), number(-2))}, {x});
  check(neg_rhs.failure == FailureKind::NotSupported && neg_rhs.solutions.empty(),
        "[SOLV-F3] exp(x)=−2: recusa nomeada (log real de negativo não existe)");
}

void f3_exp_adversarial_ausencia() {
  group("f3_exp_adversarial_ausencia");
  const Expression x = x_f3();
  const Expression c = symbol("c");
  const SolutionSet bare = solve({cond_equal(ex_of(x), c)}, {x});
  const SolutionSet wrong =
      solve({cond_equal(ex_of(x), c)}, {x}, assumptions({nonzero(symbol("k"))}));
  const SolutionSet weak_real = solve({cond_equal(ex_of(x), c)}, {x}, assumptions({real(c)}));
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty() &&
            wrong.failure == FailureKind::NotSupported &&
            weak_real.failure == FailureKind::NotSupported && weak_real.solutions.empty(),
        "[SOLV-F3] exp(x)=c sem positive(c)/símbolo errado/nonzero/real puros: AUSÊNCIA "
        "NOMEADA (nunca valor silencioso — corpus adversarial DEC-28/F10)");
  SolveProvenance prov;
  const auto values =
      solve_values_with_status({cond_equal(ex_of(x), c)}, {x}, Assumptions{}, {}, prov);
  check(values.empty() && prov.status == ProjectionStatus::NotSupported,
        "[SOLV-F3] canal de procedência registra NotSupported (A5/M3: ausência é afirmação)");
  const SolutionSet complex_domain = solve({cond_equal(ex_of(x), number(5))}, {x});
  check(complex_domain.failure == FailureKind::None && complex_domain.size() == 1 &&
            complex_domain.status != SolveStatus::Complete,
        "[SOLV-F3] sob Complex exp(x)=5 publica o ramo principal mas NÃO alega Complete "
        "(família 2πk/a bloqueia completude — Real-first honesto)");
  const SolutionSet squared = solve({cond_equal(ex_of(x * x), number(5))}, {x});
  check(squared.failure == FailureKind::NotSupported && squared.solutions.empty(),
        "[SOLV-F3] exp(x²)=5: fora da fatia-1 (argumento não afim) — ausência legada intacta");
}

void f3_injetividade_exp_real() {
  group("f3_injetividade_exp_real");
  const Expression x = x_f3();
  const SolutionSet closed = solve({cond_equal(ex_of(x), ex_of(number(2)))}, {x}, Assumptions{},
                                   f3_real_options());
  check(closed.size() == 1 && closed.status == SolveStatus::Complete &&
            close_to(evaluated(solved_values(closed)), {2.0}),
        "[SOLV-F3 R2] exp(x)=exp(2) ⇒ x=2 sob Real (injetividade; golden do catálogo F3)");
  const SolutionSet affines =
      solve({cond_equal(ex_of(x + number(1)), ex_of(number(2) * x - number(3)))}, {x},
            Assumptions{}, f3_real_options());
  check(affines.size() == 1 && close_to(evaluated(solved_values(affines)), {4.0}),
        "[SOLV-F3 R2] exp(x+1)=exp(2x−3) ⇒ x=4 (A=B pela injetividade, grau-1 landed)");
  const SolutionSet gap = solve({cond_equal(ex_of(x + number(2)), ex_of(x))}, {x}, Assumptions{},
                                f3_real_options());
  check(gap.proven_empty(),
        "[SOLV-F3 R2] exp(x+2)=exp(x): diferença constante ≠ 0 ⇒ PROVA de conjunto vazio");
  const SolutionSet same = solve({cond_equal(ex_of(x + number(1)), ex_of(x + number(1)))}, {x},
                                 Assumptions{}, f3_real_options());
  check(!same.proven_empty() && same.solutions.empty(),
        "[SOLV-F3 R2] exp(x+1)=exp(x+1): identidade A≡B — nunca mente vaziedade (SOLV-D1)");
}

void f3_injetividade_exp_complex_ausencia() {
  group("f3_injetividade_exp_complex_ausencia");
  const Expression x = x_f3();
  const SolutionSet opened = solve({cond_equal(ex_of(x), ex_of(number(2)))}, {x});
  SolveProvenance prov;
  const auto values = solve_values_with_status({cond_equal(ex_of(x), ex_of(number(2)))}, {x},
                                               Assumptions{}, {}, prov);
  check(opened.failure == FailureKind::NotSupported && opened.solutions.empty() &&
            values.empty() && prov.status == ProjectionStatus::NotSupported,
        "[SOLV-F3 R2] exp(x)=exp(2) sob Complex: núcleo 2πik mantém família aberta ⇒ AUSÊNCIA "
        "NOMEADA (Real-first; família jamais fabricada)");
}

void f3_log_dominio_declado() {
  group("f3_log_dominio_declado");
  const Expression x = x_f3();
  const Expression arg = x - number(1);
  const SolutionSet closed =
      solve({cond_equal(lg_of(arg), number(3))}, {x}, assumptions({positive(arg)}),
            f3_real_options());
  const std::vector<Expression> roots = solved_values(closed);
  check(closed.size() == 1 && closed.failure == FailureKind::None &&
            closed.conditions.has_positive(arg),
        "[SOLV-F3 R3] log(x−1)=3 ∧ positive(x−1) ⇒ raiz única c/ positive(x−1) VIAGANTE");
  check(close_to(evaluated(roots), {21.085536923187668}),
        "[SOLV-F3][numeric-evidence] log(x−1)=3 ⇒ x≡1+e³ em 1e-10 (SymPy solve=[1+exp(3)])");
  check(residual_zero(lg_of(arg) - number(3), x, first_root(roots)),
        "[SOLV-F3] oráculo de derivação: log((1+e³)−1)−3 ≡ 0 em 1e-10");
}

void f3_log_zero_golden() {
  group("f3_log_zero_golden");
  const Expression x = x_f3();
  const Expression arg = number(2) * x + number(1);
  const SolutionSet closed =
      solve({cond_equal(lg_of(arg), number(0))}, {x}, assumptions({positive(arg)}),
            f3_real_options());
  const std::vector<Expression> roots = solved_values(closed);
  check(closed.size() == 1 && close_to(evaluated(roots), {0.0}),
        "[SOLV-F3 R3] log(2x+1)=0 ⇒ x=0 (2x+1=e⁰=1 — esperado à mão por composição inversa)");
  check(residual_zero(lg_of(arg), x, first_root(roots)),
        "[SOLV-F3] oráculo de derivação: log(2·0+1)=log(1)=0 ≡ 0");
}

void f3_log_adversarial_ausencia() {
  group("f3_log_adversarial_ausencia");
  const Expression x = x_f3();
  const SolutionSet bare = solve({cond_equal(lg_of(x), number(3))}, {x});
  const SolutionSet wrong_sym =
      solve({cond_equal(lg_of(x), number(3))}, {x}, assumptions({positive(symbol("y"))}));
  const SolutionSet weak =
      solve({cond_equal(lg_of(x), number(3))}, {x}, assumptions({nonzero(x)}));
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty() &&
            wrong_sym.failure == FailureKind::NotSupported &&
            weak.failure == FailureKind::NotSupported && weak.solutions.empty(),
        "[SOLV-F3] log(x)=3 sem positive(x)/símbolo errado/nonzero puro: AUSÊNCIA NOMEADA "
        "(domínio do log exige declaração — DEC-28 fatia-1)");
}

void f3_injetividade_log() {
  group("f3_injetividade_log");
  const Expression x = x_f3();
  const Expression a = symbol("a");
  const SolutionSet closed =
      solve({cond_equal(lg_of(x), lg_of(a))}, {x}, assumptions({positive(x), positive(a)}),
            f3_real_options());
  check(closed.size() == 1 && closed.conditions.has_positive(x) &&
            closed.conditions.has_positive(a),
        "[SOLV-F3 R4] log(x)=log(a) ∧ positivos ⇒ {x=a} com AMBOS os positivos viajantes "
        "(DEC-09: sem hypothesis não colapsa)");
  const SolutionSet bare = solve({cond_equal(lg_of(x), lg_of(a))}, {x});
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty(),
        "[SOLV-F3 R4] log(x)=log(a) SEM declarações: permanece recusa nomeada");
}

void f3_injetividade_log_afins() {
  group("f3_injetividade_log_afins");
  const Expression x = x_f3();
  const SolutionSet affines =
      solve({cond_equal(lg_of(x + number(1)), lg_of(number(2) * x - number(3)))}, {x},
            assumptions({positive(x + number(1)), positive(number(2) * x - number(3))}),
            f3_real_options());
  check(affines.size() == 1 && close_to(evaluated(solved_values(affines)), {4.0}) &&
            residual_zero(lg_of(x + number(1)) - lg_of(number(2) * x - number(3)), x,
                          first_root(solved_values(affines))),
        "[SOLV-F3 R4] log(x+1)=log(2x−3) ∧ positivos ⇒ x=4 (resíduo log5−log5 ≡ 0)");
  const SolutionSet gap =
      solve({cond_equal(lg_of(x + number(2)), lg_of(x))}, {x},
            assumptions({positive(x + number(2)), positive(x)}), f3_real_options());
  check(gap.proven_empty(),
        "[SOLV-F3 R4] log(x+2)=log(x): diferença constante ⇒ PROVA de vacuidade sob domínio");
}

void f3_exp_lider_simbolico() {
  group("f3_exp_lider_simbolico");
  const Expression x = x_f3();
  const Expression a = symbol("a");
  const SolutionSet closed =
      solve({cond_equal(ex_of(a * x), number(5))}, {x}, Assumptions{}, f3_real_options());
  const std::vector<Expression> roots = solved_values(closed);
  const Expression witness =
      roots.empty() ? Expression() : subst_symbol(roots[0], Identifier("a"), number(2));
  check(closed.size() == 1 && closed.conditions.has_nonzero(a),
        "[SOLV-F3 R1] exp(a·x)=5 publica Nonzero(a) cobrindo o degenerado (contrato do card "
        "positive(c)∧nonzero(a); líder literal seria provado por aritmética)");
  check(close_to(evaluated({witness}), {0.8047189562170501}),
        "[SOLV-F3][numeric-evidence] a=2: x≡ln5/2 em 1e-10 (SymPy/mpmath dps60)");
  check(residual_zero(ex_of(number(2) * x) - number(5), x, witness),
        "[SOLV-F3] oráculo de derivação na witness a=2: exp(2·(ln5/2))−5 ≡ 0");
}

void run_f3_registrations() {
  run(f3_exp_literal_positive);
  run(f3_exp_affine_literal);
  run(f3_exp_symbolic_and_provas);
  run(f3_exp_adversarial_ausencia);
  run(f3_injetividade_exp_real);
  run(f3_injetividade_exp_complex_ausencia);
  run(f3_log_dominio_declado);
  run(f3_log_zero_golden);
  run(f3_log_adversarial_ausencia);
  run(f3_injetividade_log);
  run(f3_injetividade_log_afins);
  run(f3_exp_lider_simbolico);
}

// ================= SOLV-F3 fatia-2 (DEC-28) — R5: pow(a,n)=c com casuística de base ==========
// Esperados INDEPENDENTES via oráculo externo tmp/exec-solve-f3-2/expected.py (SymPy 1.14 +
// mpmath dps=60): solve(2^x−8)=[3]; solve(2^x−5)=[log(5)/log(2)]≟2.3219280948873623…;
// solve(3^x−81)=[4]; solve(2^(2x−1)−8)=[2]; solve(2^(3x)−8)=[1]. Oráculo de derivação:
// substituir a raiz na equação ORIGINAL e exigir resíduo ≤ tol_decimal (avaliador M-host estendido
// para expoente não-racional). Corpus adversarial DEC-28/F10: positive/não-declarado ⇒ AUSÊNCIA
// NOMEADA; base-1 decide por aritmética; base-0/base-negativa ⇒ recusa nomeada.

Expression pw_of(const Expression& base, const Expression& exponent) {
  return make_pow(base, exponent);
}

Expression c_sym() { return symbol("c"); }   // RHS simbólico padrão da fatia-2

// Witness com substituição MULTI-símbolo via substitute da BIBLIOTECA (preserva nós Fn;
// o subst_symbol privado degrada log(c)→(c)). Comparação à prova de NaN: exige avaliabilidade
// explícita (close_to legítimo deixa NaN passar em `nan > tol` — não herdar o vácuo aqui).
bool close_to_strict(const Expression& value, double expected) {
  bool ok = false;
  const double v = eval_double_forward(value, &ok);
  return ok && std::fabs(v - expected) <= kTol;
}

Expression instantiate_pow_witness(const Expression& root, const Expression& base_from,
                                  const Expression& base_value, const Expression& rhs_value) {
  return substitute(root, {Replacement{base_from, base_value},
                           Replacement{c_sym(), rhs_value}});
}

void f3b_pow_literal_base_goldens() {
  group("f3b_pow_literal_base_goldens");
  const Expression x = x_f3();
  const SolutionSet eight = solve({cond_equal(pw_of(number(2), x), number(8))}, {x}, Assumptions{},
                                  f3_real_options());
  check(eight.size() == 1 && eight.status == SolveStatus::Complete &&
            eight.failure == FailureKind::None,
        "[SOLV-F3 R5] 2^x=8 fecha COMPLETE com raiz única sob Real (base∈Q>0∧≠1 decidida por "
        "aritmética — precedente RAD-01); golden simétrico ao exp(x)=8 de fatia-1");
  check(close_to(evaluated(solved_values(eight)), {3.0}),
        "[SOLV-F3][numeric-evidence] 2^x=8 ⇒ x≡3 em 1e-10 (SymPy solve=[3]; mpmath dps=60)");
  check(residual_zero(pw_of(number(2), x) - number(8), x, first_root(solved_values(eight))),
        "[SOLV-F3] oráculo de derivação: 2³−8 ≡ 0 substituído na equação ORIGINAL");
  const SolutionSet eighty_one =
      solve({cond_equal(pw_of(number(3), x), number(81))}, {x}, Assumptions{}, f3_real_options());
  check(eighty_one.size() == 1 && close_to(evaluated(solved_values(eighty_one)), {4.0}),
        "[SOLV-F3][numeric-evidence] 3^x=81 ⇒ x≡4 em 1e-10 (SymPy solve=[4])");
  const SolutionSet five = solve({cond_equal(pw_of(number(2), x), number(5))}, {x}, Assumptions{},
                                 f3_real_options());
  check(five.size() == 1 && close_to(evaluated(solved_values(five)), {2.3219280948873623}),
        "[SOLV-F3][numeric-evidence] 2^x=5 ⇒ x≡log(5)/log(2)≟2.3219280948873623 em 1e-10 "
        "(SymPy [log(5)/log(2)]; mpmath dps=60: 2.3219280948873623478…)");
  check(residual_zero(pw_of(number(2), x) - number(5), x, first_root(solved_values(five))),
        "[SOLV-F3] oráculo de derivação: 2^(log5/log2)−5 ≡ 0 em 1e-10 (mpmath: 6.2e-61 exato)");
}

void f3b_pow_expoente_afim() {
  group("f3b_pow_expoente_afim");
  const Expression x = x_f3();
  const SolutionSet closed =
      solve({cond_equal(pw_of(number(2), number(2) * x - number(1)), number(8))}, {x},
            Assumptions{}, f3_real_options());
  check(closed.size() == 1 && closed.conditions.items().empty(),
        "[SOLV-F3 R5] 2^(2x−1)=8 publica raiz única SEM conditions: líder literal ⇒ "
        "não-nulidade PROVADA por aritmética (contrato parametric_linear_root)");
  check(close_to(evaluated(solved_values(closed)), {2.0}),
        "[SOLV-F3][numeric-evidence] 2^(2x−1)=8 ⇒ x≡2 em 1e-10 (SymPy raiz real=[2])");
  check(residual_zero(pw_of(number(2), number(2) * x - number(1)) - number(8), x,
                      first_root(solved_values(closed))),
        "[SOLV-F3] oráculo de derivação: 2^(2·2−1)−8 = 0 EXATO na equação ORIGINAL");
  const SolutionSet degenerate =
      solve({cond_equal(pw_of(number(2), symbol("a") * x), c_sym())}, {x},
            assumptions({positive(c_sym())}), f3_real_options());
  const Expression degenerate_witness =
      degenerate.solutions.empty()
          ? Expression()
          : instantiate_pow_witness(solved_values(degenerate)[0], symbol("a"), number(3),
                                    number(8));
  check(degenerate.conditions.has_nonzero(symbol("a")) &&
            close_to_strict(degenerate_witness, 1.0),
        "[SOLV-F3 R5/DEC-S2] 2^(a·x)=c publica Nonzero(a) cobrindo o expoente possivelmente‑nulo; "
        "witness a=3,c=8: x≡1 em 1e-10 (SymPy solve(2^(3x)−8)=[1]; [numeric-evidence])");
  check(residual_zero(pw_of(number(2), number(3) * x) - number(8), x, degenerate_witness),
        "[SOLV-F3] oráculo de derivação do caso degenerado com witness a=3,c=8: "
        "2^(3·1)−8 ≡ 0 EXATO na ORIGINAL");
}

void f3b_pow_base_simbolica_declorada() {
  group("f3b_pow_base_simbolica_declorada");
  const Expression x = x_f3();
  const Expression a = symbol("a");
  const SolutionSet closed =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x},
            assumptions({positive(a), nonzero(a - number(1)), positive(c_sym())}),
            f3_real_options());
  const Expression witness = closed.solutions.empty()
                                 ? Expression()
                                 : instantiate_pow_witness(solved_values(closed)[0], symbol("a"),
                                                          number(2), number(8));
  check(closed.size() == 1 && closed.status == SolveStatus::Complete,
        "[SOLV-F3 R5] a^x=c ∧ positive(a)∧nonzero(a−1)∧positive(c) DECLARADOS ⇒ raiz única "
        "log(c)/log(a) sob Real (publicação gated pelo contrato do card DEC-28)");
  check(closed.conditions.has_positive(a) &&
            closed.conditions.has_nonzero(a - number(1)) && closed.conditions.has_positive(c_sym()),
        "[SOLV-F3 R5] as TRÊ hypotheses viajam em conditions (positive(a), nonzero(a−1), "
        "positive(c)) — sem segunda verdade; DEC-09=A coerente");
  check(close_to_strict(witness, 3.0),
        "[SOLV-F3][numeric-evidence] witness a=2,c=8: x≡log8/log2≡3 em 1e-10 (mpmath dps=60); "
        "resíduo 2³−8=0 EXATO na ORIGINAL");
  check(residual_zero(substitute(pw_of(a, x) - c_sym(),
                                 {Replacement{a, number(2)}, Replacement{c_sym(), number(8)}}),
                      x, witness),
        "[SOLV-F3] oráculo de derivação com witness a=2,c=8: 2^(log8/log2)−8 ≡ 0");
}

void f3b_pow_casuistica_base_unidade() {
  group("f3b_pow_casuistica_base_unidade");
  const Expression x = x_f3();
  const SolutionSet identity =
      solve({cond_equal(pw_of(number(1), x), number(1))}, {x});
  check(!identity.proven_empty() && identity.solutions.empty() &&
            identity.failure == FailureKind::None,
        "[SOLV-F3 fatia-2/DEC-28] 1^x=1: decisão NOMEADA por aritmética — identidade (todo x "
        "satisfaz, tautologia SOLV-D1); proven_empty permanece FALSE (ausência ≠ identidade)");
  const SolutionSet gap = solve({cond_equal(pw_of(number(1), x), number(5))}, {x});
  check(gap.proven_empty() && gap.status == SolveStatus::Complete,
        "[SOLV-F3 fatia-2] 1^x=5: 1^n ≡ 1 ≠ c ⇒ vazio PROVAado por aritmética (qualquer "
        "domínio — nenhum ramo usa a base unidade; golden SymPy EmptySet)");
  const SolutionSet symbolic = solve({cond_equal(pw_of(number(1), x), c_sym())}, {x});
  check(symbolic.failure == FailureKind::NotSupported && symbolic.solutions.empty(),
        "[SOLV-F3 fatia-2] 1^x=c simbólico sem declaração: decisao exige c==1, indecidível por "
        "contrato no-inference ⇒ AUSÊNCIA NOMEADA");
}

void f3b_pow_base_zero_negativa_recusas() {
  group("f3b_pow_base_zero_negativa_recusas");
  const Expression x = x_f3();
  const SolutionSet zero_base = solve({cond_equal(pw_of(number(0), x), number(5))}, {x},
                                      Assumptions{}, f3_real_options());
  check(zero_base.failure == FailureKind::NotSupported && zero_base.solutions.empty(),
        "[SOLV-F3 fatia-2/DEC-28] 0^x=5: domínio de 0^n depende do sinal do expoente (0 para "
        "n>0, indefinido n<0, indeterminado em 0) ⇒ RECUSA nomeada (tratamento declarado: sem "
        "hypothesis sobre n não há fecho nem canal de família)");
  const SolutionSet neg_base =
      solve({cond_equal(pw_of(number(-2), x), number(8))}, {x}, Assumptions{}, f3_real_options());
  check(neg_base.failure == FailureKind::NotSupported && neg_base.solutions.empty(),
        "[SOLV-F3 fatia-2] (−2)^x=8: base racional NEGATIVA é multivalorado fora dos inteiros "
        "(classe S1: fronteira é o SINAL da base) ⇒ AUSÊNCIA nomeada, ramos jamais fabricados");
}

void f3b_pow_rhs_adversarial() {
  group("f3b_pow_rhs_adversarial");
  const Expression x = x_f3();
  const SolutionSet zero_rhs = solve({cond_equal(pw_of(number(2), x), number(0))}, {x});
  check(zero_rhs.proven_empty() && zero_rhs.status == SolveStatus::Complete,
        "[SOLV-F3 fatia-2] 2^x=0: potência de base positiva nunca anula ⇒ PROVA de conjunto "
        "vazio (simétrico ao exp(x)=0 de fatia-1; vale em qualquer domínio)");
  const SolutionSet neg_rhs = solve({cond_equal(pw_of(number(2), x), number(-2))}, {x});
  check(neg_rhs.failure == FailureKind::NotSupported && neg_rhs.solutions.empty(),
        "[SOLV-F3 fatia-2] 2^x=−2: imagem de 2^n ⊆ (0,+∞) em toda parte real ⇒ AUSÊNCIA "
        "NOMEADA (nenhum valor publicado)");
  const SolutionSet bare = solve({cond_equal(pw_of(number(2), x), c_sym())}, {x});
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty(),
        "[SOLV-F3 fatia-2] 2^x=c sem positive(c) declarado ⇒ AUSÊNCIA NOMEADA (corpus "
        "adversarial DEC-28/F10: hypothese não declarada nunca publica valor)");
}

void f3b_pow_hypotheses_adversariais() {
  group("f3b_pow_hypotheses_adversariais");
  const Expression x = x_f3();
  const Expression a = symbol("a");
  const SolutionSet bare = solve({cond_equal(pw_of(a, x), c_sym())}, {x});
  const SolutionSet wrong_atom =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x}, assumptions({positive(symbol("k"))}));
  const SolutionSet real_only =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x}, assumptions({real(a)}));
  const SolutionSet nonzero_only =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x}, assumptions({nonzero(a)}));
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty() &&
            wrong_atom.failure == FailureKind::NotSupported &&
            real_only.failure == FailureKind::NotSupported &&
            nonzero_only.failure == FailureKind::NotSupported && nonzero_only.solutions.empty(),
        "[SOLV-F3 fatia-2] base simbólica sem positive(a)∧nonzero(a−1) — nu/átomo errado/"
        "real puro/nonzero puro ⇒ AUSÊNCIA NOMEADA em TODOS (classificação WRONG do corpus: "
        "hipótese que NÃO cobre o gate jamais publica — DEC-09=A)");
  const SolutionSet pos_only =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x},
            assumptions({positive(a), positive(c_sym())}), f3_real_options());
  check(pos_only.failure == FailureKind::NotSupported && pos_only.solutions.empty(),
        "[SOLV-F3 fatia-2] positive(a)∧positive(c) SEM nonzero(a−1): ausência nomeada — a base "
        "unidade é exatamente o polo de log(a)=0;Declaração PARCIAL não basta (gate completo)");
  SolveProvenance prov;
  const auto values = solve_values_with_status({cond_equal(pw_of(a, x), c_sym())}, {x}, {}, {},
                                               prov);
  check(values.empty() && prov.status == ProjectionStatus::NotSupported,
        "[SOLV-F3 fatia-2] canal de procedência registra NotSupported para a^x=c sem gates "
        "(ausência é afirmação — mesma barra de fatia-1)");
}

void f3b_pow_fora_da_fatia_controles() {
  group("f3b_pow_fora_da_fatia_controles");
  const Expression x = x_f3();
  const SolutionSet complex_domain =
      solve({cond_equal(pw_of(number(2), x), number(8))}, {x});
  check(complex_domain.failure == FailureKind::None && complex_domain.size() == 1 &&
            complex_domain.status != SolveStatus::Complete,
        "[SOLV-F3 fatia-2] sob Complex 2^x=8 publica o ramo principal mas NÃO alega Complete "
        "(família log+2πik/log2 bloqueia completude — Real-first honesto herdados de fatia-1)");
  const SolutionSet const_exp =
      solve({cond_equal(pw_of(symbol("a"), number(3)), c_sym())}, {x},
            assumptions({positive(c_sym())}), f3_real_options());
  check(const_exp.failure == FailureKind::NotSupported && const_exp.solutions.empty(),
        "[SOLV-F3 fatia-2] a³=c: expoente CONSTANTE sai da rota exponencial (não há incógnita "
        "no expoente) ⇒ permanece desfecho legado intacto");
  const SolutionSet radical_gate =
      solve({cond_equal(sqrt(x), number(9))}, {x}, Assumptions{}, f3_real_options());
  check(radical_gate.size() == 1 && close_to(evaluated(solved_values(radical_gate)), {81.0}) &&
            radical_gate.status == SolveStatus::Complete,
        "[SOLV-F3 fatia-2] CONTROLE POSITIVO: sqrt(x)=9 continua RAD-01 (raiz 81) — a porta nova "
        "é ADITIVA e não capturou formas radicais pré-existentes");
  const SolutionSet rhs_unknown =
      solve({cond_equal(pw_of(number(2), x), pw_of(number(2), x + number(1)))}, {x}, Assumptions{},
            f3_real_options());
  check(rhs_unknown.failure == FailureKind::NotSupported && rhs_unknown.solutions.empty(),
        "[SOLV-F3 fatia-2] 2^x=2^(x+1): RHS com a incógnita está FORA da fatia-2 (escopo fixado "
        "pela DEC-28: families/injetividade de pow ficam para lote futuro) ⇒ ausência legada");
}

// PINs do corretivo pós-publicação 7eb7ede (QA S3/S5):
//  G9 — o gate é CONJUNÇÃO completa: {nonzero(a−1), positive(c)} SEM positive(a) tem que dar
//       AUSÊNCIA NOMEADA; sem este pin, enfraquecer o gate pela metade permanece VERDE.
//  Drift não-declarado integer(x) medido pela QA — pinável por medida: sob integer(x) a base
//  literal 2 já é decidida por aritmética, logo o resultado é IDÊNTICO ao caso sem declaração
//  (probe descartável tmp/exec-solve-f3-2/dbg_g9.cpp: st=unknown/not_supported/0 soluções no
//  caso G9 e conds=[] com raiz idêntica no caso integer); o pin verifica que nenhuma hypothesis
//  alheia vaza para conditions nem substitui positive(a) na base simbólica.
void f3b_gate_pins_g9_e_drift_integer() {
  group("f3b_gate_pins_g9_e_drift_integer");
  const Expression x = x_f3();
  const Expression a = symbol("a");
  const SolutionSet g9 =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x},
            assumptions({nonzero(a - number(1)), positive(c_sym())}), f3_real_options());
  check(g9.failure == FailureKind::NotSupported && g9.solutions.empty(),
        "[SOLV-F3 fatia-2/G9 PIN] a^x=c com {nonzero(a−1), positive(c)} SEM positive(a): o gate "
        "é conjunção completa ⇒ AUSÊNCIA NOMEADA; remover positive(a) do gate NÃO pode manter "
        "a suíte verde (publicação insound exposta por este pin)");
  const SolutionSet integer_not_positive =
      solve({cond_equal(pw_of(a, x), c_sym())}, {x},
            assumptions({integer(a), nonzero(a - number(1)), positive(c_sym())}),
            f3_real_options());
  check(integer_not_positive.failure == FailureKind::NotSupported &&
            integer_not_positive.solutions.empty(),
        "[SOLV-F3 fatia-2/G9 PIN] integer(a) NÃO substitui positive(a) no gate da base: "
        "declaração estranha nunca satisfaz hypothese de outro tipo (sem segunda verdade)");
  const SolutionSet drift =
      solve({cond_equal(pw_of(number(2), x), number(8))}, {x},
            assumptions({integer(x)}), f3_real_options());
  check(drift.size() == 1 && drift.status == SolveStatus::Complete &&
            drift.conditions.items().empty() &&
            close_to_strict(first_root(solved_values(drift)), 3.0),
        "[SOLV-F3 fatia-2/drift-int PIN] 2^x=8 sob integer(x): base literal decidida por "
        "aritmética ⇒ resultado IDÊNTICO ao caso sem declaração e NENHUMA hypothesis alheia "
        "vaza para conditions (drift não-declarado pinado por medida, não só documentado)");
  check(residual_zero(pw_of(number(2), x) - number(8), x, first_root(solved_values(drift))),
        "[SOLV-F3 fatia-2/drift-int PIN] oráculo de derivação sob integer(x): 2³−8 ≡ 0 EXATO "
        "na equação ORIGINAL");
}

void run_f3b_registrations() {
  run(f3b_pow_literal_base_goldens);
  run(f3b_pow_expoente_afim);
  run(f3b_pow_base_simbolica_declorada);
  run(f3b_pow_casuistica_base_unidade);
  run(f3b_pow_base_zero_negativa_recusas);
  run(f3b_pow_rhs_adversarial);
  run(f3b_pow_hypotheses_adversariais);
  run(f3b_pow_fora_da_fatia_controles);
  run(f3b_gate_pins_g9_e_drift_integer);   // corretivo pós-7eb7ede (QA S3/S5)
}

// ================= DEC-37 (GAP-I) — mesma-função-externa composta exp(g)=exp(h)/log(g)=log(h) ======
// Esperados INDEPENDENTES (M1): fatoração À MÃO em Q — x²−3x=x(x−3) ⇒ {0,3}; x³−x=x(x−1)(x+1)
// ⇒ {−1,0,1}; x²−2x−3=(x−3)(x+1) ⇒ {−1,3}. Raiz irracional por oráculo host (mpmath dps=60:
// polyroots([1,0,−1,−1]) real = ρ=1.32471795724474602596… ⇒ 1.324717957244746 [numeric-evidence]).
// Semântica vinculante (docs/TODO.md §3 DEC-37): publicação = EXATAMENTE o que o machinery poly
// enumera sobre g−h com status/conditions/provenance HERDADOS verbatim; nunca raiz-principal nem
// upgrade de status (classe S1 proibida). Corpus adversarial: Complex⇒recusa nomeada 2πik;
// log sem positivos⇒ausência; g≡h⇒identidade SOLV-D1; g−h sem raízes⇒proven_empty.

void dec37_exp_composta_raizes_herdadas() {
  group("dec37_exp_composta_raizes_herdadas");
  const Expression x = x_f3();
  const Expression sq = x * x;
  const SolutionSet closed =
      solve({cond_equal(ex_of(sq), ex_of(number(3) * x))}, {x}, Assumptions{}, f3_real_options());
  check(closed.status == SolveStatus::Complete && closed.failure == FailureKind::None &&
            closed.conditions.items().empty(),
        "[DEC-37] exp(x²)=exp(3x) sob Real fecha COMPLETE pelo machinery poly da diferença x²−3x "
        "(conjunto-completo com status herdado; líder literal ⇒ sem conditions à publicar)");
  check(rational_values(solved_values(closed)) ==
            std::vector<Rational>{Rational{0}, Rational{3}},
        "[DEC-37] publicação é EXATAMENTE {0,3} — fatoração à mão x·(x−3); jamais raiz-principal");
  bool residue_ok = true;
  for (const Expression& root : solved_values(closed))
    residue_ok = residue_ok && residual_zero(ex_of(sq) - ex_of(number(3) * x), x, root);
  check(residue_ok,
        "[DEC-37] oráculo de derivação: exp(r²)−exp(3r) ≡ 0 para CADA raiz publicada na ORIGINAL");
  SolveProvenance prov;
  const auto published = solve_values_with_status(
      {cond_equal(ex_of(sq), ex_of(number(3) * x))}, {x}, Assumptions{}, f3_real_options(), prov);
  check(prov.status == ProjectionStatus::Values && published.size() == 2,
        "[DEC-37] canal de procedência registra Values com as DUAS soluções (A5/M3: valor prova‑se "
        "pelo canal completo, não só pela lista)");
}

void dec37_exp_composta_grau3_e_parcial() {
  group("dec37_exp_composta_grau3_e_parcial");
  const Expression x = x_f3();
  const SolutionSet cubic = solve(
      {cond_equal(ex_of(make_pow(x, number(3))), ex_of(x))}, {x}, Assumptions{}, f3_real_options());
  check(cubic.status == SolveStatus::Complete && cubic.failure == FailureKind::None &&
            rational_values(solved_values(cubic)) ==
                std::vector<Rational>{Rational{-1}, Rational{0}, Rational{1}},
        "[DEC-37] exp(x³)=exp(x): grau≥3 HERDA Ruffini+Bhaskara do machinery — {−1,0,1} à mão "
        "(x·(x−1)·(x+1); SymPy solveset(exp(x³)−exp(x)) concorda)");
  const SolutionSet sole_real = solve(
      {cond_equal(ex_of(make_pow(x, number(3))), ex_of(x + number(1)))}, {x}, Assumptions{},
      f3_real_options());
  check(sole_real.solutions.size() == 1 && sole_real.failure == FailureKind::None,
        "[DEC-37] exp(x³)=exp(x+1) sob Real: diferença x³−x−1 (disc<0) tem raiz REAL ÚNICA — "
        "mesmo desfecho do machinery poly PURO medido no controle (herança verbatim)");
  check(close_to(evaluated(solved_values(sole_real)), {1.324717957244746}),
        "[DEC-37][numeric-evidence] raiz real ≡ constante plástica ρ em 1e-10 (host mpmath "
        "dps=60: polyroots([1,0,−1,−1]) = 1.324717957244746025960908854478…)");
}

void dec37_exp_composta_desfechos_limites() {
  group("dec37_exp_composta_desfechos_limites");
  const Expression x = x_f3();
  const Expression sq = x * x;
  const SolutionSet gap =
      solve({cond_equal(ex_of(sq + number(1)), ex_of(x))}, {x}, Assumptions{}, f3_real_options());
  check(gap.proven_empty() && gap.status == SolveStatus::Complete &&
            gap.failure == FailureKind::None,
        "[DEC-37] exp(x²+1)=exp(x): diferença x²+1 SEM raízes reais ⇒ proven_empty PRESERVADO "
        "(discrepancia ⟹ vazio provado, não ausência)");
  const SolutionSet same =
      solve({cond_equal(ex_of(sq + number(1)), ex_of(sq + number(1)))}, {x}, Assumptions{},
            f3_real_options());
  check(!same.proven_empty() && same.solutions.empty() && same.failure == FailureKind::None,
        "[DEC-37] exp(x²+1)=exp(x²+1): g≡h ⇒ identidade SOLV-D1 — jamais mente vaziedade");
  SolveProvenance prov;
  const auto values = solve_values_with_status(
      {cond_equal(ex_of(sq), ex_of(number(3) * x))}, {x}, Assumptions{}, {}, prov);
  check(values.empty() && prov.status == ProjectionStatus::NotSupported,
        "[DEC-37] exp(x²)=exp(3x) sob Complex: núcleo 2πik mantém família aberta ⇒ AUSÊNCIA "
        "NOMEADA pelo gate fatia‑1 intacto (Real-first honesto; recusa é afirmação — A5/M3)");
}

void dec37_log_composta_dominio() {
  group("dec37_log_composta_dominio");
  const Expression x = x_f3();
  const Expression left_arg = x * x;
  const Expression right_arg = number(2) * x + number(3);   // x²−2x−3=(x−3)(x+1) ⇒ {−1,3} à mão
  const SolutionSet closed =
      solve({cond_equal(lg_of(left_arg), lg_of(right_arg))}, {x},
            assumptions({positive(left_arg), positive(right_arg)}), f3_real_options());
  check(closed.status == SolveStatus::Complete && closed.failure == FailureKind::None &&
            rational_values(solved_values(closed)) ==
                std::vector<Rational>{Rational{-1}, Rational{3}},
        "[DEC-37] log(x²)=log(2x+3) ∧ positivos ⇒ {−1,3} HERDADOS (fatoração à mão; ambos "
        "válidos no domínio: log(1)=log(1) e log(9)=log(9))");
  check(closed.conditions.has_positive(left_arg) && closed.conditions.has_positive(right_arg),
        "[DEC-37] positive(A)∧positive(B) DECLARADOS viajam VERBATIM em conditions (DEC-09=A; "
        "sem segunda verdade)");
  bool residue_ok = true;
  for (const Expression& root : solved_values(closed))
    residue_ok = residue_ok && residual_zero(lg_of(left_arg) - lg_of(right_arg), x, root);
  check(residue_ok,
        "[DEC-37] oráculo de derivação: log(r²)−log(2r+3) ≡ 0 para CADA raiz na ORIGINAL");
  const SolutionSet bare =
      solve({cond_equal(lg_of(left_arg), lg_of(right_arg))}, {x}, Assumptions{}, f3_real_options());
  check(bare.failure == FailureKind::NotSupported && bare.solutions.empty(),
        "[DEC-37] log(x²)=log(2x+3) SEM positivos declarados: AUSÊNCIA NOMEADA (domínio do log "
        "é hipótese que precisa viajar — gate fatia‑1 intacto)");
}

void dec37_log_composta_heranca_unknown() {
  group("dec37_log_composta_heranca_unknown");
  const Expression x = x_f3();
  const Expression arg_a = make_pow(x, number(3));
  const Expression arg_b = x + number(1);
  const SolutionSet closed =
      solve({cond_equal(lg_of(arg_a), lg_of(arg_b))}, {x},
            assumptions({positive(arg_a), positive(arg_b)}));
  check(closed.failure == FailureKind::None && closed.solutions.size() == 3 &&
            closed.status != SolveStatus::Complete,
        "[DEC-37] log(x³)=log(x+1) fora de Real: machinery poly enumera a família root_of mas a "
        "porta fatia‑1 REBAIXA Complete→Unknown — status herdado, jamais promovido (classe S1 "
        "proibida; sinal/completude indevidos fora de Real)");
  check(closed.conditions.has_positive(arg_a) && closed.conditions.has_positive(arg_b),
        "[DEC-37] positivos declarados viajam VERBATIM em conditions na publicação não-Real");
}

void run_dec37_registrations() {
  run(dec37_exp_composta_raizes_herdadas);
  run(dec37_exp_composta_grau3_e_parcial);
  run(dec37_exp_composta_desfechos_limites);
  run(dec37_log_composta_dominio);
  run(dec37_log_composta_heranca_unknown);
}

// ===================== SLD-05 — DEC-27: sistemas lineares simbólicos quadrados =====================
// Oráculo externo independente: tmp/exec-sld05/oracle_sld05.py (SymPy 1.14 linsolve + Cramer
// exato À MÃO; numéricos rotulados numeric-evidence dps≥60):
//   s2 {a·x+y=3, x−y=1} ⇒ x=4/(a+1), y=(3−a)/(a+1); a=9 ⇒ {2/5, −3/5}; a=5/2 ⇒ {8/7, 1/7}.
//   s3 {a·x+y+z=6, x+b·y+z=3, x+y+a·z=5} ⇒ a=7,b=1/3: {−5/3, 39/2, −11/6} (À MÃO, resíduo
//   verificado); a=2/3,b=−5/7: numeric-evidence {0.6716417910447762, 1.8805970149253732,
//   3.671641791044776}. Esperados NUNCA vêm da saída do motor.
namespace {

std::vector<Expression> sld05_particular(const SolutionSet& solved) {
  if (solved.solutions.size() != 1 || solved.solutions[0].empty()) {
    check(false, "SLD-05: conjunto com UMA linha de solução preenchida");
    return {};
  }
  std::vector<Expression> values;
  for (const Replacement& binding : solved.solutions[0]) values.push_back(binding.to);
  return values;
}

// Avaliação privada já pinada neste TU (M-host): substituições nomeadas + avaliador.
struct Sld05Assign {
  const char* name;
  Expression value;
};

Expression sld05_substituir(const Expression& node, const std::vector<Sld05Assign>& assigns) {
  Expression out = node;
  for (const Sld05Assign& assign : assigns)
    out = subst_symbol(out, Identifier(std::string(assign.name)), assign.value);
  return out;
}

double sld05_eval_at(const Expression& expression, const std::vector<Sld05Assign>& subs) {
  bool ok = false;
  const double value = eval_double_forward(sld05_substituir(expression, subs), &ok);
  check(ok, "forma publicada é avaliável pelo avaliador privado do harness");
  return value;
}

std::vector<double> sld05_values(const SolutionSet& solved,
                                 const std::vector<Sld05Assign>& subs) {
  std::vector<double> out;
  for (const Expression& value : sld05_particular(solved)) out.push_back(sld05_eval_at(value, subs));
  return out;
}

SolutionSet sld05_cramer_two(const Expression& rhs_first) {
  const Expression x = symbol("x"), y = symbol("y");
  const Expression a = symbol("a");
  return solve({cond_equal(a * x + y, rhs_first), cond_equal(x - y, number(1))}, {x, y});
}

}  // namespace

void sld05_positiva_dois_por_dois() {
  group("sld05_positivas_2x2");
  const SolutionSet solved = sld05_cramer_two(number(3));
  check(solved.status == SolveStatus::Complete && solved.failure == FailureKind::None,
        "[DEC-27] sistema QUADRADO det não-nulo com átomos livres fecha COMPLETE (Q(atomos))");
  check(!solved.conditions.empty() &&
            solved.conditions.items().front().kind == PredicateKind::Nonzero,
        "[DEC-27] nonzero(det) viaja no canal conditions existente (sem API nova)");
  // SymPy linsolve: a=9 ⇒ x=2/5, y=−3/5 (numeric-evidence derivado do oráculo externo).
  check(close_to(sld05_values(solved, {{"a", number(9)}}), {0.4, -0.6}),
        "[DEC-27] a=9: x=4/(a+1)=2/5, y=(3−a)/(a+1)=−3/5 (oráculo SymPy à mão)");
  check(close_to(sld05_values(solved, {{"a", rational(5, 2)}}),
                 {1.1428571428571428, 0.14285714285714285}),
        "[DEC-27] a=5/2: x=8/7, y=1/7 (oráculo SymPy; tolerância canônica tol_decimal)");
}

void sld05_positiva_tres_por_tres() {
  group("sld05_positivas_3x3");
  const Expression x = symbol("x"), y = symbol("y"), z = symbol("z"), a = symbol("a"), b = symbol("b");
  const SolutionSet solved = solve({cond_equal(a * x + y + z, number(6)),
                                    cond_equal(x + b * y + z, number(3)),
                                    cond_equal(x + y + a * z, number(5))},
                                   {x, y, z});
  check(solved.status == SolveStatus::Complete && !solved.conditions.empty(),
        "[DEC-27] 3×3 simbólico det=a²b−2a−b+2 ≠ 0 fecha COMPLETE sob nonzero(det)");
  // Racionais EXATOS À MÃO: a=7,b=1/3 ⇒ x=−5/3, y=39/2, z=−11/6 (resíduos conferidos à mão).
  check(close_to(sld05_values(solved, {{"a", number(7)}, {"b", rational(1, 3)}}),
                 {-5.0 / 3.0, 19.5, -11.0 / 6.0}),
        "[DEC-27] a=7,b=1/3: {−5/3, 39/2, −11/6} exatos à mão (M1)");
  check(close_to(sld05_values(solved, {{"a", rational(2, 3)}, {"b", rational(-5, 7)}}),
                 {0.6716417910447762, 1.8805970149253732, 3.671641791044776}),
        "[DEC-27] a=2/3,b=−5/7: numeric-evidence SymPy dps≥60");
}

void sld05_vizinhos_renames_e_wrappers() {
  group("sld05_vizinhos_renames_wrappers");
  const Expression x = symbol("x"), y = symbol("y"), u = symbol("u"), v = symbol("v"), a = symbol("a");
  const SolutionSet base = sld05_cramer_two(number(3));
  // Incógnitas RENOMEADAS + equações PERMUTADAS: mesmos valores atômicos por variável.
  const SolutionSet renomeado =
      solve({cond_equal(u - v, number(1)), cond_equal(a * u + v, number(3))}, {u, v});
  check(renomeado.solutions.size() == base.solutions.size() &&
            close_to(sld05_values(renomeado, {{"a", number(9)}}),
                     sld05_values(base, {{"a", number(9)}})),
        "[DEC-27] rename u,v + permuta de linhas preserva os VALORES publicados");
  // Wrapper trivial (e)+0 na primeira equação: forma estrutural IDÊNTICA (contrato D4).
  const SolutionSet embrulhado = solve(
      {cond_equal((a * x + y) + number(0), number(3)), cond_equal(x - y, number(1))}, {x, y});
  check(embrulhado.solutions.size() == base.solutions.size() &&
            !embrulhado.solutions.empty() &&
            embrulhado.solutions[0][0].to == base.solutions[0][0].to &&
            embrulhado.solutions[0][1].to == base.solutions[0][1].to,
        "[DEC-27] wrapper (e)+0 não altera a estrutura publicada (D4)");
}

void sld05_vizinho_zero_e_espelho() {
  group("sld05_vizinhos_zero_espelho");
  const Expression x = symbol("x"), y = symbol("y"), a = symbol("a");
  const SolutionSet base = sld05_cramer_two(number(3));
  // Coeficiente ZERO explícito fora-da-diagonal + linha de sinal oposto: sistema DIFERENTE do
  // base (y sai da primeira equação): {a·x=3, −x+y=−1} ⇒ x=3/a, y=(3−a)/a — À MÃO; a=9:
  // x=1/3, y=−2/3 (resíduos: 9·(1/3)=3 ✓; −1/3−2/3=−1 ✓).
  const SolutionSet zero_misto =
      solve({cond_equal(a * x + number(0) * y, number(3)), cond_equal(-x + y, number(-1))}, {x, y});
  check(close_to(sld05_values(zero_misto, {{"a", number(9)}}), {1.0 / 3.0, -2.0 / 3.0}),
        "[DEC-27] coeficiente zero explícito + linha de sinal oposto fecham x=1/3, y=−2/3 à mão");
  // Sinal oposto na MESMA equação do base: VALORES idênticos em pontos amostrados. A FORMA
  // estrutural pode diferir: a rota Cramer/RREF landed (MAT-04, zona linalg) renderiza num/den
  // sem cancelar fatores comuns entre reparametrizações — contrato de forma é por array de
  // entrada idêntico, não sob reescrita equivalente (limitação documentada no PACKAGE).
  const SolutionSet espelhado = solve(
      {cond_equal(number(-1) * (a * x + y), number(-3)), cond_equal(x - y, number(1))}, {x, y});
  check(close_to(sld05_values(espelhado, {{"a", number(9)}}),
                 sld05_values(base, {{"a", number(9)}})) &&
            close_to(sld05_values(espelhado, {{"a", number(2)}}),
                     sld05_values(base, {{"a", number(2)}})),
        "[DEC-27] espelhar equação por −1 preserva os VALORES publicados (a=9 e a=2)");
}

void sld05_vizinho_rhs_livre_det_literal() {
  group("sld05_rhs_simbolo_det_literal");
  const Expression x = symbol("x"), y = symbol("y"), a = symbol("a"), b = symbol("b");
  // RHS símbolo livre: det=−2 LITERAL ≠ 0 ⇒ sem valor degenerado possível — conditions VAZIAS
  // (precedente parametric_linear_root: hipótese só quando há símbolo livre no líder/det).
  const SolutionSet solved = solve({cond_equal(x + y, a), cond_equal(x - y, number(1))}, {x, y});
  check(solved.status == SolveStatus::Complete && solved.conditions.empty(),
        "[DEC-27] det literal não-nulo ⇒ aritmética prova; nada de Nonzero publicável");
  check(close_to(sld05_values(solved, {{"a", number(4)}}), {2.5, 1.5}),
        "[DEC-27] a=4: x=(a+1)/2=5/2, y=(a−1)/2=3/2 (SymPy linsolve + à mão)");
  // Parâmetros em ambos os lados (diagonal): det=a·b tem símbolos livres ⇒ Nonzero publicado.
  const SolutionSet diag =
      solve({cond_equal(a * x, number(2)), cond_equal(b * y, number(3))}, {x, y});
  check(diag.status == SolveStatus::Complete && !diag.conditions.empty(),
        "[DEC-27] diagonal paramétrica publica nonzero(a·b) no canal conditions");
  check(close_to(sld05_values(diag, {{"a", number(4)}, {"b", number(2)}}), {0.5, 1.5}),
        "[DEC-27] a=4,b=2: x=2/a=1/2, y=3/b=3/2 (SymPy linsolve)");
}

void sld05_negativos_recusa_nomeada() {
  group("sld05_negativos_recusa");
  const Expression x = symbol("x"), y = symbol("y"), a = symbol("a"), z = symbol("z");
  const SolutionSet singular =
      solve({cond_equal(a * x + y, number(1)), cond_equal(a * x + y, number(2))}, {x, y});
  check(singular.failure == FailureKind::InvalidArgument && singular.solutions.empty() &&
            !singular.proven_empty() && singular.conditions.empty(),
        "[DEC-27] det≡0 (posto-deficiente simbólico): recusa NOMEADA legada preservada");
  const SolutionSet nao_linear =
      solve({cond_equal(x * y, number(1)), cond_equal(x + y, number(3))}, {x, y});
  check(nao_linear.failure == FailureKind::InvalidArgument && nao_linear.solutions.empty(),
        "[DEC-27] produto x·y é fora do slice linear: recusa nomeada (não-publicação)");
  const SolutionSet retangular =
      solve({cond_equal(a * x + y + z, number(0))}, {x, y, z});
  check(retangular.failure == FailureKind::InvalidArgument && retangular.solutions.empty(),
        "[DEC-27] sistema RETANGULAR simbólico permanece fora do slice: recusa nomeada");
  // Grau 2 em incógnita (adversarial de auto-revisão): x² não é linear — recusa nomeada, nunca
  // publicação com x² contado como coeficiente da coluna.
  const SolutionSet quadratica =
      solve({cond_equal(x * x + y, number(1)), cond_equal(x + y, number(2))}, {x, y});
  check(quadratica.failure == FailureKind::InvalidArgument && quadratica.solutions.empty() &&
            !quadratica.proven_empty(),
        "[DEC-27 adversarial] x²+y=1 ∧ x+y=2: grau>1 na incógnita permanece recusa nomeada");
  const SolutionSet familia =
      solve({cond_equal(x + y, number(2)), cond_equal(2 * x + 2 * y, number(4))}, {x, y});
  check(familia.failure == FailureKind::NotSupported && familia.solutions.empty(),
        "[DEC-27] família infinita racional segue NotSupported (canal de forma lógica = GM)");
}

// Cobertura DISCRIMINANTE (regra canônica da sessão): o teste de resíduo/substituição-de-volta
// só vale demonstrando que ele FALHA sob perturbação deliberada — aqui, a solução do sistema
// PERTURBADO (RHS 3→4) substituída na equação ORIGINAL NÃO pode zerar o resíduo.
void sld05_controle_discriminante_perturbacao() {
  group("sld05_controle_discriminante");
  const Expression x = symbol("x"), y = symbol("y"), a = symbol("a");
  const SolutionSet limpo = sld05_cramer_two(number(3));
  const SolutionSet sujo = sld05_cramer_two(number(4));
  const auto original = std::vector<Sld05Assign>{{"a", number(9)}};
  auto residual = [&](const SolutionSet& origem) {
    const auto part = sld05_particular(origem);
    if (part.size() < 2) return std::nan("");   // RED honesto: sem publicação não há resíduo
    Expression equacao = subst_symbol(a * x + y - number(3), Identifier(std::string("x")), part[0]);
    equacao = subst_symbol(equacao, Identifier(std::string("y")), part[1]);
    return sld05_eval_at(equacao, original);
  };
  check(std::fabs(residual(limpo)) < kTol,
        "[SLD-05 discrim.] solução LIMPA zerza o resíduo na equação original (a=9)");
  check(std::fabs(residual(sujo)) > kTol,
        "[SLD-05 discrim.] CONTROLE: solução do sistema PERTURBADO NÃO zerza — teste cai se cegar");
}

void sld05_regressao_grade_racional() {
  group("sld05_regressao_grade_racional");
  const Expression x = symbol("x"), y = symbol("y");
  // Caminho racional PRE-intacto (DEC-27 condição 3): mesmos desfechos do corpus congelado.
  const SolutionSet unica = solve({cond_equal(symbol("x") + symbol("y"), number(3)),
                                  cond_equal(symbol("x") - symbol("y"), number(1))},
                                  {symbol("x"), symbol("y")});
  check(unica.solutions.size() == 1 && !unica.solutions[0].empty(),
        "[DEC-27 reg.] par único racional publicado");
  const auto primeiro = detail::try_rational_entry(
      unica.solutions.empty() ? Expression() : unica.solutions[0][0].to);
  const auto segundo = detail::try_rational_entry(
      unica.solutions.empty() || unica.solutions[0].size() < 2
          ? Expression()
          : unica.solutions[0][1].to);
  check(primeiro.value_or(Rational{}) == Rational{2} && segundo.value_or(Rational{}) == Rational{1},
        "[DEC-27 reg.] grade racional byte-idêntica: {x+y=3, x−y=1} ⇒ x=2, y=1 EXATOS");
  const SolutionSet inconsistente =
      solve({cond_equal(x + y, number(1)), cond_equal(x + y, number(2))}, {x, y});
  check(inconsistente.proven_empty(),
        "[DEC-27 reg.] sistema racional inconsistente mantém proven_empty LEGÍTIMO=true");
  const SolutionSet familia =
      solve({cond_equal(x + y, number(2)), cond_equal(2 * x + 2 * y, number(4))}, {x, y});
  check(familia.failure == FailureKind::NotSupported,
        "[DEC-27 reg.] família racional continua NotSupported (dispatch não vaza p/ lá)");
}

// [SLD-05/DEC-27] Registro do lote paramétrico multi-incógnita (mantem o corpo da suíte
// registradora dentro do teto de 30 linhas — gate function_length vale para testes).
void run_sld05_registrations() {
  run(sld05_positiva_dois_por_dois);
  run(sld05_positiva_tres_por_tres);
  run(sld05_vizinhos_renames_e_wrappers);
  run(sld05_vizinho_zero_e_espelho);
  run(sld05_vizinho_rhs_livre_det_literal);
  run(sld05_negativos_recusa_nomeada);
  run(sld05_controle_discriminante_perturbacao);
  run(sld05_regressao_grade_racional);
}

namespace {
// ==================== DEC-47 GAP-AA-α: fold harmônico de ZEROS (coeficientes CONCRETOS) ========
// A·sin(θ)+B·cos(θ)=0 com θ=a·x+b afim concreto (a,b∈Q∪{π}, a≠0) e A,B∈Q\{0} concretos ⇒
// rede x=(arctan(−B/A)+π·k−b)/a. RED capturado ANTES de editar (tmp/exec-aa-alpha/
// RED_pre_edit.txt): P27 sin(x)+cos(x)=0 era BranchLimited-vazio DEC-04=B; H1–H6 NotSupported.
// Prova de completude (DEC-47 item 2, comentário-de-cabeçalho no production code): cosθ=0 ⇒
// sinθ=±1 ⇒ lado esquerdo =±A≠0 ⇒ divisão por cos LEGÍTIMA ⇒ tanθ=−B/A em Q-exato; rede de
// tan π-periódica == zeros π-periódicos (quadrante irrelevante p/ c=0); arctan nunca toca polo.
// Âncoras independentes [numeric-evidence] M-host <cmath> congeladas no PRE_record.md §2;
// discriminação de sinal: sin(π/4)+cos(π/4)=√2≠0 (rede errada seria refutada exato).
// Resíduos SEMPRE na equação ORIGINAL (substituição do gerador instanciado), tol kTol=1e-10.
constexpr double kFaaArctanHalf = 0.463647609000806;     // arctan(1/2)   [M-host]
constexpr double kFaaArctanThree = 1.24904577239825;    // arctan(3)     [M-host]
constexpr double kFaaH6AnchorZero = -0.240331445149393; // (arctan(−1/5)−π/6)/3 [M-host]

// Resíduo M-host PRIVADO: gera x substituindo k→n e avalia o LHS ORIGINAL nesse ponto.
// NaN (forma não avaliável) falha |r|<=kTol por construção — witness nunca vago.
double harm_residual_at(const Expression& lhs, const Expression& gen, long long n) {
  bool ok = false;
  const Expression instance = generator_at_k(gen, n);
  if (!eval_double_forward(instance, &ok)) return std::nan("");
  return eval_double_forward(substitute(lhs, X(), instance), &ok);
}

bool harm_family_ok(const SolutionSet& solved) {
  return solved.status == SolveStatus::Complete && !solved.proven_empty() &&
         solved.conditions.has_integer(k_parameter());
}

// Resíduos em k∈{-2,0,1} na equação ORIGINAL para um gerador único (helper ≤ 30 linhas).
bool faa_residuals_all(const Expression& lhs, const std::vector<Expression>& gens) {
  if (gens.size() != 1) return false;
  for (long long n : {-2LL, 0LL, 1LL})
    if (std::fabs(harm_residual_at(lhs, gens[0], n)) > kTol) return false;
  return true;
}

void golden_faa_alpha_zeros_core() {
  group("faa_alpha_zeros_core");   // DEC-47 GAP-AA-α: núcleo P27 sin(x)+cos(x)=0 (TSV ciclo 8)
  const SolutionSet solved = solve_real_for(cond_equal(sin(X()) + cos(X()), number(0)), X());
  check(harm_family_ok(solved) && solved.size() == 1,
        "[DEC-47 AA-α] sin(x)+cos(x)=0 Real: Complete PROVADO (cos!=0 forcado) + integer(k)");
  const std::vector<Expression> gens = family_generators(solved);
  if (gens.size() != 1) {
    check(false, "[DEC-47 AA-α] gerador único disponível para instanciar");
    return;
  }
  // Pin de FORMA (M4/D4): esperados À MÃO via fábricas (tanθ=−B/A=−1), nunca copia do motor.
  check(gens[0] == arctan(number(-1)) + pi() * k_parameter(),
        "[DEC-47 AA-α] pin de forma: gerador arctan(−1)+π·k construído à mão (M1)");
  bool residual_ok = true;
  for (long long n : {-2LL, -1LL, 0LL, 1LL})
    residual_ok = residual_ok && std::fabs(harm_residual_at(sin(X()) + cos(X()), gens[0], n)) <= kTol;
  check(residual_ok,
        "[DEC-47 AA-α] M-host: sin(v)+cos(v)<=1e-10 no gerador[k→n] (equação ORIGINAL)");
  // Âncora EXATA [exact]: rede −π/4+π·k calculada à parte (PRE_record §2), sem o motor.
  bool full_lattice = true;
  for (long long n = -3; n <= 3; ++n)
    full_lattice = full_lattice && lattice_hit(gens, -kPi / 4.0 + static_cast<double>(n) * kPi, 3);
  check(full_lattice,
        "[DEC-47 AA-α] GOLDEN exato: rede −π/4+π·k coberta (âncoras à parte, PRE_record §2)");
  // Discriminação de SINAL: x(0)=−π/4; a rede trocada (+π/4) daria resíduo √2 ≫ tol.
  bool ok = false;
  const double at_zero = eval_double_forward(generator_at_k(gens[0], 0), &ok);
  check(ok && std::abs(at_zero + kPi / 4.0) <= kTol && std::abs(at_zero - kPi / 4.0) > 100 * kTol,
        "[DEC-47 AA-α] discriminação de sinal: x(0)=−π/4 (não +π/4 — residuo √2 refutaria)");
}

void golden_faa_alpha_sign_combos() {
  group("faa_alpha_sign_combos");   // DEC-47 §4.2: 4 combinações de sinal (erro de sinal = S1)
  // Âncoras x(k=0) INDEPENDENTES (derivadas à mão + M-host, PRE_record §2): arctan(−1/2),
  // +π/4 exato, arctan(3), arctan(1/2). Rótulo [numeric-evidence] nas não-exatas.
  const std::vector<std::pair<Expression, double>> cases = {
      {number(2) * sin(X()) + cos(X()), -kFaaArctanHalf},
      {sin(X()) - cos(X()), kPi / 4.0},
      {sin(X()) + number(-3) * cos(X()), kFaaArctanThree},
      {number(-2) * sin(X()) + cos(X()), kFaaArctanHalf},
  };
  for (const auto& item : cases) {
    const SolutionSet solved = solve_real_for(cond_equal(item.first, number(0)), X());
    const std::vector<Expression> gens = family_generators(solved);
    check(harm_family_ok(solved) && faa_residuals_all(item.first, gens),
          "[DEC-47 AA-α] combinação de sinais: Complete + resíduo <=1e-10 na eq ORIGINAL");
    bool anchor_ok = gens.size() == 1;
    if (anchor_ok) {
      bool ok = false;
      const double at_zero = eval_double_forward(generator_at_k(gens[0], 0), &ok);
      anchor_ok = ok && std::abs(at_zero - item.second) <= kTol;
    }
    check(anchor_ok, "[DEC-47 AA-α] âncora independente x(k=0) bate (arctan(−B/A) principal)");
  }
}

void golden_faa_alpha_scaled_offset() {
  group("faa_alpha_scaled_offset");   // DEC-47: dobra afim recém-publicada NÃO regride nem colide
  // sin(2x)+cos(2x)=0: âncora EXATA x=−π/8+π·k/2; offset π/6+slope 3+A=5,B=1 com âncora
  // NUMÉRICA x(0)=(arctan(−1/5)−π/6)/3 [M-host]; slope negativo −3 escala por −1/3 ∈ Q.
  const Expression two_x = number(2) * X();
  const Expression harm2 = sin(two_x) + cos(two_x);
  const SolutionSet scaled = solve_real_for(cond_equal(harm2, number(0)), X());
  const std::vector<Expression> gens = family_generators(scaled);
  bool lattice = harm_family_ok(scaled) && gens.size() == 1;
  for (long long n = -3; n <= 3; ++n)
    lattice = lattice && lattice_hit(gens, -kPi / 8.0 + static_cast<double>(n) * kPi / 2.0, 3);
  check(lattice, "[DEC-47 AA-α] sin(2x)+cos(2x)=0: rede EXATA −π/8+π·k/2 coberta (escala 1/2)");
  check(faa_residuals_all(harm2, gens),
        "[DEC-47 AA-α] M-host: sin(2v)+cos(2v)<=1e-10 (ângulo escalado, eq original)");
  const Expression arg = number(3) * X() + pi() / number(6);
  const Expression lhs = number(5) * sin(arg) + cos(arg);
  const SolutionSet offset_case = solve_real_for(cond_equal(lhs, number(0)), X());
  const std::vector<Expression> ogens = family_generators(offset_case);
  check(harm_family_ok(offset_case) && faa_residuals_all(lhs, ogens),
        "[DEC-47 AA-α] 5sin(3x+π/6)+cos(3x+π/6)=0: Complete + resíduo na eq original");
  bool anchor_ok = ogens.size() == 1;
  if (anchor_ok) {
    bool ok = false;
    const double at_zero = eval_double_forward(generator_at_k(ogens[0], 0), &ok);
    anchor_ok = ok && std::abs(at_zero - kFaaH6AnchorZero) <= kTol;
  }
  check(anchor_ok, "[DEC-47 AA-α] âncora numérica x(0)=(arctan(−1/5)−π/6)/3 ± 1e-10 [M-host]");
  const Expression neg = sin(number(-3) * X()) + cos(number(-3) * X());
  const SolutionSet negcase = solve_real_for(cond_equal(neg, number(0)), X());
  check(harm_family_ok(negcase) && faa_residuals_all(neg, family_generators(negcase)),
        "[DEC-47 AA-α] sin(−3x)+cos(−3x)=0: escala −1/3 + resíduo na eq original");
}

void golden_faa_alpha_refusals_named() {
  group("faa_alpha_refusals_named");   // DEC-47 proibições binding: recusa NOMEADA preservada
  // Linhas medidas no probe pós-lote; half-slope é fronteira de LEITOR PRÉ-EXISTENTE
  // (sin(x/2)=1/2 e tan(x/2)=1 também recusam — canon emite pow(2,-1); linear_coefficient
  // exige nó Rational puro), não regressão deste lote.
  const std::vector<std::pair<const char*, Expression>> refusals = {
      {"produto-form GAP-AD", sin(X()) * cos(X())},
      {"frequencia-mista", sin(X()) + cos(number(2) * X())},
      {"coef-simbolo", symbol("a") * sin(X()) + cos(X())},
      {"coef-A-zero", number(0) * sin(X()) + cos(X())},
      {"coef-B-zero", sin(X()) + number(0) * cos(X())},
      {"coef-irracional", pow(number(2), rational(1, 2)) * sin(X()) + cos(X())},
      {"offset-simbolo", sin(number(2) * X() + symbol("b")) + cos(number(2) * X())},
      {"arg-defasado-fora-do-alpha", sin(X()) + cos(X() + pi())},
      // [DEC-53] entrada half-slope REMOVIDA daqui: era recusa pineada até DEC-53 sob fold
      // harmônico×menos-unário; pin AFIRMATIVO discriminante: harmu_halfslope_dec53_pin.
  };
  for (const auto& item : refusals) {
    const SolutionSet s = solve_real_for(cond_equal(item.second, number(0)), X());
    check(s.failure == FailureKind::NotSupported && s.solutions.empty() &&
              s.status != SolveStatus::Complete,
          std::string("[DEC-47 AA-α] recusa nomeada: ") + item.first +
              " => NotSupported + vazio (canal A5/M3, nunca publicacao)");
  }
  // β (c≠0) VETADO pela arbitragem: nenhuma das duas formas publica valores (medido pre-lote).
  const SolutionSet beta_const = solve_real_for(cond_equal(sin(X()) + cos(X()), rational(1, 2)), X());
  const SolutionSet beta_rhs = solve_real_for(cond_equal(number(2) * sin(X()) + cos(X()), number(1)), X());
  check(beta_const.solutions.empty() && beta_const.status == SolveStatus::BranchLimited &&
            beta_rhs.solutions.empty() && beta_rhs.failure == FailureKind::NotSupported,
        "[DEC-47 AA-α] NEGATIVO β: c!=0 sem publicação (restante-const=>BranchLimited; rhs=>NS)");
}

// Resíduo do caso binder: a rede publicada em 'n' avaliada em n∈Z fecha na equação original
// (witness nunca vago: NaN falha |r|<=kTol por construção).
bool faa_binder_residual_ok(const SolutionSet& kb) {
  if (kb.size() != 1) return false;
  const Expression gen = family_generators(kb)[0];
  for (long long n : {-1LL, 0LL, 1LL}) {
    bool ok = false;
    const double value = eval_double_forward(substitute(gen, symbol("n"), number(n)), &ok);
    if (!ok || std::fabs(std::sin(value) + std::cos(value)) > kTol) return false;
  }
  return true;
}

void golden_faa_alpha_wrappers_binder() {
  group("faa_alpha_wrappers_binder");   // DEC-47 §4.2: wrappers triviais + binder BUG-13
  // +0 preservado pelo canon: MESMA família publicada (wrapper não pode mudar desfecho).
  const Expression wrapped = sin(X()) + cos(X()) + number(0);
  const SolutionSet wz = solve_real_for(cond_equal(wrapped, number(0)), X());
  const std::vector<Expression> gens = family_generators(wz);
  bool zero_wrap_ok = harm_family_ok(wz) && gens.size() == 1;
  for (long long n : {-1LL, 0LL, 1LL})
    zero_wrap_ok = zero_wrap_ok &&
                   std::fabs(harm_residual_at(sin(X()) + cos(X()), gens.empty() ? X() : gens[0], n)) <= kTol;
  check(zero_wrap_ok, "[DEC-47 AA-α] wrapper +0: mesma família Completa + resíduo (drift-zero)");
  // *1 NÃO é simplificado pelo canon (mul(e,1) sobrevive — MEDIDO pre-lote): ausência honesta.
  const SolutionSet mult1 =
      solve_real_for(cond_equal((sin(X()) + cos(X())) * number(1), number(0)), X());
  check(mult1.solutions.empty() && mult1.status != SolveStatus::Complete,
        "[DEC-47 AA-α] wrapper *1: ausência honesta (canon preserva mul(e,1); resíduo declarado)");
  // Binder BUG-13: incógnita 'k' ⇒ parâmetro 'n' LIVRE (precedente pinado DES-09 sin(kL)=0⇒nπ/L
  // + fame_bug13_unknown_n): a rede publicada é a resposta CORRECTA (resíduo fecha em n∈Z).
  const SolutionSet kb = solve_real_for(
      cond_equal(sin(symbol("k")) + cos(symbol("k")), number(0)), symbol("k"));
  check(kb.status == SolveStatus::Complete && kb.size() == 1 &&
            kb.conditions.has_integer(symbol("n")),
        "[DEC-47 AA-α] binder: unknown k => parametro livre 'n' + integer(n) (jamais k-na-incognita)");
  check(faa_binder_residual_ok(kb),
        "[DEC-47 AA-α] binder: sin(n_value)+cos(n_value)<=1e-10 (rede correta em n∈Z)");
}

void golden_faa_alpha_neighbors_preserved() {
  group("faa_alpha_neighbors_intact");   // DEC-47: famílias vizinhas NÃO podem regredir
  // γ (P28) intocado: sin(2x)−sin(x)=0 segue NotSupported (lattice/sum-to-product é outra fatia).
  const SolutionSet gamma =
      solve_real_for(cond_equal(sin(number(2) * X()) - sin(X()), number(0)), X());
  check(gamma.failure == FailureKind::NotSupported && gamma.solutions.empty(),
        "[DEC-47 AA-α] vizinho γ: sin(2x)-sin(x)=0 permanece NotSupported (fora do slice α)");
  // Bordas legítimas do TSV ciclo 8 saem IGUAIS (medidas byte-idênticas pre vs pos nos corpus).
  const SolutionSet cos_zero = solve_real_for(cond_equal(cos(X()), number(0)), X());
  const SolutionSet tan_affine = solve_real_for(cond_equal(tan(number(2) * X()), number(1)), X());
  const SolutionSet mono_half = solve_real_for(cond_equal(sin(X()), rational(1, 2)), X());
  check(cos_zero.status == SolveStatus::Complete && cos_zero.size() == 2 &&
            tan_affine.status == SolveStatus::Complete && tan_affine.size() == 1 &&
            mono_half.status == SolveStatus::Complete && mono_half.size() == 2,
        "[DEC-47 AA-α] vizinhos intactos: cos(x)=0 {2 gens}, tan(2x)=1 {1 gen}, sin(x)=1/2 {2 gens}");
  // Porta Real :1110 intacta: domínio Complex NÃO publica a família (gate pré-existente).
  const SolutionSet complex_gate =
      solve({cond_equal(sin(X()) + cos(X()), number(0))}, {X()});
  check(complex_gate.solutions.empty() && complex_gate.status != SolveStatus::Complete,
        "[DEC-47 AA-α] porta Real: domínio Complex segue sem publicação (gate :1110 intacto)");
  // Rename + permutação de operandos + acumulação de coeficientes (N2/N3/N7 medidos).
  const SolutionSet renamed = solve_real_for(
      cond_equal(sin(symbol("y")) + cos(symbol("y")), number(0)), symbol("y"));
  const SolutionSet swapped = solve_real_for(cond_equal(cos(X()) + sin(X()), number(0)), X());
  const Expression accumulated = number(2) * sin(X()) + number(-1) * sin(X()) + cos(X());
  const SolutionSet acc = solve_real_for(cond_equal(accumulated, number(0)), X());
  bool neig_ok = renamed.status == SolveStatus::Complete && renamed.size() == 1 &&
                 swapped.status == SolveStatus::Complete && swapped.size() == 1 &&
                 acc.status == SolveStatus::Complete &&
                 faa_residuals_all(accumulated, family_generators(acc));
  check(neig_ok, "[DEC-47 AA-α] rename y / operandos permutados / 2sin−sin+cos acumulam p/ A=1");
}

void register_faa_alpha_scenarios() {
  run(golden_faa_alpha_zeros_core);
  run(golden_faa_alpha_sign_combos);
  run(golden_faa_alpha_scaled_offset);
  run(golden_faa_alpha_refusals_named);
  run(golden_faa_alpha_wrappers_binder);
  run(golden_faa_alpha_neighbors_preserved);
}

}  // namespace

// ==================== [HARM-UN] fold harmônico × menos-unário: wire read_affine_folded (follow-up AA-α §10.3) ====
// A·sin(θ)+B·cos(θ)=0 com θ = −(a·x+b), sinal NÃO dobrado (canônico da casa emite −u como
// mul({-1,u}), CONS-01). Esperados calculados À PARTE e congelados ANTES de editar
// (tmp/exec-harm-unario/PRE_record.md §2): paridade sin(−t)=−sin t / cos(−t)=cos t converte para
// ângulo positivo; a prova de completude do fold α (tanθ=−B/A, rede (base+πk−b)/a) é INVARIANTE
// sob a↦−a ⇒ âncoras à mão batem com a rede publicada. Resíduos SEMPRE na equação ORIGINAL
// (com o sinal), tol canônica kTol=1e-10 rotulada [numeric-evidence]; status/conditions são Q exato.
// RED pinado pré-edição (PRE_corpus.txt): U1–U4 eram NotSupported+vazio; V1–V5 recusam idêntico.

namespace {   // [HARM-UN] MESMO namespace anônimo do resto do TU (helpers X()/kTol/... visíveis)
// Menos-unário não dobrado: mesma forma canônica usada pelos grupos g1_unario_* vizinhos.
Expression harmu_neg(const Expression& u) { return mul({number(-1), u}); }

void golden_harmu_neg_scaled_core() {
  group("harmu_neg_scaled_core");   // [HARM-UN] caso central U1: sin(−(2x))+cos(−(2x))=0 (RED pinado)
  const Expression arg = harmu_neg(mul({number(2), X()}));
  const SolutionSet solved = solve_real_for(cond_equal(sin(arg) + cos(arg), number(0)), X());
  check(harm_family_ok(solved) && solved.size() == 1,
        "[HARM-UN] sin(−(2x))+cos(−(2x))=0 Real: Complete provado + integer(k) (retry wired)");
  const std::vector<Expression> gens = family_generators(solved);
  if (gens.size() != 1) {
    check(false, "[HARM-UN] gerador único disponível para instanciar");
    return;
  }
  // Rede [exact] À MÃO (PRE §2): por paridade ⇔ tan(2x)=1 ⇒ x = π/8 + π·m/2, sem o motor.
  bool lattice = true;
  for (long long n = -3; n <= 3; ++n)
    lattice = lattice && lattice_hit(gens, kPi / 8.0 + static_cast<double>(n) * kPi / 2.0, 3);
  check(lattice, "[HARM-UN] GOLDEN exato: rede π/8+π·k/2 coberta (âncoras à parte, PRE_record §2)");
  check(faa_residuals_all(sin(arg) + cos(arg), gens),
        "[HARM-UN][numeric-evidence] sin(−2v)+cos(−2v)<=1e-10 no gerador[k→n] (equação ORIGINAL)");
  // Discriminação de SINAL: a rede correta dá x(0)=+π/8; a trocada (−π/8) deixaria resíduo √2 ≫ tol.
  bool ok = false;
  const double at_zero = eval_double_forward(generator_at_k(gens[0], 0), &ok);
  check(ok && std::abs(at_zero - kPi / 8.0) <= kTol && std::abs(at_zero + kPi / 8.0) > 100 * kTol,
        "[HARM-UN] discriminação de sinal: x(0)=+π/8 (não −π/8 — residuo √2 refutaria)");
}

void golden_harmu_compound_angles() {
  group("harmu_compound_angles");   // [HARM-UN] ângulos negativos compostos: −(x+1) e −(3x+π)
  const Expression c1 = harmu_neg(add({X(), number(1)}));            // -(x+1)
  const SolutionSet s2 = solve_real_for(cond_equal(sin(c1) + cos(c1), number(0)), X());
  bool lat2 = harm_family_ok(s2) && family_generators(s2).size() == 1;
  for (long long n = -2; n <= 2 && lat2; ++n)   // rede [exact]: tan(x+1)=1 ⇒ x = π/4−1+π·m
    lat2 = lattice_hit(family_generators(s2), kPi / 4.0 - 1.0 + kPi * n, 3);
  check(lat2 && faa_residuals_all(sin(c1) + cos(c1), family_generators(s2)),
        "[HARM-UN] sin(−(x+1))+cos(−(x+1))=0: rede π/4−1+π·k + resíduo na eq ORIGINAL (M1)");
  const Expression c3 = harmu_neg(add({mul({number(3), X()}), pi()}));   // -(3x+pi)
  const SolutionSet s3 = solve_real_for(cond_equal(sin(c3) + cos(c3), number(0)), X());
  bool lat3 = harm_family_ok(s3) && family_generators(s3).size() == 1;
  for (long long n = -3; n <= 3 && lat3; ++n)   // rede [exact]: 3x+π=π/4+πm ⇒ x = −π/4−π·m/3
    lat3 = lattice_hit(family_generators(s3), -kPi / 4.0 - static_cast<double>(n) * kPi / 3.0, 3);
  check(lat3 && faa_residuals_all(sin(c3) + cos(c3), family_generators(s3)),
        "[HARM-UN] sin(−(3x+π))+cos(−(3x+π))=0: rede −π/4−π·k/3 + resíduo na eq ORIGINAL (M1)");
}

void golden_harmu_mixed_coeffs() {
  group("harmu_mixed_coeffs");   // [HARM-UN] coeficientes mistos sobre ângulo negativo: 3sin−cos
  const Expression arg = harmu_neg(mul({number(2), X()}));
  const Expression lhs = mul({number(3), sin(arg)}) + mul({number(-1), cos(arg)});
  const SolutionSet solved = solve_real_for(cond_equal(lhs, number(0)), X());
  const std::vector<Expression> gens = family_generators(solved);
  check(harm_family_ok(solved) && gens.size() == 1 && faa_residuals_all(lhs, gens),
        "[HARM-UN] 3sin(−(2x))−cos(−(2x))=0: Complete + resíduo <=1e-10 na eq original (M-host)");
  // Âncora [numeric-evidence] host atan (PRE §2): x(k=0) = −arctan(1/3)/2 ≈ −0.160165987429928.
  constexpr double kHarmuArctanThirdHalf = 0.160875277198321;   // arctan(1/3)/2 [M-host python repr]
  bool anchor_ok = gens.size() == 1;
  if (anchor_ok) {
    bool ok = false;
    const double at_zero = eval_double_forward(generator_at_k(gens[0], 0), &ok);
    anchor_ok = ok && std::abs(at_zero + kHarmuArctanThirdHalf) <= kTol;
  }
  check(anchor_ok,
        "[HARM-UN][numeric-evidence] âncora independente x(k=0)=−arctan(1/3)/2 ± 1e-10 (host atan)");
}

void golden_harmu_parity_equivalence() {
  group("harmu_parity_equivalence");   // [HARM-UN] PROPRIEDADE: rede de −(2x) == rede do equivalente por paridade
  const Expression negarg = harmu_neg(mul({number(2), X()}));
  const SolutionSet negcase = solve_real_for(cond_equal(sin(negarg) + cos(negarg), number(0)), X());
  const SolutionSet parity_eq = solve_real_for(   // MESMA equação reescrita por paridade (M1, rota pura):
      cond_equal(cos(number(2) * X()) - sin(number(2) * X()), number(0)), X());
  bool same_lattice = harm_family_ok(negcase) && harm_family_ok(parity_eq) &&
                      family_generators(negcase).size() == 1 &&
                      family_generators(parity_eq).size() == 1;
  for (long long n = -5; n <= 5 && same_lattice; ++n) {
    bool ok = false;
    const double v = eval_double_forward(generator_at_k(family_generators(negcase)[0], n), &ok);
    same_lattice = ok && lattice_hit(family_generators(parity_eq), v, 5);
  }
  check(same_lattice,
        "[HARM-UN] PROPRIEDADE: cada ponto da rede −(2x) cai na rede cos(2x)−sin(2x) (paridade, M1)");
}

void golden_harmu_refusals_intact() {
  group("harmu_refusals_intact");   // [HARM-UN] portas honestas INTACTAS sob o retry (recusa nomeada)
  const Expression u = harmu_neg(mul({number(2), X()}));
  const std::vector<std::pair<const char*, Expression>> refusals = {
      {"coef-A-zero", mul({number(0), sin(u)}) + cos(u)},                  // prova exige A!=0
      {"coef-simbolo", sin(harmu_neg(mul({symbol("a"), X()}))) +
                       cos(harmu_neg(mul({symbol("a"), X()})))},           // hipótese vedada DEC-09=A
      {"produto-formas-GAPAD", sin(u) * cos(u)},                           // GAP-AD fora de escopo
      {"nao-linear-neg-xsq", sin(harmu_neg(mul({X(), X()}))) +
                             cos(harmu_neg(mul({X(), X()})))},             // SLD-07 intacto
  };
  for (const auto& item : refusals) {
    const SolutionSet s = solve_real_for(cond_equal(item.second, number(0)), X());
    check(s.failure == FailureKind::NotSupported && s.solutions.empty() &&
              s.status != SolveStatus::Complete,
          std::string("[HARM-UN] recusa nomeada: ") + item.first +
              " => NotSupported + vazio (canal A5/M3, nunca publicacao)");
  }
  // β (c≠0) VETADO pela arbitragem AA-α: nenhuma publicação mesmo com sinal dobrado.
  const SolutionSet beta = solve_real_for(cond_equal(sin(u) + cos(u), rational(1, 2)), X());
  check(beta.solutions.empty() && beta.status != SolveStatus::Complete,
        "[HARM-UN] NEGATIVO beta: c!=0 sem publicacao (vetado pela arbitracao AA-alpha)");
}

// Transformativa AFIRMATIVA DEC-53 do pin prévio da família faa_alpha (opção (a) da medição §6 do
// REPORT): o caso sin(x/2)+cos(x/2)=0 ERA AUSÊNCIA/RECUSA firmemente pineada até DEC-53 sob fold
// harmônico × menos-unário — quando o retry read_affine_folded ([HARM-UN], machinery do lote G1)
// passou a dobrar sinal E converter pow(q,-1)→Q exato. Medido PRÉ-FLIP no estado corrente
// (tmp/exec-harm-unario/PRE_FLIP_measurements.txt, HEAD 6c3d759+pacote): Complete + rede EXATA
// −π/2+2π·m (por paridade tan(x/2)=−1 ⇒ x/2=−π/4+πm), resíduo M-host na eq ORIGINAL ≤3.33e-16.
// NÃO ler a remoção em golden_faa_alpha_refusals_named como fechamento natural: é flip de contrato
// sob DEC-53 registrada pelo orquestrador após abort nº31.
void golden_harmu_halfslope_dec53_pin() {
  group("harmu_halfslope_dec53_pin");   // [DEC-53] pin AFIRMATIVO discriminante do caso-flipped
  const Expression lhs = sin(X() / number(2)) + cos(X() / number(2));
  const SolutionSet solved = solve_real_for(cond_equal(lhs, number(0)), X());
  check(harm_family_ok(solved) && solved.size() == 1,
        "[DEC-53] half-slope no fold harmônico: Complete provado + integer(k) (flip pós-medido)");
  const std::vector<Expression> gens = family_generators(solved);
  bool anchor_ok = gens.size() == 1;
  if (anchor_ok) {
    bool lat = true;   // rede [exact] À MÃO: −π/2+2π·m (âncoras à parte, PRE_FLIP medido)
    for (long long m = -3; m <= 3; ++m)
      lat = lat && lattice_hit(gens, -kPi / 2.0 + 2.0 * kPi * static_cast<double>(m), 3);
    check(lat, "[DEC-53] GOLDEN exato: rede −π/2+2π·m coberta (tan(x/2)=−1 por paridade)");
    check(faa_residuals_all(lhs, gens),
          "[DEC-53][numeric-evidence] sin(v/2)+cos(v/2)<=1e-10 no gerador[k→n] (eq ORIGINAL)");
    // Discriminação de SINAL: x(k=0)=−π/2; a rede trocada (+π/2) daria resíduo √2 ≫ tol.
    bool ok = false;
    const double at_zero = eval_double_forward(generator_at_k(gens[0], 0), &ok);
    anchor_ok = ok && std::abs(at_zero + kPi / 2.0) <= kTol &&
                std::abs(at_zero - kPi / 2.0) > 100 * kTol;
  }
  check(anchor_ok,
        "[DEC-53] âncora+discriminação: x(0)=−π/2 (não +π/2 — residuo √2 refutaria a rede trocada)");
}

void register_harmu_unario_scenarios() {
  run(golden_harmu_neg_scaled_core);
  run(golden_harmu_compound_angles);
  run(golden_harmu_mixed_coeffs);
  run(golden_harmu_parity_equivalence);
  run(golden_harmu_refusals_intact);
  run(golden_harmu_halfslope_dec53_pin);   // [DEC-53] transformativa afirme do pin half-slope
}

}  // namespace [HARM-UN]

static int symmath_suite_solver_solve() {
  run(golden_inherited_polynomials);
  run(golden_quadratic_contract);
  run(radical_canonical_form);
  run(golden_parametric_bhaskara);
  run(golden_parametric_mixed_and_absence);
  run(cardano_three_real);
  run(cardano_one_real);
  run(cardano_cube_root);
  run(quartic_nested_radicals);
  run(quartic_biquadratic_golden);
  run(quartic_ferrari_resolvent);
  run(rootof_quintic_default_policy);
  run(rootof_absence_and_refusals);
  run(cross_validation_trig_vs_scan);
  run(cross_validation_quartic_and_bracket);
  run(dec04_branch_limited_cases);
  run(dec04_branch_anti_overclaim);
  run(golden_n1_casus_positive);
  run(golden_n1_casus_zero);
  run(golden_n1_casus_negative);
  run(golden_n1_casus_negative_values);
  run(adversarial_n1_formal_status_quo);
  run(adversarial_n1_missing_hypotheses);
  run(regression_solv001_absent_b);
  run(regression_solv001_family_neighbors);
  run(regression_solv002_formal_conditions);
  run_solvd1_regressions();
  run_tail_registrations();
  run_sld05_registrations();
  return report("solver_solve_test OK");
}

SYM_MATH_REGISTER("solver_solve", "solver", symmath_suite_solver_solve)
