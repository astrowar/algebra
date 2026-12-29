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

  /**
   * @details Constrói uma tabela hash vazia.
   */
  flat_hash_map() = default;

  /**
   * @details Busca o valor associado à chave sem inseri-lo.
   * @param key Chave buscada.
   * @return Valor associado, ou std::nullopt se a chave nunca foi inserida.
   */
  std::optional<Value> find(std::string_view key) const;

  /**
   * @details Insere o par somente quando a chave está ausente.
   * @param key Chave a inserir.
   * @param value Valor a associar.
   * @return Verdadeiro quando inserido; falso quando a chave já existe, preservando a entrada existente.
   */
  bool insert(std::string_view key, const Value& value);

  /**
   * @details Conta os pares inseridos na tabela.
   * @return Número de entradas ocupadas.
   */
  std::size_t size() const;
  /**
   * @details Testa se a tabela está vazia.
   * @return Verdadeiro quando não há entradas.
   */
  bool empty() const;

 private:
  struct Slot {
    std::string key;
    Value value{};
    bool occupied = false;
  };

  static constexpr std::size_t kInitialCapacity = 8;

  /**
   * @details Conta os slots alocados da tabela.
   * @return Número de slots (potência de dois).
   */
  std::size_t capacity() const;

  /**
   * @details Calcula o hash FNV-1a de 64 bits da chave.
   * @param key Chave a hashear.
   * @return Hash determinístico da chave.
   */
  static std::uint64_t hash(std::string_view key);

  /**
   * @details Localiza o slot da chave ou o primeiro slot vazio na sequência de sondagem.
   * @param key Chave buscada.
   * @return Índice do slot com a chave, ou do primeiro slot vazio.
   */
  std::size_t probe(std::string_view key) const;

  /**
   * @details Dobra a capacidade da tabela e reinsere todas as entradas ocupadas.
   */
  void grow();

  std::vector<Slot> slots_;
  std::size_t size_ = 0;
};

}  // namespace symmath
