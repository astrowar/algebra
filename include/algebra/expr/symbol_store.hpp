#pragma once
// ── Symbol table: the CONTEXT that owns every name (STL-free) ────────────────
// Ownership model (TODO_PRIORITARIO.md P4/P3): an Expr leaf stores ONLY a
// 32-bit SymbolId. The registry below is the single place that encodes
// name <-> id, and it carries NO STL containers — no <string>, no <deque>,
// no <unordered_map>. Everything is bounded static storage with library
// ceilings (the RootStore precedent in solve/root_store.hpp):
//
//   * name TEXT lives in fixed blocks bump-allocated from a static array
//     (kNameBlockCount * kNameBlockSize bytes worst case);
//   * name -> id lookup is an OPEN-ADDRESSING hash table over a static slot
//     array (power-of-two slots, linear probing, FNV-1a);
//   * id -> text decode goes through a parallel by-id index;
//   * interned ids are NEVER freed or recycled: trees hold ids (values), so
//     nothing can dangle, and a refusal is honest (kNoSymbol / null UExpr) —
//     never a truncated or reused name, which would fabricate another symbol.
//
// Every ceiling is centralized in <algebra/core/algebra_config.hpp> (the ONE
// memory/usage configuration hub: ESP32 ↔ host ↔ server re-size the library by
// overriding -D macros there, never here).
#include <algebra/core/algebra_config.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace algebra {

using SymbolId = std::uint32_t;

// Sentinel: "no symbol" (a Number leaf, or a refusal). Ids start at 1.
inline constexpr SymbolId kNoSymbol = 0u;

inline constexpr std::uint32_t kSymbolSlotCount = config::kSymbolSlotCount;
inline constexpr std::uint32_t kSymbolSlotMask = config::kSymbolSlotMask;
// Practical symbol ceiling: the derived load-factor rule, or the deployment's
// ALGEBRA_SYMBOL_CAPACITY budget (both decided in core/algebra_config.hpp).
inline constexpr SymbolId kMaxInternedSymbols = static_cast<SymbolId>(config::kSymbolCapacity);

// ── Opaque variable handles ─────────────────────────────────────────────────
// Var is THE public way to talk about a variable's identity: code outside the
// library branches on Var/SymbolId, never on decoded names — names are a
// PRESENTATION detail of the registry and may change shape without breaking
// logic (they already moved once: std::string -> char*+store -> id).
//
// Roadmap for indexed variables X[i,j]: the same handle keeps working, because
// an indexed variable is NOT a new name kind — it is a composite identity
// (head symbol + argument list) that will get its own id band in the registry
// (e.g. the high bit of SymbolId flags composite ids, so atomic names and
// composites can never collide and `Var == Var` stays one integer compare).
// Callers writing `x == y` against strings break compile-day; callers writing
// SameVar(a, b) / var.id() keep working unchanged when composites land.
class Var {
public:
    constexpr Var() noexcept = default;
    explicit constexpr Var(SymbolId id) noexcept : id_(id) {}

    [[nodiscard]] constexpr auto id() const noexcept -> SymbolId { return id_; }
    [[nodiscard]] constexpr auto valid() const noexcept -> bool { return id_ != kNoSymbol; }
    explicit constexpr operator SymbolId() const noexcept { return id_; }

    [[nodiscard]] friend constexpr auto operator==(Var a, Var b) noexcept -> bool { return a.id_ == b.id_; }
    [[nodiscard]] friend constexpr auto operator!=(Var a, Var b) noexcept -> bool { return !(a == b); }

    // "Does this node carry MY identity?" — one integer compare.
    // Unresolved keys match NOTHING: a name that was never interned (or that the
    // registry refused) has no id, and claiming it equals some other unnamed
    // leaf would fabricate a relation between two symbols. This is the shape
    // every comparison site now uses instead of decoding names and memcmp-ing:
    //     const Var target = find_var(name);      // resolve ONCE at the boundary
    //     if (node.op == E::Op::Variable && target.matches(node.sym_id())) …
    [[nodiscard]] constexpr auto matches(SymbolId s) const noexcept -> bool {
        return id_ != kNoSymbol && s == id_;
    }

private:
    SymbolId id_ = kNoSymbol;
};

namespace detail {

// One hash-table slot: an ARENA POINTER into the name text plus the interned
// id. nullptr name == empty slot (ids are >= 1, so id doubles as occupancy).
struct SymbolSlot {
    const char* name = nullptr;
    SymbolId id = kNoSymbol;
};

// id -> (arena pointer, length) for decode; index 0 unused (ids start at 1).
struct InternedName {
    const char* ptr = nullptr;
    std::uint16_t len = 0;
};

struct SymbolRegistry {
    SymbolSlot slots[kSymbolSlotCount];
    InternedName by_id[kMaxInternedSymbols + 1];
    // Bump arena over fixed blocks: block_storage is static (zero allocation,
    // zero failure modes — capacity exhaustion REFUSES, it never throws).
    char block_storage[config::kNameBlockCount][config::kNameBlockSize];
    // cursor/end stay null until first use: a member initializer that NAMES a
    // static address would force dynamic init and put the whole registry in
    // .data (image bytes) instead of .bss
    char* cursor = nullptr;
    char* end = nullptr;
    std::uint32_t block_index = 0;
    SymbolId count = 0;
};

inline SymbolRegistry& symbol_registry() noexcept {
    static SymbolRegistry reg;  // process lifetime; single-threaded contract
                                // (Expr trees are not thread-safe anyway)
    return reg;
}

// FNV-1a over the name bytes: tiny, deterministic across runs/platforms.
[[nodiscard]] inline auto fnv1a(const char* s, std::size_t n) noexcept -> std::uint32_t {
    std::uint32_t h = 2166136261u;
    for (std::size_t i = 0; i < n; ++i) {
        h ^= static_cast<unsigned char>(s[i]);
        h *= 16777619u;
    }
    return h;
}

[[nodiscard]] inline auto name_len(const char* s) noexcept -> std::size_t {
    return std::strlen(s);
}

}  // namespace detail

// Encode: name -> id. kNoSymbol on refusal (over-long / ceilings reached).
// Identical views yield identical ids (the table dedups by content). NOTE: the
// EMPTY name interns like any other — internal passes build unnamed placeholders
// through the factories, and refusing it there would hand back a null UExpr.
[[nodiscard]] inline auto intern_name(std::string_view s) -> SymbolId {
    if (s.size() > kMaxSymbolLen)
        return kNoSymbol;
    auto& reg = detail::symbol_registry();

    std::uint32_t h = detail::fnv1a(s.data(), s.size()) & kSymbolSlotMask;
    for (;;) {
        detail::SymbolSlot& slot = reg.slots[h];
        if (slot.name == nullptr) break;  // empty: insert here
        if (detail::name_len(slot.name) == s.size()
            && std::memcmp(slot.name, s.data(), s.size()) == 0)
            return slot.id;               // hit: same content, same id
        h = (h + 1u) & kSymbolSlotMask;
    }

    // Miss: refuse honestly past the ceilings — never recycle or truncate.
    if (reg.count >= kMaxInternedSymbols)
        return kNoSymbol;
    if (static_cast<std::size_t>(reg.end - reg.cursor) < s.size() + 1) {
        if (reg.cursor == nullptr) {          // first name ever interned
            reg.cursor = reg.block_storage[0];
            reg.end = reg.cursor + config::kNameBlockSize;
        } else if (reg.block_index + 1 >= config::kNameBlockCount)
            return kNoSymbol;                 // arena exhausted: refusal, not growth
        else {
            ++reg.block_index;
            reg.cursor = reg.block_storage[reg.block_index];
            reg.end = reg.cursor + config::kNameBlockSize;
        }
    }
    char* dst = reg.cursor;
    std::memcpy(dst, s.data(), s.size());
    dst[s.size()] = '\0';
    reg.cursor += s.size() + 1;

    const SymbolId id = ++reg.count;      // ids start at 1
    reg.by_id[id] = detail::InternedName{dst, static_cast<std::uint16_t>(s.size())};
    reg.slots[h] = detail::SymbolSlot{dst, id};
    return id;
}

// Opaque-handle factory: Var over an interned name (invalid Var on refusal).
[[nodiscard]] inline auto make_var(std::string_view name) -> Var { return Var(intern_name(name)); }

// LOOKUP WITHOUT INSERTING: the id a name already has, kNoSymbol when it was never
// interned. Read-only by contract — it consumes no arena block and cannot fail because of
// a full registry, so a comparison path can call it even when interning would refuse.
// This is what turns `name_eq(node.name(), var)` into an INTEGER compare: resolve the name
// ONCE, then `node.sym_id() == id` per node instead of decode + memcmp per node.
// The probe MIRRORS intern_name exactly (same hash, same content compare), including the
// empty name — a lookup that disagreed with the interner would hand back kNoSymbol for a
// name the tree actually carries, silently turning an identity test into "no match".
[[nodiscard]] inline auto find_symbol(std::string_view s) -> SymbolId {
    if (s.size() > kMaxSymbolLen)
        return kNoSymbol;
    const auto& reg = detail::symbol_registry();
    std::uint32_t h = detail::fnv1a(s.data(), s.size()) & kSymbolSlotMask;
    for (;;) {
        const detail::SymbolSlot& slot = reg.slots[h];
        if (slot.name == nullptr)
            return kNoSymbol;                 // probe chain ends: not interned
        if (detail::name_len(slot.name) == s.size()
            && std::memcmp(slot.name, s.data(), s.size()) == 0)
            return slot.id;
        h = (h + 1u) & kSymbolSlotMask;
    }
}

// Identity-side twin of make_var(): resolves a name that the tree MAY already
// carry, without inserting anything. Comparison code takes a Var and compares ids;
// presentation code keeps decoding through name_of(). An unresolved name yields an
// invalid Var whose matches() is false for every node — honest, never a guess.
[[nodiscard]] inline auto find_var(std::string_view name) -> Var { return Var(find_symbol(name)); }

[[nodiscard]] inline auto name_of(SymbolId id) -> std::string_view {   // decode: id -> name
    auto& reg = detail::symbol_registry();
    if (id == kNoSymbol || id > reg.count)
        return std::string_view();
    const detail::InternedName& n = reg.by_id[id];
    return std::string_view(n.ptr, n.len);
}

// TEXT form of the interner: store + hand back the NUL-terminated pointer;
// the arena owns it for the process lifetime (P4 ownership rule).
[[nodiscard]] inline auto intern_ptr(std::string_view s) -> const char* {
    const SymbolId id = intern_name(s);
    return id == kNoSymbol ? nullptr : name_of(id).data();
}

// Predefined symbols: pin the well-known mathematical constants to fixed low
// slots (interning order defines the slot order). First call freezes them.
struct PredefinedIds {
    SymbolId pi;
    SymbolId e;
    SymbolId i;
};

[[nodiscard]] inline auto predefined_symbols() -> const PredefinedIds& {
    static const PredefinedIds ids{intern_name("pi"), intern_name("e"), intern_name("i")};
    return ids;
}

// Content equality for two decoded names (diagnostics / key building).
[[nodiscard]] inline auto name_eq(std::string_view a, std::string_view b) -> bool { return a == b; }

}  // namespace algebra