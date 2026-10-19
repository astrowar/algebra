// Equality tests — Canonical tier section (Exact) and the IEEE 754
// exact-arithmetic gate (CT-01..04: Exact vs IEEE754 for commutativity + associativity).
#include "equality_framework.hpp"

#include <iostream>

namespace eq_tests {

auto run_canonical() -> void {
    using namespace algebra;

    std::cout << "\nCanonical tier (Exact):\n";
    test::expect_method("EQ-01 x+y vs y+x", ProofMethod::Canonical, "x+y", "y+x");
    test::expect("EQ-02 (x+y)+z vs x+(z+y)", EqualityStatus::Equal, "(x+y)+z", "x+(z+y)");
    test::expect("EQ-03 x+0 vs x", EqualityStatus::Equal, "x+0", "x");
    test::expect("EQ-04 x*1 vs x", EqualityStatus::Equal, "x*1", "x");
    // Phase 2 (PL-10): unregistered f ⇒ domain unresolved ⇒ Equal blocked.
    test::expect("EQ-23 f(x+y) vs f(y+x), f unregistered → Unknown (PL-10)",
                      EqualityStatus::Unknown, "f(x+y)", "f(y+x)");
    {
        EqualityContext ctx{};
        ctx.functions["f"] = {};   // pure, total (ArgDomain::Any)
        test::expect("EQ-23 f(x+y) vs f(y+x), f registered total → Equal",
                          EqualityStatus::Equal, "f(x+y)", "f(y+x)", ctx);
    }
    test::expect("double negation -(-x) vs x", EqualityStatus::Equal, "-(-x)", "x");
    test::expect("mixed AC: 2*x + x*y vs x*y + 2*x", EqualityStatus::Equal,
                      "2*x + x*y", "x*y + 2*x");
    test::expect("triple product reorder x*y*z vs z*x*y", EqualityStatus::Equal,
                      "x*y*z", "z*x*y");

    // PL-01 (light): deterministic re-run — same query, same status+method.
    {
        auto ea = parse("x+y");
        auto eb = parse("y+x");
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

        test::expect("CT-01 x+y vs y+x (Exact control)", EqualityStatus::Equal,
                          "x+y", "y+x", exact);
        test::expect("CT-02 x+y vs y+x (IEEE754)", EqualityStatus::Unknown,
                          "x+y", "y+x", ieee);
        test::expect("CT-03 (x+y)+z vs x+(y+z) (Exact control)", EqualityStatus::Equal,
                          "(x+y)+z", "x+(y+z)", exact);
        test::expect("CT-04 (x+y)+z vs x+(y+z) (IEEE754)", EqualityStatus::Unknown,
                          "(x+y)+z", "x+(y+z)", ieee);

        // Identical trees remain Equal under IEEE 754 (same op order).
        test::expect_method("identical trees still Structural under IEEE754",
                                 ProofMethod::Structural, "x+y", "x+y", ieee);

        auto ieee_diag = check_equality(*parse("x+y"), *parse("y+x"), ieee);
        test::check("IEEE754 Unknown carries gating diagnostic",
                    ieee_diag.status == EqualityStatus::Unknown
                        && ieee_diag.diagnostic.find("IEEE 754") != std::string::npos,
                    ieee_diag.diagnostic);
    }
}

}  // namespace eq_tests
