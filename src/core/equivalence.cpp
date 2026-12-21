// Equivalência matemática por CANONALIZAÇÃO REAL: equivalent(l,r) ⟺ canônico(l - r) == 0.
// O normalizador polinomial é privado ao core-integrity (core/poly_canon.hpp) e não
// depende de src/algebra — a direção de dependência do core nunca sobe. Formas fora do domínio
// polinomial caem de volta para a igualdade estrutural e devolvem false quando não há prova:
// ausência ≠ palpite (D3).
#include "symmath/core/equivalence.hpp"

#include "internal/ast_args.hpp"
#include "internal/poly_canon.hpp"
#include "internal/trig_identities.hpp"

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
  // Hipóteses simples (positive/nonzero) habilitam regras seguras DENTRO do normalizador
  // (ex.: (b^m)^q -> b^(m*q) só com positive(b)); sem elas a mesma pergunta devolve false.
  if (polynomial_equivalence(left, right, query)) return true;
  return transcendental_equivalence(left, right, query);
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