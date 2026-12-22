// atom_intern.hpp — PONTO ÚNICO DONO de nomes/textos da biblioteca (unidade INTERNAL).
//
// [POLÍTICA DE STRINGS docs/politica_strings.md] Este arquivo É o ponto central a que a política
// se refere: toda identidade textual da lib nasce, vive e morre AQUI. O resto do motor transporta
// apenas AtomId (u32) ou literais estáticos; std::string fora daqui só é legítimo nas BORDAS
// declaradas (format/parse/diagnóstico — catálogo sítio-a-sítio em evidence/string_audit.md).
// Motivo declarado do dono: sob pedido do fornecedor o backing textual deve poder virar
// array<char,N> para alvo embarcado — com o texto confinado neste TU+header, a troca fica LOCALIZADA
// (index_/keys_ são os únicos membros donos do ciclo de vida; consumidores não mudam nada).
// API mínima do dono: intern/find/key_of (+ variantes de struct-key livre abaixo) — SEM lock
// (contrato single-thread de 902a475 é inegociável); ciclo de vida = PROCESSO documentado abaixo.
//
// [ALLOC-R1 / plano docs/plano_alocacao.md] As chaves-átomo de MonoKey eram STRINGS construídas,
// copiadas e destruídas a cada operação canônica (medido: storage CanonPoly/MonoKey = 26% do pior
// pico do expandⁿ³⁸⁴ e 30–60% do churn em ODE/integrate/factor — evidence/mem_bench_report.md). Agora
// MonoKey guarda AtomId (u32) e a chave vive UMA vez nesta tabela.
//
// POLÍTICA DE IDENTIDADE E CICLO DE VIDA (decisão registrada na entrega R1):
//   * INTERNING GLOBAL SINGLE-THREAD DE PROPÓSITO (arbitragem do dono, dez/2026): o engine não é
//     multithread e o alvo embarcado (ESP32) paga sincronização/bloqueio indevido — mutex/shared_mutex REMOVIDOS
//     (medido antes: locks por operação canônica em caminho quente). USO CONCORRENTE É PROIBIDO por
//     contrato: chamadas simultâneas a intern()/find() são data race — documentado, não suportado.
//     Scratch/estado NUNCA entra na AST pública — só dentro de src/internal; nenhum símbolo daqui
//     vaza para include/symmath (proibição do dono respeitada).
//   * Ciclo de vida = PROCESSO: ids são monotônicos e NUNCA reutilizados; sem eviction (o conjunto
//     de átomos distintos por processo é limitado peloCanonBudget das operações, medido em dezenas
//     por workload — evidence/mem_bench_report.md). Referências às chaves permanecem válidas para sempre
//     (deque append-only: push_back não move elementos já guardados; a tabela de índice é um
//     flat_hash_map — slots podem se mover no rehash, mas as chaves moram no deque, fora dela).
//     PROPOSTA registrada (não implementada — docs/politica_strings.md §F1): chave estrutural
//     derivada direto p/ id (o registry key→expr já mapeia cada átomo), mantendo a ordem canônica
//     byte-a-byte via atom_less; implementação somente após a memoização R5 commitar.
//   * DETERMINISMO: a ordem canônica NÃO depende de id — toda comparação de átomos compara o CONTEÚDO
//     das chaves (atom_key_less reproduz exatamente o operador< de std::string histórico), logo a
//     ordenação léxica dos mapas dependentes e a formatação são IDÊNTICAS às de antes. Ids de inserção
//     servem apenas como identidade estável (desempate morto: chaves são únicas na tabela).
#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <string_view>

#include "internal/flat_hash_map.hpp"
#include "symmath/core/trap.hpp"

namespace symmath {

using AtomId = std::uint32_t;

class AtomInterner {
 public:
  static AtomInterner& global();

  // Interne `key` (insere se ausente) e devolve seu id estável. Contrato: single-thread.
  AtomId intern(std::string_view key);

  //Lookup sem inserir: nullopt quando a chave nunca foi internada.
  std::optional<AtomId> find(std::string_view key) const;

  // Tabela inversa: texto da chave. LANÇA fora do domínio (recusa nomeada via canal único).
  const std::string& key_of(AtomId id) const;

  // Ordem LÉXICA das chaves — exatamente o operador< de std::string comparado antes de R1
  // (char_traits<char>::lt = comparação unsigned byte-a-byte). Idênticos ids ⇒ ordem idêntica.
  bool atom_less(AtomId left, AtomId right) const;

 private:
  flat_hash_map<AtomId> index_;
  std::deque<std::string> keys_;                       // append-only: referências estáveis
};

// Helpers livres (ergonomia nos consumidores internos; mesma política do singleton).
AtomId atom_intern(std::string_view key);
// Strict-less ENTRE IDS INTERNADOS: falsa para idênticos (ordem parcial-needed em fusões de
// monômios — "antes" exige átomos DISTINTOS; igualdade é igualdade de id, unívoca na tabela).
bool atom_key_before(AtomId left, AtomId right);
std::optional<AtomId> atom_id_of(std::string_view key);
const std::string& atom_key_text(AtomId id);
bool atom_key_less(AtomId left, AtomId right);

}  // namespace symmath