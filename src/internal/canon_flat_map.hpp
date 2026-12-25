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

  /**
   * @details Constrói um mapa ordenado vazio.
   */
  flat_ordered_map() = default;
  /**
   * @details Constrói um mapa ordenado a partir de uma lista de pares, inserindo cada um na ordem indicada.
   * @note Chaves duplicadas na lista são recusadas pela inserção, como em insert.
   */
  flat_ordered_map(std::initializer_list<value_type> items) { insert_many(items.begin(), items.end()); }
  /**
   * @details Constrói uma cópia de outro mapa ordenado.
   */
  flat_ordered_map(const flat_ordered_map& other) = default;
  /**
   * @details Constrói um mapa ordenado transferindo o conteúdo de outro.
   */
  flat_ordered_map(flat_ordered_map&& other) noexcept = default;
  /**
   * @details Atribui o conteúdo de outro mapa ordenado a este.
   */
  flat_ordered_map& operator=(const flat_ordered_map& other) = default;
  /**
   * @details Atribui o conteúdo de outro mapa ordenado a este por transferência.
   */
  flat_ordered_map& operator=(flat_ordered_map&& other) noexcept = default;
  /**
   * @details Destroi o mapa ordenado.
   */
  ~flat_ordered_map() = default;

  /**
   * @details Testa se o mapa ordenado está vazio.
   * @return Verdadeiro quando não há elementos.
   */
  bool empty() const noexcept { return items_.empty(); }
  /**
   * @details Testa se o mapa ordenado está vazio.
   * @return Verdadeiro quando não há elementos.
   */
  bool size_is_zero() const noexcept { return items_.empty(); }
  /**
   * @details Conta os elementos do mapa ordenado.
   * @return Número de elementos armazenados.
   */
  size_type size() const noexcept { return items_.size(); }
  /**
   * @details Remove todos os elementos do mapa ordenado.
   */
  void clear() noexcept { items_.clear(); }
  /**
   * @details Reserva capacidade para pelo menos o número indicado de elementos.
   * @param count Capacidade desejada.
   */
  void reserve(size_type count) { items_.reserve(count); }

  /**
   * @details Devolve um iterador mutável para o primeiro elemento.
   * @return Iterador para o primeiro elemento, ou end() se vazio.
   */
  iterator begin() noexcept { return items_.data(); }
  /**
   * @details Devolve um iterador mutável um passo além do último elemento.
   * @return Iterador de fim (past-the-end).
   */
  iterator end() noexcept { return items_.data() + items_.size(); }
  /**
   * @details Devolve um iterador constante para o primeiro elemento.
   * @return Iterador constante para o primeiro elemento, ou end() se vazio.
   */
  const_iterator begin() const noexcept { return items_.data(); }
  /**
   * @details Devolve um iterador constante um passo além do último elemento.
   * @return Iterador constante de fim (past-the-end).
   */
  const_iterator end() const noexcept { return items_.data() + items_.size(); }
  /**
   * @details Devolve um iterador constante para o primeiro elemento.
   * @return Iterador constante para o primeiro elemento.
   */
  const_iterator cbegin() const noexcept { return begin(); }
  /**
   * @details Devolve um iterador constante um passo além do último elemento.
   * @return Iterador constante de fim (past-the-end).
   */
  const_iterator cend() const noexcept { return end(); }
  /**
   * @details Devolve um iterador reverso mutável para o elemento final.
   * @return Iterador reverso apontando para o último elemento, ou rend() se vazio.
   */
  std::reverse_iterator<iterator> rbegin() noexcept { return std::reverse_iterator<iterator>(end()); }
  /**
   * @details Devolve um iterador reverso mutável um passo além do primeiro elemento.
   * @return Iterador reverso de fim (past-the-end).
   */
  std::reverse_iterator<iterator> rend() noexcept { return std::reverse_iterator<iterator>(begin()); }
  /**
   * @details Devolve um iterador reverso constante para o elemento final.
   * @return Iterador reverso constante apontando para o último elemento, ou rend() se vazio.
   */
  std::reverse_iterator<const_iterator> rbegin() const noexcept {
    return std::reverse_iterator<const_iterator>(end());
  }
  /**
   * @details Devolve um iterador reverso constante um passo além do primeiro elemento.
   * @return Iterador reverso constante de fim (past-the-end).
   */
  std::reverse_iterator<const_iterator> rend() const noexcept {
    return std::reverse_iterator<const_iterator>(begin());
  }

  /**
   * @details Busca um elemento pela chave, em iteração mutável.
   * @param key Chave buscada.
   * @return Iterador para o elemento encontrado, ou end() se ausente.
   */
  iterator find(const Key& key) noexcept {
    return const_cast<iterator>(static_cast<const flat_ordered_map*>(this)->find(key));
  }
  /**
   * @details Busca um elemento pela chave, em iteração constante.
   * @param key Chave buscada.
   * @return Iterador constante para o elemento encontrado, ou end() se ausente.
   */
  const_iterator find(const Key& key) const noexcept {
    const size_type position = lower_bound_position(key);
    if (is_at_(position, key)) return begin() + position;
    return end();
  }
  size_type count(const Key& key) const noexcept { return find(key) == end() ? 0 : 1; }
  /**
   * @details Conta as ocorrências da chave.
   * @return 1 quando a chave está presente, 0 quando ausente.
   */
  bool contains(const Key& key) const noexcept { return find(key) != end(); }

  /**
   * @details Determina a posição em que uma chave residiria na ordem ordenada.
   * @param key Chave buscada.
   * @return Índice do primeiro elemento não menor que `key` (ou o tamanho, se nenhuma).
   */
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

  /**
   * @details Devolve o primeiro elemento cuja chave não é menor que a indicada.
   * @param key Chave de referência.
   * @return Iterador para o primeiro elemento não menor que `key`, ou end() se nenhum.
   */
  iterator lower_bound(const Key& key) noexcept { return begin() + lower_bound_position(key); }
  /**
   * @details Devolve o primeiro elemento cuja chave não é menor que a indicada, em iteração constante.
   * @param key Chave de referência.
   * @return Iterador constante para o primeiro elemento não menor que `key`, ou end() se nenhum.
   */
  const_iterator lower_bound(const Key& key) const noexcept {
    return const_cast<flat_ordered_map*>(this)->begin() + lower_bound_position(key);
  }
  /**
   * @details Devolve o primeiro elemento cuja chave é maior que a indicada.
   * @param key Chave de referência.
   * @return Iterador para o primeiro elemento com chave maior que `key`, ou end() se nenhum.
   */
  iterator upper_bound(const Key& key) noexcept {
    size_type position = lower_bound_position(key);
    while (position < items_.size() && !key_less_(key, items_[position].first)) ++position;
    return begin() + position;
  }

  /**
   * @details Insere um par somente quando a chave está ausente.
   * @param item Par (chave, valor) a inserir.
   * @return Iterador para o elemento e verdadeiro quando inserido; iterador para o existente e falso quando a chave já existe.
   */
  std::pair<iterator, bool> insert(const value_type& item) { return insert_impl(item); }
  /**
   * @details Insere um par por transferência somente quando a chave está ausente.
   * @param item Par (chave, valor) a inserir.
   * @return Iterador para o elemento e verdadeiro quando inserido; iterador para o existente e falso quando a chave já existe.
   */
  std::pair<iterator, bool> insert(value_type&& item) { return insert_impl(std::move(item)); }

  /**
   * @details Constrói um elemento no mapa a partir de argumentos repassados.
   * @return Iterador para o elemento construído e verdadeiro quando inserido; iterador para o existente e falso quando a chave já existe.
   */
  template<class... Args>
  std::pair<iterator, bool> emplace(Args&&... args) {
    return insert_impl(value_type(std::forward<Args>(args)...));
  }

  /**
   * @details Insere todos os elementos no intervalo indicado.
   * @param first Início do intervalo de elementos.
   * @param last Fim do intervalo de elementos.
   */
  template<class InputIt>
  void insert_many(InputIt first, InputIt last) {
    for (; first != last; ++first) insert(*first);
  }

  /**
   * @details Acessa o valor associado à chave, criando-o padrão quando ausente.
   * @param key Chave buscada.
   * @return Referência ao valor associado a `key`.
   */
  Value& operator[](const Key& key) {
    const size_type position = lower_bound_position(key);
    if (is_at_(position, key)) return items_[position].second;
    items_.insert(items_.begin() + static_cast<difference_type>(position), value_type(key, Value()));
    return items_[position].second;
  }
  /**
   * @details Acessa o valor associado à chave, criando-o padrão quando ausente.
   * @param key Chave buscada por transferência.
   * @return Referência ao valor associado a `key`.
   */
  Value& operator[](Key&& key) { return operator[](key); }

  /**
   * @details Acessa o valor associado à chave sem inseri-lo.
   * @param key Chave buscada.
   * @return Referência ao valor associado a `key`.
   * @note Ausência é violação de invariante interna e é recusada pelo canal de falha, nunca um valor padrão.
   */
  Value& at(const Key& key) {
    iterator found = find(key);
    if (found == end()) reject("internal canonical polynomial key absent");
    return found->second;
  }
  /**
   * @details Acessa o valor associado à chave sem inseri-lo, em iteração constante.
   * @param key Chave buscada.
   * @return Referência constante ao valor associado a `key`.
   * @note Ausência é violação de invariante interna e é recusada pelo canal de falha, nunca um valor padrão.
   */
  const Value& at(const Key& key) const {
    const_iterator found = find(key);
    if (found == end()) reject("internal canonical polynomial key absent");
    return found->second;
  }

  /**
   * @details Remove o elemento associado à chave, quando presente.
   * @param key Chave a remover.
   * @return Número de elementos removidos (0 ou 1).
   */
  size_type erase(const Key& key) {
    const_iterator found = find(key);
    if (found == end()) return 0;
    const size_type position = static_cast<size_type>(found - begin());
    items_.erase(items_.begin() + static_cast<difference_type>(position));
    return 1;
  }
  /**
   * @details Remove o elemento na posição indicada.
   * @param position Posição do elemento a remover.
   * @return Iterador para o elemento seguinte à posição removida, ou end() se a posição já for end().
   */
  iterator erase(const_iterator position) {
    if (position == end()) return end();
    const size_type index = static_cast<size_type>(position - begin());
    const iterator result = begin() + index;
    items_.erase(items_.begin() + static_cast<difference_type>(index));
    return result;
  }

  /**
   * @details Troca os conteúdos de dois mapas ordenados.
   * @param other Mapa cujo conteúdo será trocado.
   */
  void swap(flat_ordered_map& other) noexcept { items_.swap(other.items_); }

  /**
   * @details Testa a igualdade de dois mapas ordenados por seus conteúdos.
   * @return Verdadeiro quando os dois mapas têm os mesmos pares na mesma ordem.
   */
  friend bool operator==(const flat_ordered_map& left, const flat_ordered_map& right) {
    return left.items_ == right.items_;
  }
  /**
   * @details Testa a desigualdade de dois mapas ordenados.
   * @return Verdadeiro quando os mapas diferem em algum par.
   */
  friend bool operator!=(const flat_ordered_map& left, const flat_ordered_map& right) {
    return !(left == right);
  }
  /**
   * @details Compara dois mapas ordenados lexicograficamente pela sequência de chaves.
   * @return Verdadeiro quando a sequência de chaves de `left` precede a de `right` lexicograficamente.
   */
  friend bool operator<(const flat_ordered_map& left, const flat_ordered_map& right) {
    const std::size_t n = left.items_.size() < right.items_.size() ? left.items_.size()
                                                                  : right.items_.size();
    for (std::size_t i = 0; i < n; ++i) {
      if (left.comparator_(left.items_[i].first, right.items_[i].first)) return true;
      if (right.comparator_(right.items_[i].first, left.items_[i].first)) return false;
    }
    return left.items_.size() < right.items_.size();
  }

  /**
   * @details Devolve o armazenamento interno dos pares do mapa.
   * @return Referência ao vetor interno de pares, em ordem ordenada.
   */
  std::vector<value_type>& raw() noexcept { return items_; }
  /**
   * @details Devolve o armazenamento interno dos pares do mapa, em leitura.
   * @return Referência constante ao vetor interno de pares, em ordem ordenada.
   */
  const std::vector<value_type>& raw() const noexcept { return items_; }

 private:
  /**
   * @details Insere um elemento na posição ordenada correspondente, somente quando a chave está ausente.
   * @param item Elemento a inserir por transferência.
   * @return Iterador para o elemento e verdadeiro quando inserido; iterador para o existente e falso quando a chave já existe.
   */
  template<class P>
  std::pair<iterator, bool> insert_impl(P&& item) {
    const size_type position = lower_bound_position(item.first);
    if (is_at_(position, item.first))
      return {begin() + static_cast<difference_type>(position), false};
    items_.insert(items_.begin() + static_cast<difference_type>(position), std::forward<P>(item));
    return {begin() + static_cast<difference_type>(position), true};
  }

  /**
   * @details Testa se a posição indicada contém um elemento com a chave indicada.
   * @param position Posição a testar.
   * @return Verdadeiro quando a posição é válida e sua chave é equivalente a `key` (nem menor nem maior).
   */
  bool is_at_(size_type position, const Key& key) const noexcept {
    return position < items_.size() && !key_less_(items_[position].first, key) && !key_less_(key, items_[position].first);
  }

  /**
   * @details Aplica o comparador do mapa a duas chaves.
   * @return Verdadeiro quando `left` precede `right` segundo o comparador do mapa.
   */
  bool key_less_(const Key& left, const Key& right) const noexcept { return comparator_(left, right); }

  std::vector<value_type> items_;
  Compare comparator_;   // functor sem estado nos sítios atuais: custo zero além de sizeof vazio
};

}  // namespace symmath
