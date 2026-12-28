// Desigualdades — SignAnalysis (§13) e verificação por instanciação (fase 1b).
//
// DECISÃO FUNDAMENTAL (spec §13/§objetivo final): nenhuma inversão de sentido nasce sem
// condição de sinal ESTABELECIDA. sign_of é CONSERVADOR por construção: mistura de sentidos
// sem dominância, operadores fora do domínio real ou folhas sem hipótese devolvem Unknown —
// que significa "o sistema NÃO determinou", nunca "é indeterminado".
//
// Domínio: estas regras valem em ℝ (totalidade falha em ℂ, spec §2). Operandos que contenham
// nós Complex devolvem Unknown em vez de herdar ordem/positividade dos reais.
//
// Camadas EXATAS da verificação reusam machinery existente da casa (nenhuma aritmética dupla):
//   * aritmética racional canônica: internal/poly_canon.hpp canon_rat_* (kernel único);
//   * ângulos notáveis: internal/notable_angles.hpp pi_special_at (DONA ÚNICA dos dados TRG-03
//     + lattice sextos-racionais [SHC-132]); este TU mantém APENAS o leitor do ângulo, no padrão
//     já practicado por trig_identities/calc_detail (leitor local + tabela emprestada);
//   * ordenação: compare_values (ordem canônica Rational, core/equivalence.hpp);
//   * dobra algébrica pós-substituição: simplify (algebra/simplify.hpp).
// A camada DOUBLE é rotulada honestamente (exact=false nos witnesses): promoção silenciosa
// entre mundos exato/aproximado permanece proibida (lei D29).
#include "internal/ast_args.hpp"
#include "symmath/inequalities/analysis.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>

#include "symmath/algebra/expand.hpp"      // [L-INEQ camada 2] expand na verificação de rootness/amostra
#include "symmath/algebra/polynomial.hpp"   // [L-INEQ camada 2] degree de num/den
#include "symmath/algebra/rational.hpp"     // [L-INEQ camada 2] together sem cancelamento
#include "symmath/algebra/simplify.hpp"
#include "symmath/algebra/structural.hpp"   // [L-INEQ camada 2] substitute/n_evaluate/ Replacement
#include "symmath/core/constants.hpp"
#include "symmath/solver/root_isolation.hpp"  // [L-INEQ camada 2] isolamento Sturm de irracionais
#include "symmath/solver/solve.hpp"           // [L-INEQ camada 2] pontos críticos via solve()
#include "symmath/core/equivalence.hpp"
#include "symmath/core/machine_precision.hpp"
#include "internal/notable_angles.hpp"
#include "internal/free_symbols.hpp"  // [L-INEQ camada 2] símbolos livres binder-aware
#include "internal/poly_canon.hpp"
#include "internal/special_values.hpp"

namespace symmath {

namespace {

constexpr int kMaxPower = 64;   // teto local de expoentes inteiros avaliados (guarda de recursos)

/**
 * @details Extrai o coeficiente racional c de um argumento da forma c·π.
 * @param argument Argumento a inspecionar.
 * @return Coeficiente c, ou nullopt quando o argumento não é pi sozinho nem produto de pi por racionais.
 * @note Somente folhas e Mul são reconhecidas; somas de ângulos ficam fora.
 */
std::optional<Rational> angle_mul_coefficient(const Expression& argument) {
  if (argument.is_null()) return std::nullopt;
  if (is_constant_named(argument, "pi")) return Rational(1);
  if (argument.type() == identity_of(AlgebraicNodeType::Mul)) {
    Rational factor(1);
    bool saw_pi = false;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(argument); ++ast_arg_i) {
      const Expression piece = ast_arg_at(argument, ast_arg_i);
      if (is_constant_named(piece, "pi")) {
        saw_pi = true;
      } else if (const auto literal = piece.try_rational()) {
        factor = canon_rat_mul(factor, *literal);
      } else {
        return std::nullopt;   // símbolo livre ou outra folha: fora do domínio
      }
    }
    if (saw_pi) return factor;
  }
  return std::nullopt;
}

/**
 * @details Avalia exatamente uma expressão como racional canônico quando sua forma dobra em ℚ.
 * @param expression Expressão a avaliar.
 * @return Valor racional exato, ou nullopt quando a forma não é avaliável exatamente.
 * @note Cobre racionais, Add/Mul/Pow de expoente inteiro pequeno e sin/cos/tan em múltiplos racionais de π tabelados; expoentes inteiros limitados a ±64.
 */
std::optional<Rational> eval_exact(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  if (const auto literal = expression.try_rational()) return *literal;
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          Rational total(0);
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression term = ast_arg_at(expression, ast_arg_i);
            const auto part = eval_exact(term);
            if (!part) return std::nullopt;
            total = canon_rat_add(total, *part);
          }
          return total;
        }
        case AlgebraicNodeType::Mul: {
          Rational product(1);
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression factor = ast_arg_at(expression, ast_arg_i);
            const auto part = eval_exact(factor);
            if (!part) return std::nullopt;
            product = canon_rat_mul(product, *part);
          }
          return product;
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2) return std::nullopt;
          const auto base = eval_exact(ast_arg_at(expression, 0));
          const auto exponent = ast_arg_at(expression, 1).try_rational();
          if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
          if (!exponent->numerator().fits_long_long()) return std::nullopt;
          const long long k = exponent->numerator().to_long_long();
          if (k < -kMaxPower || k > kMaxPower) return std::nullopt;
          // Expoente negativo exige base nao-nula (canon_rat_div devolve ausencia nesse caso).
          std::optional<Rational> step = *base;
          if (k < 0) {
            step = canon_rat_div(Rational(1), *base);
            if (!step) return std::nullopt;
          }
          Rational acc(1);
          for (long long i = 0; i < (k < 0 ? -k : k); ++i)
            acc = canon_rat_mul(acc, *step);
          return acc;
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (ast_arg_count(expression) != 1) return std::nullopt;
          const FnKind kind = expression.fn_kind();
          if (kind != FnKind::Sin && kind != FnKind::Cos && kind != FnKind::Tan)
            return std::nullopt;
          const auto coefficient = angle_mul_coefficient(ast_arg_at(expression, 0));
          if (!coefficient) return std::nullopt;
          const auto residue = periodic_residue(*coefficient, kind == FnKind::Tan ? 1 : 2);
          if (!residue) return std::nullopt;
          const std::optional<Expression> value = internal::pi_special_at(kind, *residue);
          if (!value) return std::nullopt;   // fora das marcas (polos, sextos-radiciais...): AUSÊNCIA
          return value->try_rational();
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return std::nullopt;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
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
  return std::nullopt;   // default: tipos fora da cadeia (Logic, Sum, Integral, ...)
}

/**
 * @details Calcula π pela fórmula de Machin.
 * @return Valor aproximado de π em double.
 * @note Função pura; o resultado é constante em tempo de execução (static).
 */
double machin_pi() {
  static const double value = 16.0 * std::atan(1.0 / 5.0) - 4.0 * std::atan(1.0 / 239.0);
  return value;
}

/**
 * @details Calcula e pela série de Taylor de 20 termos.
 * @return Valor aproximado de e em double.
 * @note Função pura; o resultado é constante em tempo de execução (static).
 */
double series_e() {
  static const double value = [] {
    double acc = 1.0;      // 1/0!
    double term = 1.0;
    for (int k = 1; k <= 20; ++k) {
      term /= static_cast<double>(k);
      acc += term;
    }
    return acc;
  }();
  return value;
}

/**
 * @details Avalia aproximadamente uma expressão em double sobre formas suportadas.
 * @param expression Expressão a avaliar.
 * @return Valor aproximado, ou nullopt quando alguma folha está fora das formas suportadas.
 * @note Camada rotulada aproximada: símbolos, complexos e Extended devolvem nullopt.
 */
// Helpers extraidos de eval_double (mesma logica recursiva, mesmo nullopt).
std::optional<double> eval_double(const Expression& expression);
/// Soma aproximada em `double` dos filhos de um `Add`; `nullopt` se algum filho não avaliar.
std::optional<double> eval_double_add(const Expression& expression) {
  double acc = 0.0;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const auto part = eval_double(ast_arg_at(expression, i));
    if (!part) return std::nullopt;
    acc += *part;
  }
  return acc;
}

/// Produto aproximado em `double` dos filhos de um `Mul`; `nullopt` se algum filho não avaliar.
std::optional<double> eval_double_mul(const Expression& expression) {
  double acc = 1.0;
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    const auto part = eval_double(ast_arg_at(expression, i));
    if (!part) return std::nullopt;
    acc *= *part;
  }
  return acc;
}

/// Potência aproximada em `double` (`std::pow`) de base e expoente; `nullopt` se a aridade não é 2 ou algum operando não avaliar.
std::optional<double> eval_double_pow(const Expression& expression) {
  if (ast_arg_count(expression) != 2) return std::nullopt;
  const auto base = eval_double(ast_arg_at(expression, 0));
  const auto exponent = eval_double(ast_arg_at(expression, 1));
  if (!base || !exponent) return std::nullopt;
  return std::pow(*base, *exponent);
}

/// Avaliação aproximada em `double` (racionais, π/e e tabela de `Fn`; `Add`/`Mul`/`Pow` via helpers); `nullopt` fora das formas suportadas.
std::optional<double> eval_double(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  if (expression.type() == identity_of(NumericNodeType::Approximate)) return expression.numeric_payload();
  if (is_constant_named(expression, "pi")) return machin_pi();
  if (is_constant_named(expression, "e")) return series_e();
  if (is_constant_named(expression, "I")) return std::nullopt;   // iota: fora da reta real
  if (const auto literal = expression.try_rational()) {
    if (!literal->numerator().fits_long_long() || !literal->denominator().fits_long_long())
      return std::nullopt;
    return static_cast<double>(literal->numerator().to_long_long()) /
           static_cast<double>(literal->denominator().to_long_long());
  }
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: return eval_double_add(expression);
        case AlgebraicNodeType::Mul: return eval_double_mul(expression);
        case AlgebraicNodeType::Pow: return eval_double_pow(expression);
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (ast_arg_count(expression) != 1) return std::nullopt;
          const auto arg = eval_double(ast_arg_at(expression, 0));
          if (!arg) return std::nullopt;
          // Tabela de despacho std:: indexada por FnKind (None..ZetaDeriv).
          // So os 12 kinds abaixo sao avaliados aqui; os demais -> nullopt.
          using StdFn = double (*)(double);
          static constexpr StdFn kStdlib[] = {
              nullptr, &std::sin, &std::cos, &std::tan, &std::asin, &std::acos, &std::atan,
              &std::sinh, &std::cosh, &std::tanh, &std::exp, &std::log,
              nullptr, &std::fabs, nullptr, nullptr, nullptr,
              nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
              nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
              nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
          static_assert(sizeof(kStdlib) / sizeof(kStdlib[0]) == 40,
                        "eval_double: tabela stdlib fora de sincronia com FnKind");
          const std::size_t index = static_cast<std::size_t>(expression.fn_kind());
          if (index >= sizeof(kStdlib) / sizeof(kStdlib[0]) || kStdlib[index] == nullptr)
            return std::nullopt;
          return kStdlib[index](*arg);
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return std::nullopt;   // Symbol/Complex/Extended/List/...: ausência honesta
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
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
  return std::nullopt;   // default: tipos fora da cadeia (Logic, Sum, Integral, ...)
}

/**
 * @details Mapeia um resultado de ordenação para o veredicto de uma relação.
 * @param order Resultado da comparação entre os dois lados.
 * @param relation Relação a testar.
 * @return Veredicto, ou nullopt quando a ordem é NotComparable.
 */
std::optional<RelationVerdict> decide_by_order(OrderResult order, Relation relation) {
  if (order == OrderResult::NotComparable) return std::nullopt;   // sem prova de ordem: cai de camada
  const bool less = order == OrderResult::Less;
  const bool equal = order == OrderResult::Equal;
  switch (relation) {
    case Relation::Equal: return equal ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::NotEqual: return equal ? RelationVerdict::False_ : RelationVerdict::True_;
    case Relation::Less: return less ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::LessEqual: return less || equal ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::Greater: return !less && !equal ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::GreaterEqual: return !less ? RelationVerdict::True_ : RelationVerdict::False_;
  }
  return std::nullopt;
}

/**
 * @details Combina conservadoramente os sinais dos filhos de uma soma.
 * @param parts Sinais dos filhos da soma.
 * @return Sinal combinado, ou Unknown quando algum filho é indeciso, NonZero ou os sentidos se misturam sem dominância.
 */
Sign combine_sum(const std::vector<Sign>& parts) {
  bool any_positive = false, any_negative = false, any_nonpositive = false,
       any_nonnegative = false, all_zero = true;
  for (const Sign part : parts) {
    if (part == Sign::Unknown) return Sign::Unknown;   // um filho indeciso contamina
    switch (part) {
      case Sign::Zero: break;
      case Sign::Positive: any_positive = true; all_zero = false; break;
      case Sign::Negative: any_negative = true; all_zero = false; break;
      case Sign::NonNegative: any_nonnegative = true; all_zero = false; break;
      case Sign::NonPositive: any_nonpositive = true; all_zero = false; break;
      case Sign::NonZero: return Sign::Unknown;   // |valor|!=0 sem direção: soma vira indecisa

      case Sign::Unknown:
      default: break;
    }
  }
  if (all_zero) return Sign::Zero;
  const bool pos_family = any_positive || any_nonnegative;
  const bool neg_family = any_negative || any_nonpositive;
  if (pos_family && !neg_family) return any_positive ? Sign::Positive : Sign::NonNegative;
  if (neg_family && !pos_family) return any_negative ? Sign::Negative : Sign::NonPositive;
  return Sign::Unknown;   // sentidos mistos sem dominância provada
}

/**
 * @details Combina os sinais dos filhos de um produto.
 * @param parts Sinais dos fatores do produto.
 * @return Sinal do produto, ou Unknown quando o sinal não é determinável conservadoramente.
 * @note Qualquer fator Zero torna o produto Zero; Unknown em qualquer fator contamina.
 */
Sign combine_product(const std::vector<Sign>& parts) {
  if (parts.empty()) return Sign::Unknown;
  bool seen_zero = false;
  bool any_weak = false;          // algum fator fraco (>=0 / <=0: pode ser zero)
  bool all_strict = true;         // todos Positive/Negative estritos
  bool all_sign_known = true;     // todos Positive/Negative/NonNegative/NonPositive
  bool all_nonzero = true;        // todos Positive/Negative/NonZero (não-nulos)
  int negative_side = 0;          // paridade de fatores do lado negativo (Negative/NonPositive)
  for (const Sign part : parts) {
    switch (part) {
      case Sign::Zero: seen_zero = true; all_strict = false; all_sign_known = false; all_nonzero = false; break;
      case Sign::Positive: break;
      case Sign::Negative: ++negative_side; break;
      case Sign::NonNegative: any_weak = true; all_strict = false; all_nonzero = false; break;
      case Sign::NonPositive: any_weak = true; ++negative_side; all_strict = false; all_nonzero = false; break;
      case Sign::NonZero: all_strict = false; all_sign_known = false; break;
      case Sign::Unknown: return Sign::Unknown;
      default: break;
    }
  }
  if (seen_zero) return Sign::Zero;
  if (all_strict) return (negative_side % 2 != 0) ? Sign::Negative : Sign::Positive;
  // Fator fraco (>=0 / <=0) pode ser zero: o produto só herda o lado fraco
  // (paridade do lado negativo), nunca estricteza de um irmão estrito.
  if (all_sign_known)
    return (negative_side % 2 != 0) ? Sign::NonPositive : Sign::NonNegative;
  // Fator NonZero de direção desconhecida: só o fato de ser não-nulo sobra,
  // e só quando nenhum fator pode ser zero.
  if (all_nonzero && !any_weak) return Sign::NonZero;
  return Sign::Unknown;
}

/**
 * @details Determina o sinal de uma expressão apenas a partir de hipóteses declaradas.
 * @param expression Expressão a avaliar.
 * @param hypotheses Hipóteses declaradas a consultar.
 * @return Sinal indicado por hipótese, ou Unknown quando nenhuma hipótese se aplica.
 * @note Reconhece positive/nonzero e comparações com zero (maior, menor ou igual).
 */
Sign sign_from_hypotheses(const Expression& expression, const Assumptions& hypotheses) {
  if (hypotheses.has_positive(expression)) return Sign::Positive;
  if (hypotheses.has_nonzero(expression)) return Sign::NonZero;
  const Expression zero = number(0);
  for (const Assumption& item : hypotheses.items()) {
    if (item.kind == PredicateKind::Greater && item.lhs == expression &&
        item.rhs.try_rational() && item.rhs.try_rational()->is_zero())
      return Sign::Positive;
    if (item.kind == PredicateKind::Less && item.lhs == expression &&
        item.rhs.try_rational() && item.rhs.try_rational()->is_zero())
      return Sign::Negative;
    if (item.kind == PredicateKind::Equal &&
        ((item.lhs == expression && item.rhs.try_rational() && item.rhs.try_rational()->is_zero()) ||
         (item.rhs == expression && item.lhs.try_rational() && item.lhs.try_rational()->is_zero())))
      return Sign::Zero;
  }
  return Sign::Unknown;
}

/**
 * @details Indica se alguma folha da expressão é um nó Complex.
 * @param expression Expressão a percorrer.
 * @return true quando há nó Complex em qualquer profundidade.
 * @note Entrada nula devolve false.
 */
bool contains_complex(const Expression& expression) {
  if (expression.is_null()) return false;
  if (is_complex_number(expression)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression child = ast_arg_at(expression, ast_arg_i);
    if (contains_complex(child)) return true;
  }
  return false;
}

/**
 * @details Classifica o sinal de uma expressão sob hipóteses, de forma conservadora.
 * @param expression Expressão a classificar.
 * @param hypotheses Hipóteses declaradas a consultar.
 * @return Sinal estabelecido, ou Unknown quando o sinal não é determinado.
 * @note Sem prova retorna Unknown; operandos Complex devolvem Unknown.
 */
Sign classify(const Expression& expression, const Assumptions& hypotheses) {
  if (expression.is_null()) return Sign::Unknown;
  const Sign hypothesized = sign_from_hypotheses(expression, hypotheses);
  if (hypothesized != Sign::Unknown) return hypothesized;
  // Switch 1 por família -> subtipo (folhas escalares): Rational, Approximate
  // e Constant(pi/e) retornam; demais caem na checagem contains_complex.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational: {
          const auto value = expression.try_rational();  // valor próprio: *optional temporário pendura
          if (!value) return Sign::Unknown;
          if (value->is_zero()) return Sign::Zero;
          return value->is_negative() ? Sign::Negative : Sign::Positive;
        }
        case NumericNodeType::Approximate: {
          const double value = expression.numeric_payload();  // double é valor exato, não classe de equivalência
          if (value == 0.0) return Sign::Zero;
          return value < 0.0 ? Sign::Negative : Sign::Positive;
        }
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Constant:
          if (is_constant_named(expression, "pi") || is_constant_named(expression, "e"))
            return Sign::Positive;  // π, e > 0 (prova estrutural, não hipótese)
          break;
        case AtomicNodeType::Symbol:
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
  if (contains_complex(expression)) return Sign::Unknown;   // rota Complex fora destas regras

  // Switch 2 por família -> subtipo (compostos): Add, Mul, Pow, Fn.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: {
          if (const auto folded = eval_exact(expression))
            return folded->is_zero() ? Sign::Zero
                                     : (folded->is_negative() ? Sign::Negative : Sign::Positive);
          std::vector<Sign> parts;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression term = ast_arg_at(expression, ast_arg_i);
            parts.push_back(classify(term, hypotheses));
          }
          return combine_sum(parts);
        }
        case AlgebraicNodeType::Mul: {
          if (const auto folded = eval_exact(expression))
            return folded->is_zero() ? Sign::Zero
                                     : (folded->is_negative() ? Sign::Negative : Sign::Positive);
          std::vector<Sign> parts;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression factor = ast_arg_at(expression, ast_arg_i);
            parts.push_back(classify(factor, hypotheses));
          }
          return combine_product(parts);
        }
        case AlgebraicNodeType::Pow: {
          if (ast_arg_count(expression) != 2) return Sign::Unknown;
          // Raiz quadrada principal (forma canônica pow(x,1/2)): ramo não-negativo em ℝ.
          if (ast_arg_at(expression, 1) == rational(1, 2)) return Sign::NonNegative;
          const auto exponent = ast_arg_at(expression, 1).try_rational();
          if (!exponent) return Sign::Unknown;
          if (exponent->is_zero()) {
            // x⁰ = 1 só com base não-nula provada: base zero é 0⁰ (DEC-13,
            // indefinido) — nunca Positive para 0^0.
            if (classify(ast_arg_at(expression, 0), hypotheses) == Sign::Zero) return Sign::Unknown;
            return Sign::Positive;
          }
          if (!exponent->is_integer()) {
            // Expoente racional p/q (forma reduzida). q ímpar: raiz real,
            // sinal preservado (p ímpar ⇒ sinal da base; p par ⇒ >= 0).
            // q par: ramo principal (definido só para base >= 0): base
            // negativa => Unknown (nunca o sinal da base); base positiva
            // => Positive (p/ q != 0); p par e expoente > 0 => NonNegative.
            const Integer p = exponent->numerator();
            const Integer q = exponent->denominator();
            if (!p.fits_long_long() || !q.fits_long_long()) return Sign::Unknown;
            const Sign base = classify(ast_arg_at(expression, 0), hypotheses);
            if (base == Sign::Zero) return exponent->is_negative() ? Sign::Unknown : Sign::Zero;
            if (q.to_long_long() % 2 == 0) {
              if (base == Sign::Positive) return Sign::Positive;
              if (base == Sign::Negative) return Sign::Unknown;
              if (p.to_long_long() % 2 == 0 && exponent->sign() > 0) return Sign::NonNegative;
              if (base == Sign::NonNegative && exponent->sign() > 0) return Sign::NonNegative;
              return Sign::Unknown;
            }
            return (p.to_long_long() % 2 == 0) ? Sign::NonNegative : base;
          }
          if (!exponent->numerator().fits_long_long()) return Sign::Unknown;
          const long long k = exponent->numerator().to_long_long();
          if (k < -kMaxPower || k > kMaxPower) return Sign::Unknown;
          const Sign base = classify(ast_arg_at(expression, 0), hypotheses);
          if (base == Sign::Zero) return k > 0 ? Sign::Zero : Sign::Unknown;  // 0^(-k) é pólo, não zero
          if (k % 2 == 0) {
            // Par: > 0 quando a base é não-nula provada (inclui k < 0, cujo
            // valor é 1/(base^|k|)); só >= 0 quando a base pode ser zero.
            return (base == Sign::Positive || base == Sign::Negative || base == Sign::NonZero)
                       ? Sign::Positive
                       : Sign::NonNegative;
          }
          return base;  // ímpar: mesmo sinal da base (crescente strict)
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: {
          if (ast_arg_count(expression) == 0) return Sign::Unknown;
          // sin/cos/tan de múltiplo racional de pi: valor exato tabelado
          // (eval_exact / pi_special_at) decide o sinal; argumento simbólico
          // (afim ou não) fica Unknown aqui — prove() cobre quadrantes com
          // limites racionais do argumento.
          if (ast_arg_count(expression) == 1 &&
              (expression.fn_kind() == FnKind::Sin || expression.fn_kind() == FnKind::Cos ||
               expression.fn_kind() == FnKind::Tan)) {
            if (const auto exact = eval_exact(expression))
              return exact->is_zero() ? Sign::Zero
                                      : (exact->is_negative() ? Sign::Negative : Sign::Positive);
            // sin(0) = tan(0) = 0 e cos(0) = 1 exatos (argumento racional 0).
            if (const auto arg0 = ast_arg_at(expression, 0).try_rational(); arg0 && arg0->is_zero()) {
              if (expression.fn_kind() == FnKind::Cos) return Sign::Positive;
              return Sign::Zero;
            }
          }
          if (expression.fn_kind() == FnKind::Abs) {
            const Sign arg = classify(ast_arg_at(expression, 0), hypotheses);
            if (arg == Sign::Zero) return Sign::Zero;
            if (arg == Sign::Unknown) return Sign::NonNegative;   // |x| >= 0 sempre (spec §8)
            return Sign::Positive;                                // |±algo≠0| > 0
          }
          if (expression.fn_kind() == FnKind::Exp && ast_arg_count(expression) == 1)
            return Sign::Positive;   // e^x > 0 para todo x real (spec §7: exp é ℝ↑ sempre positiva)
          return Sign::Unknown;      // sin/cos/log/... sem prova local: AUSÊNCIA honesta
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          return Sign::Unknown;      // Symbol/Constant/List/...: ausência
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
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
  return Sign::Unknown;   // default: tipos fora da cadeia (Logic, Sum, Integral, ...)
}

}  // namespace

std::string_view sign_name(Sign sign) {
  switch (sign) {
    case Sign::Negative: return "negative";
    case Sign::NonPositive: return "nonpositive";
    case Sign::Zero: return "zero";
    case Sign::NonNegative: return "nonnegative";
    case Sign::Positive: return "positive";
    case Sign::NonZero: return "nonzero";
    case Sign::Unknown: return "unknown";
  }
  return "unknown";
}

bool sign_implies(Sign known, Sign wanted) {
  if (known == wanted) return true;
  if (wanted == Sign::Unknown) return true;   // toda classificação é compatível com "não sei"
  if (known == Sign::Unknown) return false;   // Unknown NÃO implica nada (nem outro Unknown)
  switch (known) {
    case Sign::Positive:
      return wanted == Sign::NonNegative || wanted == Sign::NonZero;
    case Sign::Negative:
      return wanted == Sign::NonPositive || wanted == Sign::NonZero;
    case Sign::Zero:
      return wanted == Sign::NonNegative || wanted == Sign::NonPositive;

    case Sign::NonPositive:

    case Sign::NonNegative:

    case Sign::NonZero:

    case Sign::Unknown:
    default:
      return false;   // NonPositive/NonZero não enfraquecem para classes estritas
  }
}

Sign sign_of(const Expression& expression, const Assumptions& hypotheses) {
  if (expression.is_null() || contains_complex(expression)) return Sign::Unknown;
  // Two sound routes, merged by lattice strength (never by precedence):
  // prove() (SOS / Gram / intervals / Pow-Mul rules, only True verdicts;
  // Zero first via both weak signs so 0 does not degrade to NonNegative)
  // and classify() (structural fold, hypotheses, sin/cos at pi multiples).
  // A route returning a weaker sign (e.g. prove NonZero for x/y with
  // positive x,y) must not pre-empt a stronger one (classify Positive).
  // Conflict between incomparable decided signs => Unknown (conservative).
  Sign proved = Sign::Unknown;
  if (prove(expression, Property::NonNegative, hypotheses) == TruthValue::True &&
      prove(expression, Property::NonPositive, hypotheses) == TruthValue::True)
    proved = Sign::Zero;
  else if (prove(expression, Property::Positive, hypotheses) == TruthValue::True) proved = Sign::Positive;
  else if (prove(expression, Property::Negative, hypotheses) == TruthValue::True) proved = Sign::Negative;
  else if (prove(expression, Property::NonNegative, hypotheses) == TruthValue::True) proved = Sign::NonNegative;
  else if (prove(expression, Property::NonPositive, hypotheses) == TruthValue::True) proved = Sign::NonPositive;
  else if (prove(expression, Property::NonZero, hypotheses) == TruthValue::True) proved = Sign::NonZero;
  const Sign structural = classify(expression, hypotheses);
  if (proved == structural) return proved;
  if (proved == Sign::Unknown) return structural;
  if (structural == Sign::Unknown) return proved;
  if (sign_implies(proved, structural)) return proved;
  if (sign_implies(structural, proved)) return structural;
  return Sign::Unknown;  // decided signs disagree: absence, never a guess
}

const char* relation_verdict_name(RelationVerdict verdict) {
  switch (verdict) {
    case RelationVerdict::True_: return "true";
    case RelationVerdict::False_: return "false";
    case RelationVerdict::Undecided: return "undecided";
  }
  return "undecided";
}

RelationWitness verify_relation(const Expression& relation,
                                const std::vector<Replacement>& bindings) {
  RelationWitness witness;
  const auto parsed = relation_from_expression(relation);
  if (!parsed) {
    witness.reason = "relation_expected";   // entrada fora do domínio: node relacional binário
    return witness;
  }
  for (const Replacement& binding : bindings) {
    if (binding.from.is_null() || binding.to.is_null()) {
      witness.reason = "binding_incomplete";
      return witness;
    }
  }
  // Aridade 2 garantida por relation_from_expression acima.
  const Expression lhs = simplify(substitute(ast_arg_at(relation, 0), bindings));
  const Expression rhs = simplify(substitute(ast_arg_at(relation, 1), bindings));

  // CAMADA 1 — EXATA: ambos os lados dobram em ℚ ⇒ ordem canônica decide (com prova).
  if (const auto left = eval_exact(lhs)) {
    if (const auto right = eval_exact(rhs)) {
      // A ordenação recai sobre os VALORES avaliados (nós racionais canônicos), nunca sobre
      // as formas simbólicas — sin(π/6) e 1/2 são o MESMO valor para compare_values.
      if (const auto verdict = decide_by_order(
              compare_values(canon_rat_expr(*left), canon_rat_expr(*right)), *parsed)) {
        witness.verdict = *verdict;
        witness.exact = true;
        return witness;
      }
    }
  }
  // Reflexividade/identidade estrutural após dobra (§2): lados IGUAIS decidem sem avaliação.
  if (lhs == rhs) {
    witness.verdict = (*parsed == Relation::Equal || *parsed == Relation::LessEqual ||
                       *parsed == Relation::GreaterEqual)
                          ? RelationVerdict::True_
                          : RelationVerdict::False_;
    witness.exact = true;
    return witness;
  }

  // CAMADA 2 — DOUBLE ROTULADO: decisão com folga derivada da config de precisão da máquina;
  // exact=false carrega o rótulo honesto (valores em lhs/rhs são a base usada). NUNCA promotion
  // silenciosa: quem lê o witness sabe que a base foi approximate.
  const std::optional<double> left = eval_double(lhs);
  const std::optional<double> right = eval_double(rhs);
  if (left && right) {
    const double tolerance =
        machine_default_tolerance() *
        std::max(1.0, std::max(std::fabs(*left), std::fabs(*right)));
    if (std::fabs(*left - *right) > tolerance) {
      witness.lhs = *left;
      witness.rhs = *right;
      witness.exact = false;
      const bool less = *left < *right;
      const bool equal = *left == *right;
      switch (*parsed) {
        case Relation::Equal: witness.verdict = equal ? RelationVerdict::True_ : RelationVerdict::False_; break;
        case Relation::NotEqual: witness.verdict = equal ? RelationVerdict::False_ : RelationVerdict::True_; break;
        case Relation::Less: witness.verdict = less ? RelationVerdict::True_ : RelationVerdict::False_; break;
        case Relation::LessEqual: witness.verdict = less || equal ? RelationVerdict::True_ : RelationVerdict::False_; break;
        case Relation::Greater: witness.verdict = !less && !equal ? RelationVerdict::True_ : RelationVerdict::False_; break;
        case Relation::GreaterEqual: witness.verdict = !less ? RelationVerdict::True_ : RelationVerdict::False_; break;
      }
      return witness;
    }
    witness.reason = "comparison_within_machine_tolerance";
    return witness;
  }

  // CAMADA 3 — AUSÊNCIA nomeada: nem ℚ nem double cobriram os lados.
  witness.reason = "ordering_not_decidable";
  return witness;
}

RelationWitness verify_constraint(const InequalityConstraint& constraint,
                                  const std::vector<Replacement>& bindings) {
  const auto node = constraint_to_expression(constraint);
  if (!node) {
    RelationWitness witness;
    witness.reason = "relation_expected";
    return witness;
  }
  return verify_relation(*node, bindings);
}

// [L-INEQ residual (c)] Soma de termos não-estritos de um lado com um termo
// estrito: x^2+y^2 com nonzero(x) (x^2 estrito, y^2 não-estrito), x^2+y^2+1
// (constante estrita), (x-y)^2+1. Cada termo é decidido por prove() ou por
// ser (coeficiente de sinal compatível) * (potência par positiva de uma
// base), cujo sinal estrito é exatamente nonzero(base) provado. Somente
// soma de termos TODOS não-estritos do mesmo lado, com ao menos um estrito,
// prova o estrito — nunca inferência de um termo isolado.
namespace {
struct TermSignInfo {
  bool nonstrict = false;
  bool strict = false;
};

bool even_positive_exponent(const Expression& exponent, long long* out) {
  const auto value = exponent.try_rational();
  if (!value || !value->is_integer() || !value->numerator().fits_long_long()) return false;
  const long long n = value->numerator().to_long_long();
  if (n <= 0 || n % 2 != 0) return false;
  if (out) *out = n;
  return true;
}

TermSignInfo term_sign_info(const Expression& term, bool want_positive,
                            const Assumptions& assumptions) {
  TermSignInfo info;
  if (const auto literal = term.try_rational()) {
    info.nonstrict = want_positive ? !literal->is_negative() : literal->sign() <= 0;
    info.strict = want_positive ? literal->sign() > 0 : literal->is_negative();
    return info;
  }
  auto even_power_sign = [&](const Expression& base, long long coeff_sign) -> bool {
    return coeff_sign != 0 && (want_positive ? coeff_sign > 0 : coeff_sign < 0) &&
           prove(base, Property::NonZero, assumptions) == TruthValue::True;
  };
  if (term.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(term) == 2) {
    if (even_positive_exponent(ast_arg_at(term, 1), nullptr)) {
      // Potência par é >= 0: não-estrita só na direção positiva.
      info.nonstrict = want_positive;
      info.strict = want_positive && even_power_sign(ast_arg_at(term, 0), 1);
      return info;
    }
  }
  if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
    Rational coeff(1);
    std::vector<Expression> rest;
    for (const Expression& factor : factors) {
      if (const auto literal = factor.try_rational())
        coeff = canon_rat_mul(coeff, *literal);
      else
        rest.push_back(factor);
    }
    if (rest.size() == 1u && rest.front().type() == identity_of(AlgebraicNodeType::Pow) &&
        ast_arg_count(rest.front()) == 2 &&
        even_positive_exponent(ast_arg_at(rest.front(), 1), nullptr)) {
      info.nonstrict = (want_positive ? !coeff.is_negative() : coeff.sign() <= 0);
      info.strict = even_power_sign(ast_arg_at(rest.front(), 0), coeff.sign());
      return info;
    }
  }
  info.strict = prove(term, want_positive ? Property::Positive : Property::Negative,
                      assumptions) == TruthValue::True;
  info.nonstrict = info.strict ||
                   prove(term, want_positive ? Property::NonNegative : Property::NonPositive,
                         assumptions) == TruthValue::True;
  return info;
}

bool prove_strict_by_sum(const Expression& difference, const Assumptions& assumptions,
                         bool want_positive) {
  std::vector<Expression> terms;
  if (difference.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(difference, identity_of(AlgebraicNodeType::Add), terms);
  else
    terms.push_back(difference);
  if (terms.empty()) return false;
  bool any_strict = false;
  for (const Expression& term : terms) {
    const TermSignInfo info = term_sign_info(term, want_positive, assumptions);
    if (!info.nonstrict) return false;
    any_strict = any_strict || info.strict;
  }
  return any_strict;
}
}  // namespace

StrictInequalityDecision decide_strict_inequality(const Expression& lhs, const Expression& rhs,
                                                  const Assumptions& assumptions) {
  StrictInequalityDecision decision;
  if (lhs.is_null() || rhs.is_null()) {
    decision.reason = "relation_expected";
    return decision;
  }
  // lhs < rhs  <=>  rhs - lhs > 0. A diferença é montada sem dobra: prove() lê
  // Add/Mul/Pow diretamente (interval_of/quadratic_coeffs), e qualquer fold
  // canônico seria inútil aqui. Não há avaliação em double nesta fatia.
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  switch (prove(difference, Property::Positive, assumptions)) {
    case TruthValue::True: decision.verdict = RelationVerdict::True_; break;
    case TruthValue::False: decision.verdict = RelationVerdict::False_; break;
    case TruthValue::Unknown:
      // [L-INEQ residual (c)] soma de quadrados / termos não-estritos
      // (elimina variáveis por NonNegative/NonZero, sem caso-split).
      if (prove_strict_by_sum(difference, assumptions, true))
        decision.verdict = RelationVerdict::True_;
      else if (prove_strict_by_sum(difference, assumptions, false))
        decision.verdict = RelationVerdict::False_;
      else
        decision.reason = "strict_sign_not_proved";
      break;
  }
  return decision;
}

// --- [L-INEQ camada 2] Partição por pontos críticos ---------------------------
namespace {

struct IntervalBoundary {
  Rational lo;   // certificado racional: raiz em (lo, hi), ou lo == hi (ponto exato)
  Rational hi;
  Expression expr;  // ponto crítico exato publicado (racional ou radical do solver)
};

Expression interval_rat_to_expr(const Rational& value) {
  return simplify(number(value.numerator()) / number(value.denominator()));
}

void interval_sort_dedupe(std::vector<IntervalBoundary>& boundaries) {
  std::sort(boundaries.begin(), boundaries.end(), [](const IntervalBoundary& a, const IntervalBoundary& b) {
    if (a.lo != b.lo) return a.lo < b.lo;
    return a.hi < b.hi;
  });
  std::vector<IntervalBoundary> unique;
  for (const IntervalBoundary& boundary : boundaries) {
    bool duplicate = false;
    for (const IntervalBoundary& prior : unique)
      if (prior.lo == boundary.lo && prior.hi == boundary.hi) duplicate = true;
    if (!duplicate) unique.push_back(boundary);
  }
  boundaries.swap(unique);
}

bool interval_is_provably_imaginary(const Expression& value) {
  if (value.type() == identity_of(AtomicNodeType::Constant) && is_constant_named(value, "I"))
    return true;
  if (value.type() == identity_of(AlgebraicNodeType::Mul)) {
    bool saw_i = false;
    std::vector<Expression> factors;
    canon_flatten(value, identity_of(AlgebraicNodeType::Mul), factors);
    for (const Expression& factor : factors) {
      if (factor.type() == identity_of(AtomicNodeType::Constant) && is_constant_named(factor, "I"))
        saw_i = true;
      else if (!factor.try_rational()) return false;
    }
    return saw_i;
  }
  return false;
}

bool interval_root_verified(const Expression& poly, const Expression& value,
                            const Expression& variable) {
  const Expression expanded = expand(poly);
  const Expression substituted =
      substitute(expanded, std::vector<Replacement>{Replacement{variable, value}});
  const Expression folded = simplify(expand(simplify(substituted)));
  return folded == number(0);
}

std::optional<double> interval_rat_to_double(const Rational& value) {
  if (!value.numerator().fits_long_long() || !value.denominator().fits_long_long())
    return std::nullopt;
  return static_cast<double>(value.numerator().to_long_long()) /
         static_cast<double>(value.denominator().to_long_long());
}

// Zeros reais de um polinômio univariado via solve() (completo, com rootness
// por substituição); irracionais ganham certificado de localização por
// isolamento Sturm. Devolve false com motivo nomeado em *refusal.
bool interval_collect_criticals(const Expression& poly, const Expression& variable,
                                std::vector<IntervalBoundary>* out, const char** refusal) {
  SolutionSet roots = solve({cond_equal(poly, number(0))}, std::vector<Expression>{variable},
                            Assumptions(), SolveOptions());
  if (roots.failure != FailureKind::None ||
      (!roots.proven_empty() && roots.status != SolveStatus::Complete)) {
    *refusal = "interval_layer_critical_points_incomplete";
    return false;
  }
  std::vector<Rational> rational_roots;
  std::vector<Expression> irrational_roots;
  if (!roots.proven_empty()) {
    for (const auto& assignment_set : roots.solutions) {
      for (const auto& rule : assignment_set) {
        if (is_complex_number(rule.to) && ast_arg_count(rule.to) == 2u) {
          const auto im_raw = ast_arg_at(rule.to, 1).try_rational();
          if (im_raw && !im_raw->is_zero()) continue;  // complexo genuíno: fora do eixo real
        }
        const Expression value = simplify(rule.to);
        if (interval_is_provably_imaginary(value)) continue;
        if (is_complex_number(value) && ast_arg_count(value) == 2u) {
          const auto im = ast_arg_at(value, 1).try_rational();
          if (im && im->is_zero()) {
            const auto re = ast_arg_at(value, 0).try_rational();
            if (re) {
              rational_roots.push_back(*re);
              continue;
            }
          } else if (im) {
            continue;
          }
        }
        if (const auto rational = value.try_rational()) {
          if (!interval_root_verified(poly, value, variable)) {
            *refusal = "interval_layer_critical_root_not_verified";
            return false;
          }
          rational_roots.push_back(*rational);
          continue;
        }
        if (!interval_root_verified(poly, value, variable)) {
          *refusal = "interval_layer_critical_root_not_verified";
          return false;
        }
        bool duplicate = false;
        for (const Expression& prior : irrational_roots)
          if (prior == value) duplicate = true;
        if (!duplicate) irrational_roots.push_back(value);
      }
    }
  }
  for (const Rational& root : rational_roots)
    out->push_back(IntervalBoundary{root, root, interval_rat_to_expr(root)});
  if (!irrational_roots.empty()) {
    const RootIsolationResult iso = isolate_real_roots(poly, variable);
    if (!iso.ok() || !iso.complete) {
      *refusal = "interval_layer_isolation_incomplete";
      return false;
    }
    std::vector<const IsolatedRealRoot*> open_leaves;
    for (const IsolatedRealRoot& leaf : iso.roots)
      if (!leaf.point_exact) open_leaves.push_back(&leaf);
    if (open_leaves.size() != irrational_roots.size()) {
      *refusal = "interval_layer_isolation_incomplete";
      return false;
    }
    std::vector<std::size_t> leaf_user(open_leaves.size(), std::size_t(-1));
    for (const Expression& root : irrational_roots) {
      const Expression approximated = n_evaluate(root);
      if (approximated.type() != identity_of(NumericNodeType::Approximate)) {
        *refusal = "interval_layer_isolation_incomplete";
        return false;
      }
      const double probe = approximated.numeric_payload();
      std::size_t found = std::size_t(-1);
      std::size_t hits = 0;
      for (std::size_t j = 0; j < open_leaves.size(); ++j) {
        const auto lo = interval_rat_to_double(open_leaves[j]->interval.lower());
        const auto hi = interval_rat_to_double(open_leaves[j]->interval.upper());
        if (!lo || !hi) {
          *refusal = "interval_layer_isolation_incomplete";
          return false;
        }
        if (probe > *lo && probe < *hi) {
          found = j;
          ++hits;
        }
      }
      if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) {
        *refusal = "interval_layer_isolation_incomplete";
        return false;
      }
      leaf_user[found] = 1;
      out->push_back(IntervalBoundary{open_leaves[found]->interval.lower(),
                                      open_leaves[found]->interval.upper(), root});
    }
  }
  interval_sort_dedupe(*out);
  return true;
}

// Fração única de together(): Pow de expoente negativo inteiro vira
// denominador; expoente negativo não inteiro está fora da família racional.
std::optional<std::pair<Expression, Expression>> interval_split_rational_form(
    const Expression& form) {
  auto negative_integer_exp = [](const Expression& exponent) -> std::optional<long long> {
    const auto value = exponent.try_rational();
    if (!value || !value->is_integer() || !value->numerator().fits_long_long())
      return std::nullopt;
    return value->numerator().to_long_long();
  };
  if (form.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(form) == 2u) {
    if (const auto exponent = negative_integer_exp(ast_arg_at(form, 1)); exponent && *exponent < 0)
      return std::pair{number(1), pow(ast_arg_at(form, 0), number(-*exponent))};
    return std::pair{form, number(1)};
  }
  if (form.type() != identity_of(AlgebraicNodeType::Mul)) return std::pair{form, number(1)};
  std::vector<Expression> num_factors, den_bases;
  for (std::size_t i = 0; i < ast_arg_count(form); ++i) {
    const Expression& factor = ast_arg_at(form, i);
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2u) {
      if (const auto exponent = negative_integer_exp(ast_arg_at(factor, 1))) {
        if (*exponent < 0) {
          den_bases.push_back(pow(ast_arg_at(factor, 0), number(-*exponent)));
          continue;
        }
      } else if (const auto exponent = ast_arg_at(factor, 1).try_rational();
                 exponent && exponent->sign() < 0) {
        return std::nullopt;
      }
    }
    num_factors.push_back(factor);
  }
  return std::pair{
      num_factors.empty() ? number(1)
                          : (num_factors.size() == 1u ? num_factors[0] : make_mul(num_factors)),
      den_bases.empty() ? number(1)
                        : (den_bases.size() == 1u ? den_bases[0] : make_mul(den_bases))};
}

}  // namespace

StrictInequalityIntervalDecision decide_strict_inequality_by_intervals(
    const Expression& lhs, const Expression& rhs, const Expression& variable) {
  StrictInequalityIntervalDecision decision;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = "relation_expected";
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    // Diferença constante: uma célula única, decidida pela camada prove().
    switch (prove(difference, Property::Positive)) {
      case TruthValue::True:
        decision.intervals.push_back(StrictInequalityInterval{
            negative_infinity(), positive_infinity(), RelationVerdict::True_});
        decision.complete = true;
        break;
      case TruthValue::False:
        decision.intervals.push_back(StrictInequalityInterval{
            negative_infinity(), positive_infinity(), RelationVerdict::False_});
        decision.complete = true;
        break;
      case TruthValue::Unknown:
        decision.reason = "strict_sign_not_proved";
        break;
    }
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = "interval_layer_non_univariate";
    return decision;
  }
  const Expression rational_form = together(difference);
  if (rational_form.is_null()) {
    decision.reason = "interval_layer_non_rational";
    return decision;
  }
  const auto split = interval_split_rational_form(rational_form);
  if (!split) {
    decision.reason = "interval_layer_non_rational";
    return decision;
  }
  const DegreeResult num_degree = degree(split->first, variable);
  const DegreeResult den_degree = degree(split->second, variable);
  if (!num_degree.is_polynomial || !den_degree.is_polynomial || den_degree.is_zero) {
    decision.reason = "interval_layer_non_rational";
    return decision;
  }
  std::vector<IntervalBoundary> boundaries;
  const char* refusal = nullptr;
  if (!num_degree.is_zero &&
      !interval_collect_criticals(split->first, variable, &boundaries, &refusal)) {
    decision.reason = refusal;
    return decision;
  }
  if (!den_degree.is_zero && den_degree.degree != 0) {
    std::vector<IntervalBoundary> den_boundaries;
    if (!interval_collect_criticals(split->second, variable, &den_boundaries, &refusal)) {
      decision.reason = refusal;
      return decision;
    }
    boundaries.insert(boundaries.end(), den_boundaries.begin(), den_boundaries.end());
    interval_sort_dedupe(boundaries);
  }
  for (const IntervalBoundary& boundary : boundaries) decision.critical_points.push_back(boundary.expr);
  // Amostragem EXATA por célula aberta: ponto racional derivado dos
  // certificados (lo_0-1 / ponto médio (hi_i+lo_{i+1})/2 / hi_k+1). Como
  // cada raiz vive estritamente no seu certificado, a amostra cai na célula
  // e o valor dobra exato em ℚ — double nunca decide aqui.
  bool all_decided = true;
  for (std::size_t i = 0; i <= boundaries.size(); ++i) {
    StrictInequalityInterval interval;
    interval.lower = i == 0 ? negative_infinity() : boundaries[i - 1].expr;
    interval.upper =
        i == boundaries.size() ? positive_infinity() : boundaries[i].expr;
    std::optional<Rational> sample;
    if (boundaries.empty()) {
      sample = Rational(0);
    } else if (i == 0) {
      sample = canon_rat_add(boundaries.front().lo, Rational(-1));
    } else if (i == boundaries.size()) {
      sample = canon_rat_add(boundaries.back().hi, Rational(1));
    } else {
      sample = canon_rat_div(canon_rat_add(boundaries[i - 1].hi, boundaries[i].lo), Rational(2));
    }
    if (!sample) {
      interval.verdict = RelationVerdict::Undecided;
      all_decided = false;
    } else {
      const Expression at_sample = simplify(substitute(
          rational_form, std::vector<Replacement>{Replacement{variable, interval_rat_to_expr(*sample)}}));
      const auto value = expand(at_sample).try_rational();
      if (!value) {
        interval.verdict = RelationVerdict::Undecided;
        all_decided = false;
      } else {
        interval.verdict = value->sign() > 0 ? RelationVerdict::True_ : RelationVerdict::False_;
      }
    }
    decision.intervals.push_back(interval);
  }
  decision.complete = all_decided;
  if (!all_decided) decision.reason = "interval_layer_sample_not_decidable";
  return decision;
}

// --- [L-INEQ residual (a)] Não-estritos: estrito + igualdade -----------------------
NonStrictInequalityDecision decide_non_strict_inequality(const Expression& lhs, const Expression& rhs,
                                                         const Assumptions& assumptions) {
  NonStrictInequalityDecision decision;
  if (lhs.is_null() || rhs.is_null()) {
    decision.reason = "relation_expected";
    return decision;
  }
  // Dobrar a diferença primeiro: x <= x+1 tem diferença formal x+1-x,
  // cuja prova de sinal só aparece após simplify (=> 1). prove() lê a
  // forma dobrada (Add/Mul/Pow) sem perda.
  const Expression difference = simplify(make_add({rhs, make_mul({number(-1), lhs})}));
  // Não-estrito é estrito OU igualdade: primeiro o sinal não-estrito direto,
  // depois estrito/negativo, depois a igualdade (forma dobrada ou ambos os
  // sinais não-estritos provados), depois <= 0 sem zero (NonPositive+NonZero).
  if (prove(difference, Property::NonNegative, assumptions) == TruthValue::True) {
    decision.verdict = RelationVerdict::True_;
    return decision;
  }
  if (prove(difference, Property::Negative, assumptions) == TruthValue::True) {
    decision.verdict = RelationVerdict::False_;
    return decision;
  }
  if (decide_strict_inequality(lhs, rhs, assumptions).verdict == RelationVerdict::True_) {
    decision.verdict = RelationVerdict::True_;
    return decision;
  }
  const bool equality_proved =
      simplify(difference) == number(0) ||
      (prove(difference, Property::NonNegative, assumptions) == TruthValue::True &&
       prove(difference, Property::NonPositive, assumptions) == TruthValue::True);
  if (equality_proved) {
    decision.verdict = RelationVerdict::True_;
    return decision;
  }
  if (prove(difference, Property::NonPositive, assumptions) == TruthValue::True &&
      prove(difference, Property::NonZero, assumptions) == TruthValue::True) {
    decision.verdict = RelationVerdict::False_;
    return decision;
  }
  decision.reason = "non_strict_sign_not_proved";
  return decision;
}

NonStrictInequalityIntervalDecision decide_non_strict_inequality_by_intervals(
    const Expression& lhs, const Expression& rhs, const Expression& variable) {
  NonStrictInequalityIntervalDecision decision;
  const StrictInequalityIntervalDecision strict =
      decide_strict_inequality_by_intervals(lhs, rhs, variable);
  if (!strict.intervals.empty()) {
    decision.intervals.reserve(strict.intervals.size());
    for (const StrictInequalityInterval& cell : strict.intervals)
      decision.intervals.push_back(NonStrictInequalityInterval{cell.lower, cell.upper, cell.verdict});
  }
  decision.critical_points = strict.critical_points;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = "relation_expected";
    return decision;
  }
  if (strict.intervals.empty()) {
    decision.reason = strict.reason;
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  bool all_classified = true;
  for (const Expression& point : decision.critical_points) {
    const Expression at_point = simplify(substitute(
        difference, std::vector<Replacement>{Replacement{variable, point}}));
    const auto value = expand(at_point).try_rational();
    if (value && value->is_zero()) {
      decision.critical_verdicts.push_back(RelationVerdict::True_);
    } else {
      decision.critical_verdicts.push_back(RelationVerdict::Undecided);
      all_classified = false;
    }
  }
  bool all_cells_decided = !decision.intervals.empty();
  for (const NonStrictInequalityInterval& cell : decision.intervals)
    if (cell.verdict == RelationVerdict::Undecided) all_cells_decided = false;
  decision.complete = strict.complete && all_cells_decided && all_classified;
  if (!decision.complete && decision.reason == nullptr)
    decision.reason = all_classified ? "interval_layer_sample_not_decidable"
                                     : "non_strict_interval_critical_not_classified";
  return decision;
}

// --- [L-INEQ residual (b)] Rede pi/2 para sin/cos de argumento afim ----------------
namespace {

// Lê um argumento afim a*var + b (a,b racionais, a != 0) a partir da forma
// expandida: Add/Mul de racionais e de a*var, sem potências nem Fn.
bool trig_affine_coeffs(const Expression& argument, const Expression& variable, Rational* slope,
                        Rational* intercept) {
  const Expression expanded = expand(argument);
  Rational a(0);
  Rational b(0);
  auto visit = [&](const Expression& term) -> bool {
    if (const auto literal = term.try_rational()) {
      b = canon_rat_add(b, *literal);
      return true;
    }
    if (expr_equal(term, variable)) {
      a = canon_rat_add(a, Rational(1));
      return true;
    }
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      Rational coeff(1);
      bool saw_var = false;
      for (const Expression& factor : factors) {
        if (const auto literal = factor.try_rational())
          coeff = canon_rat_mul(coeff, *literal);
        else if (expr_equal(factor, variable) && !saw_var)
          saw_var = true;
        else
          return false;
      }
      if (!saw_var) return false;
      a = canon_rat_add(a, coeff);
      return true;
    }
    return false;
  };
  if (expanded.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(expanded, identity_of(AlgebraicNodeType::Add), terms);
    for (const Expression& term : terms)
      if (!visit(term)) return false;
  } else if (!visit(expanded)) {
    return false;
  }
  if (a.is_zero()) return false;
  *slope = a;
  *intercept = b;
  return true;
}

// sin/cos em múltiplo de pi/2: k = 2*u_pi (inteiro). Valores em {-1,0,1}.
long long trig_at_quarter(FnKind kind, long long k) {
  const long long r = ((k % 4) + 4) % 4;
  if (kind == FnKind::Sin) return r == 1 ? 1 : (r == 3 ? -1 : 0);
  return r == 0 ? 1 : (r == 2 ? -1 : 0);  // Cos
}

}  // namespace

TrigPiLatticeDecision decide_strict_inequality_by_pi_lattice(const Expression& lhs,
                                                             const Expression& rhs,
                                                             const Expression& variable) {
  TrigPiLatticeDecision decision;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = "relation_expected";
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = "trig_lattice_non_univariate";
    return decision;
  }
  struct TrigTerm {
    FnKind kind = FnKind::None;
    Rational slope;
    Rational intercept;
    Rational coeff;
  };
  // A diferença é soma de constantes racionais e c*sin/cos(argumento afim).
  std::vector<TrigTerm> trig_terms;
  Rational constant(0);
  bool saw_trig = false;
  bool bad_term = false;
  // Distribuir primeiro: -1*(sin+cos) não é um termo c*sin/cos até expand.
  const Expression expanded_diff = expand(difference);
  std::vector<Expression> diff_terms;
  if (expanded_diff.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(expanded_diff, identity_of(AlgebraicNodeType::Add), diff_terms);
  else
    diff_terms.push_back(expanded_diff);
  for (const Expression& term : diff_terms) {
    if (const auto literal = term.try_rational()) {
      constant = canon_rat_add(constant, *literal);
      continue;
    }
    // Termo c * sin/cos(arg): Mul com um fator Fn único, ou Fn puro.
    Expression trig_factor = term;
    Rational coeff(1);
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      bool found = false;
      for (const Expression& factor : factors) {
        if (const auto literal = factor.try_rational())
          coeff = canon_rat_mul(coeff, *literal);
        else if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
                 (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(factor) == 1 && !found) {
          trig_factor = factor;
          found = true;
        } else {
          bad_term = true;
          break;
        }
      }
      if (!found) bad_term = true;
    } else if (!(term.type() == identity_of(FunctionalNodeType::Fn) &&
                 (term.fn_kind() == FnKind::Sin || term.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(term) == 1)) {
      bad_term = true;
    }
    if (bad_term) break;
    Rational slope, intercept;
    if (!trig_affine_coeffs(ast_arg_at(trig_factor, 0), variable, &slope, &intercept)) {
      decision.reason = "trig_lattice_argument_not_affine";
      return decision;
    }
    saw_trig = true;
    trig_terms.push_back(TrigTerm{trig_factor.fn_kind(), slope, intercept, coeff});
  }
  if (bad_term) {
    decision.reason = "trig_lattice_term_not_supported";
    return decision;
  }
  if (!saw_trig) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  // Período comum: P (em pi) com a*P múltiplo par de 1 para todo a: P = 2*lcm
  // dos denominadores reduzidos dos a (um período válido, talvez não mínimo).
  long long denom_lcm = 1;
  for (const TrigTerm& trig : trig_terms) {
    const Integer den = trig.slope.denominator();
    if (!den.fits_long_long()) {
      decision.reason = "trig_lattice_period_too_large";
      return decision;
    }
    const long long d = den.to_long_long();
    denom_lcm = denom_lcm / std::gcd(denom_lcm, d) * d;
    if (denom_lcm > 8) {
      decision.reason = "trig_lattice_period_too_large";
      return decision;
    }
  }
  const Rational period(2 * denom_lcm, 1);
  decision.period_pi = period;
  // Pontos críticos em [0, period): x_pi = (k/2 - b)/a para inteiro k.
  std::vector<Rational> criticals;
  for (const TrigTerm& trig : trig_terms) {
    for (long long k = -64; k < 64; ++k) {
      const Rational numerator = canon_rat_sub(canon_rat_mul(Rational(k, 2), Rational(1)), trig.intercept);
      const auto value = canon_rat_div(numerator, trig.slope);
      if (!value || *value < Rational(0) || !(*value < period)) continue;
      bool duplicate = false;
      for (const Rational& prior : criticals)
        if (prior == *value) duplicate = true;
      if (!duplicate) criticals.push_back(*value);
    }
  }
  std::sort(criticals.begin(), criticals.end());
  if (criticals.empty() || criticals.size() > 32u) {
    decision.reason = "trig_lattice_period_too_large";
    return decision;
  }
  bool all_decided = true;
  for (std::size_t i = 0; i < criticals.size(); ++i) {
    const Rational lo = criticals[i];
    const Rational hi = (i + 1 < criticals.size()) ? criticals[i + 1]
                                                   : canon_rat_add(criticals.front(), period);
    TrigPiLatticeCell cell;
    cell.lower_pi = lo;
    cell.upper_pi = hi;
    Rational total_lo = constant;
    Rational total_hi = constant;
    bool cell_decidable = true;
    for (const TrigTerm& trig : trig_terms) {
      // u_pi nos extremos da célula (ambos múltiplos de 1/2); sin/cos é
      // monótono entre dois múltiplos consecutivos de pi/2 por quadrante,
      // e o intervalo da célula está dentro de um quadrante.
      const auto lo_u = canon_rat_mul(trig.slope, lo);
      const auto hi_u = canon_rat_mul(trig.slope, hi);
      const Rational* u_lo = &lo_u;
      const Rational* u_hi = &hi_u;
      // canon_rat_mul devolve Rational por valor: reconstruir sem alias.
      const Rational ulo = *u_lo;
      const Rational uhi = *u_hi;
      if (!ulo.numerator().fits_long_long() || !uhi.numerator().fits_long_long() ||
          !ulo.denominator().fits_long_long() || !uhi.denominator().fits_long_long() ||
          ulo.denominator().to_long_long() != 2 && ulo.denominator().to_long_long() != 1 ||
          uhi.denominator().to_long_long() != 2 && uhi.denominator().to_long_long() != 1) {
        cell_decidable = false;
        break;
      }
      const long long k_lo = (ulo.numerator().to_long_long() * 2) / ulo.denominator().to_long_long();
      const long long k_hi = (uhi.numerator().to_long_long() * 2) / uhi.denominator().to_long_long();
      const long long v_lo = trig_at_quarter(trig.kind, k_lo);
      const long long v_hi = trig_at_quarter(trig.kind, k_hi);
      const long long v_min = std::min(v_lo, v_hi);
      const long long v_max = std::max(v_lo, v_hi);
      if (trig.coeff.sign() >= 0) {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(trig.coeff, Rational(v_min)));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(trig.coeff, Rational(v_max)));
      } else {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(trig.coeff, Rational(v_max)));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(trig.coeff, Rational(v_min)));
      }
    }
    if (!cell_decidable) {
      all_decided = false;
    } else if (!total_lo.is_negative()) {
      // Intervalo aberto com infimo >= 0: valor > infimo >= 0 em toda célula.
      cell.verdict = RelationVerdict::True_;
    } else if (total_hi.sign() <= 0) {
      cell.verdict = RelationVerdict::False_;
    } else {
      all_decided = false;
    }
    decision.cells.push_back(cell);
  }
  decision.complete = all_decided;
  if (!all_decided) decision.reason = "trig_lattice_cell_not_decided";
  return decision;
}

// --- [L-INEQ residual (b, polynomial)] Rede pi/2 em u = g(x), g polinomio ---
// See header: decision is in u-space (one 2*pi period, 4 quadrants), valid for
// every x with g(x) in the open u-cell. The 5 boundary equations
// g(x) = k*pi/2 (k=0..4) are decided by solve() (Complete or proven_empty);
// an undecided boundary leaves the partition incomplete (named reason).
TrigPiLatticePolyDecision decide_strict_inequality_by_pi_lattice_poly(
    const Expression& lhs, const Expression& rhs, const Expression& variable) {
  TrigPiLatticePolyDecision decision;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = "relation_expected";
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = "trig_lattice_non_univariate";
    return decision;
  }
  struct PolyTrigTerm { FnKind kind = FnKind::None; Rational coeff; };
  std::vector<PolyTrigTerm> terms;
  Rational constant{0};
  bool saw_trig = false;
  bool bad_term = false;
  Expression common_g;  // expanded polynomial shared by all trig terms
  const Expression expanded_diff = expand(difference);
  std::vector<Expression> diff_terms;
  if (expanded_diff.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(expanded_diff, identity_of(AlgebraicNodeType::Add), diff_terms);
  else
    diff_terms.push_back(expanded_diff);
  for (const Expression& term : diff_terms) {
    if (const auto literal = term.try_rational()) {
      constant = canon_rat_add(constant, *literal);
      continue;
    }
    Expression trig_factor = term;
    Rational coeff{1};
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      bool found = false;
      for (const Expression& factor : factors) {
        if (const auto literal = factor.try_rational())
          coeff = canon_rat_mul(coeff, *literal);
        else if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
                 (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(factor) == 1 && !found) {
          trig_factor = factor;
          found = true;
        } else {
          bad_term = true;
          break;
        }
      }
      if (!found) bad_term = true;
    } else if (!(term.type() == identity_of(FunctionalNodeType::Fn) &&
                 (term.fn_kind() == FnKind::Sin || term.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(term) == 1)) {
      bad_term = true;
    }
    if (bad_term) break;
    const Expression g_expanded = expand(ast_arg_at(trig_factor, 0));
    if (g_expanded.is_null()) { bad_term = true; break; }
    if (common_g.is_null())
      common_g = g_expanded;
    else if (!expr_equal(common_g, g_expanded)) {
      decision.reason = "trig_lattice_poly_mixed_arguments";
      return decision;
    }
    saw_trig = true;
    terms.push_back(PolyTrigTerm{trig_factor.fn_kind(), coeff});
  }
  if (bad_term) {
    decision.reason = "trig_lattice_term_not_supported";
    return decision;
  }
  if (!saw_trig) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  const DegreeResult g_degree = degree(common_g, variable);
  if (!g_degree.is_polynomial || g_degree.degree < 2) {
    decision.reason = "trig_lattice_poly_argument_not_polynomial";
    return decision;
  }
  // Partition validation: decide g(x) = k*pi/2 for k=0..4 via solve().
  // Roots are collected for reporting; the verdict itself uses only the
  // u-intervals, so a proven-empty boundary (no real root) still closes.
  for (long long k = 0; k <= 4; ++k) {
    const Expression pi_term = make_mul({pi(), rational(k, 2)});
    const Expression equation = make_add({common_g, make_mul({number(-1), pi_term})});
    SolutionSet roots = solve({cond_equal(equation, number(0))},
                              std::vector<Expression>{variable}, Assumptions(), SolveOptions());
    if (roots.failure != FailureKind::None ||
        (!roots.proven_empty() && roots.status != SolveStatus::Complete)) {
      decision.reason = "trig_lattice_poly_partition_incomplete";
      return decision;
    }
    for (const auto& assignment_set : roots.solutions) {
      for (const auto& rule : assignment_set) {
        const Expression value = simplify(rule.to);
        if (!value.is_null()) decision.critical_points.push_back(value);
      }
    }
  }
  decision.period_u_pi = Rational{2, 1};
  auto at_quarter = [](FnKind kind, long long kk) -> long long {
    const long long r = ((kk % 4) + 4) % 4;
    if (kind == FnKind::Sin) return r == 1 ? 1 : (r == 3 ? -1 : 0);
    return r == 0 ? 1 : (r == 2 ? -1 : 0);  // Cos
  };
  bool all_decided = true;
  for (long long k = 0; k < 4; ++k) {
    TrigPiLatticePolyCell cell;
    cell.lower_u_pi = Rational{k, 2};
    cell.upper_u_pi = Rational{k + 1, 2};
    Rational total_lo = constant;
    Rational total_hi = constant;
    for (const PolyTrigTerm& term : terms) {
      const long long v_min = std::min(at_quarter(term.kind, k), at_quarter(term.kind, k + 1));
      const long long v_max = std::max(at_quarter(term.kind, k), at_quarter(term.kind, k + 1));
      if (term.coeff.sign() >= 0) {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(term.coeff, Rational{v_min}));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(term.coeff, Rational{v_max}));
      } else {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(term.coeff, Rational{v_max}));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(term.coeff, Rational{v_min}));
      }
    }
    // Open u-cell: difference lies strictly between total_lo and total_hi.
    if (!total_lo.is_negative()) cell.verdict = RelationVerdict::True_;
    else if (total_hi.sign() <= 0) cell.verdict = RelationVerdict::False_;
    else all_decided = false;
    decision.cells.push_back(cell);
  }
  decision.complete = all_decided;
  if (!all_decided) decision.reason = "trig_lattice_cell_not_decided";
  return decision;
}

// --- [L-INEQ residual (b, mixed)] Rede pi/2 com g distinto por termo ---
// See header: cells are quadrant combinations (one per distinct g), the
// x-partition is the union of preimages g_i(x) = k*pi/2, and the solve()
// gate validates one period (k = 0..4) of each distinct g. The interval
// rule is the same open-cell rule as the common-g poly layer.
TrigPiLatticeMixedDecision decide_strict_inequality_by_pi_lattice_poly_mixed(
    const Expression& lhs, const Expression& rhs, const Expression& variable) {
  TrigPiLatticeMixedDecision decision;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = "relation_expected";
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = "trig_lattice_non_univariate";
    return decision;
  }
  struct MixedTrigTerm {
    FnKind kind = FnKind::None;
    Rational coeff;
    std::size_t argument_index = 0;  // index into decision.distinct_arguments
  };
  std::vector<MixedTrigTerm> terms;
  Rational constant{0};
  bool saw_trig = false;
  bool bad_term = false;
  const Expression expanded_diff = expand(difference);
  std::vector<Expression> diff_terms;
  if (expanded_diff.type() == identity_of(AlgebraicNodeType::Add))
    canon_flatten(expanded_diff, identity_of(AlgebraicNodeType::Add), diff_terms);
  else
    diff_terms.push_back(expanded_diff);
  for (const Expression& term : diff_terms) {
    if (const auto literal = term.try_rational()) {
      constant = canon_rat_add(constant, *literal);
      continue;
    }
    Expression trig_factor = term;
    Rational coeff{1};
    if (term.type() == identity_of(AlgebraicNodeType::Mul)) {
      std::vector<Expression> factors;
      canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
      bool found = false;
      for (const Expression& factor : factors) {
        if (const auto literal = factor.try_rational())
          coeff = canon_rat_mul(coeff, *literal);
        else if (factor.type() == identity_of(FunctionalNodeType::Fn) &&
                 (factor.fn_kind() == FnKind::Sin || factor.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(factor) == 1 && !found) {
          trig_factor = factor;
          found = true;
        } else {
          bad_term = true;
          break;
        }
      }
      if (!found) bad_term = true;
    } else if (!(term.type() == identity_of(FunctionalNodeType::Fn) &&
                 (term.fn_kind() == FnKind::Sin || term.fn_kind() == FnKind::Cos) &&
                 ast_arg_count(term) == 1)) {
      bad_term = true;
    }
    if (bad_term) break;
    const Expression g_expanded = expand(ast_arg_at(trig_factor, 0));
    if (g_expanded.is_null()) { bad_term = true; break; }
    std::size_t argument_index = decision.distinct_arguments.size();
    for (std::size_t i = 0; i < decision.distinct_arguments.size(); ++i) {
      if (expr_equal(decision.distinct_arguments[i], g_expanded)) { argument_index = i; break; }
    }
    if (argument_index == decision.distinct_arguments.size())
      decision.distinct_arguments.push_back(g_expanded);
    saw_trig = true;
    terms.push_back(MixedTrigTerm{trig_factor.fn_kind(), coeff, argument_index});
  }
  if (bad_term) {
    decision.reason = "trig_lattice_term_not_supported";
    return decision;
  }
  if (!saw_trig) {
    decision.reason = "trig_lattice_no_trig_term";
    return decision;
  }
  if (decision.distinct_arguments.size() > 3u) {
    decision.reason = "trig_lattice_poly_mixed_too_many_arguments";
    return decision;
  }
  for (const Expression& g : decision.distinct_arguments) {
    const DegreeResult g_degree = degree(g, variable);
    if (!g_degree.is_polynomial || g_degree.is_zero || g_degree.degree < 1) {
      decision.reason = "trig_lattice_poly_argument_not_polynomial";
      return decision;
    }
  }
  // Partition gate: decide g_i(x) = k*pi/2 for k = 0..4 per distinct g via
  // solve(); collect the union of critical points (deduplicated).
  for (const Expression& g : decision.distinct_arguments) {
    for (long long k = 0; k <= 4; ++k) {
      const Expression pi_term = make_mul({pi(), rational(k, 2)});
      const Expression equation = make_add({g, make_mul({number(-1), pi_term})});
      SolutionSet roots = solve({cond_equal(equation, number(0))},
                                std::vector<Expression>{variable}, Assumptions(), SolveOptions());
      if (roots.failure != FailureKind::None ||
          (!roots.proven_empty() && roots.status != SolveStatus::Complete)) {
        decision.reason = "trig_lattice_poly_mixed_partition_incomplete";
        return decision;
      }
      for (const auto& assignment_set : roots.solutions) {
        for (const auto& rule : assignment_set) {
          const Expression value = simplify(rule.to);
          if (value.is_null()) continue;
          bool duplicate = false;
          for (const Expression& prior : decision.critical_points)
            if (prior == value) duplicate = true;
          if (!duplicate) decision.critical_points.push_back(value);
        }
      }
    }
  }
  auto at_quarter = [](FnKind kind, long long kk) -> long long {
    const long long r = ((kk % 4) + 4) % 4;
    if (kind == FnKind::Sin) return r == 1 ? 1 : (r == 3 ? -1 : 0);
    return r == 0 ? 1 : (r == 2 ? -1 : 0);  // Cos
  };
  const std::size_t distinct = decision.distinct_arguments.size();
  std::size_t combinations = 1;
  for (std::size_t i = 0; i < distinct; ++i) combinations *= 4;
  bool all_decided = true;
  for (std::size_t combo = 0; combo < combinations; ++combo) {
    std::vector<long long> residues(distinct);
    std::size_t rest = combo;
    for (std::size_t j = 0; j < distinct; ++j) { residues[j] = static_cast<long long>(rest % 4); rest /= 4; }
    TrigPiLatticeMixedCell cell;
    for (std::size_t j = 0; j < distinct; ++j) {
      cell.lower_u_pi.push_back(Rational{residues[j], 2});
      cell.upper_u_pi.push_back(Rational{residues[j] + 1, 2});
    }
    Rational total_lo = constant;
    Rational total_hi = constant;
    for (const MixedTrigTerm& term : terms) {
      const long long r = residues[term.argument_index];
      const long long v_min = std::min(at_quarter(term.kind, r), at_quarter(term.kind, r + 1));
      const long long v_max = std::max(at_quarter(term.kind, r), at_quarter(term.kind, r + 1));
      if (term.coeff.sign() >= 0) {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(term.coeff, Rational{v_min}));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(term.coeff, Rational{v_max}));
      } else {
        total_lo = canon_rat_add(total_lo, canon_rat_mul(term.coeff, Rational{v_max}));
        total_hi = canon_rat_add(total_hi, canon_rat_mul(term.coeff, Rational{v_min}));
      }
    }
    if (!total_lo.is_negative()) cell.verdict = RelationVerdict::True_;
    else if (total_hi.sign() <= 0) cell.verdict = RelationVerdict::False_;
    else all_decided = false;
    decision.cells.push_back(cell);
  }
  decision.complete = all_decided;
  if (!all_decided) decision.reason = "trig_lattice_cell_not_decided";
  return decision;
}

// --- [L-INEQ residual (c)] Sistemas AND/OR de átomos estritos -------------------------
StrictInequalitySystemDecision decide_strict_inequality_system(
    const InequalitySystem& system, const Assumptions& assumptions) {
  StrictInequalitySystemDecision decision;
  if (system.constraints.empty()) {
    decision.reason = "relation_expected";
    return decision;
  }
  for (const InequalityConstraint& constraint : system.constraints) {
    if (!is_valid_constraint(constraint)) {
      decision.reason = "relation_expected";
      return decision;
    }
    if (constraint.relation != Relation::Less && constraint.relation != Relation::Greater) {
      decision.reason = "multi_inequality_non_strict_atom";
      return decision;
    }
  }
  const char* first_undecided_reason = nullptr;
  for (const InequalityConstraint& constraint : system.constraints) {
    // Normaliza para lhs < rhs.
    const Expression& lo_side = constraint.relation == Relation::Less ? constraint.lhs : constraint.rhs;
    const Expression& hi_side = constraint.relation == Relation::Less ? constraint.rhs : constraint.lhs;
    StrictInequalityDecision atom = decide_strict_inequality(lo_side, hi_side, assumptions);
    if (atom.verdict == RelationVerdict::Undecided) {
      // Fatia de intervalos univariados: só promove se TODAS as células
      // decidem uniformemente (True_ sem críticos => global; False_
      // uniformemente => diff <= 0 em toda a reta, logo estrito falso).
      const Expression difference = make_add({hi_side, make_mul({number(-1), lo_side})});
      const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
      for (const Identifier& id : free_ids) {
        const Expression var = symbol(id);
        const StrictInequalityIntervalDecision slice =
            decide_strict_inequality_by_intervals(lo_side, hi_side, var);
        if (!slice.complete || slice.intervals.empty()) continue;
        bool all_true = true;
        bool all_false = true;
        for (const StrictInequalityInterval& cell : slice.intervals) {
          if (cell.verdict != RelationVerdict::True_) all_true = false;
          if (cell.verdict != RelationVerdict::False_) all_false = false;
        }
        if (all_true && slice.critical_points.empty()) {
          atom.verdict = RelationVerdict::True_;
          atom.reason = nullptr;
        } else if (all_false) {
          atom.verdict = RelationVerdict::False_;
          atom.reason = nullptr;
        }
        if (atom.verdict != RelationVerdict::Undecided) break;
      }
    }
    if (atom.verdict == RelationVerdict::Undecided && first_undecided_reason == nullptr)
      first_undecided_reason = atom.reason ? atom.reason : "multi_inequality_atom_not_proved";
    decision.atom_verdicts.push_back(atom.verdict);
  }
  if (system.op == LogicalOperator::And) {
    bool any_false = false;
    bool all_true = true;
    for (const RelationVerdict v : decision.atom_verdicts) {
      if (v == RelationVerdict::False_) any_false = true;
      if (v != RelationVerdict::True_) all_true = false;
    }
    if (all_true) {
      decision.verdict = RelationVerdict::True_;
    } else if (any_false) {
      decision.verdict = RelationVerdict::False_;
    } else {
      decision.reason = first_undecided_reason ? first_undecided_reason
                                               : "multi_inequality_atom_not_proved";
    }
  } else {  // Or
    bool any_true = false;
    bool all_false = true;
    for (const RelationVerdict v : decision.atom_verdicts) {
      if (v == RelationVerdict::True_) any_true = true;
      if (v != RelationVerdict::False_) all_false = false;
    }
    if (any_true) {
      decision.verdict = RelationVerdict::True_;
    } else if (all_false) {
      decision.verdict = RelationVerdict::False_;
    } else {
      decision.reason = first_undecided_reason ? first_undecided_reason
                                               : "multi_inequality_atom_not_proved";
    }
  }
  return decision;
}

}  // namespace symmath
