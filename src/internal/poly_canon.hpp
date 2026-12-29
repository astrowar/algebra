// poly_canon.hpp — normalizador polinomial compartilhado (unidade privada interna).
//
// NÃO é API pública: vive em src/internal/ e é consumido por core/equivalence.cpp (provas de
// equivalência) e pelo módulo algebra (expand/factor/simplify/rational), que NÃO podem ter
// segunda verdade sobre a forma canônica. Precedente: internal/text.* e internal/walk.*.
// Mantém-se autocontido quanto a DEPENDÊNCIAS (usa apenas core: Expression/Rational/Integer/
// Assumptions), para que core-equivalence possa consumi-lo sem ciclo.
//
// MODELO:
//   * um POLINÔMIO canônico é um mapa ordenado monômio -> coeficiente Rational exato;
//   * um MONÔMIO é um vetor ordenado de pares (chave-átomo, expoente inteiro >= 0);
//   * ÁTOMOS são folhas indistinguíveis pelo núcleo: Symbol, Constant e aplicação Fn
//     (a identidade da função + seus argumentos entram na chave, então sin(x) != sin(y));
//   * literais Rational são coeficientes; qualquer outra forma (Numeric, Lambda, Apply,
//     Hold, List, Derivative, Extended, Piecewise, Inactive, RootOf, Complex, expoente
//     fraco/negativo...) NÃO é polynomializável e devolve std::nullopt — ausência honesta,
//     nunca palpite.
#pragma once

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "internal/atom_intern.hpp"
#include "internal/canon_flat_map.hpp"

#include "symmath/core/assumptions.hpp"
#include "symmath/core/expression.hpp"
#include "symmath/core/rational_value.hpp"

namespace symmath {

// Orçamento local de trabalho: cada operação canônica desconta unidades; esgotado, o
// normalizador aborta com nullopt ("não sei") em vez de rodar indefinidamente.
//
// [ALLOC-R5 / FRENTE A] Memoização da DERIVAÇÃO de átomos DENTRO do orçamento: a chave
// estrutural injetiva antes era RE-MATERIALIZADA como std::string por OCORRÊNCIA de átomo
// (cadeia opaque_atom → args_key → concatenação recursiva dos filhos). Agora cada nó derivado
// uma vez guarda seu resultado nesta tabela; reaparece-se o MESMO nó, a derivação é REPLAY.
//   * identidade: ponteiro do Node (AST imutável); nós DISTINTOS mas estruturalmente iguais
//     erram a memo e colidem no INTERNAMENTO (mesmo conteúdo ⇒ mesmo AtomId) — a identidade
//     observável não depende da memo;
//   * lifetimes: cada entrada mantém um ANCORAGEM Expression viva — o endereço nunca é reutilizado
//     por outro nó durante a vida do orçamento (evita falso-hit pós-morte); destruição determinística
//     junto com o próprio budget (uma operação de topo tipicamente possui UM budget);
//   * contabilidade EXATA: `spent` grava as unidades que a primeira derivação somou em `used` e o
//     hit as reproduz via canon_budget_spend — a trajetória de orçamento (e portanto as recusas
//     por esgotamento) permanece a MESMA de antes da memoização;
//   * SEM LOCK: engine single-thread, mutex proibido (902a475 — não reintroduzir).
struct CanonMemoEntry {
  const void* identity = nullptr;   // ponteiro do Node derivado (AST imutável)
  Expression anchor;                // mantém o nó vivo enquanto a memo viver (endereço estável)
  AtomId id{};                      // chave internada no interner global (válida sse ok)
  bool ok = false;                  // false = a derivação ORIGINAL falhou (budget/profundidade)
  std::size_t spent = 0;            // unidades somadas por `used` na derivação original — replay no hit
};

class BudgetLease;  // definido abaixo; CanonBudget::lease carva fatias dele.

// [S-09] Orçamento-raiz: teto e gasto são ESTADO PRIVADO. Nenhum chamador muta
// `limit`/`used` por campo — só `lease()` carva fatias e `set_limit()` (antes da
// próxima fase de gasto) muda o teto. Copiar um orçamento duplicaria o gasto já
// debitado e a memo de átomos, então a cópia é proibida; só move.
//
// `reserved_` conta, em unidades NÃO GASTAS, a soma das fatias de leases vivos:
// uma nova fatia só pode vir da parte ainda não reservada nem gasta, e ao
// destruir um lease a parte não gasta volta a estar disponível (a parte gasta
// já foi debitada em `used_` no momento do `spend`). Invariante: `used_ +
// reserved_ <= limit_` (quando `set_limit` não foi chamado para baixo).
struct CanonBudget {
  explicit CanonBudget(std::size_t limit = 4096) : limit_(limit) {}
  CanonBudget(const CanonBudget&) = delete;
  CanonBudget& operator=(const CanonBudget&) = delete;
  CanonBudget(CanonBudget&&) = default;
  CanonBudget& operator=(CanonBudget&&) = default;

  std::size_t limit() const noexcept { return limit_; }
  std::size_t used() const noexcept { return used_; }
  std::size_t remaining() const noexcept { return limit_ > used_ ? limit_ - used_ : std::size_t{0}; }
  bool exhausted() const noexcept { return remaining() == 0; }
  // Levanta (ou abaixa) o teto ANTES da próxima fase de gasto: não reembolsa
  // `used_` nem fatias reservadas; abaixar abaixo de `used_` zera `remaining()`.
  void set_limit(std::size_t limit) noexcept { limit_ = limit; }
  // Carva uma fatia de até `sub_limit` unidades da parte não reservada e não
  // gasta (definida após `BudgetLease`). A fatia é limitada pelo que resta:
  // pedir mais do que o disponível devolve uma fatia menor, nunca estoura.
  BudgetLease lease(std::size_t sub_limit);

 private:
  std::size_t limit_;
  std::size_t used_ = 0;
  std::size_t reserved_ = 0;  // fatias de leases vivos, só a parte não gasta
  // [ALLOC-R5] Identidade-do-nó → derivação, em ARMAZENAMENTO PLANO (mesma disciplina do
  // CanonPoly/CanonAtoms — internal/canon_flat_map.hpp: sem nós de heap por entrada; busca linear
  // é o regime certo aqui, dezenas de átomos distintos por operação — medido em evidence/r5_progress.md;
  // a variante unordered_map foi MEDIDA e regredia churn do factor em +0.9% pelo custo dos nós).
  std::vector<CanonMemoEntry> atom_memo_{};
  friend class BudgetLease;
};

// [S-09] Lease (fatia) de um `CanonBudget`: MOVE-ONLY, única dona da sua fatia.
// A cópia é PROIBIDA por construção (declarada `= delete`): duas cópias de um
// lease debitariam a mesma fatia — o double-spend que este tipo elimina. Um
// lease vazio (mover-de) é inerte: `spend` sempre falha e não toca o pai.
//
// `spend` é tudo-ou-nada: primeiro confere a fatia própria, cada ancestral e
// a raiz; só então debita TODOS (lease, ancestrais e raiz). Falha não debita
// nada. Fatia não gasta retorna sozinha na destruição (a raiz só foi debitada
// pelo que foi gasto). Leases-filhos (`lease` num lease) devem morrer ANTES do
// pai (escopo aninhado): o pai é referenciado por ponteiro, sem refcount.
class BudgetLease {
 public:
  BudgetLease() = default;
  BudgetLease(const BudgetLease&) = delete;
  BudgetLease& operator=(const BudgetLease&) = delete;
  BudgetLease(BudgetLease&& other) noexcept
      : owner_(other.owner_), parent_(other.parent_), cap_(other.cap_), used_(other.used_),
        child_reserved_(other.child_reserved_), reservation_held_(other.reservation_held_) {
    other.detach_no_release();
  }
  BudgetLease& operator=(BudgetLease&& other) noexcept {
    if (this != &other) {
      release_reservation();
      owner_ = other.owner_;
      parent_ = other.parent_;
      cap_ = other.cap_;
      used_ = other.used_;
      child_reserved_ = other.child_reserved_;
      reservation_held_ = other.reservation_held_;
      other.detach_no_release();
    }
    return *this;
  }
  ~BudgetLease() { release_reservation(); }

  bool active() const noexcept { return owner_ != nullptr; }
  std::size_t cap() const noexcept { return cap_; }
  std::size_t used() const noexcept { return used_; }
  std::size_t remaining() const noexcept {
    if (!active() || cap_ <= used_ + child_reserved_) return std::size_t{0};
    return cap_ - used_ - child_reserved_;
  }
  // Carva uma sub-fatia da parte ainda disponível desta fatia (ancestral).
  // Morre antes do pai. Retorna fatia menor que a pedida se o disponível é menor.
  BudgetLease lease(std::size_t sub_limit) {
    if (!active()) return BudgetLease{};
    const std::size_t child_cap = std::min(sub_limit, remaining());
    child_reserved_ += child_cap;
    return BudgetLease(owner_, this, child_cap);
  }
  // Desconta `units` desta fatia (e de cada ancestral/raiz). Falso, sem debitar
  // nada, se inerte, se exceder a fatia, um ancestral ou a raiz.
  bool spend(std::size_t units) {
    if (!active()) return false;
    if (units == 0) return true;
    if (units > remaining()) return false;
    // Ancestrais: a fatia do ancestral já RESERVOU a parte não gasta desta
    // fatia (`child_reserved`), logo a checagem de ancestral é contra
    // `cap - used` (pool total do ancestral, inclusive a parte desta fatia),
    // não contra `remaining()` (pool próprio do ancestral, sem filhos). A
    // checagem própria acima usa `remaining()`, que exclui filhos vivos.
    for (const BudgetLease* ancestor = parent_; ancestor != nullptr; ancestor = ancestor->parent_) {
      const std::size_t total = ancestor->cap_ > ancestor->used_ ? ancestor->cap_ - ancestor->used_ : std::size_t{0};
      if (units > total) return false;
    }
    if (units > owner_->remaining()) return false;
    used_ += units;
    for (BudgetLease* ancestor = parent_; ancestor != nullptr; ancestor = ancestor->parent_) {
      ancestor->used_ += units;
      if (ancestor->child_reserved_ >= units) ancestor->child_reserved_ -= units;
    }
    owner_->used_ += units;
    if (owner_->reserved_ >= units) owner_->reserved_ -= units;
    return true;
  }
  // Acesso à memo de átomos da raiz (única verdade, dentro do orçamento).
  const CanonMemoEntry* find_memo_entry(const void* identity) const {
    if (!owner_) return nullptr;
    for (const CanonMemoEntry& entry : owner_->atom_memo_)
      if (entry.identity == identity) return &entry;
    return nullptr;
  }
  void record_memo(CanonMemoEntry entry) {
    if (owner_) owner_->atom_memo_.push_back(std::move(entry));
  }

 private:
  BudgetLease(CanonBudget* owner, BudgetLease* parent, std::size_t cap)
      : owner_(owner), parent_(parent), cap_(cap), reservation_held_(true) {}
  void release_reservation() noexcept {
    if (!reservation_held_) return;
    const std::size_t unspent = cap_ > used_ ? cap_ - used_ : std::size_t{0};
    if (parent_ != nullptr) {
      if (parent_->child_reserved_ >= unspent) parent_->child_reserved_ -= unspent;
    } else if (owner_ != nullptr) {
      if (owner_->reserved_ >= unspent) owner_->reserved_ -= unspent;
    }
    reservation_held_ = false;
  }
  void detach_no_release() noexcept {
    owner_ = nullptr;
    parent_ = nullptr;
    cap_ = 0;
    used_ = 0;
    child_reserved_ = 0;
    reservation_held_ = false;
  }
  CanonBudget* owner_ = nullptr;
  BudgetLease* parent_ = nullptr;
  std::size_t cap_ = 0;
  std::size_t used_ = 0;
  std::size_t child_reserved_ = 0;  // fatias de filhos vivos, só a parte não gasta
  bool reservation_held_ = false;
  friend class CanonBudget;
};

inline BudgetLease CanonBudget::lease(std::size_t sub_limit) {
  const std::size_t available = remaining() > reserved_ ? remaining() - reserved_ : std::size_t{0};
  const std::size_t cap = std::min(sub_limit, available);
  reserved_ += cap;
  return BudgetLease(this, nullptr, cap);
}

/**
 * @details Desconta unidades do orçamento de trabalho canônico (raiz).
 * @param units Unidades a descontar.
 * @return Falso quando o teto foi atingido (chamador deve abortar).
 */
bool canon_budget_spend(CanonBudget& budget, std::size_t units);
/**
 * @details Desconta unidades de uma fatia (lease) do orçamento canônico.
 * @param lease Fatia que detém a posse da unidade de trabalho.
 * @param units Unidades a descontar.
 * @return Falso quando a fatia (ou um ancestral) não cobre as unidades.
 */
bool canon_budget_spend(BudgetLease& lease, std::size_t units);

// [ALLOC-R1] Monômio = vetor ordenado de (AtomId internado, expoente). As chaves-átomo deixaram
// de ser strings dentro da chave (internamento em internal/atom_intern.hpp — política de identidade
// e ciclo de vida documentada lá); a forma-alvo do dono {AtomId u32, expoente} vive aqui como o
// par portador da ordem léxica histórica: toda comparação passa pelos operadores abaixo, que
// comparam CONTEÚDO de chave via interner — iteração/ordem dos mapas dependentes IDÊNTICAS às
// de antes (golden de formatação preservado; determinismo independente de ordem de inserção).
using MonoEntry = std::pair<AtomId, std::uint32_t>;

/**
 * @details Chave de monômio (vetor ordenado de (AtomId, expoente)) com
 * armazenamento inline para até 2 entradas — o caso univar/bivar, dominante em
 * CanonPoly, nunca aloca heap. Acima disso, buffer heap com crescimento por
 * dobramento (capacidade preservada entre cópias/atribuições).
 * @note Semântica IDÊNTICA à antiga `std::vector<MonoEntry>`: mesma ordem,
 * mesma comparação (operadores abaixo), mesma iteração. Só muda o
 * armazenamento.
 */
class MonoKey {
 public:
  MonoKey() = default;
  MonoKey(std::initializer_list<MonoEntry> init);
  MonoKey(const MonoKey& other);
  MonoKey(MonoKey&& other) noexcept;
  MonoKey& operator=(const MonoKey& other);
  MonoKey& operator=(MonoKey&& other) noexcept;
  ~MonoKey();

  std::size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }
  const MonoEntry& operator[](std::size_t index) const { return data()[index]; }
  MonoEntry& operator[](std::size_t index) { return data()[index]; }
  const MonoEntry* begin() const { return data(); }
  const MonoEntry* end() const { return data() + size_; }
  MonoEntry* begin() { return data(); }
  MonoEntry* end() { return data() + size_; }
  const MonoEntry& back() const { return data()[size_ - 1]; }
  MonoEntry& back() { return data()[size_ - 1]; }
  const MonoEntry& front() const { return data()[0]; }
  MonoEntry& front() { return data()[0]; }
  MonoEntry* erase(MonoEntry* it);
  void clear() { size_ = 0; }
  void emplace_back(AtomId atom, std::uint32_t exponent);
  void emplace_back(MonoEntry entry);
  void push_back(MonoEntry entry) { emplace_back(std::move(entry)); }
  void pop_back() { --size_; }
  void reserve(std::size_t count);

 private:
  static constexpr std::size_t kInlineCapacity = 2;
  MonoEntry inline_words_[kInlineCapacity];
  MonoEntry* heap_words_ = nullptr;
  std::size_t size_ = 0;
  std::size_t cap_ = kInlineCapacity;
  MonoEntry* data();
  const MonoEntry* data() const;
  void discard_heap();
  void grow_to(std::size_t count);
};

/**
 * @details Compara dois monômios lexicograficamente pelo conteúdo de suas chaves-átomo e expoentes.
 * @return Verdadeiro quando a primeira diferença decide `left` antes de `right`; um prefixo mais curto vence.
 */
bool operator<(const MonoKey& left, const MonoKey& right);
/**
 * @details Testa a igualdade lexicográfica de dois monômios.
 * @return Verdadeiro quando átomos e expoentes coincidem em toda a sequência.
 */
bool operator==(const MonoKey& left, const MonoKey& right);
/**
 * @details Testa a desigualdade lexicográfica de dois monômios.
 * @return Verdadeiro quando os monômios diferem em algum átomo ou expoente.
 */
bool operator!=(const MonoKey& left, const MonoKey& right);
/**
 * @details Compara dois monômios lexicograficamente, invertendo a ordem de operator<.
 * @return Verdadeiro quando `right` precede `left` lexicograficamente.
 */
bool operator>(const MonoKey& left, const MonoKey& right);
// [ROM-09] Armazenamento plano ordenado no lugar da árvore rubro-negra de std::map:
// iteração em ordem léxica idêntica, chaves únicas preservadas. Ver internal/canon_flat_map.hpp.
/**
 * @details Ordem do CanonPoly: léxica NUMÉRICA por (AtomId, expoente) —
 * reproduz EXATAMENTE o `std::vector::operator<` que regia o mapa quando
 * `MonoKey` era `std::vector<MonoEntry>` (o `flat_key_less` resolvia para
 * ele, não para `symmath::operator<` de ordem de conteúdo). Manter esta
 * ordem é o que preserva os goldens byte-a-byte; `operator<` de conteúdo
 * continua disponível para os sítios que o chamam diretamente.
 */
struct MonoKeyNumericLess {
  bool operator()(const MonoKey& left, const MonoKey& right) const {
    const std::size_t common = left.size() < right.size() ? left.size() : right.size();
    for (std::size_t position = 0; position < common; ++position) {
      if (left[position].first != right[position].first)
        return left[position].first < right[position].first;
      if (left[position].second != right[position].second)
        return left[position].second < right[position].second;
    }
    return left.size() < right.size();
  }
};
using CanonPoly = flat_ordered_map<MonoKey, Rational, MonoKeyNumericLess>;  // monômio -> coeficiente

/**
 * @details Testa se um polinômio canônico é identicamente nulo.
 * @return Verdadeiro quando não há termos.
 */
bool canon_is_zero(const CanonPoly& poly);                  // polinômio identicamente nulo

// [extensão p3a-expand-factor] Registro OPCIONAL de átomos concretos: chave-átomo da
// normalização -> Expression original que a gerou. Permite RECONSTRUIR expressões concretas
// a partir de um CanonPoly sem duplicar o esquema de chaves (proibido: segunda verdade).
//
// [A.9/L-STRINGS decisão C — P1] Keyed por AtomId (proposta F1), mas a ordem de iteração
// NÃO é a ordem numérica dos ids (ordem de inserção no interner): é a ordem de CONTEÚDO
// (atom_key_less, exatamente o operador< histórico de std::string sobre as chaves
// internadas). AtomId define identidade, nunca ordem — determinismo e goldens preservados
// byte-a-byte. O texto continua sendo a ponte apenas em canon_atom_key (consumidores
// solver/linalg), que não é removida.
struct AtomKeyLess {
  bool operator()(AtomId left, AtomId right) const { return atom_key_less(left, right); }
};
using CanonAtoms = flat_ordered_map<AtomId, Expression, AtomKeyLess>;

/**
 * @details Normaliza uma expressão como polinômio sob as hipóteses dadas.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget);
// [S-09] Sob uma fatia: todo o gasto fica na fatia (nunca no pool da raiz).
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease);

/**
 * @details Normaliza uma expressão como polinômio, registrando cada átomo visitado quando o registro não é nulo.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget, CanonAtoms* registry);
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease, CanonAtoms* registry);

/**
 * @details Variante opt-in: potências de expoente RACIONAL não inteiro (ex.: x^(1/2), x^(-1), 2^(1/2))
 * viram ÁTOMOS OPAcos de monômio único, em vez de nullopt — homomorfismo de substituição sound
 * (sem nenhuma identidade de potência além da igualdade estrutural). Usada pela rota simbólica
 * do det (linalg); o default (false) preserva o domínio polinomial de expand/factor/equivalence.
 * @return Polinômio canônico, ou std::nullopt quando a forma não é polynomializável ou o orçamento se esgota.
 */
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          CanonBudget& budget, CanonAtoms* registry,
                                          bool radical_powers_as_atoms);
std::optional<CanonPoly> canon_polynomial(const Expression& expr, const Assumptions& assumptions,
                                          BudgetLease& lease, CanonAtoms* registry,
                                          bool radical_powers_as_atoms);

/**
 * @details Soma dois polinômios canônicos, somando coeficientes de monômios comuns.
 */
CanonPoly canon_poly_add(const CanonPoly& left, const CanonPoly& right);
/**
 * @details Subtrai dois polinômios canônicos, subtraindo coeficientes de monômios comuns.
 */
CanonPoly canon_poly_sub(const CanonPoly& left, const CanonPoly& right);
/**
 * @details Multiplica dois polinômios canônicos distributivamente, descontando orçamento.
 * @return Produto, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        CanonBudget& budget);
std::optional<CanonPoly> canon_poly_mul(const CanonPoly& left, const CanonPoly& right,
                                        BudgetLease& lease);

/**
 * @details Calcula o maior monômio que divide todo termo de um polinômio.
 * @return Mínimo de expoentes por átomo; vazio (constante) se algum termo não menciona o átomo.
 */
MonoKey poly_monomial_content(const CanonPoly& poly);
/**
 * @details Calcula o maior monômio comum a dois monômios.
 * @return Mínimo componente a componente (átomos ausentes contam como expoente zero).
 */
MonoKey mono_common_factor(const MonoKey& left, const MonoKey& right);
/**
 * @details Divide cada monômio de um polinômio por um divisor monominal, mantendo coeficientes e ordem.
 * @note Pré-condição: o divisor divide todo termo do polinômio.
 */
CanonPoly poly_div_by_monomial(const CanonPoly& poly, const MonoKey& divisor);
/**
 * @details Calcula o maior racional que divide todos os coeficientes de um polinômio.
 * @return Conteúdo constante; Rational{0} se o polinômio for vazio.
 */
Rational poly_constant_content(const CanonPoly& poly);
/**
 * @details Lista os átomos distintos de um polinômio canônico, ordenados por `atom_key_less`.
 * @return AtomIds únicos ordenados; vazio se o polinômio for vazio ou só constante.
 */
std::vector<AtomId> sorted_atom_keys(const CanonPoly& poly);
/**
 * @details Calcula o máximo divisor comum de dois racionais.
 * @return MDC dos numeradores sobre o MMC dos denominadores.
 */
Rational rational_gcd(const Rational& left, const Rational& right);
/**
 * @details Divide todos os coeficientes de um polinômio por um racional não nulo.
 * @note Pré-condição: `divisor` não é zero.
 */
CanonPoly poly_div_by_constant(const CanonPoly& poly, const Rational& divisor);

/**
 * @details Soma dois racionais pela aritmética canônica única.
 */
Rational canon_rat_add(const Rational& a, const Rational& b);
/**
 * @details Subtrai dois racionais pela aritmética canônica única.
 * @note Equivale a somar com o simétrico de `b`.
 */
Rational canon_rat_sub(const Rational& a, const Rational& b);   // add(a, neg(b)): única verdade
/**
 * @details Nega um racional pela aritmética canônica única.
 */
Rational canon_rat_neg(const Rational& a);
/**
 * @details Multiplica dois racionais pela aritmética canônica única.
 */
Rational canon_rat_mul(const Rational& a, const Rational& b);
/**
 * @details Converte um Rational exato para a forma Expression canônica.
 * @return Numeral inteiro para inteiros; racional(n, d) para frações.
 */
Expression canon_rat_expr(const Rational& value);
/**
 * @details Divide dois racionais pela aritmética canônica única.
 * @return Quociente, ou std::nullopt quando `b` é zero.
 */
std::optional<Rational> canon_rat_div(const Rational& a, const Rational& b);   // nullopt se b == 0

/**
 * @details Calcula a chave-átomo injetiva de um átomo expressional (Symbol, Constant ou Fn).
 * @return Chave textual do átomo, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<std::string> canon_atom_key(const Expression& atom, CanonBudget& budget);
std::optional<std::string> canon_atom_key(const Expression& atom, BudgetLease& lease);

/**
 * @details Lê a forma de torre (u^r)^n como o par (u, r·n) com produto exato de racionais.
 * @return Par (base, expoente combinado), ou std::nullopt quando não é torre sintática ou o expoente interno não é racional.
 */
std::optional<std::pair<Expression, Rational>>
canon_tower_read(const Expression& expr, const Rational& outer_exponent);

/**
 * @details Achata somente nós com o head indicado (Add para termos, Mul para fatores), recursivamente.
 * @param flatten_head Head a achatar (Add ou Mul).
 * @param out Vetor de saída com os elementos achatados.
 */
void canon_flatten(const Expression& expr, NodeIdentity flatten_head, std::vector<Expression>& out);

/**
 * @details Achata somente nós com o head indicado, abortando cedo quando o número de folhas excede `max`.
 * @return Elementos achatados somente se o total final está em [min, max]; std::nullopt caso contrário.
 */
std::optional<std::vector<Expression>> canon_flatten_range(const Expression& expr,
                                                           NodeIdentity flatten_head,
                                                           std::size_t min, std::size_t max);

/**
 * @details Devolve o termo líder de um polinômio canônico, o máximo MonoKey na ordem léxica.
 * @return Monômio líder, ou std::nullopt se o polinômio for vazio.
 */
std::optional<MonoKey> canon_poly_lead_mono(const CanonPoly& poly);

/**
 * @details Testa se um termo é estruturalmente nulo, incluindo produtos com fator literal zero em qualquer profundidade.
 * @return Verdadeiro para zero puro ou produto com fator zero.
 */
bool is_zero_term(const Expression& term);

/**
 * @details Achata somente nós Add de uma expressão.
 * @return Termos achatados.
 */
std::vector<Expression> flatten_add(const Expression& expr);
/**
 * @details Achata somente nós Mul de uma expressão.
 * @return Fatores achatados.
 */
std::vector<Expression> flatten_mul(const Expression& expr);

// Renderização DETERMINÍSTICA de um CanonPoly concreto: uma única implementação compartilhada
// por expand/factor e pela camada racional (antes havia duas cópias com ordens distintas).
//   * AtomKey: itera MonoKey em ordem crescente (ordem histórica do expand/factor);
//   * DegreeDesc: grau total decrescente, empate por chave-átomo descendente (camada racional).
// nullopt quando algum átomo da chave não está registrado em `atoms` (ausência honesta).
enum class CanonRenderOrder { AtomKey, DegreeDesc };
/**
 * @details Renderiza um polinômio canônico concreto de forma determinística, na ordem indicada.
 * @param order AtomKey (crescente por chave) ou DegreeDesc (grau total decrescente).
 * @return Expressão renderizada, ou std::nullopt quando algum átomo não está registrado em `atoms`.
 */
std::optional<Expression> canon_render(const CanonPoly& poly, const CanonAtoms& atoms,
                                       CanonRenderOrder order);

/**
 * @details Divide um polinômio canônico por outro por termo líder na ordem léxica de MonoKey.
 * @return Par (quociente, resto) com termo líder do resto menor que o do denominador, ou std::nullopt quando o denominador é zero ou o orçamento se esgota.
 */
std::optional<std::pair<CanonPoly, CanonPoly>>
canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, CanonBudget& budget);
std::optional<std::pair<CanonPoly, CanonPoly>>
canon_poly_div(const CanonPoly& numerator, const CanonPoly& denominator, BudgetLease& lease);

// [extensão integracoes-tecnicas L1] Normalização racional canônica ADITIVA: par num/den de
// polinômios canônicos (den NUNCA zero) representando a expressão como função racional exata.
// Subtermos não polynomializáveis (potências fracionárias etc.) viram ÁTOMOS OPAcos: provar
// igualdade polinomial sobre eles continua SOUND (homomorfismo de substituição). Ausência
// honesta para formas fora do domínio (aproximados NS-05, Lambda/Hold/etc., budget esgotado).
struct CanonRatForm {
  CanonPoly num;   // numerador (vazio <=> zero)
  CanonPoly den;   // denominador (nunca zero)
};

/**
 * @details Normaliza uma expressão como forma racional canônica num/den de polinômios, com potências fracionárias como átomos opacos.
 * @return Forma racional, ou std::nullopt para formas fora do domínio ou orçamento esgotado.
 */
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget);
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                BudgetLease& lease);

/**
 * @details Normaliza uma expressão como forma racional canônica, registrando cada átomo (inclusive opacos) quando o registro não é nulo.
 * @return Forma racional, ou std::nullopt para formas fora do domínio ou orçamento esgotado.
 */
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                CanonBudget& budget, CanonAtoms* registry);
std::optional<CanonRatForm> canon_rational_form(const Expression& expr,
                                                const Assumptions& assumptions,
                                                BudgetLease& lease, CanonAtoms* registry);

/**
 * @details Prova a equivalência de duas expressões por produto cruzado de suas formas racionais normalizadas.
 * @return Verdadeiro quando num_l·den_r − num_r·den_l é identicamente nulo; falso quando não provado.
 */
bool canon_rat_functions_equal(const Expression& left, const Expression& right,
                               const Assumptions& assumptions, CanonBudget& budget);
bool canon_rat_functions_equal(const Expression& left, const Expression& right,
                               const Assumptions& assumptions, BudgetLease& lease);

/**
 * @details Testa se uma forma racional canônica é identicamente zero.
 * @return Verdadeiro quando o numerador é identicamente nulo.
 */
bool canon_rat_form_is_zero(const CanonRatForm& form);
/**
 * @details Eleva um polinômio canônico a forma racional com denominador 1.
 * @return Forma racional num = `numerator`, den = 1.
 */
CanonRatForm canon_rat_form_from_poly(const CanonPoly& numerator);   // elevação: den = 1
/**
 * @details Multiplica duas formas racionais canônicas, multiplicando numeradores e denominadores.
 * @return Produto, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget);
std::optional<CanonRatForm>
canon_rat_form_product(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease);
/**
 * @details Divide duas formas racionais canônicas.
 * @return Quociente, ou std::nullopt quando o denominador é zero ou o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, CanonBudget& budget);
std::optional<CanonRatForm>
canon_rat_form_quotient(const CanonRatForm& left, const CanonRatForm& right, BudgetLease& lease);
/**
 * @details Subtrai duas formas racionais canônicas por produto cruzado.
 * @return Diferença, ou std::nullopt quando o orçamento se esgota.
 */
std::optional<CanonRatForm>
canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right,
                          CanonBudget& budget);
std::optional<CanonRatForm>
canon_rat_form_difference(const CanonRatForm& left, const CanonRatForm& right,
                          BudgetLease& lease);

}  // namespace symmath

// [ROM-PAS-8] ROM-02 discipline extended to the most duplicated internal container shapes found by
// this round's linked-image census: the monomial key list (MonoKey) and the ordered term list built
// from a CanonPoly. Each shape gets exactly one explicit instantiation definition, in
// src/internal/poly_canon.cpp; every translation unit that includes this header stops emitting its
// own copy of those member bodies, which GNU ld does not fold on COFF output. Measured effect on the
// embedded profile is recorded in docs/size_ledger.md section 12.
// [ALLOC-R1] a forma do par-chave mudou de pair<string,int> para MonoEntry (pair<AtomId,uint32>):
// mesma disciplina de instanciação explícita, nova forma.
extern template class std::vector<symmath::MonoEntry>;
// vector<pair<MonoKey, Rational>> SEM extern template: a declaração faz o
// GCC suprimir a emissão do copy-ctor (link Xtensa falha); a instanciação
// explícita vive em poly_canon.cpp e os TUs consumidores materializam.
extern template class symmath::flat_ordered_map<symmath::MonoKey, symmath::Rational>;
extern template class symmath::flat_ordered_map<symmath::AtomId, symmath::Expression, symmath::AtomKeyLess>;
// [ALLOC-R5] mesma disciplina ROM-PAS-8 para a memo de derivação: os consumidores deste header
// DESTROEM CanonBudget locais (dtor implicitamente instanciaria o vector da memo em cada TU);
// a definição única vive em src/internal/poly_canon.cpp.
extern template class std::vector<symmath::CanonMemoEntry>;
