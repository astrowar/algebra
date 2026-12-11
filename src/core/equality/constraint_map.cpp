// ── THE ONE translation unit that owns symbol -> constraint storage ───────────
// The map, the vectors and every comparison live here and nowhere else, so the
// library links ONE instantiation of _Rb_tree<string,...> instead of one per TU
// (measured family cost: 402.6 KB across 462 linked symbols — see the header).
//
// Constraints travel as their underlying unsigned values: the handle's public
// surface stays free of both STL and this module's enums, while the store keeps
// the real type internally where it is complete anyway.

#include <algebra/equality/constraint_map.hpp>
#include <algebra/equality/equality_types.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <vector>

namespace algebra {
namespace detail {

struct ConstraintMap::Impl {
    std::map<std::string, std::vector<Constraint>> table;
};

ConstraintMap::ConstraintMap() noexcept = default;
ConstraintMap::~ConstraintMap() = default;   // Impl complete HERE: deleter instantiated once

ConstraintMap::ConstraintMap(const ConstraintMap& other) {
    if (other.impl_) impl_ = std::make_unique<Impl>(*other.impl_);   // deep copy
}

auto ConstraintMap::operator=(const ConstraintMap& other) -> ConstraintMap& {
    if (this != &other) {
        impl_ = other.impl_ ? std::make_unique<Impl>(*other.impl_) : nullptr;
    }
    return *this;
}

ConstraintMap::ConstraintMap(ConstraintMap&& other) noexcept : impl_(std::move(other.impl_)) {
    other.impl_ = nullptr;
}

// Move assignment: unique_ptr releases the old storage — no raw delete anywhere,
// which is exactly what hygiene.ownership checks for.
auto ConstraintMap::operator=(ConstraintMap&& other) noexcept -> ConstraintMap& {
    if (this != &other) {
        impl_       = std::move(other.impl_);
        other.impl_ = nullptr;
    }
    return *this;
}

auto ConstraintMap::set_symbol(std::string_view name, const unsigned* constraints,
                               std::size_t count) -> bool {
    if (!impl_) impl_ = std::make_unique<Impl>();
    auto& slot = impl_->table[std::string(name)];
    slot.clear();
    for (std::size_t i = 0; i < count; ++i)
        slot.push_back(static_cast<Constraint>(constraints[i]));
    return true;
}

auto ConstraintMap::add_constraint(std::string_view name, unsigned constraint) -> bool {
    if (!impl_) impl_ = std::make_unique<Impl>();
    auto& slot = impl_->table[std::string(name)];
    const Constraint c = static_cast<Constraint>(constraint);
    if (std::find(slot.begin(), slot.end(), c) == slot.end()) slot.push_back(c);
    return true;
}

auto ConstraintMap::set(std::string_view name, std::initializer_list<Constraint> constraints)
    -> bool {
    return set_symbol(name, reinterpret_cast<const unsigned*>(constraints.begin()),
                      constraints.size());
}

auto ConstraintMap::add(std::string_view name, std::initializer_list<Constraint> constraints)
    -> bool {
    bool ok = true;
    for (const auto c : constraints) ok = add_constraint(name, static_cast<unsigned>(c)) && ok;
    return ok;
}

auto ConstraintMap::erase_symbol(std::string_view name) -> bool {
    return impl_ != nullptr && impl_->table.erase(std::string(name)) > 0;
}

auto ConstraintMap::size() const noexcept -> std::size_t {
    return impl_ == nullptr ? 0 : impl_->table.size();
}

auto ConstraintMap::clear() noexcept -> void {
    if (impl_ != nullptr) impl_->table.clear();
}

auto ConstraintMap::find(std::string_view name, unsigned* out, std::size_t cap) const
    noexcept -> std::size_t {
    if (impl_ == nullptr) return kNotFound;
    const auto it = impl_->table.find(std::string(name));
    if (it == impl_->table.end()) return kNotFound;
    const std::size_t take = it->second.size() < cap ? it->second.size() : cap;
    for (std::size_t i = 0; i < take; ++i) out[i] = static_cast<unsigned>(it->second[i]);
    return it->second.size();     // full count even when truncated: honest, not silent
}

auto ConstraintMap::name_at(std::size_t i) const noexcept -> std::string_view {
    if (impl_ == nullptr || i >= impl_->table.size()) return std::string_view();
    auto it = impl_->table.cbegin();
    for (std::size_t k = 0; k < i; ++k) ++it;      // O(i): iteration counts are tiny
    return std::string_view(it->first);
}

auto ConstraintMap::id_at(std::size_t i) const noexcept -> SymbolId {
    if (impl_ == nullptr || i >= impl_->table.size()) return kNoSymbol;
    auto it = impl_->table.cbegin();
    for (std::size_t k = 0; k < i; ++k) ++it;      // O(i): contagens são minúsculas
    return intern_name(it->first);                 // a tabela guarda nome; o id é do registry
}

auto ConstraintMap::constraints_at(std::size_t i, unsigned* out, std::size_t cap) const
    noexcept -> std::size_t {
    if (impl_ == nullptr || i >= impl_->table.size()) return kNotFound;
    auto it = impl_->table.cbegin();
    for (std::size_t k = 0; k < i; ++k) ++it;
    const std::size_t take = it->second.size() < cap ? it->second.size() : cap;
    for (std::size_t k = 0; k < take; ++k) out[k] = static_cast<unsigned>(it->second[k]);
    return it->second.size();
}

}  // namespace detail
}  // namespace algebra