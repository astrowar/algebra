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

// Predicados por família (só a família, sem subtipo): para cadeias que
// agrupam a família inteira, sem enumerar subtipos.
constexpr bool is_numeric(NodeIdentity identity) { return identity.family == NodeFamily::Numeric; }
/// True somente quando a família de `identity` é Atomic.
constexpr bool is_atomic(NodeIdentity identity) { return identity.family == NodeFamily::Atomic; }
/// True somente quando a família de `identity` é Algebraic.
constexpr bool is_algebraic(NodeIdentity identity) { return identity.family == NodeFamily::Algebraic; }
/// True somente quando a família de `identity` é Functional.
constexpr bool is_functional(NodeIdentity identity) { return identity.family == NodeFamily::Functional; }
/// True somente quando a família de `identity` é Evaluation.
constexpr bool is_evaluation(NodeIdentity identity) { return identity.family == NodeFamily::Evaluation; }
/// True somente quando a família de `identity` é Structural.
constexpr bool is_structural(NodeIdentity identity) { return identity.family == NodeFamily::Structural; }
/// True somente quando a família de `identity` é Calculus.
constexpr bool is_calculus(NodeIdentity identity) { return identity.family == NodeFamily::Calculus; }
/// True somente quando a família de `identity` é LinearAlgebra.
constexpr bool is_linear_algebra(NodeIdentity identity) {
  return identity.family == NodeFamily::LinearAlgebra;
}
/// True somente quando a família de `identity` é Logic.
constexpr bool is_logic(NodeIdentity identity) { return identity.family == NodeFamily::Logic; }

// Valores que um racional nao representa. Vivem FORA de Rational: ∞ e Indeterminate nao
// sao numeros, sao resultados de limites/integrais impróprias.
enum class ExtendedKind { PosInfinity, NegInfinity, ComplexInfinity, Indeterminate };

/**
 * @details Retorna o nome diagnóstico de um ExtendedKind.
 * @param kind Espécie consultada.
 * @return Literal ASCII; "?" para valor fora do enum.
 */
SYMMATH_API const char* extended_kind_name(ExtendedKind kind);

// Segunda camada sobre NodeIdentity (camada 1, estrutural): agrupa identidades
// em categorias de tratamento, para switches que já agrupavam os mesmos
// conjuntos. Atom = folha sem estrutura (Rational, Symbol, Constant, Complex,
// Approximate, Extended); Algebraic = Add/Mul/Pow/RootOf; Function =
// Fn/Lambda/Apply; Structure = List/Derivative/Piecewise; Wrapper =
// Hold/Inactive (formas que preservam/inerizam o conteúdo).
enum class NodeCategory { Atom, Algebraic, Function, Structure, Wrapper };

/**
 * @details Classifica uma identidade na sua categoria de tratamento (segunda camada).
 * @param identity Identidade consultada.
 * @return Categoria correspondente.
 */
SYMMATH_API NodeCategory node_category(NodeIdentity identity);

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
  BigO,
  // [MIGRAÇÃO docs/nodes.md] Relacionais/lógicos nível expressão saíram de FnKind (Ev*)
  // para nós próprios: Logic::Relation / Logic::LogicalOp (cond_* em nodes.cpp).
  // Sum/Product saíram de FnKind para nós próprios: Calculus::Sum / Calculus::Product
  // (make_sum/make_product). Integral indefinida virou Calculus::Integral (integral_term).
  // Binomial segue como átomo tipado de FnKind.
  Binomial,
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
  // [ERFI] APPEND-ONLY: Erfi(x) = (2/√π)·∫₀^x e^{t²} dt — primitiva de
  // e^{+ax²} (G&R 2.15x). Derivada (2/√π)·e^{u²}·u' (DerivShape::ImaginaryGaussianExp).
  Erfi,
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
  // [CEILING] APPEND-ONLY: Ceiling(x) — teto de x (par simétrico de Floor).
  // Dobra de literais racionais no mesmo sítio de Floor (simplify_candidate).
  Ceiling,
  // [BESSEL] APPEND-ONLY: BesselJ(nu, x) / BesselY(nu, x) — funções de Bessel de
  // primeira e segunda espécie (2 args: ordem, argumento). Sem derivada simbólica
  // nesta fatia (fail-closed no fn_catalog: derivar via special_function/EDO);
  // numérico via série de potências em fn_double_2arg (num_detail) com tetos
  // nomeados (|x| <= 15, ordem inteira |nu| <= 20 ou nu não-inteiro); numv_eval
  // herda a digitização. J(0,0)=1, J(nu>0,0)=0; Y definido só para x > 0 real.
  BesselJ,
  BesselY,
  // [CONJ] APPEND-ONLY: Conj(x) — conjugado complexo inerte. Dobra de Q(i) literais /
  // formas distribuíveis via complex_expand/complex_conjugate; Conj(Conj(x)) involui;
  // fora disso permanece inerte (nunca palpite). Sem entrada no fn_catalog (sem derivada).
  Conj,
  // [CI] APPEND-ONLY: Ci(x) = -∫_x^∞ cos(t)/t dt — primitiva de cos(u)/u (G&R 2.11x,
  // par de Si). Derivada cos(u)/u·u' (DerivShape::CosOverU); Ci(0+) singular
  // (logarítmica: NotableAtZero::Absent), Ci(+∞) = 0. Numérico por série
  // γ + ln x + Σ (-1)^k x^{2k}/(2k·(2k)!) para 0 < x ≤ 10 (num_detail::ci_series).
  Ci,
  // [HYPERGEOMETRIC] APPEND-ONLY: Hypergeometric2F1(a, b; c; z) — função
  // hipergeométrica de Gauss (4 args: a, b, c, z). Sem derivada simbólica
  // nesta fatia (fail-closed: sem linha em fn_catalog — a derivada em z é
  // (a*b/c)*2F1(a+1,b+1;c+1;z), residual); sem entrada numérica de 4 args
  // (num_detail só despacha 1/2 args). `hyperexpand` (calculus/sum_product)
  // expande só a série TERMINANTE (a ou b inteiro <= 0, polinômio em z).
  Hypergeometric2F1,
  // [INDEF-INTEGRAL] Integral indefinida não avaliada virou nó Calculus::Integral
  // (integral_term, 2 args: integrando, variável) — ver nodes.cpp.
  // [ARCSINH-ARCCOSH] APPEND-ONLY (D-19: FnKind não é nó novo): ArcSinh(x) =
  // ln(x+√(x²+1)), derivada 1/√(1+u²) (DerivShape::ReciprocalSqrtOnePlusSq);
  // ArcCosh(x) = ln(x+√(x²−1)), derivada 1/√(u²−1) (DerivShape::ReciprocalSqrtSqMinusOne).
  // Aridade 1 (fábricas arcsinh/arccosh); numérico via std::asinh/std::acosh.
  ArcSinh,
  ArcCosh,
  // [ARCTANH] APPEND-ONLY (D-19): ArcTanh(x) = (1/2)*ln((1+x)/(1-x)),
  // derivada 1/(1-u^2) (DerivShape::ReciprocalOneMinusSq); domínio real |x| < 1.
  ArcTanh,
};

// Espécie de um nó Logic::Relation (comparações) e Logic::LogicalOp (And/Or/Not).
// inequalities::Relation é a mesma família para desigualdades (Equal, ...).
// And/Or/Not vivem aqui porque LogicalOp compartilha o payload `relation` do nó.
enum class RelationKind { Equal, NotEqual, Less, Greater, GreaterEq, LessEq, And, Or, Not };

/**
 * @details Converte um nome externo no enumerador do catálogo de funções.
 * @param name Nome externo.
 * @return Enumerador correspondente; FnKind::None quando fora do catálogo.
 */
SYMMATH_API FnKind fn_kind_of(std::string_view name);
/**
 * @details Retorna o nome ASCII de um enumerador de função.
 * @param kind Enumerador consultado.
 * @return Nome ASCII; "?" para valor fora do catálogo.
 */
SYMMATH_API std::string_view fn_kind_name(FnKind kind);
/**
 * @details Retorna os nomes de todas as funções nativas do catálogo.
 * @return Vetor de nomes ASCII, sem None.
 */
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
// [HEAP-BUDGET] Orçamento de heap para blocos de nó (IntrusivePtr::make é o ÚNICO
// ponto de alocação de Node). SYMMATH_NODE_HEAP_BUDGET_BYTES (CMake:
// -DSYMMATH_HEAP_BUDGET_KB=N) = 0 (padrão) desliga; > 0 faz make() recusar via
// reject_overflow ANTES de alocar quando o teto seria estourado — fail-closed,
// mesmo canal do teto de profundidade. Contador thread_local (contrato
// single-thread 902a475): bytes vivos de blocos, debitados em release() ao zerar.
#ifndef SYMMATH_NODE_HEAP_BUDGET_BYTES
#define SYMMATH_NODE_HEAP_BUDGET_BYTES 0
#endif
inline std::size_t& node_heap_live_bytes() {
  thread_local std::size_t live = 0;
  return live;
}
inline void node_heap_charge(std::size_t bytes) noexcept {
  node_heap_live_bytes() += bytes;
}
inline void node_heap_discharge(std::size_t bytes) noexcept {
  node_heap_live_bytes() -= bytes;
}

template <class T>
class IntrusivePtr {
 public:
  using element_type = T;

  /**
   * @details Cria um handle nulo.
   * @note Equivale a um ponteiro inteligente vazio.
   */
  IntrusivePtr() noexcept = default;
  /**
   * @details Copia um handle, incrementando a contagem de referências.
   * @param other Handle copiado.
   */
  IntrusivePtr(const IntrusivePtr& other) noexcept : ptr_(other.ptr_) {
    if (ptr_ != nullptr) ++header_of(ptr_)->count;   // incremento simples: sem átomos (902a475)
  }
  /**
   * @details Move um handle, deixando a origem nula.
   * @param other Handle movido.
   */
  IntrusivePtr(IntrusivePtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}

  /**
   * @details Copia um handle de tipo convertível, incrementando a contagem.
   * @param other Handle de tipo U convertível para T.
   */
  template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>  // NOLINT
  IntrusivePtr(const IntrusivePtr<U>& other) noexcept : ptr_(other.ptr_) {
    if (ptr_ != nullptr) ++header_of(ptr_)->count;
  }
  /**
   * @details Move um handle de tipo convertível, deixando a origem nula.
   * @param other Handle de tipo U convertível para T.
   */
  template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>  // NOLINT
  IntrusivePtr(IntrusivePtr<U>&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}

  /**
   * @details Libera a posse do handle, destruindo o nó quando a contagem zera.
   */
  ~IntrusivePtr() { release(); }

  /**
   * @details Atribui uma cópia de um handle, liberando a posse antiga.
   * @param other Handle copiado.
   * @return Referência ao destino.
   */
  IntrusivePtr& operator=(const IntrusivePtr& other) noexcept {
    T* incoming = other.ptr_;
    if (incoming != ptr_) {
      release();               // solta a posse antiga ANTES de contar a nova (nunca conta-zero espúrio:
      ptr_ = incoming;         // se outro handle referencia o mesmo nó, a referência dele mantém rc ≥ 1)
      if (ptr_ != nullptr) ++header_of(ptr_)->count;
    }
    return *this;
  }
  /**
   * @details Atribui por movimento, liberando a posse antiga e deixando a origem nula.
   * @param other Handle movido.
   * @return Referência ao destino.
   */
  IntrusivePtr& operator=(IntrusivePtr&& other) noexcept {
    if (this != &other) {
      release();
      ptr_ = std::exchange(other.ptr_, nullptr);
    }
    return *this;
  }

  /**
   * @details Testa se o handle não é nulo.
   * @return true quando há nó.
   */
  explicit operator bool() const noexcept { return ptr_ != nullptr; }
  /**
   * @details Retorna o ponteiro armazenado.
   * @return Ponteiro para o nó, possivelmente nulo.
   */
  T* get() const noexcept { return ptr_; }
  /**
   * @details Acessa o nó armazenado como ponteiro.
   * @return Ponteiro para o nó.
   */
  T* operator->() const noexcept { return ptr_; }
  /**
   * @details Acessa o nó armazenado como referência.
   * @return Referência ao nó.
   */
  T& operator*() const noexcept { return *ptr_; }

  /**
   * @details Retorna a contagem forte de referências.
   * @return Contagem de referência; 0 quando nulo.
   */
  std::size_t use_count() const noexcept { return ptr_ != nullptr ? header_of(ptr_)->count : 0; }

  /**
   * @details Constrói um objeto numa única alocação com contagem inicial 1.
   * @param args Argumentos repassados ao construtor.
   * @return Handle dono do objeto construído.
   */
  template <class... Args>
  static IntrusivePtr make(Args&&... args) {
    static_assert(static_cast<std::uint64_t>(sizeof(T)) <= kRefCountLimitBytes,
                  "contador u32 cobre allocations até 4 GiB (contrato embarcado)");
    if (SYMMATH_NODE_HEAP_BUDGET_BYTES > 0 &&
        node_heap_live_bytes() + kAllocationBytes > SYMMATH_NODE_HEAP_BUDGET_BYTES)
      reject_overflow("construcao recusada: orcamento de heap de nos estourado");
    char* base = static_cast<char*>(::operator new(kAllocationBytes));
    node_heap_charge(kAllocationBytes);  // só após o new ter sucesso (bad_alloc não infla)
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
  // NOTE: o static_assert de sizeof(T) vive em make() (instanciado só
  // quando chamado, com T completo) — avaliá-lo aqui instanciava
  // IntrusivePtr<T> antes de Node ser completo (NodeArgs guarda NodePtr
  // por valor).

  /**
   * @details Retorna o cabeçalho de contagem na base da alocação.
   * @param base Base da alocação.
   * @return Cabeçalho com a contagem.
   */
  static RefHeader* header_at(char* base) noexcept {
    return reinterpret_cast<RefHeader*>(base);
  }
  /**
   * @details Retorna o cabeçalho de contagem de um objeto.
   * @param obj Objeto alocado.
   * @return Cabeçalho de contagem.
   */
  static RefHeader* header_of(T* obj) noexcept {
    // remove_const antes do arithmetic de bytes: handles const apontam para o dono NÃO-const da
    // caixa (o rc é estado da alocação, não do valor — comentário [INTRUSIVE-RC] no topo).
    return header_at(reinterpret_cast<char*>(const_cast<std::remove_const_t<T>*>(obj)) - kHeaderPad);
  }

  /**
   * @details Libera a posse, destruindo o nó iterativamente quando a contagem zera.
   */
  void release() noexcept {
    if (ptr_ == nullptr) return;
    RefHeader& header = *header_of(ptr_);
    --header.count;                       // decrementação simples: SEM átomos/locks (902a475)
    if (header.count == 0) {
      const_cast<std::remove_const_t<T>*>(ptr_)->~T();   // ~Node drena filhos iterativos (QV2) antes do free
      node_heap_discharge(kAllocationBytes);
      ::operator delete(reinterpret_cast<char*>(const_cast<std::remove_const_t<T>*>(ptr_)) - kHeaderPad);
    }
    ptr_ = nullptr;
  }

  /**
   * @details Adota um ponteiro já alocado como posse do handle.
   * @param owned Ponteiro adotado.
   * @note Só a fábrica make() deve construir por aqui.
   */
  explicit IntrusivePtr(T* owned) noexcept : ptr_(owned) {}

  template <class>
  friend class IntrusivePtr;

  T* ptr_ = nullptr;
};

/**
 * @details Testa identidade de handle por ponteiro armazenado.
 * @param a Primeiro handle.
 * @param b Segundo handle.
 * @return true quando os ponteiros coincidem.
 * @note Não é igualdade estrutural de valores.
 */
template <class T, class U>
bool operator==(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() == b.get();
}
/**
 * @details Testa diferença de handle por ponteiro armazenado.
 * @param a Primeiro handle.
 * @param b Segundo handle.
 * @return true quando os ponteiros diferem.
 */
template <class T, class U>
bool operator!=(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() != b.get();
}
/**
 * @details Testa se o handle não é nulo.
 * @param a Handle consultado.
 * @return true quando há nó.
 */
template <class T>
bool operator==(const IntrusivePtr<T>& a, std::nullptr_t) noexcept { return a.get() == nullptr; }
/**
 * @details Testa se o handle é nulo.
 * @param a Handle consultado.
 * @return true quando não há nó.
 */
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
