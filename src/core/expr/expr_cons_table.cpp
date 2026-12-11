// ââ Definitions for <algebra/expr/expr_cons.hpp> â the TABLE half ââââââââââââ
// Open-addressed slot table + append-only node chunks. No STL containers: every
// byte is either lazily heap-allocated within a configured ceiling or refused.
//
// Why this shape and not std::unordered_map<size_t, vector<const Expr*>> +
// vector<UExpr>:
//   * that pair was TWO template instantiations dragged into every TU touching
//     hash-consing (the cost class measured in TODO_PRIORITARIO P7);
//   * linear probing with a STORED hash keeps collision verification exactly what
//     the bucket list did before â structurally_equal still decides;
//   * append-only chunks are what makes intern()'s returned addresses stable: a
//     clone never moves once interned. Growing the slot table rewrites SLOTS,
//     never nodes.
//
// Refusal (nullptr) has two causes, both honest: the per-call node budget, and
// the table/arena ceilings from core/algebra_config.hpp. A refusal never merges,
// drops, or fabricates anything about the tree it was asked about.

#include <algebra/expr/expr_cons.hpp>
#include <algebra/matching/matching.hpp>

#include <new>
#include <utility>

namespace algebra {

// Load-factor policy: grow before occupancy passes 3/4, so a probe chain stays
// short on random hashes (the symbol registry uses the same ~0.61 rule).
constexpr std::size_t kLoadNum = 3;
constexpr std::size_t kLoadDen = 4;

auto ExprCons::ensure_slots(std::size_t want) -> bool {
    if (want > config::kConsMaxSlots) return false;         // ceiling: refusal
    // nothrow: the pool build routes this through algebra_alloc and hands back
    // nullptr when the arena is exhausted  a refusal, never an exception (the
    // core is built -fno-exceptions under ALGEBRA_EMBEDDED, see hygiene.ownership).
    Slot* fresh = new (std::nothrow) Slot[want];          // value-init: node=null
    if (fresh == nullptr) return false;                   // allocation refused
    Slot*   old      = slots_;
    const std::size_t old_mask = mask_;
    slots_ = fresh;
    mask_  = want - 1;
    used_  = 0;
    if (old != nullptr) {
        for (std::size_t i = 0; i <= old_mask; ++i) {       // survivors re-indexed
            if (old[i].node == nullptr) continue;
            std::size_t h = old[i].hash & mask_;
            while (slots_[h].node != nullptr) h = (h + 1) & mask_;
            slots_[h] = old[i];
            ++used_;
        }
        delete[] old;
    }
    return true;
}

// Called before every probe: allocates on first use, doubles under load.
auto ExprCons::ensure_room() -> bool {
    if (slots_ == nullptr) return ensure_slots(config::kConsInitialSlots);
    if ((used_ + 1) * kLoadDen > (mask_ + 1) * kLoadNum) {
        const std::size_t doubled = (mask_ + 1) * 2;
        if (doubled > config::kConsMaxSlots) return false;  // ceiling: refusal
        return ensure_slots(doubled);
    }
    return true;
}

// Next free arena position (as the slot's own storage) or nullptr when the arena
// is exhausted. Chunks are allocated append-only, so no earlier node moves.
auto ExprCons::reserve_node() -> UExpr* {
    if (size_ >= config::kConsMaxNodes) return nullptr;
    const std::size_t idx         = size_;
    const std::size_t chunk_index = idx / config::kConsChunkNodes;
    if (chunk_index >= chunk_count_) {
        const std::size_t max_chunks = config::kConsMaxSlots / config::kConsChunkNodes + 1;
        if (chunk_cap_ < chunk_index + 1) {
            std::size_t cap = chunk_cap_ == 0 ? 8 : chunk_cap_ * 2;
            if (cap > max_chunks) cap = max_chunks;
            if (cap < chunk_index + 1) return nullptr;     // arena ceiling
            UExpr** heads = new (std::nothrow) UExpr*[cap];
            if (heads == nullptr) return nullptr;         // no claim, ever
            for (std::size_t i = chunk_cap_; i < cap; ++i) heads[i] = nullptr;
            delete[] chunks_;
            chunks_    = heads;
            chunk_cap_ = cap;
        }
        UExpr* chunk = new (std::nothrow) UExpr[config::kConsChunkNodes];
        if (chunk == nullptr) return nullptr;
        chunks_[chunk_count_] = chunk;
        ++chunk_count_;
        cursor_ = 0;
    }
    return chunks_[chunk_index] + (idx % config::kConsChunkNodes);
}

ExprCons::~ExprCons() { clear(); }

ExprCons::ExprCons(ExprCons&& other) noexcept
    : slots_(other.slots_), mask_(other.mask_), used_(other.used_),
      chunks_(other.chunks_), chunk_cap_(other.chunk_cap_),
      chunk_count_(other.chunk_count_), cursor_(other.cursor_), size_(other.size_) {
    other.reset_to_empty();
}

auto ExprCons::operator=(ExprCons&& other) noexcept -> ExprCons& {
    if (this != &other) {
        clear();
        slots_      = other.slots_;
        mask_       = other.mask_;
        used_       = other.used_;
        chunks_     = other.chunks_;
        chunk_cap_  = other.chunk_cap_;
        chunk_count_= other.chunk_count_;
        cursor_     = other.cursor_;
        size_       = other.size_;
        other.reset_to_empty();
    }
    return *this;
}

void ExprCons::reset_to_empty() noexcept {
    slots_ = nullptr; mask_ = 0; used_ = 0;
    chunks_ = nullptr; chunk_cap_ = 0; chunk_count_ = 0; cursor_ = 0; size_ = 0;
}

auto ExprCons::intern(const Expr& e, const ConsOptions& opts) -> const Expr* {
    const std::size_t h = structural_hash(e, opts);
    if (h == kHashRefused) return nullptr;         // over budget: no claim made
    if (!ensure_room()) return nullptr;            // table ceiling: refusal

    std::size_t probe = h & mask_;
    for (;;) {
        Slot& slot = slots_[probe];
        if (slot.node == nullptr) break;                    // empty: insert here
        if (slot.hash == h && structurally_equal(e, *slot.node))
            return slot.node;                              // hit: verified equal
        probe = (probe + 1) & mask_;
    }

    // Miss: clone FIRST, so a refusal below cannot leave a hole claiming a node.
    auto copy       = e.clone();
    UExpr* owner    = reserve_node();
    if (owner == nullptr) return nullptr;                   // arena ceiling
    const Expr* canonical = copy.get();
    *owner                   = std::move(copy);
    slots_[probe]        = Slot{h, canonical};
    ++used_;
    ++size_;
    return canonical;
}

auto ExprCons::clear() -> void {
    for (std::size_t i = 0; i < chunk_count_; ++i) delete[] chunks_[i];
    delete[] chunks_;
    delete[] slots_;
    reset_to_empty();
}

}  // namespace algebra