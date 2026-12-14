// Resolucao SIMBOLICA de EDOs (EDO-006) — ver include/symmath/solver/ode_exact.hpp.
//
// Escopo IMPLEMENTADO nesta fase (EDO-006.1): DirectIntegrate, y^(n) = f(x), por n primitivas
// sucessivas do oraculo `integrate` (ConstantPolicy::None: cada nivel traz sua propria constante
// fresca do kernel polinomial, nunca o simbolo global "C"). Demais classes devolvem ausencia
// NotSupported honesta ate suas fases.
//
// VERIFICACAO OBRIGATORIA (contrato da casa): a familia publicada é diferenciada `order` vezes e
// o residuo da EDO vai a full_simplify; so publica com igualdade ESTRUTURAL a zero. Nao-provado
// vira ausencia ResourceLimit — jamais palpite. Status fica em Generic (SOLV-002: completude
// so com prova de cobertura; o kernel "diferenca de duas soluções eh polinômio de grau < n" eh
// matematico mas nao maquina-provado aqui).
#include "symmath/solver/ode_exact.hpp"

#include <algorithm>
#include <utility>
#include <vector>

#include "symmath/algebra/simplify.hpp"        // full_simplify: canonico antes de provar zero
#include "symmath/calculus/differentiate.hpp"  // differentiate(e, x, ordem)
#include "symmath/calculus/integrate.hpp"      // oraculo de primitivas
#include "symmath/core/equivalence.hpp"        // structural_less: ordem total p/ chaves
#include "symmath/core/identifier_generator.hpp"

#include <map>

namespace symmath {

const char* ode_class_name(OdeClass kind) {
  switch (kind) {
    case OdeClass::Unspecified: return "unspecified";
    case OdeClass::DirectIntegrate: return "direct-integrate";
    case OdeClass::Separable: return "separable";
    case OdeClass::FirstOrderLinear: return "first-order-linear";
    case OdeClass::ConstantCoefficients: return "constant-coefficients";
  }
  return "?";
}

namespace {

// Coleta deterministica dos identificadores de símbolo presentes na arvore (colisoes de nomes).
void collect_ids(const Expression& expression, std::vector<Identifier>& out) {
  if (!expression) return;
  if (auto identity = expression.try_symbol_identity()) {
    if (std::find(out.begin(), out.end(), *identity) == out.end()) out.push_back(*identity);
  }
  for (const Expression& argument : expression.args()) collect_ids(argument, out);
}

// `count` constantes frescas C#k via o gerador da casa, garantidamente livres dos simbolos do
// escopo (puro/deterministico: sem contador global; duas chamadas iguais => mesmas familias).
std::vector<std::pair<Identifier, Expression>> fresh_constants(
    const std::vector<Expression>& scope, unsigned long long count) {
  std::vector<Identifier> taken;
  for (const Expression& item : scope) collect_ids(item, taken);
  IdentifierGenerator generator(Identifier("C", Identifier::Origin::Generated), 1);
  std::vector<std::pair<Identifier, Expression>> constants;
  for (unsigned long long i = 0; i < count; ++i) {
    Identifier candidate = generator.generate();
    while (std::find(taken.begin(), taken.end(), candidate) != taken.end()) {
      generator = generator.advance();
      candidate = generator.generate();
    }
    taken.push_back(candidate);
    constants.emplace_back(candidate, symbol(candidate));
  }
  return constants;
}

// Prova de resíduo, camada 2: combina termos SEMELHANTES sobre ADD/MUL com coeficientes
// racionais EXATOS (a×b e a+b via Integer — aritmética de corpo, jamais aproximação). Serve
// porque full_simplify NÃO COLAPSA cadeias 2·(½·p)−p nem p−p para expoentes fracionários (lacuna
// medida na Fase 2; proposta de correção upstream no docs/TODO.md). Conservador por contrato:
// qualquer fator fora de {Rational, átomo estrutural} vira chave opaca — combina apenas o que
// o anel garante; se os coeficientes não somam zero, devolve false (ausência, nunca palpite).
struct FactorKeyOrder {
  bool operator()(const std::vector<Expression>& left,
                  const std::vector<Expression>& right) const {
    for (std::size_t i = 0; i < std::min(left.size(), right.size()); ++i)
      if (left[i] != right[i]) return structural_less(left[i], right[i]);
    return left.size() < right.size();
  }
};

Rational rational_product(const Rational& left, const Rational& right) {
  return Rational(left.numerator() * right.numerator(),
                  left.denominator() * right.denominator());
}

Rational rational_sum(const Rational& left, const Rational& right) {
  const Integer cross = left.numerator() * right.denominator() +
                        right.numerator() * left.denominator();
  return Rational(cross, left.denominator() * right.denominator());
}

// Achata SOMAS recursivamente (Add é plano canônico da casa); demais nós são átomos.
void flatten_sum(const Expression& expression, std::vector<Expression>& terms) {
  if (expression.type() == NodeType::Add) {
    for (const Expression& term : expression.args()) flatten_sum(term, terms);
    return;
  }
  terms.push_back(expression);
}

// Fatora um termo em (coeficiente racional, lista ordenada de fatores-átomo); Mul é achatado
// recursivamente. Qualquer nó vira átomo opaco — seguro sob semântica de anel.
bool factorize_term(const Expression& term, Rational& coefficient,
                    std::vector<Expression>& key) {
  if (term.type() == NodeType::Mul) {
    for (const Expression& factor : term.args())
      if (!factorize_term(factor, coefficient, key)) return false;
    return true;
  }
  if (auto value = term.try_rational()) {
    coefficient = rational_product(coefficient, *value);
    return true;
  }
  key.push_back(term);
  return true;
}

bool combined_coefficients_vanish(const Expression& residual) {
  std::vector<Expression> terms;
  flatten_sum(residual, terms);
  std::map<std::vector<Expression>, Rational, FactorKeyOrder> accumulated;
  for (const Expression& term : terms) {
    Rational coefficient{1};
    std::vector<Expression> key;
    if (!factorize_term(term, coefficient, key)) return false;
    accumulated[key] = rational_sum(accumulated[key], coefficient);
  }
  for (const auto& entry : accumulated)
    if (!entry.second.is_zero()) return false;
  return true;
}

// Prova de resíduo: canoniza e exige igualdade estrutural com zero (canal medido na Fase 0);
// falhando isso, tenta o combinador de termos semelhantes (mesmo padrão conservador).
bool residual_is_zero(const Expression& residual) {
  if (residual.is_null()) return false;
  const Expression simplified = full_simplify(residual);
  if (expr_equal(simplified, number(0))) return true;
  return combined_coefficients_vanish(residual) || combined_coefficients_vanish(simplified);
}

Expression nth_derivative(const Expression& expression, const Expression& variable, long long order) {
  Expression current = expression;
  for (long long k = 0; k < order; ++k) current = differentiate(current, variable);
  return current;
}

bool integrable_step(const IntegrationResult& step) {
  return step.resolved() &&
         (step.status == IntegrationStatus::Closed || step.status == IntegrationStatus::Conditional);
}

// y^(n) = f(x): n primitivas + kernel polynomial de grau < n com uma constante por monomio.
SymbolicOdeResult solve_direct_integrate(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  Expression current = spec.fx;
  for (long long level = 0; level < spec.order; ++level) {
    IntegrationResult step = integrate(current, variable, options);
    if (!integrable_step(step)) {
      // Ausencia nomeada espelhando o oraculo (ex.: e^{x^2} -> not-supported).
      result.failure = step.failure != FailureKind::None ? step.failure : FailureKind::NotSupported;
      return result;
    }
    result.conditions = conjunction(result.conditions, step.conditions);
    current = step.value;
  }
  auto constants = fresh_constants({spec.fx}, static_cast<unsigned long long>(spec.order));
  std::vector<Expression> terms{current};
  for (std::size_t k = 0; k < constants.size(); ++k)
    terms.push_back(k == 0 ? constants[k].second
                           : mul({constants[k].second, pow(variable, static_cast<long long>(k))}));
  result.family = make_add(terms);
  for (auto& constant : constants) result.constants.push_back(constant.first);
  Expression residual = nth_derivative(result.family, variable, spec.order) - spec.fx;
  if (!residual_is_zero(residual)) {
    result.family = Expression();
    result.failure = FailureKind::ResourceLimit;   // "nao provei" — nunca palpite publicado
    return result;
  }
  result.residual_verified = true;
  result.status = SolveStatus::Generic;            // conservador: cobertura nao provada maquina
  return result;
}

// y' = f(x)·g(y): separa em G(y) = ∫dy/g e F(x) = ∫f dx; publica a relação IMPLÍCITA
// cond_equal(G, F + C#1) — sem fingir explicitabilidade quando G não é invertível em forma
// fechada. As provas são dG/dy == 1/g e dF/dx == f (canônicas exatas), o que faz a relação ser
// equivalente à EDO onde g ≠ 0 — condição que VIAJA no resultado. Constantes perdidas pela
// divisão só entram se solve() PROVAR o conjunto de zeros de g (status Complete) e a substituição
// conferir g(r) = 0; raízes não-racionais ficam de fora nesta fase (gap declarado).
std::vector<Expression> singular_constants(const Expression& gy, const Expression& unknown) {
  std::vector<Expression> singular;
  const SolutionSet zeros = solve({cond_equal(gy, number(0))}, {unknown});
  if (zeros.status != SolveStatus::Complete || is_failure(zeros.failure)) return singular;
  for (const auto& solution : zeros.solutions) {
    if (solution.size() != 1 || !expr_equal(solution[0].from, unknown)) continue;
    if (!solution[0].to.try_rational()) continue;   // só constantes racionais publicáveis
    bool known = false;
    for (const Expression& seen : singular)
      known |= expr_equal(seen, solution[0].to);
    if (known) continue;
    if (expr_equal(full_simplify(substitute(gy, {solution[0]})), number(0)))
      singular.push_back(solution[0].to);
  }
  return singular;
}

// Primitivas dos dois lados da separação; false quando qualquer lado não fecha em forma
// fechada (o chamador espelha a ausência do oráculo, nunca publica palpite).
bool separable_primitives(const OdeSpec& spec, const Expression& unknown_symbol,
                          const Expression& variable, IntegrationResult& g_integral,
                          IntegrationResult& f_integral) {
  IntegrateOptions options;
  options.constants = ConstantPolicy::None;
  g_integral = integrate(number(1) / spec.gy, unknown_symbol, options);
  f_integral = integrate(spec.fx, variable, options);
  return integrable_step(g_integral) && integrable_step(f_integral);
}

SymbolicOdeResult solve_separable(const OdeSpec& spec, const Expression& variable) {
  SymbolicOdeResult result;
  const Expression unknown_symbol = spec.unknown ? spec.unknown : symbol("y");
  if (spec.fx.is_null() || spec.gy.is_null()) {
    result.failure = FailureKind::InvalidArgument;
    return result;
  }
  IntegrationResult g_integral;
  IntegrationResult f_integral;
  if (!separable_primitives(spec, unknown_symbol, variable, g_integral, f_integral)) {
    result.failure = g_integral.failure != FailureKind::None ? g_integral.failure
                                                             : f_integral.failure;
    return result;
  }
  // Prova da equivalência: derivadas das primitivas voltam EXATAMENTE a 1/g e f.
  const Expression g_check = differentiate(g_integral.value, unknown_symbol) - number(1) / spec.gy;
  const Expression f_check = differentiate(f_integral.value, variable) - spec.fx;
  if (!residual_is_zero(g_check) || !residual_is_zero(f_check)) {
    result.failure = FailureKind::ResourceLimit;   // sem prova, sem publicação
    return result;
  }
  auto constants = fresh_constants({spec.fx, spec.gy}, 1);
  result.family = cond_equal(g_integral.value, make_add({f_integral.value, constants[0].second}));
  result.implicit_form = true;
  result.constants.push_back(constants[0].first);
  result.singular = singular_constants(spec.gy, unknown_symbol);
  result.conditions = conjunction(g_integral.conditions, f_integral.conditions)
                          .with(nonzero(spec.gy));
  result.residual_verified = true;
  result.status = SolveStatus::Generic;   // divisão perde ramos: completude NUNCA alegada
  return result;
}

// Deteccao automatica (Unspecified): so a forma inequivoca desta fase — rhs puro em x.
OdeClass detect_class(const OdeSpec& spec) {
  if (!spec.fx.is_null() && spec.gy.is_null() && spec.px.is_null() && spec.qx.is_null() &&
      spec.coeffs.empty())
    return OdeClass::DirectIntegrate;
  return OdeClass::Unspecified;
}

}  // namespace

SymbolicOdeResult ode_solve_exact(const OdeSpec& spec) {
  SymbolicOdeResult result;
  const Expression variable = spec.variable ? spec.variable : symbol("x");
  OdeClass kind = spec.kind == OdeClass::Unspecified ? detect_class(spec) : spec.kind;
  if (kind == OdeClass::DirectIntegrate) {
    if (spec.order < 1 || spec.fx.is_null()) {
      result.failure = FailureKind::InvalidArgument;
      return result;
    }
    return solve_direct_integrate(spec, variable);
  }
  if (kind == OdeClass::Separable) return solve_separable(spec, variable);
  result.failure = FailureKind::NotSupported;   // classes das fases .3.. .6 ainda nao landeadas
  return result;
}

}  // namespace symmath