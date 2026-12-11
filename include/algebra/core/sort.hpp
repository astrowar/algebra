#pragma once
// ── One sort body for the whole library ───────────────────────────────────────
// std::sort instantiates the whole introsort machinery per (element type,
// comparator) pair: the three heavy call sites (canonicalize, systems ×2)
// each paid a full copy of it (~6.6 + ~10.1 + ~4.1 KB measured in the
// embedded build). sort_fn erases the comparator — a function pointer plus a
// void* context — so the body is instantiated ONCE per element type no
// matter how many comparators exist, and every comparator costs zero code
// share.
//
// Contract:
//   - in-place, no allocation, no exceptions (the library's no-throw rule);
//   - worst case O(n log n): median-of-three quicksort, insertion sort below
//     16 elements, heapsort past the depth limit — the introsort guarantee
//     std::sort gives, in ~90 lines;
//   - the comparator must be a strict weak ordering, exactly like std::sort's.
//
// The stable-sort site (simplify's combine_add_terms) deliberately keeps
// std::stable_sort: stability is a semantic requirement there, not a detail.

#include <cstddef>
#include <utility>

namespace algebra::detail {

template <class T>
using SortLess = bool (*)(const T&, const T&, void*);

namespace sort_detail {

template <class T>
void insertion(SortLess<T> less, void* ctx, T* first, T* last) {
    for (T* i = first + 1; i != last; ++i) {
        for (T* j = i; j != first;) {
            T* prev = j - 1;
            if (!less(*j, *prev, ctx)) break;
            std::swap(*j, *prev);
            --j;
        }
    }
}

template <class T>
void sift_down(SortLess<T> less, void* ctx, T* base, std::ptrdiff_t i,
               std::ptrdiff_t n) {
    for (;;) {
        const std::ptrdiff_t l = 2 * i + 1, r = l + 1;
        std::ptrdiff_t best = i;
        if (l < n && less(base[l], base[best], ctx)) best = l;
        if (r < n && less(base[r], base[best], ctx)) best = r;
        if (best == i) return;
        std::swap(base[i], base[best]);
        i = best;
    }
}

// Heapsort: the depth-limit fallback; O(n log n) worst case, in place.
template <class T>
void heap(SortLess<T> less, void* ctx, T* first, T* last) {
    const std::ptrdiff_t n = last - first;
    for (std::ptrdiff_t i = n / 2 - 1; i >= 0; --i)
        sift_down(less, ctx, first, i, n);
    for (std::ptrdiff_t i = n - 1; i > 0; --i) {
        std::swap(*first, first[i]);
        sift_down(less, ctx, first, 0, i);
    }
}

// Lomuto partition around the last element; returns the pivot's final index.
template <class T>
auto partition(SortLess<T> less, void* ctx, T* lo, T* hi) -> T* {
    T* pivot = hi;
    T* i = lo;
    for (T* j = lo; j != hi; ++j)
        if (less(*j, *pivot, ctx)) {
            std::swap(*i, *j);
            ++i;
        }
    std::swap(*i, *pivot);
    return i;
}

template <class T>
void range(SortLess<T> less, void* ctx, T* lo, T* hi, int depth) {
    while (hi - lo >= 16) {
        if (depth == 0) {
            heap(less, ctx, lo, hi + 1);
            return;
        }
        // Median-of-three: sort lo/mid/hi so the pivot (hi) is a median.
        T* mid = lo + (hi - lo) / 2;
        if (less(*mid, *lo, ctx)) std::swap(*lo, *mid);
        if (less(*hi, *lo, ctx)) std::swap(*lo, *hi);
        if (less(*mid, *hi, ctx)) std::swap(*mid, *hi);
        T* p = partition(less, ctx, lo, hi);
        // Recurse into the smaller side, loop on the larger: stack O(log n).
        if (p - lo < hi - p) {
            if (p != lo) range(less, ctx, lo, p - 1, depth - 1);
            lo = p + 1;
        } else {
            if (p != hi) range(less, ctx, p + 1, hi, depth - 1);
            hi = p - 1;
        }
    }
    insertion(less, ctx, lo, hi + 1);
}

}  // namespace sort_detail

// Sort [first, last) with an erased comparator. `less(a, b, ctx)` must be a
// strict weak ordering; `ctx` is passed through untouched (may be nullptr).
template <class T>
void sort_fn(SortLess<T> less, void* ctx, T* first, T* last) {
    const std::ptrdiff_t n = last - first;
    if (n < 2) return;
    int depth = 0;
    for (std::ptrdiff_t t = n; t > 1; t >>= 1) ++depth;
    sort_detail::range(less, ctx, first, last - 1, 2 * depth);
}

namespace sort_detail {

template <class T>
bool default_less(const T& a, const T& b, void*) { return a < b; }

}  // namespace sort_detail

// Plain ascending order (`operator<`): the case std::sort covers by default.
// One instantiation per ELEMENT TYPE for the whole library — which is the point:
// six call sites sorting vector<std::string> used to drag six copies of
// __introsort_loop into the linked image (~19.4 KB each, measured). This takes
// them all back to one copy of our own body.
template <class T>
void sort_asc(T* first, std::size_t count) {
    sort_fn(&sort_detail::default_less<T>, nullptr, first, first + count);
}

}  // namespace algebra::detail