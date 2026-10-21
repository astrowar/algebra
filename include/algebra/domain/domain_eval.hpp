#pragma once
// ── Domain — exact evaluation ─────────────────────────────────────────────────
// try_eval: exact rational evaluation of a tree at a valuation; the only
// basis on which guards, witnesses, and the sign prover may decide. Split
// out of domain.hpp.
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>

namespace algebra::detail::domain {

[[nodiscard]] auto try_eval(const Expr& e, const Valuation& vals)
    -> std::optional<Rational>;
}  // namespace algebra::detail::domain
