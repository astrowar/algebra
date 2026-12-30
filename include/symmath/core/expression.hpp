// Nucleo simbolico — ESQUELETO (dummy) com semantica tipada.
//
// CONTRATO FUNCIONAL: toda operacao e uma funcao pura sobre valores imutaveis.
// Nao existe estado global, parametros de saida nem modificacao de argumentos;
// resultado ausente e expresso por Expression nula (is_null()).
//
// CONTRATO TIPADO: a AST nao carrega strings na semantica. Numeros sao Literais
// (par de inteiros), simbolos sao Identifier (token atomico de identidade) e
// funcoes elementares sao FnKind (enumerador). Texto aparece somente no formatador
// (core/format.hpp), que e a unica parte do sistema capaz de produzir strings.
#pragma once
#include "symmath/core/api.hpp"

#include <iosfwd>
#include <cstdint>
#include <optional>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "symmath/core/identifier.hpp"
#include "symmath/core/numeric_facade.hpp"   // [F6] NumericValue na união: UM campo numérico por nó
#include "symmath/core/numeric_value.hpp"
#include "symmath/core/rational_value.hpp"
#include "symmath/core/trap.hpp"
// Identidade de nó por famílias (docs/nodes.md): Node::type é NodeIdentity
// (família + subtipo), não um enum plano. Os enums de família são append-only.
#include "symmath/core/node/node_family.hpp"
#include "symmath/core/node/node_identity_fwd.hpp"
#include "symmath/core/node/types/algebraic_node.hpp"
#include "symmath/core/node/types/atomic_node.hpp"
#include "symmath/core/node/types/calculus_node.hpp"
#include "symmath/core/node/types/evaluation_node.hpp"
#include "symmath/core/node/types/functional_node.hpp"
#include "symmath/core/node/types/linear_algebra_node.hpp"
#include "symmath/core/node/types/logic_node.hpp"
#include "symmath/core/node/types/numeric_node.hpp"
#include "symmath/core/node/types/quantum_node.hpp"
#include "symmath/core/node/types/structural_node.hpp"
#include "symmath/core/expression_enums.hpp"   // enums + predicados de familia (camada leve)
#include "symmath/core/intrusive_ptr.hpp"       // IntrusivePtr / NodePtr (camada leve)

namespace symmath {

// Predicado de identidade: o substituto de `type == NodeType::X` após a
// migração para NodeIdentity. Compara a identidade completa (família +
// subtipo) — nunca só o ordinal do subtipo.
template <typename FamilyEnum>
constexpr bool is_kind(NodeIdentity identity, FamilyEnum subtype) {
  return identity == identity_of(subtype);
}

// Forma compacta de uma cadeia `is_kind(...) || is_kind(...) || ...` sobre
// subtipos de famílias (possivelmente distintas): um único predicado.
template <typename FamilyEnum>
constexpr bool is_any_of(NodeIdentity identity, FamilyEnum subtype) {
  return identity == identity_of(subtype);
}
/// True quando `identity` é um dos subtipos de família dados (pelo menos um).
template <typename... FamilyEnums>
constexpr bool is_any_of(NodeIdentity identity, FamilyEnums... subtypes) {
  return (is_any_of(identity, subtypes) || ...);
}

struct Node;


/* [NODE-UNION] Arbitragem do dono: cada nó carregava espaço PARA CADA tipo possível
 * (medido: sizeof(Node)=192B; um Símbolo usava ~68B, um Rational ~92B). O payload vira UNIÃO
 * ANONIMA: um membro ativo por tipo, construído/destruído pelo próprio Node conforme `type`.
 * Ciclos de vida manuais (ctor tipado + cópia/movimento por tipo variante); os nomes dos
 * membros racionais/simbólicos/numéricos NÃO mudaram — apenas fn+fn_identity agrupam em
 * `fn_payload.{kind,identity}` (sempre coabitam: catálogo E identidade custom). */
struct FnPayload {
  FnKind kind = FnKind::None;
  Identifier identity;   // preenchido só quando a função é definida pelo usuário
};

// Operand storage for Node: up to 2 children inline (Pow, Fn, binary
// ops -- the overwhelming majority), heap buffer only for wider nodes
// (Add/Mul/List). Eliminates one heap allocation per internal node;
// peak heap in calculus was dominated by these arrays. Exactly 24 B:
// count/capacity live in Node's padding after `depth` (see Node) and
// the accessors are Node methods (arg_size/arg_at/arg_push_back/...),
// keeping sizeof(Node) at the contracted 88 B.
// Defined out-of-line (expression.cpp, after Node is complete): the
// IntrusivePtr members need a complete Node type.
struct NodeArgsStorage {
  NodeArgsStorage() = default;
  ~NodeArgsStorage();
  NodeArgsStorage(const NodeArgsStorage& other, std::uint16_t count);
  NodeArgsStorage(NodeArgsStorage&& other) noexcept;
  NodeArgsStorage& operator=(const NodeArgsStorage&) = delete;
  NodeArgsStorage& operator=(NodeArgsStorage&&) = delete;
  NodePtr inline_[2];
  NodePtr* heap_ = nullptr;
};

struct Node {
  NodeIdentity type = identity_of(NumericNodeType::Rational);
  /* [PERF] Altura da subárvore (folha = 1), mantida em push_operand: fica no
   * padding após `type` (alinhamento 8 da união) — sizeof(Node) segue 88 B.
   * operand_at_depth_ceiling vira leitura O(1) em vez de DFS por inserção.
   * arg_count_ ocupa o resto desse padding (2 B): número de operandos.
   * A capacidade do buffer heap é derivada (arg_reserve aloca sempre
   * next_pow2(n) >= 4, ver arg_capacity()) — nenhum campo extra. */
  std::uint16_t depth = 1;
  std::uint16_t arg_count_ = 0;
  union {
    /* [F6/NODE-VALUE] Medido antes: Rational e double coabitavam como alternativas SEPARADAS da
     * união — dois formatos para "um número". Agora UM campo: NumericValue (variant interno),
     * servindo Numeric::Rational e Numeric::Approximate; Symbol/Constant/Fn seguem com os seus.
     * O ciclo de vida manual continua: o despacho em expression.cpp trata Rational/Approximate
     * como UM caso só. */
    NumericValue value;             // Numeric::Rational | Numeric::Approximate
    Identifier symbol_id;          // Atomic::Symbol | Atomic::Constant
    FnPayload fn_payload;          // Functional::Fn
    ExtendedKind extended;          // Numeric::Extended
    RelationKind relation;          // Logic::Relation | Logic::LogicalOp (And/Or/Not)
    bool boolean_value;             // Logic::Boolean
  };
  NodeArgsStorage args;            // operandos (inline até 2; Pow usa exatamente 2)

  // Operand accessors over `args` + arg_count_ (see above).
  static constexpr std::size_t kArgInlineCapacity = 2;
  std::size_t arg_size() const noexcept { return arg_count_; }
  bool arg_empty() const noexcept { return arg_count_ == 0; }
  NodePtr* arg_data() noexcept { return args.heap_ != nullptr ? args.heap_ : args.inline_; }
  const NodePtr* arg_data() const noexcept { return args.heap_ != nullptr ? args.heap_ : args.inline_; }
  NodePtr& arg_at(std::size_t i) noexcept { return arg_data()[i]; }
  const NodePtr& arg_at(std::size_t i) const noexcept { return arg_data()[i]; }
  NodePtr* arg_begin() noexcept { return arg_data(); }
  const NodePtr* arg_begin() const noexcept { return arg_data(); }
  NodePtr* arg_end() noexcept { return arg_data() + arg_count_; }
  const NodePtr* arg_end() const noexcept { return arg_data() + arg_count_; }
  std::size_t arg_capacity() const noexcept {
    if (args.heap_ == nullptr) return kArgInlineCapacity;
    std::size_t cap = 4;
    while (cap < arg_count_) cap *= 2;
    return cap;
  }
  void arg_clear() noexcept { arg_count_ = 0; }
  void arg_pop_back() noexcept { --arg_count_; }
  NodePtr& arg_back() noexcept { return arg_data()[arg_count_ - 1]; }
  void arg_reserve(std::size_t n);
  void arg_push_back(NodePtr value);

  /**
   * @details Constrói um nó do tipo pedido, construindo só o membro ativo do payload.
   * @param node_type Identidade do nó.
   */
  explicit Node(NodeIdentity node_type);
  /**
   * @details Copia um nó, incluindo payload ativo e filhos.
   * @param other Nó copiado.
   */
  Node(const Node& other);
  /**
   * @details Move um nó, incluindo payload ativo e filhos.
   * @param other Nó movido.
   */
  Node(Node&& other) noexcept;
  /**
   * @details Destrói o nó, destruindo o payload ativo e drenando os filhos iterativamente.
   */
  ~Node();
  /**
   * @details Cópia de nó por atribuição é proibida; nós são imutáveis após adoção.
   */
  Node& operator=(const Node&) = delete;
  /**
   * @details Movimento de nó por atribuição é proibido; nós são imutáveis após adoção.
   */
  Node& operator=(Node&&) = delete;

  // Acesso VALIDADO à união: cada accessor rejeita via trap se a identidade
  // do nó não for a espécie do membro. Único ponto de leitura/escrita do
  // payload fora do ciclo de vida (placement-new/destruição em
  // node_construct_payload/node_destroy_payload) — acesso direto a
  // value/symbol_id/fn_payload/... fora daqueles dois pontos é proibido:
  // membro inativo é storage cru, e lê-lo é UB.
  const NumericValue& numeric_value_ref() const;    // Numeric::Rational | Numeric::Approximate
  NumericValue& numeric_value_ref();
  /// Acesso validado (const) ao payload `symbol_id` (Atomic::Symbol | Atomic::Constant).
  const Identifier& symbol_id_ref() const;          // Atomic::Symbol | Atomic::Constant
  /// Acesso validado (mutável) ao payload `symbol_id` (Atomic::Symbol | Atomic::Constant).
  Identifier& symbol_id_ref();
  /// Acesso validado (const) ao payload `fn_payload` (Functional::Fn).
  const FnPayload& fn_payload_ref() const;          // Functional::Fn
  /// Acesso validado (mutável) ao payload `fn_payload` (Functional::Fn).
  FnPayload& fn_payload_ref();
  /// Acesso validado (mutável) ao payload `extended` (Numeric::Extended).
  ExtendedKind& extended_ref();                     // Numeric::Extended
  /// Acesso validado (const) ao payload `extended` (Numeric::Extended).
  ExtendedKind extended_ref() const;
  /// Acesso validado (mutável) ao payload `relation` (Logic::Relation | Logic::LogicalOp).
  RelationKind& relation_ref();                     // Logic::Relation | Logic::LogicalOp
  /// Acesso validado (const) ao payload `relation` (Logic::Relation | Logic::LogicalOp).
  RelationKind relation_ref() const;
  /// Acesso validado (mutável) ao payload `boolean` (Logic::Boolean).
  bool& boolean_value_ref();                         // Logic::Boolean
  /// Acesso validado (const) ao payload `boolean` (Logic::Boolean).
  bool boolean_value_ref() const;

  // QV2 elo 1 (arbitragem VIA D ratificada — docs/archive/questionario_decisoes.md §APÊNDICE QV2 + fila SZ-P4):
  // DESTRUIÇÃO ITERATIVA da floresta de filhos, heap ±0 (worklist na PILHA, sem alocação
  // nova) colapsando a recursão proporcional à profundidade para O(1) por estrutura restante.
  // Critério-letra 'lista intrusiva reaproveitando os próprios nós' substituído por impossibilidade
  // demonstrada (E1 DAG uso-compartilhado / E2 imutabilidade const observada / E3 UAF antes do
  // irmão ler bytes) — objectivo QV2 preservado integralmente. Definição em expression.cpp.
};

class Expression {
 public:
  /**
   * @details Cria uma expressão nula, que representa ausência.
   */
  SYMMATH_API Expression() = default;
  /**
   * @details Destrói a expressão, liberando a posse do nó.
   */
  SYMMATH_API ~Expression();
  /**
   * @details Copia uma expressão, incrementando a posse do nó.
   * @param other Expressão copiada.
   */
  SYMMATH_API Expression(const Expression&);
  /**
   * @details Move uma expressão, deixando a origem nula.
   * @param other Expressão movida.
   */
  SYMMATH_API Expression(Expression&&);
  /**
   * @details Atribui uma cópia de uma expressão.
   * @param other Expressão copiada.
   * @return Referência ao destino.
   */
  SYMMATH_API Expression& operator=(const Expression&);
  /**
   * @details Atribui por movimento.
   * @param other Expressão movida.
   * @return Referência ao destino.
   */
  SYMMATH_API Expression& operator=(Expression&&);
  /**
   * @details Cria uma expressão adotando um ponteiro de nó.
   * @param node Ponteiro de nó adotado.
   */
  SYMMATH_API explicit Expression(NodePtr node);

  /**
   * @details Testa se a expressão é nula.
   * @return true apenas para ausência.
   */
  SYMMATH_API bool is_null() const { return node_ == nullptr; }
  /**
   * @details Testa se a expressão não é nula.
   * @return true quando há nó.
   */
  SYMMATH_API explicit operator bool() const { return node_ != nullptr; }

  /**
   * @details Retorna o tipo do nó.
   * @return Tipo do nó.
   * @note Expressão nula recusa via trap.
   */
  /**
   * @details Retorna a identidade do nó (família + subtipo).
   * @return Identidade do nó.
   * @note Expressão nula recusa via trap.
   */
  NodeIdentity type() const {
    // GUARDA DE NULO: Expression nula e ausencia, nunca valor -- type() em nulo e
    // invariante violada (is_null() e a unica sonda legitima).
    if (node_ == nullptr) reject("Expression: type() sobre Expression nula (propagacao proibida)");
    return node_->type;
  }
  /**
   * @details Retorna a família do nó.
   * @return Família do nó.
   * @note Expressão nula recusa via trap.
   */
  SYMMATH_API NodeFamily family() const { return type().family; }
  /**
   * @details Retorna o valor racional do nó, ou Rational() quando não é racional.
   * @return Valor racional, ou zero defensivo para outros tipos.
   */
  SYMMATH_API Rational rational_value() const;
  /**
   * @details Retorna o payload aproximado de um nó Numeric, ou 0.0 para outros tipos.
   * @return Payload double; 0.0 defensivo quando não é Numeric.
   * @note Use try_numeric_payload() para distinguir ausência de zero legítimo.
   */
  SYMMATH_API double numeric_payload() const {
    if (!node_ || node_->type != identity_of(NumericNodeType::Approximate)) return 0.0;
    auto approx = node_->numeric_value_ref().to_double();
    return approx ? *approx : 0.0;
  }
  /**
   * @details Retorna a identidade simbólica do nó, ou Identifier() vazio quando não é símbolo/constante.
   * @return Identidade do nó.
   */
  SYMMATH_API Identifier symbol_identity() const;
  /**
   * @details Retorna o enumerador da função do nó Fn, ou FnKind::None quando não é Fn.
   * @return Enumerador da função.
   */
  SYMMATH_API FnKind fn_kind() const;

  /**
   * @details Retorna o racional do nó somente quando é racional.
   * @return Racional presente; nullopt para outros tipos ou nulo.
   */
  SYMMATH_API std::optional<Rational> try_rational() const;
  /**
   * @details Retorna a identidade somente quando é símbolo ou constante.
   * @return Identidade presente; nullopt caso contrário.
   */
  SYMMATH_API std::optional<Identifier> try_symbol_identity() const;
  /**
   * @details Retorna o enumerador somente quando é Fn.
   * @return Enumerador presente; nullopt caso contrário.
   */
  SYMMATH_API std::optional<FnKind> try_fn_kind() const;

  /**
   * @details Retorna o payload aproximado somente quando é Numeric.
   * @return Payload presente; nullopt para outros tipos, incluindo nulo e Extended.
   */
  SYMMATH_API std::optional<double> try_numeric_payload() const;

  /**
   * @details Retorna os operandos diretos do nó.
   * @return Vetor de operandos.
   * @note Expressão nula recusa via trap.
   */
  SYMMATH_API std::vector<Expression> args() const;

  /**
   * @details Testa igualdade estrutural com outra expressão.
   * @param other Expressão comparada.
   * @return true quando tipo, payloads e filhos coincidem.
   */
  SYMMATH_API bool operator==(const Expression& other) const;
  SYMMATH_API bool operator!=(const Expression& other) const { return !(*this == other); }

  /**
   * @details Retorna o ponteiro de nó interno.
   * @return Referência ao NodePtr.
   */
  SYMMATH_API const NodePtr& node() const { return node_; }

 private:
  NodePtr node_;
};

/**
 * @details Projeta um nó Logic::Relation na sua espécie.
 * @param expression Expressão consultada.
 * @return Espécie; nullopt quando não é nó Relation.
 */
SYMMATH_API std::optional<RelationKind> relation_kind_of(const Expression& expression);

/**
 * @details Projeta um nó Logic::LogicalOp na sua espécie (And/Or/Not).
 * @param expression Expressão consultada.
 * @return Espécie; nullopt quando não é nó LogicalOp.
 */
SYMMATH_API std::optional<RelationKind> logic_op_of(const Expression& expression);

// --- Construtores (funcoes puras) ------------------------------------------

/**
 * @details Cria um nó Symbol a partir de texto.
 * @param name Nome do símbolo.
 * @note Texto vazio ou com '#' recusa via trap.
 */
SYMMATH_API Expression symbol(std::string_view name);
/**
 * @details Cria um nó Symbol a partir de um token atômico.
 * @param id Identidade do símbolo.
 */
SYMMATH_API Expression symbol(const Identifier& id);
/**
 * @details Cria um nó Constant com identidade textual sem valor numérico.
 * @param name Nome da constante.
 */
SYMMATH_API Expression constant(std::string_view name);
/**
 * @details Cria um nó Complex com partes real e imaginária.
 * @param real_part Parte real.
 * @param imaginary_part Parte imaginária.
 */
SYMMATH_API Expression complex_number(const Expression& real_part, const Expression& imaginary_part);
/**
 * @details Cria um nó Numeric a partir de um valor aproximado explícito.
 * @param value Valor aproximado.
 * @note Porta opt-in: exatos nunca aceitam double implicitamente.
 */
SYMMATH_API Expression approximate(Numeric value);
/**
 * @details Testa se a expressão é um nó Numeric.
 * @param value Expressão examinada.
 * @return true apenas para Numeric não nulo.
 */
SYMMATH_API bool is_approximate(const Expression& value);
/**
 * @details Retorna o valor Numeric de uma expressão aproximada.
 * @param value Expressão examinada.
 * @return Numeric do payload; Numeric() quando não é aproximada.
 */
SYMMATH_API Numeric numeric_value_of(const Expression& value);

/**
 * @details Retorna a parte real de um Complex.
 * @param value Expressão examinada.
 * @return Primeira parte; nullopt quando não é Complex.
 */
SYMMATH_API std::optional<Expression> complex_real_part(const Expression& value);
/**
 * @details Retorna a parte imaginária de um Complex.
 * @param value Expressão examinada.
 * @return Segunda parte; nullopt quando não é Complex.
 */
SYMMATH_API std::optional<Expression> complex_imaginary_part(const Expression& value);
/**
 * @details Testa se a expressão é um nó Complex.
 * @param value Expressão examinada.
 * @return true apenas para Complex não nulo.
 */
SYMMATH_API bool is_complex_number(const Expression& value);

/**
 * @details Cria um nó Rational inteiro a partir de um long long.
 * @param value Valor inteiro.
 */
SYMMATH_API Expression number(long long value);
/**
 * @details Cria um nó Rational exato normalizado.
 * @param numerator Numerador.
 * @param denominator Denominador.
 * @note Denominador zero recusa via trap.
 */
SYMMATH_API Expression rational(long long numerator, long long denominator);
/**
 * @details Cria um nó Rational a partir de um Integer arbitrário.
 * @param value Valor inteiro arbitrário.
 */
SYMMATH_API Expression number(const Integer& value);
/**
 * @details Cria um nó Rational exato a partir de numerador e denominador arbitrários.
 * @param numerator Numerador.
 * @param denominator Denominador.
 * @note Denominador zero recusa via trap.
 */
SYMMATH_API Expression rational(const Integer& numerator, const Integer& denominator);

/**
 * @details Cria um nó Add sobre os termos dados, sem simplificação.
 * @param terms Termos do nó.
 */
SYMMATH_API Expression make_add(const std::vector<Expression>& terms);
/**
 * @details Cria um nó Mul sobre os fatores dados, sem simplificação.
 * @param factors Fatores do nó.
 */
SYMMATH_API Expression make_mul(const std::vector<Expression>& factors);
/**
 * @details Cria um nó Pow com exatamente dois operandos, sem validar domínio.
 * @param base Base.
 * @param exponent Expoente.
 */
SYMMATH_API Expression make_pow(const Expression& base, const Expression& exponent);
/**
 * @details Cria um nó Fn com enumerador e argumentos dados, sem validar aridade.
 * @param kind Enumerador da função.
 * @param args Argumentos do nó.
 */
SYMMATH_API Expression make_fn(FnKind kind, const std::vector<Expression>& args);

/**
 * @details Cria um termo lambda com parâmetros e corpo.
 * @param parameters Parâmetros do termo.
 * @param body Corpo do termo.
 */
SYMMATH_API Expression lambda(const std::vector<Identifier>& parameters, const Expression& body);
/**
 * @details Cria um nó Apply aplicando um termo a argumentos.
 * @param function_term Termo aplicado.
 * @param arguments Argumentos aplicados.
 */
SYMMATH_API Expression apply_function(const Expression& function_term,
                          const std::vector<Expression>& arguments);

// Avaliacao sob seguranca (ideia de HoldAll/HoldFirst/HoldRest e Unevaluated).
enum class HoldKind { None, All, First, Rest };

/**
 * @details Cria um nó Hold com o modo de segurança indicado.
 * @param kind Modo de segurança.
 * @param arguments Argumentos preservados.
 */
SYMMATH_API Expression hold(HoldKind kind, const std::vector<Expression>& arguments);
/**
 * @details Retorna o modo de um nó Hold.
 * @param expression Expressão examinada.
 * @return Modo; HoldKind::None quando não é Hold válido.
 */
SYMMATH_API HoldKind hold_kind_of(const Expression& expression);
/**
 * @details Testa se a expressão é um nó Hold.
 * @param expression Expressão examinada.
 * @return true apenas para Hold não nulo.
 */
SYMMATH_API bool is_held(const Expression& expression);

/**
 * @details Cria um nó List a partir de uma lista de inicialização.
 * @param elements Elementos da lista.
 */
SYMMATH_API Expression list(std::initializer_list<Expression> elements);
/**
 * @details Cria um nó List a partir de um vetor.
 * @param elements Elementos da lista.
 */
SYMMATH_API Expression list(const std::vector<Expression>& elements);
/**
 * @details Testa se a expressão é um nó List.
 * @param expression Expressão examinada.
 * @return true apenas para List não nulo.
 */
SYMMATH_API bool is_list(const Expression& expression);

/**
 * @details Constrói um nó novo a partir de head e argumentos.
 * @param head Tipo do nó.
 * @param arguments Argumentos do nó.
 * @note Payload nasce padrão; não preserva payload de nó-fonte. ESCAPE HATCH
 *       deliberado: NÃO valida `node_invariants_hold` (a checagem vive em
 *       `deserialize_expression`); para preservar o payload de um nó-fonte use
 *       `rebuild_node` (internal/node_build.hpp). Chamar com argumentos
 *       malformados produz nó que os invariantes rejeitam.
 */
SYMMATH_API Expression rebuild(NodeIdentity head, const std::vector<Expression>& arguments);

/**
 * @details Cria um nó Extended de infinito positivo.
 */
SYMMATH_API Expression positive_infinity();
/**
 * @details Cria um nó Extended de infinito negativo.
 */
SYMMATH_API Expression negative_infinity();
/**
 * @details Cria um nó Extended de infinito complexo.
 */
SYMMATH_API Expression complex_infinity();
/**
 * @details Cria um nó Extended de valor indeterminado.
 * @note Resultado legítimo, distinto de ausência (expressão nula).
 */
SYMMATH_API Expression indeterminate();
/**
 * @details Testa se a expressão é um nó Extended.
 * @param expression Expressão examinada.
 * @return true apenas para Extended não nulo.
 */
SYMMATH_API bool is_extended(const Expression& expression);
/**
 * @details Retorna a espécie de um nó Extended.
 * @param expression Expressão examinada.
 * @return Espécie; Indeterminate defensivo para outros tipos.
 */
SYMMATH_API ExtendedKind extended_kind_of(const Expression& expression);

/**
 * @details Cria um nó Fn de função definida pelo usuário.
 * @param name Identidade da função.
 * @param arguments Argumentos do nó.
 * @note Nome reservado ou do catálogo recusa via trap.
 */
SYMMATH_API Expression custom_function(Identifier name, const std::vector<Expression>& arguments);
/**
 * @details Testa se um nome é reservado ou pertence ao catálogo nativo.
 * @param text Nome consultado.
 * @return true quando a colisão deve ser recusada.
 */
SYMMATH_API bool is_reserved_function_name(std::string_view text);
/**
 * @details Testa se a expressão é um nó Fn de função custom.
 * @param expression Expressão examinada.
 * @return true apenas para Fn com identidade não vazia.
 */
SYMMATH_API bool is_custom_function(const Expression& expression);
/**
 * @details Retorna a identidade de uma função custom.
 * @param expression Expressão examinada.
 * @return Identidade; Identifier() vazio quando não é custom.
 */
SYMMATH_API Identifier custom_function_name(const Expression& expression);

/**
 * @details Cria uma função abstrata sem corpo como nó Fn com identidade e sem argumentos.
 * @param name Identidade da função.
 * @note Nome reservado ou do catálogo recusa via trap.
 */
SYMMATH_API Expression abstract_function(const Identifier& name);

/**
 * @details Cria um nó Inactive que nunca avalia seu conteúdo.
 * @param expression Expressão inerte.
 */
SYMMATH_API Expression inactive(const Expression& expression);
/**
 * @details Testa se a expressão é um nó Inactive.
 * @param expression Expressão examinada.
 * @return true apenas para Inactive não nulo.
 */
SYMMATH_API bool is_inactive(const Expression& expression);

/**
 * @details Cria o relacional nível expressão ==.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_equal(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional nível expressão !=.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_not_equal(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional nível expressão <.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_less(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional nível expressão >.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_greater(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional nível expressão >=.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_geq(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional nível expressão <=.
 * @param left Primeiro termo.
 * @param right Segundo termo.
 */
SYMMATH_API Expression cond_leq(const Expression& left, const Expression& right);
/**
 * @details Cria o relacional lógico nível expressão and.
 * @param operands Operandos lógicos.
 */
SYMMATH_API Expression cond_and(std::initializer_list<Expression> operands);
/**
 * @details Cria o relacional lógico nível expressão or.
 * @param operands Operandos lógicos.
 */
SYMMATH_API Expression cond_or(std::initializer_list<Expression> operands);
/**
 * @details Cria o relacional lógico nível expressão not.
 * @param operand Operando negado.
 */
SYMMATH_API Expression cond_not(const Expression& operand);
/**
 * @details Testa se a expressão é um relacional ou lógico nível expressão.
 * @param expression Expressão examinada.
 * @return true apenas para Relation/LogicalOp não nulo.
 */
SYMMATH_API bool is_conditional(const Expression& expression);

/**
 * @details Cria um nó RootOf para a k-ésima raiz de um polinômio.
 * @param polynomial Polinômio.
 * @param index Índice da raiz.
 */
SYMMATH_API Expression root_of(const Expression& polynomial, long long index);
/**
 * @details Testa se a expressão é um nó RootOf.
 * @param expression Expressão examinada.
 * @return true apenas para RootOf não nulo.
 */
SYMMATH_API bool is_root_object(const Expression& expression);

/**
 * @details Cria um nó Piecewise com pares condição/valor e valor padrão opcional.
 * @param condition_value_pairs Pares em ordem.
 * @param otherwise Valor padrão; nulo quando sem default.
 * @note Quantidade ímpar de pares recusa via trap.
 */
SYMMATH_API Expression piecewise(const std::vector<Expression>& condition_value_pairs,
                     const Expression& otherwise = Expression());
/**
 * @details Testa se a expressão é um nó Piecewise.
 * @param expression Expressão examinada.
 * @return true apenas para Piecewise não nulo.
 */
SYMMATH_API bool is_piecewise(const Expression& expression);

/**
 * @details Cria um nó Derivative com função e ordens por variável.
 * @param function_term Função derivada.
 * @param orders Ordens por variável.
 * @note Ordens todas zero devolvem a própria função.
 */
SYMMATH_API Expression derivative_term(const Expression& function_term,
                           const std::vector<long long>& orders);
/**
 * @details Testa se a expressão é um nó Derivative.
 * @param expression Expressão examinada.
 * @return true apenas para Derivative não nulo.
 */
SYMMATH_API bool is_derivative(const Expression& expression);

/**
 * @details Cria um nó Logic::Boolean literal (folha, sem operandos).
 * @param value Valor booleano.
 */
SYMMATH_API Expression boolean_literal(bool value);
/**
 * @details Testa se a expressão é um nó Logic::Boolean.
 * @param expression Expressão examinada.
 * @return true apenas para Boolean não nulo.
 */
SYMMATH_API bool is_boolean(const Expression& expression);
/**
 * @details Retorna o valor de um nó Logic::Boolean.
 * @param expression Expressão examinada.
 * @return Valor; false defensivo para outros tipos.
 */
SYMMATH_API bool bool_value_of(const Expression& expression);

/**
 * @details Cria um nó Calculus::Sum não avaliado: Σ termo, index de lower a upper.
 * @param term Termo somado.
 * @param index Variável de iteração.
 * @param lower Limite inferior.
 * @param upper Limite superior.
 */
SYMMATH_API Expression make_sum(const Expression& term, const Expression& index,
                                const Expression& lower, const Expression& upper);
/**
 * @details Cria um nó Calculus::Product não avaliado: Π termo, index de lower a upper.
 * @param term Termo multiplicado.
 * @param index Variável de iteração.
 * @param lower Limite inferior.
 * @param upper Limite superior.
 */
SYMMATH_API Expression make_product(const Expression& term, const Expression& index,
                                    const Expression& lower, const Expression& upper);

/**
 * @details Cria um nó Calculus::Integral indefinido não avaliado (2 args: integrando, variável).
 * @param integrand Integrando.
 * @param variable Variável de integração.
 */
SYMMATH_API Expression integral_term(const Expression& integrand, const Expression& variable);
/**
 * @details Cria um nó Calculus::Integral definido não avaliado (4 args: integrando, variável, limites).
 * @param integrand Integrando.
 * @param variable Variável de integração.
 * @param lower Limite inferior.
 * @param upper Limite superior.
 */
SYMMATH_API Expression integral_term(const Expression& integrand, const Expression& variable,
                                      const Expression& lower, const Expression& upper);

/**
 * @details Cria um nó Calculus::Limit não avaliado (2 args: expressão, variável ligada).
 * @param expression Expressão no limite.
 * @param variable Variável ligada.
 */
SYMMATH_API Expression limit_term(const Expression& expression, const Expression& variable);
/**
 * @details Testa se a expressão é um nó Calculus::Limit.
 * @param expression Expressão examinada.
 * @return true apenas para Limit não nulo.
 */
SYMMATH_API bool is_limit(const Expression& expression);

/**
 * @details Cria um nó Calculus::Series não avaliado (4 args: expressão, variável, ponto, ordem).
 * @param expression Expressão expandida.
 * @param variable Variável.
 * @param expansion_point Ponto de expansão.
 * @param order Primeiro expoente omitido (limite exclusivo).
 */
SYMMATH_API Expression series_term(const Expression& expression, const Expression& variable,
                                   const Expression& expansion_point, long long order);

/**
 * @details Cria um nó LinearAlgebra::Matrix a partir de linhas (cada linha vira um List).
 * @param rows Linhas da matriz.
 */
SYMMATH_API Expression matrix_node(const std::vector<std::vector<Expression>>& rows);
/**
 * @details Testa se a expressão é um nó LinearAlgebra::Matrix.
 * @param expression Expressão examinada.
 * @return true apenas para Matrix não nulo.
 */
SYMMATH_API bool is_matrix_node(const Expression& expression);

/**
 * @details Cria um nó Apply usando os argumentos de um alvo como entrada.
 * @param function_term Termo aplicado.
 * @param target Expressão cujos argumentos são usados.
 */
SYMMATH_API Expression apply_to_args(const Expression& function_term, const Expression& target);

/**
 * @details Retorna o cabeçalho estrutural do nó, ou seja, seu tipo.
 * @param expression Expressão examinada.
 * @return Tipo do nó; Rational defensivo para nulo.
 */
SYMMATH_API NodeIdentity expression_head(const Expression& expression);

/**
 * @details Cria um nó Add a partir de uma lista de inicialização.
 * @param terms Termos do nó.
 */
SYMMATH_API Expression add(std::initializer_list<Expression> terms);
/**
 * @details Cria um nó Mul a partir de uma lista de inicialização.
 * @param factors Fatores do nó.
 */
SYMMATH_API Expression mul(std::initializer_list<Expression> factors);

// --- Operadores (constroem a AST sem simplificar) --------------------------

/**
 * @details Retorna a própria expressão sem construir novo nó.
 * @param a Expressão devolvida.
 */
SYMMATH_API Expression operator+(Expression a);
/**
 * @details Cria o negativo de uma expressão como produto por -1.
 * @param a Expressão negada.
 * @return Nó Mul sem simplificação.
 */
SYMMATH_API Expression operator-(const Expression& a);
/**
 * @details Cria um nó Add com dois operandos.
 * @param a Primeiro termo.
 * @param b Segundo termo.
 */
SYMMATH_API Expression operator+(const Expression& a, const Expression& b);
/**
 * @details Cria um nó Add de a e o negativo de b.
 * @param a Primeiro termo.
 * @param b Segundo termo.
 */
SYMMATH_API Expression operator-(const Expression& a, const Expression& b);
/**
 * @details Cria um nó Mul com dois operandos.
 * @param a Primeiro fator.
 * @param b Segundo fator.
 */
SYMMATH_API Expression operator*(const Expression& a, const Expression& b);
/**
 * @details Cria a razão de dois operandos como produto por potência inversa.
 * @param a Numerador.
 * @param b Denominador.
 */
SYMMATH_API Expression operator/(const Expression& a, const Expression& b);
/**
 * @details Cria um nó Pow com base e expoente dados.
 * @param a Base.
 * @param b Expoente.
 */
SYMMATH_API Expression operator^(const Expression& a, const Expression& b);

/**
 * @details Cria um nó Pow com base e expoente dados.
 * @param base Base.
 * @param exponent Expoente.
 */
SYMMATH_API Expression pow(const Expression& base, const Expression& exponent);
/**
 * @details Cria um nó Pow com expoente inteiro pequeno.
 * @param base Base.
 * @param exponent Expoente inteiro.
 */
SYMMATH_API Expression pow(const Expression& base, long long exponent);

/**
 * @details Cria + entre um long long e uma expressão, convertendo o inteiro.
 * @param a Operando inteiro.
 * @param b Operando expressão.
 */
SYMMATH_API inline Expression operator+(long long a, const Expression& b) { return number(a) + b; }
/**
 * @details Cria - entre um long long e uma expressão, convertendo o inteiro.
 * @param a Operando inteiro.
 * @param b Operando expressão.
 */
SYMMATH_API inline Expression operator-(long long a, const Expression& b) { return number(a) - b; }
/**
 * @details Cria * entre um long long e uma expressão, convertendo o inteiro.
 * @param a Operando inteiro.
 * @param b Operando expressão.
 */
SYMMATH_API inline Expression operator*(long long a, const Expression& b) { return number(a) * b; }
/**
 * @details Cria / entre um long long e uma expressão, convertendo o inteiro.
 * @param a Operando inteiro.
 * @param b Operando expressão.
 */
SYMMATH_API inline Expression operator/(long long a, const Expression& b) { return number(a) / b; }
/**
 * @details Cria soma entre uma expressão e um long long.
 * @param a Expressão.
 * @param b Operando inteiro.
 */
SYMMATH_API inline Expression operator+(const Expression& a, long long b) { return a + number(b); }
/**
 * @details Cria subtração entre uma expressão e um long long.
 * @param a Expressão.
 * @param b Operando inteiro.
 */
SYMMATH_API inline Expression operator-(const Expression& a, long long b) { return a - number(b); }
/**
 * @details Cria produto entre uma expressão e um long long.
 * @param a Expressão.
 * @param b Operando inteiro.
 */
SYMMATH_API inline Expression operator*(const Expression& a, long long b) { return a * number(b); }
/**
 * @details Cria razão entre uma expressão e um long long.
 * @param a Expressão.
 * @param b Operando inteiro.
 */
SYMMATH_API inline Expression operator/(const Expression& a, long long b) { return a / number(b); }
/**
 * @details Cria uma potência entre uma expressão e um long long.
 * @param a Base.
 * @param b Expoente inteiro.
 */
SYMMATH_API inline Expression operator^(const Expression& a, long long b) { return pow(a, b); }
/**
 * @details Cria uma potência entre um long long e uma expressão.
 * @param a Base inteira.
 * @param b Expoente.
 */
SYMMATH_API inline Expression operator^(long long a, const Expression& b) { return pow(number(a), b); }

/**
 * @details Constrói o nó Fn sin sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression sin(const Expression& x);
/**
 * @details Constrói o nó Fn cos sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression cos(const Expression& x);
/**
 * @details Constrói o nó Fn tan sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression tan(const Expression& x);
/**
 * @details Constrói o nó Fn exp sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression exp(const Expression& x);
/**
 * @details Constrói o nó Fn log sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression log(const Expression& x);
/**
 * @details Constrói o nó Fn gamma sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression gamma(const Expression& x);
/**
 * @details Constrói o nó Fn beta sem avaliar.
 * @param a Primeiro argumento.
 * @param b Segundo argumento.
 */
SYMMATH_API Expression beta(const Expression& a, const Expression& b);
/**
 * @details Constrói o nó Fn BesselJ(nu, x) sem avaliar (função de Bessel de 1ª espécie).
 * @param order ordem nu.
 * @param argument argumento x.
 */
SYMMATH_API Expression bessel_j(const Expression& order, const Expression& argument);
/**
 * @details Constrói o nó Fn BesselY(nu, x) sem avaliar (função de Bessel de 2ª espécie).
 * @param order ordem nu.
 * @param argument argumento x.
 */
SYMMATH_API Expression bessel_y(const Expression& order, const Expression& argument);
/**
 * @details Constrói o nó Fn Hypergeometric2F1(a, b; c; z) sem avaliar.
 * @param a Primeiro parâmetro da série.
 * @param b Segundo parâmetro da série.
 * @param c Parâmetro denominador (não pode ser 0, -1, -2, ...).
 * @param z Argumento da série.
 */
SYMMATH_API Expression hypergeometric_2f1(const Expression& a, const Expression& b,
                                         const Expression& c, const Expression& z);
/**
 * @details Constrói o nó Fn si sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression si(const Expression& x);
/**
 * @details Constrói o nó Fn ei sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression ei(const Expression& x);
/**
 * @details Constrói o nó Fn abs sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression abs(const Expression& x);
/**
 * @details Constrói sqrt(x) como pow(x, 1/2).
 * @param x Argumento da raiz.
 */
SYMMATH_API Expression sqrt(const Expression& x);
/**
 * @details Constrói o nó Fn sinh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression sinh(const Expression& x);
/**
 * @details Constrói o nó Fn cosh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression cosh(const Expression& x);
/**
 * @details Constrói o nó Fn tanh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression tanh(const Expression& x);
/**
 * @details Constrói o nó Fn arcsin sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arcsin(const Expression& x);
/**
 * @details Constrói o nó Fn arcsinh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arcsinh(const Expression& x);
/**
 * @details Constrói o nó Fn arccosh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arccosh(const Expression& x);
/**
 * @details Constrói o nó Fn arctanh sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arctanh(const Expression& x);
/**
 * @details Constrói o nó Fn arccos sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arccos(const Expression& x);
/**
 * @details Constrói o nó Fn arctan sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression arctan(const Expression& x);
/**
 * @details Constrói o nó Fn erf sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression erf(const Expression& x);
/**
 * @details Constrói o nó Fn floor sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression floor(const Expression& x);
/**
 * @details Constrói o nó Fn ceiling sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression ceiling(const Expression& x);
/**
 * @details Constrói o nó Fn Conj sem avaliar (conjugado complexo inerte; ver FnKind::Conj).
 * @param x Argumento da função.
 */
SYMMATH_API Expression conj(const Expression& x);
/**
 * @details Constrói o nó Fn sign sem avaliar.
 * @param x Argumento da função.
 */
SYMMATH_API Expression sign(const Expression& x);

/**
 * @details Constrói sec(x) como açúcar estrutural pow(cos(x), -1).
 * @param x Argumento da função.
 * @note Sem FnKind próprio; catálogo e matching veem a potência.
 */
SYMMATH_API Expression sec(const Expression& x);
/**
 * @details Constrói csc(x) como açúcar estrutural pow(sin(x), -1).
 * @param x Argumento da função.
 * @note Sem FnKind próprio; catálogo e matching veem a potência.
 */
SYMMATH_API Expression csc(const Expression& x);
/**
 * @details Constrói sech(x) como açúcar estrutural pow(cosh(x), -1).
 * @param x Argumento da função.
 * @note Sem FnKind próprio; catálogo e matching veem a potência.
 */
SYMMATH_API Expression sech(const Expression& x);
/**
 * @details Constrói csch(x) como açúcar estrutural pow(sinh(x), -1).
 * @param x Argumento da função.
 * @note Sem FnKind próprio; catálogo e matching veem a potência.
 */
SYMMATH_API Expression csch(const Expression& x);
/**
 * @details Constrói coth(x) como cosh(x) * pow(sinh(x), -1).
 * @param x Argumento da função.
 * @note Razão definicional, sem FnKind próprio.
 */
SYMMATH_API Expression coth(const Expression& x);

// --- Utilitarios (funcoes puras) -------------------------------------------

/**
 * @details Testa igualdade estrutural entre duas expressões.
 * @param a Primeira expressão.
 * @param b Segunda expressão.
 * @return true quando tipo, payloads e filhos coincidem; sem simplificação.
 */
SYMMATH_API bool expr_equal(const Expression& a, const Expression& b);
/**
 * @details Testa igualdade estrutural entre duas expressões.
 * @param a Primeira expressão.
 * @param b Segunda expressão.
 * @return true quando os valores coincidem.
 */
SYMMATH_API bool is_equal(const Expression& a, const Expression& b);
/**
 * @details Testa igualdade estrutural entre um optional e uma expressão.
 * @param a Valor opcional.
 * @param b Expressão.
 * @return true apenas quando a está presente e coincide.
 */
SYMMATH_API bool is_equal(const std::optional<Expression>& a, const Expression& b);
/**
 * @details Testa igualdade estrutural entre uma expressão e um optional.
 * @param a Expressão.
 * @param b Valor opcional.
 * @return true apenas quando b está presente e coincide.
 */
SYMMATH_API bool is_equal(const Expression& a, const std::optional<Expression>& b);
/**
 * @details Testa igualdade estrutural entre dois optionais.
 * @param a Primeiro optional.
 * @param b Segundo optional.
 * @return true quando ambos ausentes ou ambos presentes e coincidentes.
 */
SYMMATH_API bool is_equal(const std::optional<Expression>& a, const std::optional<Expression>& b);
/**
 * @details Conta o número total de nós da floresta, raiz incluída.
 * @param e Expressão contada.
 * @return Total de nós; 0 para nulo.
 */
SYMMATH_API std::size_t count_nodes(const Expression& e);

#ifndef SYMMATH_NO_IO
/**
 * @details Imprime a expressão via o formatador único, em dump prefixado estável.
 * @param os Stream de saída.
 * @param e Expressão impressa.
 * @return O stream.
 * @note Removido no perfil SYMMATH_NO_IO (declaração e definição).
 */
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& e);
#endif

}  // namespace symmath

// [ROM-02] Extern template: uma instancia explicita vive em src/core (expression.cpp /
// nodes.cpp); os TUs consumidores param de materializar os corpos dos membros na propria unidade.
extern template class std::vector<symmath::Expression>;
extern template class std::vector<symmath::NodePtr>;
// vector<vector<Expression>>: SEM extern template aqui — a declaração local
// em src/linalg/matrix.cpp suprime a instanciação ali; a definição única
// vive em src/core/expression.cpp.
