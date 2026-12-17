// numeric_core.cpp — implementação da facade NUMERIC_CORE (ver header para arbitragens).
#include "symmath/core/numeric_core.hpp"

#include "internal/poly_canon.hpp"   // canon_rat_* — única aritmética canônica (reuso §2 do audit)
#include "symmath/core/expression.hpp"

#include <cmath>
#include <cstdlib>
#include <string>

namespace symmath {

const char* numeric_kind_name(NumericKind kind) {
  switch (kind) {
    case NumericKind::Integer: return "integer";
    case NumericKind::Rational: return "rational";
    case NumericKind::MachineReal: return "machine-real";
  }
  return "?";
}

NumericValue NumericValue::integer(long long value) {
  NumericValue result;
  result.kind_ = NumericKind::Integer;
  result.exact_ = Rational(value);
  return result;
}

NumericValue NumericValue::rational(Rational value) {
  NumericValue result;
  // den==1 É a forma normalizada de inteiro (invariante da fábrica): kind segue o valor, não a
  // fábrica — rational(4,2) chega como Integer, coerente com a tabela de promoção.
  result.kind_ = value.denominator() == Integer{1} ? NumericKind::Integer : NumericKind::Rational;
  result.exact_ = std::move(value);
  return result;
}

NumericValue NumericValue::machine(double value) {
  NumericValue result;
  result.kind_ = NumericKind::MachineReal;
  result.approximate_ = value;
  return result;
}

NumericKind NumericValue::kind() const { return kind_; }

std::optional<Rational> NumericValue::to_rational() const {
  if (is_machine()) return std::nullopt;   // ausência nomeada: sem volta silenciosa à exatidão
  return exact_;
}

// Rational→double SEM truncamento silencioso: cabendo os dois lados em long long, divisão dupla
// direta; fora disso, via decimal EXATO (Integer::to_decimal + strtod) — precisão de double é a
// borda declarationada do tipo, mas a MAGNITUDE nunca se perde em overflow prematuro de inteiros.
static std::optional<double> rational_to_double(const Rational& value) {
  const bool num_fits = value.numerator().fits_long_long();
  const bool den_fits = value.denominator().fits_long_long();
  if (num_fits && den_fits) {
    return static_cast<double>(value.numerator().to_long_long()) /
           static_cast<double>(value.denominator().to_long_long());
  }
  const std::string numerator_text = value.numerator().to_decimal();
  const std::string denominator_text = value.denominator().to_decimal();
  const double numerator_value = std::strtod(numerator_text.c_str(), nullptr);
  const double denominator_value = std::strtod(denominator_text.c_str(), nullptr);
  if (!std::isfinite(numerator_value) || !std::isfinite(denominator_value) ||
      denominator_value == 0.0)
    return std::nullopt;
  return numerator_value / denominator_value;
}

std::optional<double> NumericValue::to_double() const {
  if (is_machine()) return approximate_;
  return rational_to_double(exact_);
}

namespace {

// Promoción autorizada pelo dono: qualquer operando aproximado domina — o resultado é MachineReal
// e carrega consigo a condição de rotulação [aproximado] em toda publicação que o consuma.
NumericValue promote_mixed(const NumericValue& left, const NumericValue& right,
                           double (*op)(double, double)) {
  const auto left_double = left.to_double();
  const auto right_double = right.to_double();
  if (!left_double || !right_double) return NumericValue();   // magnitudes fora de double: ausência
  return NumericValue::machine(op(*left_double, *right_double));
}

}  // namespace

NumericValue numeric_add(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a + b; });
  return NumericValue::rational(canon_rat_add(left.exact_, right.exact_));
}

NumericValue numeric_sub(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a - b; });
  return NumericValue::rational(canon_rat_add(left.exact_, canon_rat_neg(right.exact_)));
}

NumericValue numeric_mul(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a * b; });
  return NumericValue::rational(canon_rat_mul(left.exact_, right.exact_));
}

std::optional<NumericValue> numeric_div(const NumericValue& left, const NumericValue& right) {
  const Rational zero{};
  if (right.is_machine()) {
    if (right.approximate_ == 0.0) return std::nullopt;   // recusa NOMEADA por ausência
    return promote_mixed(left, right, [](double a, double b) { return a / b; });
  }
  if (right.exact_ == zero) return std::nullopt;
  return NumericValue::rational(canon_rat_div(left.exact_, right.exact_).value_or(Rational()));
}

NumericValue numeric_neg(const NumericValue& value) {
  if (value.is_machine()) return NumericValue::machine(-value.approximate_);
  return NumericValue::rational(canon_rat_neg(value.exact_));
}

NumericFacadeBoundary numeric_accepts(const Rational& exact) {
  NumericFacadeBoundary boundary;
  boundary.accepted = exact.numerator().fits_long_long() && exact.denominator().fits_long_long();
  boundary.refusal = boundary.accepted
                         ? nullptr
                         : "inteiro_fora_de_long_long";   // motivo nomeado, jamais truncamento
  return boundary;
}

// ===== [F1/ROLLOUT] bordas AST↔facade ==========================================================

const char* numeric_refusal_name(NumericRefusal refusal) {
  switch (refusal) {
    case NumericRefusal::Accepted: return "aceito";
    case NumericRefusal::NaoNumerico: return "nao_numerico";
    case NumericRefusal::ForaDeLongLong: return "fora_de_long_long";
    case NumericRefusal::Estendido: return "estendido";
  }
  return "?";
}

NumericFromExpression numeric_from_expression(const Expression& expression) {
  NumericFromExpression result;
  if (expression.is_null()) {
    result.refusal = NumericRefusal::NaoNumerico;
    return result;
  }
  switch (expression.type()) {
    case NodeType::Rational: {
      const Rational value = expression.rational_value();
      if (!numeric_accepts(value).accepted) {
        result.refusal = NumericRefusal::ForaDeLongLong;
        return result;
      }
      result.value = NumericValue::rational(value);
      result.refusal = NumericRefusal::Accepted;
      return result;
    }
    case NodeType::Numeric:
      // A ilha D29 já carrega o double: entrada direta no mundo aproximado.
      result.value = NumericValue::machine(expression.numeric_payload());
      result.refusal = NumericRefusal::Accepted;
      return result;
    case NodeType::Extended:
      // ±∞/indeterminado NÃO viram double (§6 da spec): recusa nomeada.
      result.refusal = NumericRefusal::Estendido;
      return result;
    default:
      // Symbol/Constant (pi,e,i)/Add/Mul/Pow/Fn/... — forma composta ou constante simbólica não
      // dobra em número sem prova (mesma disciplina do numv(pi) recusante).
      result.refusal = NumericRefusal::NaoNumerico;
      return result;
  }
}

std::optional<Expression> expression_from_numeric(const NumericValue& value) {
  if (value.is_machine()) {
    const auto approx = value.to_double();          // API pública; nunca nullptr aqui
    return approx ? std::optional<Expression>(approximate(Numeric{*approx})) : std::nullopt;
  }
  const auto rational_value = value.to_rational();
  if (!rational_value) return std::nullopt;
  const Rational exact = *rational_value;
  if (!numeric_accepts(exact).accepted) return std::nullopt;   // recusa nomeada via facade
  if (exact.denominator() == Integer{1})
    return number(exact.numerator().to_long_long());
  return rational(exact.numerator().to_long_long(), exact.denominator().to_long_long());
}

}  // namespace symmath