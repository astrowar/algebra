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

/* [C++23] Armazenamento por std::variant<Rational,double>: os construtores IMPLÍCITOS cobrem as
 * três entradas naturales (long long → mundo exato; Rational → mundo exato; double → mundo
 * aproximado). O kind() DERIVA do variant + normalização — nunca de campo paralelo. */
NumericValue::NumericValue(int value) : storage_(Rational(static_cast<long long>(value))) {}

NumericValue::NumericValue(long long value) : storage_(Rational(value)) {}

NumericValue::NumericValue(Rational value) : storage_(std::move(value)) {}

NumericValue::NumericValue(double value) : storage_(value) {}

NumericValue NumericValue::integer(long long value) { return NumericValue(value); }

NumericValue NumericValue::rational(Rational value) { return NumericValue(std::move(value)); }

NumericValue NumericValue::machine(double value) { return NumericValue(value); }

namespace {
// Kind derivado: holds_alternative<double> decide o mundo; dentro do exato, den==1 é a forma
// normalizada de INTEIRO (rational(4,2) chega como Integer — coerente com a tabela de promoção).
NumericKind derived_kind(const std::variant<Rational, double>& storage) {
  if (std::holds_alternative<double>(storage)) return NumericKind::MachineReal;
  const Rational& exact = std::get<Rational>(storage);
  return exact.denominator() == Integer{1} ? NumericKind::Integer : NumericKind::Rational;
}
}  // namespace

NumericKind NumericValue::kind() const { return derived_kind(storage_); }

std::optional<Rational> NumericValue::to_rational() const {
  if (!std::holds_alternative<Rational>(storage_))
    return std::nullopt;                 // ausência nomeada: sem volta silenciosa à exatidão
  return std::get<Rational>(storage_);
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
  if (const double* machine_value = std::get_if<double>(&storage_)) return *machine_value;
  return rational_to_double(std::get<Rational>(storage_));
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

/* [C++23] Dispatch por API pública já pinada (to_rational/to_double): sem amizade, sem campos
 * paralelos — o variant É o discriminador. Cada combinação cai em exatamente UMA linha da tabela
 * de promoção §10; o construtor implícito carrega o rótulo honesto do destino. */
NumericValue numeric_add(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a + b; });
  return NumericValue(canon_rat_add(*left.to_rational(), *right.to_rational()));
}

NumericValue numeric_sub(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a - b; });
  return NumericValue(canon_rat_add(*left.to_rational(), canon_rat_neg(*right.to_rational())));
}

NumericValue numeric_mul(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a * b; });
  return NumericValue(canon_rat_mul(*left.to_rational(), *right.to_rational()));
}

std::optional<NumericValue> numeric_div(const NumericValue& left, const NumericValue& right) {
  if (right.is_machine()) {
    const auto divisor = right.to_double();
    if (!divisor || *divisor == 0.0) return std::nullopt;   // recusa NOMEADA por ausência
    return promote_mixed(left, right, [](double a, double b) { return a / b; });
  }
  const Rational right_exact = *right.to_rational();
  if (right_exact == Rational{}) return std::nullopt;
  const auto quotient = canon_rat_div(*left.to_rational(), right_exact);
  return NumericValue(quotient.value_or(Rational{}));
}

NumericValue numeric_neg(const NumericValue& value) {
  if (value.is_machine()) {
    const auto magnitude = value.to_double();
    return magnitude ? NumericValue(-*magnitude) : NumericValue{};
  }
  return NumericValue(canon_rat_neg(*value.to_rational()));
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