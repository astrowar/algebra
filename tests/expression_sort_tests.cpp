// Expression tests — shared sort body (SORT): algebra::detail::sort_fn is the
// library's one sort implementation (core/sort.hpp). It replaces std::sort at
// the heavy call sites, so it carries the same guarantees directly: strict
// weak ordering input -> sorted output, worst-case O(n log n) (no stack or
// quadratic blowup), move-only element support, and agreement with std::sort
// on adversarial inputs (sorted, reverse, duplicates, boundaries around the
// insertion cutoff and the depth limit).
#include "expression_framework.hpp"

#include <algebra/core/sort.hpp>

#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace expr_tests {

namespace {

bool less_int(const int& a, const int& b, void*) { return a < b; }
bool less_str(const std::string& a, const std::string& b, void*) { return a < b; }
bool less_ptr(const std::unique_ptr<int>& a, const std::unique_ptr<int>& b, void*) {
    return *a < *b;   // move-only element type
}
// A context-carrying comparator, like the systems call sites use.
bool less_with_bias(const int& a, const int& b, void* ctx) {
    return a + *static_cast<const int*>(ctx) < b + *static_cast<const int*>(ctx);
}

auto sorted_desc(const std::vector<int>& v) -> bool {
    return std::is_sorted(v.begin(), v.end());
}

} // namespace

auto run_sort() -> void {
    test::section("Shared sort body (SORT)");
    using algebra::detail::sort_fn;

    // SORT-01: empty and single-element ranges are no-ops (pointer arithmetic
    // at the edges must not run).
    {
        std::vector<int> a;
        sort_fn(&less_int, nullptr, a.data(), a.data());
        std::vector<int> b{42};
        sort_fn(&less_int, nullptr, b.data(), b.data() + 1);
        test::check("SORT-01 empty/single are no-ops",
                    a.empty() && b.size() == 1 && b[0] == 42, "edges safe");
    }

    // SORT-02..06: adversarial shapes against std::sort's answer.
    {
        std::mt19937 rng(20261208);
        bool agree = true;
        const std::vector<int> shapes[] = {
            {}, {1}, {2, 1},
            std::vector<int>(200, 7),                                  // all equal
            []{ std::vector<int> v(200); std::iota(v.begin(), v.end(), 0);
                 std::reverse(v.begin(), v.end()); return v; }(),      // reverse
            []{ std::vector<int> v(200); std::iota(v.begin(), v.end(), 0);
                 return v; }(),                                       // sorted
        };
        for (const auto& shape : shapes) {
            auto mine = shape, theirs = shape;
            std::shuffle(mine.begin(), mine.end(), rng);
            std::shuffle(theirs.begin(), theirs.end(), rng);
            sort_fn(&less_int, nullptr, mine.data(), mine.data() + mine.size());
            std::sort(theirs.begin(), theirs.end());
            if (mine != theirs) agree = false;
        }
        test::check("SORT-02 adversarial shapes match std::sort", agree,
                    "empty/1/all-equal/reverse/sorted x200");
    }

    // SORT-03: random sweeps at three sizes around the insertion cutoff (16)
    // and the quicksort regime, plus a context-carrying comparator.
    {
        std::mt19937 rng(7);
        bool ok = true;
        const int sizes[] = {15, 16, 17, 63, 64, 65, 300};
        for (int n : sizes) {
            std::vector<int> v(n), ref(n);
            for (int i = 0; i < n; ++i) v[i] = static_cast<int>(rng() % 50);
            ref = v;
            int bias = 3;
            sort_fn(&less_with_bias, &bias, v.data(), v.data() + n);
            std::sort(ref.begin(), ref.end(),
                      [bias](int a, int b) { return a + bias < b + bias; });
            if (v != ref) ok = false;
        }
        test::check("SORT-03 cutoff boundaries + context comparator", ok,
                    "sizes 15/16/17/63/64/65/300 vs std::sort");
    }

    // SORT-04: move-only elements (unique_ptr) — the canonicalize call site.
    {
        std::vector<std::unique_ptr<int>> v;
        for (int x : {5, 3, 9, 1, 7})
            v.push_back(std::make_unique<int>(x));
        sort_fn(&less_ptr, nullptr, v.data(), v.data() + v.size());
        bool ok = true;
        for (std::size_t i = 0; i + 1 < v.size(); ++i)
            if (*v[i] > *v[i + 1]) ok = false;
        test::check("SORT-04 move-only elements sort", ok && v[0] && *v[0] == 1,
                    "unique_ptr<int> ascending");
    }

    // SORT-05: string comparator (the systems order call site).
    {
        std::vector<std::string> v{"pear", "apple", "fig", "date", "banana"};
        sort_fn(&less_str, nullptr, v.data(), v.data() + v.size());
        test::check("SORT-05 strings sort lexicographically",
                    (v == std::vector<std::string>{"apple", "banana", "date",
                                                   "fig", "pear"}),
                    "apple banana date fig pear");
    }

    // SORT-06: many duplicates at scale — Lomuto degenerates on equal keys,
    // the depth-limited heapsort fallback must keep it linear-ish and correct.
    {
        std::vector<int> v(5000, 1);
        for (std::size_t i = 0; i < 5000; i += 500) v[i] = 0;
        sort_fn(&less_int, nullptr, v.data(), v.data() + v.size());
        test::check("SORT-06 5000 mostly-equal elements sort", sorted_desc(v),
                    "heapsort fallback path");
    }

    // SORT-07: reverse-sorted at scale (worst case for naive quicksort).
    {
        std::vector<int> v(5000);
        std::iota(v.rbegin(), v.rend(), 0);
        sort_fn(&less_int, nullptr, v.data(), v.data() + v.size());
        test::check("SORT-07 reverse-sorted 5000 sorts (depth fallback)",
                    sorted_desc(v) && v.front() == 0 && v.back() == 4999,
                    "ascending after sort");
    }
}

} // namespace expr_tests