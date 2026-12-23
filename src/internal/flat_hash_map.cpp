// flat_hash_map.cpp — definições do template (movidas do header).
// Instanciação explícita: o único uso é `flat_hash_map<AtomId>` (AtomInterner);
// qualquer novo tipo de valor exige uma entrada aqui.
#include "internal/flat_hash_map.hpp"
#include "internal/atom_intern.hpp"  // AtomId (única instanciação)

namespace symmath {

template <class Value>
std::optional<Value> flat_hash_map<Value>::find(std::string_view key) const {
  if (slots_.empty()) return std::nullopt;
  const std::size_t slot = probe(key);
  if (!slots_[slot].occupied) return std::nullopt;
  return slots_[slot].value;
}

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

template <class Value>
std::size_t flat_hash_map<Value>::size() const { return size_; }

template <class Value>
bool flat_hash_map<Value>::empty() const { return size_ == 0; }

template <class Value>
std::size_t flat_hash_map<Value>::capacity() const { return slots_.size(); }

template <class Value>
std::uint64_t flat_hash_map<Value>::hash(std::string_view key) {
  std::uint64_t h = 14695981039346656037ULL;  // offset basis FNV-1a 64
  for (const unsigned char byte : key) {
    h ^= byte;
    h *= 1099511628211ULL;  // prime FNV-1a 64
  }
  return h;
}

// Primeiro slot com a chave OU o primeiro slot vazio (termina sempre: carga < 1).
template <class Value>
std::size_t flat_hash_map<Value>::probe(std::string_view key) const {
  std::size_t slot = static_cast<std::size_t>(hash(key)) & (capacity() - 1);
  while (slots_[slot].occupied && slots_[slot].key != key) slot = (slot + 1) & (capacity() - 1);
  return slot;
}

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
