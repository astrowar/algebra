// Equivalência matemática por CANONALIZAÇÃO REAL: equivalent(l,r) ⟺ canônico(l - r) == 0.
// O normalizador polinomial é privado ao core-integrity (core/poly_canon.hpp) e não
// depende de src/algebra — a direção de dependência do core nunca sobe. Formas fora do domínio
// polinomial caem de volta para a igualdade estrutural e devolvem false quando não há prova:
// ausência ≠ palpite (D3).
#include "symmath/core/equivalence.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "internal/rat_detail.hpp"   // detail::literal_rational_of (dono único, R1/SC-41)
#include "internal/trig_identities.hpp"
#include "numeric/num_detail.hpp"   // num_detail::exact_power/exact_rational_power (dono da exatidão)
#include "symmath/core/constants.hpp"   // imaginary_unit, is_constant_named

#include <cmath>
#include <cstdint>
#include <cstring>

namespace symmath {

namespace {

/**
 * @details Compara dois racionais exatamente.
 * @param left Primeiro racional.
 * @param right Segundo racional.
 * @return -1, 0 ou +1.
 */
int compare_rational(const Rational& left, const Rational& right) {
  if (left < right) return -1;
  if (right < left) return 1;
  return 0;
}

/**
 * @details Testa se as árvores cabem no orçamento de trabalho.
 * @param left Primeira árvore.
 * @param right Segunda árvore.
 * @param max_nodes Limite de nós por árvore.
 * @return true quando ambas têm no máximo max_nodes nós.
 */
bool within_work_budget(const Expression& left, const Expression& right, std::size_t max_nodes) {
  return count_nodes(left) <= max_nodes && count_nodes(right) <= max_nodes;
}

// Prova por diferença: canonicaliza os dois lados e verifica se l - r é identicamente nulo.
// Qualquer lado não polynomializável (divisões, aproximados, operadores...) resulta em false:
// "não provado" é a única resposta honesta disponível nesta API booleana.
// --- [A2/A5] Dobra de potências literais exatas no pré-passo de equivalent ---------------------
// O normalizador polinomial trata expoente fracionário como ÁTOMO opaco, logo sqrt(4) e 2 não
// colidem sem uma dobra prévia. Aqui dobra-se o que num_detail PROVA: base/expoente racionais
// (expoente na forma do parser mul(1, pow(2,-1)) é lido como racional literal). Base NEGATIVA
// usa o RAMO PRINCIPAL (Log(-|b|) = ln|b| + iπ): só publica quando a raiz de |base| é racional
// exata E o ângulo (expoente·π) cai em múltiplo de π/2 (cos/sin racionais) — ex.: (-1)^(1/2)=I,
// (-4)^(1/2)=2I, (-1)^(-1/2)=-I. Ângulo fora da grade (ex.: (-8)^(1/3) = 1 + i√3) permanece
// ausência honesta. exp(I·c·π) principal segue a mesma grade: exp(I·π/2)=I, exp(I·π)=-1.

/**
 * @details Reduz um coeficiente racional módulo 2 por aritmética exata.
 * @param c Coeficiente consultado.
 * @return Resíduo em [0, 2).
 */
Rational angle_residue_mod2(const Rational& c) {
  const Integer num = c.numerator();
  const Integer den = c.denominator();
  const Integer two_den = den * Integer{2};
  Integer k = num.is_negative() ? -((-num + two_den - Integer{1}) / two_den) : num / two_den;
  return canon_rat_add(c, canon_rat_mul(Rational{-1}, Rational(k * Integer{2}, Integer{1})));
}

/**
 * @details Retorna (cos, sin) de um ângulo múltiplo de π/2.
 * @param c Coeficiente do ângulo, em unidades de π.
 * @return Par (cos, sin) racional quando está na grade; nullopt fora dela.
 */
std::optional<std::pair<Rational, Rational>> half_pi_cos_sin(const Rational& c) {
  const Rational residue = angle_residue_mod2(c);
  if (residue.is_zero()) return std::make_pair(Rational{1}, Rational{0});
  if (residue == Rational{1, 2}) return std::make_pair(Rational{0}, Rational{1});
  if (residue == Rational{1}) return std::make_pair(Rational{-1}, Rational{0});
  if (residue == Rational{3, 2}) return std::make_pair(Rational{0}, Rational{-1});
  return std::nullopt;
}

/**
 * @details Monta um valor complexo canônico a partir de partes racionais.
 * @param re Parte real.
 * @param im Parte imaginária.
 * @return Racional quando imaginária é zero; unidade ou complexo quando não é.
 */
Expression normalized_complex_value(const Rational& re, const Rational& im) {
  if (im.is_zero()) return canon_rat_expr(re);
  if (re.is_zero()) {
    if (im.is_one()) return imaginary_unit();
    return make_mul({canon_rat_expr(im), imaginary_unit()});
  }
  return complex_number(canon_rat_expr(re), canon_rat_expr(im));
}

/**
 * @details Dobra potências literais exatas e exp(I·c·π) na grade múltipla de π/2.
 * @param expr Expressão examinada recursivamente.
 * @return Forma dobrada quando provável; a própria expressão quando não há prova.
 */
Expression fold_principal_powers(const Expression& expr) {
  if (expr.is_null() || ast_arg_count(expr) == 0) return expr;
  std::vector<Expression> children;
  children.reserve(ast_arg_count(expr));
  bool changed = false;
  for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
    const Expression child = ast_arg_at(expr, i);
    const Expression folded = fold_principal_powers(child);
    if (!folded.is_null() && folded != child) changed = true;
    children.push_back(folded.is_null() ? child : folded);
  }
  Expression rebuilt = changed ? Expression(rebuild_node(expr, children, "fold_principal"))
                               : expr;
  // Switch por família -> subtipo (Pow e Fn são os únicos ramos com regra).
  switch (rebuilt.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(rebuilt.type().subtype)) {
        case AlgebraicNodeType::Pow:
          if (ast_arg_count(rebuilt) == 2) {
    const auto base = detail::literal_rational_of(ast_arg_at(rebuilt, 0));
    const auto power = detail::literal_rational_of(ast_arg_at(rebuilt, 1));
    if (base && power && base->is_zero() && power->is_zero()) return rebuilt;   // 0^0: DEC-09
    if (base && power && power->is_integer() && power->numerator().fits_long_long())
      if (const auto value = num_detail::exact_power(*base, power->numerator().to_long_long()))
        return canon_rat_expr(*value);
    if (base && power && base->sign() >= 0)
      if (const auto value = num_detail::exact_rational_power(*base, *power))
        return canon_rat_expr(*value);
    if (base && power && base->sign() < 0) {
      const Rational magnitude = canon_rat_neg(*base);
      if (const auto root = num_detail::exact_rational_power(magnitude, *power)) {
        if (const auto cs = half_pi_cos_sin(*power))
          return normalized_complex_value(canon_rat_mul(*root, cs->first),
                                          canon_rat_mul(*root, cs->second));
      }
    }
    return rebuilt;
          }
          break;
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(rebuilt.type().subtype)) {
        case FunctionalNodeType::Fn:
          if (rebuilt.fn_kind() == FnKind::Exp && ast_arg_count(rebuilt) == 1) {
    const Expression arg = ast_arg_at(rebuilt, 0);
    std::vector<Expression> factors;
    if (arg.type() == identity_of(AlgebraicNodeType::Mul)) canon_flatten(arg, identity_of(AlgebraicNodeType::Mul), factors);
    else factors.push_back(arg);
    Rational coefficient{1};
    bool saw_i = false;
    bool saw_pi = false;
    bool ok = !factors.empty();
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) { saw_i = true; continue; }
      if (is_constant_named(factor, "pi")) { saw_pi = true; continue; }
      if (const auto literal = detail::literal_rational_of(factor)) {
        coefficient = canon_rat_mul(coefficient, *literal);
        continue;
      }
      ok = false;
      break;
    }
    // REVIEW(defect)[confirmed]: exp(I*I*pi) and exp(I*pi*pi) -> coefficient 1, half-pi grid gives -1; expected absence (values exp(-pi), exp(I*pi^2)), repeated I/pi factors must not count once.
    if (ok && saw_i && saw_pi && !coefficient.is_zero())
      if (const auto cs = half_pi_cos_sin(coefficient))
        return normalized_complex_value(cs->first, cs->second);
          }
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
    case NodeFamily::Numeric:
    case NodeFamily::Evaluation:
    case NodeFamily::Structural:
    case NodeFamily::Calculus:
    case NodeFamily::LinearAlgebra:
    case NodeFamily::Logic:
    case NodeFamily::Quantum:
    case NodeFamily::Count: break;
  }
  return rebuilt;
}

/**
 * @details Prova equivalência pela canonicização polinomial da diferença.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @param query Hipóteses e orçamento.
 * @return true apenas quando a diferença canônica é identicamente nula.
 */
bool polynomial_equivalence(const Expression& left, const Expression& right,
                            const EquivalenceQuery& query) {
  CanonBudget budget{query.max_nodes};
  const auto lhs = canon_polynomial(left, query.assumptions, budget);
  if (!lhs) return false;
  const auto rhs = canon_polynomial(right, query.assumptions, budget);
  if (!rhs) return false;
  return canon_is_zero(canon_poly_sub(*lhs, *rhs));
}

/**
 * @details Prova equivalência por identidades transcendentais do catálogo.
 * @param left Primeira expressão.
 * @param right Segunda expressão.
 * @param query Hipóteses e orçamento.
 * @return true apenas quando uma identidade prova a diferença nula.
 */
bool transcendental_equivalence(const Expression& left, const Expression& right,
                                const EquivalenceQuery& query) {
  if (!has_identity_surface(left) && !has_identity_surface(right)) return false;
  CanonBudget budget{query.max_nodes};
  return trig_id_equal(left, right, query.assumptions, budget);
}

}  // namespace

bool equivalent(const Expression& left, const Expression& right) {
  return equivalent(left, right, EquivalenceQuery{});
}

bool equivalent(const Expression& left, const Expression& right, const Assumptions& assumptions) {
  return equivalent(left, right, EquivalenceQuery{assumptions, 4096});
}

// DEC-13 (0^0 indeterminado): presença de Pow(0,0) em qualquer subárvore.
namespace {
bool contains_zero_pow_zero(const Expression& e) {
  if (e.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(e) == 2) {
    const auto b = ast_arg_at(e, 0).try_rational();
    const auto ex = ast_arg_at(e, 1).try_rational();
    if (b && ex && b->is_zero() && ex->is_zero()) return true;
  }
  for (std::size_t i = 0; i < ast_arg_count(e); ++i)
    if (contains_zero_pow_zero(ast_arg_at(e, i))) return true;
  return false;
}
}  // namespace

bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
  // REVIEW(contract)[confirmed]: equivalent(Expression(), Expression()) -> true via expr_equal before the null guard; expected false (no proof for null input).
  if (expr_equal(left, right)) return true;          // identidade estrutural já é prova
  if (left.is_null() || right.is_null()) return false;
  if (!within_work_budget(left, right, query.max_nodes)) return false;
  // [A2/A5] Pré-dobra de potências literais exatas (incl. ramo principal complexo) — o
  // normalizador trata expoente fracionário como átomo opaco e jamais colidiria sqrt(4) com 2.
  const Expression folded_left = fold_principal_powers(left);
  const Expression folded_right = fold_principal_powers(right);
  if (expr_equal(folded_left, folded_right)) return true;
  // [R8] Trajetória gaussiana pura: quando AMBOS os lados são literais fechados em Q(i)
  // (incl. divisões (1+i)/(1-i) que o normalizador polinomial recusa), a decisão é exata
  // por eval_gauss (dona única num_detail). Um lado só literal não decide: segue o motor.
  // DEC-13: 0^0 é indeterminado em toda parte — a trajetória gaussiana o avaliaria
  // como 1; presença de Pow(0,0) em qualquer lado veta o pré-passo.
  if (!contains_zero_pow_zero(folded_left) && !contains_zero_pow_zero(folded_right)) {
    if (const auto gl = num_detail::eval_gauss(folded_left)) {
      if (const auto gr = num_detail::eval_gauss(folded_right))
        return gl->real_part() == gr->real_part() && gl->imaginary_part() == gr->imaginary_part();
    }
  }
  // Hipóteses simples (positive/nonzero) habilitam regras seguras DENTRO do normalizador
  // (ex.: (b^m)^q -> b^(m*q) só com positive(b)); sem elas a mesma pergunta devolve false.
  if (polynomial_equivalence(folded_left, folded_right, query)) return true;
  return transcendental_equivalence(folded_left, folded_right, query);
}

OrderResult compare_values(const Expression& left, const Expression& right) {
  // Regra honesta do estágio atual: só literais racionais são ordenáveis. Expressões genéricas
  // exigem prova de positividade; complexos NÃO têm ordem total. Os dois casos devolvem
  // NotComparable em vez de um palpite — é a diferença entre "não sei" e "mentir".
  if (left.is_null() || right.is_null()) return OrderResult::NotComparable;
  if (is_complex_number(left) || is_complex_number(right)) return OrderResult::NotComparable;

  const bool left_is_rational = left.type() == identity_of(NumericNodeType::Rational);
  const bool right_is_rational = right.type() == identity_of(NumericNodeType::Rational);
  if (!left_is_rational || !right_is_rational) return OrderResult::NotComparable;

  const Rational lhs = left.rational_value();
  const Rational rhs = right.rational_value();
  switch (compare_rational(lhs, rhs)) {
    case -1: return OrderResult::Less;
    case 1: return OrderResult::Greater;
    default: return OrderResult::Equal;
  }
}

namespace {

/**
 * @details Compara doubles de forma total, com NaN depois dos finitos.
 * @param left Primeiro valor.
 * @param right Segundo valor.
 * @return -1, 0 ou +1; dois NaN são iguais apenas se os bits coincidirem.
 */
int compare_double(double left, double right) {
  const bool left_nan = std::isnan(left);
  const bool right_nan = std::isnan(right);
  if (left_nan && right_nan) {
    std::uint64_t left_bits = 0;
    std::uint64_t right_bits = 0;
    std::memcpy(&left_bits, &left, sizeof(left_bits));
    std::memcpy(&right_bits, &right, sizeof(right_bits));
    if (left_bits == right_bits) return 0;
    return left_bits < right_bits ? -1 : 1;
  }
  if (left_nan) return 1;     // NaN depois de qualquer coisa comparável
  if (right_nan) return -1;
  if (left < right) return -1;
  if (right < left) return 1;
  return 0;                    // +0.0 e -0.0 continuam iguais: mesma posição na ordem
}

/**
 * @details Compara identificadores por texto e, em empate, por procedência.
 * @param left Primeiro identificador.
 * @param right Segundo identificador.
 * @return -1, 0 ou +1.
 */
int compare_identifier(const Identifier& left, const Identifier& right) {
  const int by_text = std::string_view(left.text()).compare(std::string_view(right.text()));
  if (by_text != 0) return by_text < 0 ? -1 : 1;
  // Origem como desempate: nomes de usuário antes dos gerados keeps determinismo entre builds.
  const int left_origin = static_cast<int>(left.origin());
  const int right_origin = static_cast<int>(right.origin());
  if (left_origin != right_origin) return left_origin < right_origin ? -1 : 1;
  return 0;
}

/**
 * @details Compara o payload discriminante de dois nós do mesmo tipo.
 * @param left Primeiro nó.
 * @param right Segundo nó.
 * @return -1, 0 ou +1; 0 quando o payload não discrimina e o desempate fica nos filhos.
 */
int compare_payload(const Expression& left, const Expression& right) {
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (left.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(left.type().subtype)) {
        case NumericNodeType::Rational:
          return compare_rational(left.rational_value(), right.rational_value());
        case NumericNodeType::Approximate:
          return compare_double(left.numeric_payload(), right.numeric_payload());
        case NumericNodeType::Extended: {
          const int by_kind = static_cast<int>(extended_kind_of(left)) -
                              static_cast<int>(extended_kind_of(right));
          return by_kind < 0 ? -1 : (by_kind > 0 ? 1 : 0);
        }
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(left.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          return compare_identifier(left.symbol_identity(), right.symbol_identity());
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(left.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(left.type().subtype)) {
        case FunctionalNodeType::Fn: {
          const int by_kind = static_cast<int>(left.fn_kind()) - static_cast<int>(right.fn_kind());
          if (by_kind != 0) return by_kind < 0 ? -1 : 1;
          return compare_identifier(left.node()->fn_payload_ref().identity,
                                    right.node()->fn_payload_ref().identity);
        }
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(left.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(left.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(left.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(left.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(left.type().subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          // Sem este desempate, x=2 e x<2 (mesmos filhos) empatavam em 0 apesar de
          // expr_equal os distinguir — ordem total quebrada (docs/nodes_passo2.md §7.3).
          const auto left_kind = is_kind(left.type(), LogicNodeType::Relation)
                                     ? relation_kind_of(left) : logic_op_of(left);
          const auto right_kind = is_kind(right.type(), LogicNodeType::Relation)
                                      ? relation_kind_of(right) : logic_op_of(right);
          const int by_kind = static_cast<int>(left_kind.value_or(RelationKind::Equal)) -
                              static_cast<int>(right_kind.value_or(RelationKind::Equal));
          return by_kind < 0 ? -1 : (by_kind > 0 ? 1 : 0);
        }
        case LogicNodeType::Boolean:
          return bool_value_of(left) == bool_value_of(right) ? 0 : (bool_value_of(left) ? 1 : -1);
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return 0;  // payload é só o filho: desempate fica para a varredura lexicográfica
}

}  // namespace

int structural_order(const Expression& left, const Expression& right) {
  // Ausência primeiro: dá uma posição única ao Expression() nulo em vez de tratá-lo como empate.
  if (left.is_null() || right.is_null()) {
    if (left.is_null() && right.is_null()) return 0;
    return left.is_null() ? -1 : 1;
  }

  const int left_key = (static_cast<int>(left.type().family) << 16) |
                       static_cast<int>(left.type().subtype);
  const int right_key = (static_cast<int>(right.type().family) << 16) |
                        static_cast<int>(right.type().subtype);
  const int by_type = left_key - right_key;
  if (by_type != 0) return by_type < 0 ? -1 : 1;

  // Campos que expr_equal ignora (payload escalar/identidade) desempata primeiro.
  const int payload = compare_payload(left, right);
  if (payload != 0) return payload;

  // Filhos em ordem lexicográfica: elemento a elemento e, sendo prefixo, o menor vence.
  // Isto completa a ordem total para TODOS os NodeTypes: os sem payload próprio
  // (Add/Mul/Pow/Lambda/Apply/Hold/List/Derivative/Piecewise/Inactive/RootOf/Complex)
  // têm todo o conteúdo nos operandos.
  const std::size_t lhs_count = ast_arg_count(left);
  const std::size_t rhs_count = ast_arg_count(right);
  const std::size_t shared = lhs_count < rhs_count ? lhs_count : rhs_count;
  for (std::size_t i = 0; i < shared; ++i) {
    const int order = structural_order(ast_arg_at(left, i), ast_arg_at(right, i));
    if (order != 0) return order;
  }
  if (lhs_count == rhs_count) return 0;
  return lhs_count < rhs_count ? -1 : 1;
}

bool structural_less(const Expression& left, const Expression& right) {
  return structural_order(left, right) < 0;
}

namespace {
std::size_t mix_hash(std::size_t hash, std::uint64_t value) {
  return (hash ^ (value + 0x9e3779b97f4a7c15ull + (hash << 6) + (hash >> 2))) * 1099511628211ull;
}
void mix_text(std::size_t& hash, std::string_view text) {
  for (const char c : text) hash = mix_hash(hash, static_cast<unsigned char>(c));
  hash = mix_hash(hash, 0xffull);
}
void hash_identifier(std::size_t& hash, const Identifier& id) {
  mix_text(hash, id.text());
  hash = mix_hash(hash, static_cast<std::uint64_t>(id.origin()));
}
std::size_t hash_expression_impl(const Expression& expression) {
  if (expression.is_null()) return 0x123456789abcdefULL;
  std::size_t hash = 1469598103934665603ull;
  hash = mix_hash(hash, static_cast<std::uint64_t>(expression.type().family) << 16u |
                          expression.type().subtype);
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (expression.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(expression.type().subtype)) {
        case NumericNodeType::Rational: {
          const Rational value = expression.rational_value();
          mix_text(hash, value.numerator().to_decimal());
          mix_text(hash, value.denominator().to_decimal());
          break;
        }
        case NumericNodeType::Approximate: {
          std::uint64_t bits = 0;
          const double value = expression.numeric_payload();
          std::memcpy(&bits, &value, sizeof(bits));
          hash = mix_hash(hash, bits);  // bits: -0.0 != 0.0, como expr_equal
          break;
        }
        case NumericNodeType::Extended:
          hash = mix_hash(hash, static_cast<std::uint64_t>(extended_kind_of(expression)));
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(expression.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: hash_identifier(hash, expression.symbol_identity()); break;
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
          hash = mix_hash(hash, static_cast<std::uint64_t>(expression.fn_kind()));
          hash_identifier(hash, expression.node()->fn_payload_ref().identity);
          break;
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
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          const auto kind = is_kind(expression.type(), LogicNodeType::Relation)
                                ? relation_kind_of(expression) : logic_op_of(expression);
          hash = mix_hash(hash, kind.has_value() ? static_cast<std::uint64_t>(*kind) : 0xffull);
          break;
        }
        case LogicNodeType::Boolean:
          hash = mix_hash(hash, bool_value_of(expression) ? 1u : 0u);
          break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  hash = mix_hash(hash, static_cast<std::uint64_t>(ast_arg_count(expression)));
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i)
    hash = mix_hash(hash, hash_expression_impl(ast_arg_at(expression, i)));
  return hash;
}
}  // namespace

std::size_t expression_hash(const Expression& expression) { return hash_expression_impl(expression); }

namespace {
using Binding = std::pair<Identifier, Identifier>;  // ligante esquerdo -> ligante direito
bool symbol_alpha_equal(const Expression& left, const Expression& right,
                        const std::vector<Binding>& bindings) {
  for (auto it = bindings.rbegin(); it != bindings.rend(); ++it)  // sombra: último vence
    if (it->first == left.symbol_identity())
      return it->second == right.symbol_identity();
  return left.symbol_identity() == right.symbol_identity();
}
bool payload_alpha_equal(const Expression& left, const Expression& right) {
  // Mesmos discriminantes de expr_equal, exceto Symbol (via bindings).
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (left.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(left.type().subtype)) {
        case NumericNodeType::Rational:
          return left.rational_value() == right.rational_value();
        case NumericNodeType::Approximate: {
          std::uint64_t a = 0, b = 0;
          const double left_value = left.numeric_payload();
          const double right_value = right.numeric_payload();
          std::memcpy(&a, &left_value, 8);
          std::memcpy(&b, &right_value, 8);
          return a == b;
        }
        case NumericNodeType::Extended:
          return extended_kind_of(left) == extended_kind_of(right);
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(left.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(left.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(left.type().subtype)) {
        case FunctionalNodeType::Fn:
          return left.fn_kind() == right.fn_kind() &&
                 left.node()->fn_payload_ref().identity == right.node()->fn_payload_ref().identity;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(left.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(left.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(left.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(left.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(left.type().subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          const auto lk = is_kind(left.type(), LogicNodeType::Relation) ? relation_kind_of(left)
                                                                        : logic_op_of(left);
          const auto rk = is_kind(right.type(), LogicNodeType::Relation) ? relation_kind_of(right)
                                                                          : logic_op_of(right);
          return lk == rk;
        }
        case LogicNodeType::Boolean:
          return bool_value_of(left) == bool_value_of(right);
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  return true;
}
bool alpha_impl(const Expression& left, const Expression& right,
                const std::vector<Binding>& bindings) {
  if (left.is_null() || right.is_null()) return left.is_null() && right.is_null();
  if (left.type() != right.type()) return false;
  if (!payload_alpha_equal(left, right)) return false;
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  // Guarda que não casa cai na comparação genérica de filhos abaixo.
  switch (left.type().family) {
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(left.type().subtype)) {
        case AlgebraicNodeType::RootOf:  // polinômio interno é átomo opaco (dummy ligada); só o índice conta.
          // Aridade ≠ 2 (ex.: RootOf com 0/1 arg) daria dois nulos em ast_arg_at(...,1) e
          // alpha_impl(null, null) == true — malformado nunca é equivalente.
          return ast_arg_count(left) == 2 && ast_arg_count(right) == 2 &&
                 alpha_impl(ast_arg_at(left, 1), ast_arg_at(right, 1), bindings);
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(left.type().subtype)) {
        case AtomicNodeType::Symbol:
          return symbol_alpha_equal(left, right, bindings);
        case AtomicNodeType::Constant:
          return left.symbol_identity() == right.symbol_identity();
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(left.type().subtype)) {
        case FunctionalNodeType::Lambda:
          if (ast_arg_count(left) > 0 && ast_arg_count(right) > 0) {
    bool all_params = true;
    for (std::size_t i = 0; i + 1 < ast_arg_count(left); ++i)
      if (ast_arg_at(left, i).type() != identity_of(AtomicNodeType::Symbol)) all_params = false;
    for (std::size_t i = 0; i + 1 < ast_arg_count(right); ++i)
      if (ast_arg_at(right, i).type() != identity_of(AtomicNodeType::Symbol)) all_params = false;
    if (all_params && ast_arg_count(left) == ast_arg_count(right)) {
      std::vector<Binding> inner = bindings;
      for (std::size_t i = 0; i + 1 < ast_arg_count(left); ++i)
        inner.push_back({ast_arg_at(left, i).symbol_identity(),
                         ast_arg_at(right, i).symbol_identity()});
      return alpha_impl(ast_arg_at(left, ast_arg_count(left) - 1),
                        ast_arg_at(right, ast_arg_count(right) - 1), inner);
    }
          }
          break;
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(left.type().subtype)) {
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
          if (ast_arg_count(left) == 2 && ast_arg_count(right) == 2 &&
              is_list(ast_arg_at(left, 1)) && is_list(ast_arg_at(right, 1)) &&
              ast_arg_count(ast_arg_at(left, 1)) == 3 && ast_arg_count(ast_arg_at(right, 1)) == 3) {
    const Expression li = ast_arg_at(ast_arg_at(left, 1), 0);
    const Expression ri = ast_arg_at(ast_arg_at(right, 1), 0);
    if (li.type() == identity_of(AtomicNodeType::Symbol) &&
        ri.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Binding> inner = bindings;
      inner.push_back({li.symbol_identity(), ri.symbol_identity()});
      return alpha_impl(ast_arg_at(left, 0), ast_arg_at(right, 0), inner) &&
             alpha_impl(ast_arg_at(ast_arg_at(left, 1), 1), ast_arg_at(ast_arg_at(right, 1), 1), bindings) &&
             alpha_impl(ast_arg_at(ast_arg_at(left, 1), 2), ast_arg_at(ast_arg_at(right, 1), 2), bindings);
    }
          }
          break;
        case CalculusNodeType::Integral:
          if (ast_arg_count(left) == ast_arg_count(right) &&
              (ast_arg_count(left) == 2 || ast_arg_count(left) == 4)) {
    const Expression lv = ast_arg_at(left, 1);
    const Expression rv = ast_arg_at(right, 1);
    if (lv.type() == identity_of(AtomicNodeType::Symbol) &&
        rv.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Binding> inner = bindings;
      inner.push_back({lv.symbol_identity(), rv.symbol_identity()});
      if (!alpha_impl(ast_arg_at(left, 0), ast_arg_at(right, 0), inner)) return false;
      for (std::size_t slot = 2; slot < ast_arg_count(left); ++slot)
        if (!alpha_impl(ast_arg_at(left, slot), ast_arg_at(right, slot), bindings)) return false;
      return true;
    }
          }
          break;
        case CalculusNodeType::Limit:
          if (ast_arg_count(left) == 2 && ast_arg_count(right) == 2) {
    const Expression lv = ast_arg_at(left, 1);
    const Expression rv = ast_arg_at(right, 1);
    if (lv.type() == identity_of(AtomicNodeType::Symbol) &&
        rv.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Binding> inner = bindings;
      inner.push_back({lv.symbol_identity(), rv.symbol_identity()});
      return alpha_impl(ast_arg_at(left, 0), ast_arg_at(right, 0), inner);
    }
          }
          break;
        case CalculusNodeType::Series:
          if (ast_arg_count(left) == 4 && ast_arg_count(right) == 4) {
    const Expression lv = ast_arg_at(left, 1);
    const Expression rv = ast_arg_at(right, 1);
    if (lv.type() == identity_of(AtomicNodeType::Symbol) &&
        rv.type() == identity_of(AtomicNodeType::Symbol)) {
      std::vector<Binding> inner = bindings;
      inner.push_back({lv.symbol_identity(), rv.symbol_identity()});
      return alpha_impl(ast_arg_at(left, 0), ast_arg_at(right, 0), inner) &&
             alpha_impl(ast_arg_at(left, 2), ast_arg_at(right, 2), bindings) &&
             alpha_impl(ast_arg_at(left, 3), ast_arg_at(right, 3), bindings);
    }
          }
          break;
        // REVIEW(unhandled)[confirmed]: Derivative[{x,1}] bound variable falls through to generic child comparison, so alpha_equivalent(D[f][{x,1}], D[f][{y,1}]) -> false; expected true (rename bound variable).
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Count: break;
      }
      break;
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(left.type().subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(left.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(left.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(left.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(left.type().subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  if (ast_arg_count(left) != ast_arg_count(right)) return false;
  for (std::size_t i = 0; i < ast_arg_count(left); ++i)
    if (!alpha_impl(ast_arg_at(left, i), ast_arg_at(right, i), bindings)) return false;
  return true;
}
}  // namespace

bool alpha_equivalent(const Expression& left, const Expression& right) {
  return alpha_impl(left, right, {});
}

}  // namespace symmath