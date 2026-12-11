#pragma once
// ── KeyList — OPAQUE multiset of text keys, one implementation for the library ─
// Why this exists (measured 2026-12-11, tools/bin_code_hogs.py):
//   every TU that sorted a std::vector<std::string> dragged its OWN copy of the
//   sort machinery into the linked image — 6 identical __introsort_loop<vector<
//   string>> instantiations (~19.4 KB each). Moving them to core/sort.hpp helped
//   (-26.3 KB of .text) but did NOT unify them: templates instantiate per TU and
//   the linker does not merge [clone .isra.N] variants (3 copies of our own body
//   remained, ~53 KB).
//
// The fix is a HANDLE, not a template: this header declares an opaque type whose
// storage lives in exactly ONE translation unit (src/core/key_list.cpp), which is
// free to use std::vector/std::sort. Every caller issues the SAME call, so the
// linker links ONE body no matter how many modules build keys.
//
// Rules this keeps:
//   - the PUBLIC header carries no STL and no std::string (gate hygiene.core_stl
//     / hygiene.core_strings): parameters and observers are std::string_view;
//   - the container is a PIMPL pointer, so this header costs nothing to include;
//   - move-only, single-owner, no allocation visible to callers; exhaustion is
//     reported by add() returning false (refusal, never silent loss);
//   - ordering is bytewise ascending on the key text, deterministic across runs.
//
// What it is NOT: it is not a canonicalization. Keys produced here are inputs to
// presentation/cache fingerprints; logical decisions must not depend on them
// (TODO_PRIORITARIO.md P4/P5 — e.g. domain identity uses same_guard(), not keys).

#include <cstddef>
#include <iterator>
#include <memory>
#include <string_view>

namespace algebra {
namespace detail {

class KeyList {
public:
    // ALL special members are declared here and DEFINED in src/core/key_list.cpp:
    // the PIMPL rule — an out-of-line definition may only be generated where Impl
    // is complete, and a caller TU must never instantiate the deleter.
    KeyList() noexcept;
    ~KeyList();
    KeyList(KeyList&& other) noexcept;
    auto operator=(KeyList&& other) noexcept -> KeyList&;
    KeyList(const KeyList&) = delete;
    auto operator=(const KeyList&) -> KeyList& = delete;

    // Append a copy of `s`. false when the store refused (never loses silently).
    auto add(std::string_view s) -> bool;

    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto empty() const noexcept -> bool { return size() == 0; }

    // Valid while the list is not mutated; view into the stored text. Empty view
    // when out of range — same honesty rule as everywhere else here.
    // Range-for face. The iterator is OPAQUE too: it holds the impl pointer and an
    // index, so no <vector>::iterator type leaks into a caller's TU either.
    class const_iterator {
    public:
        using value_type        = std::string_view;
        using difference_type   = std::ptrdiff_t;
        using iterator_category = std::forward_iterator_tag;

        const_iterator() noexcept = default;
        auto operator!=(const const_iterator& o) const noexcept -> bool { return idx_ != o.idx_; }
        auto operator*() const noexcept -> std::string_view;
        auto operator++() noexcept -> const_iterator& { ++idx_; return *this; }

    private:
        friend class KeyList;
        const_iterator(const void* impl, std::size_t idx) noexcept : impl_(impl), idx_(idx) {}
        const void* impl_ = nullptr;
        std::size_t idx_  = 0;
    };
    [[nodiscard]] auto begin() const noexcept -> const_iterator {
        return const_iterator{impl_.get(), 0};
    }
    [[nodiscard]] auto end() const noexcept -> const_iterator {
        return const_iterator{impl_.get(), size()};
    }

    [[nodiscard]] auto at(std::size_t i) const noexcept -> std::string_view;
    [[nodiscard]] auto front() const noexcept -> std::string_view {
        return size() == 0 ? std::string_view() : at(0);
    }
    [[nodiscard]] auto back() const noexcept -> std::string_view {
        return size() == 0 ? std::string_view() : at(size() - 1);
    }

    [[nodiscard]] auto contains(std::string_view s) const noexcept -> bool;

    // Deterministic order; stable duplicates preserved (use dedup_sorted after).
    auto sort_asc() -> void;
    // Drop repeats ADJACENT after sort_asc() — the "sorted unique" pair these
    // call sites actually want. Order preserved otherwise.
    auto dedup_sorted() -> void;

    auto clear() noexcept -> void;

private:
    struct Impl;                                    // defined in src/core/key_list.cpp
    std::unique_ptr<Impl> impl_;                    // lazy: nothing allocated until add()
};

}  // namespace detail
}  // namespace algebra