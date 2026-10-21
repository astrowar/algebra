// ── Definitions for <algebra/proof_verify.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/proof/proof_verify.hpp>

#include <algorithm>
#include <string>

namespace algebra {

auto verify_result(const EqualityResult& r, const Expr& a,
                   const Expr& b,
                   const EqualityContext& ctx ,
                   const EqualityOptions& opts )
    -> VerificationReport {
    if (!r.certificate)
        return {VerifyStatus::Unsupported,
                "result carries no certificate (non-decisive, or evidence mode Off)"};
    return verify_certificate(*r.certificate, a, b, ctx, opts);
}
}  // namespace algebra
