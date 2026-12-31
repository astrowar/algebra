// IntrusivePtr — refcontagem intrusiva da AST, em header proprio.
//
// Extraido de expression.hpp. Declaracoes que citam NodePtr (assinaturas,
// parametros por referencia) podem incluir ESTE header em vez de
// expression.hpp; membro por valor de NodePtr — ou qualquer uso que
// instancie o template (destrutor, make) — continua exigindo Node
// completo, ou seja expression.hpp. So depende de trap.hpp
// (reject_overflow) e fwd.hpp (Node incompleto).
#pragma once
#include "symmath/core/api.hpp"
#include "symmath/core/fwd.hpp"
#include "symmath/core/trap.hpp"

#include <cstddef>
#include <cstdint>
#include <new>
#include <type_traits>
#include <utility>

namespace symmath {

// Declaração interna: definida em src/core/trap.cpp (via internal/trap_detail.hpp).
// intrusive_ptr usa apenas o nome; trap.hpp (público) não a declara mais.
[[noreturn]] void reject_overflow(const char* context);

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

}  // namespace symmath
