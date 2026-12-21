// canon_flat_map.hpp — ordered flat storage for the private canonical-polynomial layer.
//
// PRIVATE INTERNAL HEADER (src/internal): not part of the public API and never included by a
// consumer outside src/. It replaces the red-black tree instantiation that std::map produced for
// CanonPoly / CanonAtoms with sorted contiguous storage and linear lookup, measured to remove
// _Rb_tree machinery from linked executables (see docs/size_ledger.md, "ROM EXPERIMENTAL").
//
// Contract:
//   * elements are kept SORTED by std::less<Key>; iteration order is therefore identical to the
//     std::map it replaces (canonical lexical order preserved);
//   * duplicate keys are refused: insert/emplace/operator[] keep at most one element per key;
//   * zero-coefficient values are NOT pruned automatically (the caller decides, as before);
//   * iterators invalidate on any structural change (insert/erase), because storage may move.
//     Pointers or references taken from the container must not survive a mutation of THAT
//     container. This is the one guarantee weaker than std::map (whose node addresses stay
//     valid across insertion elsewhere); every current call site was reviewed for it.
//   * empty-key insertion cost is O(n) comparisons plus O(n) moves; polynomial sizes here are
//     bounded by CanonBudget, so quadratic accumulation is the accepted trade.
#pragma once

#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

#include "symmath/core/trap.hpp"

namespace symmath {

// Sorted flat associative container over std::vector, interface-compatible with the subset of
// std::map used across src/. Arbitragem do dono (dez/2026): "substitua o map por um vector de
// pair e uma api de busca e insercao" — TODOS os std::map da biblioteca migram para cá (a camada
// canônica já vivia aqui desde [ROM-09]); std::map fica vedado em src/ como forma de dados.
// Comparador: padrão = operador< da chave (ordem idêntica à do std::map que substitui); sítios
// com ordem própria passam um functor sem estado (AtomKeyLess/FactorKeyOrder...). A iteração
// preserva a MESMA ordem determinística da árvore rubro-negra equivalente (goldens byte-a-byte).
struct flat_key_less {
  template <class K>
  bool operator()(const K& left, const K& right) const { return left < right; }
};

template <class Key, class Value, class Compare = flat_key_less>
class flat_ordered_map {
 public:
  using key_type = Key;
  using mapped_type = Value;
  using value_type = std::pair<Key, Value>;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = value_type&;

  using iterator = value_type*;
  using const_iterator = const value_type*;
  using const_reference = const value_type&;

  flat_ordered_map() = default;
  flat_ordered_map(std::initializer_list<value_type> items) { insert_many(items.begin(), items.end()); }
  flat_ordered_map(const flat_ordered_map& other) = default;
  flat_ordered_map(flat_ordered_map&& other) noexcept = default;
  flat_ordered_map& operator=(const flat_ordered_map& other) = default;
  flat_ordered_map& operator=(flat_ordered_map&& other) noexcept = default;
  ~flat_ordered_map() = default;

  bool empty() const noexcept { return items_.empty(); }
  bool size_is_zero() const noexcept { return items_.empty(); }
  size_type size() const noexcept { return items_.size(); }
  void clear() noexcept { items_.clear(); }
  void reserve(size_type count) { items_.reserve(count); }

  iterator begin() noexcept { return items_.data(); }
  iterator end() noexcept { return items_.data() + items_.size(); }
  const_iterator begin() const noexcept { return items_.data(); }
  const_iterator end() const noexcept { return items_.data() + items_.size(); }
  const_iterator cbegin() const noexcept { return begin(); }
  const_iterator cend() const noexcept { return end(); }
  std::reverse_iterator<iterator> rbegin() noexcept { return std::reverse_iterator<iterator>(end()); }
  std::reverse_iterator<iterator> rend() noexcept { return std::reverse_iterator<iterator>(begin()); }
  std::reverse_iterator<const_iterator> rbegin() const noexcept {
    return std::reverse_iterator<const_iterator>(end());
  }
  std::reverse_iterator<const_iterator> rend() const noexcept {
    return std::reverse_iterator<const_iterator>(begin());
  }

  iterator find(const Key& key) noexcept {
    return const_cast<iterator>(static_cast<const flat_ordered_map*>(this)->find(key));
  }
  const_iterator find(const Key& key) const noexcept {
    const size_type position = lower_bound_position(key);
    if (is_at_(position, key)) return begin() + position;
    return end();
  }
  size_type count(const Key& key) const noexcept { return find(key) == end() ? 0 : 1; }
  bool contains(const Key& key) const noexcept { return find(key) != end(); }

  // Position where `key` would live in sorted order (first element not less than `key`).
  size_type lower_bound_position(const Key& key) const noexcept {
    size_type low = 0;
    size_type high = items_.size();
    while (low < high) {
      const size_type mid = low + (high - low) / 2;
      if (key_less_(items_[mid].first, key))
        low = mid + 1;
      else
        high = mid;
    }
    return low;
  }

  iterator lower_bound(const Key& key) noexcept { return begin() + lower_bound_position(key); }
  /* [PORT-Msvc / BUG REAL] A versão const delegava para lower_bound(key) através de um cast para
   * const*, e a sobrecarga escolhida ERA ESTA MESMA — recursão infinita em todos os caminhos de
   * controle (medido: warning C4717 do MSVC; o GCC não diagnostica isso). Ninguém chamava o caminho
   * const hoje, então era latente — não é aviso cosmético, é estouro de pilha à espera de um caller.
   * Agora calcula direto pelo mesmo lower_bound_position usado pelas outras operações. */
  const_iterator lower_bound(const Key& key) const noexcept {
    return const_cast<flat_ordered_map*>(this)->begin() + lower_bound_position(key);
  }
  iterator upper_bound(const Key& key) noexcept {
    size_type position = lower_bound_position(key);
    while (position < items_.size() && !key_less_(key, items_[position].first)) ++position;
    return begin() + position;
  }

  // Inserts only when the key is absent; returns false when the key already exists.
  std::pair<iterator, bool> insert(const value_type& item) { return insert_impl(item); }
  std::pair<iterator, bool> insert(value_type&& item) { return insert_impl(std::move(item)); }

  template<class... Args>
  std::pair<iterator, bool> emplace(Args&&... args) {
    return insert_impl(value_type(std::forward<Args>(args)...));
  }

  template<class InputIt>
  void insert_many(InputIt first, InputIt last) {
    for (; first != last; ++first) insert(*first);
  }

  // std::map-like subscript: creates a default-constructed value for an absent key.
  Value& operator[](const Key& key) {
    const size_type position = lower_bound_position(key);
    if (is_at_(position, key)) return items_[position].second;
    items_.insert(items_.begin() + static_cast<difference_type>(position), value_type(key, Value()));
    return items_[position].second;
  }
  Value& operator[](Key&& key) { return operator[](key); }

  // Access without insertion. Absence is an internal invariant violation, not a value: the
  // repository policy answers it through the single named refusal channel (reject/trap),
  // never with a default-constructed coefficient.
  Value& at(const Key& key) {
    iterator found = find(key);
    if (found == end()) reject("internal canonical polynomial key absent");
    return found->second;
  }
  const Value& at(const Key& key) const {
    const_iterator found = find(key);
    if (found == end()) reject("internal canonical polynomial key absent");
    return found->second;
  }

  // Erases the key when present; returns the number of erased elements (0 or 1), like std::map.
  size_type erase(const Key& key) {
    const_iterator found = find(key);
    if (found == end()) return 0;
    const size_type position = static_cast<size_type>(found - begin());
    items_.erase(items_.begin() + static_cast<difference_type>(position));
    return 1;
  }
  iterator erase(const_iterator position) {
    if (position == end()) return end();
    const size_type index = static_cast<size_type>(position - begin());
    const iterator result = begin() + index;
    items_.erase(items_.begin() + static_cast<difference_type>(index));
    return result;
  }

  void swap(flat_ordered_map& other) noexcept { items_.swap(other.items_); }

  friend bool operator==(const flat_ordered_map& left, const flat_ordered_map& right) {
    return left.items_ == right.items_;
  }
  friend bool operator!=(const flat_ordered_map& left, const flat_ordered_map& right) {
    return !(left == right);
  }
  /* [PORT-Msvc] Comparacao por CHAVE, nao por par completo. Motivo medido: as chaves sao UNICAS
   * (invariante do contêiner), então comparar entradas é comparar chaves; ja comparar o PAR exige
   * operador< sobre Value — e sob MSVC a instancia Explicita no fim de poly_canon.cpp materializa
   * este amigo para Value = Expression, que nao tem ordem: error C2678 em std::lexicographical_compare
   * sobre pair<string, Expression>. GCC aceitava porque nao materializa amigos em instancia explicita;
   * uma difference entre toolsets que a biblioteca inteira herdava. Comparar so chaves remove a
   * dependencia sem mudar a semântica (ordem lexica das chaves e o contrato documentado). */
  friend bool operator<(const flat_ordered_map& left, const flat_ordered_map& right) {
    const std::size_t n = left.items_.size() < right.items_.size() ? left.items_.size()
                                                                  : right.items_.size();
    for (std::size_t i = 0; i < n; ++i) {
      if (left.comparator_(left.items_[i].first, right.items_[i].first)) return true;
      if (right.comparator_(right.items_[i].first, left.items_[i].first)) return false;
    }
    return left.items_.size() < right.items_.size();
  }

  // Direct access used by internal code paths that already know the container is non-empty.
  std::vector<value_type>& raw() noexcept { return items_; }
  const std::vector<value_type>& raw() const noexcept { return items_; }

 private:
  template<class P>
  std::pair<iterator, bool> insert_impl(P&& item) {
    const size_type position = lower_bound_position(item.first);
    if (is_at_(position, item.first))
      return {begin() + static_cast<difference_type>(position), false};
    items_.insert(items_.begin() + static_cast<difference_type>(position), std::forward<P>(item));
    return {begin() + static_cast<difference_type>(position), true};
  }

  // True when `position` holds an element whose key compares equal to `key`.
  // Equality means mutual non-less-ness: the one-sided test alone would also accept a strictly
  // larger key, which is exactly the absent-key case that must stay absent.
  bool is_at_(size_type position, const Key& key) const noexcept {
    return position < items_.size() && !key_less_(items_[position].first, key) && !key_less_(key, items_[position].first);
  }

  bool key_less_(const Key& left, const Key& right) const noexcept { return comparator_(left, right); }

  std::vector<value_type> items_;
  Compare comparator_;   // functor sem estado nos sítios atuais: custo zero além de sizeof vazio
};

}  // namespace symmath
