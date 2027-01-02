// limit_detail.cpp — ver limit_detail.hpp. Aritmetica racional via internal/poly_canon
// (campos canon_rat_* e CanonPoly); nenhuma segunda verdade numerica vive aqui.
#include "internal/ast_args.hpp"
#include "internal/positivity.hpp"  // R3/SC-45: núcleo único de provably_fn_positive
#include "internal/special_values.hpp"  // [C-F04] special_value_rule: gamma(racional) exato (fold_exact não cobre Gamma)
#include "calculus/limit_detail.hpp"

#include <algorithm>

#include "calc_detail.hpp"          // affine_shape: leitura ÚNICA da forma a·x+b
#include "internal/trace.hpp"
#include "numeric/num_detail.hpp"   // tabela ÚNICA de pontos notáveis (compartilhada com calc_detail)
#include "solver/solve_detail.hpp"   // univariate_coeffs: expoente polinomial de grau >= 2
#include "symmath/algebra/rational.hpp"   // cancel():gcd real da camada algebraica
#include "symmath/calculus/differentiate.hpp"   // [CPL-10] coeficientes assintóticos via o próprio motor

namespace symmath {
namespace limit_detail {

namespace {

/**
 * @details Monta um valor de avaliação exata a partir de um racional.
 * @param value valor racional avaliado.
 * @return EvVal com status Value.
 */
EvVal ev_value(const Rational& value) { return EvVal{EvStatus::Value, value}; }
/**
 * @details Monta um valor de avaliação sem suporte, para ausência honesta de avaliação exata.
 * @return EvVal com status Unsupported.
 */
EvVal unsupported() { return EvVal{}; }

// Potência exata de base racional com expoente inteiro: implementação ÚNICA vive em
// numeric/num_detail::exact_power (sinal preservado por Integer::pow; sem flips locais —
// um flip extra aqui invertia bases negativas de expoente ímpar). Delegação direta.

/**
 * @details Indica se um valor de avaliação tem o status esperado.
 * @param value valor de avaliação.
 * @param status status esperado.
 * @return True somente quando o status coincide.
 */
bool status_is(const EvVal& value, EvStatus status) { return value.status == status; }

/**
 * @details Combina dois valores de avaliação, preservando Indeterminate sobre Unsupported quando um lado falha.
 * @param left primeiro valor.
 * @param right segundo valor.
 * @return Valor do lado que carregou a informação de falha mais forte.
 */
EvVal merge_status(const EvVal& left, const EvVal& right) {
  // Indeterminate vence Unsupported: "0 por zero" informa mais que "nao sei" generico.
  return left.status != EvStatus::Unsupported ? left : right;
}

/**
 * @details Tabela de valores EXATOS em pontos notaveis: delega ao PONTO ÚNICO do projeto (num_detail::fn_notable_value, consumido também por calc_detail::fold_exact); ausente => Unsupported (honestidade de dominio).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Rational> fn_exact_value(FnKind kind, const Rational& argument) {
  return num_detail::fn_notable_value(kind, argument);
}

/**
 * @details Avalia uma soma (is_mul=false) ou um produto (is_mul=true) em alvo racional exato,
 * acumulando as partes avaliáveis e propagando falha quando alguma parte não é valor exato.
 * @param args termos (soma) ou fatores (produto).
 * @param var variável.
 * @param target alvo racional.
 * @param is_mul true para produto (identidade 1, canon_rat_mul); false para soma (identidade 0, canon_rat_add).
 * @return Valor exato, ou status de falha com total/produto parcial quando incompleto.
 */
EvVal eval_nary(const std::vector<Expression>& args, const Expression& var, const Rational& target,
                bool is_mul) {
  Rational acc(is_mul ? 1 : 0);
  EvVal failure;
  bool complete = true;
  for (const Expression& arg : args) {
    const EvVal part = eval_at(arg, var, target);
    if (!status_is(part, EvStatus::Value)) { complete = false; failure = merge_status(failure, part); }
    else acc = is_mul ? canon_rat_mul(acc, part.value) : canon_rat_add(acc, part.value);
  }
  return complete ? ev_value(acc) : EvVal{failure.status, acc};
}

/**
 * @details Avalia uma potência em alvo racional exato para expoentes inteiros ou fracionários decidíveis, recusando expoente simbólico e 0^negativo como indeterminado.
 * @param expression nó Pow.
 * @param var variável.
 * @param target alvo racional.
 * @return Valor exato, Indeterminate para polo 0^(-k) ou Unsupported para forma indecidível.
 */
EvVal eval_pow(const Expression& expression, const Expression& var, const Rational& target) {
  if (ast_arg_count(expression) != 2) return unsupported();
  const EvVal base = eval_at(ast_arg_at(expression, 0), var, target);
  if (!status_is(base, EvStatus::Value)) return base;   // base desconhecida: propaga a ausencia
  const auto exponent = ast_arg_at(expression, 1).try_rational();
  // Expoente nao racional (parametrico/simbolico) e CASUS PARTIDO sobre a base avaliada:
  // 0^n depende do sinal de n (0, 1 ou +infinito). Herdar o valor da base publicaria palpite
  // (foi exatamente o bug de sonoridade CONV-40a L9/L18-p: x^x em 0+/bilateral saia 0).
  // Regra da casa: ausencia > palpite — aqui vira Unsupported (Unknown estruturado).
  if (!exponent) return unsupported();
  if (exponent->denominator() == Integer(1) && exponent->numerator().fits_long_long()) {
    const long long power = exponent->numerator().to_long_long();
    if (base.value.is_zero() && power < 0)
      return EvVal{EvStatus::Indeterminate, Rational(0)};   // sonda de polo: n/0
    const auto powered = num_detail::exact_power(base.value, power);
    if (powered) return ev_value(*powered);
    return unsupported();
  }
  // Expoente fracao: so 0^(+) e 1^qualquer tem valor racional garantido; resto = ausencia.
  if (base.value.is_zero() && !exponent->is_negative()) return ev_value(Rational(0));
  if (base.value.is_one()) return ev_value(Rational(1));
  return unsupported();
}

/**
 * @details Avalia uma função de um argumento em alvo racional exato por pontos notáveis exatos.
 * @param expression nó Fn de um argumento.
 * @param var variável.
 * @param target alvo racional.
 * @return Valor exato do ponto notável, ou Unsupported quando o argumento ou o valor exato falta.
 */
EvVal eval_fn(const Expression& expression, const Expression& var, const Rational& target) {
  if (ast_arg_count(expression) != 1 || !expression.node()->fn_payload_ref().identity.empty())
    return unsupported();
  const EvVal inner = eval_at(ast_arg_at(expression, 0), var, target);
  if (!status_is(inner, EvStatus::Value)) return inner;
  const auto exact = fn_exact_value(expression.fn_kind(), inner.value);
  return exact ? ev_value(*exact) : unsupported();
}

}  // namespace

/**
 * @details Avalia uma expressão em alvo racional exato por despacho estrutural sobre constantes, soma, produto, potência e funções de ponto notável.
 * @param expression expressão.
 * @param variable variável.
 * @param target alvo racional.
 * @return Valor exato ou status de ausência/indeterminado.
 */
EvVal eval_at(const Expression& expression, const Expression& variable, const Rational& target) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational:
          return ev_value(expression.rational_value());
        case NumericNodeType::Approximate:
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
          return expr_equal(expression, variable) ? ev_value(target) : unsupported();
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: return eval_nary(expression.args(), variable, target, false);
        case AlgebraicNodeType::Mul: return eval_nary(expression.args(), variable, target, true);
        case AlgebraicNodeType::Pow:
          return ast_arg_count(expression) == 2 ? eval_pow(expression, variable, target) : unsupported();
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(expression.type().subtype)) {
        case FunctionalNodeType::Fn: return eval_fn(expression, variable, target);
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
  return unsupported();   // default: formas fora da tabela (inclui novos nós)
}

namespace {

// --- Decomposicao racional em num/den (CanonPoly, unica variavel) ----------------------

using Parts = std::pair<CanonPoly, CanonPoly>;   // {numerador, denominador}

/**
 * @details Monta um polinômio canônico constante a partir de um racional.
 * @param value valor constante.
 * @return CanonPoly com único monômio vazio.
 */
CanonPoly poly_const(const Rational& value) {
  CanonPoly poly;
  poly[MonoKey{}] = value;
  return poly;
}

/**
 * @details Monta o polinômio canônico constante 1.
 * @return CanonPoly constante 1.
 */
CanonPoly poly_one() { return poly_const(Rational(1)); }

/**
 * @details Monta o polinômio canônico constante 0.
 * @return CanonPoly constante 0.
 */
CanonPoly poly_zero() { return poly_const(Rational(0)); }

/**
 * @details Indica se um polinômio canônico usa somente a variável dada, sem outros átomos.
 * @param poly polinômio canônico.
 * @param var_atom átomo da variável.
 * @return True somente quando cada monômio é vazio ou é potência da variável.
 */
bool single_variable(const CanonPoly& poly, AtomId var_atom) {
  for (const auto& [mono, coeff] : poly)
    // [POLÍTICA-STRINGS docs/politica_strings.md] comparação por ID internado — mesma ordem/semântica
    // léxica histórica (atom_key_less ≡ < das strings); sem materializar texto.
    if (mono.size() > 1 || (!mono.empty() && mono[0].first != var_atom)) return false;
  return true;
}

/**
 * @details Decompõe uma expressão atômica racional ou a própria variável em partes numerador/denominador canônicas.
 * @param expression expressão atômica.
 * @param var variável.
 * @param var_atom átomo da variável.
 * @param budget orçamento (não consumido aqui).
 * @return Partes {numerador, denominador}, ou nullopt para constantes e funções.
 */
std::optional<Parts> parts_of(const Expression& expression, const Expression& var,
                              AtomId var_atom, CanonBudget& budget) {
  if (expression.type() == identity_of(NumericNodeType::Rational))
    return Parts{poly_const(expression.rational_value()), poly_one()};
  if (expression.type() == identity_of(AtomicNodeType::Symbol) && expr_equal(expression, var)) {
    CanonPoly poly;
    poly[MonoKey{{var_atom, 1u}}] = Rational(1);   // [POLÍTICA-STRINGS] id transportado direto
    return Parts{poly, poly_one()};
  }
  (void)budget;
  return std::nullopt;   // Constant/Fn/outras formas: fora do dominio da analise racional
}

/**
 * @details Eleva um par numerador/denominador canônico a um expoente inteiro, invertendo os lados para expoente negativo e limitando a magnitude a 32.
 * @param base par {numerador, denominador}.
 * @param exponent expoente inteiro.
 * @param budget orçamento de canonização.
 * @return Par elevado, ou nullopt acima do teto ou com falha de multiplicação canônica.
 */
std::optional<Parts> pair_pow(const Parts& base, long long exponent, CanonBudget& budget) {
  const bool inverted = exponent < 0;
  const long long magnitude = inverted ? -exponent : exponent;
  if (magnitude > 32) return std::nullopt;
  Parts result{poly_one(), poly_one()};
  for (long long step = 0; step < magnitude; ++step) {
    auto numer = canon_poly_mul(result.first, base.first, budget);
    auto denom = canon_poly_mul(result.second, base.second, budget);
    if (!numer || !denom) return std::nullopt;
    result = Parts{*numer, *denom};
  }
  return inverted ? Parts{result.second, result.first} : result;
}

std::optional<Parts> parse_expr(const Expression& expression, const Expression& var,
                                AtomId var_atom, CanonBudget& budget);

/**
 * @details Soma de fracoes: n_a/d_a + n_b/d_b = (n_a d_b + n_b d_a)/(d_a d_b), tudo canonico.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Parts> parse_sum(const std::vector<Expression>& terms, const Expression& var,
                               AtomId var_atom, CanonBudget& budget) {
  Parts total{poly_zero(), poly_one()};
  for (const Expression& term : terms) {
    auto part = parse_expr(term, var, var_atom, budget);
    if (!part) return std::nullopt;
    auto left = canon_poly_mul(total.first, part->second, budget);
    auto right = canon_poly_mul(part->first, total.second, budget);
    auto denom = canon_poly_mul(total.second, part->second, budget);
    if (!left || !right || !denom) return std::nullopt;
    total = Parts{canon_poly_add(*left, *right), *denom};
  }
  return total;
}

/**
 * @details Decompõe um produto em partes canônicas multiplicando os pares de cada fator.
 * @param factors fatores do produto.
 * @param var variável.
 * @param var_atom átomo da variável.
 * @param budget orçamento de canonização.
 * @return Par produto, ou nullopt quando algum fator não decompõe.
 */
std::optional<Parts> parse_product(const std::vector<Expression>& factors, const Expression& var,
                                   AtomId var_atom, CanonBudget& budget) {
  Parts total{poly_one(), poly_one()};
  for (const Expression& factor : factors) {
    auto part = parse_expr(factor, var, var_atom, budget);
    if (!part) return std::nullopt;
    auto numer = canon_poly_mul(total.first, part->first, budget);
    auto denom = canon_poly_mul(total.second, part->second, budget);
    if (!numer || !denom) return std::nullopt;
    total = Parts{*numer, *denom};
  }
  return total;
}

/**
 * @details Decompõe uma potência de expoente inteiro em partes canônicas elevando o par da base.
 * @param expression nó Pow.
 * @param var variável.
 * @param var_atom átomo da variável.
 * @param budget orçamento de canonização.
 * @return Par elevado, ou nullopt para expoente fracionário ou base sem decomposição.
 */
std::optional<Parts> parse_power(const Expression& expression, const Expression& var,
                                 AtomId var_atom, CanonBudget& budget) {
  if (ast_arg_count(expression) != 2) return std::nullopt;
  const auto exponent = ast_arg_at(expression, 1).try_rational();
  if (!exponent || !exponent->is_integer()) return std::nullopt;   // fracionaria: fora
  const Integer power = exponent->numerator();
  if (!power.fits_long_long()) return std::nullopt;
  auto base = parse_expr(ast_arg_at(expression, 0), var, var_atom, budget);
  if (!base) return std::nullopt;
  return pair_pow(*base, power.to_long_long(), budget);
}

/**
 * @details Decompõe uma expressão em partes numerador/denominador canônicas despachando por soma, produto, potência ou átomo.
 * @param expression expressão.
 * @param var variável.
 * @param var_atom átomo da variável.
 * @param budget orçamento de canonização.
 * @return Partes canônicas, ou nullopt fora do domínio polinomial.
 */
std::optional<Parts> parse_expr(const Expression& expression, const Expression& var,
                                AtomId var_atom, CanonBudget& budget) {
  
    
  // Switch por família -> subtipo, cobrindo todos os itens de cada família;
  // demais formas: partes_of (default, como antes).
  switch (expression.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(expression.type().subtype)) {
        case AlgebraicNodeType::Add: return parse_sum(expression.args(), var, var_atom, budget);
        case AlgebraicNodeType::Mul: return parse_product(expression.args(), var, var_atom, budget);
        case AlgebraicNodeType::Pow:
          return ast_arg_count(expression) == 2 ? parse_power(expression, var, var_atom, budget)
                                               : std::nullopt;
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
  return parts_of(expression, var, var_atom, budget);  // default: átomos e demais formas
}

/**
 * @details Avalia um polinômio univariado canônico em um alvo racional exato por Horner de potências exatas.
 * @param poly polinômio canônico univariado.
 * @param target alvo racional.
 * @return Valor avaliado, ou nullopt quando uma potência exata falha.
 */
std::optional<Rational> up_eval(const CanonPoly& poly, const Rational& target) {
  Rational total(0);
  for (const auto& [mono, coeff] : poly) {
    const long long exponent = mono.empty() ? 0 : mono[0].second;
    const auto powered = num_detail::exact_power(target, exponent);
    if (!powered) return std::nullopt;
    total = canon_rat_add(total, canon_rat_mul(coeff, *powered));
  }
  return total;
}

/**
 * @details Determina o grau maior de um polinômio univariado canônico, ignorando coeficientes zero.
 * @param poly polinômio canônico.
 * @return Grau, ou -1 quando não há coeficiente não-nulo.
 */
int up_degree(const CanonPoly& poly) {
  int degree = -1;
  for (const auto& [mono, coeff] : poly)
    if (!coeff.is_zero())
      degree = std::max(degree, mono.empty() ? 0
                                               : static_cast<int>(mono[0].second));   // [ALLOC-R1] u32 na chave
  return degree;
}

/**
 * @details Lê o coeficiente do termo de grau dado de um polinômio canônico na variável indicada.
 * @param poly polinômio canônico.
 * @param var_atom átomo da variável.
 * @param degree grau procurado.
 * @return Coeficiente líder, ou 0 quando ausente.
 */
Rational leading_coefficient(const CanonPoly& poly, AtomId var_atom, int degree) {
  for (const auto& [mono, coeff] : poly) {
    const bool empty_mono = mono.empty();
    if (coeff.is_zero()) continue;
    if (empty_mono && degree == 0) return coeff;
    // [POLÍTICA-STRINGS] id internado comparado direto (mesma semântica da borda string histórica);
    // expoente u32 comparado em largo.
    if (mono.size() == 1 && mono[0].first == var_atom &&
        static_cast<long long>(mono[0].second) == degree) return coeff;
  }
  return Rational(0);
}

/**
 * @details Monta o fator linear canônico (variável − alvo), omitindo o termo constante quando o alvo é zero.
 * @param var_atom átomo da variável.
 * @param target raiz do fator.
 * @return CanonPoly do fator linear.
 */
CanonPoly linear_factor(AtomId var_atom, const Rational& target) {
  CanonPoly factor;
  factor[MonoKey{{var_atom, 1u}}] = Rational(1);   // [POLÍTICA-STRINGS] id transportado direto
  const Rational constant = canon_rat_neg(target);
  if (!constant.is_zero()) factor[MonoKey{}] = constant;   // sem termo de coeficiente nulo
  return factor;
}

/**
 * @details Divide um polinômio canônico por um fator exigindo resto exatamente zero.
 * @param numerator polinômio dividendo.
 * @param factor fator divisor.
 * @param budget orçamento de canonização.
 * @return Quociente canônico, ou nullopt quando a divisão não é exata.
 */
std::optional<CanonPoly> divides_exactly(const CanonPoly& numerator, const CanonPoly& factor,
                                         CanonBudget& budget) {
  auto division = canon_poly_div(numerator, factor, budget);
  if (!division || !canon_is_zero(division->second)) return std::nullopt;
  return division->first;
}

constexpr int kMaxCancellationRounds = 32;
constexpr int kMaxPoleMultiplicity = 64;

/**
 * @details Remove raizes comuns de num e den em t (cancelamento interno, exato).
 * @return Par {num, den} apos o cancelamento junto da flag de houve-cancelamento, ou nullopt quando o processo excede o teto ou esbarra em divisao nao exata — ausencia honesta.
 */
struct CancelledRoots {
  CanonPoly num;
  CanonPoly den;
  bool cancelled = false;
};

std::optional<CancelledRoots> cancel_common_roots(const CanonPoly& num, const CanonPoly& den,
                                                  const CanonPoly& factor, const Rational& target,
                                                  CanonBudget& budget) {
  CanonPoly current_num = num;
  CanonPoly current_den = den;
  bool cancelled = false;
  for (int round = 0; round < kMaxCancellationRounds; ++round) {
    const auto nv = up_eval(current_num, target);
    const auto dv = up_eval(current_den, target);
    if (!nv || !dv || !nv->is_zero() || !dv->is_zero())
      return CancelledRoots{current_num, current_den, cancelled};
    const auto next_num = divides_exactly(current_num, factor, budget);
    const auto next_den = divides_exactly(current_den, factor, budget);
    if (!next_num || !next_den) return std::nullopt;
    current_num = *next_num;
    current_den = *next_den;
    cancelled = true;
  }
  return std::nullopt;
}

/**
 * @details Devolve o infinito estendido correspondente ao sinal dado.
 * @param sign sinal do extremo.
 * @return +∞ para sinal positivo, −∞ para sinal negativo ou zero.
 */
Expression extreme_for(int sign) { return sign > 0 ? positive_infinity() : negative_infinity(); }

/**
 * @details Polo de multiplicidade m em t: remove todas as raizes (x-t) do denominador e devolve o resto com resto(t) != 0 junto de m; nullopt quando o teto de multiplicidade estoura.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::pair<CanonPoly, int>> strip_pole_roots(const CanonPoly& den,
                                                          const CanonPoly& factor,
                                                          const Rational& target,
                                                          CanonBudget& budget) {
  CanonPoly rest = den;
  int multiplicity = 0;
  for (int step = 0; step < kMaxPoleMultiplicity; ++step) {
    const auto value = up_eval(rest, target);
    if (!value) return std::nullopt;
    if (!value->is_zero()) return std::make_pair(rest, multiplicity);
    const auto next = divides_exactly(rest, factor, budget);
    if (!next) return std::nullopt;
    rest = *next;
    ++multiplicity;
  }
  return std::nullopt;
}

/**
 * @details O signo C do polo eh sign(num(t)/rest(t)); por cima (x-t>0) o sinal eh C, por baixo inverte quando m eh impar; two-sided de multiplicidade par fecha em ±∞ e de multiplicidade ímpar em complex_infinity() [C-F01].
 * @return PointResult produzido pela operação.
 */
PointResult lateral_sign(int sign, int multiplicity, DirectionKind direction) {
  PointResult result;
  const bool flip_below = multiplicity % 2 != 0;
  switch (direction) {
    case DirectionKind::FromAbove:
      result.status = LimitStatus::Exists;
      result.value = extreme_for(sign);
      return result;
    case DirectionKind::FromBelow:
      result.status = LimitStatus::Exists;
      result.value = extreme_for(flip_below ? -sign : sign);
      return result;

    case DirectionKind::TwoSided:
      if (multiplicity % 2 == 0) {
        result.status = LimitStatus::Exists;
        result.value = extreme_for(sign);
      } else {
        // [C-F01] Polo ímpar two-sided: laterais divergem para ±∞ opostos —
        // o limite bilateral é o infinito complexo (zoo), não DoesNotExist.
        result.status = LimitStatus::Exists;
        result.value = complex_infinity();
      }
      return result;

    case DirectionKind::Complex:
    case DirectionKind::Angle:
    default:
      // Complex/Angle são interceptados em apply_point (Unknown honesto);
      // defensivo aqui: sem algoritmo lateral para eles.
      if (multiplicity % 2 == 0) {
        result.status = LimitStatus::Exists;
        result.value = extreme_for(sign);
      } else {
        result.status = LimitStatus::DoesNotExist;
      }
      return result;
  }
}

/**
 * @details Rota racional de um alvo finito: cancelamento de raizes comuns; depois polo puro.
 * @return PointResult produzido pela operação.
 */
PointResult pole_route(const CanonPoly& numerator, const CanonPoly& denominator,
                       AtomId var_atom, const Rational& target, DirectionKind direction,
                       CanonBudget& budget) {
  PointResult result;
  const CanonPoly factor = linear_factor(var_atom, target);
  const auto cancelled = cancel_common_roots(numerator, denominator, factor, target, budget);
  if (!cancelled) return result;
  const CanonPoly& num = cancelled->num;
  const CanonPoly& den = cancelled->den;
  const auto nv = up_eval(num, target);
  const auto dv = up_eval(den, target);
  if (!nv || !dv) return result;
  const auto value = dv->is_zero() ? std::nullopt : canon_rat_div(*nv, *dv);
  if (value) {
    result.status = LimitStatus::Exists;
    result.value = canon_rat_expr(*value);
    result.used_cancellation = cancelled->cancelled;
    return result;
  }
  if (nv->is_zero()) {
    result.status = LimitStatus::Exists;
    result.value = number(0);
    result.used_cancellation = cancelled->cancelled;
    return result;
  }
  const auto rest = strip_pole_roots(den, factor, target, budget);
  if (!rest) return result;
  const int multiplicity = rest->second;
  const auto rv = up_eval(rest->first, target);
  if (!rv || rv->is_zero()) return result;
  TRACE_STEP("limit/pole_parity", internal::trace_expression(target), Expression(),
             std::string("polo de multiplicidade ") + std::to_string(multiplicity) +
                 ": lateral fecha sempre; dois lados so quando par (impar => DoesNotExist)");
  return lateral_sign(nv->sign() * rv->sign(), multiplicity, direction);
}

// Detector SINTATICO de oscilacao: sin/cos cujo argumento contem a variavel E um fator de
// expoente negativo (nao limitado no alvo). Estreito de proposito: so afirma Bounded quando
// a expressao INTEIRA eh esse sin/cos; qualquer outra forma segue para Unknown.
// contains_var: versão única mentions() em internal/ast_args.hpp (folha por expr_equal).

/**
 * @details Indica se uma expressão contém uma potência de expoente negativo sobre base que menciona a variável, sinal de argumento não limitado.
 * @param expression expressão examinada.
 * @param var variável.
 * @return True somente quando há fator de expoente negativo com base dependente da variável.
 */
bool has_unbounded_pow_factor(const Expression& expression, const Expression& var) {
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2) {
    const auto exponent = ast_arg_at(expression, 1).try_rational();
    if (exponent && exponent->is_negative() && mentions(ast_arg_at(expression, 0), var))
      return true;
  }
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression kid = ast_arg_at(expression, ast_arg_i);
    if (has_unbounded_pow_factor(kid, var)) return true;
  }
  return false;
}

// --- Esmagamento por fator principal [CPL-08]: sin(monomio-linear) por monomio ------------
// Estrutura, nao lookup: classe anti-SOLV-003 da casa — PROIBIDO tabela de formas famosas
// ("sin(x)/x => 1" hardcoded seria falha grave). A regra sai da estrutura do fator principal:
// atomo Sin cujo argumento colapsa em coeficientes livres-da-var X x^1, vezes um residuo que
// tambem colapsa (coeficientes X x^-1); publica o produto dos coeficientes.
// ARGUMENTO DE SONORIDADE (encadeamento aceito):
//   * |sin u| <= |u| e sin(u)/u -> 1 quando u -> 0;
//   * se o resto do quoiciente converge para L != 0 entao u != 0 eventualmente e o
//     faturamento sin(u)/w = (sin(u)/u)·(u/w) vale limite-L;
//   * quando L = 0, os zeros isolados de u dao sin(u)/w = 0, consistente com o limite.
// Para monomio linear NAO se maquina serie: fold_sum/N3/BigO (classe das integrais) nao sao
// necessarios aqui e reimplementa-los seria redundância (decisão registrada no relatório).
// LIMITE CONHECIDO DECLARADO do faturamento: denominadores com sinal negativo no quociente
// canônico (ex.: sin(x)/(-3x)@0, real -1/3) fogem do padrão faturado e seguem Ausentes —
// ausência honesta, não falha sonora; fronteira registrada para o próximo leitor.
// GATE DE VARIAVEL LIVRE (precedente DEC-11=A): toda ocorrencia da variavel do limite dentro
// de u e do resíduo deve ser a própria variável (simbolo puro ou potencia inteira dela);
// qualquer outro conteudo com a variavel derruba a regra para ausencia. Simbolos DISTINTOS
// entram apenas como paramêtros multiplicativeos livres-da-var (e' o mesmo papel de 'a').

/**
 * @details Indica se um nó é um átomo sin de um argumento, sem identidade de função customizada.
 * @param expression nó examinado.
 * @return True somente para FnKind::Sin com um argumento.
 */
bool is_fn_atom(const Expression& expression, FnKind kind) {
  return expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == kind &&
         ast_arg_count(expression) == 1 && expression.node()->fn_payload_ref().identity.empty();
}

struct FactorMono {
  std::vector<Expression> coeff;
  long long power = 0;
};

/**
 * @details Consome o fator como potencia inteira da propria variavel: devolve o DELTA de expoente; nullopt => candidato a coeficiente.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<long long> take_var_power(const Expression& factor, const Expression& var) {
  if (expr_equal(factor, var)) return 1;
  if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
    const auto exponent = ast_arg_at(factor, 1).try_rational();
    if (exponent && exponent->is_integer() && expr_equal(ast_arg_at(factor, 0), var) &&
        exponent->numerator().fits_long_long())
      return exponent->numerator().to_long_long();
  }
  return std::nullopt;
}

std::optional<FactorMono> collapse_factors(const std::vector<Expression>& factors,
                                           const Expression& var);

/**
 * @details Contribuição de UM fator ao monômio (achatando produto aninhado: sin(mul(3,x)) chega com o argumento Mul); nullopt => conteúdo com a variável fora do padrão monomial (gate de variável livre).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<FactorMono> absorb_mul_factor(const Expression& factor, const Expression& var) {
  if (factor.type() == identity_of(AlgebraicNodeType::Mul)) return collapse_factors(factor.args(), var);
  if (const auto delta = take_var_power(factor, var))
    return FactorMono{std::vector<Expression>{}, *delta};
  if (mentions(factor, var)) return std::nullopt;   // gate de variavel livre
  return FactorMono{std::vector<Expression>{factor}, 0};
}

/**
 * @details Colapsa fatores em um monômio de potências da variável mais coeficientes livres dela, recusando conteúdo com a variável fora do padrão monomial.
 * @param factors fatores a colapsar.
 * @param var variável.
 * @return Monômio colapsado, ou nullopt quando um fator menciona a variável sem ser potência dela.
 */
std::optional<FactorMono> collapse_factors(const std::vector<Expression>& factors,
                                           const Expression& var) {
  FactorMono mono;
  for (const Expression& factor : factors) {
    const auto part = absorb_mul_factor(factor, var);
    if (!part) return std::nullopt;
    mono.power += part->power;
    mono.coeff.insert(mono.coeff.end(), part->coeff.begin(), part->coeff.end());
  }
  return mono;
}

/**
 * @details Combina os coeficientes publicados: racionais dobrados EXATOS via canon_rat_mul (única verdade numérica do caminho),零 quando o produto é zero, símbolo/termo único devolvido direto e cadeia make_mul apenas quando há mais de um fator não-racional restante.
 * @return Expression produzido pela operação.
 */
Expression combine_coefficients(std::vector<Expression> coeffs) {
  Rational factor(1);
  std::vector<Expression> rest;
  for (Expression& coeff : coeffs) {
    const auto as_rat = coeff.try_rational();
    if (as_rat && as_rat->is_one()) continue;
    if (as_rat) { factor = canon_rat_mul(factor, *as_rat); continue; }
    rest.push_back(coeff);
  }
  if (factor.is_zero()) return number(0);
  if (rest.empty()) return factor.is_one() ? number(1) : canon_rat_expr(factor);
  if (rest.size() == 1 && factor.is_one()) return rest[0];
  std::vector<Expression> terms;
  if (!factor.is_one()) terms.push_back(canon_rat_expr(factor));
  terms.insert(terms.end(), rest.begin(), rest.end());
  return make_mul(terms);
}

/**
 * @details Zero estrutural no alvo: t=0 garante (u = coef*x); fora disso exige avaliacao exata 0 — sem esta guarda, sin(x)/x em x->2 publicaria 1 (insound; o real la e sen(2)/2).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool structural_zero(const Expression& inner, const Expression& var, const Rational& target) {
  if (target.is_zero()) return true;
  const EvVal evaluated = eval_at(inner, var, target);
  return status_is(evaluated, EvStatus::Value) && evaluated.value.is_zero();
}

/**
 * @details Localiza exatamente um átomo sin entre os fatores, separando os demais fatores em uma lista residual.
 * @param factors fatores examinados.
 * @param atom ponteiro para o átomo sin encontrado.
 * @param rest fatores restantes.
 * @return False quando há zero ou mais de um átomo sin.
 */
std::optional<std::pair<Expression, std::vector<Expression>>> find_single_sin(
    const std::vector<Expression>& factors) {
  Expression atom;
  std::vector<Expression> rest;
  bool saw_atom = false;
  for (const Expression& factor : factors) {
    if (!is_fn_atom(factor, FnKind::Sin)) { rest.push_back(factor); continue; }
    if (saw_atom) return std::nullopt;   // dois atomos Sen: fora da classe documentada
    saw_atom = true;
    atom = factor;
  }
  if (!saw_atom) return std::nullopt;
  return std::make_pair(atom, std::move(rest));
}

/**
 * @details Regra CPL-08: expr = sin(u)·R, u = coef·x^1, R colapsavel, expoente liquido zero e u(t)=0.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> squeeze_sin_mul_linear(const Expression& expression, const Expression& var,
                                             const Rational& target) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  const auto factors = expression.args();
  const auto split = find_single_sin(factors);
  if (!split) return std::nullopt;
  const Expression& atom = split->first;
  const std::vector<Expression>& rest = split->second;
  const auto inner = collapse_factors(atom.args(), var);
  const auto residue = collapse_factors(rest, var);
  if (!inner || !residue || inner->power != 1 || inner->power + residue->power != 0)
    return std::nullopt;
  if (ast_arg_count(atom) != 1 || !structural_zero(ast_arg_at(atom, 0), var, target))
    return std::nullopt;
  std::vector<Expression> coeffs = inner->coeff;
  coeffs.insert(coeffs.end(), residue->coeff.begin(), residue->coeff.end());
  return combine_coefficients(std::move(coeffs));
}

/**
 * @details ESTRUTURA, nao lookup (classe anti-SOLV-003): nada de "(e^{ax}-1)/x => a" hardcoded nem tabela de derivadas famosas como resposta.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note A regra sai do FATOR PRINCIPAL de Taylor do atomo Exp: e^u = 1 + u + O(u²) perto de u=0  (cota padrão |e^u - 1 - u| <= u²·e^{|u|}/2); escrevendo o quociente como s·(e^u − 1)/w com w = dv·x¹ (resíduo estritamente constante), numer/den = s·dv^{-1}·[(e^u − 1)/u]·[u/x] , onde (e^u − 1)/u → 1 é o QUOCIENTE DIFERENCIAL de exp em 0 (fato formal, não entrada de tabela) e u/x → cu pelo colapso monomial; produto de limites publica s·cu/dv.
 * PRE-CONDICOES explicitadas (R1 da campanha — falha qualquer uma ⇒ AUSÊNCIA honesta):
 * (i) diferenciabilidade no entorno do alvo: a forma reconhecida vive dentro da dobra
 * diferencável do motor (Add/Mul/Pow-int/Fn-Exp); gate contains_var à la DEC-11=A rejeita
 * |x|, piecewise e afins — só potências inteiras da variável entram como base;
 * (ii) zero ESTRUTURAL duplo cancelado: u(t)=0 (alvo zero ou avaliação exata zero) E o termo
 * constante s+S == 0 EXATO em Q (S = resíduos LIVRES-da-var avaliáveis exatamente) — sem
 * isso o numerador não zera e a regra não dispara (ex. e^x/x@0 fica Ausente);
 * (iii) denominador monômio-linear com coeficiente RACIONAL não-nulo; resíduo do numerador
 * apenas CONSTANTES literais (guarda de ordem: termo do mesmo grau que u, ex. +x em
 * e^{3x}−1+x, contaminaria o fator principal e fica fora da classe documentada).
 * Coerência degenerada (R3): a=0 literal publica 0 — o fator principal cu vale 0, exatamente o
 * que a fórmula geral dá; nenhum caso especial hardcoded existe para isso.
 * PRECEDÊNCIA vs CPL-08 (escolha consciente registrada): classes estruturalmente DISJUNTAS —
 * esta regra exige um átomo Exp no numerador; sen(x)/x continua disparando em squeeze_sin_mul_linear
 * (hook anterior, golden CPL-08 intacto). Nenhum golden do CPL-08 regrediu (suíte verde).
 */
struct ExpTerm {
  Rational scale{1};                    // multiplicador RACIONAL externo do átomo (3 de 3·e^{3x})
  std::vector<Expression> inner_args;   // argumentos do átomo Exp(u)
};

/**
 * @details Termo = fatores RACIONAIS × UM átomo Exp; qualquer outra forma (coeficiente-paramétrico externo, segundo átomo, Fn misto) cai fora da classe documentada.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<ExpTerm> as_exp_mul_term(const Expression& term) {
  const std::vector<Expression> factors = flatten_mul(term);
  ExpTerm extracted;
  bool atom_seen = false;
  for (const Expression& factor : factors) {
    if (is_fn_atom(factor, FnKind::Exp)) {
      if (atom_seen) return std::nullopt;
      extracted.inner_args = factor.args();
      atom_seen = true;
      continue;
    }
    const auto rational = factor.try_rational();
    if (!rational) return std::nullopt;
    extracted.scale = canon_rat_mul(extracted.scale, *rational);
  }
  return atom_seen ? std::optional<ExpTerm>{extracted} : std::nullopt;
}

// Um único fator recíproco Pow(den,-1) separa o quociente; dois polos ficam fora da classe.
struct QuotientShape {
  std::vector<Expression> rest;
  Expression denominator;
};

/**
 * @details Separa um produto em numerador restante e um único fator recíproco Pow(denominador, −1), recusando dois polos.
 * @param expression produto a separar.
 * @return Forma com resto e denominador, ou nullopt quando não há exatamente um recíproco.
 */
std::optional<QuotientShape> split_reciprocal_factor(const Expression& expression) {
  if (expression.type() != identity_of(AlgebraicNodeType::Mul)) return std::nullopt;
  QuotientShape shape;
  bool denominator_seen = false;
  for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
    const Expression factor = ast_arg_at(expression, ast_arg_i);
    const auto power =
        factor.type() == identity_of(AlgebraicNodeType::Pow) ? ast_arg_at(factor, 1).try_rational() : std::nullopt;
    if (power && *power == Rational{-1}) {
      if (denominator_seen) return std::nullopt;   // dois polos: fora da classe documentada
      denominator_seen = true;
      shape.denominator = ast_arg_at(factor, 0);
      continue;
    }
    shape.rest.push_back(factor);
  }
  if (!denominator_seen) return std::nullopt;
  return std::optional<QuotientShape>{shape};
}

/**
 * @details Coeficientes do monômio colapsado como escala RACIONAL única (guarda da pre-condição (ii)/(iii)).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Rational> rational_scale_of(const FactorMono& mono) {
  Rational scale{1};
  for (const Expression& coeff : mono.coeff) {
    const auto rational = coeff.try_rational();
    if (!rational) return std::nullopt;
    scale = canon_rat_mul(scale, *rational);
  }
  return scale;
}

/**
 * @details Regra CPL-09: numer/den com numer = s·Exp(u) + S (S constante literal exata, s+S == 0), u = cu·x¹ colapsável, den = dv·x¹ com dv racional ≠ 0 ⇒ publica s·cu/dv (fator principal de Exp).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> squeeze_exp_principal(const Expression& expression, const Expression& var,
                                               const Rational& target) {
  const auto quotient = split_reciprocal_factor(expression);
  if (!quotient) return std::nullopt;
  // Um único fator numérateur já vem com a forma própria (embrulhá-lo em Mul reenrolaria o Add
  // e o gate contains_var veria x DENTRO de mul(add(...)) — envolver só com >= 2 fatores).
  const Expression numer = quotient->rest.size() == 1 ? quotient->rest[0]
                            : quotient->rest.empty()
                                ? number(1)
                                : make_mul(quotient->rest);
  const auto denominator = collapse_factors({quotient->denominator}, var);
  if (!denominator || denominator->power != 1) return std::nullopt;
  const auto den_scale = rational_scale_of(*denominator);
  if (!den_scale || den_scale->is_zero()) return std::nullopt;
  std::vector<Expression> terms;
  if (numer.type() == identity_of(AlgebraicNodeType::Add)) canon_flatten(numer, identity_of(AlgebraicNodeType::Add), terms);
  else terms.push_back(numer);
  std::optional<ExpTerm> exp_term;
  Rational offset{0};
  for (const Expression& term : terms) {
    if (const auto extracted = as_exp_mul_term(term)) {
      if (exp_term) return std::nullopt;   // dois átomos Exp: fora da classe documentada
      exp_term = extracted;
      continue;
    }
    if (mentions(term, var)) return std::nullopt;   // guarda de ordem: termo vivo cai fora
    const EvVal constant = eval_at(term, var, target);  // resíduo livre-da-var avaliado EXATO
    if (!status_is(constant, EvStatus::Value)) return std::nullopt;
    offset = canon_rat_add(offset, constant.value);
  }
  if (!exp_term) return std::nullopt;
  const Expression inner_expr = exp_term->inner_args.size() == 1
                                    ? exp_term->inner_args[0]
                                    : make_mul(exp_term->inner_args);
  const auto inner = collapse_factors(exp_term->inner_args, var);
  if (!inner || inner->power != 1) return std::nullopt;
  if (!structural_zero(inner_expr, var, target)) return std::nullopt;
  if (!canon_rat_add(exp_term->scale, offset).is_zero()) return std::nullopt;   // e^u não começa cancelado
  const auto scale = canon_rat_div(exp_term->scale, *den_scale);
  if (!scale) return std::nullopt;
  std::vector<Expression> coeffs{canon_rat_expr(*scale)};
  coeffs.insert(coeffs.end(), inner->coeff.begin(), inner->coeff.end());
  return combine_coefficients(std::move(coeffs));
}

// --- ∞−∞ ordem-2 por coeficientes diferenciais [CPL-10] — família Ex3.1.4-f --------------
// Classe [DEC-36-B: generalizada de DOIS para N>=2 — ver a regra difference_of_add_reciprocals]:
// soma de recíprocos escalados s_i/D_i (sinais já embutidos nos escalares) cujos DENOMINADORES
// compartilham um zero SIMPLES exato no alvo — todos os termos divergem e o cancelamento do
// dominante é isolado por expansão aditiva multi-singular até o termo constante.
// ESTRUTURA, nao lookup (classe anti-SOLV-003): nada de "1/ln x − 1/(x−1) => 1/2" nem tabela
// de formas famosas hardcoded. Os coeficientes assintóticos SAEM das derivadas do PRÓPRIO motor
// (differentiate público duas vezes, avaliadas EXATAMENTE no alvo por eval_at — sem segunda
// verdade derivativa, mesma filosofia do oráculo de integração).
// ARGUMENTO DE SONORIDADE (encadeamento aceito):
//   * D_i(h) = a_i·h + (c_i/2)·h² + O(h³) perto de t, com a_i = D_i'(t) ≠ 0 (zero simples
//     EXATO em Q ⇒ D_i não volta a zero em vizinhança perfurada: o quociente está definido);
//   * numerador comum M = s1·D2 + s2·D1 satisfaz M(t) = 0 (ambos os denominadores zeram) e
//     M'(t) = s1·a2 + s2·a1 == 0 — GUARD exato em Q análogo ao s+S==0 do CPL-09: sem ele o
//     termo se comporta como C/h e vale AUSÊNCIA honesta (divergência/lateralidade);
//   * com o guard, M = (M''(t)/2)·h² + O(h³) e D1·D2 = a1·a2·h² + O(h³), logo o quociente
//     converge para (M''(t)/2)/(a1·a2): cociente dos coeficientes líderes de Taylor, aritmética
//     racional exata em todo o caminho (canon_rat_*, zero ponto-flutuante);
//   * a paridade par h²/h² torna o valor publicado INDEPENDENTE da lateral (vale para
//     TwoSided/FromAbove/FromBelow igualmente);
//   * fronteiras da classe (ausências honestas documentadas): resíduo não-racional em algum
//     termo (ex. sen x/x³ — ordem 3, fora da dobra), zero de ordem ≠ 1 ou potência recíproca
//     ≠ −1, SOMENTE um somando na soma, qualquer somando regular/não-divergente (classe ∞−∞
//     PURA; mistas ficam candidatas GAP-G), avaliação inexata no alvo, diferenciabilidade falhando
//     (Expressão nula).
// PRECEDÊNCIA vs CPL-08/CPL-09 (escolha consciente registrada — classes estruturalmente
// DISJUNTAS pelo tipo do nó-raiz): CPL-08 reconhece Mul com átomo Sin + monômio-linear; CPL-09
// reconhece Mul com átomo Exp sobre denominador recíproco linear; CPL-10 reconhece ADD de dois
// recíprocos escalados. O gancho em finite_limit preserva as duas regras anteriores primeiro;
// sobposição é IMPOSSÍVEL pela disjunção de tipos (Mul × Add), mas a ordem fica documentada.
// Consequências registradas NO CÓDIGO (não só no relatório):
//   * sen x/x³ − sen x/x² permanece AUSENTE: resíduos racionais por termo quebram a classe
//     (assim como o próprio CPL-09 não cobre sen(x²)/x — fator principal quadrático);
//   * 2/(x−1) − 1/(x−1)@1+ cai na rota DE CANCELAMENTO DE RAÍZES COMUNS (+∞ hoje) justamente
//     porque o guard M'(t) = s1·a2 + s2·a1 = 3 ≠ 0 recusa publicar aqui — a rota racional
//     pré-existente responde, sem preempção nem regressão.
struct ReciprocalData {
  Rational scale;      // s_i: multiplicador RACIONAL externo, não-nulo
  Rational slope;      // a_i = D_i'(t), NÃO-nulo (zero simples exato)
  Rational curvature;  // c_i = D_i''(t), pode ser zero
};

/**
 * @details Termo = fatores racionais × UM Pow(D,−1); dois polos ou resíduo vivo caem fora da classe.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<std::pair<Rational, Expression>> split_scaled_pole(const Expression& term) {
  const std::vector<Expression> factors = flatten_mul(term);
  Rational scale{1};
  std::optional<Expression> denominator;
  for (const Expression& factor : factors) {
    const auto power =
        factor.type() == identity_of(AlgebraicNodeType::Pow) ? ast_arg_at(factor, 1).try_rational() : std::nullopt;
    if (power && *power == Rational{-1}) {
      if (denominator) return std::nullopt;   // dois polos: fora da classe documentada
      denominator = ast_arg_at(factor, 0);
      continue;
    }
    const auto rational = factor.try_rational();
    if (!rational) return std::nullopt;       // resíduo vivo (não-racional): fora da classe
    scale = canon_rat_mul(scale, *rational);
  }
  if (!denominator || scale.is_zero()) return std::nullopt;
  return std::make_pair(scale, *denominator);
}

/**
 * @details Dados exatos de um recíproco: zero estrutural em t, inclinação a_i ≠ 0 e curvatura c_i — tudo via eval_at/differentiate do motor (Q exato; qualquer inexatidão ⇒ ausência).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<ReciprocalData> reciprocal_term(const Expression& term, const Expression& var,
                                              const Rational& target) {
  const auto split = split_scaled_pole(term);
  if (!split) return std::nullopt;
  const EvVal zero = eval_at(split->second, var, target);
  if (!status_is(zero, EvStatus::Value) || !zero.value.is_zero()) return std::nullopt;
  const Expression slope_expr = differentiate(split->second, var);
  if (slope_expr.is_null()) return std::nullopt;
  const EvVal slope = eval_at(slope_expr, var, target);
  if (!status_is(slope, EvStatus::Value) || slope.value.is_zero()) return std::nullopt;
  const Expression curve_expr = differentiate(slope_expr, var);
  if (curve_expr.is_null()) return std::nullopt;
  const EvVal curvature = eval_at(curve_expr, var, target);
  if (!status_is(curvature, EvStatus::Value)) return std::nullopt;
  return ReciprocalData{split->first, slope.value, curvature.value};
}

/**
 * @details Regra CPL-10 [DEC-36 FATIA-B — GENERALIZADA para expansão aditiva multi-singular]: soma de N>=2 recíprocos escalados s_i/D_i, CADA UM com zero SIMPLES exato no alvo (D_i(t)=0, a_i=D_i'(t)≠0 em Q, curvatura c_i=D_i''(t) avaliada exatamente).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Guarda geral: Σ s_i/a_i == 0 EXATO cancela o dominante h⁻¹; o constante restante é
 * Σ −s_i·c_i/(2·a_i²) e é ISSO que se publica (aritmética canon_rat_* integral, Q exato).
 * SUBSUME O ORIGINAL (não duplica): para N=2, Σ s_i/a_i = (s₁a₂+s₂a₁)/(a₁a₂) — guard
 * EQUIVALENTE ao M'(t)=s₁a₂+s₂a₁==0 antigo (a_i≠0 permite cruzar por a₁a₂); e sob o guard,
 * −s₁c₁/(2a₁²) − s₂c₂/(2a₂²) = (s₁c₂+s₂c₁)/(2a₁a₂) (substituindo s₂=−s₁a₂/a₁ e somando:
 * diferença ×2a₁²a₂² = −s₁a₂(c₁a₂+a₁c₂) + s₁a₂(c₂a₁+a₂c₁) = 0). Logo nenhum valor publicado
 * muda — oráculo vinculante "pins verdes byte-a-byte" satisfazido POR CONSTRUÇÃO.
 * SONORIDADE COM POLOS COINCIDENTES (classe de risco mapeada pela arbitragem): sen/tan/etc.
 * podem compartilhar TODOS os zeros no alvo; a técnica permanece SOM porque expande cada
 * 1/D_i INDEPENDENTEMENTE a partir das próprias derivadas do motor — frações nunca são fundidas,
 * então não existe intersecção de polos a resolver. A fronteira fail-closed declarada é outra:
 * qualquer somando fora da dobra (termo REGULAR que não diverge, potência ≠ −1, zero de ordem
 * ≠ 1, resíduo não-racional, avaliação inexata em Q) derruba o TODO para AUSÊNCIA nomeada —
 * jamis publicação parcial (mesma disciplina RefusedDivergent da DEC-36 fatia-A1; mantém o pin
 * CPL10-C5 verde e registra classes mistas como candidatas GAP-G com esperados medidos).
 * Paridade lateral preservada: todos os coeficientes vêm de Taylor PAR em t (derivadas avaliadas
 * no ponto), logo o valor é independente da direção — mesmo argumento do original.
 */
std::optional<Expression> difference_of_add_reciprocals(const Expression& expression,
                                                    const Expression& var, const Rational& target) {
  if (expression.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  std::vector<Expression> terms;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() < 2) return std::nullopt;                 // >=2 somandos: classe multi-singular
  std::vector<ReciprocalData> parts;
  for (const Expression& term : terms) {
    const auto data = reciprocal_term(term, var, target);
    if (!data) return std::nullopt;              // somando fora da dobra: AUSÊNCIA do todo (C5)
    parts.push_back(*data);
  }
  Rational guard{0};                             // Σ s_i/a_i == 0 cancela o dominante h⁻¹
  Rational total{0};                            // constante publicada: Σ −s_i·c_i/(2·a_i²)
  for (const ReciprocalData& part : parts) {
    const auto share = canon_rat_div(part.scale, part.slope);
    if (!share) return std::nullopt;             // inalcançável (inclinação ≠ 0): guarda honesta
    guard = canon_rat_add(guard, *share);
    const auto piece =
        canon_rat_div(canon_rat_mul(part.scale, part.curvature),
                      canon_rat_mul(Rational(2), canon_rat_mul(part.slope, part.slope)));
    if (!piece) return std::nullopt;             // inalcançável (denominador 2·a_i² ≠ 0)
    total = canon_rat_add(total, canon_rat_mul(*piece, Rational(-1)));
  }
  if (!guard.is_zero()) return std::nullopt;     // dominante não cancelado: C/h ⇒ ausência
  return canon_rat_expr(total);
}

// --- [GLD-01] Técnica GERAL série+termo-líder: cociente dos líderes de Taylor ----------------
// Uma regra única que SUBSUME CPL-08/CPL-09 como casos particulares e fecha a vizinhança que
// eles mascaravam (SHC-LIM-01/02, §3 #4 do shortcut_masking_report): perto do alvo t, com
// h = x − t, escreve N = a·hⁿ + O(hⁿ⁺¹) e D = b·hᵐ + O(hᵐ⁺¹) com a,b ≠ 0 EXATOS em Q e
// publica  lim N/D = a/b (n=m) · 0 (n>m) · AUSÊNCIA honesta (n<m: divergente ±∞ lateral).
// COEFICIENTES SAEM DO ORÁCULO DO PRÓPRIO MOTOR — itera differentiate() PÚBLICO e avalia cada
// derivada EXATAMENTE no alvo (eval_at); é o MESMO contrato de derivative_terms() de
// src/calculus/series.cpp (c_k = f⁽ᵏ⁾(t)/k!), nenhuma tabela de formas famosas ou derivada
// hardcoded existe aqui. Fatoriais CANCELAM quando as ordens coincidem, logo o quociente BRUTO
// das derivadas basta; aritmética integralmente em canon_rat_* (Q exato, zero ponto-flutuante).
// INDEPENDÊNCIA DE DIREÇÃO: a paridade de hⁿ/hᵐ só afeta sinal/módulo; a/b e 0 valem para
// TwoSided e laterais igualmente (mesmo argumento de sonoridade do CPL-10).
// FAST-PATHS PERMANENTES ACIMA DESTA REGRA (decisão registrada): CPL-08/CPL-09 colapsam
// coeficientes SIMBÓLICOS Estruturalmente (sin(a·x)/x → a), classe onde eval_at não reduz a Q
// e por isso GLD-01 cai em ausência honesta — os dois ganchos sobrevivem como caminho rápido
// estrutural sobre a rota geral coberta por testes; nada publicável divergente entre eles
// (ambos computam o MESMO limite verdadeiro; podem só diferir em presença/forma).
// FRONTEIRAS (ausências honestas): parâmetro não atribuível em Q ('a' simbólico), forma não
// diferenciável pelo catálogo do motor, chatidão além de kMaxSeriesOrder, qualquer coeficiente
// inexato/no-racional no caminho.
constexpr long long kMaxSeriesOrder = 8;   // teto local: séries são consultas pequenas

struct LeadingTerm {
  long long order;    // n = primeira derivada não-nula avaliada exatamente no alvo
  Rational lead;      // a = f⁽ⁿ⁾(t), NÃO-nulo por construção
};

/**
 * @details Encontra o primeiro termo líder não-nulo de uma expressão em torno do alvo, diferenciando até o teto local.
 * @param expression expressão.
 * @param var variável.
 * @param target alvo.
 * @return Ordem e valor da primeira derivada não-nula exata, ou nullopt quando não é demonstrado.
 */
std::optional<LeadingTerm> leading_term(const Expression& expression, const Expression& var,
                                        const Rational& target) {
  Expression derived = expression;
  for (long long order = 0; order <= kMaxSeriesOrder; ++order) {
    const EvVal value = eval_at(derived, var, target);
    if (!status_is(value, EvStatus::Value)) return std::nullopt;   // inexatidão: ausência total
    if (!value.value.is_zero()) return LeadingTerm{order, value.value};
    const Expression next = differentiate(derived, var);
    if (next.is_null()) return std::nullopt;                       // forma não diferenciável
    derived = next;
  }
  return std::nullopt;   // chata até o teto: termo líder não demonstrado
}

/**
 * @details Reconstrói o numerador a partir dos fatores restantes (mesma política de embrulho do CPL-09: fator único NÃO é reenrolado em Mul — o gate.contains_var de outra camada veria x aninhado).
 * @return Expression produzido pela operação.
 */
Expression rebuild_numerator(const std::vector<Expression>& rest) {
  if (rest.empty()) return number(1);
  return rest.size() == 1 ? rest[0] : make_mul(rest);
}

/**
 * @details Regra GLD-01: numerador por UM denominador recíproco simples; ordem de anulação igual ⇒ razão dos líderes; numerador vence ⇒ 0; denominador vence ⇒ divergente ⇒ AUSÊNCIA (nunca palpite ±∞).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<Expression> leading_quotient_limit(const Expression& expression, const Expression& var,
                                                const Rational& target) {
  const auto quotient = split_reciprocal_factor(expression);
  if (!quotient) return std::nullopt;
  const auto numerator = leading_term(rebuild_numerator(quotient->rest), var, target);
  const auto denominator = leading_term(quotient->denominator, var, target);
  if (!numerator || !denominator) return std::nullopt;
  if (numerator->order < denominator->order) return std::nullopt;   // C/hᵏ: divergente, ausência
  if (numerator->order > denominator->order) return number(0);      // numerador anula o pólo
  const auto value = canon_rat_div(numerator->lead, denominator->lead);
  return value ? std::optional<Expression>{canon_rat_expr(*value)} : std::nullopt;
}

}  // namespace

std::optional<RatParts> split_rat(const Expression& expression, const Expression& variable,
                                  CanonBudget& budget) {
  const auto key = canon_atom_key(variable, budget);
  if (!key) return std::nullopt;
  // [POLÍTICA-STRINGS] conversão texto→ID UMA única vez na borda deste subsistema; daqui em diante
  // o AtomId é transportado (chaves canônicas já são AtomId no MonoKey desde R1).
  const AtomId var_atom = atom_intern(*key);
  auto parts = parse_expr(expression, variable, var_atom, budget);
  if (!parts) return std::nullopt;
  if (!single_variable(parts->first, var_atom) || !single_variable(parts->second, var_atom))
    return std::nullopt;
  return RatParts{parts->first, parts->second};
}

namespace {

/**
 * @details Mencao LIVRE de var, sem descer em RootOf (o polinomio interno tem variavel dummy ligada: RootOf{x^2-2, 1} e um VALOR, nao uma ocorrencia livre de x).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool mentions_rootof_free(const Expression& expr, const Expression& var) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(AlgebraicNodeType::RootOf)) return false;
  if (expr_equal(expr, var)) return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (mentions_rootof_free(ast_arg_at(expr, i), var)) return true;
  return false;
}

/**
 * @details Indica se um nó é relacional ou lógico (igualdade, desigualdade, comparações, E/OU/NÃO).
 * @param expr expressão examinada.
 * @return True somente para nós Logic::Relation / Logic::LogicalOp.
 */
bool is_relational_kind(const Expression& expr) {
  return relation_kind_of(expr).has_value() || logic_op_of(expr).has_value();
}

/**
 * @details Provaveis SEM prova de zero: racional nao-nulo, constante pi/e/I, potencia racional de base provavelmente nao-nula, produto de fatores provavelmente nao-nulos, exp(u).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool provably_nonzero(const Expression& expr) {
  if (expr.is_null()) return false;
  if (const auto rat = expr.try_rational()) return !rat->is_zero();
  if (expr.type() == identity_of(AtomicNodeType::Constant))
    return is_constant_named(expr, "pi") || is_constant_named(expr, "e") ||
           is_constant_named(expr, "I");
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exp = ast_arg_at(expr, 1).try_rational();
    return exp.has_value() && provably_nonzero(ast_arg_at(expr, 0));
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    if (ast_arg_count(expr) == 0) return false;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
      if (!provably_nonzero(ast_arg_at(expr, i))) return false;
    return true;
  }
  return expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Exp && ast_arg_count(expr) == 1;
}

/**
 * @details Provaveis positivos: núcleo único `internal/positivity.hpp` (R3/SC-45) MAIS `exp(u)` — extensão deste canal de auditoria de domínio apenas (Log/Pow em limites); a impressão não a adota (decisão de apresentação, ver positivity.hpp).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Qualquer forma fora disso é incerta.
 */
bool provably_fn_positive(const Expression& expr) {
  if (provably_positive_core(expr)) return true;
  return expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Exp && ast_arg_count(expr) == 1;
}

/**
 * @details Sem risco de dominio: Pow de expoente racional NEGATIVO so sobre base provavelmente nao-nula; Log so sobre argumento provavelmente positivo; arcsin/arccos e relacoes nunca (alvo nao-racional nao prova o intervalo [-1,1]).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool domain_hazard_free(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(AlgebraicNodeType::RootOf)) return true;   // valor atomico: polinomio interno e ligado
  if (is_relational_kind(expr)) return false;   // Logic::Relation / Logic::LogicalOp
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto exp = ast_arg_at(expr, 1).try_rational()) {
      if (exp->is_negative() && !provably_nonzero(ast_arg_at(expr, 0))) return false;
      // 0^0 é indeterminado (DEC-09/DEC-13): nunca publicável como valor de limite
      // (lim(x^x, x, 0) chegava aqui via substituição e publicava <exists> 0^0).
      if (exp->is_zero())
        if (const auto base = ast_arg_at(expr, 0).try_rational())
          if (base->is_zero()) return false;
    }
  }
  // Beta(a, b) tem polos quando QUALQUER argumento e inteiro nao-positivo
  // (Beta = Gamma(a)Gamma(b)/Gamma(a+b)): verificar ambos, nao so o bloco de 1 argumento.
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && expr.fn_kind() == FnKind::Beta &&
      ast_arg_count(expr) == 2) {
    for (std::size_t i = 0; i < 2; ++i) {
      if (const auto arg = ast_arg_at(expr, i).try_rational())
        if (arg->is_integer() && (arg->is_negative() || arg->is_zero())) return false;
    }
  }
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1) {
    if (expr.fn_kind() == FnKind::Log && !provably_fn_positive(ast_arg_at(expr, 0))) return false;
    if (expr.fn_kind() == FnKind::ArcSin || expr.fn_kind() == FnKind::ArcCos) return false;
    // ArcCosh: análogo de arcsin/arccos — só publica com argumento racional ≥ 1 provado
    // (arccosh(q<1) é complexo; antes caía no return true final sem checagem).
    if (expr.fn_kind() == FnKind::ArcCosh) {
      const auto arg = ast_arg_at(expr, 0).try_rational();
      if (!arg || *arg < Rational{1}) return false;
    }
    // Polos/singularidades decidíveis por literal racional (mesmo padrão do Pow/Log acima).
    const auto lit = ast_arg_at(expr, 0).try_rational();
    if (lit) {
      if ((expr.fn_kind() == FnKind::Gamma || expr.fn_kind() == FnKind::PolyGamma) &&
          lit->is_integer() && (lit->is_negative() || lit->is_zero())) return false;
      if (expr.fn_kind() == FnKind::Zeta && *lit == Rational{1}) return false;
      if ((expr.fn_kind() == FnKind::Ci || expr.fn_kind() == FnKind::BesselY) &&
          lit->is_zero()) return false;   // Ei(0) = -γ é finito: não bloquear
    }
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (!domain_hazard_free(ast_arg_at(expr, i))) return false;
  return true;
}

/**
 * @details Valor publicavel apos substituicao: numero/valor (nunca List/Sum/Piecewise/...), livre da variavel e sem risco de dominio.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool publishable_value(const Expression& value, const Expression& variable) {
  if (value.is_null() || mentions_rootof_free(value, variable)) return false;
  
    
  if (is_any_of(value.type(), NumericNodeType::Rational, AlgebraicNodeType::Add,
                AlgebraicNodeType::Mul, AlgebraicNodeType::Pow, AtomicNodeType::Constant,
                AtomicNodeType::Symbol, NumericNodeType::Complex, NumericNodeType::Extended,
                AlgebraicNodeType::RootOf, FunctionalNodeType::Fn)) {
    return domain_hazard_free(value);
  }
  return false;  // default: formas fora da tabela publicável
}

/**
 * @details Divide e sintaticamente em numerador/denominador: denominador = produto dos fatores Pow de expoente racional NEGATIVO, invertidos.
 * @return std::pair<Expression, Expression> produzido pela operação.
 * @note Sem fator negativo => denominador 1.
 */
std::pair<Expression, Expression> split_num_den(const Expression& expr) {
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> flat, num_factors, den_factors;
    canon_flatten(expr, identity_of(AlgebraicNodeType::Mul), flat);
    for (const Expression& factor : flat) {
      if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
        if (const auto exp = ast_arg_at(factor, 1).try_rational()) {
          if (exp->is_negative()) {
            den_factors.push_back(make_pow(ast_arg_at(factor, 0),
                                           canon_rat_expr(canon_rat_neg(*exp))));
            continue;
          }
        }
      }
      num_factors.push_back(factor);
    }
    const Expression num = num_factors.empty()
                               ? number(1)
                               : calc_detail::fold_exact(make_mul(num_factors));
    const Expression den = den_factors.empty()
                               ? number(1)
                               : calc_detail::fold_exact(make_mul(den_factors));
    return {num, den};
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto exp = ast_arg_at(expr, 1).try_rational()) {
      if (exp->is_negative())
        return {number(1), make_pow(ast_arg_at(expr, 0), canon_rat_expr(canon_rat_neg(*exp)))};
    }
  }
  return {expr, number(1)};
}

/**
 * @details Denominador que some no alvo em QUALQUER profundidade: algum Pow(u, -k) (expoente racional negativo) cuja base u avaliada no alvo é racional zero. A guarda anterior olhava só o denominador de topo (split_num_den): Add/Fn escondiam 0/0 interior — sin(x)/x − 2e/(3−x) publicava −2e/3 (o termo sin(x)/x colapsava a 0) e exp(e⁻¹·(x/x)) publicava 1 (x/x colapsava a 0). fold_exact colapsa 0·0⁻¹ → 0 ANTES de publishable_value ver o valor, então a sonda precisa ser na expressão ORIGINAL.
 * @return True quando algum denominador interior some no alvo; False caso contrário.
 */
bool vanishing_denominator_at(const Expression& expr, const Expression& variable,
                              const Expression& target) {
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto exp = ast_arg_at(expr, 1).try_rational()) {
      if (exp->is_negative()) {
        const Expression base_at = calc_detail::eval_at(ast_arg_at(expr, 0), variable, target);
        if (const auto base_rat = base_at.try_rational())
          if (base_rat->is_zero()) return true;
      }
    }
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (vanishing_denominator_at(ast_arg_at(expr, i), variable, target)) return true;
  return false;
}

/**
 * @details Continuidade simbólica: eval_at (substituição + fold_exact) PUBLICADO somente se o denominador não some no alvo (0/0 ou polo: fold_exact colapsa 0·0⁻¹ → 0 e esconde a singularidade) e o valor é publicável (livre da variável, sem risco de domínio).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
// Divisão por zero residual após substituição: Pow com base racional zero e expoente
// racional negativo (ex.: 0/0 vira mul(0, pow(0,-1))). Nunca publicar como valor.
bool contains_zero_division(const Expression& expr) {
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    if (const auto base = ast_arg_at(expr, 0).try_rational(); base && base->is_zero())
      if (const auto exponent = ast_arg_at(expr, 1).try_rational();
          exponent && exponent->is_negative())
        return true;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_zero_division(ast_arg_at(expr, i))) return true;
  return false;
}

// Argumento é múltiplo ímpar de pi/2 (forma Mul com fator racional k/2, k ímpar,
// vezes a constante pi) — polo de tan/sec/csc.
bool is_odd_half_pi_multiple(const Expression& arg) {
  if (arg.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  bool has_pi = false;
  bool has_odd_half = false;
  for (std::size_t i = 0; i < ast_arg_count(arg); ++i) {
    const Expression& factor = ast_arg_at(arg, i);
    if (is_constant_named(factor, "pi")) { has_pi = true; continue; }
    if (const auto rat = factor.try_rational(); rat && rat->denominator() == Integer{2} &&
        !(rat->numerator() % Integer{2}).is_zero())
      has_odd_half = true;
  }
  return has_pi && has_odd_half;
}

// Polo trigonométrico residual: tan de múltiplo ímpar de pi/2 após substituição
// (sec/csc são aliases estruturais 1/cos, 1/sin — caem na guarda de denominador).
bool contains_pole_trig(const Expression& expr) {
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1 &&
      expr.fn_kind() == FnKind::Tan && is_odd_half_pi_multiple(ast_arg_at(expr, 0)))
    return true;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (contains_pole_trig(ast_arg_at(expr, i))) return true;
  return false;
}

std::optional<Expression> symbolic_continuity(const Expression& expression,
                                              const Expression& variable,
                                              const Expression& target) {
  if (vanishing_denominator_at(expression, variable, target)) return std::nullopt;
  const auto split = split_num_den(expression);
  const Expression den_at = calc_detail::eval_at(split.second, variable, target);
  if (const auto den_rat = den_at.try_rational()) {
    if (den_rat->is_zero()) return std::nullopt;   // denominador some no alvo
  }
  const Expression evaluated = calc_detail::eval_at(expression, variable, target);
  // Domínio residual: divisão por zero (0/0) ou polo de tan/sec/csc em pi/2 —
  // fold_exact deixa a forma intacta, mas publicar como Exists seria palpite.
  if (contains_zero_division(evaluated) || contains_pole_trig(evaluated)) return std::nullopt;
  if (!publishable_value(evaluated, variable)) return std::nullopt;
  return evaluated;
}

}  // namespace

// L'Hôpital (definidos após finite_limit/symbolic_finite_limit: recursão por alvo).
std::optional<PointResult> lhopital_rational(const Expression& expression, const Expression& variable,
                                             const Rational& target, DirectionKind direction,
                                             CanonBudget& budget, int depth);
std::optional<PointResult> lhopital_symbolic(const Expression& expression, const Expression& variable,
                                             const Expression& target, DirectionKind direction,
                                             CanonBudget& budget, int depth);

// [A.5/L-LIMITS B] Último recurso para alvo finito racional: função racional com
// coeficientes-EXPRESSÃO (reagrupamento por grau de x, sem generalizar CanonPoly).
// Definido após rebuild_poly (divisão sintética por (var − target)). Só decide
// formas que split_rat rejeita por coeficiente simbólico; sinal/zero indecidível
// de coeficiente recusa com causa nomeada (NotSupported), nunca palpite.
std::optional<PointResult> symbolic_coeff_finite_limit(const Expression& expression,
                                                       const Expression& variable,
                                                       const Rational& target, DirectionKind direction);

// [B4] Indeterminada 1^∞ por log-exp: base → 1 exato e lim(g·log(base)) FINITO ⇒
// lim base^g = exp(lim g·log(base)). Cobre (1+x)^(1/x) → e: (1/x)·log(1+x) → 1 pelo
// L'Hôpital recursivo. Só dispara quando o limite da base é PROVADO 1 (avaliação exata ou
// continuidade simbólica) — base → 1 não provado segue ausência honesta.
std::optional<PointResult> log_exp_power_limit(const Expression& expression, const Expression& variable,
                                               const Rational& target, DirectionKind direction,
                                               CanonBudget& budget, int depth);

/**
 * @details Avalia um limite em alvo finito racional por avaliação exata, continuidade simbólica, cancelamento, fatores principais, L'Hôpital e rota de polos.
 * @param expression expressão.
 * @param variable variável.
 * @param target alvo racional.
 * @param direction lateral.
 * @param budget orçamento de canonização.
 * @param lhopital_depth profundidade atual de L'Hôpital.
 * @return Status e valor, ou Unknown sem valor quando nenhuma regra decide.
 */
PointResult finite_limit(const Expression& expression, const Expression& variable,
                         const Rational& target, DirectionKind direction, CanonBudget& budget,
                         int lhopital_depth) {
  PointResult result;
  const EvVal direct = eval_at(expression, variable, target);
  if (direct.status == EvStatus::Value) {
    TRACE_STEP("limit/exact_continuity", expression,
               internal::trace_expression(direct.value),
               "ponto de continuidade: avaliacao exata em Q pelo catalogo unico de pontos notaveis");
    result.status = LimitStatus::Exists;
    result.value = canon_rat_expr(direct.value);
    return result;
  }
  // Continuidade simbólica (substituição + fold_exact): pontos transcendentais não-notáveis
  // (sin(2), exp(1), log(2)) valem o próprio fold — com guarda de denominador/domínio.
  // O eval_at racional só conhece pontos notáveis; esta camada fecha L'Hôpital neles.
  if (const auto symbolic = symbolic_continuity(expression, variable, canon_rat_expr(target))) {
    TRACE_STEP("limit/symbolic_continuity", expression, *symbolic,
               "continuidade simbolica: substituicao + fold_exact (denominador nao some no alvo)");
    result.status = LimitStatus::Exists;
    result.value = *symbolic;
    return result;
  }
  // Reutiliza o gcd REAL da camada algebraica antes da analise propia.
  const Expression reduced = cancel(expression);
  if (reduced != expression) {
    const EvVal again = eval_at(reduced, variable, target);
    if (again.status == EvStatus::Value) {
      TRACE_STEP("limit/rational_cancellation", expression,
                 internal::trace_expression(again.value),
                 "0/0 resolvido por cancelamento real (gcd da camada algebraica); var != alvo publicado sob Always");
      result.status = LimitStatus::Exists;
      result.value = canon_rat_expr(again.value);
      result.used_cancellation = true;
      return result;
    }
  }
  // [CPL-08] Esmagamento por fator principal (0/0 com atomo Sen de fator linear):
  // sen(a·x)/(b·x) -> a/b por sin(u)/u -> 1; fronteira exata nos comentarios da regra.
  if (auto squeezed = squeeze_sin_mul_linear(expression, variable, target)) {
    TRACE_STEP("limit/squeeze_principal", expression, *squeezed,
               "sin(coef*x) pelo fator principal x: sin(u)/u -> 1; publica produto dos coeficientes");
    PointResult squeezed_result;
    squeezed_result.status = LimitStatus::Exists;
    squeezed_result.value = *squeezed;
    return squeezed_result;
  }
  // [CPL-09] Fator principal de Exp (família Ex3.1.4-d): (e^{cu·x}−1)/(dv·x) -> cu/dv por
  // e^u = 1+u+O(u²); pre-condições e precedência vs CPL-08 comentadas na regra.
  if (auto squeezed = squeeze_exp_principal(expression, variable, target)) {
    TRACE_STEP("limit/exp_principal", expression, *squeezed,
               "(s·e^u+S)/w com s+S=0: fator principal de Taylor de exp; publica s·cu/dv");
    PointResult squeezed_result;
    squeezed_result.status = LimitStatus::Exists;
    squeezed_result.value = *squeezed;
    return squeezed_result;
  }
  // [CPL-10 · DEC-36-B] ∞−∞ ordem-N (família Ex3.1.4-f): soma de recíprocos com zero simples
  // comum e guard Σs_i/a_i==0 exato; coeficientes assintóticos vêm das próprias derivadas do
  // motor. Pre-condições, prova de subsumição do par original e argumento de sonoridade com
  // polos coincidentes comentados na regra.
  if (auto cancelled = difference_of_add_reciprocals(expression, variable, target)) {
    TRACE_STEP("limit/asymptotic_difference", expression, *cancelled,
               "s_i/D_i multi-singular com zero simples comum e soma(s_i/a_i)=0: "
               "constante -soma(s_i*c_i/(2*a_i^2))");
    PointResult difference_result;
    difference_result.status = LimitStatus::Exists;
    difference_result.value = *cancelled;
    return difference_result;
  }
  // [GLD-01] Técnica geral série+termo-líder: cociente dos líderes de Taylor de numerador e
  // denominador em torno do alvo (N=a·hⁿ, D=b·hᵐ ⇒ a/b, 0 ou ausência se n<m). Subsume
  // CPL-08/CPL-09 como casos particulares; eles permanecem acima como fast-path estrutural
  // para coeficientes simbólicos (preconditions e decisão registradas na regra).
  if (auto leading = leading_quotient_limit(expression, variable, target)) {
    TRACE_STEP("limit/leading_quotient", expression, *leading,
               "serie+termo-lider: N=a·h^n, D=b·h^m => a/b (n=m), 0 (n>m), ausencia (n<m)");
    PointResult leading_result;
    leading_result.status = LimitStatus::Exists;
    leading_result.value = *leading;
    return leading_result;
  }
  // [B4] 1^∞ via log-exp (base → 1 provado, g·log(base) finito): (1+x)^(1/x) → e.
  if (const auto log_exp = log_exp_power_limit(expression, variable, target, direction, budget,
                                               lhopital_depth))
    return *log_exp;
  // [ADD-SPLIT] Soma: limite de cada termo recursivamente; publica a soma somente
  // quando TODOS os termos resolvem (sin(x)/x - 2e/(3-x) em 0: cada termo cai numa
  // estrategia propria; um termo Unknown deixa o pipeline inteiro tentar o todo).
  if (lhopital_depth < 3 && expression.type() == identity_of(AlgebraicNodeType::Add) &&
      ast_arg_count(expression) >= 2) {
    std::vector<Expression> parts;
    bool all_exists = true;
    for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
      const PointResult term =
          finite_limit(ast_arg_at(expression, i), variable, target, direction, budget, lhopital_depth + 1);
      if (term.status != LimitStatus::Exists || !term.value) { all_exists = false; break; }
      parts.push_back(*term.value);
    }
    if (all_exists && !parts.empty()) {
      PointResult decided;
      decided.status = LimitStatus::Exists;
      decided.value = parts.size() == 1u ? parts[0] : calc_detail::fold_exact(make_add(parts));
      return decided;
    }
  }
  // L'Hôpital: 0/0 com derivadas computáveis (num'/den') — fecha 0/0 transcendentais em
  // pontos não-notáveis que cancel/squeeze/leading não cobrem. nullopt = segue o pipeline.
  if (const auto lhopital = lhopital_rational(expression, variable, target, direction, budget,
                                              lhopital_depth))
    return *lhopital;
  // |u| via o limite interno u: |lim u| = lim |u| (continuidade de |·| em R estendido).
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::Abs &&
      ast_arg_count(expression) == 1) {
    const PointResult inner = finite_limit(ast_arg_at(expression, 0), variable, target, direction, budget, lhopital_depth + 1);
    if (inner.status == LimitStatus::Exists && inner.value) {
      if (is_extended(*inner.value)) {
        result.status = LimitStatus::Exists;
        result.value = positive_infinity();
        return result;
      }
      if (const auto rat = inner.value->try_rational()) {
        result.status = LimitStatus::Exists;
        result.value = canon_rat_expr(rat->sign() < 0 ? canon_rat_neg(*rat) : *rat);
        return result;
      }
    }
    if (inner.status == LimitStatus::DoesNotExist) {
      result.status = LimitStatus::DoesNotExist;
      return result;
    }
  }
  // [LOG/EXP-AT-FINITE] exp(u) e log(u) via o limite interno u: exp é homeomorfismo
  // da reta estendida (u -> +inf => +inf; u -> -inf => 0; u sem limite => exp(u)
  // sem limite). log(u) -> +inf quando u -> +inf; log(u) -> -inf quando u -> 0
  // POR CIMA (sinal de aproximação decidido pela primeira derivada não-nula de u
  // no alvo: sinal de u(t+h) ~ f^(k)(t)·h^k/k!). u -> 0 por baixo ou u -> -inf:
  // domínio real vazio na lateral — ausência honesta, nunca palpite.
  if (lhopital_depth < 3 && expression.type() == identity_of(FunctionalNodeType::Fn) &&
      ast_arg_count(expression) == 1) {
    const Expression inner_arg = ast_arg_at(expression, 0);
    if (expression.fn_kind() == FnKind::Exp || expression.fn_kind() == FnKind::Log) {
      const PointResult inner =
          finite_limit(inner_arg, variable, target, direction, budget, lhopital_depth + 1);
      if (inner.status == LimitStatus::Exists && inner.value && is_extended(*inner.value)) {
        const ExtendedKind inner_kind = extended_kind_of(*inner.value);
        if (expression.fn_kind() == FnKind::Exp) {
          // [BUGFIX] u -> complex-infinity (laterais divergem em +-inf, ex. 1/x em 0
          // bilateral) ou Indeterminate: exp(u) nao tem limite -- DoesNotExist, nunca 0.
          if (inner_kind == ExtendedKind::ComplexInfinity ||
              inner_kind == ExtendedKind::Indeterminate) {
            PointResult decided;
            decided.status = LimitStatus::DoesNotExist;
            return decided;
          }
          PointResult decided;
          decided.status = LimitStatus::Exists;
          decided.value = inner_kind == ExtendedKind::PosInfinity ? positive_infinity()
                                                                  : number(0);
          return decided;
        }
        if (inner_kind == ExtendedKind::PosInfinity) {
          PointResult decided;
          decided.status = LimitStatus::Exists;
          decided.value = positive_infinity();
          return decided;
        }
        // log de argumento -> -inf: fora do domínio real, segue para Unknown.
      } else if (expression.fn_kind() == FnKind::Exp &&
                 inner.status == LimitStatus::DoesNotExist) {
        PointResult decided;
        decided.status = LimitStatus::DoesNotExist;
        return decided;
      } else if (inner.status == LimitStatus::Exists && inner.value &&
                 calc_detail::free_of(*inner.value, variable) &&
                 (expression.fn_kind() == FnKind::Exp ||
                  (expression.fn_kind() == FnKind::Log && provably_positive_core(*inner.value)))) {
        /* Continuidade interior: u -> v finito livre da variavel e f continua em v
         * (exp em todo R; log em v > 0 provado) => lim f(u) = f(v). Sem isto,
         * exp(x/x) em 0 caia em split_rat/pole_route (Fn nao e racional) -> Unknown. */
        PointResult decided;
        decided.status = LimitStatus::Exists;
        decided.value = calc_detail::fold_exact(make_fn(expression.fn_kind(), {*inner.value}));
        return decided;
      } else if (expression.fn_kind() == FnKind::Log && inner.status == LimitStatus::Exists &&
                 inner.value && inner.value->try_rational().has_value() &&
                 inner.value->try_rational()->is_zero()) {
        Expression probe = inner_arg;
        for (int order = 1; order <= 4; ++order) {
          probe = differentiate(probe, variable);
          if (probe.is_null()) break;
          const auto at_target =
              calc_detail::eval_at(probe, variable, canon_rat_expr(target));
          const auto rat = at_target.try_rational();
          if (!rat || rat->is_zero()) continue;   // derivada nula: próxima ordem decide
          const int sign_deriv = rat->sign();
          const int sign_above = sign_deriv;
          const int sign_below = (order % 2 != 0) ? -sign_deriv : sign_deriv;
          const bool positive_side =
              direction == DirectionKind::FromAbove ? sign_above > 0
              : direction == DirectionKind::FromBelow ? sign_below > 0
              : sign_above > 0 && sign_below > 0;
          if (positive_side) {
            PointResult decided;
            decided.status = LimitStatus::Exists;
            decided.value = negative_infinity();
            return decided;
          }
          break;  // primeira derivada não-nula decide o sinal: lateral negativa
        }
      }
    }
  }
  // [A.5/L-LIMITS B] Coeficientes simbólicos: reagrupar num/den por grau de x
  // (coeficientes como expressões). Só age sobre formas que split_rat rejeita;
  // formas racionais numéricas seguem a rota de polo canônica abaixo, intacta.
  if (const auto symbolic_coeff =
          symbolic_coeff_finite_limit(expression, variable, target, direction)) {
    return *symbolic_coeff;
  }
  auto parts = split_rat(expression, variable, budget);
  if (!parts || canon_is_zero(parts->den)) {
    if (parts && canon_is_zero(parts->den)) result.failure = FailureKind::InvalidArgument;
    return result;
  }
  const auto key = canon_atom_key(variable, budget);
  if (!key) return result;
  return pole_route(parts->num, parts->den, atom_intern(*key), target, direction, budget);
}

/**
 * @details Avalia limites da forma 1^∞ como exp(lim g·log(base)) somente quando a base tende a 1 provadamente e o limite interno é finito.
 * @param expression nó Pow.
 * @param variable variável.
 * @param target alvo racional.
 * @param direction lateral.
 * @param budget orçamento de canonização.
 * @param depth profundidade atual.
 * @return Valor exp(lim interno), ou nullopt fora da classe ou acima da profundidade 3.
 */
std::optional<PointResult> log_exp_power_limit(const Expression& expression,
                                               const Expression& variable, const Rational& target,
                                               DirectionKind direction, CanonBudget& budget,
                                               int depth) {
  if (depth >= 3 || expression.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expression) != 2)
    return std::nullopt;
  const Expression base = ast_arg_at(expression, 0);
  const Expression exponent = ast_arg_at(expression, 1);
  if (calc_detail::free_of(base, variable) || calc_detail::free_of(exponent, variable))
    return std::nullopt;
  const bool base_to_one =
      [&] {
        if (const EvVal v = eval_at(base, variable, target);
            v.status == EvStatus::Value && v.value.is_one())
          return true;
        if (const auto sym = symbolic_continuity(base, variable, canon_rat_expr(target)))
          return expr_equal(*sym, number(1));
        return false;
      }();
  if (!base_to_one) return std::nullopt;
  const Expression inner = calc_detail::fold_exact(
      make_mul({exponent, make_fn(FnKind::Log, {base})}));
  const PointResult inner_limit =
      finite_limit(inner, variable, target, direction, budget, depth + 1);
  if (inner_limit.status != LimitStatus::Exists || !inner_limit.value.has_value() ||
      is_extended(*inner_limit.value))
    return std::nullopt;   // lim g·log(base) infinito/inexistente: fora desta regra
  PointResult result;
  result.status = LimitStatus::Exists;
  result.value = calc_detail::fold_exact(make_fn(FnKind::Exp, {*inner_limit.value}));
  TRACE_STEP("limit/log_exp", expression, *result.value,
             "1^inf via log-exp: base->1 provado e lim g*log(base) finito => exp(lim)");
  return result;
}

/**
 * @details [DEF-INF] cauda exponencial fechada: f = c·e^{a·x+b} com u afim em x (a ≠ 0).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note Em ±∞ o expoente diverge; e^t → 0 quando t→−∞, → +∞ quando t→+∞. Arg NÃO-affim (e^{−x²}) cai fora — ausência honesta preservada; o coeficiente literal c só inverte o sinal do infinito.
 * Fator POLINOMIAL em var (coeficientes racionais): aceita Symbol da variável, racionais e
 * somas/produtos/potências INTEIRAS NÃO-NEGATIVAS desses átomos. Qualquer outra forma (Fn,
 * expoente fraco/negativo, símbolos estrangeiros) cai fora — ausência antes de afirmação.
 */
bool polynomial_factor(const Expression& expression, const Expression& variable) {
  if (expression.is_null()) return false;
  if (expr_equal(expression, variable)) return true;
  if (expression.type() == identity_of(NumericNodeType::Approximate)) return true;
  if (expression.try_rational()) return true;
  if (expression.type() == identity_of(AlgebraicNodeType::Add) || expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    if (ast_arg_count(expression) == 0) return false;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      if (!polynomial_factor(ast_arg_at(expression, ast_arg_i), variable)) return false;
    }
    return true;
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2u) {
    const auto power = ast_arg_at(expression, 1).try_rational();
    if (!power || !power->is_integer()) return false;
    const auto exponent = *power;
    if (exponent.is_negative()) return false;
    return polynomial_factor(ast_arg_at(expression, 0), variable);
  }
  return false;
}

std::optional<int> affine_slope_sign(const Expression& argument, const Expression& variable);

/**
 * @details Avalia a cauda de um termo exponencial c·e^{a·x+b} em ±∞ (ou soma de tais termos), respeitando dominância de exponencial sobre polinômio.
 * @param expression expressão.
 * @param variable variável.
 * @param kind +∞ ou −∞.
 * @return 0 ou ±∞ exato, ou nullopt quando a cauda não é da classe.
 */
std::optional<Expression> exponential_tail(const Expression& expression, const Expression& variable,
                                           ExtendedKind kind) {
  /* [GAMMA-TAIL] soma de caudas: primitivas por partes chegam como ADD de termos dominados
     ((−x−1)e^{−x} = −x·e^{−x} − e^{−x}); cada termo vale 0 ⇒ a soma vale 0. Qualquer termo fora
     da classe ou com cauda não-nula devolve ausência — somas mistas 0/±∞ exigem análise de sinal
     que não existe nesta fatia (fail-closed). */
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    if (ast_arg_count(expression) == 0) return std::nullopt;
    for (std::size_t ast_arg_i = 0; ast_arg_i < ast_arg_count(expression); ++ast_arg_i) {
      const auto part = exponential_tail(ast_arg_at(expression, ast_arg_i), variable, kind);
      if (!part) return std::nullopt;
      const auto value = part->try_rational();
      if (!value || !value->is_zero()) return std::nullopt;
    }
    return number(0);
  }
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale(1);
  const Expression* tail = nullptr;
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) { scale = canon_rat_mul(scale, *literal); continue; }
    /* [GAMMA-TAIL] fator polinomial aceito na classe: e^{ax} domina TODO polinômio em ±∞
     * (n aplicações de l'Hôpital reduzem o grau até constante/e^{|a|x}). Antes estes shapes
     * caíam em Unknown (split_rat rejeita átomos Fn); nenhum caso já RESOLVIDO muda — a regra
     * só converte ausências em fatos provados. Log de argumento afim também é dominado pela
     * exponencial (log(x)·e^{−x} -> 0): aceito na mesma classe de fator dominado. */
    if (polynomial_factor(factor, variable)) continue;
    /* [B4] Recíproca de polinômio (x⁻², (1+x²)⁻¹): também dominada pela exponencial
     * crescente — exp(x)/x² → +∞ em +∞. Sem isto, só o numerador polinômio era aceito
     * e a razão caía em Unknown apesar de o teorema ser o mesmo. */
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto pw = ast_arg_at(factor, 1).try_rational();
      if (pw && pw->is_integer() && pw->is_negative() &&
          polynomial_factor(ast_arg_at(factor, 0), variable))
        continue;
    }
    // Log afim e dominado pela exponencial apenas quando o argumento -> +inf neste lado:
    // log(-x) em +inf esta fora do dominio real, mesmo com inclinação decidivel.
    // Com Abs, |afim| -> +inf para qualquer inclinação nao-nula.
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Log &&
        ast_arg_count(factor) == 1) {
      const Expression& log_arg = ast_arg_at(factor, 0);
      bool log_tends_to_positive_infinity = false;
      if (log_arg.type() == identity_of(FunctionalNodeType::Fn) && log_arg.fn_kind() == FnKind::Abs &&
          ast_arg_count(log_arg) == 1) {
        const auto inner_slope = affine_slope_sign(ast_arg_at(log_arg, 0), variable);
        log_tends_to_positive_infinity = inner_slope.has_value() && *inner_slope != 0;
      } else {
        const auto slope = affine_slope_sign(log_arg, variable);
        const int log_direction = kind == ExtendedKind::PosInfinity ? 1 : -1;
        log_tends_to_positive_infinity =
            slope.has_value() && *slope * log_direction > 0;
      }
      if (log_tends_to_positive_infinity) continue;
    }
    if (tail || factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != FnKind::Exp ||
        ast_arg_count(factor) != 1)
      return std::nullopt;
    tail = &factor;
  }
  if (!tail) return std::nullopt;
  if (scale.is_zero()) return number(0);
  const int direction = kind == ExtendedKind::PosInfinity ? 1 : -1;
  if (const auto shape = calc_detail::affine_shape(ast_arg_at(*tail, 0), variable)) {
    if (shape->slope.is_zero()) return std::nullopt;
    if (shape->slope.sign() * direction < 0) return number(0);      // expoente → −∞: e^t → 0
    return extreme_for(scale.is_negative() ? -1 : 1);               // expoente → +∞: ±∞
  }
  // Expoente POLINOMIAL de grau >= 2 (ex.: e^{−x²} dos momentos gaussianos): a direção em ±∞
  // vem do sinal do coeficiente líder (grau par: mesmo sinal nos dois lados; grau ímpar:
  // oposto). e^{poly} → 0 quando poly → −∞ — e domina TODO polinômio fator (n aplicações de
  // l'Hôpital reduzem o grau até constante/e^{|poly|}); poly → +∞ ⇒ ±∞ pelo sinal da escala.
  const auto dense = solver_detail::univariate_coeffs(ast_arg_at(*tail, 0), variable, Assumptions{});
  if (!dense || dense->empty()) return std::nullopt;
  const Rational lead = (*dense).back();
  if (lead.is_zero()) return std::nullopt;
  const std::size_t degree = dense->size() - 1;
  if (degree < 2u) return std::nullopt;
  const int poly_direction = lead.sign() * (degree % 2u == 0u ? 1 : direction);
  if (poly_direction < 0) return number(0);                        // poly → −∞: e^{poly} → 0
  return extreme_for(scale.is_negative() ? -1 : 1);                 // poly → +∞: ±∞
}

/**
 * @details [DEC-34-R1] cauda de arco-tangente: f = c·arctan(u) com u AFIM em x (inclinação ≠ 0).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Em ±∞ o argumento diverge e o RAMO PRINCIPAL unívoco do arctan em ℝ fecha o limite: +π/2 em +∞ e −π/2 em −∞, girado pelo sinal da inclinação. UNCONDITIONAL em Real SEM hypothesis do chamador: ±π/2 são fatos incondicionais da análise real — ramo principal não depende de corte como log (diferente do DEC-29) — logo condições vazias-provadas na publicação; NADA de BranchLimited.
 * Gate estrutural NO PADRÃO dos átomos Sen (:419)/Exp (:550): átomo ArcTan de arg único com
 * fn_identity vazio, fatores externos racionais concretos (estilo FactorMono) e affine_shape com
 * slope ≠ 0. ARGUMENTO OPCAO ⇒ AUSÊNCIA honesta, jamais palpite: arg não-affim (x²), coeficiente
 * simbólico ('a' não atribuível em Q), variável distinta ou inclinação zero seguem Unknown.
 * Domínio: este módulo é REAL por contrato (include/symmath/calculus/limit.hpp); direções
 * Complex/Angle são barradas ANTES daqui em limit.cpp::apply_point (medido: sin@0 resolve sob
 * TwoSided e cai em Unknown sob Complex — a barra precede todo dispatch), coerência com o gate
 * Real da injetividade exp (solve.cpp SOLV-F3): fora de ℝ não se publica limite de arctan.
 * Classe disjunta de exponential_tail ([DEF-INF]) pelo fn_kind (Exp × ArcTan); ordem registrada
 * mesmo assim depois dela.
 * Sinal de um fator constante: racional, constante pi/e (positivas por definição),
 * pow de base positiva com expoente racional (positivo), ou produto recursivo. Ausência
 * (nullopt) = sinal não decidível estruturalmente — nunca palpite.
 */
enum class SignMode { ConstantOnly, SymbolicCoeff };

std::optional<int> sign_of_expr(const Expression& expr, SignMode mode) {
  if (mode == SignMode::SymbolicCoeff && expr.is_null()) return std::nullopt;
  if (const auto literal = expr.try_rational()) return literal->sign();
  if (expr.type() == identity_of(AtomicNodeType::Constant))
    return is_constant_named(expr, "pi") || is_constant_named(expr, "e")
               ? std::optional<int>{1}
               : std::nullopt;
  if (mode == SignMode::SymbolicCoeff && expr.type() == identity_of(FunctionalNodeType::Fn) &&
      expr.fn_kind() == FnKind::Exp && ast_arg_count(expr) == 1)
    return std::optional<int>{1};
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2) {
    const auto exponent = ast_arg_at(expr, 1).try_rational();
    if (!exponent) return std::nullopt;
    if (mode == SignMode::ConstantOnly) {
      const auto base_sign = sign_of_expr(ast_arg_at(expr, 0), mode);
      if (!base_sign || *base_sign < 0) return std::nullopt;
      return 1;
    }
    if (!exponent->is_integer()) return std::nullopt;
    const auto base_sign = sign_of_expr(ast_arg_at(expr, 0), mode);
    if (!base_sign) return std::nullopt;
    if (*base_sign == 0) return exponent->sign() > 0 ? std::optional<int>{0} : std::nullopt;
    if (!exponent->numerator().fits_long_long()) return std::nullopt;
    return exponent->numerator().to_long_long() % 2 == 0 ? std::optional<int>{1} : *base_sign;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    int sign = 1;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto factor_sign = sign_of_expr(ast_arg_at(expr, i), mode);
      if (!factor_sign) return std::nullopt;
      if (*factor_sign == 0) return mode == SignMode::SymbolicCoeff ? std::optional<int>{0} : std::nullopt;
      sign *= *factor_sign;
    }
    return sign;
  }
  return std::nullopt;
}

std::optional<int> constant_sign(const Expression& expr) {
  return sign_of_expr(expr, SignMode::ConstantOnly);
}

// Sinal da inclinação de u = a·x + b: UM termo linear (x nua ou Mul com exatamente um fator x)
// cujos demais fatores têm sinal decidível; b livre de x é irrelevante para a direção em ±∞.
// Inclinações irracionais (2/√3 das quadráticas completadas) entram — só o SINAL é preciso.
/**
 * @details Determina o sinal da inclinação de um argumento afim a·x+b, recusando mais de um termo linear ou conteúdo não-afim.
 * @param argument argumento afim.
 * @param variable variável.
 * @return Sinal da inclinação, ou nullopt quando não há único termo linear decidível.
 */
std::optional<int> affine_slope_sign(const Expression& argument, const Expression& variable) {
  std::vector<Expression> parts;
  canon_flatten(argument, identity_of(AlgebraicNodeType::Add), parts);
  std::optional<int> slope_sign;
  for (const Expression& part : parts) {
    if (!mentions(part, variable)) continue;
    if (slope_sign.has_value()) return std::nullopt;   // dois termos lineares: soma não decidida
    const std::vector<Expression> factors = flatten_mul(part);
    int sign = 1;
    bool saw_variable = false;
    for (const Expression& factor : factors) {
      if (expr_equal(factor, variable)) {
        if (saw_variable) return std::nullopt;   // x² ou x·x: não é afim
        saw_variable = true;
        continue;
      }
      if (mentions(factor, variable)) {
        // Só Add aninhado (a·(x+b)) recursa: Pow/Fn que menciona x (2^x, sin(x)) NÃO é
        // afim — antes recursava sobre si mesmo (stack overflow em lim(1/2^x, x, inf)).
        if (factor.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
        const auto inner = affine_slope_sign(factor, variable);
        if (!inner || *inner == 0) return std::nullopt;
        saw_variable = true;
        sign *= *inner;
        continue;
      }
      const auto factor_sign = constant_sign(factor);
      if (!factor_sign || *factor_sign == 0) return std::nullopt;
      sign *= *factor_sign;
    }
    if (!saw_variable) return std::nullopt;   // termo não-linear em x
    slope_sign = sign;
  }
  return slope_sign;
}

bool known_positive_pow_constant(const Expression& expression);   // definido abaixo

// Decomposição compartilhada das caudas c·fn(a·x+b) (arctan/erf): escala racional
// acumulada, constantes positivas conhecidas preservadas simbolicamente em `rest` e
// exatamente um átomo Fn de um argumento. nullopt = fora da classe (segundo átomo,
// fator estranho, identidade não-vazia quando exigida).
struct ScaledFn {
  Rational scale{1};
  std::vector<Expression> rest;
  Expression fn;
};
std::optional<ScaledFn> split_scaled_fn(const Expression& expression, FnKind kind,
                                         bool require_empty_identity) {
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  ScaledFn result;
  bool have_fn = false;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { result.scale = canon_rat_mul(result.scale, *literal); continue; }
    if (known_positive_pow_constant(factor)) { result.rest.push_back(factor); continue; }
    if (have_fn || factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != kind ||
        ast_arg_count(factor) != 1 || (require_empty_identity && !factor.node()->fn_payload_ref().identity.empty()))
      return std::nullopt;
    have_fn = true;
    result.fn = factor;
  }
  return have_fn ? std::optional<ScaledFn>{std::move(result)} : std::nullopt;
}

// Núcleo compartilhado das caudas de função especial afim (Lot 3). As quatro regras
// diferem em eixos que NÃO podem ser colapsados numa tabela bare {fn, ±valor}:
//   * SlopeMethod: erf exige calc_detail::affine_shape (só inclinação racional, via
//     canon_polynomial); arctan/Ei/Si usam affine_slope_sign (sinal, inclinações
//     irracionais aceitas). Trocar erf para affine_slope_sign aceitaria erf(2x/√3),
//     erf(√2·x) e erf(x+y) hoje recusadas.
//   * Decomposition: arctan/erf aceitam escala racional + `rest` de constantes
//     positivas conhecidas (split_scaled_fn); Ei/Si são BareOnly — um átomo Fn nudo,
//     sem escala/rest nem checagem de identidade. Escalar Ei/Si mudaria o nível do
//     handler (ex.: 2·Si(x), 0·Ei(x)) e a decisão passaria a composite_tail.
//   * require_empty_identity: só arctan (rejeita átomos com identidade customizada).
//   * Materialization: HalfPi (±c·π/2, sempre dobrado via π), Unit (±c, com fast-path
//     sem rest) e ZeroOrPosInf (Ei: 0 em -∞/argumento->-∞, +∞ no outro; nunca -∞).
// Ordem do núcleo é parte do comportamento: decomposição, depois inclinação, depois
// scale==0 (só para regras escaladas finitas — nunca Ei, cujo 0·Ei é indeterminado),
// depois materialização. log_tail/exponential_tail/constant_base_power_tail e as
// caudas combinatórias ficam fora: pré-condições distintas (ver análise, Lot 3).
enum class TailSlopeMethod { SlopeSign, AffineShape };
enum class TailDecomposition { BareOnly, ScaledPositiveRest };
enum class TailMaterialization { HalfPi, Unit, ZeroOrPosInf };

struct TailRule {
  FnKind fn;
  TailSlopeMethod slope_method;
  TailDecomposition decomposition;
  bool require_empty_identity;
  TailMaterialization materialization;
};

constexpr TailRule tail_rules[] = {
    {FnKind::ArcTan, TailSlopeMethod::SlopeSign, TailDecomposition::ScaledPositiveRest, true,
     TailMaterialization::HalfPi},
    {FnKind::Erf, TailSlopeMethod::AffineShape, TailDecomposition::ScaledPositiveRest, false,
     TailMaterialization::Unit},
    {FnKind::Ei, TailSlopeMethod::SlopeSign, TailDecomposition::BareOnly, false,
     TailMaterialization::ZeroOrPosInf},
    {FnKind::Si, TailSlopeMethod::SlopeSign, TailDecomposition::BareOnly, false,
     TailMaterialization::HalfPi},
};

const TailRule* find_tail_rule(FnKind fn) {
  for (const TailRule& rule : tail_rules) {
    if (rule.fn == fn) return &rule;
  }
  return nullptr;
}

std::optional<Expression> affine_fn_tail(const Expression& expression, const Expression& variable,
                                         ExtendedKind kind, const TailRule& rule,
                                         const ScaledFn* precomputed = nullptr) {
  const int side = kind == ExtendedKind::PosInfinity ? 1 : -1;
  Rational scale{1};
  std::vector<Expression> rest;
  Expression fn;
  if (rule.decomposition == TailDecomposition::BareOnly) {
    if (expression.type() != identity_of(FunctionalNodeType::Fn) ||
        expression.fn_kind() != rule.fn || ast_arg_count(expression) != 1)
      return std::nullopt;
    fn = expression;
  } else {
    const auto owned = precomputed ? std::nullopt
                                    : split_scaled_fn(expression, rule.fn, rule.require_empty_identity);
    const ScaledFn* decomp = precomputed ? precomputed : owned ? &*owned : nullptr;
    if (!decomp) return std::nullopt;
    scale = decomp->scale;
    rest = decomp->rest;
    fn = decomp->fn;
  }
  int slope_sign = 0;
  if (rule.slope_method == TailSlopeMethod::SlopeSign) {
    const auto slope = affine_slope_sign(ast_arg_at(fn, 0), variable);
    if (!slope || *slope == 0) return std::nullopt;   // opaco/invariante: ausência
    slope_sign = *slope;
  } else {
    const auto shape = calc_detail::affine_shape(ast_arg_at(fn, 0), variable);
    if (!shape || shape->slope.is_zero()) return std::nullopt;
    slope_sign = shape->slope.sign();
    if (slope_sign == 0) return std::nullopt;   // redundante (affine_shape recusa 0): guarda honesta
  }
  const int signed_side = slope_sign * side;
  if (rule.decomposition == TailDecomposition::ScaledPositiveRest &&
      rule.materialization != TailMaterialization::ZeroOrPosInf && scale.is_zero())
    return number(0);
  switch (rule.materialization) {
    case TailMaterialization::HalfPi: {
      const auto coeff =
          canon_rat_div(canon_rat_mul(scale, Rational{signed_side}), Rational{2});
      if (!coeff) return std::nullopt;   // inalcançável (denominador=2): guarda honesta
      std::vector<Expression> terms{canon_rat_expr(*coeff), constant("pi")};
      for (const Expression& extra : rest) terms.push_back(extra);
      return calc_detail::fold_exact(make_mul(terms));
    }
    case TailMaterialization::Unit: {
      const Rational signed_scale = canon_rat_mul(scale, Rational{signed_side});
      if (rest.empty()) return canon_rat_expr(signed_scale);
      std::vector<Expression> terms{canon_rat_expr(signed_scale)};
      for (const Expression& extra : rest) terms.push_back(extra);
      return calc_detail::fold_exact(make_mul(terms));
    }
    case TailMaterialization::ZeroOrPosInf:
      return signed_side < 0 ? number(0) : positive_infinity();
  }
  return std::nullopt;
}

/**
 * @details Avalia a cauda de c·arctan(a·x+b) em ±∞ como ±c·π/2 quando o sinal da inclinação é decidível.
 * @param expression expressão.
 * @param variable variável.
 * @param kind +∞ ou −∞.
 * @return Valor limite, ou nullopt quando não há único arctan de inclinação decidível.
 * @note Wrapper sobre affine_fn_tail: inclinação de SINAL decidível (racional ou irracional,
 * ex.: 2/√3 da quadrática completada) — affine_shape só lê inclinações racionais. Gate de
 * identidade vazia (require_empty_identity) é exclusivo desta regra na tabela.
 */
struct AffineHit {
  Expression value;
  const char* trace;
  const char* description;
};

// Selecao unica da regra afim: identifica o FnKind uma vez (bare Fn ou
// unico fator Fn de um produto, com decomposicao escalada feita no
// maximo uma vez) e consulta find_tail_rule. BareOnly exige a funcao
// isolada — produto (mesmo com escala 1) recusa e cai nas estrategias
// restantes. Hit devolve o trace/descricao da regra que decidiu.
const char* trace_for(const TailRule& rule) {
  switch (rule.fn) {
    case FnKind::ArcTan: return "limit/arctan_tail";
    case FnKind::Erf: return "limit/erf_tail";
    case FnKind::Ei: return "limit/ei_fn_tail";
    case FnKind::Si: return "limit/si_fn_tail";
    default: return "limit/affine_tail";
  }
}

const char* description_for(const TailRule& rule) {
  switch (rule.fn) {
    case FnKind::ArcTan:
      return "cauda arctan: c·arctan(a.x+b) em +-inf vale c·(+/-pi/2) (ramo principal Real)";
    case FnKind::Erf:
      return "cauda erf: c·erf(a.x+b) em ±inf vale ±c (erf ímpar/monótona/limitada; escala com constantes positivas conhecidas permitida)";
    case FnKind::Ei: return "Ei(affine) -> 0 se argumento -> -inf; -> +inf se -> +inf (Ei(z) ~ e^z/z)";
    case FnKind::Si: return "Si(affine) -> +/-pi/2 pelo sinal da inclinação (Si ímpar, limitada)";
    default: return "cauda afim";
  }
}

std::optional<AffineHit> affine_tail_once(const Expression& expression, const Expression& variable,
                                          ExtendedKind kind) {
  const TailRule* rule = nullptr;
  std::optional<ScaledFn> decomp;
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expression) == 1) {
    rule = find_tail_rule(expression.fn_kind());
    if (!rule) return std::nullopt;
    if (rule->decomposition == TailDecomposition::BareOnly) {
      if (const auto hit = affine_fn_tail(expression, variable, kind, *rule))
        return AffineHit{*hit, trace_for(*rule), description_for(*rule)};
      return std::nullopt;
    }
    decomp = ScaledFn{Rational{1}, {}, expression};
    if (rule->require_empty_identity && !expression.node()->fn_payload_ref().identity.empty())
      return std::nullopt;
  } else if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    ScaledFn scanned;
    bool have_fn = false;
    for (const Expression& factor : factors) {
      if (const auto literal = factor.try_rational()) { scanned.scale = canon_rat_mul(scanned.scale, *literal); continue; }
      if (known_positive_pow_constant(factor)) { scanned.rest.push_back(factor); continue; }
      if (have_fn || factor.type() != identity_of(FunctionalNodeType::Fn) || ast_arg_count(factor) != 1)
        return std::nullopt;
      have_fn = true;
      scanned.fn = factor;
    }
    if (!have_fn) return std::nullopt;
    rule = find_tail_rule(scanned.fn.fn_kind());
    if (!rule || rule->decomposition == TailDecomposition::BareOnly) return std::nullopt;
    if (rule->require_empty_identity && !scanned.fn.node()->fn_payload_ref().identity.empty())
      return std::nullopt;
    decomp = std::move(scanned);
  } else {
    return std::nullopt;
  }
  if (const auto hit = affine_fn_tail(expression, variable, kind, *rule, &*decomp))
    return AffineHit{*hit, trace_for(*rule), description_for(*rule)};
  return std::nullopt;
}

/**
 * @details [DI-INTEG/gap-D02] c·log(a·x+b) com argumento AFIM crescendo em +∞ diverge para +∞ (log não limitado — fato elementar, sem claim assintótico novo).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Argumento decrescente/zero cai fora do domínio real ou para 0⁻: AUSÊNCIA honesta. Fecha a lacuna registrada no ledger: com esta regra, ∫₁^∞ dx/x passa de ausência a Divergent PROVADO (improper_upper_limit já trata tail estendida).
 */
std::optional<Expression> log_tail(const Expression& expression, const Expression& variable,
                                   ExtendedKind kind) {
  if (kind != ExtendedKind::PosInfinity) return std::nullopt;   // fatia mínima registrada
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale(1);
  const Expression* tail = nullptr;
  for (const Expression& factor : factors) {
    const auto literal = factor.try_rational();
    if (literal) { scale = canon_rat_mul(scale, *literal); continue; }
    if (tail || factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != FnKind::Log ||
        ast_arg_count(factor) != 1)
      return std::nullopt;
    tail = &factor;
  }
  if (!tail) return std::nullopt;
  Expression log_arg = ast_arg_at(*tail, 0);
  const bool abs_wrapped = log_arg.type() == identity_of(FunctionalNodeType::Fn) &&
                           log_arg.fn_kind() == FnKind::Abs && ast_arg_count(log_arg) == 1;
  if (abs_wrapped) log_arg = ast_arg_at(log_arg, 0);   // log(|afim|): |afim| → +∞ em QUALQUER inclinação ≠ 0
  const auto shape = calc_detail::affine_shape(log_arg, variable);
  if (!shape || shape->slope.is_zero()) return std::nullopt;
  if (scale.is_zero()) return number(0);                        // c=0: log vira nulo
  if (abs_wrapped) return scale.sign() > 0 ? positive_infinity() : negative_infinity();
  if (shape->slope.sign() > 0) return positive_infinity();      // argumento → +∞: log → +∞
  return std::nullopt;                                          // argumento → −∞: domínio real
}

bool affine_tends_to_infinity(const Expression& argument, const Expression& variable) {
  const auto slope_sign = affine_slope_sign(argument, variable);
  return slope_sign.has_value() && *slope_sign != 0;
}

bool affine_tends_to_positive_infinity(const Expression& argument, const Expression& variable,
                                       ExtendedKind kind) {
  const auto slope_sign = affine_slope_sign(argument, variable);
  const int direction = kind == ExtendedKind::PosInfinity ? 1 : -1;
  return slope_sign.has_value() && *slope_sign * direction > 0;
}

/**
 * @details Dominância log-vs-potência (l'Hôpital, fato elementar): log(a·x+b)^k / (c·x+d)^m → 0 quando os argumentos divergem para +∞ e m > 0 — o log cresce mais devagar que qualquer potência positiva.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Forma fechada: produto de fatores racionais, logs/potências de logs de argumentos afins divergentes para +∞ e potências negativas de afins divergentes. Fecha ∫₁^∞ log(x)/x² dx (primitiva −(1+log x)/x) sem dominância geral: só esta família decidível.
 */
std::optional<Expression> log_power_ratio_tail(const Expression& expression,
                                               const Expression& variable, ExtendedKind kind) {
  std::vector<Expression> factors;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
  if (factors.size() < 2u) return std::nullopt;
  bool saw_log = false;
  bool saw_negative_power = false;
  for (const Expression& factor : factors) {
    if (factor.try_rational()) continue;
    if (factor.type() == identity_of(FunctionalNodeType::Fn) && factor.fn_kind() == FnKind::Log && ast_arg_count(factor) == 1) {
      if (!affine_tends_to_positive_infinity(ast_arg_at(factor, 0), variable, kind)) return std::nullopt;
      saw_log = true;
      continue;
    }
    if (factor.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(factor) == 2) {
      const auto exponent = ast_arg_at(factor, 1).try_rational();
      if (!exponent) return std::nullopt;
      const Expression base = ast_arg_at(factor, 0);
      if (base.type() == identity_of(FunctionalNodeType::Fn) && base.fn_kind() == FnKind::Log && ast_arg_count(base) == 1) {
        if (exponent->sign() <= 0) return std::nullopt;   // log^k com k > 0
        if (!affine_tends_to_positive_infinity(ast_arg_at(base, 0), variable, kind)) return std::nullopt;
        saw_log = true;
        continue;
      }
      if (exponent->sign() < 0 && affine_tends_to_infinity(base, variable)) {
        saw_negative_power = true;
        continue;
      }
      return std::nullopt;
    }
    return std::nullopt;
  }
  if (saw_log && saw_negative_power) return number(0);
  return std::nullopt;
}

// [ERF/caudas] DONA ÚNICA do fato matemático "constante positiva conhecida": pi>0 e e>0 são
// DEFINIDOS positivos — dado, não palpite. Escopo fechado: racionais positivos, os átomos e
// POTÊNCIAS de base positiva com expoente racional (base positiva elevada a expoente racional
// permanece positiva no real). Qualquer outra forma cai fora (fail-closed). Consumido por split_scaled_fn e affine_tail_once.
/**
 * @details Indica se uma expressão é uma constante positiva conhecida: racional positivo, π, e, ou potência racional de base positiva.
 * @param expression expressão examinada.
 * @return True somente para formas de positividade fechada.
 */
bool known_positive_pow_constant(const Expression& expression) {
  if (expression.is_null()) return false;
  if (const auto literal = expression.try_rational()) return literal->sign() > 0;
  if (expr_equal(expression, constant("pi")) || expr_equal(expression, constant("e")))
    return true;
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2u)
    return ast_arg_at(expression, 1).try_rational().has_value() &&
           known_positive_pow_constant(ast_arg_at(expression, 0));
  return false;
}

/**
 * @details [ERF] c·erf(a·x+b) em ±∞: erf é ímpar, monótona e limitada — vale ±1 quando o argumento vai a ±∞ (fato elementar da função especial do catálogo; sem claim assintórico novo).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note A escala pode conter constantes positivas conhecidas (√π/2 da gaussiana) — o sinal vem só dos racionais e da inclinação do argumento; resto reconstruído simbolicamente e dobrado na camada compartilhada.
 */


// Cauda composta (soma/produto/potência racional): recursão em infinite_limit sobre as partes
// (estritamente menores — termina). Sem dominância: soma com infinitos de sinais opostos e
// produto ∞·0 devolvem nullopt (indeterminado — ausência honesta, nunca palpite).
std::optional<Expression> composite_tail(const Expression& expression, const Expression& variable,
                                         ExtendedKind kind, CanonBudget& budget);

/**
 * @details Ei(affine): Ei(z) -> 0 quando z -> -inf e -> +inf quando z -> +inf (Ei(z) ~ e^z/z).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Wrapper BareOnly sobre affine_fn_tail: sem escala/rest e sem -∞ — 0·Ei(x) não é
 * decidido aqui (indeterminado; composite_tail recusa ∞·0), e formas escaladas caem
 * para composite_tail, como antes.
 */

// Combinacao de logs c_i·log(p_i) (p_i polinomios em x): o grau ponderado D = Σ c_i·deg(p_i)
// decide a cauda em +∞ — D > 0 ⇒ +∞, D < 0 ⇒ −∞, D = 0 com todos os coeficientes lideres 1 ⇒ 0
// (o produto p_i^{c_i} -> 1). Fecha o cancelamento de 1/(1+x^3): (1/3)·log(1+x) − (1/6)·log(x^2)
// tem D = 0 e lideres 1 ⇒ 0. Termos não-log com limite infinito ⇒ ausência (fail-closed).
std::optional<Expression> log_combination_add_tail(const Expression& expression,
                                               const Expression& variable, ExtendedKind kind);

/**
 * @details Reconhece um termo c·log(polynomial) para cauda combinada de logs, expondo coeficiente e polinômio do argumento.
 * @param term termo a reconhecer.
 * @param variable variável.
 * @return {coeff, poly} — coeficiente escalar e coeficientes densos do argumento — somente para um único log com argumento polinomial univariado; nullopt caso contrário.
 */
struct LogTerm {
  Rational coeff;
  std::vector<Rational> poly;
};

std::optional<LogTerm> is_log_term(const Expression& term, const Expression& variable) {
  std::vector<Expression> factors;
  canon_flatten(term, identity_of(AlgebraicNodeType::Mul), factors);
  Rational scale(1);
  const Expression* log_factor = nullptr;
  for (const Expression& factor : factors) {
    if (const auto literal = factor.try_rational()) { scale = canon_rat_mul(scale, *literal); continue; }
    if (log_factor || factor.type() != identity_of(FunctionalNodeType::Fn) || factor.fn_kind() != FnKind::Log ||
        ast_arg_count(factor) != 1)
      return std::nullopt;
    log_factor = &factor;
  }
  if (!log_factor || scale.is_zero()) return std::nullopt;
  Expression log_arg = ast_arg_at(*log_factor, 0);
  const bool abs_wrapped = log_arg.type() == identity_of(FunctionalNodeType::Fn) &&
                           log_arg.fn_kind() == FnKind::Abs && ast_arg_count(log_arg) == 1;
  if (abs_wrapped) log_arg = ast_arg_at(log_arg, 0);   // log(|p|): grau/líder de |p| em +∞
  const auto dense = solver_detail::univariate_coeffs(log_arg, variable, Assumptions{});
  if (!dense || dense->empty()) return std::nullopt;
  LogTerm result{scale, *dense};
  if (abs_wrapped && result.poly.back().sign() < 0)
    for (Rational& entry : result.poly) entry = canon_rat_neg(entry);   // |p| ~ −p para x → +∞
  return result;
}

/**
 * @details Polinomio em var com coeficientes-EXPRESSAO (ascendente).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Atomo livre de var vira coeficiente constante; nullopt se a forma nao e polinomial em var.
 */
std::optional<std::vector<Expression>> expr_poly_coeffs(const Expression& expr,
                                                        const Expression& variable,
                                                        std::size_t degree_cap) {
  if (expr.is_null()) return std::nullopt;
  if (!mentions_rootof_free(expr, variable)) return std::vector<Expression>{calc_detail::fold_exact(expr)};
  if (expr.type() == identity_of(AtomicNodeType::Symbol) && expr_equal(expr, variable))
    return std::vector<Expression>{number(0), number(1)};
  if (expr.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expr) == 2 &&
      expr_equal(ast_arg_at(expr, 0), variable)) {
    const auto exp = ast_arg_at(expr, 1).try_rational();
    if (exp && exp->is_integer() && !exp->is_negative() && exp->numerator().fits_long_long() &&
        exp->numerator().to_long_long() <= static_cast<long long>(degree_cap)) {
      std::vector<Expression> coeffs(static_cast<std::size_t>(exp->numerator().to_long_long()) + 1,
                                     number(0));
      coeffs.back() = number(1);
      return coeffs;
    }
    return std::nullopt;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> total;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = expr_poly_coeffs(ast_arg_at(expr, i), variable, degree_cap);
      if (!part) return std::nullopt;
      if (total.size() < part->size()) total.resize(part->size(), number(0));
      for (std::size_t k = 0; k < part->size(); ++k) {
        const Expression sum = calc_detail::fold_exact(make_add({total[k], (*part)[k]}));
        if (sum.is_null()) return std::nullopt;
        total[k] = sum;
      }
    }
    return total;
  }
  if (expr.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> total{number(1)};
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = expr_poly_coeffs(ast_arg_at(expr, i), variable, degree_cap);
      if (!part) return std::nullopt;
      std::vector<Expression> product(total.size() + part->size(), number(0));
      for (std::size_t a = 0; a < total.size(); ++a) {
        for (std::size_t b = 0; b < part->size(); ++b) {
          const Expression term = calc_detail::fold_exact(make_mul({total[a], (*part)[b]}));
          if (term.is_null()) return std::nullopt;
          product[a + b] = calc_detail::fold_exact(make_add({product[a + b], term}));
          if (product[a + b].is_null()) return std::nullopt;
        }
      }
      total = std::move(product);
    }
    return total;
  }
  return std::nullopt;
}

/**
 * @details Remove coeficientes finais racionais zero de uma lista de coeficientes, mantendo ao menos um elemento.
 * @param coeffs coeficientes a aparar.
 * @return Cópia aparada de coeffs (sem mutar o argumento).
 */
std::vector<Expression> trim_coeffs(std::vector<Expression> coeffs) {
  while (coeffs.size() > 1) {
    if (const auto rat = coeffs.back().try_rational()) {
      if (rat->is_zero()) { coeffs.pop_back(); continue; }
    }
    break;
  }
  return coeffs;
}

/**
 * @details Divisao sintetica por (var − target): devolve os coeficientes do quociente somente se o RESTO dobra EXATAMENTE a zero (fold_exact + try_rational).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note Algebricamente exata: sem analise, sem palpite — o fator comum e provado pelo resto nulo.
 */
std::optional<std::vector<Expression>> divide_by_var_minus_target(
    const std::vector<Expression>& coeffs, const Expression& target) {
  const std::vector<Expression> c = trim_coeffs(coeffs);
  const std::size_t degree = c.empty() ? std::size_t{0} : c.size() - 1;
  if (degree < 1) return std::nullopt;   // constante: nao tem fator (var − target)
  std::vector<Expression> q(degree);
  q.back() = c.back();
  for (std::size_t j = degree - 1; j >= 1; --j) {
    const Expression step = calc_detail::fold_exact(make_mul({target, q[j]}));
    if (step.is_null()) return std::nullopt;
    q[j - 1] = calc_detail::fold_exact(make_add({c[j], step}));
    if (q[j - 1].is_null()) return std::nullopt;
  }
  const Expression remainder = calc_detail::fold_exact(
      make_add({c[0], calc_detail::fold_exact(make_mul({target, q[0]}))}));
  const auto rem_rat = remainder.try_rational();
  if (!rem_rat || !rem_rat->is_zero()) return std::nullopt;
  return trim_coeffs(std::move(q));
}

/**
 * @details Reconstrói uma expressão polinomial a partir de coeficientes ascendentes na variável, omitindo coeficientes zero.
 * @param coeffs coeficientes ascendentes.
 * @param variable variável.
 * @return Expressão polinomial, ou nullopt quando um coeficiente é nulo.
 */
std::optional<Expression> rebuild_poly(const std::vector<Expression>& coeffs,
                                       const Expression& variable) {
  const std::vector<Expression> c = trim_coeffs(coeffs);
  std::vector<Expression> terms;
  for (std::size_t k = 0; k < c.size(); ++k) {
    if (c[k].is_null()) return std::nullopt;
    if (const auto rat = c[k].try_rational(); rat && rat->is_zero()) continue;
    if (k == 0) {
      terms.push_back(c[k]);
    } else if (k == 1) {
      terms.push_back(calc_detail::fold_exact(make_mul({c[k], variable})));
    } else {
      terms.push_back(calc_detail::fold_exact(
          make_mul({c[k], make_pow(variable, number(static_cast<long long>(k)))})));
    }
  }
  if (terms.empty()) return number(0);
  return calc_detail::fold_exact(make_add(terms));
}

// --- [A.5/L-LIMITS B] Reagrupamento por grau de x com coeficientes-EXPRESSÃO -------
// O motor é univariado em x, mas os coeficientes podem ser expressões livres de x
// (c, d, pi, exp(a), ...). CanonPoly (MonoKey multivariado) já representa c*x^2 em
// Q[c, x], mas split_rat exige coeficientes Racionais — logo a rota racional o
// rejeita. Aqui o reagrupamento (expr_poly_coeffs, já usado pelo alvo simbólico)
// devolve coeficientes ascendentes em x como Expression, sem tocar CanonPoly:
//   * infinito: grau-vs-grau, como na rota canônica, mas com coeficientes
//     simbólicos — grau igual publica a razão dos líderes (sempre sound quando
//     o líder do denominador é decidivelmente não-nulo); grau menor publica 0;
//     grau maior publica ±∞ só com sinal decidível dos líderes;
//   * finito racional: continuidade por avaliação do polinômio reagrupado no
//     alvo, 0/0 por divisão sintética por (var − target) e polo por paridade
//     com sinais decidíveis dos valores no alvo.
// Sinal/zero INDECIDÍVEL (ex.: c, c+1, 2+c) recusa com causa nomeada
// (NotSupported) em vez de publicar um palpite: c==0 pode trocar o limite e
// o sinal de c decide ±∞. Assumptions do chamador não são consultados aqui
// (mesma disciplina documentada de limit(): a recusa é o canal, não uma
// inferência sobre hipóteses). DEC-13: nenhum 0^0 é dobrado nesta camada.

/**
 * @details Indica se algum coeficiente reagrupado não é racional literal.
 * @param coeffs coeficientes ascendentes em x.
 * @return True quando há coeficiente simbólico (expressão livre de x).
 */
bool symbolic_coeff_has_symbolic(const std::vector<Expression>& coeffs) {
  for (const Expression& coeff : coeffs)
    if (!coeff.try_rational()) return true;
  return false;
}

/**
 * @details Sinal decidível de um coeficiente: racional, pi/e, exp(u), potência de
 * expoente inteiro de base de sinal decidível e produtos. Qualquer outra forma
 * (símbolo, soma, expoente simbólico, Fn) é indecidível — nunca palpite.
 * @param expr coeficiente livre da variável do limite.
 * @return Sinal (-1, 0 ou 1), ou nullopt quando indecidível.
 */
std::optional<int> symbolic_coeff_sign(const Expression& expr) {
  return sign_of_expr(expr, SignMode::SymbolicCoeff);
}

/**
 * @details Avalia um polinômio reagrupado em um alvo racional exato (reconstrói e
 * substitui com fold_exact — a mesma dobra exata do restante do motor).
 * @param coeffs coeficientes ascendentes em x.
 * @param variable variável do polinômio.
 * @param target alvo racional.
 * @return Valor dobrado, ou nullopt quando a reconstrução/substituição falha.
 */
std::optional<Expression> eval_expr_poly_at(const std::vector<Expression>& coeffs,
                                            const Expression& variable, const Rational& target) {
  const auto rebuilt = rebuild_poly(coeffs, variable);
  if (!rebuilt) return std::nullopt;
  const Expression at = calc_detail::eval_at(*rebuilt, variable, canon_rat_expr(target));
  return at.is_null() ? std::nullopt : std::optional<Expression>{at};
}

/**
 * @details Divide num/den (split_num_den) e reagrupa cada lado por grau de x.
 * @param expression expressão a decompor.
 * @param variable variável do reagrupamento.
 * @return Coeficientes ascendentes (num, den), ou nullopt fora da classe ou
 * quando TODOS os coeficientes são racionais (rota canônica de split_rat).
 */
std::optional<std::pair<std::vector<Expression>, std::vector<Expression>>> split_expr_poly(
    const Expression& expression, const Expression& variable) {
  const auto [num, den] = split_num_den(expression);
  const auto num_coeffs = expr_poly_coeffs(num, variable, 32);
  const auto den_coeffs = expr_poly_coeffs(den, variable, 32);
  if (!num_coeffs || !den_coeffs) return std::nullopt;
  std::vector<Expression> num_sorted = trim_coeffs(*num_coeffs);
  std::vector<Expression> den_sorted = trim_coeffs(*den_coeffs);
  if (num_sorted.empty() || den_sorted.empty()) return std::nullopt;
  if (const auto den_rat = den_sorted.back().try_rational();
      den_sorted.size() == 1 && den_rat && den_rat->is_zero())
    return std::nullopt;  // denominador identicamente nulo: rota canônica (InvalidArgument)
  if (!symbolic_coeff_has_symbolic(num_sorted) && !symbolic_coeff_has_symbolic(den_sorted))
    return std::nullopt;  // coeficientes racionais: split_rat/pole_route, intactos
  return std::make_pair(std::move(num_sorted), std::move(den_sorted));
}

/**
 * @details Recusa nomeada da camada de coeficientes simbólicos: Unknown com
 * causa tipada (NotSupported), sem valor — sinal/zero indecidível não vira ±∞.
 * @return PointResult de recusa.
 */
PointResult symbolic_coeff_refusal() {
  PointResult result;
  result.status = LimitStatus::Unknown;
  result.failure = FailureKind::NotSupported;
  return result;
}

/**
 * @details Publica num_at/den_at dobrado quando publicável (livre da variável, sem
 * risco de domínio) — o mesmo portão de symbolic_continuity.
 * @param num_at valor do numerômio reagrupado no alvo.
 * @param den_at valor do denominador reagrupado no alvo.
 * @param variable variável do limite.
 * @return Valor publicável, ou nullopt (recusa do chamador, nunca palpite).
 */
std::optional<Expression> symbolic_coeff_ratio(const Expression& num_at, const Expression& den_at,
                                               const Expression& variable) {
  const Expression value =
      calc_detail::fold_exact(make_mul({num_at, make_pow(den_at, number(-1))}));
  if (value.is_null() || !publishable_value(value, variable)) return std::nullopt;
  return value;
}

/**
 * @details [A.5/L-LIMITS B] Limite finito racional com coeficientes simbólicos:
 * reagrupa num/den por grau de x e decide por continuidade, 0/0 sintético ou
 * polo de sinal decidível; sinal/zero indecidível recusa (NotSupported).
 * @param expression expressão (função racional em x com coeficientes de expressão).
 * @param variable variável do limite.
 * @param target alvo racional.
 * @param direction lateral do limite.
 * @return Resultado decidido/recusado, ou nullopt fora da classe (split_rat segue).
 */
std::optional<PointResult> symbolic_coeff_finite_limit(const Expression& expression,
                                                       const Expression& variable,
                                                       const Rational& target,
                                                       DirectionKind direction) {
  const auto parts = split_expr_poly(expression, variable);
  if (!parts) return std::nullopt;
  const auto& num_coeffs = parts->first;
  const auto& den_coeffs = parts->second;
  const auto num_at = eval_expr_poly_at(num_coeffs, variable, target);
  const auto den_at = eval_expr_poly_at(den_coeffs, variable, target);
  if (!num_at || !den_at) return std::nullopt;
  // Denominador decidivelmente não-nulo no alvo: continuidade por razão.
  if (const auto den_sign = symbolic_coeff_sign(*den_at); den_sign && *den_sign != 0) {
    if (const auto value = symbolic_coeff_ratio(*num_at, *den_at, variable)) {
      PointResult result;
      result.status = LimitStatus::Exists;
      result.value = *value;
      return result;
    }
    return symbolic_coeff_refusal();  // razão depende de den_at != 0 / risco de domínio
  }
  const auto den_rat = den_at->try_rational();
  if (!den_rat || !den_rat->is_zero()) return symbolic_coeff_refusal();  // den_at simbólico indecidível
  // Denominador some no alvo: 0/0 (num_at racional zero) ou polo (num_at não-zero).
  const auto num_rat = num_at->try_rational();
  if (num_rat && num_rat->is_zero()) {
    std::vector<Expression> cur_num = num_coeffs, cur_den = den_coeffs;
    for (int round = 0; round < 4; ++round) {
      const auto q_num = divide_by_var_minus_target(cur_num, canon_rat_expr(target));
      const auto q_den = divide_by_var_minus_target(cur_den, canon_rat_expr(target));
      if (!q_num || !q_den) return symbolic_coeff_refusal();
      cur_num = *q_num;
      cur_den = *q_den;
      const auto next_num = eval_expr_poly_at(cur_num, variable, target);
      const auto next_den = eval_expr_poly_at(cur_den, variable, target);
      if (!next_num || !next_den) return std::nullopt;
      if (const auto den_sign = symbolic_coeff_sign(*next_den); den_sign && *den_sign != 0) {
        if (const auto value = symbolic_coeff_ratio(*next_num, *next_den, variable)) {
          PointResult result;
          result.status = LimitStatus::Exists;
          result.value = *value;
          return result;
        }
        return symbolic_coeff_refusal();
      }
      const auto next_den_rat = next_den->try_rational();
      const auto next_num_rat = next_num->try_rational();
      if (next_den_rat && next_den_rat->is_zero() && next_num_rat && next_num_rat->is_zero())
        continue;  // ainda 0/0: multiplicidade maior
      return symbolic_coeff_refusal();  // polo com num/den simbólicos após cancelamento
    }
    return symbolic_coeff_refusal();  // multiplicidade acima do teto local
  }
  // Polo: remover todas as raízes (x − target) do denominador reagrupado.
  std::vector<Expression> cur_den = den_coeffs;
  int multiplicity = 0;
  while (true) {
    const auto den_value = eval_expr_poly_at(cur_den, variable, target);
    if (!den_value) return std::nullopt;
    if (const auto den_sign = symbolic_coeff_sign(*den_value); den_sign && *den_sign != 0) break;
    const auto den_value_rat = den_value->try_rational();
    if (!den_value_rat || !den_value_rat->is_zero()) return symbolic_coeff_refusal();
    const auto quotient = divide_by_var_minus_target(cur_den, canon_rat_expr(target));
    if (!quotient) return symbolic_coeff_refusal();
    cur_den = *quotient;
    if (++multiplicity > 4) return symbolic_coeff_refusal();
  }
  const auto den_rest_at = eval_expr_poly_at(cur_den, variable, target);
  if (!den_rest_at) return std::nullopt;
  const auto num_sign = symbolic_coeff_sign(*num_at);
  const auto den_sign = symbolic_coeff_sign(*den_rest_at);
  if (num_sign && den_sign && *num_sign != 0 && *den_sign != 0)
    return lateral_sign(*num_sign * *den_sign, multiplicity, direction);
  return symbolic_coeff_refusal();  // num_at ou resto do denominador: sinal/zero indecidível
}

/**
 * @details [A.5/L-LIMITS B] Limite em ±∞ com coeficientes simbólicos: grau-vs-grau
 * sobre os polinômios reagrupados (coeficientes como expressões livres de x).
 * @param expression expressão (função racional em x com coeficientes de expressão).
 * @param variable variável do limite.
 * @param kind alvo +∞ ou −∞.
 * @return Resultado decidido/recusado, ou nullopt fora da classe (split_rat segue).
 */
std::optional<PointResult> symbolic_coeff_infinite_limit(const Expression& expression,
                                                         const Expression& variable,
                                                         ExtendedKind kind) {
  const auto parts = split_expr_poly(expression, variable);
  if (!parts) return std::nullopt;
  const auto& num_coeffs = parts->first;
  const auto& den_coeffs = parts->second;
  const std::size_t degree_num = num_coeffs.size() - 1;
  const std::size_t degree_den = den_coeffs.size() - 1;
  // Líder do denominador decidivelmente não-nulo é pré-condição de dominância:
  // líder que pode ser zero (ex.: c) derruba o grau do denominador.
  const auto den_sign = symbolic_coeff_sign(den_coeffs.back());
  if (!den_sign || *den_sign == 0) return symbolic_coeff_refusal();
  if (degree_num < degree_den) {
    PointResult result;
    result.status = LimitStatus::Exists;
    result.value = number(0);
    return result;
  }
  if (degree_num == degree_den) {
    const Expression value = calc_detail::fold_exact(
        make_mul({num_coeffs.back(), make_pow(den_coeffs.back(), number(-1))}));
    if (value.is_null() || mentions_rootof_free(value, variable)) return std::nullopt;
    PointResult result;
    result.status = LimitStatus::Exists;
    result.value = value;
    return result;
  }
  // Grau maior: ±∞ pelo sinal dos líderes (e paridade do expoente líquido em −∞).
  const auto num_sign = symbolic_coeff_sign(num_coeffs.back());
  if (!num_sign || *num_sign == 0) return symbolic_coeff_refusal();
  int sign = *num_sign * *den_sign;
  if (kind == ExtendedKind::NegInfinity && (degree_num - degree_den) % 2 == 1) sign = -sign;
  PointResult result;
  result.status = LimitStatus::Exists;
  result.value = extreme_for(sign);
  return result;
}

/**
 * @details Avalia um limite em alvo finito simbólico por continuidade simbólica e 0/0 por divisão sintética por (var − target), até três cancelamentos.
 * @param expression expressão.
 * @param variable variável.
 * @param target alvo simbólico.
 * @param direction lateral (não decide polos aqui).
 * @param budget orçamento (não consumido nesta camada).
 * @param lhopital_depth profundidade atual de L'Hôpital.
 * @return Status e valor, ou Unknown quando a decisão não é provável.
 */
PointResult symbolic_finite_limit(const Expression& expression, const Expression& variable,
                                  const Expression& target, DirectionKind direction,
                                  CanonBudget& budget, int lhopital_depth) {
  (void)direction;   // lateral so decide polos racionais (finite_limit); aqui so continuidade/0/0
  (void)budget;
  PointResult result;
  if (target.is_null() || mentions_rootof_free(target, variable)) return result;   // alvo auto-referente
  // Camada 1: continuidade simbólica (substituição + fold_exact com guarda de denominador
  // e domínio). Denominador que some no alvo ⇒ 0/0 ou polo: nunca publicar aqui — vai para
  // a camada 2 (divisão) ou o L'Hôpital.
  if (const auto symbolic = symbolic_continuity(expression, variable, target)) {
    TRACE_STEP("limit/symbolic_continuity", expression, *symbolic,
               "alvo simbolico: substituicao + fold_exact dobrou sem risco de dominio");
    result.status = LimitStatus::Exists;
    result.value = *symbolic;
    return result;
  }
  // Camada 2: 0/0 por divisao sintetica por (var − target) em num e den, ate 3 vezes
  // (multiplicidade). cancel() nao extrai (var − target) com target atomo (√2, a): o gcd
  // trata o atomo como independente; aqui o fator comum e provado pelo resto nulo exato.
  Expression current = expression;
  for (int depth = 0; depth < 3; ++depth) {
    const auto [num, den] = split_num_den(current);
    const auto num_coeffs = expr_poly_coeffs(num, variable, 32);
    const auto den_coeffs = expr_poly_coeffs(den, variable, 32);
    if (!num_coeffs || !den_coeffs) break;   // nao-polimonial: L'Hôpital (camada 3)
    const auto q_num = divide_by_var_minus_target(*num_coeffs, target);
    const auto q_den = divide_by_var_minus_target(*den_coeffs, target);
    if (!q_num || !q_den) break;   // nao e 0/0 cancelavel por (var − target): L'Hôpital
    const auto next_num = rebuild_poly(*q_num, variable);
    const auto next_den = rebuild_poly(*q_den, variable);
    if (!next_num || !next_den) return result;
    current = calc_detail::fold_exact(make_mul({*next_num, make_pow(*next_den, number(-1))}));
    const Expression next = calc_detail::eval_at(current, variable, target);
    if (publishable_value(next, variable)) {
      TRACE_STEP("limit/symbolic_cancellation", expression, next,
                 "0/0 simbolico resolvido por divisao sintetica por (var − target)");
      result.status = LimitStatus::Exists;
      result.value = next;
      result.used_cancellation = true;
      return result;
    }
  }
  // Camada 3: L'Hôpital (0/0 transcendentais: (sin(x)−sin(a))/(x−a) → cos(a)).
  if (const auto lhopital = lhopital_symbolic(expression, variable, target, direction, budget,
                                              lhopital_depth))
    return *lhopital;
  return result;   // Unknown honesto: polo em alvo irracional exige Q(target), fora desta fatia
}

namespace {

/**
 * @details Suavidade estrutural para L'Hôpital: num/den sem Abs/Floor/Sign (derivada lateral indefinida em pontos de quebra — |x|/x em 0 não decide por L'Hôpital).
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 * @note RootOf é valor atômico: o polinômio interno não é descido.
 */
bool smooth_for_lhopital(const Expression& expr) {
  if (expr.is_null()) return false;
  if (expr.type() == identity_of(AlgebraicNodeType::RootOf)) return true;
  if (expr.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expr) == 1) {
    if (expr.fn_kind() == FnKind::Abs || expr.fn_kind() == FnKind::Floor ||
        expr.fn_kind() == FnKind::Sign)
      return false;
  }
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i)
    if (!smooth_for_lhopital(ast_arg_at(expr, i))) return false;
  return true;
}

/**
 * @details Some EXATAMENTE no alvo: eval_at dobra para racional zero.
 * @return True quando a condição descrita é satisfeita; False caso contrário.
 */
bool vanishes_at(const Expression& expr, const Expression& variable, const Expression& target) {
  const Expression at = calc_detail::eval_at(expr, variable, target);
  if (at.is_null()) return false;
  const auto rat = at.try_rational();
  return rat.has_value() && rat->is_zero();
}

/**
 * @details Transformação de L'Hôpital: 0/0 (num e den anulam no alvo) ⇒ razão num'/den' pelo
 * próprio motor de derivação. A recursão no limite do quociente fica no chamador.
 * nullopt = sem decisão (o chamador segue o pipeline: polo/grau/Unknown).
 * @return A expressão num'/den', ou std::nullopt quando fora do domínio descrito.
 * @note Pré-condições estruturais: suavidade (sem Abs/Floor/Sign) e derivadas computáveis. Se den'
 * também some no alvo, a recursão re-checa o 0/0 do cociente derivado (multiplicidade);
 * teto de 3 derivadas. O teorema exige diferenciabilidade num entorno — a suavidade
 * estrutural acima é o substituto conservador desta fatia (mesma postura de CPL-10).
 */
std::optional<Expression> lhopital_transform(const Expression& expression, const Expression& variable,
                                             const Expression& target, int depth) {
  if (depth >= 3) return std::nullopt;
  const auto [num, den] = split_num_den(expression);
  if (!vanishes_at(num, variable, target) || !vanishes_at(den, variable, target))
    return std::nullopt;   // L'Hôpital só para 0/0 (den == 1 nunca some ⇒ fora)
  // Num e den CONSTANTES idênticos a zero (0/0 em todo ponto): não é 0/0 removível —
  // é indeterminado em todo lugar; derivar dá 0/0 outra vez e o fold publicaria 0.
  if (calc_detail::free_of(num, variable) && calc_detail::free_of(den, variable))
    return std::nullopt;
  if (!smooth_for_lhopital(num) || !smooth_for_lhopital(den)) return std::nullopt;
  const Expression dnum = differentiate(num, variable);
  const Expression dden = differentiate(den, variable);
  if (dnum.is_null() || dden.is_null()) return std::nullopt;
  const Expression ratio = calc_detail::fold_exact(make_mul({dnum, make_pow(dden, number(-1))}));
  if (ratio.is_null()) return std::nullopt;
  TRACE_STEP("limit/lhopital", expression, ratio, "0/0: num'/den' pelo motor de derivação");
  return ratio;
}

}  // namespace

/**
 * @details Aplica L'Hôpital em alvo finito racional, recursando pelo limite finito do quociente das derivadas.
 * @param expression expressão.
 * @param variable variável.
 * @param target alvo racional.
 * @param direction lateral.
 * @param budget orçamento de canonização.
 * @param depth profundidade atual.
 * @return Resultado do limite, ou nullopt quando a regra não fecha.
 */
template <typename Target, typename NextLimit>
std::optional<PointResult> lhopital_dispatch(const Expression& expression, const Expression& variable,
                                             const Target& target, DirectionKind direction,
                                             CanonBudget& budget, int depth, NextLimit next_limit) {
  Expression target_expr;
  if constexpr (std::is_same_v<Target, Rational>) target_expr = canon_rat_expr(target);
  else target_expr = target;
  if (const auto ratio = lhopital_transform(expression, variable, target_expr, depth))
    return next_limit(*ratio, variable, target, direction, budget, depth + 1);
  return std::nullopt;
}

/**
 * @details Aplica L'Hôpital em alvo finito racional, recursando pelo limite finito do quociente das derivadas.
 */
std::optional<PointResult> lhopital_rational(const Expression& expression,
                                             const Expression& variable, const Rational& target,
                                             DirectionKind direction, CanonBudget& budget,
                                             int depth) {
  return lhopital_dispatch(expression, variable, target, direction, budget, depth, &finite_limit);
}

/**
 * @details Aplica L'Hôpital em alvo finito simbólico, recursando pelo limite simbólico do quociente das derivadas.
 */
std::optional<PointResult> lhopital_symbolic(const Expression& expression,
                                             const Expression& variable, const Expression& target,
                                             DirectionKind direction, CanonBudget& budget,
                                             int depth) {
  return lhopital_dispatch(expression, variable, target, direction, budget, depth,
                           &symbolic_finite_limit);
}

/**
 * @details Indica se uma fronteira representa −∞: Extended NegInfinity ou produto com exatamente um fator +∞ e produto racional −1.
 * @param bound fronteira examinada.
 * @return True somente para essas duas formas de −∞.
 */
bool is_negative_infinity_bound(const Expression& bound) {
  if (is_extended(bound)) return extended_kind_of(bound) == ExtendedKind::NegInfinity;
  if (bound.type() != identity_of(AlgebraicNodeType::Mul)) return false;
  std::vector<Expression> factors;
  canon_flatten(bound, identity_of(AlgebraicNodeType::Mul), factors);
  bool saw_infinity = false;
  Rational product(1);
  for (const Expression& factor : factors) {
    if (is_extended(factor) && extended_kind_of(factor) == ExtendedKind::PosInfinity) {
      if (saw_infinity) return false;
      saw_infinity = true;
      continue;
    }
    if (const auto literal = factor.try_rational()) {
      product = canon_rat_mul(product, *literal);
      continue;
    }
    return false;
  }
  return saw_infinity && product == Rational{-1};
}

// Declarado aqui (definição no fim do arquivo): detector sintático de oscilação.
bool oscillatory(const Expression& expression, const Expression& variable);

/**
 * @details Comparação de base FECHADA real com 0 e 1: +1 se b>1, -1 se 0<b<1, 0 se b==1, -2 se b==0, -3 se b<0; nullopt se indecidível (símbolos, Fn, bases compostas).
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 */
std::optional<int> constant_vs_zero_pow_one(const Expression& base) {
  if (const auto rat = base.try_rational()) {
    if (rat->is_zero()) return -2;
    if (rat->sign() < 0) return -3;
    if (*rat == Rational{1}) return 0;
    return *rat > Rational{1} ? 1 : -1;
  }
  if (is_constant_named(base, "pi") || is_constant_named(base, "e")) return 1;   // > 1
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2) {
    const auto exp = ast_arg_at(base, 1).try_rational();
    const auto b = ast_arg_at(base, 0).try_rational();
    if (!exp || !b || exp->is_negative() || b->is_negative()) return std::nullopt;
    if (b->is_zero()) {
      if (exp->is_zero()) return std::nullopt;   // 0^0 indeterminado
      return -2;   // 0^a = 0 para a>0
    }
    if (exp->is_zero()) return 0;   // b^0 = 1 (b != 0 aqui)
    return *b > Rational{1} ? 1 : -1;   // base>1^a>0 -> >1; base em (0,1) -> em (0,1)
  }
  return std::nullopt;
}

/**
 * @details Cauda de potência de base constante: b^{a·x+c} (a ≠ 0) em x→±∞.
 * @return Valor quando a forma é reconhecida; std::nullopt quando fora do domínio descrito.
 * @note O expoente diverge para +∞ ou −∞; b>1 cresce/decai, 0<b<1 decai/cresce, b==1 vale 1, b==0 vale 0/+∞.
 * b<0 recusa (não real para x real geral). Espelho de exponential_tail (Exp × Pow).
 */
std::optional<Expression> constant_base_power_tail(const Expression& expression,
                                                   const Expression& variable,
                                                   ExtendedKind kind) {
  if (expression.type() != identity_of(AlgebraicNodeType::Pow) || ast_arg_count(expression) != 2) return std::nullopt;
  // O parser gera '1/2' como mul(1, pow(2,-1)): dobra a base antes de comparar (1/2 -> 1/2).
  const Expression base = calc_detail::fold_exact(ast_arg_at(expression, 0));
  // Torre (b^e)^m com m racional: (b^e)^m = b^(e·m) (mesma identidade de fold_pow);
  // 1/2^x chega como pow(pow(2,x), -1) e vira 2^(-x). Um nível basta para o parser; se o
  // expoente combinado não for afim, affine_shape recusa abaixo.
  Expression exponent = ast_arg_at(expression, 1);
  Expression effective_base = base;
  if (base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2 && exponent.try_rational()) {
    effective_base = ast_arg_at(base, 0);
    exponent = make_mul({ast_arg_at(base, 1), exponent});
  }
  const auto cmp = constant_vs_zero_pow_one(calc_detail::fold_exact(effective_base));
  if (!cmp) return std::nullopt;
  const auto shape = calc_detail::affine_shape(exponent, variable);
  if (!shape || shape->slope.is_zero()) return std::nullopt;
  const int direction = kind == ExtendedKind::PosInfinity ? 1 : -1;
  const bool exponent_to_plus_inf = shape->slope.sign() * direction > 0;
  if (*cmp == 0) return number(1);   // 1^{...} = 1
  if (*cmp == -2) return exponent_to_plus_inf ? number(0) : positive_infinity();  // 0^{±∞}
  if (*cmp == -3) return std::nullopt;   // base negativa: não real em geral
  // b>1: expoente->+inf => +inf; ->-inf => 0.  0<b<1: o inverso.
  const bool grows = (*cmp == 1) == exponent_to_plus_inf;
  return grows ? positive_infinity() : number(0);
}

/**
 * @details [C-F04] Cauda de Gamma por recursão no argumento: lim gamma(z) via lim z.
 * @param expression nó Fn Gamma de um argumento.
 * @param variable variável.
 * @param kind alvo ±∞.
 * @return PointResult quando o limite do argumento decide a cauda; nullopt fora dela.
 * @note Dois subcasos, ambos provados pela recursão (nada de lookup de forma famosa):
 * (i) lim z = +∞ (afim, x², ...) -> Stirling: Gamma(z) ~ sqrt(2π) z^{z-1/2} e^{-z}
 * -> +∞, e para z >= 2 Gamma é crescente com Gamma(2) = 1, logo a faixa eventual
 * é (1, +∞) — publicado em accum_bounds. (ii) lim z = racional t -> special_value_rule
 * (gamma(3) = 2, meios-inteiros, ...); t fora da tabela (ex.: 1/3) devolve ausência.
 * lim z = -∞ atravessa os polos de Gamma em inteiros <= 0: ausência honesta, sem rota.
 */
std::optional<PointResult> gamma_limit_fn_tail(const Expression& expression,
                                            const Expression& variable, ExtendedKind kind) {
  if (expression.type() != identity_of(FunctionalNodeType::Fn) ||
      expression.fn_kind() != FnKind::Gamma || ast_arg_count(expression) != 1)
    return std::nullopt;
  CanonBudget local_budget{512};
  const PointResult inner =
      infinite_limit(ast_arg_at(expression, 0), variable, kind, local_budget);
  if (inner.status != LimitStatus::Exists || !inner.value.has_value()) return std::nullopt;
  if (is_extended(*inner.value)) {
    if (extended_kind_of(*inner.value) != ExtendedKind::PosInfinity) return std::nullopt;
    PointResult result;
    result.status = LimitStatus::Exists;
    result.value = positive_infinity();
    result.accum_bounds = std::pair{number(1), positive_infinity()};   // [C-F04] Stirling
    return result;
  }
  if (const auto target = inner.value->try_rational()) {
    if (const auto folded =
            special_value_rule(make_fn(FnKind::Gamma, {canon_rat_expr(*target)})))
      if (folded->type() != identity_of(FunctionalNodeType::Fn)) {
        PointResult result;
        result.status = LimitStatus::Exists;
        result.value = *folded;
        return result;
      }
  }
  return std::nullopt;
}

/**
 * @details [C-F04] Oscilação sin/cos em ±∞: argumento diverge para ±∞ -> Bounded com faixa exata.
 * @param expression nó Fn Sin/Cos de um argumento.
 * @param variable variável.
 * @param kind alvo ±∞.
 * @return PointResult Bounded com accum_bounds (-1, 1) quando o argumento diverge para ±∞; nullopt caso contrário.
 * @note `oscillatory()` só detecta argumento com potência negativa (semântica de alvo
 * FINITO: sin(1/x) em 0). Em ±∞, todo argumento divergente oscila — a recursão em
 * infinite_limit(argument) decide a divergência (x, x², 2x, ...), sem lookup de forma.
 * Argumento -> finito já foi decidido pela composição; argumento -> ±∞ é exatamente
 * a fronteira onde sin/cos não têm limite único mas têm faixa provada [-1, 1].
 */
std::optional<PointResult> trig_infinite_fn_bounded(const Expression& expression,
                                                 const Expression& variable, ExtendedKind kind) {
  if (expression.type() != identity_of(FunctionalNodeType::Fn) ||
      (expression.fn_kind() != FnKind::Sin && expression.fn_kind() != FnKind::Cos) ||
      ast_arg_count(expression) != 1)
    return std::nullopt;
  CanonBudget local_budget{512};
  const PointResult inner =
      infinite_limit(ast_arg_at(expression, 0), variable, kind, local_budget);
  if (inner.status != LimitStatus::Exists || !inner.value.has_value() ||
      !is_extended(*inner.value) ||
      (extended_kind_of(*inner.value) != ExtendedKind::PosInfinity &&
       extended_kind_of(*inner.value) != ExtendedKind::NegInfinity))
    return std::nullopt;
  PointResult result;
  result.status = LimitStatus::Bounded;
  result.accum_bounds = std::pair{number(-1), number(1)};
  return result;
}

// Caudas de std::optional<Expression> decididas em ordem fixa: o primeiro *_tail que
// retorna um valor vence (mesma precedência histórica). gamma (PointResult, com
// accum_bounds) e composite (recebe CanonBudget&) ficam fora desta tabela.
using TailFn = std::optional<Expression>(*)(const Expression&, const Expression&, ExtendedKind);
struct TailStrategy {
  TailFn evaluate;
  const char* trace;
  const char* description;
  bool affine = false;  // entrada única: affine_tail_once (ArcTan/Erf/Ei/Si)
};
constexpr TailStrategy tail_strategies[] = {
    {exponential_tail, "limit/exp_tail",
     "cauda exponencial: e^{a.x+b} em +-inf vale 0 (expoente->-inf) ou +inf (expoente->+inf)"},
    {constant_base_power_tail, "limit/pow_tail",
     "cauda de potência de base constante: b^{a.x+c} em +-inf por comparação de b com 0/1"},
    {nullptr, "", "", true},  // affine_tail_once: ArcTan/Erf/Ei/Si (antes do log)
    {log_tail, "limit/log_tail",
     "cauda log: c·log(a.x+b) com argumento afim crescente em +inf diverge para +inf"},
    {log_combination_add_tail, "limit/log_combination",
     "combinacao de logs: grau ponderado decide +inf/-inf/0 (cancelamento de log(1+x) vs log(x^2))"},
    {log_power_ratio_tail, "limit/log_power_ratio",
     "dominancia log-vs-potencia: log^k(x)/x^m -> 0 (m > 0)"},
};

PointResult infinite_limit(const Expression& expression, const Expression& variable,
                           ExtendedKind kind, CanonBudget& budget) {
  PointResult result;
  // Livre da variável: o limite é a própria expressão (constante em x) — sem isto,
  // e^{−x²} em y (fator livre do estágio interno iterado) caía em Unknown.
  // Mas só publica se publicável: log(-1), Beta(-1,2) etc. não são valores reais (mesma
  // guarda domain_hazard_free/publishable_value dos alvos finitos); fora dela, Unknown.
  if (calc_detail::free_of(expression, variable)) {
    if (!publishable_value(expression, variable)) return result;
    result.status = LimitStatus::Exists;
    result.value = expression;
    return result;
  }
  // |u| em ±∞: lim |u| = |lim u| — argumento → ±∞ dá +∞; argumento → racional r dá |r|.
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && expression.fn_kind() == FnKind::Abs &&
      ast_arg_count(expression) == 1) {
    CanonBudget local_budget{512};
    const PointResult inner = infinite_limit(ast_arg_at(expression, 0), variable, kind, local_budget);
    if (inner.status == LimitStatus::Exists && inner.value) {
      if (is_extended(*inner.value)) {
        result.status = LimitStatus::Exists;
        result.value = positive_infinity();
        return result;
      }
      if (const auto rat = inner.value->try_rational()) {
        result.status = LimitStatus::Exists;
        result.value = canon_rat_expr(rat->sign() < 0 ? canon_rat_neg(*rat) : *rat);
        return result;
      }
    }
    if (inner.status == LimitStatus::DoesNotExist) {
      result.status = LimitStatus::DoesNotExist;
      return result;
    }
  }
  // [COMPOSIÇÃO] lim f(g(x)) = f(lim g(x)) quando lim g(x) é FINITO exato: avalia
  // f(L) por fold_exact e só publica se a dobra decide (nó não-Fn). L fora de pontos
  // notáveis, f fora do domínio ou dobra não-conclusiva => ausência honesta (nunca f(L)
  // nu). Fecha erf(exp(-x)) -> erf(0) = 0, sin(1/x) -> 0, sqrt(exp(-x)) -> 0 em ±inf,
  // que caíam em Unknown/Bounded sem esta regra.
  if (expression.type() == identity_of(FunctionalNodeType::Fn) && ast_arg_count(expression) == 1) {
    CanonBudget local_budget{512};
    const PointResult inner =
        infinite_limit(ast_arg_at(expression, 0), variable, kind, local_budget);
    if (inner.status == LimitStatus::Exists && inner.value.has_value() &&
        !is_extended(*inner.value)) {
      const Expression folded =
          calc_detail::fold_exact(make_fn(expression.fn_kind(), {*inner.value}));
      if (folded.type() != identity_of(FunctionalNodeType::Fn)) {
        result.status = LimitStatus::Exists;
        result.value = folded;
        TRACE_STEP("limit/composition", expression, folded,
                   "composicao: lim f(g(x)) = f(lim g(x)) com lim g(x) finito exato");
        return result;
      }
    }
  }
  // [C-F04] sin/cos com argumento divergente em ±∞: Bounded com faixa exata.
  // Vem DEPOIS da composição (argumento -> finito decide o valor) e antes do
  // detector `oscillatory()` (que só cobre argumento com potência negativa).
  if (const auto trig_bounded = trig_infinite_fn_bounded(expression, variable, kind)) {
    result = *trig_bounded;
    TRACE_STEP("limit/trig_bounded", expression, Expression(),
               "sin/cos com argumento -> +-inf: oscilacao sem limite unico, faixa (-1, 1) provada");
    return result;
  }
  // Oscilação genuína (argumento ilimitado, ex.: sin(x), sin(x^2)): Bounded. Fica DEPOIS
  // da composição, que decide os casos de argumento limitado (sin(1/x) -> 0).
  if (oscillatory(expression, variable)) {
    result.status = LimitStatus::Bounded;
    // [C-F04] sin/cos: faixa exata [-1, 1] provada — acumulação publicada, status intacto.
    result.accum_bounds = std::pair{number(-1), number(1)};
    return result;
  }
  // [C-F04] cauda de Gamma (Stirling / valor exato em racional): recursão no
  // argumento; a composição genérica acima não cobre Gamma porque fold_exact
  // não avalia gamma(t) nem Gamma(+∞) (tabela extended_fn_value sem Gamma).
  if (const auto gamma_tail = gamma_limit_fn_tail(expression, variable, kind)) {
    result = *gamma_tail;
    TRACE_STEP("limit/gamma_tail", expression, *result.value,
               "cauda Gamma: lim do argumento decide (Stirling -> +inf com faixa (1,+inf); racional -> valor exato)");
    return result;
  }
  // Caudas em ordem fixa (ver tail_strategies acima): exponencial, potência de base
  // constante, arctan [DEC-34-R1], log, erf, Ei, Si, combinação de logs e razão
  // log/potência. As regras detalhadas (domínios, gates de ausência) vivem nos *_tail.
  for (const TailStrategy& strategy : tail_strategies) {
    if (strategy.affine) {
      if (const auto hit = affine_tail_once(expression, variable, kind)) {
        result.status = LimitStatus::Exists;
        result.value = hit->value;
        TRACE_STEP(hit->trace, expression, hit->value, hit->description);
        return result;
      }
      continue;
    }
    if (const auto value = strategy.evaluate(expression, variable, kind)) {
      result.status = LimitStatus::Exists;
      result.value = *value;
      TRACE_STEP(strategy.trace, expression, *value, strategy.description);
      return result;
    }
  }
  if (const auto composite = composite_tail(expression, variable, kind, budget)) {
    result.status = LimitStatus::Exists;
    result.value = *composite;
    TRACE_STEP("limit/composite_tail", expression, *composite,
               "cauda composta: soma/produto/potência racional decididos pela recursão nas partes");
    return result;
  }
  // [A.5/L-LIMITS B] Coeficientes simbólicos em ±∞: reagrupar num/den por grau
  // de x (coeficientes como expressões). Só age sobre formas que split_rat
  // rejeita; coeficientes racionais seguem a rota grau-vs-grau abaixo, intacta.
  if (const auto symbolic_coeff = symbolic_coeff_infinite_limit(expression, variable, kind))
    return *symbolic_coeff;
  auto parts = split_rat(expression, variable, budget);
  const auto key = canon_atom_key(variable, budget);
  if (!parts || !key || canon_is_zero(parts->den)) {
    if (parts && key && canon_is_zero(parts->den)) result.failure = FailureKind::InvalidArgument;
    return result;
  }
  if (canon_is_zero(parts->num)) {
    result.status = LimitStatus::Exists;
    result.value = number(0);
    return result;
  }
  const int deg_num = up_degree(parts->num), deg_den = up_degree(parts->den);
  if (deg_num < deg_den) {
    result.status = LimitStatus::Exists;
    result.value = number(0);
    return result;
  }
  const Rational lc_num = leading_coefficient(parts->num, atom_intern(*key), deg_num);
  const Rational lc_den = leading_coefficient(parts->den, atom_intern(*key), deg_den);
  const auto ratio = canon_rat_div(lc_num, lc_den);
  if (!ratio) return result;
  int sign = lc_num.sign() * lc_den.sign();
  const bool neg_target = kind == ExtendedKind::NegInfinity;
  if (neg_target && (deg_num - deg_den) % 2 != 0) sign = -sign;
  TRACE_STEP("limit/infinite_degree", expression, Expression(),
             std::string("grau-vs-grau: ") + std::to_string(deg_num) + " vs " +
                 std::to_string(deg_den) + " com coeficientes dominantes -> " +
                 (deg_num < deg_den ? "0" : deg_num > deg_den ? "±infinito"
                                                              : "razao dos lideres"));
  result.status = LimitStatus::Exists;
  result.value = deg_num > deg_den ? extreme_for(sign) : canon_rat_expr(*ratio);
  return result;
}

/**
 * @details Avalia a cauda de uma combinação de logs em +∞ pelo grau ponderado Σ c_i·deg(p_i), exigindo líderes unitários quando o grau ponderado é zero.
 * @param expression expressão.
 * @param variable variável.
 * @param kind +∞ (único alvo desta fatia).
 * @return ±∞ ou valor finito das demais parcelas, ou nullopt fora da classe.
 */
std::optional<Expression> log_combination_add_tail(const Expression& expression,
                                               const Expression& variable, ExtendedKind kind) {
  if (kind != ExtendedKind::PosInfinity) return std::nullopt;
  if (expression.type() != identity_of(AlgebraicNodeType::Add)) return std::nullopt;
  std::vector<Expression> terms;
  canon_flatten(expression, identity_of(AlgebraicNodeType::Add), terms);
  if (terms.size() < 2u) return std::nullopt;
  Rational weighted_degree{0};
  bool saw_log = false;
  bool all_leading_one = true;
  std::vector<Expression> others;
  for (const Expression& term : terms) {
    if (const auto log_term = is_log_term(term, variable)) {
      saw_log = true;
      weighted_degree = canon_rat_add(weighted_degree,
                                      canon_rat_mul(log_term->coeff,
                                                    Rational{static_cast<long long>(
                                                        log_term->poly.size() - 1)}));
      if (!log_term->poly.empty() && log_term->poly.back() != Rational{1})
        all_leading_one = false;
      continue;
    }
    others.push_back(term);
  }
  if (!saw_log) return std::nullopt;
  CanonBudget local_budget{512};
  if (weighted_degree.sign() > 0) {
    // Combinacao -> +inf: so vale se nenhum termo restante diverge para -inf.
    for (const Expression& other : others) {
      const PointResult part = infinite_limit(other, variable, kind, local_budget);
      if (part.status != LimitStatus::Exists || !part.value.has_value()) return std::nullopt;
      if (is_extended(*part.value) && extended_kind_of(*part.value) == ExtendedKind::NegInfinity)
        return std::nullopt;
    }
    return positive_infinity();
  }
  if (weighted_degree.sign() < 0) {
    for (const Expression& other : others) {
      const PointResult part = infinite_limit(other, variable, kind, local_budget);
      if (part.status != LimitStatus::Exists || !part.value.has_value()) return std::nullopt;
      if (is_extended(*part.value) && extended_kind_of(*part.value) == ExtendedKind::PosInfinity)
        return std::nullopt;
    }
    return negative_infinity();
  }
  if (!all_leading_one) return std::nullopt;
  // Combinacao -> 0: o limite e o dos termos restantes (todos finitos).
  std::vector<Expression> other_limits;
  for (const Expression& other : others) {
    const PointResult part = infinite_limit(other, variable, kind, local_budget);
    if (part.status != LimitStatus::Exists || !part.value.has_value() || is_extended(*part.value))
      return std::nullopt;
    other_limits.push_back(*part.value);
  }
  if (other_limits.empty()) return number(0);
  return calc_detail::fold_exact(make_add(other_limits));
}

/**
 * @details Avalia a cauda composta de uma soma, produto ou potência em ±∞ a partir dos limites das partes, com regra de sinal e ∞·0 recusado.
 * @param expression expressão.
 * @param variable variável.
 * @param kind +∞ ou −∞.
 * @param budget orçamento de canonização.
 * @return Valor limite composto, ou nullopt quando alguma parte ou sinal não é decidível.
 */
std::optional<Expression> composite_tail(const Expression& expression, const Expression& variable,
                                         ExtendedKind kind, CanonBudget& budget) {
  if (expression.type() == identity_of(AlgebraicNodeType::Add)) {
    std::vector<Expression> terms;
    canon_flatten(expression, identity_of(AlgebraicNodeType::Add), terms);
    if (terms.size() < 2u) return std::nullopt;
    std::vector<Expression> limits;
    for (const Expression& term : terms) {
      const PointResult part = infinite_limit(term, variable, kind, budget);
      if (part.status != LimitStatus::Exists || !part.value.has_value())
        return std::nullopt;
      limits.push_back(*part.value);
    }
    ExtendedKind infinity_kind = ExtendedKind::Indeterminate;
    for (const Expression& limit_value : limits) {
      if (is_extended(limit_value)) {
        const ExtendedKind this_kind = extended_kind_of(limit_value);
        if (this_kind != ExtendedKind::PosInfinity && this_kind != ExtendedKind::NegInfinity)
          return std::nullopt;
        if (infinity_kind == ExtendedKind::Indeterminate) {
          infinity_kind = this_kind;
        } else if (infinity_kind != this_kind) {
          return std::nullopt;   // +∞ e −∞ na soma: dominância não decidida aqui
        }
      }
    }
    if (infinity_kind != ExtendedKind::Indeterminate)
      return infinity_kind == ExtendedKind::PosInfinity ? positive_infinity()
                                                        : negative_infinity();
    return calc_detail::fold_exact(make_add(limits));
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Mul)) {
    std::vector<Expression> factors;
    canon_flatten(expression, identity_of(AlgebraicNodeType::Mul), factors);
    if (factors.size() < 2u) return std::nullopt;
    std::vector<Expression> limits;
    for (const Expression& factor : factors) {
      const PointResult part = infinite_limit(factor, variable, kind, budget);
      if (part.status != LimitStatus::Exists || !part.value.has_value())
        return std::nullopt;
      limits.push_back(*part.value);
    }
    bool any_infinite = false;
    for (const Expression& limit_value : limits)
      if (is_extended(limit_value)) any_infinite = true;
    if (!any_infinite) return calc_detail::fold_exact(make_mul(limits));
    // Com infinito presente só o SINAL importa: racionais pelo sign; constantes positivas
    // conhecidas (π, e, potências) valem +1; qualquer outro finito não-racional é indecidível.
    int sign = 1;
    bool any_zero = false;
    for (const Expression& limit_value : limits) {
      if (is_extended(limit_value)) {
        const ExtendedKind this_kind = extended_kind_of(limit_value);
        if (this_kind != ExtendedKind::PosInfinity && this_kind != ExtendedKind::NegInfinity)
          return std::nullopt;
        if (this_kind == ExtendedKind::NegInfinity) sign = -sign;
      } else if (const auto literal = limit_value.try_rational()) {
        if (literal->is_zero()) {
          any_zero = true;
        } else if (literal->sign() < 0) {
          sign = -sign;
        }
      } else if (known_positive_pow_constant(limit_value)) {
        continue;
      } else {
        return std::nullopt;   // fator finito de sinal não decidível: ausência honesta
      }
    }
    if (any_zero) return std::nullopt;   // ∞·0: indeterminado
    return sign > 0 ? positive_infinity() : negative_infinity();
  }
  if (expression.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(expression) == 2) {
    const auto exponent = ast_arg_at(expression, 1).try_rational();
    if (!exponent || !exponent->is_integer()) return std::nullopt;
    const PointResult base = infinite_limit(ast_arg_at(expression, 0), variable, kind, budget);
    if (base.status != LimitStatus::Exists || !base.value.has_value())
      return std::nullopt;
    if (is_extended(*base.value)) {
      const ExtendedKind base_kind = extended_kind_of(*base.value);
      if (base_kind != ExtendedKind::PosInfinity && base_kind != ExtendedKind::NegInfinity)
        return std::nullopt;
      if (exponent->is_zero()) return number(1);   // (±∞)^0 = 1 (mesma convenção de fold_pow)
      if (exponent->is_negative()) return number(0);   // (±∞)^(-k) → 0
      if (base_kind == ExtendedKind::PosInfinity) return positive_infinity();
      // (−∞)^k: par → +∞, ímpar → −∞ (expoente gigante sem paridade decidida: ausência)
      if (!exponent->numerator().fits_long_long()) return std::nullopt;
      return exponent->numerator().to_long_long() % 2 == 0 ? positive_infinity()
                                                           : negative_infinity();
    }
    if (const auto base_rational = base.value->try_rational()) {
      if (base_rational->is_zero()) return std::nullopt;   // 0^(±k): direção não decidida
      return calc_detail::fold_exact(make_pow(*base.value, ast_arg_at(expression, 1)));
    }
    return std::nullopt;
  }
  return std::nullopt;
}

bool oscillatory(const Expression& expression, const Expression& variable) {
  if (expression.fn_kind() != FnKind::Sin && expression.fn_kind() != FnKind::Cos)
    return false;
  if (ast_arg_count(expression) != 1) return false;
  return mentions(ast_arg_at(expression, 0), variable) &&
         has_unbounded_pow_factor(ast_arg_at(expression, 0), variable);
}

}  // namespace limit_detail
}  // namespace symmath
