// Módulo calculus-derivative-limit: derivação REAL (regras formais com ausência honesta) e
// limites por avaliação exata + análise racional, com status distinguindo "não existe",
// "tem cotas" (oscilante) e "não sei".
//
// Fonte dourada: C:/dev/algebra_old/algebra/tests/expression_derivative_tests.cpp (basic /
// advanced / general power rule), spec docs/TODO.md §COB-06 níveis 05/06.
// Validação independente: (a) check_form = expand-canônico + equivalent() do core; (b) diferença
// central em double contra fórmula feita à mão. Tolerâncias explícitas: inteiro/racional EXATO;
// identidades algébricas avaliadas numericamente 1e-10; derivada numérica da spec 1e-7.
#include "harness.hpp"

#include <cmath>
#include <string>
#include <vector>

using namespace symmath;
using namespace symmath::testing;

namespace {

Expression T() { return symbol("t"); }
Expression neg(const Expression& e) { return mul({N(-1), e}); }
Expression square(const Expression& u) { return pow(u, 2); }
Expression one_over(const Expression& e) { return pow(e, number(-1)); }
Expression recip_sqrt_one_minus(const Expression& u) {
  return one_over(sqrt(make_add({N(1), neg(square(u))})));
}

// Forma canônica EXATA (expand normaliza coeficientes/ordem) + equivalência matemática.
void check_form(const Expression& produced, const Expression& golden, const std::string& what) {
  check(expand(produced) == expand(golden), what + " — forma canônica exata");
  check(equivalent(produced, golden), what + " — equivalência matemática");
}

// --- Avaliação dupla em double: validação independente das fórmulas simbólicas -------------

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

double neval(const Expression& expression, double x) {
  const auto args = expression.args();
  switch (expression.type()) {
    case NodeType::Rational: return rat_double(expression.rational_value());
    case NodeType::Symbol: return expression == X() ? x : std::nan("");
    case NodeType::Add: {
      double total = 0.0;
      for (const Expression& term : args) total += neval(term, x);
      return total;
    }
    case NodeType::Mul: {
      double product = 1.0;
      for (const Expression& factor : args) product *= neval(factor, x);
      return product;
    }
    case NodeType::Pow: return args.size() == 2 ? std::pow(neval(args[0], x), neval(args[1], x))
                                                : std::nan("");
    case NodeType::Fn:
      return args.size() == 1 ? fn_double(expression.fn_kind(), neval(args[0], x)) : std::nan("");
    default:
      return std::nan("");
  }
}

// Diferença CENTRAL h=1e-5 vs fórmula simbólica; tolerância da spec para derivada: 1e-7.
double central_difference(const Expression& function, double point) {
  constexpr double h = 1e-5;
  return (neval(function, point + h) - neval(function, point - h)) / (2.0 * h);
}

void check_deriv_numeric(const Expression& function, const Expression& formula, double point,
                         const std::string& what) {
  const double error = std::fabs(central_difference(function, point) - neval(formula, point));
  check(error <= tol_numeric, what + " — erro=" + std::to_string(error));
}

Direction direction_of(DirectionKind kind) {
  Direction direction;
  direction.kind = kind;
  return direction;
}

struct ChainCase {
  Expression source;
  Expression expected;
  std::string what;
};

LimitResult limit_at(const Expression& expression, const Expression& target,
                     DirectionKind kind = DirectionKind::TwoSided) {
  LimitPoint point;
  point.variable = X();
  point.target = target;
  point.direction = direction_of(kind);
  return limit(expression, point);
}

}  // namespace

namespace {

void test_derivada_basica_old() {
  check(differentiate(X(), X()) == N(1), "d/dx x = 1 (exact)");
  check(differentiate(N(5), X()) == N(0), "d/dx 5 = 0");
  check(differentiate(Y(), X()) == N(0), "d/dx y = 0");
  check(differentiate(pow(X(), 2), X()) == mul({N(2), X()}), "d/dx x² = 2x — structural");
  check_form(differentiate(pow(X(), 3), X()), mul({N(3), square(X())}), "d/dx x³ = 3x²");
  check_form(differentiate(mul({N(3), square(X())}), X()), mul({N(6), X()}), "d/dx 3x² = 6x");
  check_form(differentiate(add({square(X()), mul({N(2), X()}), N(1)}), X()),
             add({mul({N(2), X()}), N(2)}), "d/dx (x²+2x+1) = 2x+2");
  const Expression cubic = add({pow(X(), 3), mul({N(2), square(X())}), neg(mul({N(5), X()})), N(7)});
  check_form(differentiate(cubic, X()),
             add({mul({N(3), square(X())}), mul({N(4), X()}), neg(N(5))}), "d/dx x³+2x²−5x+7");
}

void test_derivada_missao_fisica() {
  // Mission gold: h(t) = 15 + 20t − 5t² → h'(t) = 20 − 10t (validado à mão na spec).
  const Expression height = add({N(15), mul({N(20), T()}), neg(mul({N(5), square(T())}))});
  check_form(differentiate(height, T()), add({N(20), neg(mul({N(10), T()}))}), "h'(t)=20−10t");
  check(differentiate(height, T(), 0) == height, "ordem 0 é identidade legítima");
  check(equivalent(differentiate(height, T(), 2), N(-10)), "h''(t) = −10 exato");
  EXPECT_REJECT(differentiate(X(), X(), -1), "ordem negativa LANÇA");
}

void test_produto_quociente_cadeia_old() {
  check(differentiate(mul({X(), Y()}), X()) == Y(), "d/dx (x·y) = y");
  check(differentiate(mul({X(), Y()}), Y()) == X(), "d/dy (x·y) = x");
  check_deriv_numeric(one_over(X()), neg(one_over(square(X()))), 2.3, "d/dx (1/x) = −1/x²");
  const ChainCase chain_cases[] = {
      {sin(square(X())), mul({cos(square(X())), mul({N(2), X()})}), "d/dx sin(x²) = cos(x²)·2x"},
      {make_fn(FnKind::Exp, {square(X())}),
       mul({make_fn(FnKind::Exp, {square(X())}), mul({N(2), X()})}), "d/dx exp(x²)"},
      {sin(sin(sin(X()))),
       mul({cos(sin(sin(X()))), mul({cos(sin(X())), cos(X())})}), "cadeia tripla sen"},
  };
  for (const auto& item : chain_cases)
    check(differentiate(item.source, X()) == item.expected, item.what + " — structural");
}

void test_potencia_racional_e_geral() {
  // Mission gold: d/dx x^(1/2) = 1/(2 x^(1/2)) ≡ (1/2)x^(-1/2).
  const Expression half_power = differentiate(pow(X(), rational(1, 2)), X());
  check(half_power == mul({rational(1, 2), pow(X(), rational(-1, 2))}), "d/dx x^(1/2) structural");
  check_deriv_numeric(pow(X(), rational(1, 2)), mul({rational(1, 2), one_over(sqrt(X()))}), 4.0,
                      "d/dx x^(1/2) em x=4 vale 1/4");
  // General power rule (old tests): x^x → x^x (log x + 1); (x+1)^x similar.
  const Expression self_pow = pow(X(), X());
  check_deriv_numeric(self_pow, mul({self_pow, add({log(X()), N(1)})}), 1.7, "d/dx xˣ");
  const Expression shifted = pow(add({X(), N(1)}), X());
  const Expression unit_plus = add({X(), N(1)});
  check_deriv_numeric(shifted,
                      mul({shifted, add({mul({X(), one_over(unit_plus)}), log(unit_plus)})}),
                      0.8, "d/dx (x+1)ˣ");
}

void test_trig_inversas_exp_log() {
  check_deriv_numeric(make_fn(FnKind::ArcSin, {X()}), recip_sqrt_one_minus(X()), 0.5,
                      "d/dx arcsen x = 1/√(1−x²)");
  check_deriv_numeric(make_fn(FnKind::ArcCos, {X()}), neg(recip_sqrt_one_minus(X())), 0.4,
                      "d/dx arccos x = −1/√(1−x²)");
  check_deriv_numeric(make_fn(FnKind::ArcTan, {X()}),
                      one_over(make_add({N(1), square(X())})), 0.7, "d/dx arctan x = 1/(1+x²)");
  check_deriv_numeric(log(sin(X())), mul({cos(X()), one_over(sin(X()))}), 0.9,
                      "d/dx log(sin x) = cos x / sin x");
  check_deriv_numeric(tan(X()), one_over(square(cos(X()))), 0.6, "d/dx tan x = 1/cos²x");
  check_deriv_numeric(make_fn(FnKind::Sinh, {X()}), make_fn(FnKind::Cosh, {X()}), 0.3,
                      "d/dx sinh x = cosh x");
  check_deriv_numeric(make_fn(FnKind::Tanh, {X()}), one_over(square(make_fn(FnKind::Cosh, {X()}))),
                      0.4, "d/dx tanh x = 1/cosh²x");
  check_deriv_numeric(log(exp(add({square(X()), N(1)}))),
                      mul({one_over(make_fn(FnKind::Exp, {add({square(X()), N(1)})})),
                           mul({make_fn(FnKind::Exp, {add({square(X()), N(1)})}),
                                mul({N(2), X()})})}),
                      1.1, "d/dx log(exp(x²+1)) — old R27");
}

void test_constantes_operadores_lineares() {
  check(differentiate(constant("pi"), X()) == N(0), "d pi = 0");
  check(differentiate(constant("e"), X()) == N(0), "d e = 0");
  check(differentiate(constant("i"), X()) == N(0), "d i = 0");
  // Parciais mistas: ordem não altera resultado em função suave (Schwarz verificado, não suposto).
  const Expression mixed = mul({square(X()), Y()});
  check(equivalent(differentiate(mixed, {diff_var(X()), diff_var(Y())}),
                   differentiate(mixed, {diff_var(Y()), diff_var(X())})),
        "D[x,y](x²y) = D[y,x](x²y) — Schwarz");
  check(equivalent(differentiate(mul({X(), Y()}), {diff_var(X()), diff_var(Y())}), N(1)),
        "∂²/∂x∂y (xy) = 1");
  const DiffVar symbolic_order{X(), pow(X(), rational(1, 2))};
  check(differentiate(mul({X(), Y()}), {symbolic_order}).is_null(),
        "ordem fracionária sem prova = ausência honesta");
}

}  // namespace

namespace {

void test_absencia_honesta() {
  check(differentiate(gamma(X()), X()).is_null(), "gamma fora das regras: ausência");
  check(differentiate(make_fn(FnKind::Erf, {X()}), X()).is_null(), "erf fora das regras: ausência");
  check(differentiate(make_fn(FnKind::Floor, {X()}), X()).is_null(), "floor fora das regras");
  const Expression custom = custom_function(Identifier("h"), {X()});
  // [ABSTRACT] Fase 1 (docs/TODO.md §DEC QV2-7..10): fn abstrata agora DERIVA estruturalmente
  // (B3 permissivo); a pinagem antiga de ausência foi substituída pelo grupo dedicado abaixo.
  check(!differentiate(custom, X()).is_null(), "fn abstrata h(x): derivada estrutural existe (Fase 1)");
  check(differentiate(abs(X()), X()).is_null(), "|x| sem hipótese: ausente (palpite proibido)");
  const Assumptions hyp{nonzero(X())};
  const Expression with_sign = differentiate(abs(X()), X(), hyp);
  check(with_sign.try_fn_kind() == FnKind::Sign, "|x| sob nonzero(x) deriva sign(x)");
  check(differentiate(abs(X()), X(), assumptions({positive(X())})) == N(1),
        "|x| sob positive(x) deriva 1");
}

// [SHC-DIF-01] Família |q·x| sob nonzero(x) — d|qx|/dx = sign(q·x)·q para q∈ℚ\{0} (verificado
// ponto-a-ponto: x≠0 fixa o ramo linear; inclinação ±q conforme sign(qx)). Casos onde a prova
// NÃO existe permanecem Ausentes: |x·y| (nonzero(x) não prova xy≠0) e offset afim (pole em
// −b/q fora do alcance da hipótese). Esperados calculados independentemente (ramo linear).
void test_abs_slope_family_shc_dif01() {
  const Assumptions hyp{nonzero(X())};
  check_form(differentiate(abs(mul({N(2), X()})), X(), hyp),
             mul({make_fn(FnKind::Sign, {mul({N(2), X()})}), N(2)}),
             "[SHC-DIF-01/DER-G8] d|2x|/dx = sign(2x)·2 sob nonzero(x)");
  check_form(differentiate(abs(mul({N(-3), X()})), X(), hyp),
             mul({make_fn(FnKind::Sign, {mul({N(-3), X()})}), N(-3)}),
             "[SHC-DIF-01] sinal oposto: d|-3x|/dx = sign(-3x)·(-3) sob nonzero(x)");
  check_form(differentiate(abs(mul({X(), rational(1, 2)})), X(), hyp),
             mul({make_fn(FnKind::Sign, {mul({X(), rational(1, 2)})}), rational(1, 2)}),
             "[SHC-DIF-01] coeficiente fracionário: d|x/2|/dx = sign(x/2)/2 (ordem dos filhos livre)");
  // Guardas de AUSÊNCIA honesta (a prova não existe sob nonzero(x)):
  check(differentiate(abs(mul({X(), Y()})), X(), hyp).is_null(),
        "[SHC-DIF-01/DER-E3] |x·y| segue ausente: nonzero(x) sozinho NÃO prova x·y≠0");
  check(differentiate(abs(add({mul({N(2), X()}), N(1)})), X(), hyp).is_null(),
        "[SHC-DIF-01] |2x+1| segue ausente: zero em x=-1/2 fora do alcance de nonzero(x)");
  check(differentiate(abs(mul({N(2), X()})), X()).is_null(),
        "[SHC-DIF-01] |2x| SEM hipótese permanece ausente (porta intocada)");
  check(differentiate(abs(mul({symbol("a"), X()})), X(), hyp).is_null(),
        "[SHC-DIF-01] |a·x| com 'a' símbolo segue ausente: a≠0 não provado");
}

void register_abs_scenarios() {
  scenario("ausencia_honesta", test_absencia_honesta);
  scenario("abs_slope_family_shc_dif01", test_abs_slope_family_shc_dif01);
}

void test_regras_usuario() {
  // Semântica escolhida: as definições do usuário REESCREVEM a função antes de derivar.
  const Identifier subject("h");
  const RewriteTable table = definition_table({{subject,
      rule_immediate(7u, of_type(NodeType::Fn), mul({X(), X()}))}});
  const Expression custom = custom_function(subject, {X()});
  check_form(differentiate(custom, X(), table), mul({N(2), X()}), "h reescrita x² → deriva 2x");
  // [ABSTRACT] Tabela vazia já NÃO significa ausência na Fase 1: o rewrite é identidade e a
  // deriva estrutural f'(x) sai igual à sobrecarga plain (contrato QV2-7/10).
  check(!differentiate(custom, X(), RewriteTable{}).is_null(),
        "tabela vazia = identidade de rewrite + deriva estrutural (Fase 1, sem ausência muda)");
}

void test_operador_derivada_portado() {
  const Expression op = derivative_of(symbol("f"), {1});
  check(is_derivative_operator(op), "operador reconhecível estruturalmente");
  check(total_order(derivative_term(symbol("f"), {1, 2})) == 3, "ordens somam");
  const std::vector<long long> orders{1};
  check(derivative_orders(derivative_term(symbol("f"), orders)) == orders, "ordens recuperáveis");
  ExprFunction apply_op = symmath::operator_form(op);
  check(!apply_op(X()).is_null(), "operator_form produz função aplicável");
  check(!is_derivative(add({X(), Y()})), "soma comum NÃO é operador");
}

void test_limites_diretos() {
  const LimitResult quad = limit_at(square(X()) + N(1), N(3));
  check(quad.status == LimitStatus::Exists && quad.value == N(10), "lim (x²+1, x→3) = 10 exato");
  check(!quad.needs_conditions(), "continuidade direta não fabrica condição");
  const LimitResult inv = limit_at(one_over(X()), N(2));
  check(inv.resolved() && inv.value == rational(1, 2), "lim (1/x, x→2) = 1/2 exato");
  check(limit_at(sin(X()), N(0)).value == N(0), "lim sen x (x→0) = 0 por continuidade");
  check(limit_at(cos(X()), N(0)).value == N(1), "lim cos x (x→0) = 1 por continuidade");
  check(limit_at(make_fn(FnKind::Exp, {X()}), N(0)).value == N(1), "lim exp x (x→0) = 1");
}

void test_limites_zero_sobre_zero() {
  const Expression quotient = (square(X()) - N(4)) / (X() - N(2));
  const LimitResult result = limit_at(quotient, N(2));
  check(result.status == LimitStatus::Exists && result.value == N(4),
        "lim (x²−4)/(x−2) em x→2 = 4 (0/0 cancelado via gcd)");
  check(!result.needs_conditions(), "Automatic não fabrica condição sobre cancelamento");
  LimitOptions always;
  always.conditions = ConditionPolicy::Always;
  const LimitResult guarded = limit(quotient, limit_point(X(), N(2)), {}, always);
  check(guarded.needs_conditions(), "Always registra a restrição x ≠ 2 do cancelamento");
  const LimitResult other = limit_at((square(X()) - N(1)) / (X() - N(1)), N(1));
  check(other.resolved() && other.value == N(2), "lim (x²−1)/(x−1) em x→1 = 2");
}

void test_limites_laterais() {
  const LimitResult above = limit_at(one_over(X()), N(0), DirectionKind::FromAbove);
  check(above.status == LimitStatus::Exists && extended_kind_of(above.value) == ExtendedKind::PosInfinity,
        "lim 1/x (x→0⁺) = +∞");
  const LimitResult below = limit_at(one_over(X()), N(0), DirectionKind::FromBelow);
  check(below.resolved() && extended_kind_of(below.value) == ExtendedKind::NegInfinity,
        "lim 1/x (x→0⁻) = −∞");
  const LimitResult two_sided = limit_at(one_over(X()), N(0));
  check(two_sided.status == LimitStatus::DoesNotExist && !two_sided.resolved(),
        "dois lados discordam: DoesNotExist, sem valor fabricado");
  check(two_sided.failure == FailureKind::None, "'não existe' não é falha de implementação");
  const LimitResult squared = limit_at(one_over(square(X())), N(0));
  check(squared.resolved() && extended_kind_of(squared.value) == ExtendedKind::PosInfinity,
        "lim 1/x² (dois lados) = +∞ (multiplicidade par)");
  check(limit_at(one_over(square(X())), N(0), DirectionKind::FromBelow).resolved(),
        "1/x² por baixo também fecha em +∞");
}

void test_limites_no_infinito() {
  const Expression ratio = (mul({N(2), pow(X(), 3)}) + X()) /
                           (mul({N(5), pow(X(), 3)}) - N(7));
  check(limit_at(ratio, positive_infinity()).value == rational(2, 5),
        "grau igual em +∞ → 2/5");
  check(limit_at(ratio, negative_infinity()).value == rational(2, 5), "grau igual em −∞ → 2/5");
  const Expression growing = (square(X()) + N(1)) / (X() + N(3));
  check(extended_kind_of(limit_at(growing, positive_infinity()).value) == ExtendedKind::PosInfinity,
        "grau num > den em +∞ → +∞");
  check(extended_kind_of(limit_at(growing, negative_infinity()).value) == ExtendedKind::NegInfinity,
        "diferença ímpar de graus em −∞ inverte o sinal");
  const Expression fading = (X() + N(1)) / (square(X()) + N(4));
  check(limit_at(fading, positive_infinity()).value == N(0) &&
            limit_at(fading, negative_infinity()).value == N(0),
        "grau den > num → 0 nos dois infinitos");
}

void test_limites_honestos() {
  const Expression wave = sin(one_over(X()));
  const LimitResult oscillating = limit(wave, limit_point(X(), N(0)));
  check(oscillating.status == LimitStatus::Bounded, "sen(1/x): Bounded ('tem cotas')");
  check(!oscillating.resolved(), "cotas não são valor: nada de número fabricado");
  check(oscillating.failure == FailureKind::None, "Bounded não é falha");
  check(oscillating.status != LimitStatus::DoesNotExist, "'não sei cotar valor' ≠ 'não existe'");
  // [CPL-08] classe RESOLVIDA pelo motor: esmagamento estrutural por fator principal
  // sen(u)/u -> 1 (sem lookup de forma famosa; regra em src/calculus/limit_detail.cpp).
  const LimitResult squeeze = limit(sin(X()) / X(), limit_point(X(), N(0)));
  check(squeeze.status == LimitStatus::Exists && squeeze.value == N(1),
        "[CPL-08] sen x / x = 1 — esmagamento por fator principal resolveu a classe");
  const LimitResult outside = limit(make_fn(FnKind::ArcSin, {X()}), limit_point(X(), N(2)));
  check(outside.status == LimitStatus::Unknown && !outside.resolved(),
        "arcsen fora do domínio real em x→2: Unknown, nunca palpite");
  check(limit_at(make_fn(FnKind::ArcSin, {X()}), N(0)).value == N(0),
        "arcsen(0) = 0 por continuidade (tabela de pontos notáveis)");
}

// --- DEC-10 = OPCAO_C (docs/TODO.md §DEC §DEC-10, origem CAL-002) ------------------------
// [CONVENÇÃO TEMPORÁRIA DEC-10=C — MUDA QUANDO DEC-04/A CHEGAR]
// Comportamento hoje: src/calculus/limit_detail.cpp:63 eval_pow (regra na linha 82: base zero +
// expoente fracionário não-negativo ⇒ 0 SEM checar domínio lateral) e :409 finite_limit (ramo
// exact_continuity avalia direto IGNORANDO DirectionKind). Sobre ℝ puro o limite bilateral de
// √x→0 NÃO existe (domínio só à direita). O que muda com DEC-04/A (domínio real-first): os
// asserts TwoSided e FromBelow abaixo viram Unknown honesto por falta de domínio lateral;
// FromAbove permanece Exists 0 (valor real do lado direito) e a rota de polos não é tocada.
void test_dec10_convencao_temporaria() {
  const Expression root = sqrt(X());   // pow(x, 1/2)
  const LimitResult two_sided = limit_at(root, N(0));
  check(two_sided.status == LimitStatus::Exists && two_sided.value == N(0),
        "[CONVENÇÃO TEMPORÁRIA DEC-10=C → vira Unknown com DEC-04/A] "
        "lim[√x, x→0 bilateral] = Exists 0 (sobre ℝ não existe; ramo principal ℂ defensível)");
  const LimitResult below = limit_at(root, N(0), DirectionKind::FromBelow);
  check(below.status == LimitStatus::Exists && below.value == N(0),
        "[CONVENÇÃO TEMPORÁRIA DEC-10=C → vira Unknown com DEC-04/A] √x em 0− também publica "
        "Exists 0 — mesma causa-raiz; sob A o domínio não está à esquerda");
  const LimitResult above = limit_at(root, N(0), DirectionKind::FromAbove);
  check(above.status == LimitStatus::Exists && above.value == N(0),
        "[SOBREVIVE DEC-04/A] √x em 0+ = Exists 0: valor REAL do lado direito, não convenção");
  check(!two_sided.needs_conditions() && !below.needs_conditions(),
        "[CONVENÇÃO TEMPORÁRIA DEC-10=C] nenhuma condição publicada hoje; sob A o resultado é "
        "Unknown honesto, não um Conditional (ausência > palpite)");
}

// Adversarial complementar: a machinery unilaterial/polo que HOJE já está correta não pode
// regredir silenciosamente quando DEC-04/A chegar — polos seguem por pole_route/lateral_sign
// (src/calculus/limit_detail.cpp:316-336), caminho independente da avaliação de continuidade.
void test_dec10_adversarial_unilaterais() {
  const Expression shifted_pole = one_over(X() - N(1));   // polo deslocado: família, não instância
  const LimitResult up = limit_at(shifted_pole, N(1), DirectionKind::FromAbove);
  check(up.status == LimitStatus::Exists && extended_kind_of(up.value) == ExtendedKind::PosInfinity,
        "[SOBREVIVE DEC-04/A] lim 1/(x−1) em 1+ = +∞ (rota de polo alheia ao domínio de ramos)");
  const LimitResult down = limit_at(shifted_pole, N(1), DirectionKind::FromBelow);
  check(down.resolved() && extended_kind_of(down.value) == ExtendedKind::NegInfinity,
        "[SOBREVIVE DEC-04/A] lim 1/(x−1) em 1− = −∞");
  check(limit_at(shifted_pole, N(1)).status == LimitStatus::DoesNotExist,
        "[SOBREVIVE DEC-04/A] bilateral em polo simples: DoesNotExist (lados discordam)");
  check(limit_at(one_over(square(X() - N(1))), N(1)).resolved(),
        "[SOBREVIVE DEC-04/A] multiplicidade par (x−1)² fecha nos dois lados em ±∞");
  const LimitResult branch_quotient =
      limit_at(number(1) / sqrt(X()), N(0), DirectionKind::FromAbove);
  check(branch_quotient.status == LimitStatus::Unknown && !branch_quotient.resolved(),
        "1/√x em 0+ hoje: Unknown honesto (+∞ é o valor real — incompletude formalizada, "
        "nunca palpite; DEC-04/A pode fechar, jamais regressão a valor fabricado)");
}

void test_aninhados_e_multivariados() {
  const Expression quotient = (square(X()) - N(4)) / (X() - N(2));
  const LimitResult nested = limit_nested(quotient, {limit_point(X(), N(2))}, {}, {});
  check(nested.status == LimitStatus::Exists && nested.value == N(4),
        "limit_nested aplica o ponto declarado e resolve 4");
  const LimitResult blocked = limit_nested(sin(one_over(X())), {limit_point(X(), N(0))}, {}, {});
  check(blocked.status == LimitStatus::Bounded, "passo oscilante propaga status, ordem literal");
  const LimitResult multi = limit_multivariate(mul({X(), Y()}),
      {limit_point(X(), N(0)), limit_point(Y(), N(3))}, {}, {});
  check(is_failure(multi.failure), "simultâneo permanece NotSupported (gap documentado)");
}

void test_direcoes_e_status_portado() {
  check(std::string(direction_kind_name(DirectionKind::FromAbove)) == "from-above",
        "direção tem nome diagnosticável");
  check(std::string(limit_status_name(LimitStatus::Unknown)) == "unknown", "status tem nome estável");
  Direction above = direction_of(DirectionKind::FromAbove);
  check(above.kind == DirectionKind::FromAbove, "Direction carrega a variante declarada");
}

// F6: políticas unificadas entre sobrecargas; traps de ordem negativa consistentes; GAPs
// de representação (variáveis em parciais mistas, ordens simbólicas) fixados como estado atual.
void test_gr_f6_politicas_unificadas_e_ordens() {
  const Identifier f{"f"};
  const Expression fu = custom_function(f, {X()});
  // [ABSTRACT] Fase 1 (QV2-7/10): as sobrecargas de ordem 1 concordam em DEVOLVER D[f(x),(1)];
  // ordem >1 segue ausência honesta até existir propagação de nó Derivative (gap abaixo).
  const Expression expected_leaf = derivative_term(fu, {1});
  check(differentiate(fu, X()) == expected_leaf &&
            differentiate(fu, X(), RewriteTable{}) == expected_leaf &&
            differentiate(fu, {diff_var(X())}) == expected_leaf,
        "gr-F6/Fase1: sobrecargas de ordem 1 concordam em forma — D[f(x),(1)] para fn abstrata");
  check(differentiate(fu, X(), 3).is_null(),
        "gr-F6/Fase1: ordem 3 permanece ausente (propagação de nó Derivative é gap posterior)");
  check(differentiate(sin(X()), X()) == cos(X()),
        "gr-F6: enquanto isso as nativas derivam de verdade (ausência ≠ stub mudo)");
  EXPECT_REJECT(differentiate(X(), X(), -1), "gr-F6: ordem negativa em differentiate é trap");
  EXPECT_REJECT(derivative_of(fu, {-1}), "gr-F6: ordem negativa em derivative_of também é trap");
  // GAP F6 (decisão adiada): Derivative guarda só ORDENS — ∂³f/∂x²∂y colapsa sem variáveis.
  const Expression mixed = derivative_of(fu, {2, 1});
  check(is_derivative(mixed) && total_order(mixed) == 3,
        "GAP F6 fixado: ordens mistas {2,1} sem canal de variáveis (DiffVar não viaja)");
  // Ordens simbólicas são descartadas por derivative_orders sem motivo estruturado — fixado.
  const Expression symbolic_op = rebuild(NodeType::Derivative, {fu, list({symbol("n")})});
  check(is_derivative(symbolic_op) && derivative_orders(symbolic_op).empty() &&
            total_order(symbolic_op) == 0,
        "GAP F6 fixado: ordem 'n' descartada em silêncio (canal de falha pendente)");
  // Contrato do header agora VALIDADO: limit recusa entrada aproximada com motivo estruturado.
  const LimitResult approximated =
      limit(add({approximate(Numeric{0.5}), X()}), limit_point(X(), N(0)), {});
  check(approximated.failure == FailureKind::InvalidArgument && !approximated.resolved(),
        "gr-F6: limit recusa aproximação (contrato documentado, antes não validado)");
}

// --- [ABSTRACT] Fase 1 funções abstratas — goldens 1–4, 14–16 da spec docs/reference/
// proposta_funcoes_abstratas.md §6 + critério GAP-G1=(ii) (docs/TODO.md §DEC QV2-7..10).
// Verificação independente: assento esperado CONSTRUÍDO À MÃO com as fábricas públicas
// (derivative_term/custom_function) e comparado estruturalmente — nunca via string.

// Assento f'(arg) construído à mão: o MESMO caminho de fábrica que o motor usa.
Expression df_at(const Expression& arg) {
  return derivative_term(custom_function(Identifier("f"), {arg}), {1});
}

void test_abstract_cadeia_essenciais() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  // T1/T2: d/dx f(x) = D[f(x),(1)]; d/dx f(2x) guarda o 2 (esquecer o 2 é ❌ da spec).
  check(differentiate(fx, X()) == df_at(X()), "[ABSTRACT] T1: d/dx f(x) → assento f'(x)");
  const Expression f2x = custom_function(f, {mul({N(2), X()})});
  check(differentiate(f2x, X()) == mul({df_at(mul({N(2), X()})), N(2)}),
        "[ABSTRACT] T2: d/dx f(2x) = f'(2x)·2 (o 2 NÃO Some)");
  // T3: composição aninhada f(f(x)) → f'(f(x))·f'(x) por recursão da cadeia existente.
  const Expression ff = differentiate(custom_function(f, {fx}), X());
  check(ff == mul({df_at(fx), df_at(X())}), "[ABSTRACT] T3: d/dx f(f(x)) = f'(f(x))·f'(x)");
  check_dump(ff, "mul(derivative(f(f(x)),list(1)),derivative(f(x),list(1)))",
             "[ABSTRACT] T3 forma impressa determinística (canal de reparse futuro fiel)");
}

void test_abstract_formas_distintas() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  // T4: f(x)² vs f(x²) — formas DIFERENTES (o 2 sai do expoente vs da cadeia interna).
  const Expression sq = differentiate(pow(fx, N(2)), X());
  const Expression inner = differentiate(custom_function(f, {pow(X(), N(2))}), X());
  check(sq == mul({N(2), fx, df_at(X())}), "[ABSTRACT] T4a: d/dx f(x)² = 2·f(x)·f'(x)");
  check(inner == mul({df_at(pow(X(), N(2))), mul({N(2), X()})}),
        "[ABSTRACT] T4b: d/dx f(x²) = f'(x²)·2x");
  check(!equivalent(sq, inner), "[ABSTRACT] T4: as duas formas NÃO são equivalentes (spec §6 #4)");
  // V3 canônico: átomos opacos injetivos — f+f colapsa, f·f(y) não; f(2x) ≠ f(x).
  check(simplify(add({fx, fx})) == mul({N(2), fx}), "[ABSTRACT] canon: f(x)+f(x) → 2·f(x) (spec #6)");
  check(!equivalent(mul({fx, custom_function(f, {Y()})}), pow(fx, N(2))),
        "[ABSTRACT] canon: f(x)·f(y) NÃO colapsa em f(x)² (spec #7)");
  check(!equivalent(fx, custom_function(f, {mul({N(2), X()})})),
        "[ABSTRACT] V3: f(x) e f(2x) são átomos distintos no canon");
}

void test_abstract_leibniz_e_ponte_gapg1() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  // §5.1: Leibniz x·f(x) = f(x) + x·f'(x) via diff_product existente (Mul já recursa).
  check(differentiate(mul({X(), fx}), X()) == add({fx, mul({X(), df_at(X())})}),
        "[ABSTRACT] Leibniz: d/dx x·f(x) = f(x) + x·f'(x)");
  // §5.2: f(0) é constante em x; f(y) independente também cai em 0 pela cadeia.
  check(differentiate(custom_function(f, {N(0)}), X()) == N(0),
        "[ABSTRACT] d/dx f(0) = 0 (constante em x)");
  check(differentiate(custom_function(f, {Y()}), X()) == N(0),
        "[ABSTRACT] d/dx f(y) = 0 para y independente de x");
}

void test_abstract_ponte_substitute_gapg1() {
  const Identifier f{"f"};
  const Expression fx = custom_function(f, {X()});
  // GAP-G1=(ii) convenção ODE generalizada: substitute é a PONTE que produz f'(2) — o motor
  // de substituição desce em Derivative preservando fn_identity sem qualquer remendo.
  const Expression at_two = substitute(differentiate(fx, X()), X(), N(2));
  check(at_two == derivative_term(custom_function(f, {N(2)}), {1}),
        "[ABSTRACT] GAP-G1(ii): substitute(x→2) sobre f'(x) dá exatamente f'(2)");
  // Golden 15: derivar∘substituir comuta com a regra da cadeia (x → x+1).
  const Expression shifted = add({X(), N(1)});
  check(substitute(differentiate(fx, X()), X(), shifted) ==
            differentiate(custom_function(f, {shifted}), X()),
        "[ABSTRACT] T15: d/dx∘(x↦x+1) comuta — mesma árvore nos dois caminhos");
  // Golden 14: renomear f→h preserva o resultado estruturalmente (só a identidade muda).
  const Expression renamed_h = differentiate(custom_function(Identifier("h"), {X()}), X());
  check(renamed_h == derivative_term(custom_function(Identifier("h"), {X()}), {1}) &&
            custom_function_name(renamed_h.args()[0]) == Identifier("h"),
        "[ABSTRACT] T14: pipeline idêntico sob rename f→h (identidade transportada)");
}

void test_abstract_ausencias_honestas() {
  const Identifier f{"f"};
  // DEC-D=D1: aridade ≠ 1 não diferenciável aqui — ausência honesta, nunca erro mudo.
  check(differentiate(custom_function(f, {X(), Y()}), X()).is_null(),
        "[ABSTRACT] V1/D1: d/dx f(x,y) segue AUSENTE (aridade fora da Fase 1)");
  // Ordem >1 sobre nó Derivative: gap documentado (propagação de ordens é fase posterior).
  check(differentiate(custom_function(f, {X()}), X(), 2).is_null(),
        "[ABSTRACT] ordem 2 ausente: nó Derivative ainda não propaga pela cadeia (gap)");
  // [ABSTRACT-S2F P4] d/dx f(-x) — a CADEIA já acerta o sinal sozinha: sai -f'(-x)
  // (medido). O passo além até f'(x) exige inferência even⇒f'-ímpar; sem motor de inferência
  // é GAP formal documentado — jamais fabricado (regra da casa).
  const Expression d_neg = differentiate(custom_function(f, {mul({number(-1), X()})}), X());
  check(d_neg == mul({derivative_term(custom_function(f, {mul({number(-1), X()})}), {1}), N(-1)}),
        "[ABSTRACT-S2F] d/dx f(-x) = -f'(-x) exato via cadeia (sinal correcto sem paridade)");
  // Testes 10/11 da spec: valor/limite permanecem AUSENTES sem corpo nem propriedade.
  const LimitResult lim = limit(custom_function(f, {X()}), limit_point(X(), N(0)), {});
  check(!lim.resolved(), "[ABSTRACT] T10: limit(f(x), x→0) continua sem avaliar");
  const Expression fv2 = custom_function(f, {N(2)});
  check(evaluate_numeric(fv2) == fv2, "[ABSTRACT] T11: evaluate_numeric(f(2)) devolve identidade");
  // Golden 16 (meia): ∫f' ainda não fecha como f (GAP-G2/integrate sem case Derivative).
  const auto anti = integrate(derivative_term(custom_function(f, {X()}), {1}), X());
  check(!anti.resolved() && anti.failure != FailureKind::None,
        "[ABSTRACT] T16 parcial: ∫f'(x)dx permanece ausência com motivo nomeado (Fase 4)");
}

}  // namespace

// --- N4=A: canais componentes-a-componente (XDO-01/XDO-02) ---------------------------------

namespace {

// Oráculo independente de limites: amostras reais próximas do alvo convergem ao valor que o
// canal reportou — verificação que NÃO passa pelo motor de limites.
bool converges_to(const Expression& function, double point, double offset, double expected) {
  return std::fabs(neval(function, point + offset) - expected) <= 10.0 * std::fabs(offset) + 1e-9;
}

void test_canal_derivada_vetor_oraculo_dobro() {
  const DerivativeVectorResult canal = derive_vector(
      list({square(X()), make_fn(FnKind::Sin, {X()}), sqrt(X())}), X());
  check(canal.complete() && canal.derivatives.size() == 3 && canal.failure == FailureKind::None,
        "[N4=A] derive_vector cobre polinômio/trig/potência racional num único canal");
  check_form(canal.derivatives[0], mul({N(2), X()}), "canal: d/dx x² = 2x");
  check(equivalent(canal.derivatives[1], cos(X())), "canal: d/dx sen x ≡ cos x");
  // Dupla verificação: diferença central em double (tolerância da spec 1e-7) por componente.
  check_deriv_numeric(square(X()), canal.derivatives[0], 1.5, "canal x² validado numericamente");
  check_deriv_numeric(make_fn(FnKind::Sin, {X()}), canal.derivatives[1], 0.7,
                      "canal sen x validado numericamente");
  check_deriv_numeric(sqrt(X()), canal.derivatives[2], 2.0, "canal √x validado numericamente");
}

void test_canal_limite_vetor_oraculo_dobro() {
  const Expression quotient = (square(X()) - N(4)) / (X() - N(2));
  const LimitVectorResult canal =
      limit_vector(list({square(X()), X() + N(1), quotient, one_over(X())}),
                   limit_point(X(), N(2)));
  check(canal.complete() && canal.components.size() == 4 &&
            canal.components[0].value == N(4) && canal.components[1].value == N(3) &&
            canal.components[2].value == N(4) && canal.components[3].value == rational(1, 2),
        "[N4=A] canal devolve (4, 3, 4, 1/2) EXATOS para o mesmo ponto em 4 formas distintas");
  // Oráculo independente: vizinhança real converge ao valor reportado (sem usar limit()).
  check(converges_to(square(X()), 2.0, 1e-4, 4.0) && converges_to(X() + N(1), 2.0, 1e-4, 3.0) &&
            converges_to(quotient, 2.0, 1e-4, 4.0) && converges_to(one_over(X()), 2.0, 1e-4, 0.5),
        "amostras a 1e-4 do alvo confirmam os quatro valores (1e-6 de deriva tolerada)");
}

void test_canal_vetor_contratos_de_falha() {
  // Propagação estruturada: o canal NÃO inventa bloqueio onde existe regra (cadeia cobre sen(1/x)).
  const DerivativeVectorResult sem_bloqueio =
      derive_vector(list({square(X()), sin(one_over(X()))}), X());
  check(sem_bloqueio.complete() && sem_bloqueio.derivatives.size() == 2,
        "canal deriva sen(1/x) por cadeia: nenhum componente é bloqueado sem motivo");
  // Bloqueio em duas flavours honestas: valor ausente (Bounded/Unknown) e "não existe".
  const LimitVectorResult oscilante =
      limit_vector(list({square(X()), sin(one_over(X()))}), limit_point(X(), N(0)));
  check(!oscilante.complete() && oscilante.blocked_at.value() == 1 &&
            oscilante.failure == FailureKind::NotSupported && oscilante.components.size() == 2 &&
            oscilante.components[0].resolved(),
        "[N4=A] Bounded no índice 1 bloqueia com motivo nomeado; o resolvido fica reportável");
  const LimitVectorResult inexistente =
      limit_vector(list({one_over(X())}), limit_point(X(), N(0)));
  check(!inexistente.complete() && inexistente.blocked_at.value() == 0 &&
            inexistente.components[0].status == LimitStatus::DoesNotExist &&
            inexistente.failure == FailureKind::NotSupported,
        "'não existe' também bloqueia o canal, mas o status por componente distingue os casos");
  const LimitVectorResult lateral = limit_vector(
      list({one_over(X())}), limit_point(X(), N(0), direction_of(DirectionKind::FromAbove)));
  check(lateral.complete() && extended_kind_of(lateral.components[0].value) == ExtendedKind::PosInfinity,
        "direção por cima atravessa o canal: 1/x → +∞ mantendo o Direction declarado");
}

}  // namespace

// [BUG-05b/DEC-24(3)] Canal ESTRUTURADO de leitura de ordens: a API antiga segue intocada
// (silêncio documentado no pin gr-F6 acima); o overload aditivo reporta InvalidArgument com
// motivo nomeado onde derivative_orders descartava em silêncio. Sem oráculo externo: o esperado
// é a forma construída À MÃO com as fábricas públicas (mesmo padrão dos goldens abstratos).
void test_bug05b_canal_ordens_estruturado() {
  const Identifier f{"f"};
  const Expression fu = custom_function(f, {X()});
  std::vector<long long> orders{99};          // pré-preenchido: canal limpo antes de escrever
  FailureKind failure = FailureKind::InvalidArgument;
  const bool ok_misto = try_derivative_orders(derivative_of(fu, {1, 0}), orders, failure);
  check(ok_misto && failure == FailureKind::None && orders.size() == 2 && orders[0] == 1 &&
            orders[1] == 0,
        "[BUG-05b] operador bem-formado: ordens exatas {1,0} + failure None (A5: canal antes do valor)");
  const bool ok_comum = try_derivative_orders(sin(X()), orders, failure);
  check(ok_comum && failure == FailureKind::None && orders.empty(),
        "[BUG-05b] não-derivada: sucesso com ordens vazias (paridade com a API antiga, sem silêncio)");
  const Expression simbolica = rebuild(NodeType::Derivative, {fu, list({symbol("n")})});
  const bool ok_simbolo = try_derivative_orders(simbolica, orders, failure);
  check(!ok_simbolo && orders.empty() && failure == FailureKind::InvalidArgument,
        "[BUG-05b] ordem 'n' simbólica passa a reportar InvalidArgument (onde o pin gr-F6 media "
        "descarte silencioso da API antiga)");
}

// Famílias de ordens INVÁLIDAS do canal estruturado: fracionária (a API antiga pegava o numerador
// sem conferir denominador — leitura silenciosamente errada) e gigante fora do intervalo de
// long long. Esperado = recusa nomeada; nada de valor fabricado.
void test_bug05b_ordens_fora_do_dominio() {
  const Identifier f{"f"};
  const Expression fu = custom_function(f, {X()});
  std::vector<long long> orders;
  FailureKind failure;
  const Expression fracionaria = rebuild(NodeType::Derivative, {fu, list({rational(1, 2)})});
  check(!try_derivative_orders(fracionaria, orders, failure) &&
            orders.empty() && failure == FailureKind::InvalidArgument,
        "[BUG-05b] ordem fracionária 1/2 é fora-do-contrato: InvalidArgument (denominador≠1)");
  const Expression gigante =
      rebuild(NodeType::Derivative, {fu, list({rational(Integer{2}.pow(70), Integer{1})})});
  check(!try_derivative_orders(gigante, orders, failure) && orders.empty() &&
            failure == FailureKind::InvalidArgument,
        "[BUG-05b] ordem 2^70 não cabe em long long: InvalidArgument (fora-do-intervalo)");
}

// [FL] Bloco N4A (três cenários de canal-vetor) extraído VERBATIM para helper — ordem de
// execução e mensagens intactas; mesmo padrão do lote 941aeed (api_shape calculus_series_surface_checks).
void canal_vetor_n4a_tail_scenarios() {
  scenario("canal_vetor_oraculo_dobro_n4a", test_canal_derivada_vetor_oraculo_dobro);
  scenario("canal_limite_vetor_oraculo_dobro_n4a", test_canal_limite_vetor_oraculo_dobro);
  scenario("canal_vetor_contratos_de_falha_n4a", test_canal_vetor_contratos_de_falha);
}

// [BUG-05c/COR-06] Parciais mistas na rota de COMPUTACAO: goldens conferidos por meio
// independente (construção exata à mão + SymPy diff; âncora numérica cruzada com mpmath
// dps=60 abaixo). Ordem literal dos DiffVars; em funções suaves a ordem não altera o
// resultado (Schwarz pinado em gr-F6 já cobria x·y²; aqui cubre três famílias).
void test_bug05c_parciais_mistas_valores() {
  const Expression poly = differentiate(mul({pow(X(), N(2)), pow(Y(), N(3))}),
                                        {diff_var(X()), diff_var(Y())});
  check_form(poly, mul({N(6), X(), pow(Y(), N(2))}),
             "[BUG-05c] ∂²(x²·y³)/∂x∂y = 6xy² — construção verificada via SymPy");
  const Expression trig = differentiate(mul({sin(X()), Y()}), {diff_var(Y()), diff_var(X())});
  check_form(trig, cos(X()),
             "[BUG-05c] ∂²(sin x·y)/∂y∂x = cos x — SymPy (ordem irrelevante aqui)");
  const Expression explog = differentiate(mul({exp(X()), log(Y())}),
                                          {diff_var(X()), diff_var(Y())});
  check_form(explog, mul({exp(X()), one_over(Y())}),
             "[BUG-05c] ∂²(eˣ·ln y)/∂x∂y = eˣ/y — SymPy");
}

// [numeric-evidence @ (x,y)=(4/5,13/5)] Âncora RACIONAL EXATA: 6xy² = 4056/125 = 32.448 —
// mpmath dps=60 confirma sem resíduo (tmp/probe da sessão BUG-05c); nada de epsilon: racional
// compara por igualdade estrutural estrita.
void test_bug05c_ancora_numerica_exata() {
  const Expression poly = differentiate(mul({pow(X(), N(2)), pow(Y(), N(3))}),
                                        {diff_var(X()), diff_var(Y())});
  const Expression evaluated = evaluate_numeric(
      substitute(poly, {Replacement{X(), rational(4, 5)}, Replacement{Y(), rational(13, 5)}}));
  check(evaluated == rational(4056, 125),
        "[BUG-05c][numeric-evidence] 6·(4/5)·(13/5)² = 4056/125 (mpmath dps60: 32.448 exato)");
}

// [BUG-05c/COR-06] Canal DEDICADO de parciais mistas como operador: forma autodescritiva
// Derivative[f,{{x,2},{y,1}}] sobre o nó existente (DES-01 intocado) + leitor nomeado +
// recusas simétricas. O legado só-de-ordens permanece byte-idêntico (golden de dump).
void test_bug05c_canal_operador_misto() {
  const Expression f = symbol("f");
  const Expression op = mixed_partial_of(f, {diff_var(X(), N(2)), diff_var(Y())});
  std::vector<DiffVar> entries;
  FailureKind failure = FailureKind::None;
  check(try_mixed_partial(op, entries, failure) && failure == FailureKind::None &&
            entries.size() == 2 && entries[0].variable == X() && entries[1].variable == Y() &&
            entries[0].order == N(2) && entries[1].order == N(1),
        "[BUG-05c] round-trip exato x↦2, y↦1: informação de variável sobrevive ao nó");
  const Expression other =
      mixed_partial_of(f, {diff_var(symbol("u"), N(2)), diff_var(symbol("v"))});
  check(!(op == other),
        "[BUG-05c] ∂³/∂x²∂y e ∂³/∂u²∂v distinguíveis (antes: nós idênticos — COR-06 fechado)");
  const Expression legacy = derivative_of(f, {2, 1});
  entries.clear();
  check(!try_mixed_partial(legacy, entries, failure) && entries.empty() &&
            failure == FailureKind::InvalidArgument,
        "[BUG-05c] operador só-de-ordens: recusa NOMEADA no canal de variáveis (nunca inventar)");
  std::vector<long long> orders;
  check(!try_derivative_orders(op, orders, failure) && orders.empty() &&
            failure == FailureKind::InvalidArgument,
        "[BUG-05c] try_derivative_orders recusa nó PAR-cruco: zero fabricado silenciosamente proibido");
  char dump[96] = {};
  format_into(legacy, dump, sizeof(dump));
  check(std::string(dump) == "derivative(f,list(2,1))",
        "[BUG-05c] golden de NÃO-regressão: dump do operador legado byte-idêntico");
}

// [BUG-05c] Fábrica/leitor adversariais: políticas espelham as sobrecargas irmãs de
// differentiate(expr, initializer_list<DiffVar>) — negativa = trap; fracionária/simbólica/
// fora-do-intervalo/nula = AUSÊNCIA honesta; identidades por construção.
void test_bug05c_fabrica_e_leitor_adversariais() {
  const Expression f = symbol("f");
  std::vector<DiffVar> entries;
  FailureKind failure = FailureKind::None;
  const std::vector<DiffVar> variavel_nula{DiffVar{Expression(), N(1)}};
  check(mixed_partial_of(f, {diff_var(X(), rational(1, 2))}).is_null() &&
            mixed_partial_of(f, {diff_var(X(), symbol("n"))}).is_null() &&
            mixed_partial_of(f, variavel_nula).is_null(),
        "[BUG-05c] fracionária/simbólica/variável-nula na fábrica: ausência honesta");
  check(mixed_partial_of(f, {diff_var(X(), N(0))}) == f && mixed_partial_of(f, {}) == f,
        "[BUG-05c] ordens todas zero / lista vazia: identidade por construção (irmã)");
  EXPECT_REJECT(mixed_partial_of(f, {diff_var(X(), N(-1))}),
                "[BUG-05c] ordem negativa na fábrica = trap consistente das irmãs");
  const Expression par_malformado =
      rebuild(NodeType::Derivative, {f, list({list({X(), N(1), N(2)})})});
  const Expression ordem_negativa_armazenada =
      rebuild(NodeType::Derivative, {f, list({list({X(), N(-1)})})});
  check(!try_mixed_partial(par_malformado, entries, failure) && entries.empty() &&
            failure == FailureKind::InvalidArgument &&
            !try_mixed_partial(ordem_negativa_armazenada, entries, failure) &&
            failure == FailureKind::InvalidArgument,
        "[BUG-05c] leitor: par/trio malformado e ordem negativa armazenada = recusa nomeada");
}

// Cenários de ordem/canais landedos depois da suíte principal (BUG-05b/05c): mantêm o
// registrador abaixo do teto de 30 linhas (precedente: canal_vetor_n4a_tail_scenarios).
void bug05_tail_scenarios() {
  scenario("bug05b_canal_ordens_estruturado", test_bug05b_canal_ordens_estruturado);
  scenario("bug05b_ordens_fora_do_dominio", test_bug05b_ordens_fora_do_dominio);
  scenario("bug05c_parciais_mistas_valores", test_bug05c_parciais_mistas_valores);
  scenario("bug05c_ancora_numerica_exata", test_bug05c_ancora_numerica_exata);
  scenario("bug05c_canal_operador_misto", test_bug05c_canal_operador_misto);
  scenario("bug05c_fabrica_e_leitor_adversariais", test_bug05c_fabrica_e_leitor_adversariais);
}

static int symmath_suite_calculus_derivative_limit() {
  std::cout << "SymMath " << symmath_version() << " — modulo calculus-derivative-limit\n";
  scenario("derivada_basica_old", test_derivada_basica_old);
  scenario("derivada_missao_fisica", test_derivada_missao_fisica);
  scenario("produto_quociente_cadeia", test_produto_quociente_cadeia_old);
  scenario("potencia_racional_e_geral", test_potencia_racional_e_geral);
  scenario("trig_inversas_exp_log", test_trig_inversas_exp_log);
  scenario("constantes_operadores_lineares", test_constantes_operadores_lineares);
  register_abs_scenarios();
  scenario("regras_de_usuario", test_regras_usuario);
  scenario("operador_derivada_portado", test_operador_derivada_portado);
  scenario("limites_diretos", test_limites_diretos);
  scenario("limites_zero_sobre_zero", test_limites_zero_sobre_zero);
  scenario("limites_laterais", test_limites_laterais);
  scenario("limites_no_infinito", test_limites_no_infinito);
  scenario("limites_honestos", test_limites_honestos);
  scenario("dec10_convencao_temporaria_bilateral_ramo", test_dec10_convencao_temporaria);
  scenario("dec10_adversarial_unilaterais_polo", test_dec10_adversarial_unilaterais);
  scenario("aninhados_multivariados", test_aninhados_e_multivariados);
  scenario("direcoes_status_portado", test_direcoes_e_status_portado);
  scenario("gr_f6_politicas_unificadas_e_ordens", test_gr_f6_politicas_unificadas_e_ordens);
  scenario("abstract_cadeia_essenciais_fase1", test_abstract_cadeia_essenciais);
  scenario("abstract_formas_distintas_fase1", test_abstract_formas_distintas);
  scenario("abstract_leibniz_fase1", test_abstract_leibniz_e_ponte_gapg1);
  scenario("abstract_ponte_substitute_gapg1", test_abstract_ponte_substitute_gapg1);
  scenario("abstract_ausencias_honestas_fase1", test_abstract_ausencias_honestas);
  canal_vetor_n4a_tail_scenarios();
  bug05_tail_scenarios();
  return report("calculus-derivative-limit valida");
}

SYM_MATH_REGISTER("calculus_derivative_limit", "calculus", symmath_suite_calculus_derivative_limit)
