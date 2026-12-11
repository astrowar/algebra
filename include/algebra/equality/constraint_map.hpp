#pragma once
// ── ConstraintMap — OPAQUE symbol -> constraint store, ONE implementation ─────
// Same mechanism as core/key_list.hpp, applied to the heaviest container family
// measured in this repo: `_Rb_tree` over std::string cost 402.6 KB across 462
// linked symbols, and EqualityContext::symbols was a std::map<std::string,
// std::vector<Constraint>> instantiated in every TU that touched the context.
//
// The handle keeps the contract surface free of STL (this header includes nothing
// but <cstddef>): lookups copy into a CALLER-SUPPLIED buffer, iteration is index
// based, and the concrete map/vector live in src/equality/constraint_map.cpp —
// one instantiation for the whole library, linked once.
//
// Layering note: this lives in equality/, not core/, on purpose — Constraint is an
// equality type, and core must not depend upward (ARCHITECTURE.md module map).
//
// Iteration order is lexicographic by name, exactly what std::map gave: several
// tiers fold sign regions in that order, so the order is part of observable
// behaviour, not an implementation detail.

#include <cstddef>
#include <algebra/expr/symbol_store.hpp>   // SymbolId: a identidade é o que se consulta
#include <initializer_list>
#include <memory>
#include <string_view>

namespace algebra {

enum class Constraint;   // defined in <algebra/equality/equality_types.hpp>

namespace detail {

class ConstraintMap {
public:
    // Absence sentinel for find()/constraints_at(): distinct from any real count.
    static constexpr std::size_t kNotFound = static_cast<std::size_t>(-1);

    ConstraintMap() noexcept;
    ~ConstraintMap();
    ConstraintMap(const ConstraintMap& other);                 // deep copy
    auto operator=(const ConstraintMap& other) -> ConstraintMap&;
    ConstraintMap(ConstraintMap&& other) noexcept;
    auto operator=(ConstraintMap&& other) noexcept -> ConstraintMap&;

    // Insert/replace. `mode` semantics belong to the caller; the store holds the
    // list it is given (set_symbol REPLACES, add_constraint APPENDS unless the
    // same constraint is already there — idempotent, as a set of facts should be).
    auto set_symbol(std::string_view name, const unsigned* constraints, std::size_t count)
        -> bool;
    auto add_constraint(std::string_view name, unsigned constraint) -> bool;
    auto erase_symbol(std::string_view name) -> bool;

    // Ergonomic faces so callers read like the map they replaced:
    //   ctx.symbols.set("x", {Constraint::Positive});
    //   ctx.symbols.add("y", {Constraint::NonZero, Constraint::Integer});
    // <initializer_list> costs nothing at runtime (a pointer pair), and the body
    // lives in the container TU where Constraint is complete.
    auto set(std::string_view name, std::initializer_list<Constraint> constraints) -> bool;
    auto add(std::string_view name, std::initializer_list<Constraint> constraints) -> bool;

    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto empty() const noexcept -> bool { return size() == 0; }
    auto clear() noexcept -> void;

    // Copy this symbol's constraints into `out` (cap entries). Returns the number
    // written, or kNotFound when the symbol has no entry. Truncation is reported
    // honestly: count == cap means "at least cap", never a silent drop.
    [[nodiscard]] auto find(std::string_view name, unsigned* out, std::size_t cap) const
        noexcept -> std::size_t;

    // Index-based iteration in lexicographic order.
    [[nodiscard]] auto name_at(std::size_t i) const noexcept -> std::string_view;
    // A identidade do i-ésimo símbolo — é o que os consumidores de verdade querem (nome é
    // apresentação); percorrer por id evita decode+re-internagem em cada chamada.
    [[nodiscard]] auto id_at(std::size_t i) const noexcept -> SymbolId;
    [[nodiscard]] auto constraints_at(std::size_t i, unsigned* out, std::size_t cap) const
        noexcept -> std::size_t;

private:
    struct Impl;                                       // defined in constraint_map.cpp
    std::unique_ptr<Impl> impl_;                      // lazy: empty context allocates nothing
};

}  // namespace detail
}  // namespace algebra