// folly_vec.hpp — small vector com storage INLINE (SBO) vendorizado de Meta folly.
//
// PROVENIÊNCIA: adaptado de https://github.com/meta/folly, arquivo folly/container/small_vector.h,
// commit b25e572 (2026-12-17), Apache License 2.0 (licença preservada abaixo). Materializa a fatia
// F2b do plano docs/portabilidade_stdcpp.md §3 (small-vector interno para payloads pequenos).
// Decisão fundamentada da seleção: tmp/folly_vector_decision.md.
//
// ADAPTAÇÕES À CASA (listadas integralmente — lição de fidelidade upstream):
//   1. throw_exception<std::length_error/out_of_range>(msg) -> symmath::reject()/reject_overflow():
//      profile padrão lança lógica derivada; SYMMATH_NO_EXCEPTIONS trap sem unwinding (core/trap.hpp).
//   2. checkedMalloc/goodMallocSize/sizedFree -> ::operator new / ::operator delete(ptr, bytes):
//      mantém o funil ÚNICO de alocação da casa (as medições de tmp/alloc_bench.cpp contam aqui).
//      O arredondamento jemalloc-class de goodMallocSize foi trocado por ARREDONDAMENTO DE 64 B
//      (granularidade típica do CRT Windows) — mesma função amortecida de crescimento.
//   3. makeGuard (folly/ScopeGuard.h) -> make_guard local equivalente (rollback/dismiss idênticos).
//   4. Machinery de policies (policy_in_situ_only, merge/detection idioms, modo inteiro legacy)
//      colapsada para o caso usado pela casa: SizeType=size_t, heap-spill sempre permitido,
//      MaxInline >= 1 garantido por static_assert. O parâmetro Policy upstream foi removido.
//   5. Caminho IsRelocatable (memcpy bitwise de elementos não-triviais) REMOVIDO: permanecem o
//      caminho genérico move-construct e o atalho trivially-copyable. Comportamento observável
//      idêntico; perda apenas de micro-performance em tipos exóticos.
//   6. Specialization std::hash<small_vector> (dep folly/hash/Hash.h) e anotadores SanitizeLeak
//      (annotate_object_leaked/collected) removidos; assume_unreachable() virou no-op.
//   7. catch_exception em shrink_to_fit removido: falha de alocação propaga (como std::vector).
//   8. insert() em posição != fim tem garantia BÁSICA (não strong como upstream). Nenhum sítio da
//      casa depende da garantia strong neste contêiner.
//   9. Namespacing symmath::internal; macros FOLLY_* eliminadas ou renomeadas SYMVEC_*.
//
// Contrato rápido: interface próxima de std::vector<T> (iterators=T*, ordem de inserção preservada,
// cópia/move por valor) com até MaxInline elementos vivos SEM alocação de heap. Além disso, spill
// automático para heap (~1.5x por realloc conforme compute_new_size()). Vector vazio NÃO aloca.
// max_size()/size()/empty()/capacity() seguem std::vector onde observável.
/*
 * Copyright (c) Meta Platforms, Inc. and affiliates.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <algorithm>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

#include "symmath/core/trap.hpp"

namespace symmath {
namespace internal {

// ---------------- guard-scope local (substitui folly ScopeGuard/makeGuard) -------------
template <class Fn>
class small_guard {
  Fn fn_;
  bool armed_ = true;

 public:
  explicit small_guard(Fn fn) : fn_(std::move(fn)) {}
  small_guard(const small_guard&) = delete;
  small_guard& operator=(const small_guard&) = delete;
  ~small_guard() {
    if (armed_) {
      fn_();
    }
  }
  void dismiss() { armed_ = false; }
};

template <class Fn>
small_guard<std::remove_cvref_t<Fn>> make_guard(Fn&& fn) {
  return small_guard<std::remove_cvref_t<Fn>>(std::forward<Fn>(fn));
}

// Onde o upstream usa assume_unreachable(): no-op honesto (caminhos já filtrados).
inline void symvec_assume_unreachable() noexcept {}

#if defined(__GNUC__) && !defined(__clang__)
#define SYMVEC_PACKED __attribute__((packed))
#else
#define SYMVEC_PACKED
#endif

#ifndef __cpp_lib_three_way_comparison
#error "folly_vec exige C++23 (__cpp_lib_three_way_comparison)"
#endif

namespace detail {

// Trivially-copyable E movível: permite relocação bitwise quando aplicável.
template <typename T>
inline constexpr bool sv_should_trivially_copy =
    std::is_trivially_copyable_v<T> && std::is_move_constructible_v<T>;

// Desloca os construídos [first, old_end) delta posições à direita e preenche a janela
// [first, first+delta) chamando fill(indice_da_janela, buraco) EM ORDEM DIRETA. Geometria do
// upstream moveObjectsRightAndCreate: a janela de inserção é contígua a partir de `first`.
// Garantia BÁSICA (adaptação 8): sem rollback forte intermédio; capacidade pré-existente é
// responsabilidade do chamador (make_size antes).
template <class T, class Fill>
void sv_shift_right_and_fill(T* first, T* old_end, std::size_t delta, Fill&& fill) {
  if (delta == 0) {
    return;
  }
  const std::size_t count_old = static_cast<std::size_t>(old_end - first);
  if constexpr (sv_should_trivially_copy<T>) {
    if (count_old > 0) {
      std::memmove(first + delta, first, count_old * sizeof(T));
    }
  } else {
    // Move da cauda para a cabeça: cada fonte já lida vira destino sobrescrito.
    for (std::size_t p = count_old + delta; p-- > delta;) {
      std::construct_at(first + p, std::move(first[p - delta]));
    }
    for (std::size_t s = std::min(count_old, delta); s-- > 0;) {
      std::destroy_at(first + s);
    }
  }
  for (std::size_t i = 0; i < delta; ++i) {
    fill(i, first + i);
  }
}

// Preenche região usando op(); desfaz em caso de exceção (garantia básica).
template <class T, class Function>
void sv_populate_mem_forward(T* mem, std::size_t n, Function const& op) {
  std::size_t idx = 0;
  {
    auto rollback = make_guard([&] { std::destroy_n(mem, idx); });
    for (std::size_t i = 0; i < n; ++i) {
      op(&mem[idx]);
      ++idx;
    }
    rollback.dismiss();
  }
}

// Copia from_size elementos de from para to, parcialmente-inicializado até to_size.
template <class Iterator1, class Iterator2>
void sv_partially_uninitialized_copy(
    Iterator1 from, std::size_t from_size, Iterator2 to, std::size_t to_size) {
  const std::size_t min_size = std::min(from_size, to_size);
  std::copy(from, from + min_size, to);
  if (from_size > to_size) {
    std::uninitialized_copy(from + min_size, from + from_size, to + min_size);
  } else {
    std::destroy(to + min_size, to + to_size);
  }
}

inline constexpr std::size_t k_constructive_line_bytes =
#ifdef __cpp_lib_hardware_interference_size
    std::hardware_constructive_interference_size;
#else
    64;
#endif

}  // namespace detail

// ---------------------------------------------------------------------------------------
// small_vector<T, MaxInline>: payload <= MaxInline vive NA PRÓPRIA STRUCT (zero heap).
template <class Value, std::size_t RequestedMaxInline>
class small_vector {
  static_assert(RequestedMaxInline >= 1, "folly_vec: use std::vector p/ volumes grandes");

  static constexpr std::size_t k_size_of_value_ptr = sizeof(Value*);
  static constexpr std::size_t k_size_of_value = sizeof(Value);
  // Nunca menos que o pedido; se couberem mais values que ponteiros na palavra, inline MAIS.
  static constexpr std::size_t MaxInline{
      k_size_of_value_ptr / k_size_of_value < RequestedMaxInline
          ? RequestedMaxInline
          : k_size_of_value_ptr / k_size_of_value};

  // Bit MSB de size_ marca armazenamento externo; tamanho lógico nos bits baixos.
  static constexpr std::size_t k_extern_mask =
      std::size_t(1) << (sizeof(std::size_t) * 8 - 1);
  static constexpr std::size_t k_clear_mask = k_extern_mask;
  static constexpr std::size_t policy_max_size() {
    return std::size_t(~k_clear_mask);
  }
  // Arredondamento de granularidade de heap (adaptação 2): múltiplo de 64 B.
  static constexpr std::size_t k_heap_granularity = 64;

 public:
  using value_type = Value;
  using allocator_type = std::allocator<Value>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = value_type&;
  using const_reference = value_type const&;
  using pointer = value_type*;
  using const_pointer = value_type const*;
  using iterator = value_type*;
  using const_iterator = value_type const*;
  using reverse_iterator = std::reverse_iterator<iterator>;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;

  // ------------------------------------------------------------------ storage layout
 private:
  struct HeapPtrWithCapacity {
    value_type* heap_;
    std::size_t capacity_;

    std::size_t get_capacity() const { return capacity_; }
    void set_capacity(std::size_t c) { capacity_ = c; }
    std::size_t allocation_extra_bytes() const { return 0; }
  } SYMVEC_PACKED;

  // Sem espaço inline p/ capacity: capacity mora ANTES do bloco retornado pelo new.
  struct HeapPtr {
    value_type* heap_;

    std::size_t get_capacity() const {
      return heap_
          ? *static_cast<std::size_t*>(unshift_pointer(heap_, k_heapify_capacity_size))
          : 0;
    }
    void set_capacity(std::size_t c) {
      *static_cast<std::size_t*>(unshift_pointer(heap_, k_heapify_capacity_size)) = c;
    }
    std::size_t allocation_extra_bytes() const { return k_heapify_capacity_size; }
  } SYMVEC_PACKED;

  static void* shift_pointer(void* p, std::size_t bytes) noexcept {
    return static_cast<char*>(p) + bytes;
  }
  static void* unshift_pointer(void* p, std::size_t bytes) noexcept {
    return static_cast<char*>(p) - bytes;
  }

  static constexpr std::size_t k_max_inline_non_zero = MaxInline ? MaxInline : 1u;
  // Célula com o TAMANHO E ALINHAMENTO de Value (não só alignment: sizeof(cell) ==
  // sizeof(Value)), caso contrário o storage inline vaza pro membro seguinte.
  struct SvStorageCell {
    alignas(Value) unsigned char bytes_[sizeof(Value)];
  };
  using InlineStorageType = std::conditional_t<
      sizeof(value_type) * MaxInline != 0,
      SvStorageCell[k_max_inline_non_zero],
      char>;

  static constexpr bool k_may_copy_whole_inline_storage =
      sizeof(InlineStorageType) <= detail::k_constructive_line_bytes / 2;
  static constexpr bool k_should_copy_whole_inline_storage_trivial =
      detail::sv_should_trivially_copy<Value> && k_may_copy_whole_inline_storage;

  // Capacity cabe dentro do union sem aumentá-lo => campo direto; senão prefixo no heap.
  static constexpr bool k_has_inline_capacity =
      sizeof(HeapPtrWithCapacity) <= sizeof(InlineStorageType);

  // Prefixo de capacity alinhado p/ não desalinhar value_type no heap.
  static constexpr std::size_t k_heapify_capacity_size =
      (sizeof(HeapPtrWithCapacity) + alignof(value_type) - 1) / alignof(value_type) *
      alignof(value_type);

  using PointerType =
      std::conditional_t<k_has_inline_capacity, HeapPtrWithCapacity, HeapPtr>;

  union Data {
    explicit Data() { pdata_.heap_ = nullptr; }
    PointerType pdata_;
    InlineStorageType storage_;

    value_type* buffer() noexcept {
      return reinterpret_cast<value_type*>(static_cast<void*>(&storage_));
    }
    value_type const* buffer() const noexcept {
      return reinterpret_cast<value_type const*>(static_cast<void const*>(&storage_));
    }
    value_type* heap() noexcept { return pdata_.heap_; }
    value_type const* heap() const noexcept { return pdata_.heap_; }
    std::size_t get_capacity() const { return pdata_.get_capacity(); }
    void set_capacity(std::size_t c) { pdata_.set_capacity(c); }
  } u_;

  // ------------------------------------------------------------------ size policy
  std::size_t do_size() const { return size_ & ~k_clear_mask; }
  bool is_extern() const { return (size_ & k_extern_mask) != 0; }
  void set_extern(bool b) {
    size_ = b ? (size_ | k_extern_mask) : (size_ & ~k_extern_mask);
  }
  void set_size(std::size_t sz) {
    assert(sz <= policy_max_size());
    size_ = (k_clear_mask & size_) | sz;
  }
  void increment_size(std::size_t n) {
    assert(do_size() + n <= policy_max_size());
    size_ += n;
  }
  void swap_size_policy(small_vector& o) { std::swap(size_, o.size_); }
  void reset_size_policy() { size_ = 0; }

  std::size_t size_;

 public:
  // ------------------------------------------------------------------ ctors/dtor
  small_vector() noexcept(noexcept(Data())) : size_(0) {}

  small_vector(const small_vector& o) : size_(0) {
    if constexpr (k_should_copy_whole_inline_storage_trivial) {
      if (!o.is_extern()) {
        copy_whole_inline_storage_trivial(o);
        return;
      }
    }
    auto n = o.size();
    make_size</*ignore_existing_data*/ true>(n);
    {
      auto rollback = make_guard([&] { free_heap(); });
      std::uninitialized_copy(o.begin(), o.begin() + n, begin());
      rollback.dismiss();
    }
    set_size(n);
  }

  small_vector(small_vector&& o) noexcept(
      std::is_nothrow_move_constructible_v<Value>)
      : size_(0) {
    take_external_from(o);
  }

  small_vector(std::initializer_list<value_type> il) : size_(0) {
    construct_range(il.begin(), il.end());
  }

  explicit small_vector(std::size_t n) : size_(0) {
    do_construct(n, [&](value_type* p) { std::construct_at(p); });
  }

  small_vector(std::size_t n, const value_type& t) : size_(0) {
    do_construct(n, [&](value_type* p) { std::construct_at(p, t); });
  }

  ~small_vector() { destroy(); }

  small_vector& operator=(const small_vector& o) {
    if (this != &o) {
      if constexpr (k_should_copy_whole_inline_storage_trivial) {
        if (!is_extern() && !o.is_extern()) {
          copy_whole_inline_storage_trivial(o);
          return *this;
        }
      }
      if (o.size() < capacity()) {
        const std::size_t o_size = o.size();
        detail::sv_partially_uninitialized_copy(o.begin(), o_size, begin(), size());
        set_size(o_size);
      } else {
        assign(o.begin(), o.end());
      }
    }
    return *this;
  }

  small_vector& operator=(small_vector&& o) noexcept(
      std::is_nothrow_move_constructible_v<Value>) {
    if (this != &o) {
      if (is_extern() || o.is_extern()) {
        reset();
      }
      if (!o.is_extern()) {
        if constexpr (k_should_copy_whole_inline_storage_trivial) {
          copy_whole_inline_storage_trivial(o);
          o.reset_size_policy();
        } else {
          const std::size_t o_size = o.size();
          detail::sv_partially_uninitialized_copy(
              std::make_move_iterator(o.u_.buffer()),
              o_size,
              u_.buffer(),
              size());
          set_size(o_size);
          o.clear();
        }
      } else {
        take_external_from(o);
      }
    }
    return *this;
  }

  small_vector& operator=(std::initializer_list<value_type> il) {
    assign(il.begin(), il.end());
    return *this;
  }

  // ------------------------------------------------------------------ comparison
  bool operator==(const small_vector& o) const {
    return size() == o.size() && std::equal(begin(), end(), o.begin());
  }

  friend auto operator<=>(const small_vector& a, const small_vector& b)
      requires std::three_way_comparable<Value> {
    return std::lexicographical_compare_three_way(a.begin(), a.end(), b.begin(), b.end());
  }

  // ------------------------------------------------------------------ capacity
  static constexpr std::size_t max_size() { return policy_max_size(); }
  std::size_t size() const noexcept { return do_size(); }
  bool empty() const noexcept { return !size(); }
  std::size_t capacity() const {
    return is_extern() ? u_.get_capacity() : MaxInline;
  }
  void reserve(std::size_t sz) { make_size(sz); }
  void shrink_to_fit() {
    if (!is_extern() || size() == capacity()) {
      return;
    }
    small_vector old = std::exchange(*this, small_vector{});
    reserve(old.size());
    std::move(old.begin(), old.end(), std::back_inserter(*this));
  }
  [[deprecated("compat std::vector")]] allocator_type get_allocator() const {
    return {};
  }

  // ------------------------------------------------------------------ iterators
  iterator begin() noexcept { return data(); }
  iterator end() noexcept { return data() + size(); }
  const_iterator begin() const noexcept { return data(); }
  const_iterator end() const noexcept { return data() + size(); }
  const_iterator cbegin() const noexcept { return data(); }
  const_iterator cend() const noexcept { return data() + size(); }
  reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
  reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
  const_reverse_iterator rbegin() const noexcept {
    return const_reverse_iterator(cend());
  }
  const_reverse_iterator rend() const noexcept {
    return const_reverse_iterator(cbegin());
  }
  const_reverse_iterator crbegin() const noexcept {
    return const_reverse_iterator(cend());
  }
  const_reverse_iterator crend() const noexcept {
    return const_reverse_iterator(cbegin());
  }

  // ------------------------------------------------------------------ element access
  value_type* data() noexcept { return is_extern() ? u_.heap() : u_.buffer(); }
  value_type const* data() const noexcept { return is_extern() ? u_.heap() : u_.buffer(); }
  reference front() noexcept {
    assert(!empty());
    return *begin();
  }
  const_reference front() const noexcept {
    assert(!empty());
    return *cbegin();
  }
  reference back() noexcept {
    assert(!empty());
    return *(end() - 1);
  }
  const_reference back() const noexcept {
    assert(!empty());
    return *(cend() - 1);
  }
  reference operator[](std::size_t i) noexcept {
    assert(i < size());
    return *(begin() + i);
  }
  const_reference operator[](std::size_t i) const noexcept {
    assert(i < size());
    return *(cbegin() + i);
  }
  reference at(std::size_t i) {
    if (i >= size()) {
      reject("folly_vec at: indice fora do intervalo");
    }
    return (*this)[i];
  }
  const_reference at(std::size_t i) const {
    if (i >= size()) {
      reject("folly_vec at: indice fora do intervalo");
    }
    return (*this)[i];
  }

  // ------------------------------------------------------------------ modifiers
  template <class... Args>
  reference emplace_back(Args&&... args) {
    if (!is_extern() && do_size() < MaxInline) {
      const auto idx = do_size();
      std::construct_at(u_.buffer() + idx, std::forward<Args>(args)...);
      increment_size(1);
      return *(u_.buffer() + idx);
    }
    const auto current_size = size();
    if (capacity() == current_size) {
      // Args podem referenciar elementos deste vetor: construir no novo antes de mover.
      make_size_relocating(
          current_size + 1,
          [&](value_type* p) { std::construct_at(p, std::forward<Args>(args)...); },
          current_size,
          1);
    } else {
      std::construct_at(u_.heap() + current_size, std::forward<Args>(args)...);
    }
    increment_size(1);
    return *(data() + current_size);
  }

  void push_back(const value_type& t) { emplace_back(t); }
  void push_back(value_type&& t) { emplace_back(std::move(t)); }

  void pop_back() { downsize(size() - 1); }

  void clear() { downsize(0); }

  template <class It>
    requires std::input_iterator<It>
  void assign(It first, It last) {
    clear();
    insert(end(), first, last);
  }

  void assign(std::initializer_list<value_type> il) {
    assign(il.begin(), il.end());
  }

  void assign(std::size_t n, const value_type& t) {
    if (includes_member(std::addressof(t))) {
      value_type copy(t);
      assign(n, copy);
      return;
    }
    clear();
    insert(end(), n, t);
  }

  void resize(std::size_t sz) {
    if (sz <= size()) {
      downsize(sz);
      return;
    }
    const auto extra = sz - size();
    make_size(sz);
    detail::sv_populate_mem_forward(
        begin() + size(), extra, [&](value_type* p) { std::construct_at(p); });
    increment_size(extra);
  }

  void resize(std::size_t sz, const value_type& v) {
    if (sz < size()) {
      erase(cbegin() + sz, cend());
      return;
    }
    const auto old_size = size();
    const auto extra = sz - old_size;
    if (sz > capacity() && includes_member(std::addressof(v))) {
      make_size_relocating(
          sz, [&](value_type* p) { std::construct_at(p, v); }, old_size, extra);
    } else {
      make_size(sz);
      detail::sv_populate_mem_forward(
          begin() + size(), extra, [&](value_type* p) { std::construct_at(p, v); });
    }
    increment_size(extra);
  }

  template <class... Args>
  iterator emplace(const_iterator p, Args&&... args) {
    if (p == cend()) {
      emplace_back(std::forward<Args>(args)...);
      return end() - 1;
    }
    value_type tmp(std::forward<Args>(args)...);
    return insert(const_cast<iterator>(p), std::move(tmp));
  }

  iterator insert(iterator p, value_type&& t) {
    return insert_slot(p, [&t](value_type* slot) {
      std::construct_at(slot, std::move(t));
    });
  }

  iterator insert(iterator p, const value_type& t) {
    return insert_slot(p, [&t](value_type* slot) { std::construct_at(slot, t); });
  }

  iterator insert(iterator pos, std::size_t n, const value_type& val) {
    return insert_fill(pos, n, val);
  }

  template <class It>
    requires std::input_iterator<It>
  iterator insert(iterator pos, It first, It last) {
    if (first == last) {
      return pos;
    }
    using categ = typename std::iterator_traits<It>::iterator_category;
    if constexpr (std::is_base_of_v<std::bidirectional_iterator_tag, categ>) {
      const auto distance = static_cast<std::size_t>(std::distance(first, last));
      const auto offset = pos - begin();
      const auto current_size = size();
      assert(offset >= 0);
      make_size(current_size + distance);
      // Snapshot ANTES do shift (o sufixo é sobrescrito): ordem forward preservada.
      // Adaptação 8: insert de faixa usa temporário; sítios da casa hot não usam este overload.
      std::vector<value_type> snapshot(first, last);
      detail::sv_shift_right_and_fill(
          data() + offset,
          data() + current_size,
          distance,
          [&](std::size_t i, value_type* hole) {
            std::construct_at(hole, std::move(snapshot[i]));
          });
      increment_size(distance);
      return begin() + offset;
    } else {
      auto cur = pos;
      while (first != last) {
        cur = insert(cur, *first++);
        ++cur;
      }
      return cur;
    }
  }

  iterator insert(iterator pos, std::initializer_list<value_type> il) {
    return insert(pos, il.begin(), il.end());
  }

  iterator erase(const_iterator q) {
    auto* qq = const_cast<value_type*>(q);
    std::move(qq + 1, end(), qq);
    downsize(size() - 1);
    return qq;
  }

  iterator erase(const_iterator q1, const_iterator q2) {
    if (q1 == q2) {
      return const_cast<iterator>(q1);
    }
    auto* d = const_cast<value_type*>(q1);
    auto* s = const_cast<value_type*>(q2);
    std::move(s, end(), d);
    downsize(size() - static_cast<std::size_t>(std::distance(q1, q2)));
    return d;
  }

  void swap(small_vector& o) noexcept(
      std::is_nothrow_move_constructible_v<Value>&& std::is_nothrow_swappable_v<Value>) {
    using std::swap;
    if (is_extern() && o.is_extern()) {
      swap_size_policy(o);
      auto* tmp = u_.pdata_.heap_;
      u_.pdata_.heap_ = o.u_.pdata_.heap_;
      o.u_.pdata_.heap_ = tmp;
      if constexpr (k_has_inline_capacity) {
        // Campo packed: troca via cópia de bytes (std::swap não liga em packed).
        std::size_t cap_a, cap_b;
        std::memcpy(&cap_a, &u_.pdata_.capacity_, sizeof(cap_a));
        std::memcpy(&cap_b, &o.u_.pdata_.capacity_, sizeof(cap_b));
        std::memcpy(&u_.pdata_.capacity_, &cap_b, sizeof(cap_b));
        std::memcpy(&o.u_.pdata_.capacity_, &cap_a, sizeof(cap_a));
      }
      return;
    }
    if (!is_extern() && !o.is_extern()) {
      auto& old_small = size() < o.size() ? *this : o;
      auto& old_large = size() < o.size() ? o : *this;
      for (std::size_t i = 0; i < old_small.size(); ++i) {
        swap(old_small[i], old_large[i]);
      }
      std::size_t i = old_small.size();
      const std::size_t ci = i;
      {
        auto rollback = make_guard([&] {
          old_small.set_size(i);
          std::destroy(old_large.begin() + i, old_large.end());
          old_large.set_size(ci);
        });
        for (; i < old_large.size(); ++i) {
          std::construct_at(old_small.begin() + i, std::move(old_large[i]));
          std::destroy_at(old_large.data() + i);
        }
        rollback.dismiss();
      }
      old_small.set_size(i);
      old_large.set_size(ci);
      return;
    }
    auto& old_extern = o.is_extern() ? o : *this;
    auto& old_intern = o.is_extern() ? *this : o;
    const auto old_extern_capacity = old_extern.capacity();
    auto old_extern_heap = old_extern.u_.pdata_.heap_;
    auto* buff = old_extern.u_.buffer();
    std::size_t i = 0;
    {
      auto rollback = make_guard([&] {
        std::destroy_n(buff, i);
        std::destroy(old_intern.begin() + i, old_intern.end());
        old_intern.reset_size_policy();
        old_extern.u_.pdata_.heap_ = old_extern_heap;
        old_extern.u_.set_capacity(old_extern_capacity);
      });
      for (; i < old_intern.size(); ++i) {
        std::construct_at(&buff[i], std::move(old_intern[i]));
        std::destroy_at(old_intern.data() + i);
      }
      rollback.dismiss();
    }
    old_intern.u_.pdata_.heap_ = old_extern_heap;
    swap_size_policy(o);
    old_intern.u_.set_capacity(old_extern_capacity);
  }

 private:
  // ---------------------------------------------------------- helpers privados

  bool includes_member(const value_type* p) const {
    return data() != nullptr && p >= data() && p < data() + size();
  }

  void downsize(std::size_t sz) {
    assert(sz <= size());
    std::destroy(begin() + sz, end());
    set_size(sz);
  }

  void copy_whole_inline_storage_trivial(const small_vector& o) {
    // if constexpr: corpo só materializa quando o tipo é trivialmente copiabél
    // (instanciação explícita ROM-02 exige que membros não usados compilem).
    if constexpr (detail::sv_should_trivially_copy<Value>) {
      std::copy(o.u_.storage_, o.u_.storage_ + MaxInline, u_.storage_);
      set_size(o.size());
    }
  }

  void reset() {
    clear();
    free_heap();
    reset_size_policy();
  }

  void destroy() {
    std::destroy(begin(), end());
    free_heap();
  }

  // Transfere o backlog heap de o (branch extern do move-ctor/assign).
  void take_external_from(small_vector& o) {
    // Capacidade lida ANTES de mover/nular (variantes HeapPtr dependem do ponteiro).
    const std::size_t cap = o.u_.get_capacity();
    auto* heap = o.u_.pdata_.heap_;
    o.u_.pdata_.heap_ = nullptr;
    swap_size_policy(o);
    o.reset_size_policy();
    u_.pdata_.heap_ = heap;
    u_.set_capacity(cap);
  }

  template <class It>
  void construct_range(It first, It last) {
    using categ = typename std::iterator_traits<It>::iterator_category;
    if constexpr (std::is_same_v<categ, std::input_iterator_tag>) {
      auto rollback = make_guard([&] { destroy(); });
      while (first != last) {
        emplace_back(*first++);
      }
      rollback.dismiss();
      return;
    }
    const auto distance = static_cast<std::size_t>(std::distance(first, last));
    if (distance <= MaxInline) {
      increment_size(distance);
      detail::sv_populate_mem_forward(
          u_.buffer(), distance, [&](value_type* p) { std::construct_at(p, *first++); });
      return;
    }
    make_size(distance);
    increment_size(distance);
    {
      auto rollback = make_guard([&] { free_heap(); });
      detail::sv_populate_mem_forward(
          u_.heap(), distance, [&](value_type* p) { std::construct_at(p, *first++); });
      rollback.dismiss();
    }
  }

  template <typename InitFunc>
  void do_construct(std::size_t n, InitFunc&& func) {
    make_size</*ignore_existing_data*/ true>(n);
    assert(size() == 0);
    increment_size(n);
    {
      auto rollback = make_guard([&] { free_heap(); });
      detail::sv_populate_mem_forward(data(), n, func);
      rollback.dismiss();
    }
  }

  // Crescimento ~1.5x (upstream computeNewSize).
  std::size_t compute_new_size() const {
    std::size_t c = capacity();
    if (c > policy_max_size() / 3) {
      reject_overflow("folly_vec: capacidade excede o representavel");
    }
    c = c / 2 + 1;
    return std::min<std::size_t>(c, max_size());
  }

  template <bool IgnoreExistingData = false>
  void make_size(std::size_t new_size) {
    if (new_size <= capacity()) {
      return;
    }
    if (new_size > max_size()) {
      reject_overflow("folly_vec: tamanho excede o representavel");
    }
    auto emplace_func = [](value_type*) { symvec_assume_unreachable(); };
    make_size_internal<false, IgnoreExistingData>(new_size, emplace_func, 0, 0);
  }

  // Realoca com inserção de n slots construídos por emplace_func na posição pos.
  template <typename EmplaceFunc>
  void make_size_relocating(
      std::size_t new_size,
      EmplaceFunc&& emplace_func,
      std::size_t pos,
      std::size_t n) {
    assert(new_size > capacity());
    if (new_size > max_size()) {
      reject_overflow("folly_vec: tamanho excede o representavel");
    }
    make_size_internal<true, false>(
        new_size, std::forward<EmplaceFunc>(emplace_func), pos, n);
  }

  template <bool Insert, bool IgnoreExistingData, typename EmplaceFunc>
  void make_size_internal(
      std::size_t new_size,
      EmplaceFunc&& emplace_func,
      std::size_t pos,
      std::size_t n) {
    new_size = std::max(new_size, compute_new_size());
    std::size_t need_bytes = new_size;
    if (need_bytes > policy_max_size() / sizeof(value_type)) {
      reject_overflow("folly_vec: bytes excedem o representavel");
    }
    need_bytes *= sizeof(value_type);
    // Arredondamento de granularidade (adaptação 2) gera folga amortecida de crescimento.
    need_bytes = (need_bytes + k_heap_granularity - 1) / k_heap_granularity *
                 k_heap_granularity;
    const bool heapify_capacity = !k_has_inline_capacity;
    const std::size_t alloc_extra = heapify_capacity ? k_heapify_capacity_size : 0;
    std::size_t need_alloc = need_bytes;
    if (need_alloc > policy_max_size() - alloc_extra) {
      reject_overflow("folly_vec: bytes excedem o representavel");
    }
    need_alloc += alloc_extra;
    void* newh = ::operator new(need_alloc);
    value_type* newp = static_cast<value_type*>(
        heapify_capacity ? shift_pointer(newh, k_heapify_capacity_size) : newh);
    const std::size_t new_capacity = need_bytes / sizeof(value_type);
    {
      auto rollback = make_guard([&] { ::operator delete(newh, need_alloc); });
      if constexpr (Insert) {
        move_to_uninitialized_emplace(begin(), end(), newp, pos, emplace_func, n);
      } else if (!IgnoreExistingData) {
        if (data() != nullptr) {
          move_to_uninitialized(begin(), end(), newp);
        }
      }
      rollback.dismiss();
    }
    std::destroy(begin(), end());
    free_heap();
    u_.pdata_.heap_ = newp;
    set_extern(true);
    u_.set_capacity(new_capacity);
  }

  void move_to_uninitialized(value_type* first, value_type* last, value_type* out) {
    if constexpr (detail::sv_should_trivially_copy<Value>) {
      std::memmove(out, first, static_cast<std::size_t>(last - first) * sizeof(Value));
    } else {
      std::size_t idx = 0;
      {
        auto rollback = make_guard([&] { std::destroy_n(out, idx); });
        for (; first != last; ++first, ++idx) {
          std::construct_at(&out[idx], std::move(*first));
        }
        rollback.dismiss();
      }
    }
  }

  template <class EmplaceFunc>
  void move_to_uninitialized_emplace(
      value_type* first,
      value_type* last,
      value_type* out,
      std::size_t pos,
      EmplaceFunc&& emplace_func,
      std::size_t n) {
    // Constrói os novos primeiro, com [first,last) intactos (podem autodérivar deles).
    detail::sv_populate_mem_forward(out + pos, n, emplace_func);
    {
      auto rollback = make_guard([&] { std::destroy(out + pos, out + pos + n); });
      if (first != nullptr) {
        move_to_uninitialized(first, first + pos, out);
      }
      rollback.dismiss();
    }
    {
      auto rollback = make_guard([&] { std::destroy(out, out + pos + n); });
      if (first + pos < last) {
        move_to_uninitialized(first + pos, last, out + pos + n);
      }
      rollback.dismiss();
    }
  }

  // Insert genérico em posição != fim (garantia básica — adaptação 8).
  template <class SlotFunc>
  iterator insert_slot(iterator p, SlotFunc&& slot_func) {
    const auto offset = p - begin();
    const auto current_size = size();
    if (capacity() == current_size) {
      make_size_relocating(
          current_size + 1,
          [&](value_type* slot) { slot_func(slot); },
          offset,
          1);
      increment_size(1);
      return begin() + offset;
    }
    detail::sv_shift_right_and_fill(
        data() + offset,
        data() + current_size,
        1,
        [&](std::size_t /*i*/, value_type* slot) { slot_func(slot); });
    increment_size(1);
    return begin() + offset;
  }

  void free_heap() {
    if (!is_extern() || !u_.pdata_.heap_) {
      return;
    }
    const auto extra_bytes = u_.pdata_.allocation_extra_bytes();
    auto* vp = unshift_pointer(u_.pdata_.heap_, extra_bytes);
    const auto bytes = u_.get_capacity() * sizeof(value_type) + extra_bytes;
    ::operator delete(vp, bytes);
  }

 public:
  // Definido abaixo da classe (precisa do insert público completo).
  iterator insert_fill(iterator pos, std::size_t n, const value_type& val);
};

// ---------------------------------------------------------------------------------------
// Definições pós-classe.

template <class Value, std::size_t RequestedMaxInline>
typename small_vector<Value, RequestedMaxInline>::iterator
small_vector<Value, RequestedMaxInline>::insert_fill(
    iterator pos, std::size_t n, const value_type& val) {
  // Stabilização: val pode apontar para dentro deste vetor.
  value_type stabilized(val);
  const auto offset = pos - begin();
  if (n == 0) {
    return begin() + offset;
  }
  const auto current_size = size();
  make_size(current_size + n);
  detail::sv_shift_right_and_fill(
      data() + offset,
      data() + current_size,
      n,
      [&](std::size_t /*i*/, value_type* hole) {
        std::construct_at(hole, stabilized);
      });
  increment_size(n);
  return begin() + offset;
}

/// Swap livre compatível std::vector.
template <class T, std::size_t N>
void swap(small_vector<T, N>& a, small_vector<T, N>& b) noexcept(noexcept(a.swap(b))) {
  a.swap(b);
}

}  // namespace internal
}  // namespace symmath