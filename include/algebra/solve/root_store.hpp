#pragma once
// ── SolveResult's root store — bounded, backend-agnostic ─────────────────────
// Not part of the public API: SolveResult exposes POINTER + LEN (root_count /
// root_at) and this type is the machinery underneath. Two interchangeable
// backends with identical semantics:
//   - etl::vector<UExpr,N> when the sibling etl checkout is on the include path
//     (bounded container, refusal reported by the container itself)
//   - built-in fixed array fallback when it is not
// Same bound, same refusal flag, same borrowed/move surface either way.
#include <algebra/expr/expr.hpp>   // full Expr: inline destructors here need sizeof, not a fwd decl

#include <cassert>
#include <cstddef>
#include <memory>
#include <utility>

#if defined(__has_include)
#  if __has_include(<etl/vector.hpp>)
#    define ALGEBRA_HAVE_ETL_VECTOR 1
#    include <etl/vector.hpp>
#  endif
#endif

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
    [[nodiscard]] auto count() const noexcept -> std::size_t {
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
        return roots_.size();
#else
        return n_;
#endif
    }
    [[nodiscard]] auto refused() const noexcept -> bool { return refused_; }

    // Borrowed access (indexing contract enforced by whichever backend).
    [[nodiscard]] auto at(std::size_t i) const noexcept -> const Expr* {
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
        return roots_[i].get();
#else
        assert(i < n_);
        return roots_[i].get();
#endif
    }
    [[nodiscard]] auto at(std::size_t i) noexcept -> Expr* {
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
        return roots_[i].get();
#else
        assert(i < n_);
        return roots_[i].get();
#endif
    }

    // Intake: moves one root in; reports refusal instead of trapping.
    auto add(UExpr e) -> bool {
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
        if (roots_.push_back(std::move(e))) return true;
        refused_ = true;
        return false;
#else
        if (n_ == kMaxRootStore) { refused_ = true; return false; }
        roots_[n_] = std::move(e);
        ++n_;
        return true;
#endif
    }

    // Release slot i to the caller (result-to-result merges), order preserved.
    auto take(std::size_t i) -> UExpr {
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
        // etl::vector shifts by VALUE semantics; move-only UExpr goes through
        // explicit move-assign + set_size instead of erase_at.
        UExpr out = std::move(roots_[i]);
        for (std::size_t k = i; k + 1 < roots_.size(); ++k)
            roots_[k] = std::move(roots_[k + 1]);
        roots_.set_size(roots_.size() - 1);   // destroys the stale tail slot
        return out;
#else
        assert(i < n_);
        UExpr out = std::move(roots_[i]);
        for (std::size_t k = i + 1; k < n_; ++k) roots_[k - 1] = std::move(roots_[k]);
        --n_;
        return out;
#endif
    }

private:
#if defined(ALGEBRA_HAVE_ETL_VECTOR)
    etl::vector<UExpr, kMaxRootStore> roots_;
#else
    std::unique_ptr<Expr> roots_[kMaxRootStore];
    std::size_t           n_ = 0;
#endif
    bool refused_ = false;
};

}  // namespace solve
}  // namespace detail
}  // namespace algebra