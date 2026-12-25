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

namespace symmath {

enum class NodeType {
  Rational,
  Symbol,
  Constant,
  Add,
  Mul,
  Pow,
  Fn,      // aplicacao de funcao elementar conhecida
  Lambda,  // termo de funcao anonima: parametros + corpo
  Apply,   // aplicacao de um termo a argumentos
  Hold,    // argumento preservado: nao avaliado antes da aplicacao
  List,    // sequencia ordenada de expressoes (resultados multiplas)
  Derivative,  // operador de derivacao: funcao + ordens por variavel (Derivative[n][f])
  Extended,     // valores estendidos: +-infinito, infinito complexo, indeterminado
  Piecewise,    // casos condicionais: pares (condicao, valor) + valor padrao
  Inactive,     // forma inerte: calculada nunca, sem segurar argumentos (Inactive[f])
  RootOf,       // raiz algebraica de polinomio por indice (Solve acima do grau 4)
  Complex,      // numero complexo: par [parte real, parte imaginaria], ambas REAIS
  Numeric       // valor APROXIMADO (double) — ilha opt-in; ver core/numeric_value.hpp e D29
};

// Valores que um racional nao representa. Vivem FORA de Rational: ∞ e Indeterminate nao
// sao numeros, sao resultados de limites/integrais impróprias.
enum class ExtendedKind { PosInfinity, NegInfinity, ComplexInfinity, Indeterminate };

SYMMATH_API const char* extended_kind_name(ExtendedKind kind);   // diagnostico

SYMMATH_API const char* node_type_name(NodeType type);  // diagnostico

// Funcoes elementares conhecidas pelo nucleo (identidade, nao implementacao).
// BigO existe para o termo residual de series: O(x)^k e parte da arvore tipada,
// nunca uma string solta. As demais cobrem o que Limit/Derivative/Integrate usam nos
// exemplos basicos (arco-tangentes, hiperbolicas, erro, piso e sinal).
enum class FnKind {
  None,
  Sin, Cos, Tan,
  ArcSin, ArcCos, ArcTan,
  Sinh, Cosh, Tanh,
  Exp, Log, Gamma, Abs,
  Erf, Floor, Sign,
  // Relacionais e logicos em nivel Expression (D15): precisam existir porque equacoes
  // sao Expressions, nao Assumptions. Nomes com prefixo Evitam colisao com as fabricas de
  // Assumption (equal/greater/less em core/assumptions.hpp).
  EvEqual, EvNotEqual, EvLess, EvGreater, EvAnd, EvOr, EvNot,
  BigO,
  // [DESIG-FASE1/spec §1] Relacionais NÃO-ESTRITOS: '>=' e '<='. APPEND-ONLY no fim do
  // enumerador (valores 0..BigO estáveis bit-a-bit; format/switch existentes seguem válidos).
  // Arbitragem do dono (docs/spec_desigualdades.md commit 50f56e7): as seis relações da spec
  // precisam de portador em AST para round-trip de formatação/parser; Equal/NotEqual/Less/
  // Greater já existiam acima — faltavam somente os dois não-estritos.
  EvGreaterEq, EvLessEq,
  // [SUM-PROD] APPEND-ONLY no fim do enumerador (valores anteriores estáveis): Sum/Product são
  // nós Fn que PRESERVAM a somatória/produtório simbólica sem expandi-la (ver
  // calculus/sum_product.hpp); Binomial é o coeficiente binomial como átomo tipado, necessário
  // para as famílias de somas binomiais (hockey-stick etc.). Formato: sum(termo, list(idx,inf,sup)).
  Sum, Product, Binomial,
  // [HARMONIC] APPEND-ONLY: HarmonicNumber(x) = Σ_{k=1}^{x} 1/k; HarmonicNumber(x, p) =
  // Σ_{k=1}^{x} 1/k^p (generalizado) — forma fechada de p-séries de limites simbólicos.
  HarmonicNumber,
  // [ZETA] APPEND-ONLY: Zeta(p) = Σ_{k=1}^{∞} 1/k^p (p > 1) — forma fechada das
  // p-séries ímpares (as pares já fecham em potências de π via zeta_even).
  Zeta,
  // [POLYGAMMA] APPEND-ONLY: PolyGamma(n, z) — função poligama; n == 0 é o digamma
  // ψ(z). Forma fechada de somas racionais de polos simples (Σ c/(k+a) e
  // quadráticas irredutíveis sobre ℚ, via ℚ(i)).
  PolyGamma,
  // [BETA] APPEND-ONLY: Beta(a, b) = Γ(a)Γ(b)/Γ(a+b) — forma fechada de
  // ∫₀¹ x^{a−1}(1−x)^{b−1} dx (G&R 3.381). Bivariada: sem derivada simbólica
  // nesta fatia (DerivShape::None); numérico via Gamma (n_value).
  Beta,
  // [SI] APPEND-ONLY: Si(x) = ∫₀^x sin(t)/t dt — primitiva do sinc (G&R 2.11x).
  // Derivada sin(u)/u·u' (DerivShape::SinOverU); Si(±∞) = ±π/2 (Dirichlet).
  Si,
  // [EI] APPEND-ONLY: Ei(x) = −∫_{−x}^{∞} e^{−t}/t dt (x<0: −∫_x^0 e^t/t dt).
  // Derivada e^u/u·u' (DerivShape::ExpOverU); primitiva de e^{−x}/x e de
  // log(x)·e^{−x} (Ei(1−x)). Numérico fora desta fatia (ausência honesta).
  Ei,
  // [LAMBERT] APPEND-ONLY: W(x) = função de Lambert principal (ramo W_0: W·e^W = x).
  // Derivada W(u)/(u(1+W(u)))·u' (DerivShape::LambertW). Fecha log(A)==afim e
  // exp(A)==afim em solve (ramo principal; demais ramos ficam fora — status Unknown).
  LambertW,
  // [LAMBERT] APPEND-ONLY: Wm1(x) = função de Lambert segundo ramo real (W_−1:
  // W·e^W = x, domínio [−1/e, 0), W_−1(−1/e) = −1, W_−1 → −∞ em 0−). Mesma
  // derivada de W_0 (DerivShape::LambertW); numérico via Newton-Raphson em fn_double.
  LambertWm1,
  // [ZETA-DERIV] APPEND-ONLY: zeta_deriv(k, s) = d^k/ds^k ζ(s), k inteiro >= 0.
  // Representação canônica da derivada (differentiate(zeta(u)) produz
  // zeta_deriv(1, u)·u'); k=0 dobra para zeta(s) na fábrica. Numérico: k=1 via
  // derivada da Euler–Maclaurin (fn_double_2arg); k>=2 fora da fatia.
  ZetaDeriv,
  // [INDEF-INTEGRAL] APPEND-ONLY: integral INDEFINIDA NÃO AVALIADA intg(f, x)
  // (2 args: integrando, variável). Existe para famílias de EDO em termos de
  // funções declaradas desconhecidas (y' = f(x)·y -> C·exp(intg(f(x), x))):
  // a primitiva não tem forma fechada, mas a família é PROVÁVEL por FTC
  // (d/dx intg(f,x) = f). Nome "intg" é só impressão; fn_kind_of("intg")
  // continua sendo barrado pela porta de expressão (is_expression_op_name
  // tem precedência em convert) — o nó só nasce programaticamente.
  IndefiniteIntegral
};

/// Borda de parsing: converte um nome externo no enumerador do catálogo.
/// Ausência tipada: nome fora do catálogo devolve `FnKind::None` (não lança).
/// Ex.: `fn_kind_of("sin") == FnKind::Sin`; `fn_kind_of("banana") == FnKind::None`.
SYMMATH_API FnKind fn_kind_of(std::string_view name);
/// Nome ASCII do enumerador (borda diagnóstica; nunca é semântica). Ex.: `fn_kind_name(FnKind::Cos)` -> "cos".
SYMMATH_API std::string_view fn_kind_name(FnKind kind);  // diagnostico / formatacao
// Texto de todas as funções nativas do catálogo. Existe para que `custom_function` possa
// recusar colisões em vez de criar nós indistinguíveis de `sin(x)`.
SYMMATH_API std::vector<std::string_view> catalog_fn_names();

struct Node;

/* [INTRUSIVE-RC] F3 do plano docs/portabilidade_stdcpp.md (§3): o ownership da AST sai do
 * std::shared_ptr<const Node> (bloco de controle _Sp_counted_* + contadores ATÔMICOS inúteis +
 * weak count — família que travou o bridge freestanding) para REFCONTAGEM INTRUSIVA na MESMA
 * alocação do nó: [u32 rc + pad→alignof][Node], UMA chamada de ::operator new por nó.
 * Decisão medida em evidence/intrusive_rc_plan.md: sidecar mantém sizeof(Node)=88 intacto (pin
 * [CONTRACT-NODE-BUDGET]); bloco por nó cai de 104→96 B e o handle de 16→8 B.
 * CONTRATO SINGLE-THREAD (902a475): decrementação simples, SEM átomos nem locks — não reintroduzir
 * sincronização nesta classe. Sem weak_ptr: a superfície pública nunca usou (validado).
 * Destruição rc→0 chama ~Node(), que já drena os filhos ITERATIVAMENTE (QV2, ver expression.cpp)
 * antes de liberar a base — cascata profunda permanece acotada pelo teto CORE-DEPTH de construção. */
template <class T>
class IntrusivePtr {
 public:
  using element_type = T;

  IntrusivePtr() noexcept = default;   // nulo: equivalente ao shared_ptr vazio no uso real
  IntrusivePtr(const IntrusivePtr& other) noexcept : ptr_(other.ptr_) {
    if (ptr_ != nullptr) ++header_of(ptr_)->count;   // incremento simples: sem átomos (902a475)
  }
  IntrusivePtr(IntrusivePtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}

  // Conversões entre instantâncias (mutable→const como no padrão shared_ptr<T>→shared_ptr<const T>):
  // cópia incrementa; movimento ROUBA a posse (transferência, sem incremento — é o caminho das
  // fábricas internal/node_build.cpp adopt()).
  template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>  // NOLINT
  IntrusivePtr(const IntrusivePtr<U>& other) noexcept : ptr_(other.ptr_) {
    if (ptr_ != nullptr) ++header_of(ptr_)->count;
  }
  template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>  // NOLINT
  IntrusivePtr(IntrusivePtr<U>&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}

  ~IntrusivePtr() { release(); }

  IntrusivePtr& operator=(const IntrusivePtr& other) noexcept {
    T* incoming = other.ptr_;
    if (incoming != ptr_) {
      release();               // solta a posse antiga ANTES de contar a nova (nunca conta-zero espúrio:
      ptr_ = incoming;         // se outro handle referencia o mesmo nó, a referência dele mantém rc ≥ 1)
      if (ptr_ != nullptr) ++header_of(ptr_)->count;
    }
    return *this;
  }
  IntrusivePtr& operator=(IntrusivePtr&& other) noexcept {
    if (this != &other) {
      release();
      ptr_ = std::exchange(other.ptr_, nullptr);
    }
    return *this;
  }

  explicit operator bool() const noexcept { return ptr_ != nullptr; }
  T* get() const noexcept { return ptr_; }
  T* operator->() const noexcept { return ptr_; }   // const-propagação vem de T (const Node*)
  T& operator*() const noexcept { return *ptr_; }

  // Contagem FORTE (não há weak). Consumida pela destruição iterativa QV2 (expression.cpp), que só
  // drena florestas quando o dono é PROVADO exclusivo neste instante.
  std::size_t use_count() const noexcept { return ptr_ != nullptr ? header_of(ptr_)->count : 0; }

  // FÁBRICA ÚNICA (substitui make_shared<Node>): UMA alocação [rc=1][T]; placement-new tipado.
  // O rc nasce 1: o retorno JÁ é uma posse (adoption flow das fábricas move sem recontar).
  template <class... Args>
  static IntrusivePtr make(Args&&... args) {
    char* base = static_cast<char*>(::operator new(kAllocationBytes));
    header_at(base)->count = 1;
    T* obj = ::new (static_cast<void*>(base + kHeaderPad)) T(std::forward<Args>(args)...);
    return IntrusivePtr(obj);   // ctor privado: posse transferida, sem incremento
  }

 private:
  struct RefHeader { std::uint32_t count; };   // NÃO-atômico por contrato single-thread (902a475)

  // Layout medido (evidence/intrusive_probe_f1b.cpp): pad alinhado à maior fronteira {4, alignof(T)}
  // antecede o objeto na MESMA base alocada; nada de controle block separado.
  static constexpr std::size_t kHeaderPad =
      (alignof(T) > sizeof(RefHeader) ? alignof(T) : sizeof(RefHeader));
  static constexpr std::size_t kAllocationBytes = kHeaderPad + sizeof(T);
  // [PORT-32] Limite em u64 explicito: em alvo de ponteiro 32 bits (ESP32-S3)
  // std::size_t{1}<<32 nao e expressao constante valida (GCC recusa no static_assert).
  static constexpr std::uint64_t kRefCountLimitBytes =
      (std::uint64_t{1} << 32) - sizeof(RefHeader);
  static_assert(static_cast<std::uint64_t>(sizeof(T)) <= kRefCountLimitBytes,
                "contador u32 cobre allocations até 4 GiB (contrato embarcado)");

  static RefHeader* header_at(char* base) noexcept {
    return reinterpret_cast<RefHeader*>(base);
  }
  static RefHeader* header_of(T* obj) noexcept {
    // remove_const antes do arithmetic de bytes: handles const apontam para o dono NÃO-const da
    // caixa (o rc é estado da alocação, não do valor — comentário [INTRUSIVE-RC] no topo).
    return header_at(reinterpret_cast<char*>(const_cast<std::remove_const_t<T>*>(obj)) - kHeaderPad);
  }

  void release() noexcept {
    if (ptr_ == nullptr) return;
    RefHeader& header = *header_of(ptr_);
    --header.count;                       // decrementação simples: SEM átomos/locks (902a475)
    if (header.count == 0) {
      const_cast<std::remove_const_t<T>*>(ptr_)->~T();   // ~Node drena filhos iterativos (QV2) antes do free
      ::operator delete(reinterpret_cast<char*>(const_cast<std::remove_const_t<T>*>(ptr_)) - kHeaderPad);
    }
    ptr_ = nullptr;
  }

  explicit IntrusivePtr(T* owned) noexcept : ptr_(owned) {}   // só make() constrói posse

  template <class>
  friend class IntrusivePtr;

  T* ptr_ = nullptr;
};

// Comparações de identidade de handle (mesma semântica que shared_ptr aplicava: compara ponteiros
// armazenados; a igualdade ESTRUTURAL de valores vive em Expression::operator== / expr_equal).
template <class T, class U>
bool operator==(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() == b.get();
}
template <class T, class U>
bool operator!=(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() != b.get();
}
template <class T>
bool operator==(const IntrusivePtr<T>& a, std::nullptr_t) noexcept { return a.get() == nullptr; }
template <class T>
bool operator!=(const IntrusivePtr<T>& a, std::nullptr_t) noexcept { return a.get() != nullptr; }

// PONTO ÚNICO do alias (contrato vigente desde NODE-UNION): consumers continuam escrevendo NodePtr.
using NodePtr = IntrusivePtr<const Node>;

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

struct Node {
  NodeType type = NodeType::Rational;
  union {
    /* [F6/NODE-VALUE] Medido antes: Rational e double coabitavam como alternativas SEPARADAS da
     * união — dois formatos para "um número". Agora UM campo: NumericValue (variant interno),
     * servindo NodeType::Rational e NodeType::Numeric; Symbol/Constant/Fn seguem com os seus.
     * O ciclo de vida manual continua: o switch em expression.cpp trata Rational/Numeric como UM
     * caso só. */
    NumericValue value;             // quando type == Rational | Numeric
    Identifier symbol_id;          // quando type == Symbol / Constant
    FnPayload fn_payload;          // quando type == Fn
    ExtendedKind extended;          // quando type == Extended
  };
  std::vector<NodePtr> args;       // operandos; Pow usa exatamente 2

  // Constrói SOMENTE o membro ativo do tipo pedido; tipos estruturais (Add/Mul/Pow/List/…)
  // deixam a união em storage cru — o destrutor não toca em nada não-trivial.
  explicit Node(NodeType node_type);
  Node(const Node& other);
  Node(Node&& other) noexcept;
  ~Node();
  Node& operator=(const Node&) = delete;   // nós são imutáveis após adoção (contrato atual)
  Node& operator=(Node&&) = delete;

  // QV2 elo 1 (arbitragem VIA D ratificada — docs/archive/questionario_decisoes.md §APÊNDICE QV2 + fila SZ-P4):
  // DESTRUIÇÃO ITERATIVA da floresta de filhos, heap ±0 (worklist na PILHA, sem alocação
  // nova) colapsando a recursão proporcional à profundidade para O(1) por estrutura restante.
  // Critério-letra 'lista intrusiva reaproveitando os próprios nós' substituído por impossibilidade
  // demonstrada (E1 DAG uso-compartilhado / E2 imutabilidade const observada / E3 UAF antes do
  // irmão ler bytes) — objectivo QV2 preservado integralmente. Definição em expression.cpp.
};

class Expression {
 public:
  SYMMATH_API Expression() = default;
  // [ROM-01] Conjunto completo de membros especiais fora de linha (definidos com = default em
  // expression.cpp): declara-los explicitamente preserva o jogo total de copia/movimento e
 // concentra os corpos gerados em uma unica unidade de traducao. Aditivo: nenhuma declaracao
  // existente foi alterada ou removida.
  SYMMATH_API ~Expression();
  SYMMATH_API Expression(const Expression&);
  SYMMATH_API Expression(Expression&&);
  SYMMATH_API Expression& operator=(const Expression&);
  SYMMATH_API Expression& operator=(Expression&&);
  // [ROM-01 C] Constructor de NodePtr fora de linha (corpo em expression.cpp).
  SYMMATH_API explicit Expression(NodePtr node);

  // Sonda ÚNICA de ausência. Expression() nula é ausência, nunca valor: propagá-la para
  // uma operação (type(), args(), ...) é proibido — esses acessores trapan via reject()
  // em vez de devolver defaults mágicos. Detecte/prevenha antes da chamada com is_null()
  // (ou prefira std::optional/Result, que não carregam o nulo).
  SYMMATH_API bool is_null() const { return node_ == nullptr; }
  SYMMATH_API explicit operator bool() const { return node_ != nullptr; }

  SYMMATH_API NodeType type() const;
  SYMMATH_API Rational rational_value() const;
  // Valor aproximado de um nó Numeric; 0.0 para qualquer outro tipo (uso defensivo).
  // Para DISTINGUIR "nao eh Numeric" de "payload zero legitimo" use try_numeric_payload() ([B2]).
  // [NODE-UNION] Com payload em união, ler o campo fora do tipo ativo é RELER bytes alheios —
  // o portão por tipo volta a ser OBRIGATÓRIO aqui (contrato [B2]: 0.0 defensivo para qualquer
  // tipo não-Numeric, agora literalmente garantido em vez desortudo por campos separados).
  // [F6] o campo único é NumericValue; no nó Numeric ele carrega a alternativa double e a saída
  // é bit-idêntica ao variant (round-trip de double é exato). Portão por tipo permanece OBRIGATÓRIO.
  SYMMATH_API double numeric_payload() const {
    if (!node_ || node_->type != NodeType::Numeric) return 0.0;
    auto approx = node_->value.to_double();
    return approx ? *approx : 0.0;
  }
  SYMMATH_API Identifier symbol_identity() const;         // Identifier() vazio caso contrário
  SYMMATH_API FnKind fn_kind() const;                     // FnKind::None caso contrário

  // Variantes defensivas: distinguem "nao eh desse tipo" de "eh o valor neutro".
  // Use-as sempre que um erro de logica teria consequencia matematica (revisao, item
  // Media-7): rational_value() devolvendo Rational() pode significar zero legitimo.
  SYMMATH_API std::optional<Rational> try_rational() const;
  SYMMATH_API std::optional<Identifier> try_symbol_identity() const;
  SYMMATH_API std::optional<FnKind> try_fn_kind() const;

  // [B2] Quarto acessório defensivo da serie (design_review §Classe B): fecha o par de
  // `numeric_payload()`, que devolve 0.0 para QUALQUER tipo nao-Numeric (zero-magico defensivo).
  // DECISAO SEMANTICA REGISTRADA: presente se e somente se `type() == NodeType::Numeric` (a ilha
  // opt-in de D29). Nao approxima, nao converte Rational em double e NAO publica zero como valor:
  // ausencia e ausencia. Expression nula e nos Extended (+-infinito/Indeterminate, cujo Node tambem
  // carrega o campo `numeric_payload`) caiem em nullopt.
  // PARIDADE: quando `has_value()`, o conteudo é EXATAMENTE o bit de `numeric_payload()` (mesma fonte
  // de verdade, sem segunda aritmetica); a face legada nao muda um bit — adicao pura.
  SYMMATH_API std::optional<double> try_numeric_payload() const;

  SYMMATH_API std::vector<Expression> args() const;       // operandos diretos

  SYMMATH_API bool operator==(const Expression& other) const;  // igualdade estrutural
  SYMMATH_API bool operator!=(const Expression& other) const { return !(*this == other); }

  SYMMATH_API const NodePtr& node() const { return node_; }

 private:
  NodePtr node_;
};

// --- Construtores (funcoes puras) ------------------------------------------

/// Cria o nó Symbol com identidade a partir do texto (borda externa).
/// Pré-condição: texto não-vazio e sem o marcador '#' (reservado ao gerador, D18) —
/// violação é entrada inválida (reject()/trap, ver core/trap.hpp), nunca valor silencioso.
/// Determinismo: mesmo nome => mesma identidade estrutural.
/// Ex.: `symbol("x") == symbol("x")` é true; `is_symbol(symbol("x"))` é true.
SYMMATH_API Expression symbol(std::string_view name);
// Sobrecarga por token atômico: é o caminho que os identificadores GERADOS usam, sem
// precisar voltar a texto. Nomes de usuário contendo '#' são rejeitados, pois esse marcador
// pertence ao gerador (evita colisão entre x#1 escrito à mão e renomeação alfa).
SYMMATH_API Expression symbol(const Identifier& id);
/// Constante como SÍMBOLO sem valor numérico (pi, e, i): identidade tipada;
/// avaliação pertence ao caminho numérico opt-in. Ex.: `constant("pi") == pi()`.
SYMMATH_API Expression constant(std::string_view name);   // pi, e, i: identidade, sem valor
// Torre numérica: Integer ⊂ Rational ⊂ Real(exato) ⊂ Complex.
// "Real" aqui é EXATO — racional ou irracional simbólico (sqrt(2), pi). Não existe aproximação no núcleo.
// Complex guarda dois operandos REAIS; a prova de que são reais não existe ainda (D28), então a
// construção aceita o par informado e a ordenação recusa comparar complexos (não há ordem total).
SYMMATH_API Expression complex_number(const Expression& real_part, const Expression& imaginary_part);
// Porta opt-in do aproximado: só existe por construção explícita. Expressões exatas nunca
// aceitam double implicitamente (D29).
SYMMATH_API Expression approximate(Numeric value);
SYMMATH_API bool is_approximate(const Expression& value);
SYMMATH_API Numeric numeric_value_of(const Expression& value);   // Numeric() se não for aproximado

SYMMATH_API std::optional<Expression> complex_real_part(const Expression& value);      // std::nullopt se não for Complex
SYMMATH_API std::optional<Expression> complex_imaginary_part(const Expression& value); // std::nullopt se não for Complex
SYMMATH_API bool is_complex_number(const Expression& value);

/// Inteiro como Expressão (nó Rational com denominador 1). Ex.: `number(3) + x` constrói add.
SYMMATH_API Expression number(long long value);
/// Racional exato normalizado (0 denominações reduzidas na construção).
/// Pré-condição: `denominator != 0` — zero é entrada inválida (reject(), nunca resultado mudo).
/// Ex.: `rational(1, 2)` representa ½ exato, sem arredondamento.
SYMMATH_API Expression rational(long long numerator, long long denominator);
// Variantes para coeficientes arbitrários (D7): sem elas um Integer grande não tem caminho
// para entrar numa expressão — o corpo cresceu mais rápido que a fábrica.
SYMMATH_API Expression number(const Integer& value);
SYMMATH_API Expression rational(const Integer& numerator, const Integer& denominator);

/// Nó Add sobre os termos dados; SEM simplificação/achatamento (isso é papel de expand/equivalent).
/// Aridade exigida >= 1 (make_add({}) é violação reportável por node_invariants_hold — DEC-52).
SYMMATH_API Expression make_add(const std::vector<Expression>& terms);
/// Nó Mul sobre os fatores dados; SEM simplificação. Mesma regra de aridade do make_add.
SYMMATH_API Expression make_mul(const std::vector<Expression>& factors);
/// Nó Pow(base, exponent) com exatamente 2 operandos. Não valida domínio:
/// `pow(x, 1/2)` é a representação canônica de sqrt(x).
SYMMATH_API Expression make_pow(const Expression& base, const Expression& exponent);
/// Aplicação de função elementar conhecida (nó Fn). Construção bruta (DEC-52): a aridade
/// e o kind NÃO são validados aqui — `make_fn(FnKind::None, {x})` ou aridade errada
/// produzem um nó inválido que `node_invariants_hold` detecta e o formatador rotula.
/// Ex.: `make_fn(FnKind::Sin, {x}) == sin(x)`.
SYMMATH_API Expression make_fn(FnKind kind, const std::vector<Expression>& args);

// Termos de funcao (ideia de "Building Up Calculations": funcao e valor).
// lambda({x}, body) cria o termo; apply_function aplica esse termo a argumentos.
// Reducao beta pertence ao Algebra Engine: aqui apenas se constroi a arvore.
SYMMATH_API Expression lambda(const std::vector<Identifier>& parameters, const Expression& body);
SYMMATH_API Expression apply_function(const Expression& function_term,
                          const std::vector<Expression>& arguments);

// Avaliacao sob seguranca (ideia de HoldAll/HoldFirst/HoldRest e Unevaluated).
enum class HoldKind { None, All, First, Rest };

SYMMATH_API const char* hold_kind_name(HoldKind kind);  // diagnostico

SYMMATH_API Expression hold(HoldKind kind, const std::vector<Expression>& arguments);
SYMMATH_API HoldKind hold_kind_of(const Expression& expression);
SYMMATH_API bool is_held(const Expression& expression);

// Sequencias ordenadas de expressoes: hosts naturais de resultados multiplas
// (coefficient_list, nest_list, padroes ___).
SYMMATH_API Expression list(std::initializer_list<Expression> elements);
SYMMATH_API Expression list(const std::vector<Expression>& elements);
/// True quando o nó é List. Ausência: expressão nula ou de outra espécie => false (predicado puro).
SYMMATH_API bool is_list(const Expression& expression);

// Constrói um nó NOVO a partir de (head, argumentos) — não recebe nó-fonte, logo não
// preserva payload algum: FnKind, identidade de função customizada e payloads escalares
// (Rational/Numeric/Symbol) nascem padrão para o head pedido. É a base de Apply[f, expr, 0]
// (troca de head) e de adaptadores de tipo, sempre com os argumentos já montados à mão.
SYMMATH_API Expression rebuild(NodeType head, const std::vector<Expression>& arguments);

// --- Valores estendidos (§A do calculo) --------------------------------------
/// ∞ positivo como nó Extended (fora de Rational — limite/integral imprópria).
SYMMATH_API Expression positive_infinity();
/// ∞ negativo como nó Extended.
SYMMATH_API Expression negative_infinity();
/// ∞ complexo (direção indeterminada).
SYMMATH_API Expression complex_infinity();
/// Valor MATEMATICAMENTE indeterminado (0/0, ∞-∞...): é resultado legítimo,
/// não ausência — quem quer ausència usa Expression() nulo.
SYMMATH_API Expression indeterminate();
/// True quando o nó é Extended (algum dos quatro ExtendedKind).
SYMMATH_API bool is_extended(const Expression& expression);
/// Discriminador de Extended; qualquer outro tipo devolve `Indeterminate` (uso defensivo —
/// para distinguir, cheque `is_extended` antes).
SYMMATH_API ExtendedKind extended_kind_of(const Expression& expression);

// --- Funcoes indefinidas -----------------------------------------------------
// f[x] onde f nao esta no catalogo do nucleo: identidade vem de Identifier, nunca de texto.
SYMMATH_API Expression custom_function(Identifier name, const std::vector<Expression>& arguments);
// Predicado do gate de nomes de custom_function: reservado ou do catálogo nativo. Chamadores
// consultam ANTES de chamar (exception-free: prevenção em vez de catch).
SYMMATH_API bool is_reserved_function_name(std::string_view text);
SYMMATH_API bool is_custom_function(const Expression& expression);
SYMMATH_API Identifier custom_function_name(const Expression& expression);

// Função ABSTRATA (Fase 1, DEC-A=A1, docs/archive/questionario_decisoes.md §DEC QV2-7..10): termo funcional sem corpo,
// produzido como Fn com identidade e ZERO argumentos — assento pronto para derivative_term()
// compor a regra da cadeia. Reusa o MESMO gate de nome de custom_function: colisões com o
// catálogo nativo ("sin") ou nomes estruturais reservados são RECUSADAS com motivo nomeado.
// Detecção pública é is_custom_function + args().empty(); nenhum enum novo foi tocado.
SYMMATH_API Expression abstract_function(const Identifier& name);

// --- Forma inerte ------------------------------------------------------------
// Diferente de Hold: Inactive nunca avalia, mas permite inspecionar a estrutura interna.
SYMMATH_API Expression inactive(const Expression& expression);
SYMMATH_API bool is_inactive(const Expression& expression);

// --- Casos condicionais ------------------------------------------------------
// Pares (condicao, valor) em ordem, mais um valor padrao opcional no final.
// --- Relacionais e logicos em nivel Expression -----------------------------
// Equacoes sao Expressions (Solve/Reduce as devolvem), enquanto `greater`, `less` e
// `equal` de core/assumptions.hpp produzem Assumption. O prefixo Ev_ evita colisao.
/// Relacionais/lógicos NÍVEL EXPRESSION (equações que solve/reduce devolvem), distintos
/// dos predicados de Assumption (greater/less/equal em core/assumptions.hpp produzem Assumption).
/// Ex.: `cond_equal(x, number(1))` é a equação x == 1 como valor inserível em solve().
SYMMATH_API Expression cond_equal(const Expression& left, const Expression& right);
SYMMATH_API Expression cond_not_equal(const Expression& left, const Expression& right);
SYMMATH_API Expression cond_less(const Expression& left, const Expression& right);
SYMMATH_API Expression cond_greater(const Expression& left, const Expression& right);
// [DESIG-FASE1/spec §1] Fábricas dos relacionais NÃO-ESTRITOS ('>=' e '<='), irmãs das de cima.
// Ex.: `cond_geq(x, number(0))` é x >= 0 como valor inserível em solve/piecewise.
SYMMATH_API Expression cond_geq(const Expression& left, const Expression& right);
SYMMATH_API Expression cond_leq(const Expression& left, const Expression& right);
SYMMATH_API Expression cond_and(std::initializer_list<Expression> operands);
SYMMATH_API Expression cond_or(std::initializer_list<Expression> operands);
SYMMATH_API Expression cond_not(const Expression& operand);
SYMMATH_API bool is_conditional(const Expression& expression);   // relacional ou logico

// --- Raizes algébricas de grau >= 5 ------------------------------------------
// RootOf(p, k): a k-esima raiz do polinomio p, sem forma radical. Necessario porque Solve
// so fecha ate grau 4 com radicais; independente do bloqueio de D7.
SYMMATH_API Expression root_of(const Expression& polynomial, long long index);
SYMMATH_API bool is_root_object(const Expression& expression);

/// Pares (condição, valor) em ordem literal + valor padrão opcional no final
/// (`otherwise` nulo = sem caso default explícito). Sem avaliação das condições aqui.
/// Ex.: `piecewise({{cond_less(x, number(0)), number(-x)}, {cond_greater(x, number(0)), x}}, number(0))`
/// compõe |x| como árvore tipada.
SYMMATH_API Expression piecewise(const std::vector<Expression>& condition_value_pairs,
                     const Expression& otherwise = Expression());
/// True quando o nó é Piecewise.
SYMMATH_API bool is_piecewise(const Expression& expression);

// Operador de derivacao como valor (ideia de Derivative[n][f]): args[0] e a funcao e
// args[1] eh um no List com as ordens por variavel. Derivative[0][f] devolve f.
SYMMATH_API Expression derivative_term(const Expression& function_term,
                           const std::vector<long long>& orders);
SYMMATH_API bool is_derivative(const Expression& expression);

// Apply[f, expr]: usa os ARGUMENTOS de expr como entrada de f (diferente de Map,
// que atua nos elementos). Constrói um no Apply; a reducao beta e futura.
SYMMATH_API Expression apply_to_args(const Expression& function_term, const Expression& target);

// Cabecalho estrutural de um no. No Wolfram o cabecalho eh um simbolo (Plus, Times,
// Integer, ...); aqui e o proprio enumerador de tipo, mantendo a semantica tipada.
SYMMATH_API NodeType expression_head(const Expression& expression);

SYMMATH_API Expression add(std::initializer_list<Expression> terms);
SYMMATH_API Expression mul(std::initializer_list<Expression> factors);

// --- Operadores (constroem a AST sem simplificar) --------------------------

// [CONSTREF] Unário por VALOR é intencional APENAS no operator+ : ele é um MOVE-SINK puro
// (`return a;`) — pass-by-value casa rvalues direto no retorno sem nenhum refcount atômico;
// const& aqui SERIA PIOR (copia onde hoje há dois steals de ponteiro). O unário '-' consome
// o argumento dentro de make_mul({number(-1), a}): com const& o vector element copia direto
// da origem e a cópia intermediária do parâmetro some (lvalues) ou nem se materializa
// (rvalues) — nunca pior que o regime anterior.
SYMMATH_API Expression operator+(Expression a);
SYMMATH_API Expression operator-(const Expression& a);
SYMMATH_API Expression operator+(const Expression& a, const Expression& b);
SYMMATH_API Expression operator-(const Expression& a, const Expression& b);
SYMMATH_API Expression operator*(const Expression& a, const Expression& b);
SYMMATH_API Expression operator/(const Expression& a, const Expression& b);
SYMMATH_API Expression operator^(const Expression& a, const Expression& b);

/// Construtor nomeado de Pow (semântica idêntica a `operator^`).
SYMMATH_API Expression pow(const Expression& base, const Expression& exponent);
/// Pow com expoente inteiro pequeno; delega a `pow(base, number(exponent))`.
SYMMATH_API Expression pow(const Expression& base, long long exponent);

SYMMATH_API inline Expression operator+(long long a, const Expression& b) { return number(a) + b; }
SYMMATH_API inline Expression operator-(long long a, const Expression& b) { return number(a) - b; }
SYMMATH_API inline Expression operator*(long long a, const Expression& b) { return number(a) * b; }
SYMMATH_API inline Expression operator/(long long a, const Expression& b) { return number(a) / b; }
SYMMATH_API inline Expression operator+(const Expression& a, long long b) { return a + number(b); }
SYMMATH_API inline Expression operator-(const Expression& a, long long b) { return a - number(b); }
SYMMATH_API inline Expression operator*(const Expression& a, long long b) { return a * number(b); }
SYMMATH_API inline Expression operator/(const Expression& a, long long b) { return a / number(b); }
SYMMATH_API inline Expression operator^(const Expression& a, long long b) { return pow(a, b); }
SYMMATH_API inline Expression operator^(long long a, const Expression& b) { return pow(number(a), b); }

/// Fábricas do catálogo elementar: cada uma constrói o nó Fn correspondente,
/// SEM avaliar nem verificar domínio (ex.: `sin(number(0))` permanece a árvore, não 0).
/// Ex.: `cos(x) == cos(x)` por igualdade estrutural; `log(e)` não se reduz automaticamente.
SYMMATH_API Expression sin(const Expression& x);
SYMMATH_API Expression cos(const Expression& x);
SYMMATH_API Expression tan(const Expression& x);
SYMMATH_API Expression exp(const Expression& x);
SYMMATH_API Expression log(const Expression& x);
SYMMATH_API Expression gamma(const Expression& x);
SYMMATH_API Expression beta(const Expression& a, const Expression& b);
SYMMATH_API Expression si(const Expression& x);
SYMMATH_API Expression ei(const Expression& x);
SYMMATH_API Expression abs(const Expression& x);
/// sqrt(x) ≡ `pow(x, 1/2)` por construção (não há Kind dedicado).
SYMMATH_API Expression sqrt(const Expression& x);  // representada como potencia de expoente 1/2
// Fábricas das funções transcendentes restantes do catálogo (implementadas em core/expression.cpp;
// nomes de catálogo consistentes com fn_kind_name: "sinh", "arcsin"...). Aditivas: nenhuma
// assinatura existente muda.
SYMMATH_API Expression sinh(const Expression& x);
SYMMATH_API Expression cosh(const Expression& x);
SYMMATH_API Expression tanh(const Expression& x);
SYMMATH_API Expression arcsin(const Expression& x);
SYMMATH_API Expression arccos(const Expression& x);
SYMMATH_API Expression arctan(const Expression& x);
/// Funções especiais do catálogo já definidas em src/core/expression.cpp (FnKind::Erf/Floor/Sign);
/// declaração aditiva — antes só alcançáveis por `make_fn`.
SYMMATH_API Expression erf(const Expression& x);
SYMMATH_API Expression floor(const Expression& x);
SYMMATH_API Expression sign(const Expression& x);

// Recíprocos trig/hiperbólicas — AÇÚCAR ESTRUCTURAL (DEC-06 = OPCAO_B, docs/archive/questionario_decisoes.md §DEC).
// NINGÚN enumerador nuevo en FnKind: sec(x) es POR CONSTRUCCIÓN pow(cos(x), -1) y análogamente
// csc/sech/csch sobre sin/cosh/sinh. Consecuencias documentadas:
//   * El catálogo fn_kind_of/catalog_fn_names NO cambia: "sec" no es nombre de núcleo.
//   * Matching/patterns ven un nó Pow con base Fn(Cos|Sin|Cosh|Sinh): un patrón que case la
//     base Fn NO distingue a sec(x) de cualquier cos(u)^{-1} estructuralmente igual — no hay
//     kind dedicado que lo separe (gap aceptado por decisión del usuario).
//   * El formatador imprime pow(cos(x),-1) (sin sugar de impresión; el roundtrip de parser
//     permanece honesto porque "sec" no existe como nombre de catálogo).
// Las identidades que las usan (piragórica extendida con recíprocos, tanh² = 1 − cosh^{-2})
// viven en internal/trig_identities.*.
SYMMATH_API Expression sec(const Expression& x);
SYMMATH_API Expression csc(const Expression& x);
SYMMATH_API Expression sech(const Expression& x);
SYMMATH_API Expression csch(const Expression& x);
/// coth(a) ≡ cosh(a)·sinh(a)^(-1) — razão definicional, não recíproco único:
/// mesmo açúcar estrutural DEC-06, sem FnKind novo (o parser não ganha 'coth'
/// como nome de núcleo; a conversão do REPL chama esta fábrica).
SYMMATH_API Expression coth(const Expression& x);

// --- Utilitarios (funcoes puras) -------------------------------------------

/// Igualdade ESTRUTURAL (mesma pergunta de `operator==`, forma funcional):
/// compara tipo, payloads discriminantes e filhos recursivamente.
/// NÃO executa simplificação: `expr_equal(x + y, y + x)` é false até haver canonicalização —
/// equivalência matemática vive em equivalent() (core/equivalence.hpp).
SYMMATH_API bool expr_equal(const Expression& a, const Expression& b);   // igualdade estrutural
// Igualdade estrutural com overloads de std::optional: chamadores de faces de verificação
// (std::optional<Expression>) comparam direto, sem envolver o esperado em optional nem
// desempacotar com .value(). Dois optionals ausentes contam como iguais; ausente vs valor, não.
SYMMATH_API bool is_equal(const Expression& a, const Expression& b);
SYMMATH_API bool is_equal(const std::optional<Expression>& a, const Expression& b);
SYMMATH_API bool is_equal(const Expression& a, const std::optional<Expression>& b);
SYMMATH_API bool is_equal(const std::optional<Expression>& a, const std::optional<Expression>& b);
/// Número total de nós da floresta (raiz incluída). Expressão nula conta 0.
SYMMATH_API std::size_t count_nodes(const Expression& e);

/// Impressão via o formatador único (src/internal/text.cpp): dump prefixado estável
/// (`add(x,mul(2,y))`...). Removido no perfil SYMMATH_NO_IO (declaração e definição).
#ifndef SYMMATH_NO_IO
SYMMATH_API std::ostream& operator<<(std::ostream& os, const Expression& e);  // via formatador
#endif

}  // namespace symmath

// [ROM-02] Extern template: uma instancia explicita vive em src/core (expression.cpp /
// nodes.cpp); os TUs consumidores param de materializar os corpos dos membros na propria unidade.
extern template class std::vector<symmath::Expression>;
extern template class std::vector<symmath::NodePtr>;
