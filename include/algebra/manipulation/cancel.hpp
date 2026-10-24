#pragma once
// ── Cancel (checked) ──────────────────────────────────────────────────────────
// cancel_checked((x^2-1)/(x-1)) → value = x+1, guard: NonZero(x-1)
//
// Cancels the GCD of numerator and denominator in a rational expression,
// recording a DomainGuard for each cancelled factor.

#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/rational/rational_extract.hpp>
#include <algebra/simplify/simplify.hpp>

#include <memory>
#include <string>
#include <vector>

namespace algebra {

struct CancelResult {
    UExpr value;
    std::vector<DomainGuard> guards;
    bool changed = false;
    std::string method;
    // The numerator/denominator GCD ran to completion. When false, `changed == false`
    // means "nothing was proved" (a GCD step refused on a resource limit or
    // overflow) and must NOT be read as "the fraction is already fully reduced /
    // coprime". When true, `changed == false` genuinely means coprime.
    bool gcd_complete = true;
};

[[nodiscard]] auto cancel_checked(UExpr e) -> CancelResult;

}  // namespace algebra
