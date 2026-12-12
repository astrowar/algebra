// ESQUELETO: equivalencia reduzida a igualdade estrutural (prova trivial) e ordenação tipada.
#include "symmath/core/equivalence.hpp"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace symmath {

bool equivalent(const Expression& left, const Expression& right) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const Assumptions&) {
  return expr_equal(left, right);
}

bool equivalent(const Expression& left, const Expression& right, const EquivalenceQuery& query) {
  if (expr_equal(left, right)) return true;
  if (count_nodes(left) > query.max_nodes || count_nodes(right) > query.max_nodes) return false;
  // TODO(Algebra Engine): normalizar ambos os lados para a forma canonica e provar a
  // diferenca nula sob as hipoteses do EquivalenceQuery.
  return false;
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
  if (lhs < rhs) return OrderResult::Less;
  if (rhs < lhs) return OrderResult::Greater;
  return OrderResult::Equal;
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

// Payload discriminante de um nó fica no próprio structural_order: os campos que expr_equal ignora
// são lidos direto do Node, sem camada intermediária.

}  // namespace

int structural_order(const Expression& left, const Expression& right) {
  // Ausência primeiro: dá uma posição única ao Expression() nulo em vez de tratá-lo como empate.
  if (left.is_null() || right.is_null()) {
    if (left.is_null() && right.is_null()) return 0;
    return left.is_null() ? -1 : 1;
  }

  const int by_type = static_cast<int>(left.type()) - static_cast<int>(right.type());
  if (by_type != 0) return by_type < 0 ? -1 : 1;

  switch (left.type()) {
    case NodeType::Rational: {
      const Rational lhs = left.rational_value();
      const Rational rhs = right.rational_value();
      // Mesma comparação cruzada exata de compare_values: nada de aprooximação em ordem.
      if (lhs < rhs) return -1;
      if (rhs < lhs) return 1;
      break;
    }
    case NodeType::Numeric: {
      const int order = compare_double(left.numeric_payload(), right.numeric_payload());
      if (order != 0) return order;
      break;
    }
    case NodeType::Symbol:
    case NodeType::Constant: {
      const int order = compare_identifier(left.symbol_identity(), right.symbol_identity());
      if (order != 0) return order;
      break;
    }
    case NodeType::Fn: {
      const int by_kind = static_cast<int>(left.fn_kind()) - static_cast<int>(right.fn_kind());
      if (by_kind != 0) return by_kind < 0 ? -1 : 1;
      const int by_identity =
          compare_identifier(left.node()->fn_identity, right.node()->fn_identity);
      if (by_identity != 0) return by_identity;
      break;
    }
    case NodeType::Extended: {
      const int by_kind = static_cast<int>(extended_kind_of(left)) -
                          static_cast<int>(extended_kind_of(right));
      if (by_kind != 0) return by_kind < 0 ? -1 : 1;
      break;
    }
    default:
      break;
  }

  // Filhos em ordem lexicográfica: elemento a elemento e, sendo prefixo, o menor vence.
  const auto lhs = left.args();
  const auto rhs = right.args();
  const std::size_t shared = lhs.size() < rhs.size() ? lhs.size() : rhs.size();
  for (std::size_t i = 0; i < shared; ++i) {
    const int order = structural_order(lhs[i], rhs[i]);
    if (order != 0) return order;
  }
  if (lhs.size() == rhs.size()) return 0;
  return lhs.size() < rhs.size() ? -1 : 1;
}

bool structural_less(const Expression& left, const Expression& right) {
  return structural_order(left, right) < 0;
}

}  // namespace symmath