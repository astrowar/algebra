// Motor de transformacao por regras: ponto fixo iterativo com auditoria, deteccao de
// ciclos e tetos de recurso, mais os conjuntos predefinidos de identidades seguras.
//
// SEMANTICA DO MOTOR (contrato implementado aqui):
//   * cada PASSADA eh uma percorrida pre-order completa (raiz incluida, LevelSpec{-1,true}
//     via o walker compartilhado internal/walk.hpp); em cada no elegivel tentam-se as
//     regras em ordem de insercao e a PRIMEIRA que produzir vence esse no;
//   * uma subarvore reescrita nao e re-percorrida na mesma passada (o proximo round cuida
//     disso), logo o ponto fixo surge da comparacao estrutural entre rounds consecutivos;
//   * StopReason::FixedPoint quando duas passadas seguidas produzam a mesma forma;
//     MaxIterations/NodeLimit/CycleDetected interrompem e reportam FailureKind::ResourceLimit
//     (motor parado por politica de recursos != convergencia demonstrada);
//   * RuleSet vazio -> NoRules sem falha: o motor existe, simplesmente nao ha o que aplicar;
//   * TransformContext::assumptions é ligado pelo overload aditivo de transform com
//     Assumptions ([DEC-13]); as sobrecargas antigas seguem com colecao vazia (comportamento
//     anterior por construcao) — os presets sonoros consultam esse canal.
#include "internal/ast_args.hpp"
#include "symmath/core/complexity.hpp"  // [MEM-BUDGET] estimate_footprint da cobrança por operação
#include "symmath/core/failure.hpp"
#include "symmath/core/trap.hpp"
#include "engine/limits_detail.hpp"

#include "internal/poly_canon.hpp"
#include "internal/walk.hpp"
#include "symmath/engine/rules.hpp"

#include <algorithm>
#include <optional>
#include <vector>

namespace symmath {
// Declaracoes locais (uso so neste TU; removidas do header publico).
RuleSet union_of(const RuleSet& left, const RuleSet& right);


namespace {

// --- Predicados atomicos sobre literais --------------------------------------

// [BATCH-engine-diag / SHC-207] Fold-aware constant evaluation for anchor tests. Measured gap before
// this addition: the public factories do not fold constant arithmetic (make_add({1,-1}) survives as
// add(1,-1)), so literal-only anchor tests missed exact identities such as x^(1-1), x^(0+0) under a
// Nonzero declaration, sin(1-1) and complex_number(3, 0+0). The direct literal path below runs FIRST,
// keeping every currently-literal behaviour byte-identical; only when it declines does the exact fold
// get consulted. Fail-closed rules: any free symbol, Hold/Inactive node, non-integer or failing
// exponent, and division by zero all decline (return no value); zero-to-the-zero declines everywhere,
// matching the house decision DEC-13 ("0^0 refused everywhere"). Arithmetic reuses the canonical
// rational layer (internal/rat_detail.hpp), so no second truth is introduced.
std::optional<Rational> folded_constant_value(const Expression& expression);

/**
 * @details Dobra uma cadeia aditiva ou multiplicativa de constantes racionais exatas.
 * @param expression Nó Add ou Mul cujos filhos são avaliados.
 * @param kind Add soma os valores; Mul os multiplica.
 * @return Valor racional dobrado, ou nullopt quando algum filho não tem valor constante exato.
 */
std::optional<Rational> fold_rational_add_chain(const Expression& expression, NodeIdentity kind) {
  std::optional<Rational> accumulator;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression child = ast_arg_at(expression, ast_arg_i);
    const std::optional<Rational> value = folded_constant_value(child);
    if (!value) return std::nullopt;
    accumulator = accumulator ? std::optional<Rational>(
        kind == identity_of(AlgebraicNodeType::Add) ? canon_rat_add(*accumulator, *value)
                              : canon_rat_mul(*accumulator, *value))
                              : value;
  }
  return accumulator;
}

/**
 * @details Dobra uma potência racional exata de base e expoente inteiros.
 * @param children Dois valores racionais: base e expoente.
 * @return Valor racional da potência, ou nullopt para aridade errada, expoente não inteiro, 0^0 ou expoente fora de long long.
 */
std::optional<Rational> fold_rational_power(const std::vector<std::optional<Rational>>& children) {
  if (children.size() != 2 || !children[0] || !children[1]) return std::nullopt;
  const Rational base = *children[0];
  const Rational exponent = *children[1];
  if (!exponent.is_integer()) return std::nullopt;          // fractional exponents need another layer
  if (base.is_zero() && exponent.is_zero()) return std::nullopt;   // DEC-13: 0^0 refused everywhere
  const Integer magnitude = exponent.numerator();
  if (!magnitude.fits_long_long()) return std::nullopt;
  const bool power_negative = exponent.is_negative();
  long long remaining = magnitude.to_long_long();
  // REVIEW(defect)[UNCERTAIN]: remaining == LLONG_MIN makes -remaining signed-overflow UB (could not
  // verify reachability through a public rule, e.g. Pow(2, Pow(-2,63)) under mul_one).
  if (remaining < 0) remaining = -remaining;
  Rational result{1};
  Rational factor = base;
  while (remaining > 0) {                                   // exact binary exponentiation on Rational
    if ((remaining & 1) != 0) result = canon_rat_mul(result, factor);
    remaining >>= 1;
    if (remaining > 0) factor = canon_rat_mul(factor, factor);
  }
  if (power_negative) return canon_rat_div(Rational{1}, result);   // b^(-k): division may fail closed
  return result;
}

/**
 * @details Avalia uma expressão constante racional exata por literal ou dobra exata de Add, Mul e Pow.
 * @param expression Expressão a avaliar.
 * @return Valor racional exato, ou nullopt para símbolos livres, Hold, Inactive e formas não constantes.
 * @note O caminho literal é consultado primeiro; a dobra só é usada quando o literal declina e 0^0 é recusado.
 */
std::optional<Rational> folded_constant_value(const Expression& expression) {
  if (expression.is_null()) return std::nullopt;
  const auto direct = expression.try_rational();
  if (direct) return direct;                                // literal fast path stays first
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
          return fold_rational_add_chain(expression, expression.type());
        case AlgebraicNodeType::Pow: {
          std::vector<std::optional<Rational>> children;
          for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
            const Expression child = ast_arg_at(expression, ast_arg_i);
            children.push_back(folded_constant_value(child));
          }
          return fold_rational_power(children);
        }
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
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
  return std::nullopt;   // free symbols, Hold/Inactive and everything else decline by construction
}

/**
 * @details Testa se uma expressão é um literal inteiro de valor dado, dobrando constantes quando preciso.
 * @param e Expressão consultada.
 * @param value Valor inteiro esperado.
 * @return true somente quando o valor inteiro exato coincide.
 */
bool integer_literal(const Expression& e, long long value) {
  const std::optional<Rational> rational = e.try_rational();
  if (rational && rational->is_integer()) {
    const Integer numerator = rational->numerator();
    return numerator.fits_long_long() && numerator.to_long_long() == value;
  }
  const std::optional<Rational> folded = folded_constant_value(e);
  if (!folded || !folded->is_integer()) return false;
  const Integer numerator = folded->numerator();
  return numerator.fits_long_long() && numerator.to_long_long() == value;
}

/**
 * @details Testa se uma expressão vale zero.
 * @param e Expressão consultada.
 * @return true somente quando e é o inteiro 0, literal ou dobrado.
 */
bool is_zero(const Expression& e) { return integer_literal(e, 0); }

/**
 * @details Testa se alguma potência em uma árvore tem expoente negativo literal ou dobrado.
 * @param expr Árvore percorrida.
 * @return true quando há um Pow com expoente negativo.
 * @note Guarda estrutural para polos em produtos por zero; expoentes simbólicos não são inferidos.
 */
bool contains_negative_power(const Expression& expr) {
  if (expr.type() == identity_of(AlgebraicNodeType::Pow)) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (exponent && exponent->is_negative()) return true;
    // [SHC-232] Folded-exponent sibling: the factories keep constant arithmetic raw, so pow(x, add(1,-2))
    // carried a pole-shaped exponent past this LITERAL-only test while its literal twin refused under
    // DEC-13(a) (measured D04 internal contradiction: transform published 0 for the folded form). The
    // fold-aware evaluator introduced by SHC-207 closes exactly this class; free symbols decline by
    // construction, so ordinary symbolic exponents are untouched.
    const std::optional<Rational> folded_exponent = folded_constant_value(ast_arg_at(expr, 1));
    if (folded_exponent && folded_exponent->is_integer() && folded_exponent->is_negative()) return true;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expr, ast_arg_i);
    if (contains_negative_power(arg)) return true;
  }
  return false;
}

/**
 * @details Testa se alguma parte de uma árvore é uma potência 0^0 (base e expoente nulos).
 * @param expr Árvore percorrida.
 * @return true quando há um Pow(0,0) em qualquer profundidade.
 * @note 0^0 é indeterminado (DEC-13): is_zero dobra constantes, logo Pow(0,1-1)
 * também conta. Sem prova de não-nulidade, a ausência de inferência deixa a
 * forma recusada em vez de colapsada para 0/1.
 */
bool contains_zero_pow_zero(const Expression& expr) {
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2 &&
      is_zero(ast_arg_at(expr, 0)) && is_zero(ast_arg_at(expr, 1)))
    return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expr, ast_arg_i);
    if (contains_zero_pow_zero(arg)) return true;
  }
  return false;
}

/**
 * @details Testa se alguma parte de uma árvore é um valor estendido.
 * @param expr Árvore percorrida.
 * @return true quando há um nó Extended em qualquer profundidade.
 */
bool contains_extended_value(const Expression& expr) {
  if (expr.type() == identity_of(NumericNodeType::Extended)) return true;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expr); ++ast_arg_i) {
    const Expression arg = ast_arg_at(expr, ast_arg_i);
    if (contains_extended_value(arg)) return true;
  }
  return false;
}

/**
 * @details Testa se uma base é comprovadamente não-nula por literal ou hipótese.
 * @param base Base consultada.
 * @param ctx Contexto com as hipóteses vigentes.
 * @return true para literal numérico diferente de zero ou declaração direta Nonzero no contexto.
 * @note Não há motor de inferência; sem declaração, bases simbólicas são recusadas.
 */
// REVIEW(unhandled)[LIKELY]: proven_nonzero_base only accepts Rational literals, so
// complex_number(3,4)^0 and other provably-nonzero non-Rational bases are refused (safe, but missed).
bool proven_nonzero_base(const Expression& base, const TransformContext& ctx) {
  const auto literal = base.try_rational();
  if (literal && !literal->is_zero()) return true;
  return ctx.assumptions.has_nonzero(base);
}

/**
 * @details Remove os elementos que satisfazem um predicado de remoção.
 * @param items Elementos a filtrar.
 * @param drop Predicado de remoção.
 * @return Vetor sem os elementos removidos, ou nullopt quando nada saiu.
 */
std::optional<std::vector<Expression>> without(const std::vector<Expression>& items,
                                              const std::function<bool(const Expression&)>& drop) {
  std::vector<Expression> kept;
  std::size_t removed = 0;
  for (const Expression& item : items)
    if (drop(item)) ++removed; else kept.push_back(item);
  if (removed == 0) return std::nullopt;
  return kept;
}

// Regras de identidade: cada maker devolve Rule{id, funcao pura}. Os ids sao constantes
// publicas-para-o-modulo (enum abaixo): a deduplicacao de union_of usa SOMENTE o id, porque
// closures nao sao comparaveis (mesma decisao de pattern_equality/predicate_id).
constexpr RuleId kAddZero = 101, kMulZero = 102, kMulOne = 103;
constexpr RuleId kPowOne = 201, kPowZero = 202;
constexpr RuleId kReciprocalCancel = 301;
constexpr RuleId kSinZero = 401, kCosZero = 402, kTanZero = 403;
constexpr RuleId kComplexRealOnly = 501;
constexpr RuleId kExpZero = 601, kLogOne = 602, kAbsZero = 603;

/**
 * @details Cria uma função de regra que remove de um Add os operandos que satisfazem um predicado.
 * @param drop Predicado de remoção aplicado a cada operando.
 * @return Regra que produz a soma restante, um único operando ou zero; não se aplica fora de Add ou sem remoção.
 * @note O predicado é um ponteiro de função, não std::function, para manter o closure pequeno.
 */
RuleFunction drop_from_add(bool (*drop)(const Expression&)) {
  return [drop](const Expression& e, const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Add)) return RuleResult::not_applicable();
    const std::optional<std::vector<Expression>> kept =
        without(e.args(), [drop](const Expression& f) { return drop(f); });
    if (!kept) return RuleResult::not_applicable();
    if (kept->empty()) return RuleResult::produced(number(0));
    if (kept->size() == 1) return RuleResult::produced((*kept)[0]);
    return RuleResult::produced(make_add(*kept));
  };
}

/**
 * @details Cria uma função de regra que remove de um Mul os fatores iguais a uma unidade dada.
 * @param unit Valor inteiro unitário a remover.
 * @return Regra que produz o produto restante, um único fator ou a unidade; não se aplica fora de Mul ou sem remoção.
 */
RuleFunction drop_from_mul(long long unit) {
  return [unit](const Expression& e, const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Mul)) return RuleResult::not_applicable();
    const std::optional<std::vector<Expression>> kept =
        without(e.args(), [unit](const Expression& f) { return integer_literal(f, unit); });
    if (!kept) return RuleResult::not_applicable();
    if (kept->empty()) return RuleResult::produced(number(unit));
    if (kept->size() == 1) return RuleResult::produced((*kept)[0]);
    return RuleResult::produced(make_mul(*kept));
  };
}

/**
 * @details Empacota um identificador e uma função de regra em uma Rule.
 * @param id Identidade opaca da regra.
 * @param function Função de regra.
 * @return Rule com o id e a função fornecidos.
 */
Rule make_rule(RuleId id, RuleFunction function) { return Rule{id, std::move(function)}; }

/**
 * @details Cria a regra que remove zeros de uma soma.
 * @return Regra kAddZero que aplica drop_from_add(is_zero).
 */
Rule add_zero_rule() { return make_rule(kAddZero, drop_from_add(is_zero)); }

/**
 * @details Cria a regra que zera um produto com fator zero, recusando polos e valores estendidos nos demais fatores.
 * @return Regra kMulZero.
 * @note A recusa é not_applicable, preservando a entrada; 0 vezes fator com polo ou valor estendido não vira 0.
 */
Rule mul_zero_rule() {
  RuleFunction fn = [](const Expression& e, const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Mul)) return RuleResult::not_applicable();
    const std::size_t factor_count = ast_arg_count(e);
    for (std::size_t i = 0; i < factor_count; ++i) {
      if (!is_zero(ast_arg_at(e, i))) continue;
      // [CLUSTER-harm / B-03, extension of DEC-13(a)] Refuse when any OTHER factor is either a proven
      // pole (negative literal exponent) or a typed indeterminate (Extended kind: positive/negative/
      // complex infinity, or Indeterminate). Facts measured before this fix: transform published 0 for
      // 0 * (+inf / -inf / complex-infinity / Indeterminate); the house itself contradicts that result
      // (equivalent(mul(0,+inf),0) is FALSE) and the universal convention is NaN (Sympy, measured).
      // Channel used: the existing not_applicable identity-preserving outcome; capacity unchanged:
      // 0 * x still simplifies to 0 and 0 * rational still publishes 0.
      // Pow(0,0) em outro fator também recusa: 0^0 é indeterminado (DEC-13),
      // como pow_zero_rule recusa; 0 * indeterminado não vira 0.
      for (std::size_t j = 0; j < factor_count; ++j)
        if (j != i && (contains_negative_power(ast_arg_at(e, j)) ||
                    contains_extended_value(ast_arg_at(e, j)) ||
                    contains_zero_pow_zero(ast_arg_at(e, j))))
          return RuleResult::not_applicable();
      return RuleResult::produced(number(0));
    }
    return RuleResult::not_applicable();
  };
  return make_rule(kMulZero, std::move(fn));
}

/**
 * @details Cria a regra que remove fatores iguais a 1 de um produto.
 * @return Regra kMulOne.
 */
Rule mul_one_rule() { return make_rule(kMulOne, drop_from_mul(1)); }

/**
 * @details Cria a regra que reduz potência de expoente 1 à base.
 * @return Regra kPowOne que exige Pow binário e expoente literal 1.
 */
Rule pow_one_rule() {
  RuleFunction fn = [](const Expression& e, const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return RuleResult::not_applicable();
    return integer_literal(ast_arg_at(e, 1), 1) ? RuleResult::produced(ast_arg_at(e, 0))
                                                : RuleResult::not_applicable();
  };
  return make_rule(kPowOne, std::move(fn));
}

/**
 * @details Cria a regra que reduz potência de expoente 0 a 1 somente com base comprovadamente não-nula.
 * @return Regra kPowZero.
 * @note 0^0 é recusado; bases simbólicas sem declaração Nonzero também são recusadas.
 */
Rule pow_zero_rule() {
  // [DEC-13(c)] x⁰→1 SOMENTE com base comprovadamente não-nula; 0⁰ recusado em toda parte
  // (coerente com core/equivalent que já recusa — DEC-09=A alinhado ao engine aqui).
  RuleFunction fn = [](const Expression& e, const TransformContext& ctx) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(e) != 2) return RuleResult::not_applicable();
    if (!integer_literal(ast_arg_at(e, 1), 0)) return RuleResult::not_applicable();
    if (!proven_nonzero_base(ast_arg_at(e, 0), ctx)) return RuleResult::not_applicable();
    return RuleResult::produced(number(1));
  };
  return make_rule(kPowZero, std::move(fn));
}

/**
 * @details Cria a regra que cancela um fator com sua potência de expoente -1 no mesmo produto.
 * @return Regra kReciprocalCancel.
 * @note Exige igualdade estrutural entre bases e base comprovadamente não-nula; a falha de um par não aborta os demais.
 */
Rule reciprocal_cancel_rule() {
  RuleFunction fn = [](const Expression& e, const TransformContext& ctx) -> RuleResult {
    if (e.type() != identity_of(AlgebraicNodeType::Mul)) return RuleResult::not_applicable();
    const std::size_t factor_count = ast_arg_count(e);
    for (std::size_t i = 0; i < factor_count; ++i) {
      if (ast_arg_at(e, i).type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(ast_arg_at(e, i)) != 2) continue;
      const Expression pair_base = ast_arg_at(ast_arg_at(e, i), 0);
      if (!integer_literal(ast_arg_at(ast_arg_at(e, i), 1), -1)) continue;
      for (std::size_t j = 0; j < factor_count; ++j) {
        if (j == i || ast_arg_at(e, j) != pair_base) continue;
        if (!proven_nonzero_base(pair_base, ctx)) continue;  // [SHC-046] skip do par, nao fome global
        std::vector<Expression> kept;
        for (std::size_t k = 0; k < factor_count; ++k)
          if (k != i && k != j) kept.push_back(ast_arg_at(e, k));
        if (kept.empty()) return RuleResult::produced(number(1));
        return RuleResult::produced(make_mul(kept));
      }
    }
    return RuleResult::not_applicable();
  };
  return make_rule(kReciprocalCancel, std::move(fn));
}

/**
 * @details Cria uma regra de valor-âncora para funções de um argumento, como trigonométricas e especiais.
 * @param kind Função alvo.
 * @param result Valor substituído quando a âncora casa.
 * @param id Identidade opaca da regra.
 * @param exact_arity true exige exatamente um argumento; false lê apenas o primeiro.
 * @return Regra que produz o valor âncora quando o primeiro argumento é 0, ou 1 para Log.
 * @note Trigonométricas e especiais exigem exatamente um argumento.
 */
Rule zero_anchor_fn_rule(FnKind kind, long long result, RuleId id, bool exact_arity) {
  RuleFunction fn = [kind, result, exact_arity](const Expression& e,
                                                const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(FunctionalNodeType::Fn) || e.fn_kind() != kind || ast_arg_count(e) == 0 ||
        (exact_arity && ast_arg_count(e) != 1))
      return RuleResult::not_applicable();
    const bool anchor = kind == FnKind::Log ? integer_literal(ast_arg_at(e, 0), 1)
                                            : is_zero(ast_arg_at(e, 0));
    return anchor ? RuleResult::produced(number(result)) : RuleResult::not_applicable();
  };
  return make_rule(id, std::move(fn));
}

/**
 * @details Cria uma regra trigonométrica de valor em zero, exigindo exatamente um argumento.
 * @param kind Função trigonométrica alvo.
 * @param result Valor substituído quando o argumento é zero.
 * @param id Identidade opaca da regra.
 * @return Regra de âncora zero para a função indicada.
 */
Rule trig_zero_rule(FnKind kind, long long result, RuleId id) {
  return zero_anchor_fn_rule(kind, result, id, /*exact_arity=*/true);
}

/**
 * @details Cria a regra que reduz complexo de parte imaginária zero ao número real.
 * @return Regra kComplexRealOnly para Complex binário.
 */
Rule complex_real_rule() {
  RuleFunction fn = [](const Expression& e, const TransformContext&) -> RuleResult {
    if (e.type() != identity_of(NumericNodeType::Complex) || ast_arg_count(e) != 2) return RuleResult::not_applicable();
    return is_zero(ast_arg_at(e, 1)) ? RuleResult::produced(ast_arg_at(e, 0))
                                     : RuleResult::not_applicable();
  };
  return make_rule(kComplexRealOnly, std::move(fn));
}

/**
 * @details Cria uma regra de valor especial em zero, exigindo exatamente um argumento.
 * @param kind Função especial alvo.
 * @param result Valor substituído quando o argumento é zero ou um, para Log.
 * @param id Identidade opaca da regra.
 * @return Regra de âncora especial para a função indicada.
 */
Rule special_zero_rule(FnKind kind, long long result, RuleId id) {
  return zero_anchor_fn_rule(kind, result, id, /*exact_arity=*/true);
}

// --- Mecanica do ponto fixo ---------------------------------------------------

// form_seen: versão única em internal/walk.hpp.

/** Resultado de um passo de regra sobre um nó: forma produzida e id vencedor, por valor. */
struct StepResult {
  std::optional<Expression> expression;
  std::optional<RuleId> rule_id;
  bool ok() const { return expression.has_value(); }
};

/**
 * @details Aplica a primeira regra que produz em um nó.
 * @param node Nó a transformar.
 * @param rules Conjunto de regras tentadas em ordem.
 * @param ctx Contexto da passada.
 * @return StepResult com a forma produzida e o id da regra vencedora, ou vazio quando nenhuma regra se aplica.
 */
StepResult step_node(const Expression& node, const RuleSet& rules, const TransformContext& ctx) {
  for (const Rule& rule : rules.rules()) {
    const RuleResult result = rule.apply ? rule.apply(node, ctx) : RuleResult::not_applicable();
    if (!result.applied) continue;
    return StepResult{std::move(result.expression), rule.id};
  }
  return StepResult{};
}

/** Resultado de uma passada: árvore reescrita e ids das regras aplicadas, em ordem de visita. */
struct PassOutcome {
  Expression tree;
  std::vector<RuleId> applied;
};

/**
 * @details Executa uma passada de transformação sobre uma árvore, em pré-ordem incluindo a raiz.
 * @param root Raiz percorrida.
 * @param rules Conjunto de regras aplicado.
 * @param iteration Número da iteração atual.
 * @param assumptions Hipóteses vigentes na rodada.
 * @return PassOutcome com a árvore após a passada e os ids aplicados; subárvores reescritas não são re-percorridas na mesma passada.
 */
PassOutcome run_pass(const Expression& root, const RuleSet& rules, long long iteration,
                     const Assumptions& assumptions) {
  TransformContext ctx;
  ctx.assumptions = assumptions;   // [DEC-13] canal declarado pelo chamador chega às regras
  ctx.iteration = iteration;
  ctx.nodes = count_nodes(root);
  std::vector<RuleId> applied;
  Expression tree = rewrite_levels(
      root, LevelSpec{-1, true},
      [&](const Expression& node, long long) -> std::optional<Expression> {
        const StepResult step = step_node(node, rules, ctx);
        if (step.rule_id) applied.push_back(*step.rule_id);
        return step.expression;
      });
  return PassOutcome{std::move(tree), std::move(applied)};
}

/**
 * @details Preenche o motivo de parada e a falha de um resultado de transformação.
 * @param result Resultado parcial a completar (por valor).
 * @param reason Motivo de parada.
 * @param failure Falha estruturada registrada.
 * @return Resultado com motivo de parada e falha registrados.
 */
TransformResult finish(TransformResult result, StopReason reason, FailureKind failure) {
  result.stop_reason = reason;
  result.failure = failure;
  return result;
}

/**
 * @details Testa se uma contagem de nós excede o teto de nós das opções.
 * @param options Opções com max_nodes.
 * @param nodes Contagem de nós a verificar.
 * @return true somente quando o teto está ligado e nodes é maior que max_nodes.
 */
bool over_node_budget(const TransformOptions& options, std::size_t nodes) {
  return options.max_nodes != 0 && nodes > options.max_nodes;
}

}  // namespace

RuleSet RuleSet::with_rule(Rule rule) const {
  std::vector<Rule> merged = rules_;
  merged.push_back(std::move(rule));
  return RuleSet(std::move(merged));
}

RuleSet algebraic_rules() {
  return RuleSet({add_zero_rule(), mul_zero_rule(), mul_one_rule()});
}

RuleSet polynomial_rules() { return RuleSet({pow_one_rule(), pow_zero_rule()}); }

RuleSet rational_rules() { return RuleSet({reciprocal_cancel_rule()}); }

RuleSet trigonometric_rules() {
  return RuleSet({trig_zero_rule(FnKind::Sin, 0, kSinZero),
                  trig_zero_rule(FnKind::Cos, 1, kCosZero),
                  trig_zero_rule(FnKind::Tan, 0, kTanZero)});
}

RuleSet complex_rules() { return RuleSet({complex_real_rule()}); }

RuleSet special_function_rules() {
  return RuleSet({special_zero_rule(FnKind::Exp, 1, kExpZero),
                  special_zero_rule(FnKind::Log, 0, kLogOne),
                  special_zero_rule(FnKind::Abs, 0, kAbsZero)});
}

// Deduplicacao por RuleId: mantem a PRIMEIRA ocorrencia de cada id. Duas closures com o mesmo
// id sao tratadas como a mesma regra (identidade opaca vem do chamador, nao do comportamento).
RuleSet union_of(const RuleSet& left, const RuleSet& right) {
  std::vector<Rule> merged = left.rules();
  for (const Rule& candidate : right.rules()) {
    const bool duplicate = std::any_of(
        merged.begin(), merged.end(),
        [&](const Rule& known) { return known.id == candidate.id; });
    if (!duplicate) merged.push_back(candidate);
  }
  return RuleSet(std::move(merged));
}

RuleSet operator|(const RuleSet& left, const RuleSet& right) { return union_of(left, right); }

RuleSet transformation_rules(std::initializer_list<RuleSet> sets) {
  RuleSet merged;
  for (const auto& set : sets) merged = union_of(merged, set);
  return merged;
}

// [MEM-BUDGET/R4(1)(3)] Cobrança pré-alocação POR OPERAÇÃO: footprint × fator de segurança contra
// options.memory_budget_bytes (0 = ilimitado). O teto de nós mantém precedência (compatibilidade:
// NodeLimit continua sendo quem recusa primeiro quando ambos estouram) — o orçamento de memória
// pega O QUE max_nodes não pega (payloads largos: limbs/identificadores/buffers temporários).
// over_memory_budget: versão única over_memory_estimate() em engine/limits.hpp.

TransformResult transform(const Expression& expression, const RuleSet& rules) {
  TransformOptions options;
  return transform(expression, rules, options);
}

TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options) {
  return transform(expression, rules, options, Assumptions{});
}

TransformResult transform(const Expression& expression, const RuleSet& rules,
                          const TransformOptions& options, const Assumptions& assumptions) {
  TransformResult out;
  out.expression = expression;
  out.nodes = count_nodes(expression);
  if (rules.empty()) {
    return finish(std::move(out), StopReason::NoRules, FailureKind::None);
  }
  if (options.max_iterations <= 0) {
    return finish(std::move(out), StopReason::MaxIterations, FailureKind::ResourceLimit);
  }
  std::vector<Expression> seen;  // formas ja visitadas (deteccao de ciclos)
  seen.push_back(expression);
  std::vector<RuleId> applied;
  Expression current = expression;
  for (long long iteration = 1;; ++iteration) {
    out.iterations = iteration;
    if (over_memory_estimate(current, options.memory_budget_bytes)) {  // ANTES de alocar dentro da passada
      out = finish(std::move(out), StopReason::MemoryBudget, FailureKind::ResourceLimit);
      break;
    }
    PassOutcome pass = run_pass(current, rules, iteration, assumptions);
    current = std::move(pass.tree);
    applied.insert(applied.end(), pass.applied.begin(), pass.applied.end());
    out.nodes = count_nodes(current);
    if (over_node_budget(options, out.nodes)) {
      out = finish(std::move(out), StopReason::NodeLimit, FailureKind::ResourceLimit);
      break;
    }
    if (over_memory_estimate(current, options.memory_budget_bytes)) {  // cobrança na adoção da passada
      out = finish(std::move(out), StopReason::MemoryBudget, FailureKind::ResourceLimit);
      break;
    }
    if (current == seen.back()) {
      out = finish(std::move(out), StopReason::FixedPoint, FailureKind::None);
      break;
    }
    if (options.cycle_detection && form_seen(seen, current)) {
      out = finish(std::move(out), StopReason::CycleDetected, FailureKind::ResourceLimit);
      break;
    }
    seen.push_back(current);
    if (iteration >= options.max_iterations) {
      out = finish(std::move(out), StopReason::MaxIterations, FailureKind::ResourceLimit);
      break;
    }
  }
  out.expression = current;
  out.applied = std::move(applied);
  return out;
}

}  // namespace symmath
