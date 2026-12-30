// Serialização estrutural validada (docs/nodes_passo2.md §12).
#include "symmath/core/serialization.hpp"

#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"
#include "internal/stack_budget.hpp"
#include "internal/text.hpp"  // [L-CORE-DEC] text::escape_name / decode_escaped_name: esquema único de nomes
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/node_invariants.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>

namespace symmath {

namespace {

std::size_t fn_kind_index(FnKind kind) {
  // Lista espelho da declaração de FnKind em expression.hpp (ordem estável).
  static constexpr std::array<FnKind, 38> all{
      FnKind::None, FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::ArcSin, FnKind::ArcCos,
      FnKind::ArcTan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh, FnKind::Exp, FnKind::Log,
      FnKind::Gamma, FnKind::Abs, FnKind::Erf, FnKind::Floor, FnKind::Sign, FnKind::BigO,
      FnKind::Binomial, FnKind::HarmonicNumber, FnKind::Zeta, FnKind::PolyGamma, FnKind::Beta,
      FnKind::Si, FnKind::Ei, FnKind::LambertW, FnKind::LambertWm1, FnKind::ZetaDeriv, FnKind::Erfi,
      FnKind::Ceiling, FnKind::BesselJ, FnKind::BesselY, FnKind::Conj, FnKind::Ci,
      FnKind::Hypergeometric2F1, FnKind::ArcSinh, FnKind::ArcCosh, FnKind::ArcTanh};
  for (std::size_t i = 0; i < all.size(); ++i)
    if (all[i] == kind) return i;
  return all.size();  // inalcançável para FnKind real
}

std::optional<FnKind> fn_kind_from_index(std::size_t index) {
  static constexpr std::array<FnKind, 38> all{
      FnKind::None, FnKind::Sin, FnKind::Cos, FnKind::Tan, FnKind::ArcSin, FnKind::ArcCos,
      FnKind::ArcTan, FnKind::Sinh, FnKind::Cosh, FnKind::Tanh, FnKind::Exp, FnKind::Log,
      FnKind::Gamma, FnKind::Abs, FnKind::Erf, FnKind::Floor, FnKind::Sign, FnKind::BigO,
      FnKind::Binomial, FnKind::HarmonicNumber, FnKind::Zeta, FnKind::PolyGamma, FnKind::Beta,
      FnKind::Si, FnKind::Ei, FnKind::LambertW, FnKind::LambertWm1, FnKind::ZetaDeriv, FnKind::Erfi,
      FnKind::Ceiling, FnKind::BesselJ, FnKind::BesselY, FnKind::Conj, FnKind::Ci,
      FnKind::Hypergeometric2F1, FnKind::ArcSinh, FnKind::ArcCosh, FnKind::ArcTanh};
  if (index >= all.size()) return std::nullopt;
  return all[index];
}

void append_payload(std::string& out, const Expression& expression) {
  const NodeIdentity type = expression.type();
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational: {
          const Rational value = expression.rational_value();
          out += " r:" + value.numerator().to_decimal() + "/" + value.denominator().to_decimal();
          break;
        }
        case NumericNodeType::Approximate: {
          std::uint64_t bits = 0;
          const double value = expression.numeric_payload();
          std::memcpy(&bits, &value, 8);
          out += " a:";
          for (int shift = 60; shift >= 0; shift -= 4) {
            const unsigned digit = static_cast<unsigned>((bits >> shift) & 0xfu);
            out += static_cast<char>(digit < 10 ? '0' + digit : 'a' + digit - 10);
          }
          break;
        }
        case NumericNodeType::Extended:
          out += " e:" + std::to_string(static_cast<int>(extended_kind_of(expression)));
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: {
          const Identifier id = expression.symbol_identity();
          // [L-CORE-DEC] grammar-safe verbatim (byte-idêntico ao histórico); demais
          // citados/escapados via text::escape_name (reconstituído no parse).
          out += std::string(" s:") + (id.generated() ? "G:" : "U:") + text::escape_name(id.text());
          break;
        }
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(type.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(type.subtype)) {
        case FunctionalNodeType::Fn:
          if (expression.fn_kind() != FnKind::None)
            out += " f:" + std::to_string(fn_kind_index(expression.fn_kind()));
          else {
            const Identifier id = expression.node()->fn_payload_ref().identity;
            out += std::string(" c:") + (id.generated() ? "G:" : "U:") + text::escape_name(id.text());
          }
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(type.subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(type.subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(type.subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(type.subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(type.subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          const auto kind = is_kind(type, LogicNodeType::Relation) ? relation_kind_of(expression)
                                                                   : logic_op_of(expression);
          out += " k:" + std::to_string(kind.has_value() ? static_cast<int>(*kind) : -1);
          break;
        }
        case LogicNodeType::Boolean:
          out += bool_value_of(expression) ? " b:1" : " b:0";
          break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
}

void append_node(std::string& out, const Expression& expression) {
  if (expression.is_null()) {
    out += "null";
    return;
  }
  out += node_identity_name(expression.type());
  append_payload(out, expression);
  out += " (";
  for (std::size_t i = 0; i < ast_arg_count(expression); ++i) {
    if (i) out += ' ';
    append_node(out, ast_arg_at(expression, i));
  }
  out += ')';
}

struct Parser {
  std::string_view text;
  std::size_t pos = 0;
  void skip_ws() {
    while (pos < text.size() && (text[pos] == ' ' || text[pos] == '\n' || text[pos] == '\t')) ++pos;
  }
  bool consume(char c) {
    skip_ws();
    if (pos < text.size() && text[pos] == c) {
      ++pos;
      return true;
    }
    return false;
  }
  std::string_view read_token() {
    skip_ws();
    const std::size_t start = pos;
    while (pos < text.size() && text[pos] != ' ' && text[pos] != '\n' && text[pos] != '\t' &&
           text[pos] != '(' && text[pos] != ')')
      ++pos;
    return text.substr(start, pos - start);
  }
  // Payload de identificador: a forma citada por text::escape_name pode conter
  // espaços/parênteses, então varre até a aspa não escapada. Sem payload ou
  // aspa não fechada devolve vazio (rejeitado pelo chamador como payload ausente).
  std::string_view read_payload() {
    skip_ws();
    if (pos >= text.size() || text[pos] == '(') return {};
    // Forma citada de identificador: prefixo s:/c: + O(U/G) + ':' e só então a aspa.
    const bool quoted_id = pos + 4 < text.size() &&
                           (text[pos] == 's' || text[pos] == 'c') && text[pos + 1] == ':' &&
                           (text[pos + 2] == 'U' || text[pos + 2] == 'G') && text[pos + 3] == ':' &&
                           text[pos + 4] == '"';
    if (!quoted_id) return read_token();
    const std::size_t start = pos;
    pos += 5;  // abre na aspa
    while (pos < text.size()) {
      const char c = text[pos++];
      if (c == '\\') {
        if (pos < text.size()) ++pos;  // caractere escapado não fecha a aspa
        continue;
      }
      if (c == '"') return text.substr(start, pos - start);
    }
    return {};
  }
};

bool parse_decimal_integer(std::string_view text, Integer& out) {
  if (text.empty()) return false;
  std::size_t i = text[0] == '-' ? 1 : 0;
  if (i == text.size()) return false;
  for (; i < text.size(); ++i)
    if (text[i] < '0' || text[i] > '9') return false;
  out = Integer::from_decimal(text);
  return true;
}

bool parse_index(std::string_view text, std::size_t& out) {
  if (text.empty()) return false;
  for (const char c : text)
    if (c < '0' || c > '9') return false;
  unsigned long long value = 0;
  const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
  if (result.ec != std::errc()) return false;
  out = static_cast<std::size_t>(value);
  return true;
}

bool parse_identifier_payload(std::string_view token, Identifier& out) {
  // Formato "s:O:texto" / "c:O:texto", O em {U,G}; texto pode conter ':'.
  // Texto citado ("...") é decodificado via text::decode_escaped_name — o
  // inverso de text::escape_name. Forma verbatim legada (sem aspa inicial)
  // continua aceita; vazio verbatim é recusado (citado "" decodifica e é
  // recusado depois pela invariante de identidade não-vazia).
  if (token.size() < 4 || token[1] != ':' || (token[2] != 'U' && token[2] != 'G') ||
      token[3] != ':')
    return false;
  const std::string_view body = token.substr(4);
  std::string decoded;
  std::string_view name = body;
  if (!body.empty() && body.front() == '"') {
    if (!text::decode_escaped_name(body, decoded)) return false;
    name = decoded;
  } else {
    if (body.empty()) return false;
  }
  if (token[2] == 'U' && name.find('#') != std::string_view::npos) return false;
  out = Identifier(name, token[2] == 'G' ? Identifier::Origin::Generated : Identifier::Origin::User);
  return true;
}

struct ParseOutcome {
  std::optional<Expression> value;
  DeserializationRefusal refusal = DeserializationRefusal::None;
  FailureDetail reason = FailureDetail::None;
};

ParseOutcome refused(DeserializationRefusal refusal, FailureDetail reason) {
  return ParseOutcome{std::nullopt, refusal, reason};
}

ParseOutcome accepted(Expression value) {
  return ParseOutcome{std::move(value), DeserializationRefusal::None, FailureDetail::None};
}

ParseOutcome parse_node(Parser& parser, int depth, std::size_t max_depth) {
  // [DESERIALIZE-DEPTH] Teto de recursão ANTES de descer: sem isto, entrada
  // aninhada abortava o processo em push_operand (reject_overflow) em vez
  // de devolver nullopt — o canal de falha documentado desta função.
  // O teto é o orçamento efetivo de deserialize_report() (min do pedido e
  // do teto auditado de construção da AST, canal único stack_budget_max_depth()).
// REVIEW(defect)[confirmed]: 513 nested levels (depth 512 leaf) pass this check, then root push_operand traps on child height 512; expected DepthBudget refusal as for 514+ levels.
  if (static_cast<std::size_t>(depth) > max_depth)
    return refused(DeserializationRefusal::DepthBudget, FailureDetail::DepthBudget);
  const std::string_view name = parser.read_token();
  if (name.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::EmptyName);
  if (name == "null") return accepted(Expression());
  // Resolve "familia.subtipo" para identidade.
  const std::size_t dot = name.find('.');
  if (dot == std::string_view::npos)
    return refused(DeserializationRefusal::UnknownIdentity, FailureDetail::MissingFamilySeparator);
  NodeFamily family = NodeFamily::Count;
  for (std::uint8_t value = 0; value < static_cast<std::uint8_t>(NodeFamily::Count); ++value) {
    if (node_family_name(static_cast<NodeFamily>(value)) == name.substr(0, dot)) {
      family = static_cast<NodeFamily>(value);
      break;
    }
  }
  if (family == NodeFamily::Count)
    return refused(DeserializationRefusal::UnknownIdentity, FailureDetail::UnknownFamily);
  std::uint16_t subtype = 0;
  bool matched = false;
  for (std::size_t candidate = 0; candidate < node_identity_count(family); ++candidate) {
    if (node_subtype_name(NodeIdentity{family, static_cast<std::uint16_t>(candidate)}) ==
        name.substr(dot + 1)) {
      subtype = static_cast<std::uint16_t>(candidate);
      matched = true;
      break;
    }
  }
  if (!matched)
    return refused(DeserializationRefusal::UnknownIdentity, FailureDetail::UnknownSubtype);
  const NodeIdentity identity{family, subtype};
  if (!is_constructible_identity(identity))
    return refused(DeserializationRefusal::UnknownIdentity, FailureDetail::ReservedIdentity);

  auto node = new_node(identity);
  // Payload opcional: token antes de '(' (citado pode conter delimitadores).
  std::string_view payload = parser.read_payload();
  // Switch por família -> subtipo, cobrindo todos os itens de cada família;
  // identidade sem payload (default) recusa token não vazio, como antes.
  switch (identity.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(identity.subtype)) {
        case NumericNodeType::Rational: {
          if (payload.rfind("r:", 0) != 0) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          const std::size_t slash = payload.find('/', 2);
          if (slash == std::string_view::npos) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          Integer numerator, denominator;
          if (!parse_decimal_integer(payload.substr(2, slash - 2), numerator) ||
              !parse_decimal_integer(payload.substr(slash + 1), denominator) || denominator.is_zero())
            return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          node->numeric_value_ref() = NumericValue(Rational(numerator, denominator));
          break;
        }
        case NumericNodeType::Approximate: {
          if (payload.rfind("a:", 0) != 0 || payload.size() != 18) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          std::uint64_t bits = 0;
          for (std::size_t i = 2; i < 18; ++i) {
            const char c = payload[i];
            bits <<= 4;
            if (c >= '0' && c <= '9')
              bits |= static_cast<std::uint64_t>(c - '0');
            else if (c >= 'a' && c <= 'f')
              bits |= static_cast<std::uint64_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F')
              bits |= static_cast<std::uint64_t>(c - 'A' + 10);
            else
              return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          }
          double value = 0;
          std::memcpy(&value, &bits, 8);
          node->numeric_value_ref() = NumericValue(value);
          break;
        }
        case NumericNodeType::Extended: {
          std::size_t index = 0;
          if (payload.rfind("e:", 0) != 0 || !parse_index(payload.substr(2), index) || index > 3)
            return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          node->extended_ref() = static_cast<ExtendedKind>(index);
          break;
        }
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);  // nó sem payload não aceita token
          break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(identity.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: {
          Identifier id;
          if (payload.rfind("s:", 0) != 0 || !parse_identifier_payload(payload, id)) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          node->symbol_id_ref() = id;
          break;
        }
        case AtomicNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(identity.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(identity.subtype)) {
        case FunctionalNodeType::Fn:
          if (payload.rfind("f:", 0) == 0) {
            std::size_t index = 0;
            const auto kind = parse_index(payload.substr(2), index) ? fn_kind_from_index(index)
                                                                     : std::nullopt;
            if (!kind.has_value()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
            node->fn_payload_ref().kind = *kind;
          } else if (payload.rfind("c:", 0) == 0) {
            Identifier id;
            if (!parse_identifier_payload(payload, id)) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
            node->fn_payload_ref().identity = id;
          } else {
            return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          }
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(identity.subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(identity.subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(identity.subtype)) {
        case CalculusNodeType::Derivative:
        case CalculusNodeType::Integral:
        case CalculusNodeType::Limit:
        case CalculusNodeType::Sum:
        case CalculusNodeType::Product:
        case CalculusNodeType::Series:
        case CalculusNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(identity.subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(identity.subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp: {
          std::size_t index = 0;
          if (payload.rfind("k:", 0) != 0 || !parse_index(payload.substr(2), index) || index > 8)
            return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          node->relation_ref() = static_cast<RelationKind>(index);
          break;
        }
        case LogicNodeType::Boolean:
          if (payload != "b:0" && payload != "b:1") return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          node->boolean_value_ref() = payload == "b:1";
          break;
        case LogicNodeType::Count:
        default:
          if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);
          break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count:
    default:
      if (!payload.empty()) return refused(DeserializationRefusal::BadPayload, FailureDetail::BadPayload);  // nó sem payload não aceita token
      break;
  }
  if (!parser.consume('(')) return refused(DeserializationRefusal::Arity, FailureDetail::MissingChildrenList);
  std::vector<Expression> children;
  for (;;) {
    parser.skip_ws();
    if (parser.pos >= parser.text.size())
      return refused(DeserializationRefusal::Arity, FailureDetail::UnterminatedChildren);
    if (parser.text[parser.pos] == ')') {
      ++parser.pos;
      break;
    }
    const ParseOutcome child = parse_node(parser, depth + 1, max_depth);
    if (!child.value.has_value()) return child;  // propaga a recusa do filho verbatim
    if (child.value->is_null()) return refused(DeserializationRefusal::Arity, FailureDetail::NullChild);
    children.push_back(*child.value);
  }
  for (const Expression& child : children) push_operand(node, child, "deserialize");
  Expression built(adopt(std::move(node)));
  if (!node_invariants_hold(built))
    return refused(DeserializationRefusal::Arity, FailureDetail::ArityInvariant);
  return accepted(built);
}

}  // namespace

std::string serialize_expression(const Expression& expression) {
  std::string out;
  append_node(out, expression);
  return out;
}

FailureKind deserialization_refusal_failure_kind(DeserializationRefusal refusal) {
  switch (refusal) {
    case DeserializationRefusal::None: return FailureKind::None;
    case DeserializationRefusal::DepthBudget: return FailureKind::BudgetExhausted;
    case DeserializationRefusal::UnknownIdentity: return FailureKind::InvalidArgument;
    case DeserializationRefusal::BadPayload: return FailureKind::InvalidArgument;
    case DeserializationRefusal::Arity: return FailureKind::InvalidArgument;
  }
  return FailureKind::InvalidArgument;
}

DeserializeResult deserialize_report(std::string_view text, DeserializeBudget budget) {
  const std::size_t stack_cap = static_cast<std::size_t>(internal::stack_budget_max_depth());
  DeserializeBudget effective;
  // 0 resolve para o teto auditado; um pedido maior nunca afrouxa a
  // proteção de pilha (min) — o orçamento só aperta.
  effective.max_depth = budget.max_depth == 0 ? stack_cap : std::min(budget.max_depth, stack_cap);
  DeserializeResult result;
  result.budget = effective;
  Parser parser{text, 0};
  ParseOutcome parsed = parse_node(parser, 0, effective.max_depth);
  if (!parsed.value.has_value()) {
    result.refusal = parsed.refusal;
    result.reason = parsed.reason;
  } else {
    parser.skip_ws();
    if (parser.pos != parser.text.size()) {
      result.refusal = DeserializationRefusal::BadPayload;  // lixo após o nó
      result.reason = FailureDetail::TrailingInput;
    } else {
      result.value = std::move(*parsed.value);
    }
  }
  result.failure = deserialization_refusal_failure_kind(result.refusal);
  return result;
}

std::optional<Expression> deserialize_expression(std::string_view text) {
  // Projeção legada: só o .value de deserialize_report() (mesmo comportamento).
  return deserialize_report(text).value;
}

}  // namespace symmath
