// Equality engine — Phase 1+2+3 acceptance tests.
//
// Covers the decision tables of the three implemented tiers:
//   Phase 1 — context/policies: structural Equal paths, the IEEE 754
//            exact-arithmetic gate (CT-02 vs CT-03), inconsistent-context
//            rejection (PL-04).
//   Phase 2 — domain analysis: original-domain guards, verified domain
//            witnesses proving SameDomain NotEqual (CT-09, CT-12, CT-19).
//   Phase 3 — polynomial tier: exact coefficient maps (EQ-05..10, EQ-27,
//            EQ-28, PL-02, PL-11), verified value witnesses, and graceful
//            degradation to Unknown out of the exact-arithmetic range.

#include <algebra/equality.hpp>
#include <algebra/numeric.hpp>
#include <algebra/parser.hpp>

#include <iostream>
#include <sstream>
#include <string>

namespace {

int g_failures = 0;

auto check(const char* label, bool ok, const std::string& info = "") -> void {
    if (!ok) {
        std::cerr << "FAIL: " << label << (info.empty() ? "" : " — " + info) << "\n";
        ++g_failures;
    } else {
        std::cout << "  ok: " << label << "\n";
    }
}

using namespace algebra;

// Parse both sides and run the query; report the result on pass/fail.
template <Numeric N>
auto expect(const char* label, EqualityStatus want, const char* a, const char* b,
            const EqualityContext& ctx = {}, const EqualityOptions& opts = {})
    -> void {
    auto ea = parse<N>(a);
    auto eb = parse<N>(b);
    auto r = check_equality(*ea, *eb, ctx, opts);
    auto info = std::string(a) + " vs " + b + " → " + std::string(to_string(r.status));
    if (r.method) info += " (" + std::string(to_string(*r.method)) + ")";
    if (!r.diagnostic.empty()) info += " [" + r.diagnostic + "]";
    check(label, r.status == want, info);
}

// Like expect, but also pins the proof method (only for decisive results).
template <Numeric N>
auto expect_method(const char* label, ProofMethod want, const char* a, const char* b,
                   const EqualityContext& ctx = {}, const EqualityOptions& opts = {})
    -> void {
    auto ea = parse<N>(a);
    auto eb = parse<N>(b);
    auto r = check_equality(*ea, *eb, ctx, opts);
    auto info = std::string(a) + " vs " + b + " → " + std::string(to_string(r.status));
    if (r.method) info += " (" + std::string(to_string(*r.method)) + ")";
    check(label, r.status != EqualityStatus::Unknown && r.method == want, info);
}

// Run the query and return the full result (for witness/condition inspection).
template <Numeric N>
auto run(const char* a, const char* b,
         const EqualityContext& ctx = {}, const EqualityOptions& opts = {})
    -> EqualityResult<N> {
    auto ea = parse<N>(a);
    auto eb = parse<N>(b);
    return check_equality(*ea, *eb, ctx, opts);
}

// Print a valuation witness, e.g. "{x = 1}".
auto print_witness(const std::optional<Valuation>* w) -> std::string {
    if (!w || !*w) return "(none)";
    std::string s = "{";
    for (const auto& [k, v] : w->value()) {
        std::ostringstream os;
        os << v;
        s += (s.size() > 1 ? ", " : "") + k + " = " + os.str();
    }
    return s + "}";
}

}  // namespace

int main() {
    using algebra::Constraint;
    using algebra::DomainPolicy;
    using algebra::ProofTier;

    std::cout << "Equality engine — Phase 1+2+3\n\n";

    // ── Structural tier ───────────────────────────────────────────────────
    std::cout << "Structural tier:\n";
    expect_method<int>("EQ-29 identical trees → Structural", ProofMethod::Structural,
                       "x^2+1", "x^2+1");
    expect_method<int>("identical call trees → Structural", ProofMethod::Structural,
                       "f(x+y)", "f(x+y)");

    // ── Canonical tier (exact arithmetic) ─────────────────────────────────
    std::cout << "\nCanonical tier (Exact):\n";
    expect_method<int>("EQ-01 x+y vs y+x", ProofMethod::Canonical, "x+y", "y+x");
    expect<int>("EQ-02 (x+y)+z vs x+(z+y)", EqualityStatus::Equal, "(x+y)+z", "x+(z+y)");
    expect<int>("EQ-03 x+0 vs x", EqualityStatus::Equal, "x+0", "x");
    expect<int>("EQ-04 x*1 vs x", EqualityStatus::Equal, "x*1", "x");
    // Phase 2 (PL-10): unregistered f ⇒ domain unresolved ⇒ Equal blocked.
    expect<int>("EQ-23 f(x+y) vs f(y+x), f unregistered → Unknown (PL-10)",
               EqualityStatus::Unknown, "f(x+y)", "f(y+x)");
    {
        EqualityContext ctx{};
        ctx.functions["f"] = {};   // pure, total (ArgDomain::Any)
        expect<int>("EQ-23 f(x+y) vs f(y+x), f registered total → Equal",
                    EqualityStatus::Equal, "f(x+y)", "f(y+x)", ctx);
    }
    expect<int>("double negation -(-x) vs x", EqualityStatus::Equal, "-(-x)", "x");
    expect<int>("mixed AC: 2*x + x*y vs x*y + 2*x", EqualityStatus::Equal,
               "2*x + x*y", "x*y + 2*x");
    expect<int>("triple product reorder x*y*z vs z*x*y", EqualityStatus::Equal,
               "x*y*z", "z*x*y");

    // PL-01 (light): deterministic re-run — same query, same status+method.
    {
        auto ea = parse<int>("x+y");
        auto eb = parse<int>("y+x");
        auto r1 = check_equality(*ea, *eb, EqualityContext{});
        auto r2 = check_equality(*ea, *eb, EqualityContext{});
        check("PL-01 re-run gives same status+method",
              r1.status == r2.status && r1.method == r2.method
                  && r1.context_id == r2.context_id);
    }

    // ── IEEE 754 gate (CT-02 vs CT-03) ────────────────────────────────────
    std::cout << "\nIEEE 754 canonical-tier gate:\n";
    {
        EqualityContext exact{};
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;

        expect<int>("CT-01 x+y vs y+x (Exact control)", EqualityStatus::Equal,
                    "x+y", "y+x", exact);
        expect<int>("CT-03 x+y vs y+x (IEEE754)", EqualityStatus::Unknown,
                    "x+y", "y+x", ieee);
        expect<int>("CT-02 assoc (Exact control)", EqualityStatus::Equal,
                    "(x+y)+z", "x+(y+z)", exact);
        expect<int>("CT-03 assoc (IEEE754)", EqualityStatus::Unknown,
                    "(x+y)+z", "x+(y+z)", ieee);

        // Identical trees remain Equal under IEEE 754 (same op order).
        expect_method<int>("identical trees still Structural under IEEE754",
                           ProofMethod::Structural, "x+y", "x+y", ieee);

        auto ieee_diag = check_equality(*parse<int>("x+y"), *parse<int>("y+x"), ieee);
        check("IEEE754 Unknown carries gating diagnostic",
              ieee_diag.status == EqualityStatus::Unknown
                  && ieee_diag.diagnostic.find("IEEE 754") != std::string::npos,
              ieee_diag.diagnostic);
    }

    // ── Polynomial tier (Phase 3) ────────────────────────────────────────
    std::cout << "\nPolynomial tier (Phase 3):\n";

    // Equal: distinct syntactic forms, identical exact coefficient maps.
    expect_method<int>("EQ-05 x*x vs x^2", ProofMethod::Polynomial, "x*x", "x^2");
    expect_method<int>("EQ-06 (x+1)^2 vs x^2+2*x+1", ProofMethod::Polynomial,
                       "(x+1)^2", "x^2+2*x+1");
    expect_method<int>("EQ-07 (x+y)*(x-y) vs x^2-y^2", ProofMethod::Polynomial,
                       "(x+y)*(x-y)", "x^2-y^2");
    expect_method<int>("EQ-08 2*x+3*x vs 5*x", ProofMethod::Polynomial,
                       "2*x+3*x", "5*x");
    expect_method<int>("EQ-27 x*(y+z) vs x*y+x*z", ProofMethod::Polynomial,
                       "x*(y+z)", "x*y+x*z");
    expect_method<int>("EQ-28 x^0 vs 1 (0^0 := 1 convention)", ProofMethod::Polynomial,
                       "x^0", "1");
    expect_method<int>("like terms: x+x vs 2*x", ProofMethod::Polynomial,
                       "x+x", "2*x");
    expect_method<Rational>("Div by constant: 1/2*x vs x*1/2",
                            ProofMethod::Polynomial, "1/2*x", "x*1/2");
    expect_method<Rational>("PL-11 1/3+1/6 vs 1/2 (exact rational values)",
                            ProofMethod::Polynomial, "1/3+1/6", "1/2");
    expect_method<Real>("Real coercion: 2.5*x vs 5/2*x", ProofMethod::Polynomial,
                        "2.5*x", "5/2*x");

    // NotEqual: distinct maps, certified by a verified value witness.
    {
        auto r = run<int>("x^2+1", "x^2+2");
        check("EQ-09 x^2+1 vs x^2+2 → NotEqual (Polynomial)",
              r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Polynomial,
              print_witness(&r.counterexample));
        check("EQ-09 carries a witness valuation", r.counterexample.has_value(),
              print_witness(&r.counterexample));
    }
    {
        auto r = run<int>("x^2", "x");
        check("EQ-10 x^2 vs x → NotEqual (Polynomial)",
              r.status == EqualityStatus::NotEqual && r.method == ProofMethod::Polynomial,
              print_witness(&r.counterexample));
        check("EQ-10 witness is not a root of the difference (x^2 - x)",
              r.counterexample
                  && r.counterexample->at("x") != Rational{0}
                  && r.counterexample->at("x") != Rational{1},
              print_witness(&r.counterexample));
    }
    expect<int>("distinct free variables: x+y vs x+z → NotEqual",
               EqualityStatus::NotEqual, "x+y", "x+z");
    expect<int>("multivariate: x^2*y vs x*y^2 → NotEqual",
               EqualityStatus::NotEqual, "x^2*y", "x*y^2");
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        auto r = run<int>("x^2", "x", ctx);
        check("EQ-10 under x>0: witness respects the context (x > 0)",
              r.status == EqualityStatus::NotEqual && r.counterexample
                  && r.counterexample->at("x") > Rational{0},
              print_witness(&r.counterexample));
    }

    // Tier is an upper bound (PL-02): disabling it turns proofs into Unknown,
    // never into an incorrect result.
    {
        EqualityOptions canonical_only{.max_tier = ProofTier::Canonical};
        expect<int>("PL-02 EQ-09 at Canonical tier → Unknown",
                   EqualityStatus::Unknown, "x^2+1", "x^2+2", {}, canonical_only);
        expect<int>("PL-02 EQ-10 at Canonical tier → Unknown",
                   EqualityStatus::Unknown, "x^2", "x", {}, canonical_only);
        expect<int>("PL-02 EQ-05 at Canonical tier → Unknown",
                   EqualityStatus::Unknown, "x*x", "x^2", {}, canonical_only);
    }

    // Graceful degradation: out-of-range exact arithmetic → Unknown, never a
    // false disproof.
    expect<int>("huge degree: x^100000 vs x^99999 → Unknown",
               EqualityStatus::Unknown, "x^100000", "x^99999");
    expect<Rational>("coefficient overflow: x^2*10^18*10^18 vs 0 → Unknown",
                    EqualityStatus::Unknown,
                    "x^2*1000000000000000000*1000000000000000000", "0");

    // ── Tier boundary: honest Unknown ─────────────────────────────────────
    std::cout << "\nTier boundary (honest Unknown):\n";
    expect<int>("EQ-24 f(x) vs g(x) — uninterpreted, distinct",
               EqualityStatus::Unknown, "f(x)", "g(x)");
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        // CommonDomain skips the domain witness (x=0), so the query reaches
        // the polynomial tier — and 1/x is outside the polynomial grammar.
        expect<int>("outside the polynomial grammar: 1/x vs 1, CommonDomain → Unknown (Phase 4)",
                   EqualityStatus::Unknown, "1/x", "1", {}, common);
    }
    expect<int>("functions: x*sqrt(x) vs x^(3/2) → Unknown (Phase 4/5)",
               EqualityStatus::Unknown, "x*sqrt(x)", "x^(3/2)");

    // Domain policies: Phase 2 decides SameDomain via domain witness (CT-09);
    // CommonDomain still needs the value tier (Phase 4).
    {
        EqualityOptions same{};                          // SameDomain (default)
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        expect<int>("(x^2-1)/(x-1) vs x+1 — SameDomain → NotEqual (CT-09)",
                    EqualityStatus::NotEqual, "(x^2-1)/(x-1)", "x+1", {}, same);
        expect<int>("(x^2-1)/(x-1) vs x+1 — CommonDomain → Unknown (value tier)",
                    EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", {}, common);
    }

    // StructuralOnly tier: canonical reordering refused.
    {
        EqualityOptions structural_only{.max_tier = ProofTier::StructuralOnly};
        expect<int>("StructuralOnly: x+y vs y+x → Unknown",
                    EqualityStatus::Unknown, "x+y", "y+x", {}, structural_only);
    }

    // ── Domain analysis (Phase 2) ───────────────────────────────────────────
    std::cout << "\nDomain analysis (Phase 2):\n";

    // CT-09: the cancellation hole at x=1 is a SameDomain disproof.
    {
        auto r = run<int>("(x^2-1)/(x-1)", "x+1");
        check("CT-09 (x^2-1)/(x-1) vs x+1 → NotEqual (DomainWitness)",
              r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
              print_witness(&r.counterexample));
        check("CT-09 witness is x = 1",
              r.counterexample && r.counterexample->at("x") == Rational{1},
              print_witness(&r.counterexample));
        check("CT-09 notes which side is undefined",
              !r.domain_note.empty() && r.domain_note.find("left undefined") != std::string::npos,
              r.domain_note);
    }

    // CT-12: x/x vs 1 — the left is undefined at x=0.
    {
        auto r = run<int>("x/x", "1");
        check("CT-12 x/x vs 1 → NotEqual, witness x = 0",
              r.status == EqualityStatus::NotEqual && r.counterexample
                  && r.counterexample->at("x") == Rational{0},
              print_witness(&r.counterexample));
    }

    // PL-08: the same witness is NOT a common-domain value witness.
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        expect<int>("PL-08 x/x vs 1, CommonDomain → Unknown (not a value witness)",
                    EqualityStatus::Unknown, "x/x", "1", {}, common);
    }

    // CT-19 / log canary: log(x*y) is defined at x=y=-1, log(x)+log(y) is not.
    {
        EqualityContext ctx{};
        ctx.functions["log"] = FunctionSemantics{true, ArgDomain::Positive};
        auto r = run<int>("log(x*y)", "log(x)+log(y)", ctx);
        check("CT-19 log(x*y) vs log(x)+log(y) → NotEqual",
              r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
              print_witness(&r.counterexample));
        // Any all-negative witness disproves it; assert the property, not the
        // specific grid point the search happens to find first.
        check("CT-19 witness has x < 0 and y < 0",
              r.counterexample && r.counterexample->at("x") < Rational{0}
                  && r.counterexample->at("y") < Rational{0},
              print_witness(&r.counterexample));
    }

    // CT-10: common-domain equality needs a value proof (rational tier, later).
    {
        EqualityOptions common{.domain_policy = DomainPolicy::CommonDomain};
        expect<int>("CT-10 (x^2-1)/(x-1) vs x+1, CommonDomain → Unknown (no value tier yet)",
                    EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", {}, common);
    }

    // CT-11: the context assumption x != 1 removes the hole; value tier still missing.
    {
        EqualityContext ctx{};
        ctx.assumptions.emplace_back(GuardKind::NonZero, parse<Rational>("x-1"));
        expect<int>("CT-11 (x^2-1)/(x-1) vs x+1, x!=1 in context → Unknown (value tier)",
                    EqualityStatus::Unknown, "(x^2-1)/(x-1)", "x+1", ctx);
        // 1/(x-1) vs 1: witness x=1 must be rejected by the universe filter.
        expect<int>("CT-11 1/(x-1) vs 1, x!=1 in context → Unknown",
                    EqualityStatus::Unknown, "1/(x-1)", "1", ctx);
    }

    // CT-13: x nonzero in context; value equality still unproved in Phase 2.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::NonZero};
        expect<int>("CT-13 x/x vs 1, x!=0 in context → Unknown (value tier)",
                    EqualityStatus::Unknown, "x/x", "1", ctx);
        // x=0 is excluded from the universe: no domain witness, no NotEqual.
        check("CT-13 never NotEqual under x!=0",
              run<int>("x/x", "1", ctx).status != EqualityStatus::NotEqual);
    }

    // CT-20: identical sqrt trees remain Equal (structural), sqrt registered.
    {
        EqualityContext ctx{};
        ctx.functions["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
        expect_method<int>("CT-20 sqrt(x) vs sqrt(x) → Structural",
                           ProofMethod::Structural, "sqrt(x)", "sqrt(x)", ctx);
    }

    // Identical guard sets ⇒ SameDomain Equal even with domain restrictions.
    {
        EqualityContext ctx{};
        ctx.functions["sqrt"] = FunctionSemantics{true, ArgDomain::NonNegative};
        expect<int>("sqrt(x)+1 vs 1+sqrt(x) (identical guards) → Equal",
                    EqualityStatus::Equal, "sqrt(x)+1", "1+sqrt(x)", ctx);
    }

    // Different variables: 1/x vs 1/y really do differ as partial functions.
    {
        auto r = run<int>("1/x", "1/y");
        check("1/x vs 1/y → NotEqual, witness x=0 with y != 0",
              r.status == EqualityStatus::NotEqual && r.counterexample
                  && r.counterexample->at("x") == Rational{0}
                  && r.counterexample->at("y") != Rational{0},
              print_witness(&r.counterexample));
    }

    // Incompleteness: 1/x^2 and x^-2 have the same domain, but we cannot prove
    // NonZero(x^2) ⇔ NonZero(x) — no witness exists, so Unknown (not Equal).
    expect<int>("1/x^2 vs x^-2 → Unknown (domains equivalent but unproven)",
               EqualityStatus::Unknown, "1/x^2", "x^-2");

    // Degenerate: 1/0 is undefined everywhere.
    {
        auto r = run<int>("1/0", "1");
        check("1/0 vs 1 → NotEqual (empty domain)",
              r.status == EqualityStatus::NotEqual && r.method == ProofMethod::DomainWitness,
              print_witness(&r.counterexample));
    }

    // Witnesses must respect the context universe.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        expect<int>("1/x vs x+1, x>0 → Unknown (witness x=0 excluded by universe)",
                    EqualityStatus::Unknown, "1/x", "x+1", ctx);
    }

    // guard_implied_by_context unit checks.
    {
        EqualityContext ctx{};
        ctx.symbols["x"] = {Constraint::Positive};
        DomainGuard nz_x{GuardKind::NonZero, parse<Rational>("x")};
        DomainGuard nn_x{GuardKind::NonNegative, parse<Rational>("x")};
        DomainGuard p_x{GuardKind::Positive, parse<Rational>("x")};
        DomainGuard nz_y{GuardKind::NonZero, parse<Rational>("y")};
        DomainGuard nz_xm1{GuardKind::NonZero, parse<Rational>("x-1")};

        check("implied: NonZero(x) by Positive(x)", guard_implied_by_context(nz_x, ctx));
        check("implied: NonNegative(x) by Positive(x)", guard_implied_by_context(nn_x, ctx));

        EqualityContext ctx_nn{};
        ctx_nn.symbols["x"] = {Constraint::NonNegative};
        check("not implied: Positive(x) by NonNegative(x)", !guard_implied_by_context(p_x, ctx_nn));
        check("not implied: NonZero(y) by Positive(x)", !guard_implied_by_context(nz_y, ctx));

        EqualityContext rich = ctx;
        rich.assumptions.push_back(nz_xm1);
        check("implied: NonZero(x-1) by matching rich assumption",
              guard_implied_by_context(nz_xm1, rich));
    }

    // ── Context consistency (PL-04) ───────────────────────────────────────
    std::cout << "\nContext consistency (PL-04):\n";
    {
        EqualityContext pos_neg{};
        pos_neg.symbols["x"] = {Constraint::Positive, Constraint::Negative};
        expect<int>("x: Positive∧Negative → rejected",
                    EqualityStatus::Unknown, "x+y", "y+x", pos_neg);

        EqualityContext nn_neg{};
        nn_neg.symbols["x"] = {Constraint::NonNegative, Constraint::Negative};
        expect<int>("x: NonNegative∧Negative → rejected",
                    EqualityStatus::Unknown, "x+y", "y+x", nn_neg);

        EqualityContext nz_zero{};
        nz_zero.symbols["x"] = {Constraint::NonZero, Constraint::Zero};
        expect<int>("x: NonZero∧Zero → rejected",
                    EqualityStatus::Unknown, "x+y", "y+x", nz_zero);

        // Inconsistency wins even over structural identity.
        expect<int>("inconsistent ctx beats structural identity",
                    EqualityStatus::Unknown, "x+1", "x+1", pos_neg);

        // Redundant (implied) constraints are consistent, not contradictory.
        EqualityContext redundant{};
        redundant.symbols["x"] = {Constraint::Positive, Constraint::NonNegative,
                                  Constraint::NonZero};
        expect<int>("Positive∧NonNegative∧NonZero is consistent",
                    EqualityStatus::Equal, "x+y", "y+x", redundant);
    }

    // validate() unit checks.
    {
        check("validate: empty context consistent", EqualityContext{}.validate().empty());

        EqualityContext bad{};
        bad.symbols["x"] = {Constraint::Positive, Constraint::Negative};
        auto msg = bad.validate();
        check("validate: names the offending symbol",
              !msg.empty() && msg.find("x") != std::string::npos, msg);

        // context_id: deterministic and sensitive to assumptions.
        EqualityContext c1{};
        EqualityContext c2 = c1;
        check("context_id: deterministic", c1.id() == c2.id());
        c2.symbols["x"] = {Constraint::Positive};
        check("context_id: changes with assumptions", c1.id() != c2.id());
    }

    // ── Other numeric types ───────────────────────────────────────────────
    std::cout << "\nOther numeric types:\n";
    expect<Rational>("Rational AC: (1/2)*x vs x*(1/2)", EqualityStatus::Equal,
                     "(1/2)*x", "x*(1/2)");
    expect<Real>("Real AC (Exact): 2.5*x vs x*2.5", EqualityStatus::Equal,
                 "2.5*x", "x*2.5");
    {
        EqualityContext ieee;
        ieee.arithmetic = ArithmeticSemantics::IEEE754;
        expect<Real>("Real AC (IEEE754) → Unknown", EqualityStatus::Unknown,
                     "2.5*x", "x*2.5", ieee);
    }

    // ── equals() convenience wrapper ──────────────────────────────────────
    std::cout << "\nequals() wrapper:\n";
    {
        auto ea = parse<int>("x+y");
        auto eb = parse<int>("y+x");
        auto r = equals(*ea, *eb);
        check("equals: default context gives Canonical Equal",
              r.status == EqualityStatus::Equal && r.method == ProofMethod::Canonical);
    }

    std::cout << (g_failures == 0 ? "\nAll equality tests passed.\n"
                                  : "\nEQUALITY FAILURES: " + std::to_string(g_failures) + "\n");
    return g_failures == 0 ? 0 : 1;
}
