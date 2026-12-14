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
#include "symmath/core/identifier_generator.hpp"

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

// Prova de residuo: canoniza e exige igualdade estrutural com zero (canal medido na Fase 0).
bool residual_is_zero(const Expression& residual) {
  if (residual.is_null()) return false;
  return expr_equal(full_simplify(residual), number(0));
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
  result.failure = FailureKind::NotSupported;   // classes das fases .2.. .6 ainda nao landeadas
  return result;
}

}  // namespace symmath