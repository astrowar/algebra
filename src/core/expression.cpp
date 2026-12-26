// Nucleo: construcao da AST e igualdade estrutural. Nenhum texto participa da
// semantica; a impressao vive em core/format.cpp.
#include "symmath/core/expression.hpp"
#include "symmath/core/trap.hpp"
#include "internal/ast_args.hpp"
#include "internal/node_build.hpp"

#include <algorithm>
#include <cstring>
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

const char* node_type_name(NodeType type) {
  switch (type) {
    case NodeType::Rational: return "rational";
    case NodeType::Symbol: return "symbol";
    case NodeType::Constant: return "constant";
    case NodeType::Add: return "add";
    case NodeType::Mul: return "mul";
    case NodeType::Pow: return "pow";
    case NodeType::Fn: return "fn";
    case NodeType::Lambda: return "lambda";
    case NodeType::Apply: return "apply";
    case NodeType::Hold: return "hold";
    case NodeType::List: return "list";
    case NodeType::Derivative: return "derivative";
    case NodeType::RootOf: return "rootof";
    case NodeType::Complex: return "complex";
    case NodeType::Numeric: return "numeric";
    case NodeType::Extended: return "extended";
    case NodeType::Piecewise: return "piecewise";
    case NodeType::Inactive: return "inactive";
  }
  return "?";
}

NodeCategory node_category(NodeType type) {
  switch (type) {
    case NodeType::Rational: case NodeType::Symbol: case NodeType::Constant:
    case NodeType::Complex: case NodeType::Numeric: case NodeType::Extended:
      return NodeCategory::Atom;
    case NodeType::Add: case NodeType::Mul: case NodeType::Pow:
      return NodeCategory::Algebraic;
    case NodeType::Fn: case NodeType::Lambda: case NodeType::Apply:
      return NodeCategory::Function;
    case NodeType::List: case NodeType::Derivative: case NodeType::Piecewise:
    case NodeType::RootOf:
      return NodeCategory::Structure;
    case NodeType::Hold: case NodeType::Inactive:
      return NodeCategory::Wrapper;
  }
  return NodeCategory::Atom;  // inatingível: todos os enumeradores cobertos
}

const char* node_category_name(NodeCategory category) {
  switch (category) {
    case NodeCategory::Atom: return "atom";
    case NodeCategory::Algebraic: return "algebraic";
    case NodeCategory::Function: return "function";
    case NodeCategory::Structure: return "structure";
    case NodeCategory::Wrapper: return "wrapper";
  }
  return "?";
}

std::optional<RelationKind> relation_kind_of(FnKind kind) {
  switch (kind) {
    case FnKind::EvEqual: return RelationKind::Equal;
    case FnKind::EvNotEqual: return RelationKind::NotEqual;
    case FnKind::EvLess: return RelationKind::Less;
    case FnKind::EvGreater: return RelationKind::Greater;
    case FnKind::EvGreaterEq: return RelationKind::GreaterEq;
    case FnKind::EvLessEq: return RelationKind::LessEq;
    case FnKind::EvAnd: return RelationKind::And;
    case FnKind::EvOr: return RelationKind::Or;
    case FnKind::EvNot: return RelationKind::Not;
    case FnKind::None: case FnKind::Sin: case FnKind::Cos: case FnKind::Tan:
    case FnKind::ArcSin: case FnKind::ArcCos: case FnKind::ArcTan:
    case FnKind::Sinh: case FnKind::Cosh: case FnKind::Tanh: case FnKind::Exp:
    case FnKind::Log: case FnKind::Gamma: case FnKind::Abs: case FnKind::Erf:
    case FnKind::Floor: case FnKind::Sign: case FnKind::BigO: case FnKind::Sum:
    case FnKind::Product: case FnKind::Binomial: case FnKind::HarmonicNumber:
    case FnKind::Zeta: case FnKind::PolyGamma: case FnKind::Beta: case FnKind::Si:
    case FnKind::Ei: case FnKind::LambertW: case FnKind::LambertWm1:
    case FnKind::ZetaDeriv: case FnKind::IndefiniteIntegral:
      return std::nullopt;
  }
  return std::nullopt;
}

FnKind fn_kind_of(RelationKind kind) {
  switch (kind) {
    case RelationKind::Equal: return FnKind::EvEqual;
    case RelationKind::NotEqual: return FnKind::EvNotEqual;
    case RelationKind::Less: return FnKind::EvLess;
    case RelationKind::Greater: return FnKind::EvGreater;
    case RelationKind::GreaterEq: return FnKind::EvGreaterEq;
    case RelationKind::LessEq: return FnKind::EvLessEq;
    case RelationKind::And: return FnKind::EvAnd;
    case RelationKind::Or: return FnKind::EvOr;
    case RelationKind::Not: return FnKind::EvNot;
  }
  return FnKind::None;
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
    case FnKind::EvEqual: return "==";
    case FnKind::EvNotEqual: return "!=";
    case FnKind::EvLess: return "<";
    case FnKind::EvGreater: return ">";
    case FnKind::EvGreaterEq: return ">=";
    case FnKind::EvLessEq: return "<=";
    case FnKind::EvAnd: return "and";
    case FnKind::EvOr: return "or";
    case FnKind::EvNot: return "not";
    case FnKind::BigO: return "O";
    case FnKind::Sum: return "sum";
    case FnKind::Product: return "product";
    case FnKind::Binomial: return "binomial";
    case FnKind::HarmonicNumber: return "harmonic_number";
    case FnKind::Zeta: return "zeta";
    case FnKind::PolyGamma: return "polygamma";
    case FnKind::Beta: return "beta";
    case FnKind::Si: return "si";
    case FnKind::Ei: return "ei";
    case FnKind::LambertW: return "W";
    case FnKind::LambertWm1: return "Wm1";
    case FnKind::ZetaDeriv: return "zeta_deriv";
    case FnKind::IndefiniteIntegral: return "intg";
  }
  return "?";
}

std::vector<std::string_view> catalog_fn_names() {
  // Lista derivada do mesmo switch que imprime: não há uma segunda verdade sobre nomes.
  std::vector<std::string_view> names;
  for (int k = static_cast<int>(FnKind::None) + 1;   // pula None (sem nome)
       k <= static_cast<int>(FnKind::IndefiniteIntegral); ++k) {   // [INDEF-INTEGRAL] ultimo do catalogo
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
       k <= static_cast<int>(FnKind::IndefiniteIntegral); ++k) {   // [INDEF-INTEGRAL] ate o fim do catalogo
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
void node_construct_payload(Node* node, NodeType type) {
  switch (type) {
    case NodeType::Rational:
    case NodeType::Numeric: new (&node->value) NumericValue(); break;   // [F6] um campo, dois tipos
    case NodeType::Symbol:
    case NodeType::Constant: new (&node->symbol_id) Identifier(); break;
    case NodeType::Fn: new (&node->fn_payload) FnPayload(); break;
    case NodeType::Extended: new (&node->extended) ExtendedKind(ExtendedKind::Indeterminate); break;

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:
    default: break;   // storage cru: payload inexistente para este tipo
  }
}
/**
 * @details Destrói o membro ativo do payload conforme o tipo do nó.
 * @param node Nó a destruir.
 */
void node_destroy_payload(Node* node) {
  switch (node->type) {
    case NodeType::Rational:
    case NodeType::Numeric: node->value.~NumericValue(); break;         // [F6] simétrico ao ctor
    case NodeType::Symbol:
    case NodeType::Constant: node->symbol_id.~Identifier(); break;
    case NodeType::Fn: node->fn_payload.~FnPayload(); break;

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Extended:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:
    default: break;   // triviais ou sem membro: nada a destruir
  }
}
}  // namespace

Node::Node(NodeType node_type) : type(node_type) {
  node_construct_payload(this, type);
}

Node::Node(const Node& other) : type(other.type), args(other.args) {
  node_construct_payload(this, type);
  switch (type) {
    case NodeType::Rational:
    case NodeType::Numeric: new (&value) NumericValue(other.value); break;   // [F6]
    case NodeType::Symbol:
    case NodeType::Constant: new (&symbol_id) Identifier(other.symbol_id); break;
    case NodeType::Fn: new (&fn_payload) FnPayload(other.fn_payload); break;
    case NodeType::Extended: new (&extended) ExtendedKind(other.extended); break;

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:
    default: break;
  }
}

Node::Node(Node&& other) noexcept : type(other.type), args(std::move(other.args)) {
  node_construct_payload(this, type);
  switch (type) {
    case NodeType::Rational:
    case NodeType::Numeric: new (&value) NumericValue(std::move(other.value)); break;   // [F6]
    case NodeType::Symbol:
    case NodeType::Constant: new (&symbol_id) Identifier(std::move(other.symbol_id)); break;
    case NodeType::Fn: new (&fn_payload) FnPayload(std::move(other.fn_payload)); break;
    case NodeType::Extended: new (&extended) ExtendedKind(other.extended); break;

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:
    default: break;
  }
}

Node::~Node() {
  node_destroy_payload(this);
  constexpr std::size_t kCapacity = 64;
  if (args.size() > kCapacity) return;   // cond. (4): status quo documentado

  NodePtr pending[kCapacity];            // slots VAZIOS: pilha, zero heap
  std::size_t top = 0;
  for (NodePtr& child : args) pending[top++] = std::move(child);   // cond. (1)
  args.clear();                          // libera o buffer (free, não alloc)

  while (top != 0) {
    --top;
    NodePtr victim = std::move(pending[top]);   // posse real até aqui (cond. 3)
    const auto& kids = victim->args;
    if (kids.empty() || victim.use_count() != 1) continue;         // cond. (2)
    auto& mutable_kids = const_cast<std::vector<NodePtr>&>(kids);  // dono exclusivo provado
    while (!mutable_kids.empty() && top < kCapacity) {
      pending[top++] = std::move(mutable_kids.back());             // cond. (1)
      mutable_kids.pop_back();
    }
    // Fim do escopo: victim liberado com args já drenados => liberação O(1), sem recurse.
  }
}

NodeType Expression::type() const {
  // GUARDA DE NULO: Expression nula é ausência, nunca valor — propagá-la para uma operação
  // é proibido. is_null() é a única sonda legítima; type() em nulo é invariante violada
  // (antes devolvia Rational mágico, mascarando a propagação).
  if (node_ == nullptr) reject("Expression: type() sobre Expression nula (propagacao proibida)");
  return node_->type;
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
  if (node_ == nullptr || node_->type != NodeType::Rational) return std::nullopt;
  return node_->value.to_rational();
}

std::optional<Identifier> Expression::try_symbol_identity() const {
  if (node_ == nullptr) return std::nullopt;
  if (node_->type != NodeType::Symbol && node_->type != NodeType::Constant)
    return std::nullopt;
  return node_->symbol_id;
}

std::optional<FnKind> Expression::try_fn_kind() const {
  if (node_ == nullptr || node_->type != NodeType::Fn) return std::nullopt;
  return node_->fn_payload.kind;
}

// [B2] Mesma disciplina dos tres irmaos defensivos: presenca == "o no é desse tipo".
// A fonte do valor é o MESMO campo que numeric_payload() lê — nenhuma segunda verdade aritmética.
std::optional<double> Expression::try_numeric_payload() const {
  if (node_ == nullptr || node_->type != NodeType::Numeric) return std::nullopt;
  /* [F6] MESMA porta do irmão (to_double do campo único): paridade bit-a-bit do [B2] preservada —
   * round-trip Rational/double dentro do variant não altera bits de double. */
  return node_->value.to_double();
}

std::vector<Expression> Expression::args() const {
  // GUARDA DE NULO (ver type()): vetor vazio em nulo mascarava propagação de ausência.
  if (node_ == nullptr) reject("Expression: args() sobre Expression nula (propagacao proibida)");
  std::vector<Expression> out;
  out.reserve(node_->args.size());
  for (const auto& arg : node_->args) out.emplace_back(arg);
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
Expression build_nary(NodeType type, FnKind fn_kind, const Expression* operands,
                      std::size_t count, const char* context) {
  auto node = new_node(type);
  if (fn_kind != FnKind::None) node->fn_payload.kind = fn_kind;
  for (std::size_t index = 0; index < count; ++index) push_operand(node, operands[index], context);
  return Expression(adopt(std::move(node)));
}

/**
 * @details Constrói um nó Add a partir de um vetor de termos.
 * @param terms Termos do nó.
 * @return Nó Add construído.
 */
Expression build_add(const std::vector<Expression>& terms) {
  return build_nary(NodeType::Add, FnKind::None, terms.data(), terms.size(), "add");
}

/**
 * @details Constrói um nó Mul a partir de um vetor de fatores.
 * @param factors Fatores do nó.
 * @return Nó Mul construído.
 */
Expression build_mul(const std::vector<Expression>& factors) {
  return build_nary(NodeType::Mul, FnKind::None, factors.data(), factors.size(), "mul");
}

}  // namespace

// --- Construtores -----------------------------------------------------------

namespace {
// [STATIC-CACHE] Handles estáticos compartilhados para os inteiros -10..10 e os
// símbolos x, y, z, a, b (os mais quentes do motor): a AST é IMUTÁVEL, logo
// compartilhar o nó entre chamadas é seguro (só o refcount intrusivo sobe).
// Evita UMA alocação de Node por chamada de number()/symbol() — medido no
// alloc_stress (ode_lin2). Contrato single-thread (902a475): sem lock; a
// inicialização preguiçosa com flag só roda na primeira chamada.
constexpr long long kStaticNumberMin = -10;
constexpr long long kStaticNumberMax = 10;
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
  auto node = new_node(NodeType::Rational);
  node->value = NumericValue(Rational(value));
  return Expression(adopt(std::move(node)));
}

/**
 * @details Constrói um nó Symbol a partir de texto.
 * @param name Nome do símbolo.
 * @return Nó Symbol construído.
 */
Expression make_symbol_node(std::string_view name) {
  auto node = new_node(NodeType::Symbol);
  node->symbol_id = Identifier(name);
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
  auto node = new_node(NodeType::Symbol);
  node->symbol_id = id;
  return Expression(adopt(std::move(node)));
}

Expression constant(std::string_view name) {
  auto node = new_node(NodeType::Constant);
  node->symbol_id = Identifier(name);
  return Expression(adopt(std::move(node)));
}

Expression approximate(Numeric value) {
  auto node = new_node(NodeType::Numeric);
  // O double viaja como Rational de bits? Não: guardamos o valor em campo próprio para que a
  // fronteira permaneça visível no tipo do nó (é "numeric", nunca "rational").
  node->value = NumericValue(value.value());   // ctor implícito double → MachineReal
  return Expression(adopt(std::move(node)));
}

bool is_approximate(const Expression& value) {
  return !value.is_null() && value.type() == NodeType::Numeric;
}

Numeric numeric_value_of(const Expression& value) {
  if (!is_approximate(value)) return Numeric{};
  return Numeric{value.numeric_payload()};
}

Expression complex_number(const Expression& real_part, const Expression& imaginary_part) {
  const Expression parts[] = {real_part, imaginary_part};
  // Operando nulo e entrada invalida (D17); a rejeicao vive em push_operand.
  return build_nary(NodeType::Complex, FnKind::None, parts, 2, "complex_number");
}

bool is_complex_number(const Expression& value) {
  return !value.is_null() && value.type() == NodeType::Complex;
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
  auto node = new_node(NodeType::Rational);
  node->value = NumericValue(Rational(numerator, denominator));
  return Expression(adopt(std::move(node)));
}

// Coeficientes arbitrários (D7): mesma construção, corpo vindo de Integer.
Expression number(const Integer& value) {
  auto node = new_node(NodeType::Rational);
  node->value = NumericValue(Rational(value));
  return Expression(adopt(std::move(node)));
}

Expression rational(const Integer& numerator, const Integer& denominator) {
  auto node = new_node(NodeType::Rational);
  node->value = NumericValue(Rational(numerator, denominator));
  return Expression(adopt(std::move(node)));
}

Expression make_add(const std::vector<Expression>& terms) { return build_add(terms); }

Expression make_mul(const std::vector<Expression>& factors) { return build_mul(factors); }

Expression make_pow(const Expression& base, const Expression& exponent) {
  const Expression operands[] = {base, exponent};
  return build_nary(NodeType::Pow, FnKind::None, operands, 2, "pow");
}

Expression make_fn(FnKind kind, const std::vector<Expression>& args) {
  return build_nary(NodeType::Fn, kind, args.data(), args.size(), "make_fn");
}

Expression lambda(const std::vector<Identifier>& parameters, const Expression& body) {
  auto node = new_node(NodeType::Lambda);
  // Parametros sao identidades atomicas, guardadas como nos Symbol folha.
  for (const auto& parameter : parameters) {
    auto leaf = new_node(NodeType::Symbol);
    leaf->symbol_id = parameter;
    node->args.push_back(adopt(std::move(leaf)));
  }
  push_operand(node, body, "lambda");
  return Expression(adopt(std::move(node)));
}

Expression apply_function(const Expression& function_term,
                          const std::vector<Expression>& arguments) {
  auto node = new_node(NodeType::Apply);
  push_operand(node, function_term, "apply_function");
  for (const auto& argument : arguments) push_operand(node, argument, "apply_function");
  return Expression(adopt(std::move(node)));
}

NodeType expression_head(const Expression& expression) {
  if (expression.is_null()) return NodeType::Rational;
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
SYMMATH_FN(ArcCos, arccos)
SYMMATH_FN(ArcTan, arctan)
SYMMATH_FN(Erf, erf)
SYMMATH_FN(Floor, floor)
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
  if (a.is_null() || b.is_null()) return a.is_null() && b.is_null();
  if (a.type() != b.type()) return false;
  switch (a.type()) {
    case NodeType::Rational: return a.rational_value() == b.rational_value();
    case NodeType::Symbol:
    case NodeType::Constant: return a.symbol_identity() == b.symbol_identity();
    case NodeType::Extended: return a.node()->extended == b.node()->extended;
    case NodeType::Numeric:
      return numeric_payload_bits(a.numeric_payload()) == numeric_payload_bits(b.numeric_payload());
    case NodeType::Fn: {
      if (a.fn_kind() != b.fn_kind()) return false;
      if (a.node()->fn_payload.identity != b.node()->fn_payload.identity) return false;   // funções custom
      break;
    }

    case NodeType::Add:

    case NodeType::Mul:

    case NodeType::Pow:

    case NodeType::Lambda:

    case NodeType::Apply:

    case NodeType::Hold:

    case NodeType::List:

    case NodeType::Derivative:

    case NodeType::Piecewise:

    case NodeType::Inactive:

    case NodeType::RootOf:

    case NodeType::Complex:
    default: break;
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
