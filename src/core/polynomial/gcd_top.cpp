// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — public adapters: GcdResult conversion + multivariate entries ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; tipos e helpers compartilhados vivem em gcd_detail.hpp (interno).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "core/polynomial/gcd_detail.hpp"

namespace algebra::detail::poly_ops {

// Turn an internal GcdOut into the public GcdResult. A *completed* gcd classifies
// by its value: a nonzero-constant (unit) gcd is Coprime, a nonconstant gcd is
// Common. A refusal maps its Refusal reason to the matching incomplete status, and
// its `value` is the neutral 1 (a degradation, NOT a coprimality proof).
auto to_public(GcdOut g) -> GcdResult {
    if (g.complete) {
        bool unit = g.value.size() == 1 && g.value.begin()->first.empty();
        return {unit ? GcdStatus::Coprime : GcdStatus::Common, std::move(g.value)};
    }
    GcdStatus st = g.reason == Refusal::Overflow ? GcdStatus::Overflow
                 : g.reason == Refusal::ResourceLimit ? GcdStatus::ResourceLimit
                 : GcdStatus::VerificationFailed;
    return {st, std::move(g.value)};
}

// Public, value-only adapter (the pre-existing signature). A refusal and a true
// coprime both surface as 1 here — that ambiguity is exactly what
// gcd_multivariate_checked exists to resolve.
auto gcd_multivariate(const CoefficientMap& a, const CoefficientMap& b)
    -> CoefficientMap {
    // Over-budget inputs are refused before any copy is made: the working set
    // for such a polynomial exceeds the budget, so building it (or the two
    // by-value copies the checked core needs) would peak far above the input.
    if (!within_budget(a) || !within_budget(b))
        return CoefficientMap{{{}, Rational{1}}};
    return gcd_checked_impl(a, b).value;
}

// Public, checked adapter (see the header): distinguishes a completed gcd from a
// budget/overflow/verification refusal.
auto gcd_multivariate_checked(const CoefficientMap& a, const CoefficientMap& b)
    -> GcdResult {
    if (!within_budget(a) || !within_budget(b))
        return to_public(make_refusal(Refusal::ResourceLimit));
    return to_public(gcd_checked_impl(a, b));
}

// GcdResult é DADO ("Dados != Função", 2026-12-11): as consultas vivem aqui, uma vez —
// corpo de método no header público seria emitido por cada TU que o inclui.
auto gcd_completed(const GcdResult& r) -> bool {
    return r.status == GcdStatus::Coprime || r.status == GcdStatus::Common;
}

auto gcd_is_coprime(const GcdResult& r) -> bool { return r.status == GcdStatus::Coprime; }

}  // namespace algebra::detail::poly_ops
