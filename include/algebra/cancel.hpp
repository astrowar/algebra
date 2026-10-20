#pragma once
// ── Cancel (checked) ──────────────────────────────────────────────────────────
// cancel_checked((x^2-1)/(x-1)) → value = x+1, guard: NonZero(x-1)
//
// Cancels the GCD of numerator and denominator in a rational expression,
// recording a DomainGuard for each cancelled factor.

#include <algebra/canonicalize.hpp>
#include <algebra/domain.hpp>
#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/polynomial_ops.hpp>
#include <algebra/rational_extract.hpp>
#include <algebra/simplify.hpp>

#include <memory>
#include <string>
#include <vector>

namespace algebra {

struct CancelResult {
    UExpr value;
    std::vector<DomainGuard> guards;
    bool changed = false;
    std::string method;
};

[[nodiscard]] auto cancel_checked(UExpr e) -> CancelResult;

}  // namespace algebra
