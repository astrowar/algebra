#pragma once
// Shared harness for the Phase 6 adversarial sections
// (equality_adversarial_*_tests.cpp), per the adversarial proof /
// certificate / budget specification. A Query owns the parsed sides, the
// context/options it ran under, and the result it produced. Verification
// always takes the query and trusted context/policies FROM THE CALLER —
// the certificate is never asked to supply its own binding.
#include "equality_framework.hpp"

#include <memory>
#include <string>

namespace adv {
using namespace algebra;
using detail::polynomial::Monomial;

struct Query {
    std::unique_ptr<Expr> a;
    std::unique_ptr<Expr> b;
    EqualityContext ctx;
    EqualityOptions opts;
    EqualityResult r;

    Query(const char* sa, const char* sb, EqualityContext c = {},
          EqualityOptions o = {})
        : a(parse(sa)), b(parse(sb)), ctx(std::move(c)), opts(o),
          r(check_equality(*a, *b, ctx, opts)) {}
};

// Verify the query's own certificate under the query's own bindings.
inline auto verify_own(const Query& q) -> VerificationReport {
    return verify_result(q.r, *q.a, *q.b, q.ctx, q.opts);
}

// Verify the query's own certificate under caller-supplied bindings
// (context / policy change tests — TAM-05..09, CP-*).
inline auto verify_as(const Query& q, const EqualityContext& ctx,
                      const EqualityOptions& opts) -> VerificationReport {
    return verify_result(q.r, *q.a, *q.b, ctx, opts);
}

// Verify a (possibly tampered) certificate against the query's sides and
// the query's bindings.
inline auto verify_cert(const Certificate& c, const Query& q) -> VerificationReport {
    return verify_certificate(c, *q.a, *q.b, q.ctx, q.opts);
}

// Move the certificate out of a result. EqualityResult is move-only (the
// certificate owns expressions): one move per result — a tamper block that
// needs a second copy must use a fresh Query.
inline auto take_cert(Query& q) -> Certificate {
    return std::move(*q.r.certificate);
}

}  // namespace adv
