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
#include "inequalities/inequality_detail.hpp"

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

// T-12 (§1 B): teto de expoentes inteiros avaliados, nomeado como budget
// tipado em vez de constante solta. Exhaustion publica SignGate::Budget /
// FailureKind::BudgetExhausted (SignVerdict), nunca um `nullopt` anonimo.
struct ResourceBudget {
  int max_integer_power = 64;
};
constexpr ResourceBudget kBudget{};

// C-07 (§1 B): despacho unico por "cabeca" semantica, em vez de quatro
// switches familia->subtipo (eval_exact, eval_double, classify folha/composto).
// `head_of` e a tabela unica NodeIdentity -> HeadKind; os tres consumidores
// despacham sobre ela. Scalar = folhas escalares (Rational/Approximate/
// Symbol/Constant); todo o resto que nao e Add/Mul/Pow/Fn e Other.
enum class HeadKind { Scalar, Add, Mul, Pow, Fn, Other };

HeadKind head_of(const Expression& expression) {
  if (expression.is_null()) return HeadKind::Other;
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) return HeadKind::Add;
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) return HeadKind::Mul;
  if (expression.type() == identity_of(AlgebraicNodeType::Pow)) return HeadKind::Pow;
  if (expression.type() == identity_of(FunctionalNodeType::Fn)) return HeadKind::Fn;
  if (expression.type() == identity_of(NumericNodeType::Rational) ||
      expression.type() == identity_of(NumericNodeType::Approximate) ||
      expression.type() == identity_of(AtomicNodeType::Symbol) ||
      expression.type() == identity_of(AtomicNodeType::Constant))
    return HeadKind::Scalar;
  return HeadKind::Other;
}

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
  
    
  switch (head_of(expression)) {
    case HeadKind::Add: {
      Rational total(0);
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
        const Expression term = ast_arg_at(expression, ast_arg_i);
        const auto part = eval_exact(term);
        if (!part) return std::nullopt;
        total = canon_rat_add(total, *part);
      }
      return total;
    }
    case HeadKind::Mul: {
      Rational product(1);
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
        const Expression factor = ast_arg_at(expression, ast_arg_i);
        const auto part = eval_exact(factor);
        if (!part) return std::nullopt;
        product = canon_rat_mul(product, *part);
      }
      return product;
    }
    case HeadKind::Pow: {
      if (ast_arg_count(expression) != 2) return std::nullopt;
      const auto base = eval_exact(ast_arg_at(expression, 0));
      const auto exponent = ast_arg_at(expression, 1).try_rational();
      if (!base || !exponent || !exponent->is_integer()) return std::nullopt;
      if (!exponent->numerator().fits_long_long()) return std::nullopt;
      const long long k = exponent->numerator().to_long_long();
      if (k < -kBudget.max_integer_power || k > kBudget.max_integer_power) return std::nullopt;
      // Expoente negativo exige base nao-nula (canon_rat_div devolve ausencia nesse caso).
      std::optional<Rational> step = *base;
      if (k < 0) {
        step = canon_rat_div(Rational(1), *base);
        if (!step) return std::nullopt;
      }
      if (k == 0 && base->is_zero()) return std::nullopt;  // 0^0 indefinido (DEC-13): ausencia, nunca 1
      Rational acc(1);
      for (long long i = 0; i < (k < 0 ? -k : k); ++i)
        acc = canon_rat_mul(acc, *step);
      return acc;
    }
    case HeadKind::Fn: {
      if (ast_arg_count(expression) != 1) return std::nullopt;
      const FnKind kind = expression.fn_kind();
      if (kind != FnKind::Sin && kind != FnKind::Cos && kind != FnKind::Tan)
        return std::nullopt;
      const auto coefficient = angle_mul_coefficient(ast_arg_at(expression, 0));
      if (!coefficient) return std::nullopt;
      const auto residue = periodic_residue(*coefficient, kind == FnKind::Tan ? 1 : 2);
      if (!residue) return std::nullopt;
      const std::optional<Expression> value = internal::pi_special_at(kind, *residue);
      if (!value) return std::nullopt;   // fora das marcas (polos, sextos-radicais...): AUSENCIA
      return value->try_rational();
    }
    case HeadKind::Scalar:
    case HeadKind::Other:
    default: break;
  }
  return std::nullopt;   // default: cabecas fora da cadeia (Logic, Sum, Integral, ...)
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
  
    
  switch (head_of(expression)) {
    case HeadKind::Add: return eval_double_add(expression);
    case HeadKind::Mul: return eval_double_mul(expression);
    case HeadKind::Pow: return eval_double_pow(expression);
    case HeadKind::Fn: {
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
    case HeadKind::Scalar:
    case HeadKind::Other:
    default: break;
  }
  return std::nullopt;   // default: cabecas fora da cadeia (Logic, Sum, Integral, ...)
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
// T-24 (§1 A): tabelas totais 7x7 em vez de acumuladores de flags. A dobra
// sobre as tabelas reproduz exatamente a semantica anterior de
// combine_sum/combine_product (incl. a correcao de strictness de 2308862f:
// fraco x estrito herda o lado fraco; NonZero com fraco vira Unknown).
// Unknown domina em ambas; Zero e a identidade da soma e anula o produto.
constexpr Sign sign_sum(Sign a, Sign b) {
  if (a == Sign::Unknown || b == Sign::Unknown) return Sign::Unknown;
  if (a == Sign::NonZero || b == Sign::NonZero) return Sign::Unknown;
  if (a == Sign::Zero) return b;
  if (b == Sign::Zero) return a;
  const bool a_pos = a == Sign::Positive || a == Sign::NonNegative;
  const bool b_pos = b == Sign::Positive || b == Sign::NonNegative;
  if (a_pos && b_pos)
    return (a == Sign::Positive || b == Sign::Positive) ? Sign::Positive : Sign::NonNegative;
  const bool a_neg = a == Sign::Negative || a == Sign::NonPositive;
  const bool b_neg = b == Sign::Negative || b == Sign::NonPositive;
  if (a_neg && b_neg)
    return (a == Sign::Negative || b == Sign::Negative) ? Sign::Negative : Sign::NonPositive;
  return Sign::Unknown;   // sentidos mistos sem dominancia provada
}

constexpr Sign sign_product(Sign a, Sign b) {
  if (a == Sign::Unknown || b == Sign::Unknown) return Sign::Unknown;
  if (a == Sign::Zero || b == Sign::Zero) return Sign::Zero;
  if (a == Sign::NonZero || b == Sign::NonZero) {
    // NonZero x NonZero => NonZero; NonZero x fraco => Unknown (direcao e zero
    // ambos possiveis); NonZero x estrito => NonZero.
    if (a == Sign::NonZero && b == Sign::NonZero) return Sign::NonZero;
    if ((a == Sign::Positive || a == Sign::Negative || b == Sign::Positive || b == Sign::Negative))
      return Sign::NonZero;
    return Sign::Unknown;
  }
  // a,b in {Positive, Negative, NonNegative, NonPositive}: paridade do lado
  // negativo decide; estricteza so sobrevive se ambos forem estritos.
  const int neg = (a == Sign::Negative || a == Sign::NonPositive ? 1 : 0) +
                  (b == Sign::Negative || b == Sign::NonPositive ? 1 : 0);
  const bool strict = a == Sign::Positive || a == Sign::Negative;
  const bool strict_b = b == Sign::Positive || b == Sign::Negative;
  if (strict && strict_b) return neg % 2 != 0 ? Sign::Negative : Sign::Positive;
  return neg % 2 != 0 ? Sign::NonPositive : Sign::NonNegative;
}

Sign combine_sum(const std::vector<Sign>& parts) {
  Sign acc = Sign::Zero;   // dobra vazia => Zero, como no acumulador anterior
  for (const Sign part : parts) acc = sign_sum(acc, part);
  return acc;
}

Sign combine_product(const std::vector<Sign>& parts) {
  if (parts.empty()) return Sign::Unknown;
  Sign acc = parts.front();
  for (std::size_t i = 1; i < parts.size(); ++i) acc = sign_product(acc, parts[i]);
  return acc;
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

SignVerdict classify_verdict(const Expression& expression, const Assumptions& hypotheses);

SignVerdict verdict_of(Sign sign, SignGate gate) {
  return SignVerdict{sign, gate, FailureKind::None};
}
SignVerdict unknown_verdict(SignGate gate, FailureKind failure = FailureKind::NotProven) {
  return SignVerdict{Sign::Unknown, gate, failure};
}
// Unknown combinado: propaga a primeira falha nomeada dos filhos
// (orçamento/singularidade/complexo), senão NotProven/Undecided.
SignVerdict unknown_from_children(const std::vector<SignVerdict>& children) {
  for (const SignVerdict& child : children)
    if (child.failure != FailureKind::None) return SignVerdict{Sign::Unknown, child.gate, child.failure};
  return unknown_verdict(SignGate::Undecided);
}

// T-09 (§1 A): classificação total do expoente racional antes do sinal.
// Substitui a sequencia de ifs do braco Pow: 1/2, zero, racional nao-inteiro
// (paridade de p e de q) e inteiro (paridade + teto de orcamento).
enum class PowerClass { ZeroExponent, Half, RationalNonInteger, Integer };

PowerClass classify_power_class(const Rational& exponent) {
  if (exponent.is_zero()) return PowerClass::ZeroExponent;
  if (exponent == Rational(1, 2)) return PowerClass::Half;
  if (!exponent.is_integer()) return PowerClass::RationalNonInteger;
  return PowerClass::Integer;
}

SignVerdict classify_power(const Rational& exponent, const SignVerdict& base) {
  switch (classify_power_class(exponent)) {
    case PowerClass::ZeroExponent:
      // x^0 = 1 so quando a base nao e provadamente zero: 0^0 (DEC-13,
      // indefinido) nunca vira Positive. Base Unknown mantem Positive
      // (comportamento historico pinado: x^0 => Positive).
      if (base.sign == Sign::Zero)
        return unknown_verdict(SignGate::Singularity, FailureKind::SingularityEncountered);
      return verdict_of(Sign::Positive, SignGate::Structural);
    case PowerClass::Half:
      // Raiz principal pow(x, 1/2): >= 0 em R. Base provadamente negativa
      // nao tem valor real (antes: ramo incondicional devolvia NonNegative
      // para (-4)^(1/2)); demais bases mantem NonNegative historico.
      if (base.sign == Sign::Negative)
        return unknown_verdict(SignGate::Singularity, FailureKind::SingularityEncountered);
      return verdict_of(Sign::NonNegative, SignGate::Structural);
    case PowerClass::RationalNonInteger: {
      // p/q reduzido. q impar: raiz real, sinal preservado (p impar => sinal
      // da base; p par => >= 0). q par: ramo principal (definido so para
      // base >= 0): base negativa => Unknown; base positiva => Positive.
      const Integer pnum = exponent.numerator();
      const Integer qden = exponent.denominator();
      if (!pnum.fits_long_long() || !qden.fits_long_long())
        return unknown_verdict(SignGate::Undecided);
      if (base.sign == Sign::Zero)
        return exponent.is_negative()
                   ? unknown_verdict(SignGate::Singularity, FailureKind::SingularityEncountered)
                   : verdict_of(Sign::Zero, SignGate::Structural);
      if (qden.to_long_long() % 2 == 0) {
        if (base.sign == Sign::Positive) return verdict_of(Sign::Positive, SignGate::Structural);
        if (base.sign == Sign::Negative)
          return unknown_verdict(SignGate::Singularity, FailureKind::SingularityEncountered);
        if (pnum.to_long_long() % 2 == 0 && exponent.sign() > 0)
          return verdict_of(Sign::NonNegative, SignGate::Structural);
        if (base.sign == Sign::NonNegative && exponent.sign() > 0)
          return verdict_of(Sign::NonNegative, SignGate::Structural);
        return unknown_verdict(SignGate::Undecided);
      }
      if (pnum.to_long_long() % 2 == 0) return verdict_of(Sign::NonNegative, SignGate::Structural);
      return base;  // p impar: mesmo sinal da base (veredicto da base, com seu gate)
    }
    case PowerClass::Integer: {
      if (!exponent.numerator().fits_long_long()) return unknown_verdict(SignGate::Undecided);
      const long long k = exponent.numerator().to_long_long();
      if (k < -kBudget.max_integer_power || k > kBudget.max_integer_power)
        return unknown_verdict(SignGate::Budget, FailureKind::BudgetExhausted);
      if (base.sign == Sign::Zero)
        return k > 0 ? verdict_of(Sign::Zero, SignGate::Structural)
                     : unknown_verdict(SignGate::Singularity, FailureKind::SingularityEncountered);
      if (k % 2 == 0) {
        // Par: > 0 quando a base e nao-nula provada (inclui k < 0, cujo
        // valor e 1/(base^|k|)); so >= 0 quando a base pode ser zero.
        return (base.sign == Sign::Positive || base.sign == Sign::Negative ||
                base.sign == Sign::NonZero)
                   ? verdict_of(Sign::Positive, SignGate::Structural)
                   : verdict_of(Sign::NonNegative, SignGate::Structural);
      }
      return base;  // impar: mesmo sinal da base
    }
  }
  return unknown_verdict(SignGate::Undecided);
}

SignVerdict classify_verdict(const Expression& expression, const Assumptions& hypotheses) {
  if (expression.is_null()) return unknown_verdict(SignGate::Undecided);
  const Sign hypothesized = sign_from_hypotheses(expression, hypotheses);
  if (hypothesized != Sign::Unknown) return verdict_of(hypothesized, SignGate::Hypothesis);
  // Folhas escalares via HeadKind: Rational, Approximate e Constant(pi/e)
  // retornam; demais caem na checagem contains_complex.
  if (head_of(expression) == HeadKind::Scalar) {
    if (const auto value = expression.try_rational()) {
      if (value->is_zero()) return verdict_of(Sign::Zero, SignGate::Structural);
      return verdict_of(value->is_negative() ? Sign::Negative : Sign::Positive, SignGate::Structural);
    }
    if (expression.type() == identity_of(NumericNodeType::Approximate)) {
      const double value = expression.numeric_payload();
      if (!std::isfinite(value)) return unknown_verdict(SignGate::Structural, FailureKind::NotProven);
      if (value == 0.0) return verdict_of(Sign::Zero, SignGate::Structural);
      return verdict_of(value < 0.0 ? Sign::Negative : Sign::Positive, SignGate::Structural);
    }
    if (is_constant_named(expression, "pi") || is_constant_named(expression, "e"))
      return verdict_of(Sign::Positive, SignGate::Structural);  // pi, e > 0 (estrutural)
  }
  if (contains_complex(expression))
    return unknown_verdict(SignGate::ComplexOperand, FailureKind::NotProven);
  switch (head_of(expression)) {
    case HeadKind::Add: {
      if (const auto folded = eval_exact(expression))
        return verdict_of(folded->is_zero() ? Sign::Zero
                                            : (folded->is_negative() ? Sign::Negative : Sign::Positive),
                          SignGate::Structural);
      std::vector<SignVerdict> children;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i)
        children.push_back(classify_verdict(ast_arg_at(expression, ast_arg_i), hypotheses));
      std::vector<Sign> parts;
      for (const SignVerdict& child : children) parts.push_back(child.sign);
      const Sign combined = combine_sum(parts);
      return combined == Sign::Unknown ? unknown_from_children(children)
                                       : verdict_of(combined, SignGate::Structural);
    }
    case HeadKind::Mul: {
      if (const auto folded = eval_exact(expression))
        return verdict_of(folded->is_zero() ? Sign::Zero
                                            : (folded->is_negative() ? Sign::Negative : Sign::Positive),
                          SignGate::Structural);
      std::vector<SignVerdict> children;
      for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i)
        children.push_back(classify_verdict(ast_arg_at(expression, ast_arg_i), hypotheses));
      std::vector<Sign> parts;
      for (const SignVerdict& child : children) parts.push_back(child.sign);
      const Sign combined = combine_product(parts);
      return combined == Sign::Unknown ? unknown_from_children(children)
                                       : verdict_of(combined, SignGate::Structural);
    }
    case HeadKind::Pow: {
      if (ast_arg_count(expression) != 2) return unknown_verdict(SignGate::Undecided);
      const auto exponent = ast_arg_at(expression, 1).try_rational();
      if (!exponent) return unknown_verdict(SignGate::Undecided);
      const SignVerdict base = classify_verdict(ast_arg_at(expression, 0), hypotheses);
      return classify_power(*exponent, base);
    }
    case HeadKind::Fn: {
      if (ast_arg_count(expression) == 0) return unknown_verdict(SignGate::Undecided);
      // sin/cos/tan de multiplo racional de pi: valor exato tabelado
      // (eval_exact / pi_special_at) decide o sinal.
      if (ast_arg_count(expression) == 1 &&
          (expression.fn_kind() == FnKind::Sin || expression.fn_kind() == FnKind::Cos ||
           expression.fn_kind() == FnKind::Tan)) {
        if (const auto exact = eval_exact(expression))
          return verdict_of(exact->is_zero() ? Sign::Zero
                                             : (exact->is_negative() ? Sign::Negative : Sign::Positive),
                            SignGate::Structural);
        if (const auto arg0 = ast_arg_at(expression, 0).try_rational(); arg0 && arg0->is_zero())
          return verdict_of(expression.fn_kind() == FnKind::Cos ? Sign::Positive : Sign::Zero,
                            SignGate::Structural);
      }
      if (expression.fn_kind() == FnKind::Abs && ast_arg_count(expression) == 1) {
        const SignVerdict arg = classify_verdict(ast_arg_at(expression, 0), hypotheses);
        if (arg.sign == Sign::Zero) return verdict_of(Sign::Zero, SignGate::Structural);
        if (arg.sign == Sign::Unknown) return verdict_of(Sign::NonNegative, SignGate::Structural);
        // REVIEW(defect)[confirmed]: sign_of(abs(x^2)) -> Positive (arg sign NonNegative may be 0); expected NonNegative (only NonZero/strict signs give Positive).
        return verdict_of(Sign::Positive, SignGate::Structural);  // |algo != 0| > 0
      }
      if (expression.fn_kind() == FnKind::Exp && ast_arg_count(expression) == 1)
        return verdict_of(Sign::Positive, SignGate::Structural);  // e^x > 0 para todo x real
      return unknown_verdict(SignGate::Undecided);
    }
    case HeadKind::Scalar:
    case HeadKind::Other:
    default: return unknown_verdict(SignGate::Undecided);
  }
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

// REVIEW(contract)[confirmed]: sign_implies(Unknown, Unknown) -> true via the wanted==Unknown shortcut; expected false (header/comment: Unknown implies nothing, not even itself).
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

SignVerdict sign_of_verdict(const Expression& expression, const Assumptions& hypotheses) {
  if (expression.is_null() || contains_complex(expression))
    return unknown_verdict(SignGate::ComplexOperand, FailureKind::NotProven);
  // Two sound routes, merged by lattice strength (never by precedence):
  // prove() (SOS / Gram / intervals / Pow-Mul rules, only True verdicts;
  // Zero first via both weak signs so 0 does not degrade to NonNegative)
  // and classify_verdict() (structural fold, hypotheses, sin/cos at pi multiples).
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
  const SignVerdict structural = classify_verdict(expression, hypotheses);
  if (proved == Sign::Unknown) return structural;  // carries gate/failure (budget, singularity...)
  if (structural.sign == Sign::Unknown) return SignVerdict{proved, SignGate::Proof, FailureKind::None};
  if (proved == structural.sign) return structural;
  if (sign_implies(proved, structural.sign)) return SignVerdict{proved, SignGate::Proof, FailureKind::None};
  if (sign_implies(structural.sign, proved)) return structural;
  return unknown_verdict(SignGate::Undecided);  // decided signs disagree: absence, never a guess
}

Sign sign_of(const Expression& expression, const Assumptions& hypotheses) {
  return sign_of_verdict(expression, hypotheses).sign;  // face bare-Sign: projecao
}

const char* relation_witness_refusal_name(RelationWitnessRefusal refusal) {
  switch (refusal) {
    case RelationWitnessRefusal::None: return "none";
    case RelationWitnessRefusal::RelationExpected: return "relation_expected";
    case RelationWitnessRefusal::BindingIncomplete: return "binding_incomplete";
    case RelationWitnessRefusal::WithinMachineTolerance: return "comparison_within_machine_tolerance";
    case RelationWitnessRefusal::OrderingNotDecidable: return "ordering_not_decidable";
  }
  return "unclassified_relation_witness_refusal";
}

FailureKind relation_witness_refusal_kind(RelationWitnessRefusal refusal) {
  switch (refusal) {
    case RelationWitnessRefusal::None: return FailureKind::None;
    case RelationWitnessRefusal::RelationExpected: return FailureKind::InvalidArgument;
    case RelationWitnessRefusal::BindingIncomplete: return FailureKind::InvalidArgument;
    case RelationWitnessRefusal::WithinMachineTolerance: return FailureKind::Incomplete;
    case RelationWitnessRefusal::OrderingNotDecidable: return FailureKind::NotProven;
  }
  return FailureKind::NotSupported;
}

namespace {
// Single point where a witness refusal is born: typed enum first, `reason`
// is the FailureDetail projection of it. Returns a fresh witness by value
// (no out-parameter): the refusal is the whole result.
RelationWitness refused_witness(RelationWitnessRefusal refusal) {
  RelationWitness witness;
  witness.refusal = refusal;
  switch (refusal) {
    case RelationWitnessRefusal::None: witness.reason = FailureDetail::None; break;
    case RelationWitnessRefusal::RelationExpected: witness.reason = FailureDetail::RelationExpected; break;
    case RelationWitnessRefusal::BindingIncomplete: witness.reason = FailureDetail::BindingIncomplete; break;
    case RelationWitnessRefusal::WithinMachineTolerance:
      witness.reason = FailureDetail::ComparisonWithinMachineTolerance; break;
    case RelationWitnessRefusal::OrderingNotDecidable:
      witness.reason = FailureDetail::OrderingNotDecidable; break;
  }
  return witness;
}
}  // namespace

/* CAMADA 1.5 — pi vs racional: limites racionais RIGOROSOS de pi via formula de
 * Machin (pi = 16*atan(1/5) - 4*atan(1/239)) com serie de Taylor alternada
 * (resto limitado pelo primeiro termo omitido). Multiplo racional c*pi (c != 0)
 * e irracional (Lambert), logo nunca igual a racional: igualdade decide sem
 * limites. Ordem: refine os termos ate o intervalo de c*pi separar o alvo —
 * sem ponto flutuante, prova exata. */
void atan_bounds_rational(long long q, unsigned terms, Rational& lo, Rational& hi) {
  const Rational x(1, q);
  Rational x_pow = x;                 /* x^(2k+1) */
  Rational sum(0);
  Rational first_omitted(0);
  for (unsigned k = 0; k < terms; k++) {
    const Rational term = canon_rat_div(x_pow, Rational(2LL * (long long)k + 1LL)).value_or(Rational(0));
    sum = (k % 2u == 0u) ? canon_rat_add(sum, term) : canon_rat_add(sum, canon_rat_neg(term));
    if (k + 1u < terms) {
      /* proximo termo: x_pow *= x^2, denominador 2(k+1)+1 */
      x_pow = canon_rat_mul(canon_rat_mul(x_pow, x), x);
    } else {
      first_omitted = canon_rat_div(canon_rat_mul(canon_rat_mul(x_pow, x), x),
                                    Rational(2LL * (long long)k + 3LL)).value_or(Rational(0));
    }
  }
  lo = canon_rat_add(sum, canon_rat_neg(first_omitted));
  hi = canon_rat_add(sum, first_omitted);
}

void pi_bounds_rational(unsigned terms, Rational& lo, Rational& hi) {
  Rational a5_lo, a5_hi, a239_lo, a239_hi;
  atan_bounds_rational(5, terms, a5_lo, a5_hi);
  atan_bounds_rational(239, terms, a239_lo, a239_hi);
  lo = canon_rat_add(canon_rat_mul(Rational(16), a5_lo), canon_rat_neg(canon_rat_mul(Rational(4), a239_hi)));
  hi = canon_rat_add(canon_rat_mul(Rational(16), a5_hi), canon_rat_neg(canon_rat_mul(Rational(4), a239_lo)));
}

/* Coeficiente racional c tal que expr == c * pi (pi puro -> 1); ausencia fora disso. */
std::optional<Rational> as_pi_multiple(const Expression& expression) {
  if (is_constant_named(expression, "pi")) return Rational(1);
  if (head_of(expression) == HeadKind::Mul) {
    Rational coeff(1);
    bool seen_pi = false;
    for (std::size_t i = 0; i < ast_arg_count(expression); i++) {
      const Expression factor = ast_arg_at(expression, i);
      if (is_constant_named(factor, "pi")) {
        if (seen_pi) return std::nullopt;
        seen_pi = true;
      } else if (const auto part = eval_exact(factor)) {
        coeff = canon_rat_mul(coeff, *part);
      } else {
        return std::nullopt;
      }
    }
    if (seen_pi) return coeff;
  }
  return std::nullopt;
}

std::optional<RelationVerdict> decide_pi_vs_rational(const Rational& coeff, const Rational& target, Relation relation) {
  if (coeff.is_zero()) return std::nullopt;
  if (relation == Relation::Equal) return RelationVerdict::False_;   /* pi irracional */
  if (relation == Relation::NotEqual) return RelationVerdict::True_;
  for (unsigned terms : {16u, 32u, 64u, 128u, 256u}) {
    Rational lo, hi;
    pi_bounds_rational(terms, lo, hi);
    Rational slo = canon_rat_mul(coeff, lo);
    Rational shi = canon_rat_mul(coeff, hi);
    if (coeff < Rational(0)) std::swap(slo, shi);
    if (target < slo) {  /* c*pi > target */
      switch (relation) {
        case Relation::Less: return RelationVerdict::False_;
        case Relation::LessEqual: return RelationVerdict::False_;
        case Relation::Greater: return RelationVerdict::True_;
        case Relation::GreaterEqual: return RelationVerdict::True_;
        default: break;
      }
    }
    if (target > shi) {  /* c*pi < target */
      switch (relation) {
        case Relation::Less: return RelationVerdict::True_;
        case Relation::LessEqual: return RelationVerdict::True_;
        case Relation::Greater: return RelationVerdict::False_;
        case Relation::GreaterEqual: return RelationVerdict::False_;
        default: break;
      }
    }
  }
  return std::nullopt;  /* intervalo ainda contem o alvo apos 256 termos: cai para double */
}

/* e vs racional: limites rigorosos via serie e = sum 1/k! — parcial S_n e resto
 * limitado por 1/(n*n!) (cauda geometrica em 1/(n+2) < 1). e e' irracional
 * (Euler): igualdade com racional decide sem limites. */
std::optional<RelationVerdict> decide_e_vs_rational(const Rational& target, Relation relation) {
  if (relation == Relation::Equal) return RelationVerdict::False_;
  if (relation == Relation::NotEqual) return RelationVerdict::True_;
  for (unsigned n : {4u, 8u, 16u, 24u, 32u, 48u}) {
    Rational sum(0);
    Rational fact(1);
    for (unsigned k = 0; k <= n; k++) {
      if (k > 0) fact = canon_rat_mul(fact, Rational((long long)k));
      sum = canon_rat_add(sum, canon_rat_div(Rational(1), fact).value_or(Rational(0)));
    }
    const Rational tail = canon_rat_div(Rational(1), canon_rat_mul(Rational((long long)n), fact)).value_or(Rational(0));
    const Rational hi = canon_rat_add(sum, tail);
    if (target < sum) {  /* e > target */
      switch (relation) {
        case Relation::Less: return RelationVerdict::False_;
        case Relation::LessEqual: return RelationVerdict::False_;
        case Relation::Greater: return RelationVerdict::True_;
        case Relation::GreaterEqual: return RelationVerdict::True_;
        default: break;
      }
    }
    if (target > hi) {  /* e < target */
      switch (relation) {
        case Relation::Less: return RelationVerdict::True_;
        case Relation::LessEqual: return RelationVerdict::True_;
        case Relation::Greater: return RelationVerdict::False_;
        case Relation::GreaterEqual: return RelationVerdict::False_;
        default: break;
      }
    }
  }
  return std::nullopt;
}

/* sqrt(n) vs racional r (n racional > 0): comparar r^2 com n decide a ordem
 * exata para r >= 0; r < 0 implica sqrt(n) > r. Igualdade: r^2 == n. */
std::optional<RelationVerdict> decide_sqrt_vs_rational(const Rational& n, const Rational& target, Relation relation) {
  if (n < Rational(0)) return std::nullopt; /* raiz complexa: fora da reta real */
  if (target < Rational(0)) {
    /* sqrt(n) >= 0 > target */
    switch (relation) {
      case Relation::Less: return RelationVerdict::False_;
      case Relation::LessEqual: return RelationVerdict::False_;
      case Relation::Greater: return RelationVerdict::True_;
      case Relation::GreaterEqual: return RelationVerdict::True_;
      case Relation::Equal: return RelationVerdict::False_;
      case Relation::NotEqual: return RelationVerdict::True_;
    }
  }
  const Rational sq = canon_rat_mul(target, target);
  const bool equal = (sq == n);
  const bool less = (sq < n); /* sqrt(n) > target */
  switch (relation) {
    case Relation::Equal: return equal ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::NotEqual: return equal ? RelationVerdict::False_ : RelationVerdict::True_;
    case Relation::Less: return less ? RelationVerdict::False_ : RelationVerdict::True_;
    case Relation::LessEqual: return less ? RelationVerdict::False_ : !equal ? RelationVerdict::False_ : RelationVerdict::True_;
    case Relation::Greater: return less ? RelationVerdict::True_ : RelationVerdict::False_;
    case Relation::GreaterEqual: return less ? RelationVerdict::True_ : !equal ? RelationVerdict::False_ : RelationVerdict::True_;
  }
  return std::nullopt;
}

/* n de sqrt(n) quando expr e' Pow(n, 1/2) (sqrt dobrado por simplify); ausencia fora. */
std::optional<Rational> as_sqrt(const Expression& expression) {
  if (head_of(expression) != HeadKind::Pow || ast_arg_count(expression) != 2u) return std::nullopt;
  const auto exponent = ast_arg_at(expression, 1).try_rational();
  if (!exponent || *exponent != Rational(1, 2)) return std::nullopt;
  return eval_exact(ast_arg_at(expression, 0));
}

std::optional<RelationVerdict> decide_const_vs_rational(const Expression& lhs, const Expression& rhs, Relation relation) {
  if (const auto coeff = as_pi_multiple(lhs)) {
    if (const auto target = eval_exact(rhs)) return decide_pi_vs_rational(*coeff, *target, relation);
  }
  if (const auto coeff = as_pi_multiple(rhs)) {
    if (const auto target = eval_exact(lhs)) {
      Relation flipped = relation;
      switch (relation) {
        case Relation::Less: flipped = Relation::Greater; break;
        case Relation::Greater: flipped = Relation::Less; break;
        case Relation::LessEqual: flipped = Relation::GreaterEqual; break;
        case Relation::GreaterEqual: flipped = Relation::LessEqual; break;
        default: break;
      }
      if (const auto verdict = decide_pi_vs_rational(*coeff, *target, flipped)) return verdict;
    }
  }
  if (is_constant_named(lhs, "e")) {
    if (const auto target = eval_exact(rhs)) return decide_e_vs_rational(*target, relation);
  }
  if (is_constant_named(rhs, "e")) {
    if (const auto target = eval_exact(lhs)) {
      Relation flipped = relation;
      switch (relation) {
        case Relation::Less: flipped = Relation::Greater; break;
        case Relation::Greater: flipped = Relation::Less; break;
        case Relation::LessEqual: flipped = Relation::GreaterEqual; break;
        case Relation::GreaterEqual: flipped = Relation::LessEqual; break;
        default: break;
      }
      return decide_e_vs_rational(*target, flipped);
    }
  }
  if (const auto n = as_sqrt(lhs)) {
    if (const auto target = eval_exact(rhs)) return decide_sqrt_vs_rational(*n, *target, relation);
  }
  if (const auto n = as_sqrt(rhs)) {
    if (const auto target = eval_exact(lhs)) {
      Relation flipped = relation;
      switch (relation) {
        case Relation::Less: flipped = Relation::Greater; break;
        case Relation::Greater: flipped = Relation::Less; break;
        case Relation::LessEqual: flipped = Relation::GreaterEqual; break;
        case Relation::GreaterEqual: flipped = Relation::LessEqual; break;
        default: break;
      }
      return decide_sqrt_vs_rational(*n, *target, flipped);
    }
  }
  return std::nullopt;
}

RelationWitness verify_relation(const Expression& relation,
                                const std::vector<Replacement>& bindings) {
  RelationWitness witness;
  const auto parsed = relation_from_expression(relation);
  if (!parsed)
    return refused_witness(RelationWitnessRefusal::RelationExpected);  // fora do domínio: node relacional binário
  for (const Replacement& binding : bindings) {
    if (binding.from.is_null() || binding.to.is_null())
      return refused_witness(RelationWitnessRefusal::BindingIncomplete);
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

  // CAMADA 1.5 — constantes vs racional: pi (Machin), e (serie com resto), sqrt(n)
  // (comparacao ao quadrado) — prova exata, sem double.
  if (const auto verdict = decide_const_vs_rational(lhs, rhs, *parsed)) {
    witness.verdict = *verdict;
    witness.exact = true;
    return witness;
  }

  // CAMADA 2 — DOUBLE ROTULADO: decisão com folga derivada da config de precisão da máquina;
  // exact=false carrega o rótulo honesto (valores em lhs/rhs são a base usada). NUNCA promotion
  // silenciosa: quem lê o witness sabe que a base foi approximate.
  // REVIEW(defect)[confirmed]: verify_relation(tan(pi/2) < 0) -> True_ exact=false (approximate pi makes std::tan huge finite); expected Undecided (pole, exact layer correctly returns absence).
  const std::optional<double> left = eval_double(lhs);
  const std::optional<double> right = eval_double(rhs);
  if (left && right) {
    /* Tolerancia GLOBAL explicita (decision_tolerance, comando 'tolerance' do
     * REPL): quando definida, valores dentro dela decidem como IGUAIS na camada
     * aproximada (exact=false, rotulo honesto). Sem ela, a banda da maquina
     * (machine_default_tolerance) continua sendo recusa WithinMachineTolerance. */
    const double explicit_tolerance = decision_tolerance();
    const double tolerance =
        (explicit_tolerance > 0.0 ? explicit_tolerance : machine_default_tolerance()) *
        std::max(1.0, std::max(std::fabs(*left), std::fabs(*right)));
    if (std::fabs(*left - *right) <= tolerance && explicit_tolerance > 0.0) {
      witness.lhs = *left;
      witness.rhs = *right;
      witness.exact = false;
      switch (*parsed) {
        case Relation::Equal: witness.verdict = RelationVerdict::True_; break;
        case Relation::NotEqual: witness.verdict = RelationVerdict::False_; break;
        case Relation::Less: witness.verdict = RelationVerdict::False_; break;
        case Relation::LessEqual: witness.verdict = RelationVerdict::True_; break;
        case Relation::Greater: witness.verdict = RelationVerdict::False_; break;
        case Relation::GreaterEqual: witness.verdict = RelationVerdict::True_; break;
      }
      return witness;
    }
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
    return refused_witness(RelationWitnessRefusal::WithinMachineTolerance);
  }

  // CAMADA 3 — AUSÊNCIA nomeada: nem ℚ nem double cobriram os lados.
  return refused_witness(RelationWitnessRefusal::OrderingNotDecidable);
}

RelationWitness verify_constraint(const InequalityConstraint& constraint,
                                  const std::vector<Replacement>& bindings) {
  const auto node = constraint_to_expression(constraint);
  if (!node) return refused_witness(RelationWitnessRefusal::RelationExpected);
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

std::optional<long long> even_positive_exponent(const Expression& exponent) {
  const auto value = exponent.try_rational();
  if (!value || !value->is_integer() || !value->numerator().fits_long_long())
    return std::nullopt;
  const long long n = value->numerator().to_long_long();
  if (n <= 0 || n % 2 != 0) return std::nullopt;
  return n;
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
    if (even_positive_exponent(ast_arg_at(term, 1))) {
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
        even_positive_exponent(ast_arg_at(rest.front(), 1))) {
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
    decision.reason = FailureDetail::RelationExpected;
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
        decision.reason = FailureDetail::StrictSignNotProved;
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

// Resultado por valor: fronteiras coletadas ou motivo nomeado de recusa.
// (Sem out-parameters: no caminho de falha nada é publicado — o chamador
// recebe só o que a função conseguiu provar, nunca estado parcial.)
struct IntervalCriticalsResult {
  std::vector<IntervalBoundary> boundaries;
  FailureDetail refusal = FailureDetail::None;
  bool ok() const { return refusal == FailureDetail::None; }
};

// Zeros reais de um polinômio univariado via solve() (completo, com rootness
// por substituição); irracionais ganham certificado de localização por
// isolamento Sturm. Devolve as fronteiras ordenadas ou o motivo nomeado.
IntervalCriticalsResult interval_collect_criticals(const Expression& poly,
                                                   const Expression& variable) {
  SolutionSet roots = solve({cond_equal(poly, number(0))}, std::vector<Expression>{variable},
                            Assumptions(), SolveOptions());
  if (roots.failure != FailureKind::None ||
      (!roots.proven_empty() && roots.status != SolveStatus::Complete)) {
    return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerCriticalPointsIncomplete};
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
            return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerCriticalRootNotVerified};
          }
          rational_roots.push_back(*rational);
          continue;
        }
        if (!interval_root_verified(poly, value, variable)) {
          return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerCriticalRootNotVerified};
        }
        bool duplicate = false;
        for (const Expression& prior : irrational_roots)
          if (prior == value) duplicate = true;
        if (!duplicate) irrational_roots.push_back(value);
      }
    }
  }
  std::vector<IntervalBoundary> boundaries;
  for (const Rational& root : rational_roots)
    boundaries.push_back(IntervalBoundary{root, root, interval_rat_to_expr(root)});
  if (!irrational_roots.empty()) {
    const RootIsolationResult iso = isolate_real_roots(poly, variable);
    if (!iso.ok() || !iso.complete) {
      return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerIsolationIncomplete};
    }
    std::vector<const IsolatedRealRoot*> open_leaves;
    for (const IsolatedRealRoot& leaf : iso.roots)
      if (!leaf.point_exact) open_leaves.push_back(&leaf);
    if (open_leaves.size() != irrational_roots.size()) {
      return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerIsolationIncomplete};
    }
    std::vector<std::size_t> leaf_user(open_leaves.size(), std::size_t(-1));
    for (const Expression& root : irrational_roots) {
      const Expression approximated = n_evaluate(root);
      if (approximated.type() != identity_of(NumericNodeType::Approximate)) {
        return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerIsolationIncomplete};
      }
      const double probe = approximated.numeric_payload();
      std::size_t found = std::size_t(-1);
      std::size_t hits = 0;
      for (std::size_t j = 0; j < open_leaves.size(); ++j) {
        const auto lo = interval_rat_to_double(open_leaves[j]->interval.lower());
        const auto hi = interval_rat_to_double(open_leaves[j]->interval.upper());
        if (!lo || !hi) {
          return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerIsolationIncomplete};
        }
        if (probe > *lo && probe < *hi) {
          found = j;
          ++hits;
        }
      }
      if (hits != 1u || found == std::size_t(-1) || leaf_user[found] != std::size_t(-1)) {
        return IntervalCriticalsResult{{}, FailureDetail::IntervalLayerIsolationIncomplete};
      }
      leaf_user[found] = 1;
      boundaries.push_back(IntervalBoundary{open_leaves[found]->interval.lower(),
                                            open_leaves[found]->interval.upper(), root});
    }
  }
  interval_sort_dedupe(boundaries);
  return IntervalCriticalsResult{std::move(boundaries), FailureDetail::None};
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
    decision.reason = FailureDetail::RelationExpected;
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
        decision.reason = FailureDetail::StrictSignNotProved;
        break;
    }
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = FailureDetail::IntervalLayerNonUnivariate;
    return decision;
  }
  const Expression rational_form = together(difference);
  if (rational_form.is_null()) {
    decision.reason = FailureDetail::IntervalLayerNonRational;
    return decision;
  }
  const auto split = interval_split_rational_form(rational_form);
  if (!split) {
    decision.reason = FailureDetail::IntervalLayerNonRational;
    return decision;
  }
  const DegreeResult num_degree = degree(split->first, variable);
  const DegreeResult den_degree = degree(split->second, variable);
  if (!num_degree.is_polynomial || !den_degree.is_polynomial || den_degree.is_zero) {
    decision.reason = FailureDetail::IntervalLayerNonRational;
    return decision;
  }
  std::vector<IntervalBoundary> boundaries;
  if (!num_degree.is_zero) {
    const IntervalCriticalsResult crit = interval_collect_criticals(split->first, variable);
    if (!crit.ok()) {
      decision.reason = crit.refusal;
      return decision;
    }
    boundaries = crit.boundaries;
  }
  if (!den_degree.is_zero && den_degree.degree != 0) {
    const IntervalCriticalsResult crit = interval_collect_criticals(split->second, variable);
    if (!crit.ok()) {
      decision.reason = crit.refusal;
      return decision;
    }
    boundaries.insert(boundaries.end(), crit.boundaries.begin(), crit.boundaries.end());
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
  if (!all_decided) decision.reason = FailureDetail::IntervalLayerSampleNotDecidable;
  return decision;
}

// --- [L-INEQ residual (a)] Não-estritos: estrito + igualdade -----------------------
NonStrictInequalityDecision decide_non_strict_inequality(const Expression& lhs, const Expression& rhs,
                                                         const Assumptions& assumptions) {
  NonStrictInequalityDecision decision;
  if (lhs.is_null() || rhs.is_null()) {
    decision.reason = FailureDetail::RelationExpected;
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
  decision.reason = FailureDetail::NonStrictSignNotProved;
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
    decision.reason = FailureDetail::RelationExpected;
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
  if (!decision.complete && decision.reason == FailureDetail::None)
    decision.reason = all_classified ? FailureDetail::IntervalLayerSampleNotDecidable
                                     : FailureDetail::NonStrictIntervalCriticalNotClassified;
  return decision;
}

// --- [L-INEQ residual (b)] Rede pi/2 para sin/cos de argumento afim ----------------
namespace {

// Lê um argumento afim a*var + b (a,b racionais, a != 0) a partir da forma
// expandida: Add/Mul de racionais e de a*var, sem potências nem Fn.
std::optional<std::pair<Rational, Rational>> trig_affine_coeffs(const Expression& argument,
                                                                const Expression& variable) {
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
      if (!visit(term)) return std::nullopt;
  } else if (!visit(expanded)) {
    return std::nullopt;
  }
  if (a.is_zero()) return std::nullopt;
  return std::pair{a, b};
}

// sin/cos em múltiplo de pi/2: k = 2*u_pi (inteiro). Valores em {-1,0,1}.
long long trig_at_quarter(FnKind kind, long long k) {
  const long long r = ((k % 4) + 4) % 4;
  if (kind == FnKind::Sin) return r == 1 ? 1 : (r == 3 ? -1 : 0);
  if (kind == FnKind::Cos) return r == 0 ? 1 : (r == 2 ? -1 : 0);
  return 0;  // inalcan��vel: chamadores pr�-filtram Sin/Cos (bad_term caso contr�rio)
}

}  // namespace

TrigPiLatticeDecision decide_strict_inequality_by_pi_lattice(const Expression& lhs,
                                                             const Expression& rhs,
                                                             const Expression& variable) {
  TrigPiLatticeDecision decision;
  if (lhs.is_null() || rhs.is_null() || variable.is_null() ||
      variable.type() != identity_of(AtomicNodeType::Symbol)) {
    decision.reason = FailureDetail::RelationExpected;
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = FailureDetail::TrigLatticeNonUnivariate;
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
    const auto affine = trig_affine_coeffs(ast_arg_at(trig_factor, 0), variable);
    if (!affine) {
      decision.reason = FailureDetail::TrigLatticeArgumentNotAffine;
      return decision;
    }
    saw_trig = true;
    trig_terms.push_back(TrigTerm{trig_factor.fn_kind(), affine->first, affine->second, coeff});
  }
  if (bad_term) {
    decision.reason = FailureDetail::TrigLatticeTermNotSupported;
    return decision;
  }
  if (!saw_trig) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  // Período comum: P (em pi) com a*P múltiplo par de 1 para todo a: P = 2*lcm
  // dos denominadores reduzidos dos a (um período válido, talvez não mínimo).
  long long denom_lcm = 1;
  for (const TrigTerm& trig : trig_terms) {
    const Integer den = trig.slope.denominator();
    if (!den.fits_long_long()) {
      decision.reason = FailureDetail::TrigLatticePeriodTooLarge;
      return decision;
    }
    const long long d = den.to_long_long();
    denom_lcm = denom_lcm / std::gcd(denom_lcm, d) * d;
    if (denom_lcm > 8) {
      decision.reason = FailureDetail::TrigLatticePeriodTooLarge;
      return decision;
    }
  }
  const Rational period(2 * denom_lcm, 1);
  decision.period_pi = period;
  // Pontos críticos em [0, period): x_pi = (k/2 - b)/a para inteiro k.
  std::vector<Rational> criticals;
  for (const TrigTerm& trig : trig_terms) {
    // REVIEW(defect)[confirmed]: pi-lattice treats intercept b as if argument were a*x + b*pi (numerator k/2 - b, not k/2 - b/pi); sin(x+1)<0 returns cells identical to sin(x)<0, claiming [pi/2,pi) False_ while x=0.75*pi gives sin<0 True_. Expected criticals from a*x+b = k*pi/2 (intercept in x-units, or reject non-pi intercepts).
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
    decision.reason = FailureDetail::TrigLatticePeriodTooLarge;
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
  if (!all_decided) decision.reason = FailureDetail::TrigLatticeCellNotDecided;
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
    decision.reason = FailureDetail::RelationExpected;
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = FailureDetail::TrigLatticeNonUnivariate;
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
      decision.reason = FailureDetail::TrigLatticePolyMixedArguments;
      return decision;
    }
    saw_trig = true;
    terms.push_back(PolyTrigTerm{trig_factor.fn_kind(), coeff});
  }
  if (bad_term) {
    decision.reason = FailureDetail::TrigLatticeTermNotSupported;
    return decision;
  }
  if (!saw_trig) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  const DegreeResult g_degree = degree(common_g, variable);
  if (!g_degree.is_polynomial || g_degree.degree < 2) {
    decision.reason = FailureDetail::TrigLatticePolyArgumentNotPolynomial;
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
      decision.reason = FailureDetail::TrigLatticePolyPartitionIncomplete;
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
    if (kind == FnKind::Cos) return r == 0 ? 1 : (r == 2 ? -1 : 0);
    return 0;  // inalcan��vel: chamadores pr�-filtram Sin/Cos (bad_term caso contr�rio)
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
  if (!all_decided) decision.reason = FailureDetail::TrigLatticeCellNotDecided;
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
    decision.reason = FailureDetail::RelationExpected;
    return decision;
  }
  const Expression difference = make_add({rhs, make_mul({number(-1), lhs})});
  const std::vector<Identifier> free_ids = internal::free_symbols_of(difference);
  if (free_ids.empty()) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  if (free_ids.size() != 1u || free_ids.front() != variable.symbol_identity()) {
    decision.reason = FailureDetail::TrigLatticeNonUnivariate;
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
    decision.reason = FailureDetail::TrigLatticeTermNotSupported;
    return decision;
  }
  if (!saw_trig) {
    decision.reason = FailureDetail::TrigLatticeNoTrigTerm;
    return decision;
  }
  if (decision.distinct_arguments.size() > 3u) {
    decision.reason = FailureDetail::TrigLatticePolyMixedTooManyArguments;
    return decision;
  }
  for (const Expression& g : decision.distinct_arguments) {
    const DegreeResult g_degree = degree(g, variable);
    if (!g_degree.is_polynomial || g_degree.is_zero || g_degree.degree < 1) {
      decision.reason = FailureDetail::TrigLatticePolyArgumentNotPolynomial;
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
        decision.reason = FailureDetail::TrigLatticePolyMixedPartitionIncomplete;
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
    if (kind == FnKind::Cos) return r == 0 ? 1 : (r == 2 ? -1 : 0);
    return 0;  // inalcan��vel: chamadores pr�-filtram Sin/Cos (bad_term caso contr�rio)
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
  if (!all_decided) decision.reason = FailureDetail::TrigLatticeCellNotDecided;
  return decision;
}

// --- [L-INEQ residual (c)] Sistemas AND/OR de átomos estritos -------------------------
StrictInequalitySystemDecision decide_strict_inequality_system(
    const InequalitySystem& system, const Assumptions& assumptions) {
  StrictInequalitySystemDecision decision;
  if (system.constraints.empty()) {
    decision.reason = FailureDetail::RelationExpected;
    return decision;
  }
  for (const InequalityConstraint& constraint : system.constraints) {
    if (!is_valid_constraint(constraint)) {
      decision.reason = FailureDetail::RelationExpected;
      return decision;
    }
    // REVIEW(contract)[confirmed]: non-strict (or invalid) atom -> early return with empty atom_verdicts; expected one verdict per constraint (header: atom_verdicts is parallel to the system).
    if (constraint.relation != Relation::Less && constraint.relation != Relation::Greater) {
      decision.reason = FailureDetail::MultiInequalityNonStrictAtom;
      return decision;
    }
  }
  FailureDetail first_undecided_reason = FailureDetail::None;
  for (const InequalityConstraint& constraint : system.constraints) {
    // Normaliza para lhs < rhs.
    const Expression& lo_side = constraint.relation == Relation::Less ? *constraint.lhs : *constraint.rhs;
    const Expression& hi_side = constraint.relation == Relation::Less ? *constraint.rhs : *constraint.lhs;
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
          atom.reason = FailureDetail::None;
        } else if (all_false) {
          atom.verdict = RelationVerdict::False_;
          atom.reason = FailureDetail::None;
        }
        if (atom.verdict != RelationVerdict::Undecided) break;
      }
    }
    if (atom.verdict == RelationVerdict::Undecided && first_undecided_reason == FailureDetail::None)
      first_undecided_reason = atom.reason != FailureDetail::None ? atom.reason
                                                                  : FailureDetail::MultiInequalityAtomNotProved;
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
      decision.reason = first_undecided_reason != FailureDetail::None
                            ? first_undecided_reason
                            : FailureDetail::MultiInequalityAtomNotProved;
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
      decision.reason = first_undecided_reason != FailureDetail::None
                            ? first_undecided_reason
                            : FailureDetail::MultiInequalityAtomNotProved;
    }
  }
  return decision;
}

}  // namespace symmath
