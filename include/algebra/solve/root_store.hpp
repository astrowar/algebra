#pragma once
// ── SolveResult's root store — bounded storage owned by US ───────────────────
// Not part of the public API: SolveResult exposes POINTER + LEN (root_count /
// root_at) and this type is the machinery underneath.
//
// ONE backend, no conditional compilation (decision 2026-12-11 — core storage is
// ours plus C, never an external library): a fixed array of slots with an explicit
// count and an explicit refusal flag. The bound is derived from the solver's own
// policy, so exhausting it is visible instead of silent.
#include <algebra/expr/expr.hpp>   // full Expr: inline destructors here need sizeof, not a fwd decl

#include <cassert>
#include <cstddef>
#include <memory>
#include <utility>

namespace algebra {

// Root-store bound DERIVED from the solver's own policy, not guessed: the
// rational-root search caps at 100 attempts (one root per accepted division),
// and a residual quadratic/cubic/quartic factor adds at most 3 — 104 is the
// mathematical ceiling; 128 keeps margin. Beyond it roots are REFUSED and
// flagged, never dropped silently.
inline constexpr std::size_t kMaxRootStore = 128;

namespace detail {
namespace solve {

class RootStore {
public:
    [[nodiscard]] auto count() const noexcept -> std::size_t { return n_; }
    [[nodiscard]] auto refused() const noexcept -> bool { return refused_; }

    // Borrowed access (indexing contract enforced by assert: callers go through
    // root_count/root_at, which is where the bound lives).
    [[nodiscard]] auto at(std::size_t i) const noexcept -> const Expr* {
        assert(i < n_);
        return roots_[i].get();
    }
    [[nodiscard]] auto at(std::size_t i) noexcept -> Expr* {
        assert(i < n_);
        return roots_[i].get();
    }

    // Intake: moves one root in; reports refusal instead of trapping.
    auto add(UExpr e) -> bool {
        if (n_ == kMaxRootStore) {
            refused_ = true;
            return false;
        }
        roots_[n_] = std::move(e);
        ++n_;
        return true;
    }

    // Release slot i to the caller (result-to-result merges), order preserved.
    auto take(std::size_t i) -> UExpr {
        assert(i < n_);
        UExpr out = std::move(roots_[i]);
        for (std::size_t k = i + 1; k < n_; ++k) roots_[k - 1] = std::move(roots_[k]);
        --n_;
        return out;
    }

private:
    std::unique_ptr<Expr> roots_[kMaxRootStore];
    std::size_t           n_ = 0;
    bool                  refused_ = false;
};

}  // namespace solve
}  // namespace detail
}  // namespace algebra