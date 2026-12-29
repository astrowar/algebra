// flat_hash_map.cpp — definições do template (movidas do header).
// Instanciação explícita: o único uso é `flat_hash_map<AtomId>` (AtomInterner);
// qualquer novo tipo de valor exige uma entrada aqui.
#include "internal/flat_hash_map.hpp"
#include "internal/atom_intern.hpp"  // AtomId (única instanciação)

namespace symmath {

/**
 * @details Busca o valor associado à chave sem inseri-lo.
 * @param key Chave buscada.
 * @return Valor associado, ou std::nullopt se a chave nunca foi inserida.
 */
template <class Value>
std::optional<Value> flat_hash_map<Value>::find(std::string_view key) const {
  if (slots_.empty()) return std::nullopt;
  const std::size_t slot = probe(key);
  if (!slots_[slot].occupied) return std::nullopt;
  return slots_[slot].value;
}

/**
 * @details Insere o par somente quando a chave está ausente.
 * @param key Chave a inserir.
 * @param value Valor a associar.
 * @return Verdadeiro quando inserido; falso quando a chave já existe, preservando a entrada existente.
 */
template <class Value>
bool flat_hash_map<Value>::insert(std::string_view key, const Value& value) {
  if (size_ + 1 > capacity() * 7 / 10) grow();
  const std::size_t slot = probe(key);
  if (slots_[slot].occupied) return false;
  slots_[slot].key.assign(key);
  slots_[slot].value = value;
  slots_[slot].occupied = true;
  ++size_;
  return true;
}

/**
 * @details Conta os pares inseridos na tabela.
 * @return Número de entradas ocupadas.
 */
template <class Value>
std::size_t flat_hash_map<Value>::size() const { return size_; }

/**
 * @details Testa se a tabela está vazia.
 * @return Verdadeiro quando não há entradas.
 */
template <class Value>
bool flat_hash_map<Value>::empty() const { return size_ == 0; }

/**
 * @details Conta os slots alocados da tabela.
 * @return Número de slots (potência de dois).
 */
template <class Value>
std::size_t flat_hash_map<Value>::capacity() const { return slots_.size(); }

/**
 * @details Calcula o hash FNV-1a de 64 bits da chave.
 * @param key Chave a hashear.
 * @return Hash determinístico da chave.
 */
template <class Value>
std::uint64_t flat_hash_map<Value>::hash(std::string_view key) {
  std::uint64_t h = 14695981039346656037ULL;  // offset basis FNV-1a 64
  for (const unsigned char byte : key) {
    h ^= byte;
    h *= 1099511628211ULL;  // prime FNV-1a 64
  }
  return h;
}

/**
 * @details Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem.
 * @param key Chave buscada.
 * @return Índice do slot com a chave, ou do primeiro slot vazio.
 */
template <class Value>
std::size_t flat_hash_map<Value>::probe(std::string_view key) const {
  std::size_t slot = static_cast<std::size_t>(hash(key)) & (capacity() - 1);
  while (slots_[slot].occupied && slots_[slot].key != key) slot = (slot + 1) & (capacity() - 1);
  return slot;
}

/**
 * @details Dobra a capacidade da tabela e reinsere todas as entradas ocupadas.
 */
template <class Value>
void flat_hash_map<Value>::grow() {
  std::vector<Slot> next(slots_.empty() ? kInitialCapacity : slots_.size() * 2);
  const std::vector<Slot> old = std::move(slots_);
  slots_ = std::move(next);
  for (const Slot& slot : old) {
    if (!slot.occupied) continue;
    std::size_t target = static_cast<std::size_t>(hash(slot.key)) & (capacity() - 1);
    while (slots_[target].occupied) target = (target + 1) & (capacity() - 1);
    slots_[target] = slot;
  }
}

template class flat_hash_map<AtomId>;

}  // namespace symmath
