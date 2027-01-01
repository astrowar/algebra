// Nucleo: construcao da AST e igualdade estrutural. Nenhum texto participa da
// semantica; a impressao vive em core/format.cpp.
#include "symmath/core/expression.hpp"
#include "symmath/core/node/node_identity.hpp"
#include "symmath/core/trap.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

#include <algorithm>
#include <cstring>
#include <string>
#include <cstdint>
#include <optional>

namespace symmath {

namespace {

/**
 * @details Extrai os bits de um double para comparação bit-exata.
 * @param value Valor examinado.
 * @return Representação em bits.
 * @note Dois NaN com os mesmos bits são iguais.
 */
std::uint64_t numeric_payload_bits(double value) {
  std::uint64_t bits = 0;
  std::memcpy(&bits, &value, sizeof bits);
  return bits;
}

}  // namespace

NodeCategory node_category(NodeIdentity type) {
  // Tabela exaustiva das 27 identidades construtíveis (conforme o contrato do
  // header); reservadas/inválidas caem em Atom como fallback documentado.
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Complex:
        case NumericNodeType::Approximate:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado: fallback Atom
        case NumericNodeType::Count: return NodeCategory::Atom;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
        case AtomicNodeType::Count: return NodeCategory::Atom;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(type.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow: return NodeCategory::Algebraic;
        case AlgebraicNodeType::RootOf: return NodeCategory::Structure;
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(type.subtype)) {
        case FunctionalNodeType::Fn:
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: return NodeCategory::Function;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(type.subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: return NodeCategory::Wrapper;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(type.subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: return NodeCategory::Structure;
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
        case CalculusNodeType::Count: return NodeCategory::Structure;
      }
      break;
    case NodeFamily::LinearAlgebra:
      switch (static_cast<LinearAlgebraNodeType>(type.subtype)) {
        case LinearAlgebraNodeType::Matrix: return NodeCategory::Structure;
        case LinearAlgebraNodeType::Tensor:  // reservado: fallback Atom
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(type.subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: return NodeCategory::Function;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada: fallback Atom
    case NodeFamily::Count: break;
  }
  return NodeCategory::Atom;  // reservado (Tensor/Quantum/SpecialFunction) ou inválido
}

const char* extended_kind_name(ExtendedKind kind) {
  switch (kind) {
    case ExtendedKind::PosInfinity: return "+infinity";
    case ExtendedKind::NegInfinity: return "-infinity";
    case ExtendedKind::ComplexInfinity: return "complex-infinity";
    case ExtendedKind::Indeterminate: return "indeterminate";
  }
  return "?";
}

std::string_view fn_kind_name(FnKind kind) {
  switch (kind) {
    case FnKind::None: return "";
    case FnKind::Sin: return "sin";
    case FnKind::Cos: return "cos";
    case FnKind::Tan: return "tan";
    case FnKind::Exp: return "exp";
    case FnKind::Log: return "log";
    case FnKind::Gamma: return "gamma";
    case FnKind::Abs: return "abs";
    case FnKind::ArcSin: return "arcsin";
    case FnKind::ArcCos: return "arccos";
    case FnKind::ArcTan: return "arctan";
    case FnKind::Sinh: return "sinh";
    case FnKind::Cosh: return "cosh";
    case FnKind::Tanh: return "tanh";
    case FnKind::Erf: return "erf";
    case FnKind::Floor: return "floor";
    case FnKind::Sign: return "sign";
    case FnKind::BigO: return "O";
    case FnKind::Binomial: return "binomial";
    case FnKind::HarmonicNumber: return "harmonic_number";
    case FnKind::Zeta: return "zeta";
    case FnKind::PolyGamma: return "polygamma";
    case FnKind::Beta: return "beta";
    case FnKind::Si: return "si";
    case FnKind::Ei: return "ei";
    case FnKind::Erfi: return "erfi";
    case FnKind::LambertW: return "W";
    case FnKind::LambertWm1: return "Wm1";
    case FnKind::ZetaDeriv: return "zeta_deriv";
    case FnKind::Ceiling: return "ceiling";
    case FnKind::BesselJ: return "besselj";
    case FnKind::BesselY: return "bessely";
    case FnKind::Conj: return "conj";
    case FnKind::Ci: return "ci";
    case FnKind::Hypergeometric2F1: return "hypergeometric_2f1";
    case FnKind::ArcSinh: return "arcsinh";
    case FnKind::ArcCosh: return "arccosh";
    case FnKind::ArcTanh: return "arctanh";
  }
  return "?";
}

std::vector<std::string_view> catalog_fn_names() {
  std::vector<std::string_view> names;
  for (int k = static_cast<int>(FnKind::None) + 1; k <= static_cast<int>(FnKind::ArcTanh); ++k) {
    const std::string_view text = fn_kind_name(static_cast<FnKind>(k));
    if (!text.empty()) names.push_back(text);
  }
  return names;
}

FnKind fn_kind_of(std::string_view name) {
  // SHC-024/GAP-N: inversao DERIVADA do MESMO switch que imprime (simetrica de
  // catalog_fn_names, mesma regra "nao ha uma segunda verdade sobre nomes"). Antes era uma
  // cadeia de ifs manual que omitia exatamente "and"/"or"/"not" — roundtrip quebrado nos dois
  // sentidos contra tudo que format()/catalog_fn_names() emitem. Com a inversao, a bijecao
  // nome<->kind vale por construcao; nomes fora do catalogo seguem mapeando para None.
  for (int k = static_cast<int>(FnKind::None) + 1;   // pula None (sem nome)
       k <= static_cast<int>(FnKind::ArcTanh); ++k) {   // fim do catalogo (sem IndefiniteIntegral)
    const std::string_view text = fn_kind_name(static_cast<FnKind>(k));
    if (!text.empty() && text == name) return static_cast<FnKind>(k);
  }
  return FnKind::None;
}

// QV2 elo 1 — DESTRUIÇÃO ITERATIVA da floresta de filhos (arbitragem VIA D ratificada;
// ver declaração em include/symmath/core/expression.hpp para a impossibilidade demonstrada
// do critério-letra intrusivo e as condições E1-E3 que esta implementação resolve).
//
// Heap ±0 POR CONSTRUÇÃO: a worklist é um array de handles IntrusivePtr VAZIOS na PILHA (antes
// shared_ptr; [INTRUSIVE-RC] a semântica de movimento é idêntica); mover posse para dentro nunca aloca (assign sobre slot vazio = roubo de ponteiro). O único heap tocado é o FREE dos buffers vector já alocados em construção — idêntico ao caminho anterior.
//
// Condições da arbitragem:
//  (1) DAG-safe: cada aresta é movida EXATAMENTE UMA vez do seu vetor dono (pop/move na fonte);
//  (2) posse movida nunca escrita em nó-const compartilhado: só drenamos quando use_count()==1
//      (dono exclusivo PROVADO nesse instante — ninguém mais lê/escreve aquela floresta); nós
//      genuinamente compartilhados mantém suas arestas e caem no teardown por refcount normal
//      (status quo, acotado pelo teto de construção CORE-DEPTH);
//  (3) lifetime-sound: todo filho extraído vive em posse real (slot da pilha) até sua liberação
//      ordenada; nenhum acesso a memória já liberada (slots movidos-from ficam vazios);
//  (4) overflow além de K => as arestas remanescentes PERMANEM no victim e sua própria liberação
//      recursiva é ACOTADA pelo teto CORE-DEPTH — nunca pior que o status quo pré-VIA-D;
//  (5) fluxo excepcional: nada neste corpo lança (moves de handles IntrusivePtr e pop_back não falham),
//      de modo que o unwind RAII dos slots vacila-trivialmente sem vazamento/double-free.

/* [NODE-UNION] Ciclo de vida do payload ativo por tipo. Tipos estruturais (Add/Mul/Pow/List/
 * Derivative/Piecewise/RootOf/Lambda/Apply/Inactive/Complex) NÃO têm membro escalar: a união
 * vive em storage cru e nada é construído/destruído além de args. Numeric/Extended são triviais
 * mas inicializados por forma; Rational/Symbol/Constant/Fn têm membros não-triviais e seguem
 * placement-new explícito — atribuições posteriores das fábricas (node->rational = …) acontecem
 * sobre membro JÁ-construído, exatamente como no layout antigo. */
namespace {
/**
 * @details Constrói somente o membro ativo do payload conforme o tipo do nó.
 * @param node Nó a inicializar.
 * @param type Tipo do nó.
 */
void node_construct_payload(Node* node, NodeIdentity type) {
  // Switch por família -> subtipo, cobrindo todos os itens de cada família;
  // demais identidades: storage cru, sem membro escalar.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          new (&node->value) NumericValue();  // [F6] um campo, dois tipos
          break;
        case NumericNodeType::Extended:
          new (&node->extended) ExtendedKind(ExtendedKind::Indeterminate);
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: new (&node->symbol_id) Identifier(); break;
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
        case FunctionalNodeType::Fn: new (&node->fn_payload) FnPayload(); break;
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
        case LogicNodeType::LogicalOp:
          new (&node->relation) RelationKind(RelationKind::Equal);
          break;
        case LogicNodeType::Boolean: new (&node->boolean_value) bool(false); break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
}

void node_destroy_payload(Node* node) {
  // Switch por família -> subtipo, cobrindo todos os itens de cada família;
  // Extended/Relation/Boolean/triviais: nada a destruir.
  switch (node->type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(node->type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate: node->value.~NumericValue(); break;
        case NumericNodeType::Complex:
        case NumericNodeType::Extended:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(node->type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: node->symbol_id.~Identifier(); break;
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(node->type.subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(node->type.subtype)) {
        case FunctionalNodeType::Fn: node->fn_payload.~FnPayload(); break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(node->type.subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(node->type.subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(node->type.subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(node->type.subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(node->type.subtype)) {
        case LogicNodeType::Boolean:
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
}

}  // namespace

namespace {

[[noreturn]] void reject_wrong_payload(NodeIdentity type, const char* member) {
  reject(std::string("Node: acesso a membro inativo '") + member + "' em " +
         node_identity_name(type));
}

}  // namespace

const NumericValue& Node::numeric_value_ref() const {
  if (!is_any_of(type, NumericNodeType::Rational, NumericNodeType::Approximate))
    reject_wrong_payload(type, "value");
  return value;
}
NumericValue& Node::numeric_value_ref() {
  if (!is_any_of(type, NumericNodeType::Rational, NumericNodeType::Approximate))
    reject_wrong_payload(type, "value");
  return value;
}
const Identifier& Node::symbol_id_ref() const {
  if (!is_any_of(type, AtomicNodeType::Symbol, AtomicNodeType::Constant))
    reject_wrong_payload(type, "symbol_id");
  return symbol_id;
}
Identifier& Node::symbol_id_ref() {
  if (!is_any_of(type, AtomicNodeType::Symbol, AtomicNodeType::Constant))
    reject_wrong_payload(type, "symbol_id");
  return symbol_id;
}
const FnPayload& Node::fn_payload_ref() const {
  if (!is_kind(type, FunctionalNodeType::Fn)) reject_wrong_payload(type, "fn_payload");
  return fn_payload;
}
FnPayload& Node::fn_payload_ref() {
  if (!is_kind(type, FunctionalNodeType::Fn)) reject_wrong_payload(type, "fn_payload");
  return fn_payload;
}
ExtendedKind& Node::extended_ref() {
  if (!is_kind(type, NumericNodeType::Extended)) reject_wrong_payload(type, "extended");
  return extended;
}
ExtendedKind Node::extended_ref() const {
  if (!is_kind(type, NumericNodeType::Extended)) reject_wrong_payload(type, "extended");
  return extended;
}
RelationKind& Node::relation_ref() {
  if (!is_any_of(type, LogicNodeType::Relation, LogicNodeType::LogicalOp))
    reject_wrong_payload(type, "relation");
  return relation;
}
RelationKind Node::relation_ref() const {
  if (!is_any_of(type, LogicNodeType::Relation, LogicNodeType::LogicalOp))
    reject_wrong_payload(type, "relation");
  return relation;
}
bool& Node::boolean_value_ref() {
  if (!is_kind(type, LogicNodeType::Boolean)) reject_wrong_payload(type, "boolean_value");
  return boolean_value;
}
bool Node::boolean_value_ref() const {
  if (!is_kind(type, LogicNodeType::Boolean)) reject_wrong_payload(type, "boolean_value");
  return boolean_value;
}

NodeArgsStorage::~NodeArgsStorage() { delete[] heap_; }

NodeArgsStorage::NodeArgsStorage(const NodeArgsStorage& other, std::uint16_t count)
    : heap_(nullptr) {
  if (other.heap_ != nullptr) {
    heap_ = new NodePtr[count];
    for (std::uint16_t i = 0; i < count; ++i) heap_[i] = other.heap_[i];
  } else {
    for (std::uint16_t i = 0; i < count; ++i) inline_[i] = other.inline_[i];
  }
}

NodeArgsStorage::NodeArgsStorage(NodeArgsStorage&& other) noexcept : heap_(other.heap_) {
  if (heap_ == nullptr) {
    for (std::size_t i = 0; i < 2; ++i) inline_[i] = std::move(other.inline_[i]);
  }
  other.heap_ = nullptr;
}

void Node::arg_reserve(std::size_t n) {
  if (n <= arg_capacity()) return;
  std::size_t target = 4;
  while (target < n) target *= 2;
  NodePtr* fresh = new NodePtr[target];
  for (std::size_t i = 0; i < arg_count_; ++i) fresh[i] = arg_data()[i];
  delete[] args.heap_;
  args.heap_ = fresh;
}

void Node::arg_push_back(NodePtr value) {
  if (arg_count_ == arg_capacity()) arg_reserve(arg_count_ + 1);
  arg_data()[arg_count_++] = std::move(value);
}

Node::Node(NodeIdentity node_type) : type(node_type) {
  node_construct_payload(this, type);
}

Node::Node(const Node& other)
    : type(other.type), depth(other.depth), arg_count_(other.arg_count_),
      args(other.args, other.arg_count_) {
  // REVIEW(defect)[likely]: node_construct_payload placement-news the payload, then the switch below placement-news it again over the live object without destroying it first (same in Node(Node&&)); expected destroy-or-skip-first-construction.
  node_construct_payload(this, type);
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          new (&value) NumericValue(other.numeric_value_ref());
          break;
        case NumericNodeType::Extended:
          new (&extended) ExtendedKind(other.extended_ref());
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: new (&symbol_id) Identifier(other.symbol_id_ref()); break;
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
        case FunctionalNodeType::Fn: new (&fn_payload) FnPayload(other.fn_payload_ref()); break;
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
        case LogicNodeType::LogicalOp:
          new (&relation) RelationKind(other.relation_ref());
          break;
        case LogicNodeType::Boolean: new (&boolean_value) bool(other.boolean_value_ref()); break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
}

Node::Node(Node&& other) noexcept
    : type(other.type), depth(other.depth), arg_count_(other.arg_count_),
      args(std::move(other.args)) {
  other.arg_count_ = 0;
  node_construct_payload(this, type);
  // Switch por família -> subtipo, cobrindo todos os itens de cada família.
  switch (type.family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(type.subtype)) {
        case NumericNodeType::Rational:
        case NumericNodeType::Approximate:
          new (&value) NumericValue(std::move(other.numeric_value_ref()));
          break;
        case NumericNodeType::Extended:
          new (&extended) ExtendedKind(other.extended_ref());
          break;
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(type.subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant: new (&symbol_id) Identifier(std::move(other.symbol_id_ref())); break;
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
        case FunctionalNodeType::Fn: new (&fn_payload) FnPayload(std::move(other.fn_payload_ref())); break;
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
        case LogicNodeType::LogicalOp:
          new (&relation) RelationKind(other.relation_ref());
          break;
        case LogicNodeType::Boolean: new (&boolean_value) bool(other.boolean_value_ref()); break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
}

Node::~Node() {
  node_destroy_payload(this);
  constexpr std::size_t kCapacity = 64;
  if (arg_size() > kCapacity) return;   // cond. (4): status quo documentado

  NodePtr pending[kCapacity];            // slots VAZIOS: pilha, zero heap
  std::size_t top = 0;
  for (std::size_t i = 0; i < arg_size(); ++i)
    pending[top++] = std::move(arg_data()[i]);   // cond. (1)
  arg_clear();                           // libera o buffer (free, não alloc)

  while (top != 0) {
    --top;
    NodePtr victim = std::move(pending[top]);   // posse real até aqui (cond. 3)
    if (victim->arg_empty() || victim.use_count() != 1) continue;  // cond. (2)
    auto& mutable_victim = const_cast<Node&>(*victim);  // dono exclusivo provado
    while (!mutable_victim.arg_empty() && top < kCapacity) {
      pending[top++] = std::move(mutable_victim.arg_back());       // cond. (1)
      mutable_victim.arg_pop_back();
    }
    // Fim do escopo: victim liberado com args já drenados => liberação O(1), sem recurse.
  }
}

// Acessores defensivos delegam aos try_* (portão por tipo único): Rational{} / Identifier{} /
// FnKind::None são os defaults documentados de cada face. [F6] nó Rational SEMPRE carrega a
// alternativa Rational do variant — o portão por tipo é o que garante isso.
Rational Expression::rational_value() const {
  const auto exact = try_rational();
  return exact ? *exact : Rational();
}

Identifier Expression::symbol_identity() const {
  const auto identity = try_symbol_identity();
  return identity ? *identity : Identifier();
}

FnKind Expression::fn_kind() const {
  const auto kind = try_fn_kind();
  return kind ? *kind : FnKind::None;
}

std::optional<Rational> Expression::try_rational() const {
  if (node_ == nullptr || node_->type != identity_of(NumericNodeType::Rational)) return std::nullopt;
  return node_->numeric_value_ref().to_rational();
}

std::optional<Identifier> Expression::try_symbol_identity() const {
  if (node_ == nullptr) return std::nullopt;
  if (node_->type != identity_of(AtomicNodeType::Symbol) && node_->type != identity_of(AtomicNodeType::Constant))
    return std::nullopt;
  return node_->symbol_id_ref();
}

std::optional<FnKind> Expression::try_fn_kind() const {
  if (node_ == nullptr || node_->type != identity_of(FunctionalNodeType::Fn)) return std::nullopt;
  return node_->fn_payload_ref().kind;
}

// [B2] Mesma disciplina dos tres irmaos defensivos: presenca == "o no é desse tipo".
// A fonte do valor é o MESMO campo que numeric_payload() lê — nenhuma segunda verdade aritmética.
std::optional<double> Expression::try_numeric_payload() const {
  if (node_ == nullptr || node_->type != identity_of(NumericNodeType::Approximate)) return std::nullopt;
  /* [F6] MESMA porta do irmão (to_double do campo único): paridade bit-a-bit do [B2] preservada —
   * round-trip Rational/double dentro do variant não altera bits de double. */
  return node_->numeric_value_ref().to_double();
}

double Expression::numeric_error() const {
  if (node_ == nullptr || node_->type != identity_of(NumericNodeType::Approximate)) return 0.0;
  return node_->numeric_value_ref().error();
}

std::vector<Expression> Expression::args() const {
  // GUARDA DE NULO (ver type()): vetor vazio em nulo mascarava propagação de ausência.
  if (node_ == nullptr) reject("Expression: args() sobre Expression nula (propagacao proibida)");
  std::vector<Expression> out;
  out.reserve(node_->arg_size());
  for (std::size_t i = 0; i < node_->arg_size(); ++i) out.emplace_back(node_->arg_at(i));
  return out;
}

bool Expression::operator==(const Expression& other) const {
  return expr_equal(*this, other);
}

// [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho.
Expression::~Expression() = default;
// [ROM-01 C] Construtor NodePtr fora de linha.
Expression::Expression(NodePtr node) : node_(std::move(node)) {}
Expression::Expression(const Expression&) = default;
Expression::Expression(Expression&&) = default;
Expression& Expression::operator=(const Expression&) = default;
Expression& Expression::operator=(Expression&&) = default;

namespace {

/**
 * @details Constrói um nó n-ário a partir de operandos, sem reter ponteiros do chamador.
 * @param type Tipo do nó.
 * @param fn_kind Enumerador Fn, ou None.
 * @param operands Operandos.
 * @param count Quantidade de operandos.
 * @param context Contexto para recusa de operando nulo.
 * @return Nó construído.
 */
Expression build_nary(NodeIdentity type, FnKind fn_kind, const Expression* operands,
                      std::size_t count, const char* context) {
  auto node = new_node(type);
  if (fn_kind != FnKind::None) node->fn_payload_ref().kind = fn_kind;
  node->arg_reserve(count);  // [PERF] count e' conhecido: sem crescimento 1->2->4 por push_operand
  for (std::size_t index = 0; index < count; ++index) push_operand(node, operands[index], context);
  return Expression(adopt(std::move(node)));
}

/**
 * @details Constrói um nó Add a partir de um vetor de termos.
 * @param terms Termos do nó.
 * @return Nó Add construído.
 */
Expression build_add(const std::vector<Expression>& terms) {
  return build_nary(identity_of(AlgebraicNodeType::Add), FnKind::None, terms.data(), terms.size(), "add");
}

/**
 * @details Constrói um nó Mul a partir de um vetor de fatores.
 * @param factors Fatores do nó.
 * @return Nó Mul construído.
 */
Expression build_mul(const std::vector<Expression>& factors) {
  return build_nary(identity_of(AlgebraicNodeType::Mul), FnKind::None, factors.data(), factors.size(), "mul");
}

}  // namespace

// --- Construtores -----------------------------------------------------------

namespace {
// [STATIC-CACHE] Handles estáticos compartilhados para os inteiros -16..16 e os
// símbolos x, y, z, a, b (os mais quentes do motor): a AST é IMUTÁVEL, logo
// compartilhar o nó entre chamadas é seguro (só o refcount intrusivo sobe).
// Evita UMA alocação de Node por chamada de number()/symbol() — medido no
// alloc_stress (ode_lin2). Contrato single-thread (902a475): sem lock; a
// inicialização preguiçosa com flag só roda na primeira chamada.
// Range -16..16 (33 nós): coeficientes fora da faixa pagam uma alocação
// de Node por chamada — aceito em troca de um cache pequeno.
constexpr long long kStaticNumberMin = -16;
constexpr long long kStaticNumberMax = 16;
constexpr std::size_t kStaticNumberCount =
    static_cast<std::size_t>(kStaticNumberMax - kStaticNumberMin + 1);
Expression g_static_numbers[kStaticNumberCount];
bool g_static_numbers_ready = false;
Expression g_static_symbols[5];
bool g_static_symbols_ready = false;

/**
 * @details Constrói um nó Rational a partir de um long long.
 * @param value Valor inteiro.
 * @return Nó Rational construído.
 */
Expression make_number_node(long long value) {
  auto node = new_node(identity_of(NumericNodeType::Rational));
  node->numeric_value_ref() = NumericValue(Rational(value));
  return Expression(adopt(std::move(node)));
}

/**
 * @details Constrói um nó Symbol a partir de texto.
 * @param name Nome do símbolo.
 * @return Nó Symbol construído.
 */
Expression make_symbol_node(std::string_view name) {
  auto node = new_node(identity_of(AtomicNodeType::Symbol));
  node->symbol_id_ref() = Identifier(name);
  return Expression(adopt(std::move(node)));
}
}  // namespace

Expression symbol(std::string_view name) {
  // '#' marca sufixo GERADO (renomeação alfa, C#N de condições); usuário não usa.
  if (std::string_view(name).find('#') != std::string_view::npos)
    reject("symbol: nome de usuario nao pode conter '#' — pertence ao gerador");
  static const char* const kCachedNames[5] = {"x", "y", "z", "a", "b"};
  for (std::size_t i = 0; i < 5; ++i)
    if (name == kCachedNames[i]) {
      if (!g_static_symbols_ready) {
        for (std::size_t j = 0; j < 5; ++j) g_static_symbols[j] = make_symbol_node(kCachedNames[j]);
        g_static_symbols_ready = true;
      }
      return g_static_symbols[i];
    }
  return make_symbol_node(name);
}

Expression symbol(const Identifier& id) {
  auto node = new_node(identity_of(AtomicNodeType::Symbol));
  node->symbol_id_ref() = id;
  return Expression(adopt(std::move(node)));
}

Expression constant(std::string_view name) {
  auto node = new_node(identity_of(AtomicNodeType::Constant));
  node->symbol_id_ref() = Identifier(name);
  return Expression(adopt(std::move(node)));
}

Expression approximate(double value) {
  auto node = new_node(identity_of(NumericNodeType::Approximate));
  node->numeric_value_ref() = NumericValue::machine(value);
  return Expression(adopt(std::move(node)));
}

Expression approximate(double value, double error) {
  auto node = new_node(identity_of(NumericNodeType::Approximate));
  node->numeric_value_ref() = NumericValue::machine_with_error(value, error);
  return Expression(adopt(std::move(node)));
}

double approximate_value(const Expression& value) {
  return is_approximate(value) ? value.numeric_payload() : 0.0;
}

bool is_approximate(const Expression& value) {
  return !value.is_null() && value.type() == identity_of(NumericNodeType::Approximate);
}



Expression complex_number(const Expression& real_part, const Expression& imaginary_part) {
  const Expression parts[] = {real_part, imaginary_part};
  // Operando nulo e entrada invalida (D17); a rejeicao vive em push_operand.
  return build_nary(identity_of(NumericNodeType::Complex), FnKind::None, parts, 2, "complex_number");
}

bool is_complex_number(const Expression& value) {
  return !value.is_null() && value.type() == identity_of(NumericNodeType::Complex);
}

std::optional<Expression> complex_real_part(const Expression& value) {
  if (!is_complex_number(value) || ast_arg_count(value) == 0) return std::nullopt;
  return ast_arg_at(value, 0);
}

std::optional<Expression> complex_imaginary_part(const Expression& value) {
  if (!is_complex_number(value) || ast_arg_count(value) < 2) return std::nullopt;
  return ast_arg_at(value, 1);
}

Expression number(long long value) {
  if (value >= kStaticNumberMin && value <= kStaticNumberMax) {
    if (!g_static_numbers_ready) {
      for (std::size_t i = 0; i < kStaticNumberCount; ++i)
        g_static_numbers[i] = make_number_node(kStaticNumberMin + static_cast<long long>(i));
      g_static_numbers_ready = true;
    }
    return g_static_numbers[static_cast<std::size_t>(value - kStaticNumberMin)];
  }
  return make_number_node(value);
}

Expression rational(long long numerator, long long denominator) {
  if (denominator == 1) return number(numerator);  // inteiro: reusa o cache estático
  auto node = new_node(identity_of(NumericNodeType::Rational));
  node->numeric_value_ref() = NumericValue(Rational(numerator, denominator));
  return Expression(adopt(std::move(node)));
}

// Coeficientes arbitrários (D7): mesma construção, corpo vindo de Integer.
Expression number(const Integer& value) {
  if (value.fits_long_long()) {
    const long long as_ll = value.to_long_long();
    if (as_ll >= kStaticNumberMin && as_ll <= kStaticNumberMax) return number(as_ll);
  }
  auto node = new_node(identity_of(NumericNodeType::Rational));
  node->numeric_value_ref() = NumericValue(Rational(value));
  return Expression(adopt(std::move(node)));
}

Expression rational(const Integer& numerator, const Integer& denominator) {
  auto node = new_node(identity_of(NumericNodeType::Rational));
  node->numeric_value_ref() = NumericValue(Rational(numerator, denominator));
  return Expression(adopt(std::move(node)));
}

Expression make_add(const std::vector<Expression>& terms) { return build_add(terms); }

Expression make_mul(const std::vector<Expression>& factors) { return build_mul(factors); }

Expression make_pow(const Expression& base, const Expression& exponent) {
  // [POW-TOWER] Dobra de construcao de (b^m)^n para b^(m*n), espelhando as guardas
  // que simplify ja usa: fold_pow (arith_fold.cpp) e tower_self_pow_rule
  // (integrate.cpp) fundem SOMENTE com expoente externo INTEIRO (produto iterado,
  // sem cruzar cortes de ramo do log principal). Expoente externo fracionario
  // exigiria positividade declarada (nested_power_rule, trigonometric.cpp),
  // canal que make_pow nao tem — fica aninhado, como antes. DEC-13/DEC-09:
  // produto combinado 0 (m==0 ou n==0) e base interna literal 0 com expoente
  // nao positivo ficam aninhados (0^0-related); bases estendidas tambem.
  if (!base.is_null() && !exponent.is_null() &&
      base.type() == identity_of(AlgebraicNodeType::Pow) && ast_arg_count(base) == 2u) {
    const auto inner_exp = ast_arg_at(base, 1).try_rational();
    const auto outer_exp = exponent.try_rational();
    if (inner_exp && outer_exp && outer_exp->is_integer() && !inner_exp->is_zero() &&
        !outer_exp->is_zero()) {
      const Expression inner_base = ast_arg_at(base, 0);
      const auto zero_base = inner_base.try_rational();
      const bool zero_base_bad = zero_base && zero_base->is_zero() &&
                                 (inner_exp->sign() <= 0 || outer_exp->sign() <= 0);
      if (!zero_base_bad && !is_extended(inner_base)) {
        auto rational_expr = [](const Rational& value) {
          return value.is_integer() ? number(value.numerator())
                                    : rational(value.numerator(), value.denominator());
        };
        // Ambos inteiros sobre base racional: avalia sequencialmente (interno,
        // depois externo) em vez de b^(m*n) — preserva o comportamento de
        // ramo/polo da sequencia e fecha (2^-1)^-1 -> 2, (2^3)^2 -> 64.
        // Tetos iguais aos de num_detail::exact_power (num_detail.cpp).
        auto exact_integer_power = [](const Rational& b, const Rational& e) -> std::optional<Rational> {
          if (!e.is_integer() || !e.numerator().fits_long_long()) return std::nullopt;
          const long long exp_ll = e.numerator().to_long_long();
          if (exp_ll == 0 || exp_ll > 64 || exp_ll < -64) return std::nullopt;
          if (b.numerator().bit_length() > 4096 || b.denominator().bit_length() > 4096)
            return std::nullopt;
          if (b.is_zero() && exp_ll < 0) return std::nullopt;
          const unsigned magnitude = static_cast<unsigned>(exp_ll < 0 ? -exp_ll : exp_ll);
          const Integer num = b.numerator().pow(magnitude);
          const Integer den = b.denominator().pow(magnitude);
          return exp_ll < 0 ? Rational(den, num) : Rational(num, den);
        };
        if (inner_exp->is_integer() && zero_base) {
          if (const auto inner_value = exact_integer_power(*zero_base, *inner_exp))
            if (const auto outer_value = exact_integer_power(*inner_value, *outer_exp))
              return rational_expr(*outer_value);
        }
        const Rational combined(inner_exp->numerator() * outer_exp->numerator(),
                                inner_exp->denominator() * outer_exp->denominator());
        if (combined.is_one()) return inner_base;  // (b^(1/n))^n == b, n inteiro (zero guardado acima)
        // Recursao por make_pow: base interna Pow fundida por sua vez.
        return make_pow(inner_base, rational_expr(combined));
      }
    }
  }
  const Expression operands[] = {base, exponent};
  return build_nary(identity_of(AlgebraicNodeType::Pow), FnKind::None, operands, 2, "pow");
}

Expression make_fn(FnKind kind, const std::vector<Expression>& args) {
  return build_nary(identity_of(FunctionalNodeType::Fn), kind, args.data(), args.size(), "make_fn");
}

Expression lambda(const std::vector<Identifier>& parameters, const Expression& body) {
  auto node = new_node(identity_of(FunctionalNodeType::Lambda));
  // Parametros sao identidades atomicas, guardadas como nos Symbol folha.
  for (const auto& parameter : parameters) {
    auto leaf = new_node(identity_of(AtomicNodeType::Symbol));
    leaf->symbol_id_ref() = parameter;
    { const Expression leaf_expr(adopt(std::move(leaf))); node->arg_push_back(leaf_expr.node()); note_child_depth(node, leaf_expr); }
  }
  push_operand(node, body, "lambda");
  return Expression(adopt(std::move(node)));
}

Expression apply_function(const Expression& function_term,
                          const std::vector<Expression>& arguments) {
  auto node = new_node(identity_of(FunctionalNodeType::Apply));
  push_operand(node, function_term, "apply_function");
  for (const auto& argument : arguments) push_operand(node, argument, "apply_function");
  return Expression(adopt(std::move(node)));
}

NodeIdentity expression_head(const Expression& expression) {
  if (expression.is_null()) return identity_of(NumericNodeType::Rational);
  return expression.type();
}

Expression add(std::initializer_list<Expression> terms) {
  return build_add(std::vector<Expression>(terms));
}

Expression mul(std::initializer_list<Expression> factors) {
  return build_mul(std::vector<Expression>(factors));
}

// --- Operadores -------------------------------------------------------------

Expression operator+(Expression a) { return a; }
Expression operator-(const Expression& a) { return mul({number(-1), a}); }   // [CONSTREF] sem cópia do parâmetro

Expression operator+(const Expression& a, const Expression& b) { return add({a, b}); }
Expression operator-(const Expression& a, const Expression& b) { return add({a, -b}); }
Expression operator*(const Expression& a, const Expression& b) { return mul({a, b}); }
Expression operator/(const Expression& a, const Expression& b) {
  return mul({a, pow(b, -1LL)});
}
Expression operator^(const Expression& a, const Expression& b) { return pow(a, b); }

Expression pow(const Expression& base, const Expression& exponent) {
  return make_pow(base, exponent);
}

Expression pow(const Expression& base, long long exponent) {
  return make_pow(base, number(exponent));
}

#define SYMMATH_FN(kind, fname) \
  Expression fname(const Expression& x) { return make_fn(FnKind::kind, {x}); }

SYMMATH_FN(Sin, sin)
SYMMATH_FN(Cos, cos)
SYMMATH_FN(Tan, tan)
SYMMATH_FN(ArcSin, arcsin)
SYMMATH_FN(ArcSinh, arcsinh)
SYMMATH_FN(ArcCosh, arccosh)
SYMMATH_FN(ArcTanh, arctanh)
SYMMATH_FN(ArcCos, arccos)
SYMMATH_FN(ArcTan, arctan)
SYMMATH_FN(Erf, erf)
SYMMATH_FN(Floor, floor)
SYMMATH_FN(Ceiling, ceiling)
SYMMATH_FN(Conj, conj)
SYMMATH_FN(Sign, sign)
SYMMATH_FN(Sinh, sinh)
SYMMATH_FN(Cosh, cosh)
SYMMATH_FN(Tanh, tanh)
SYMMATH_FN(Exp, exp)
SYMMATH_FN(Log, log)
SYMMATH_FN(Gamma, gamma)
SYMMATH_FN(Abs, abs)
SYMMATH_FN(Si, si)
SYMMATH_FN(Ei, ei)

#undef SYMMATH_FN

Expression beta(const Expression& a, const Expression& b) { return make_fn(FnKind::Beta, {a, b}); }

Expression bessel_j(const Expression& order, const Expression& argument) {
  return make_fn(FnKind::BesselJ, {order, argument});
}

Expression bessel_y(const Expression& order, const Expression& argument) {
  return make_fn(FnKind::BesselY, {order, argument});
}

Expression hypergeometric_2f1(const Expression& a, const Expression& b, const Expression& c,
                              const Expression& z) {
  return make_fn(FnKind::Hypergeometric2F1, {a, b, c, z});
}

Expression sqrt(const Expression& x) { return pow(x, rational(1, 2)); }

// Açúcar estructural DEC-06=B: los cuatro recíprocos son POW con expoente −1 sobre la función
// análoga — nada de enum, nada de estado; pura construcción (ver doc del header para sus
// implicaciones en matching/impresión).
Expression sec(const Expression& x) { return pow(cos(x), number(-1)); }
Expression csc(const Expression& x) { return pow(sin(x), number(-1)); }
Expression sech(const Expression& x) { return pow(cosh(x), number(-1)); }
Expression csch(const Expression& x) { return pow(sinh(x), number(-1)); }
Expression coth(const Expression& x) {
  return make_mul({cosh(x), pow(sinh(x), number(-1))});
}

// --- Utilitarios ------------------------------------------------------------

// Igualdade estrutural COMPLETA: além de tipo e operandos, le os payloads discriminantes que
// structural_order já usa (extended_kind, numeric_payload bit-exato, fn_payload.identity) — F1:
// +inf nunca pode ser igual a Indeterminate, approx(0.5) != approx(0.25), f != g.
bool is_equal(const Expression& a, const Expression& b) { return expr_equal(a, b); }

bool is_equal(const std::optional<Expression>& a, const Expression& b) {
  return a.has_value() && expr_equal(*a, b);
}

bool is_equal(const Expression& a, const std::optional<Expression>& b) {
  return b.has_value() && expr_equal(a, *b);
}

bool is_equal(const std::optional<Expression>& a, const std::optional<Expression>& b) {
  return a.has_value() == b.has_value() && (!a || expr_equal(*a, *b));
}

bool expr_equal(const Expression& a, const Expression& b) {
  if (a.node() == b.node()) return true;   // [PERF] mesmo no imutavel: igual por identidade
  if (a.is_null() || b.is_null()) return a.is_null() && b.is_null();
  if (a.type() != b.type()) return false;
  
    
  // Switch por família -> subtipo (a.type() == b.type() já garantido acima),
  // cobrindo todos os itens de cada família. Ramos Fn/Relation/LogicalOp/
  // Boolean NÃO retornam: caem na comparação de filhos abaixo, como antes.
  switch (a.type().family) {
    case NodeFamily::Numeric:
      switch (static_cast<NumericNodeType>(a.type().subtype)) {
        case NumericNodeType::Rational:
          return a.rational_value() == b.rational_value();
        case NumericNodeType::Approximate:
          return numeric_payload_bits(a.numeric_payload()) == numeric_payload_bits(b.numeric_payload());
        case NumericNodeType::Extended:
          return a.node()->extended_ref() == b.node()->extended_ref();
        case NumericNodeType::Complex:
        case NumericNodeType::SpecialFunction:  // reservado
        case NumericNodeType::Count: break;
      }
      break;
    case NodeFamily::Atomic:
      switch (static_cast<AtomicNodeType>(a.type().subtype)) {
        case AtomicNodeType::Symbol:
        case AtomicNodeType::Constant:
          return a.symbol_identity() == b.symbol_identity();
        case AtomicNodeType::Count: break;
      }
      break;
    case NodeFamily::Algebraic:
      switch (static_cast<AlgebraicNodeType>(a.type().subtype)) {
        case AlgebraicNodeType::Add:
        case AlgebraicNodeType::Mul:
        case AlgebraicNodeType::Pow:
        case AlgebraicNodeType::RootOf:
        case AlgebraicNodeType::Count: break;
      }
      break;
    case NodeFamily::Functional:
      switch (static_cast<FunctionalNodeType>(a.type().subtype)) {
        case FunctionalNodeType::Fn:
          if (a.fn_kind() != b.fn_kind()) return false;
          if (a.node()->fn_payload_ref().identity != b.node()->fn_payload_ref().identity) return false;   // funções custom
          break;
        case FunctionalNodeType::Lambda:
        case FunctionalNodeType::Apply:
        case FunctionalNodeType::Count: break;
      }
      break;
    case NodeFamily::Evaluation:
      switch (static_cast<EvaluationNodeType>(a.type().subtype)) {
        case EvaluationNodeType::Hold:
        case EvaluationNodeType::Inactive:
        case EvaluationNodeType::Count: break;
      }
      break;
    case NodeFamily::Structural:
      switch (static_cast<StructuralNodeType>(a.type().subtype)) {
        case StructuralNodeType::List:
        case StructuralNodeType::Piecewise:
        case StructuralNodeType::Count: break;
      }
      break;
    case NodeFamily::Calculus:
      switch (static_cast<CalculusNodeType>(a.type().subtype)) {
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
      switch (static_cast<LinearAlgebraNodeType>(a.type().subtype)) {
        case LinearAlgebraNodeType::Matrix:
        case LinearAlgebraNodeType::Tensor:  // reservado
        case LinearAlgebraNodeType::Count: break;
      }
      break;
    case NodeFamily::Logic:
      switch (static_cast<LogicNodeType>(a.type().subtype)) {
        case LogicNodeType::Relation:
        case LogicNodeType::LogicalOp:
          if (a.node()->relation_ref() != b.node()->relation_ref()) return false;
          break;
        case LogicNodeType::Boolean:
          if (a.node()->boolean_value_ref() != b.node()->boolean_value_ref()) return false;
          break;
        case LogicNodeType::Count: break;
      }
      break;
    case NodeFamily::Quantum:  // família inteira reservada
    case NodeFamily::Count: break;
  }
  if (ast_arg_count(a) != ast_arg_count(b)) return false;
  for (std::size_t i = 0; i < ast_arg_count(a); ++i)
    if (!expr_equal(ast_arg_at(a, i), ast_arg_at(b, i))) return false;
  return true;
}

std::size_t count_nodes(const Expression& e) {
  if (e.is_null()) return 0;
  std::size_t total = 1;
  for (std::size_t i = 0; i < ast_arg_count(e); ++i) total += count_nodes(ast_arg_at(e, i));
  return total;
}

}  // namespace symmath

// [ROM-02] Instancias explicitas dos vetores do nucleo (par com os extern template dos headers);
// fora do namespace symmath, como exige a regra de instancia explicita para templates da std.
template class std::vector<symmath::Expression>;
template class std::vector<symmath::NodePtr>;
// vector<vector<Expression>>: SEM instancia explicita aqui — matrix.cpp
// instancia o copy-ctor (eigen.cpp depende dele); com -Os/-Oz o GCC não
// o emite, por isso matrix.cpp vai em -O3 no cross (ver CMakeLists.txt).
