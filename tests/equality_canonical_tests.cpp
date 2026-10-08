// Equality tests — Canonical tier section (Exact) and the IEEE 754
// exact-arithmetic gate (CT-02 vs CT-03).
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_canonical() -> void {
    using namespace algebra;

    std::cout << "\nCanonical tier (Exact):\n";
    test::expect_method<int>("EQ-01 x+y vs y+x", ProofMethod::Canonical, "x+y", "y+x");
    test::expect<int>("EQ-02 (x+y)+z vs x+(z+y)", EqualityStatus::Equal, "(x+y)+z", "x+(z+y)");
    test::expect<int>("EQ-03 x+0 vs x", EqualityStatus::Equal, "x+0", "x");
    test::expect<int>("EQ-04 x*1 vs x", EqualityStatus::Equal, "x*1", "x");
    // Phase 2 (PL-10): unregistered f ⇒ domain unresolved ⇒ Equal blocked.
    test::expect<int>("EQ-23 f(x+y) vs f(y+x), f unregistered → Unknown (PL-10)",
                      EqualityStatus::Unknown, "f(x+y)", "f(y+x)");
    {
        EqualityContext ctx{};
        ctx.functions["f"] = {};   // pure, total (ArgDomain::Any)
        test::expect<int>("EQ-23 f(x+y) vs f(y+x), f registered total → Equal",
                          EqualityStatus::Equal, "f(x+y)", "f(y+x)", ctx);
    }
    test::expect<int>("double negation -(-x) vs x", EqualityStatus::Equal, "-(-x)", "x");
    test::expect<int>("mixed AC: 2*x + x*y vs x*y + 2*x", EqualityStatus::Equal,
                      "2*x + x*y", "x*y + 2*x");
    test::expect<int>("triple product reorder x*y*z vs z*x*y", EqualityStatus::Equal,
                      "x*y*z", "z*x*y");

    // PL-01 (light): deterministic re-run — same query, same status+method.
    {
        auto ea = parse<int>("x+y");
        auto eb = parse<int>("y+x");
        auto r1 = check_equality(*ea, *eb, EqualityContext{});
        auto r2 = check_equality(*ea, *eb, EqualityContext{});
        test::check("PL-01 re-run gives same status+method",
                    r1.status == r2.status && r1.method == r2.method
                        && r1.context_id == r2.context_id);
    }

    std::cout << "\nIEEE 754 canonical-tier gate:\n";
    {
        EqualityContext exact{};
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;

        test::expect<int>("CT-01 x+y vs y+x (Exact control)", EqualityStatus::Equal,
                          "x+y", "y+x", exact);
        test::expect<int>("CT-03 x+y vs y+x (IEEE754)", EqualityStatus::Unknown,
                          "x+y", "y+x", ieee);
        test::expect<int>("CT-02 assoc (Exact control)", EqualityStatus::Equal,
                          "(x+y)+z", "x+(y+z)", exact);
        test::expect<int>("CT-03 assoc (IEEE754)", EqualityStatus::Unknown,
                          "(x+y)+z", "x+(y+z)", ieee);

        // Identical trees remain Equal under IEEE 754 (same op order).
        test::expect_method<int>("identical trees still Structural under IEEE754",
                                 ProofMethod::Structural, "x+y", "x+y", ieee);

        auto ieee_diag = check_equality(*parse<int>("x+y"), *parse<int>("y+x"), ieee);
        test::check("IEEE754 Unknown carries gating diagnostic",
                    ieee_diag.status == EqualityStatus::Unknown
                        && ieee_diag.diagnostic.find("IEEE 754") != std::string::npos,
                    ieee_diag.diagnostic);
    }
}

}  // namespace eq_tests
