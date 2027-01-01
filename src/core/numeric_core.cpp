// numeric_core.cpp — implementação da facade NUMERIC_CORE (ver header para arbitragens).
#include "symmath/core/numeric_core.hpp"

#include "internal/poly_canon.hpp"   // canon_rat_* — única aritmética canônica (reuso §2 do audit)
#include "numeric/num_detail.hpp"   // num_detail::rational_to_double — dono único Rational→double
#include "symmath/core/expression.hpp"
#include "symmath/core/machine_precision.hpp"   // tolerâncias/cortes derivam da config única

#include <cmath>
#include <cstdlib>
#include <string>

namespace symmath {

/* [TRANSCENDENTES] Nomes canônicos + derivação única do rótulo de origem (append-only:
 * ordinais pinados em tests/transcendent_test.cpp td01). */

NumericOrigin numeric_origin_of(const NumericValue& value) {
  return value.is_machine() ? NumericOrigin::MachineApproximation : NumericOrigin::Exact;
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

NumericValue::NumericValue(MachineWithError value) : storage_(value) {}

namespace {
/**
 * @details Deriva a espécie a partir do armazenamento variant.
 * @param storage Armazenamento examinado.
 * @return MachineReal para double; Integer para denominador 1; Rational caso contrário.
 */
NumericKind derived_kind(const std::variant<Rational, double, NumericValue::MachineWithError>& storage) {
  if (std::holds_alternative<double>(storage) || std::holds_alternative<NumericValue::MachineWithError>(storage))
    return NumericKind::MachineReal;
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

// Rational→double: dono ÚNICO é num_detail::rational_to_double (num_detail.cpp) —
// cobre magnitudes além de long long via integer_ratio_double; a cópia local
// anterior (to_decimal + strtod) foi removida (T9/SC-07: segunda verdade, contrato
// mais fraco). Sem truncamento silencioso: não-finito vira nullopt, nunca palpite.
std::optional<double> NumericValue::to_double() const {
  if (const double* machine_value = std::get_if<double>(&storage_)) return *machine_value;
  if (const MachineWithError* with_error = std::get_if<MachineWithError>(&storage_))
    return with_error->value;
  return num_detail::rational_to_double(std::get<Rational>(storage_));
}

double NumericValue::error() const {
  if (const MachineWithError* with_error = std::get_if<MachineWithError>(&storage_))
    return with_error->error;
  return 0.0;
}

NumericValue NumericValue::machine_with_error(double value, double error) {
  if (!(error > 0.0)) return NumericValue::machine(value);
  /* PISO DO TIPO: a cota nunca fica abaixo de uma ulp do double no valor
   * (nextafter) — uma cota menor que a resolucao da maquina seria falsa. */
  const double floor = std::nextafter(std::fabs(value), HUGE_VAL) - std::fabs(value);
  if (error < floor) error = floor;
  return NumericValue(MachineWithError{value, error});
}

namespace {

/**
 * @details Aplica uma operação double após converter ambos os operandos.
 * @param left Primeiro operando.
 * @param right Segundo operando.
 * @param op Operação em double.
 * @return Resultado MachineReal; nullopt quando algum operando não tem double.
 */
std::optional<NumericValue> promote_mixed(const NumericValue& left, const NumericValue& right,
                                          double (*op)(double, double), int kind) {
  /* kind: 0 soma, 1 subtracao, 2 produto, 3 divisao — erro de primeira ordem
   * (somente quando ao menos um lado carrega cota; 0 propaga 0). */
  const auto left_double = left.to_double();
  const auto right_double = right.to_double();
  if (!left_double || !right_double) return std::nullopt;
  const double le = left.error();
  const double re = right.error();
  if (le <= 0.0 && re <= 0.0) return NumericValue::machine(op(*left_double, *right_double));
  /* [ERRO-EXTREMOS] Propagacao pelos EXTREMOS (x+-err, y+-err): avalia f nos
   * 4 cantos e toma min/max — intervalo EXATO para + - * / (monotone por
   * fator). Equivale a derivada em 1a ordem para +/-, e e' mais preciso que
   * linearizar em * e / (inclui o termo err^2 de x^2). */
  double lo = op(*left_double - le, *right_double - re);
  double hi = lo;
  for (double a : {*left_double - le, *left_double + le}) {
    for (double b : {*right_double - re, *right_double + re}) {
      if (kind == 3 && b == 0.0) return std::nullopt;
      const double v = op(a, b);
      if (v < lo) lo = v;
      if (v > hi) hi = v;
    }
  }
  if (kind == 3 && *right_double == 0.0) return std::nullopt;
  if (!std::isfinite(lo) || !std::isfinite(hi)) return std::nullopt;
  return NumericValue::machine_with_error((lo + hi) / 2.0, (hi - lo) / 2.0);
}

}  // namespace

/* [C++23] Dispatch por API pública já pinada (to_rational/to_double): sem amizade, sem campos
 * paralelos — o variant É o discriminador. Cada combinação cai em exatamente UMA linha da tabela
 * de promoção §10; o construtor implícito carrega o rótulo honesto do destino. */
std::optional<NumericValue> numeric_add(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a + b; }, 0);
  const auto left_exact = left.to_rational();
  const auto right_exact = right.to_rational();
  if (!left_exact || !right_exact) return std::nullopt;  // defensivo: is_exact() garante presença
  return NumericValue(canon_rat_add(*left_exact, *right_exact));
}

std::optional<NumericValue> numeric_sub(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a - b; }, 1);
  const auto left_exact = left.to_rational();
  const auto right_exact = right.to_rational();
  if (!left_exact || !right_exact) return std::nullopt;
  return NumericValue(canon_rat_sub(*left_exact, *right_exact));
}

std::optional<NumericValue> numeric_mul(const NumericValue& left, const NumericValue& right) {
  if (left.is_machine() || right.is_machine())
    return promote_mixed(left, right, [](double a, double b) { return a * b; }, 2);
  const auto left_exact = left.to_rational();
  const auto right_exact = right.to_rational();
  if (!left_exact || !right_exact) return std::nullopt;
  return NumericValue(canon_rat_mul(*left_exact, *right_exact));
}

std::optional<NumericValue> numeric_div(const NumericValue& left, const NumericValue& right) {
  // Qualquer operando MachineReal força promoção: o caminho exato abaixo só é válido se
  // AMBOS são exatos — o guard anterior olhava só `right`, e `*left.to_rational()` com
  // `left` MachineReal dereferenciava nullopt (UB, audit P0 #1).
  if (left.is_machine() || right.is_machine()) {
    if (right.is_machine()) {
      const auto divisor = right.to_double();
      if (!divisor || *divisor == 0.0) return std::nullopt;  // denominador zero aproximado
    } else if (right.to_rational() == Rational{}) {
      return std::nullopt;  // denominador exato zero, com numerador aproximado
    }
    return promote_mixed(left, right, [](double a, double b) { return a / b; }, 3);
  }
  const auto left_exact = left.to_rational();
  const auto right_exact = right.to_rational();
  if (!left_exact || !right_exact || *right_exact == Rational{}) return std::nullopt;
  const auto quotient = canon_rat_div(*left_exact, *right_exact);
  return quotient ? std::optional<NumericValue>(NumericValue(*quotient)) : std::nullopt;
}

std::optional<NumericValue> numeric_neg(const NumericValue& value) {
  if (value.is_machine()) {
    const auto magnitude = value.to_double();
    return magnitude ? std::optional<NumericValue>(NumericValue(-*magnitude)) : std::nullopt;
  }
  const auto exact = value.to_rational();
  return exact ? std::optional<NumericValue>(NumericValue(canon_rat_neg(*exact))) : std::nullopt;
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

NumericFromExpression numeric_from_expression(const Expression& expression) {
  NumericFromExpression result;
  if (expression.is_null()) {
    result.refusal = NumericRefusal::NaoNumerico;
    return result;
  }
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational: {
          const Rational value = expression.rational_value();
          if (!numeric_accepts(value).accepted) {
            result.refusal = NumericRefusal::ForaDeLongLong;
            return result;
          }
          result.value = NumericValue::rational(value);
          result.refusal = NumericRefusal::Accepted;
          return result;
        }
        case NumericNodeType::Approximate:
          // A ilha D29 já carrega o double: entrada direta no mundo aproximado.
          result.value = NumericValue::machine(expression.numeric_payload());
          result.refusal = NumericRefusal::Accepted;
          return result;
        case NumericNodeType::Extended:
          // ±∞/indeterminado NÃO viram double (§6 da spec): recusa nomeada.
          result.refusal = NumericRefusal::Estendido;
          return result;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(expression.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(expression.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(expression.type().subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(expression.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(expression.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  // Symbol/Constant (pi,e,i)/Add/Mul/Pow/Fn/... — forma composta ou constante simbólica não
  // dobra em número sem prova (mesma disciplina do numv(pi) recusante).
  result.refusal = NumericRefusal::NaoNumerico;
  return result;
}

std::optional<Expression> expression_from_numeric(const NumericValue& value) {
  if (value.is_machine()) {
    const auto approx = value.to_double();          // API pública; nunca nullptr aqui
    return approx ? std::optional<Expression>(approximate(*approx)) : std::nullopt;
  }
  const auto rational_value = value.to_rational();
  if (!rational_value) return std::nullopt;
  const Rational exact = *rational_value;
  if (!numeric_accepts(exact).accepted) return std::nullopt;   // recusa nomeada via facade
  if (exact.denominator() == Integer{1})
    return number(exact.numerator().to_long_long());
  return rational(exact.numerator().to_long_long(), exact.denominator().to_long_long());
}

// ===== [reconhecer-racional] frações contínuas: melhor aproximação dentro da tolerância =======

RationalRecognition recognize_rational(double value, double tolerance, long long max_denominator) {
  RationalRecognition result;
  if (!std::isfinite(value) || !std::isfinite(tolerance) || tolerance < 0.0 || max_denominator < 1)
    return result;                                  // entrada fora do domínio: ausência
  // [PRECISAO-MAQUINA] recusa NOMEADA de coerência: tolerância pedida abaixo da resolução efetiva
  // da config não é certificável — quem pede 1e-12 numa máquina binary32 (eps ~1.19e-7) recebe
  // ausência com o piso reportado, jamais um representante fingindo precisão.
  const double machine_resolution = machine_eps();
  if (tolerance > 0.0 && tolerance < machine_resolution) {
    result.machine_resolution_floor = machine_resolution;
    return result;
  }
  // Teto de honestidade derivado dos dígitos de trabalho da config (binary64 → 1e15 histórico).
  if (std::fabs(value) >= machine_power_of_ten(machine_working_digits())) return result;

  if (value == 0.0) {   // caso-limite: zero é EXATO em Q — sem convergente a produzir
    result.representative = Rational{};
    result.achieved_error = 0.0;
    return result;
  }

  const double sign = value < 0.0 ? -1.0 : 1.0;
  const double magnitude = std::fabs(value);

  // Fração contínua padrão: a0=⌊|v|⌋ gera a primeira convergente (h0=a0, k0=1); as seguintes
  // seguem h_k=a_k·h_{k-1}+h_{k-2}, k_k=a_k·k_{k-1}+k_{k-2}. O TEOREMA garante otimalidade entre
  // todos os racionais com denominador ≤ max_denominator — não é heurística, é resultado clássico.
  constexpr long long kLongLongCeiling = 4'000'000'000'000'000LL;   // guarda anti-overflow das recorrências
  long long partial = static_cast<long long>(std::floor(magnitude));
  long long numerator_previous = 1, numerator_current = partial;          // h_{-1}, h_0
  long long denominator_previous = 0, denominator_current = 1;            // k_{-1}, k_0
  if (denominator_current > max_denominator) return result;
  double remainder = magnitude - static_cast<double>(partial);

  bool have_candidate = false;
  long long best_numerator = 0, best_denominator = 1;
  double best_error = 0.0;

  // [W4] o parâmetro `error` é interface da lambda (chamada com 0.0 na primeira convergente);
  // a distância real é recalculada contra `value` — marcado usado para não perder o contrato.
  auto record_convergent = [&](long long numerator, long long denominator, double /*error*/) {
    const double candidate = sign * static_cast<double>(numerator) / static_cast<double>(denominator);
    const double distance = std::fabs(value - candidate);
    if (distance <= tolerance && (!have_candidate || distance < best_error)) {
      have_candidate = true;
      best_numerator = numerator;
      best_denominator = denominator;
      best_error = distance;
    }
  };
  record_convergent(numerator_current, denominator_current, 0.0);

  // Corte da fração contínua derivado da resolução distinguível da config (binary64 → 1e-16):
  // refinar além disto mede ruído de representação, não informação.
  const double remainder_cutoff =
      machine_power_of_ten(-static_cast<long long>(machine_decimal_digits()));
  while (remainder > remainder_cutoff) {
    const double reciprocal = 1.0 / remainder;
    partial = static_cast<long long>(std::floor(reciprocal));
    // Guarda de overflow ANTES da multiplicação: a·h deve caber antes de somar o anterior.
    // REVIEW(defect)[likely]: overflow guard uses numerator_current, not denominator_current, and is disabled when |value| < 1 (llabs(magnitude) == 0), so partial * denominator_current can overflow signed long long (UB).
    if (partial != 0 && std::llabs(static_cast<long long>(magnitude)) > 0 &&
        partial > kLongLongCeiling / (std::abs(numerator_current) + 1))
      break;
    const long long next_denominator = partial * denominator_current + denominator_previous;
    const long long next_numerator = partial * numerator_current + numerator_previous;
    if (next_denominator > max_denominator || next_denominator < 1) break;   // bound respeitado
    denominator_previous = denominator_current;
    denominator_current = next_denominator;
    numerator_previous = numerator_current;
    numerator_current = next_numerator;
    remainder = reciprocal - static_cast<double>(partial);
    record_convergent(numerator_current, denominator_current, 0.0);
  }

  // REVIEW(contract)[confirmed]: only convergents are examined; recognize_rational(1/3, 0.2, 2) -> absence although semiconvergent 1/2 is within tolerance, contrary to the header claim of best representative among all rationals with denominator <= max_denominator.
  if (have_candidate) {
    // Fábrica Rational normaliza (gcd=1, sinal no numerador) — o "racional normalizado" do contrato.
    result.representative = Rational(best_numerator * static_cast<long long>(sign), best_denominator);
    result.achieved_error = best_error;
    // Witness rotulado pela precisão usada (docs/machine_precision.md §semântica honesta).
    result.machine_mantissa_bits = machine_precision().mantissa_bits;
  }
  return result;
}

}  // namespace symmath