#pragma once
// ── Equality engine — independent certificate checker (Phase 6D) ────────────
// verify_certificate replays a Certificate against the ORIGINAL query using
// a deliberately small trusted base (§7.2): structural tree comparison, the
// canonicalizer primitive, exact polynomial/rational re-extraction, exact
// rational re-evaluation of witnesses, and direct re-checking of the
// context. It never re-runs the decision pipeline and never trusts the
// recorded conclusion — every claim is re-derived and compared.
//
// Outcomes are three distinct states (§7.1) that must not be merged:
//   Verified    the recorded evidence re-derives and supports the claim
//   Rejected    a supported certificate fails checking (tampered evidence,
//               wrong query, arithmetic that does not re-derive)
//   Unsupported the checker cannot judge: unknown schema/semantics version,
//               or the evidence kind has no checker yet — never conflated
//               with Rejected (RB-14), and never with Verified
//
// The checker's own extraction uses the QUERY's limits: a certificate is
// verified under the same resource contract that produced it.

#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality_detail.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational.hpp>

#include <algorithm>
#include <string>

namespace algebra {
// Re-derive the certificate's evidence from the original query and check
// the claim. `ctx` and `opts` must be the context and options the query ran
// under (the limits bound the re-extraction exactly as they did then).
[[nodiscard]] auto verify_certificate(const Certificate& c, const Expr& a,
                                      const Expr& b,
                                      const EqualityContext& ctx,
                                      const EqualityOptions& opts)
    -> VerificationReport;

// Convenience: verify a result's own certificate against the original query.
// `ctx`/`opts` must match what produced the result.
[[nodiscard]] auto verify_result(const EqualityResult& r, const Expr& a,
                                 const Expr& b,
                                 const EqualityContext& ctx = {},
                                 const EqualityOptions& opts = {})
    -> VerificationReport;

}  // namespace algebra
