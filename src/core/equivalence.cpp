// Equivalência matemática por CANONALIZAÇÃO REAL: equivalent(l,r) ⟺ canônico(l - r) == 0.
// O normalizador polinomial é privado ao core-integrity (core/poly_canon.hpp) e não
// depende de src/algebra — a direção de dependência do core nunca sobe. Formas fora do domínio
// polinomial caem de volta para a igualdade estrutural e devolvem false quando não há prova:
// ausência ≠ palpite (D3).
#include "symmath/core/equivalence.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/poly_canon.hpp"
#include "internal/trig_identities.hpp"
#include "numeric/num_detail.hpp"   // num_detail::exact_power/exact_rational_power (dono da exatidão)
#include "symmath/core/constants.hpp"   // imaginary_unit, is_constant_named

#include <cmath>
#include <cstdint>
#include <cstring>

namespace symmath {

namespace {

// Comparação cruzada exata de racionais: única regra "menor/maior/igual", sem aproximação.
int compare_rational(const Rational& left, const Rational& right) {
  if (left < right) return -1;
  if (right < left) return 1;
  return 0;
}

// Portão externo de orçamento: árvores além de max_nodes não entram no normalizador.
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
std::optional<Rational> literal_rational_of(const Expression& expr) {
  if (const auto value = expr.try_rational()) return value;
  if (expr.type() == NodeType::Add || expr.type() == NodeType::Mul) {
    Rational acc{expr.type() == NodeType::Add ? 1 : 0};
    bool first = true;
    for (std::size_t i = 0; i < ast_arg_count(expr); ++i) {
      const auto part = literal_rational_of(ast_arg_at(expr, i));
      if (!part) return std::nullopt;
      acc = first ? *part
                  : expr.type() == NodeType::Add ? canon_rat_add(acc, *part)
                                                 : canon_rat_mul(acc, *part);
      first = false;
    }
    return acc;
  }
  if (expr.type() == NodeType::Pow && ast_arg_count(expr) == 2) {
    const auto base = literal_rational_of(ast_arg_at(expr, 0));
    const auto power = literal_rational_of(ast_arg_at(expr, 1));
    if (!base || !power || !power->is_integer() ||
        !power->numerator().fits_long_long())
      return std::nullopt;
    return num_detail::exact_power(*base, power->numerator().to_long_long());
  }
  return std::nullopt;
}

// Resíduo de c módulo 2 em aritmética racional exata (piso via divisão de Integer).
Rational angle_residue_mod2(const Rational& c) {
  const Integer num = c.numerator();
  const Integer den = c.denominator();
  const Integer two_den = den * Integer{2};
  Integer k = num.is_negative() ? -((-num + two_den - Integer{1}) / two_den) : num / two_den;
  return canon_rat_add(c, canon_rat_mul(Rational{-1}, Rational(k * Integer{2}, Integer{1})));
}

// (cos, sin) de ângulo múltiplo de π/2, chaveado pelo resíduo mod 2; nullopt fora da grade.
std::optional<std::pair<Rational, Rational>> half_pi_cos_sin(const Rational& c) {
  const Rational residue = angle_residue_mod2(c);
  if (residue.is_zero()) return std::make_pair(Rational{1}, Rational{0});
  if (residue == Rational{1, 2}) return std::make_pair(Rational{0}, Rational{1});
  if (residue == Rational{1}) return std::make_pair(Rational{-1}, Rational{0});
  if (residue == Rational{3, 2}) return std::make_pair(Rational{0}, Rational{-1});
  return std::nullopt;
}

Expression normalized_complex_value(const Rational& re, const Rational& im) {
  if (im.is_zero()) return canon_rat_expr(re);
  if (re.is_zero()) {
    if (im.is_one()) return imaginary_unit();
    return make_mul({canon_rat_expr(im), imaginary_unit()});
  }
  return complex_number(canon_rat_expr(re), canon_rat_expr(im));
}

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
  if (rebuilt.type() == NodeType::Pow && ast_arg_count(rebuilt) == 2) {
    const auto base = literal_rational_of(ast_arg_at(rebuilt, 0));
    const auto power = literal_rational_of(ast_arg_at(rebuilt, 1));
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
  if (rebuilt.type() == NodeType::Fn && rebuilt.fn_kind() == FnKind::Exp &&
      ast_arg_count(rebuilt) == 1) {
    const Expression arg = ast_arg_at(rebuilt, 0);
    std::vector<Expression> factors;
    if (arg.type() == NodeType::Mul) canon_flatten(arg, NodeType::Mul, factors);
    else factors.push_back(arg);
    Rational coefficient{1};
    bool saw_i = false;
    bool saw_pi = false;
    bool ok = !factors.empty();
    for (const Expression& factor : factors) {
      if (is_constant_named(factor, "I")) { saw_i = true; continue; }
      if (is_constant_named(factor, "pi")) { saw_pi = true; continue; }
      if (const auto literal = literal_rational_of(factor)) {
        coefficient = canon_rat_mul(coefficient, *literal);
        continue;
      }
      ok = false;
      break;
    }
    if (ok && saw_i && saw_pi && !coefficient.is_zero())
      if (const auto cs = half_pi_cos_sin(coefficient))
        return normalized_complex_value(cs->first, cs->second);
  }
  return rebuilt;
}

bool polynomial_equivalence(const Expression& left, const Expression& right,
                            const EquivalenceQuery& query) {
  CanonBudget budget{query.max_nodes};
  const auto lhs = canon_polynomial(left, query.assumptions, budget);
  if (!lhs) return false;
  const auto rhs = canon_polynomial(right, query.assumptions, budget);
  if (!rhs) return false;
  return canon_is_zero(canon_poly_sub(*lhs, *rhs));
}

// Fallback transcendental: identidade EXATA quando o motor de identidades prova a diferença
// nula (tan≡sin/cos, sen²+cos²≡1, log sob hypotheses...). Sem prova, false permanece honesto.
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

bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
  if (expr_equal(left, right)) return true;          // identidade estrutural já é prova
  if (left.is_null() || right.is_null()) return false;
  if (!within_work_budget(left, right, query.max_nodes)) return false;
  // [A2/A5] Pré-dobra de potências literais exatas (incl. ramo principal complexo) — o
  // normalizador trata expoente fracionário como átomo opaco e jamais colidiria sqrt(4) com 2.
  const Expression folded_left = fold_principal_powers(left);
  const Expression folded_right = fold_principal_powers(right);
  if (expr_equal(folded_left, folded_right)) return true;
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

  const bool left_is_rational = left.type() == NodeType::Rational;
  const bool right_is_rational = right.type() == NodeType::Rational;
  if (!left_is_rational || !right_is_rational) return OrderResult::NotComparable;

  const Rational lhs = left.rational_value();
  const Rational rhs = right.rational_value();
  switch (compare_rational(lhs, rhs)) {
    case -1: return OrderResult::Less;
    case 1: return OrderResult::Greater;
    default: return OrderResult::Equal;
  }
}

const char* order_result_name(OrderResult result) {
  switch (result) {
    case OrderResult::Less: return "less";
    case OrderResult::Equal: return "equal";
    case OrderResult::Greater: return "greater";
    case OrderResult::NotComparable: return "not-comparable";
  }
  return "?";
}

namespace {

// Comparação de ponto flutuante que NÃO depende de coincidência: NaN vai para o fim e só é igual a
// si mesmo quando os bits coincidem. Sem isto a relação deixa de ser total (NaN != NaN furaria a
// transitividade) e o desempate de candidate_forms ficaria dependente do compilador.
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

int compare_identifier(const Identifier& left, const Identifier& right) {
  const int by_text = std::string_view(left.text()).compare(std::string_view(right.text()));
  if (by_text != 0) return by_text < 0 ? -1 : 1;
  // Origem como desempate: nomes de usuário antes dos gerados keeps determinismo entre builds.
  const int left_origin = static_cast<int>(left.origin());
  const int right_origin = static_cast<int>(right.origin());
  if (left_origin != right_origin) return left_origin < right_origin ? -1 : 1;
  return 0;
}

// Payload discriminante de um nó: os campos que expr_equal ignora são lidos direto do Node.
// Cada espécie com payload próprio ganha um comparador privado; as demais (Add/Mul/Pow/Lambda/
// Apply/Hold/List/Derivative/Extended-sem-args... Piecewise/Inactive/RootOf/Complex) não têm
// campo além dos operandos — o modo de Hold vive em args[0], o índice de RootOf em args[1] —,
// então a varredura lexicográfica dos filhos já as discrimina por completo.
int compare_payload(const Expression& left, const Expression& right) {
  switch (left.type()) {
    case NodeType::Rational:
      // Mesma comparação cruzada exata de compare_values: nada de aproximação em ordem.
      return compare_rational(left.rational_value(), right.rational_value());
    case NodeType::Numeric:
      return compare_double(left.numeric_payload(), right.numeric_payload());
    case NodeType::Symbol:
    case NodeType::Constant:
      return compare_identifier(left.symbol_identity(), right.symbol_identity());
    case NodeType::Fn: {
      const int by_kind = static_cast<int>(left.fn_kind()) - static_cast<int>(right.fn_kind());
      if (by_kind != 0) return by_kind < 0 ? -1 : 1;
      return compare_identifier(left.node()->fn_payload.identity, right.node()->fn_payload.identity);
    }
    case NodeType::Extended: {
      const int by_kind = static_cast<int>(extended_kind_of(left)) -
                          static_cast<int>(extended_kind_of(right));
      return by_kind < 0 ? -1 : (by_kind > 0 ? 1 : 0);
    }
    default:
      return 0;   // payload é só o filho: desempate fica para a varredura lexicográfica
  }
}

}  // namespace

int structural_order(const Expression& left, const Expression& right) {
  // Ausência primeiro: dá uma posição única ao Expression() nulo em vez de tratá-lo como empate.
  if (left.is_null() || right.is_null()) {
    if (left.is_null() && right.is_null()) return 0;
    return left.is_null() ? -1 : 1;
  }

  const int by_type = static_cast<int>(left.type()) - static_cast<int>(right.type());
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

}  // namespace symmath