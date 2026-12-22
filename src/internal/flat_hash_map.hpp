// flat_hash_map.hpp — tabela hash de endereçamento aberto (probing linear), unidade
// interna COMPARTILHADA. Substitui o std::unordered_map do AtomInterner (última
// ocorrência de hash com nós na lib): vetor plano de slots, sem tombstones.
//
// CONTRATO (append-only por desenho):
//   * SEM erase e SEM iteração: a tabela serve para tabelas de interning/registro que
//     só crescem (ids monotônicos, sem eviction — política do AtomInterner). Inserir
//     chave repetida é no-op que devolve false (a entrada existente é preservada).
//   * Chave é sempre std::string; lookup aceita std::string_view SEM alocar cópia.
//   * Capacidade é potência de dois (máscara em vez de módulo); crescimento dobra
//     quando a carga passa de 7/10. Rehash move os slots — referências a chaves
//     guardadas FORA da tabela (ex.: deque do AtomInterner) não são afetadas.
//   * Hash: FNV-1a 64 bits sobre os bytes da chave (unsigned char) — determinístico
//     e sem dependência de hash de std::string (que varia por implementação).
//   * Single-thread por contrato do engine (902a475): sem sincronização.
//
// NÃO é API pública: vive em src/internal, como canon_flat_map.hpp.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace symmath {

template <class Value>
class flat_hash_map {
 public:
  using key_type = std::string;
  using value_type = Value;

  flat_hash_map() = default;

  // Lookup sem inserir: nullopt quando a chave nunca foi inserida.
  std::optional<Value> find(std::string_view key) const {
    if (slots_.empty()) return std::nullopt;
    const std::size_t slot = probe(key);
    if (!slots_[slot].occupied) return std::nullopt;
    return slots_[slot].value;
  }

  // Insere (key, value) se ausente. Devolve false quando a chave já existe (entrada
  // existente preservada — sem overwrite silencioso).
  bool insert(std::string_view key, const Value& value) {
    if (size_ + 1 > capacity() * 7 / 10) grow();
    const std::size_t slot = probe(key);
    if (slots_[slot].occupied) return false;
    slots_[slot].key.assign(key);
    slots_[slot].value = value;
    slots_[slot].occupied = true;
    ++size_;
    return true;
  }

  std::size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }

 private:
  struct Slot {
    std::string key;
    Value value{};
    bool occupied = false;
  };

  static constexpr std::size_t kInitialCapacity = 8;

  std::size_t capacity() const { return slots_.size(); }

  static std::uint64_t hash(std::string_view key) {
    std::uint64_t h = 14695981039346656037ULL;  // offset basis FNV-1a 64
    for (const unsigned char byte : key) {
      h ^= byte;
      h *= 1099511628211ULL;  // prime FNV-1a 64
    }
    return h;
  }

  // Primeiro slot com a chave OU o primeiro slot vazio (termina sempre: carga < 1).
  std::size_t probe(std::string_view key) const {
    std::size_t slot = static_cast<std::size_t>(hash(key)) & (capacity() - 1);
    while (slots_[slot].occupied && slots_[slot].key != key) slot = (slot + 1) & (capacity() - 1);
    return slot;
  }

  void grow() {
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

  std::vector<Slot> slots_;
  std::size_t size_ = 0;
};

}  // namespace symmath
