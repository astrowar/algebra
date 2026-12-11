// ── THE ONE translation unit that owns text-key storage ───────────────────────
// Everything STL about "a list of strings" is here and nowhere else: the vector,
// the sort body, the comparison. Callers across canonicalize/simplify/equality/
// domain/polynomial all go through algebra::detail::KeyList, so the linker links
// ONE instantiation instead of one per TU (measured pain: 6 copies of
// __introsort_loop<vector<string>>, ~19.4 KB each — see key_list.hpp).
//
// STL inside this file is deliberate and bounded: it is the container TU. The
// public header stays free of <vector>/<string> (gates hygiene.core_stl and
// hygiene.core_strings), which is the property that matters for an embedded
// consumer compiling the library's contract surface.

#include <algebra/core/key_list.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace algebra {
namespace detail {

struct KeyList::Impl {
    std::vector<std::string> keys;
};

KeyList::KeyList() noexcept = default;
KeyList::~KeyList() = default;   // Impl complete HERE: the deleter is instantiated once

KeyList::KeyList(KeyList&&) noexcept = default;

auto KeyList::operator=(KeyList&& other) noexcept -> KeyList& = default;

auto KeyList::add(std::string_view s) -> bool {
    if (!impl_) impl_ = std::make_unique<Impl>();   // lazy: zero cost until add()
    // No try/catch: the library's no-throw rule (gate hygiene.ownership) means an
    // allocation failure is a process-level event, same as every other container
    // here. The bool reports the refusal this class CAN report: no storage.
    impl_->keys.emplace_back(s);
    return true;
}

auto KeyList::size() const noexcept -> std::size_t {
    return impl_ == nullptr ? 0 : impl_->keys.size();
}

auto KeyList::at(std::size_t i) const noexcept -> std::string_view {
    if (impl_ == nullptr || i >= impl_->keys.size()) return std::string_view();
    return std::string_view(impl_->keys[i]);
}

// begin()/end() hand out the Impl pointer they were built from, so dereferencing
// needs no access back into KeyList: the storage type is complete HERE and nowhere
// else, which is exactly the point of the handle.
auto KeyList::const_iterator::operator*() const noexcept -> std::string_view {
    if (impl_ == nullptr) return std::string_view();
    const Impl* im = static_cast<const Impl*>(impl_);
    if (idx_ >= im->keys.size()) return std::string_view();
    return std::string_view(im->keys[idx_]);
}

auto KeyList::contains(std::string_view s) const noexcept -> bool {
    if (impl_ == nullptr) return false;
    return std::find(impl_->keys.begin(), impl_->keys.end(), std::string(s))
           != impl_->keys.end();
}

auto KeyList::sort_asc() -> void {
    if (impl_ == nullptr) return;
    std::sort(impl_->keys.begin(), impl_->keys.end());   // ONE body, whole library
}

auto KeyList::dedup_sorted() -> void {
    if (impl_ == nullptr) return;
    const auto it = std::unique(impl_->keys.begin(), impl_->keys.end());
    impl_->keys.erase(it, impl_->keys.end());
}

auto KeyList::clear() noexcept -> void {
    if (impl_ != nullptr) impl_->keys.clear();
}

}  // namespace detail
}  // namespace algebra