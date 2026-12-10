// Expression tests — the blueprint's acceptance table (§8 of the external
// CTRS/induction blueprint), migrated row by row into this tree's verdicts
// (DESIGN §3): PROVED→Equal, DISPROVED→NotEqual, UNKNOWN→Unknown, and rows
// whose domain needs full ℕ/ℤ quantification or family mechanics are DEFERRED
// with their reason — never silently dropped, never downgraded to pass.
#include "expression_framework.hpp"

#include <algebra/equality/equality_check.hpp>
#include <algebra/rules/axioms.hpp>
#include <algebra/rules/axiom_eval.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {
using namespace algebra;

// Zero bundle: f(x)=x·f(x−1) ∀x>0 + knot f(0)=0 ⇒ every literal folds to 0.
auto mk_zero_bundle() -> std::optional<FunctionAxioms> {
    std::vector<Axiom> set;
    if (auto a = make_axiom_from_text("A1", "f(x)", "x*f(x - 1)", "x > 0"))
        set.push_back(std::move(*a));
    if (auto a = make_axiom_from_text("A2", "f(0)", "0", "True"))
        set.push_back(std::move(*a));
    return declare_axioms("f", std::move(set));
}

// Gamma-shaped bundle: same recurrence + knot f(0)=1 ⇒ f(5)=120 (the ℤ⁺-
// consistent pair; over ℝ it would contradict — DESIGN §5.1).
auto mk_gamma_bundle() -> std::optional<FunctionAxioms> {
    std::vector<Axiom> set;
    if (auto a = make_axiom_from_text("B1", "f(x)", "x*f(x - 1)", "x > 0"))
        set.push_back(std::move(*a));
    if (auto a = make_axiom_from_text("B2", "f(0)", "1", "True"))
        set.push_back(std::move(*a));
    return declare_axioms("f", std::move(set));
}
} // namespace

auto run_axiom_blueprint() -> void {
    using namespace algebra;
    std::cout << "\n== Blueprint acceptance table (AXM-B, Batch C) ==\n";

    auto zero_ctx = [] {
        EqualityContext c;
        if (auto fa = mk_zero_bundle()) c.axioms.push_back(std::move(*fa));
        return c;
    };
    auto gamma_ctx = [] {
        EqualityContext c;
        if (auto fa = mk_gamma_bundle()) c.axioms.push_back(std::move(*fa));
        return c;
    };

    // B01 — PROVED: f(10)=0 under the zero bundle.
    {
        auto r = check_equality(*parse("f(10)"), *parse("0"), zero_ctx());
        test::check("AXM-B01 f(10)=0 → Equal (PROVED path)",
                    r.status == EqualityStatus::Equal);
    }
    // B02 — PROVED at scale: f(100)=0 resolves within budget (no blow-up).
    {
        auto r = check_equality(*parse("f(100)"), *parse("0"), zero_ctx());
        test::check("AXM-B02 f(100)=0 → Equal within budget",
                    r.status == EqualityStatus::Equal);
    }
    // B03 — PROVED value: f(5)=120 under the gamma-shaped bundle.
    {
        auto r = check_equality(*parse("f(5)"), *parse("120"), gamma_ctx());
        test::check("AXM-B03 f(5)=120 → Equal (knot-closed value)",
                    r.status == EqualityStatus::Equal);
    }
    // B04 — DISPROVED: f(2)=1 refuted via the folded value witness.
    {
        auto r = check_equality(*parse("f(2)"), *parse("1"), zero_ctx());
        test::check("AXM-B04 f(2)=1 → NotEqual (DISPROVED path)",
                    r.status == EqualityStatus::NotEqual);
    }
    // B05/B06 — UNKNOWN: arguments outside the literal recorte stay Unknown.
    {
        auto r1 = check_equality(*parse("f(-1)"), *parse("0"), zero_ctx());
        auto r2 = check_equality(*parse("f(0.5)"), *parse("0"), zero_ctx());
        test::check("AXM-B05/06 f(-1)/f(0.5) → Unknown (recusa honesta)",
                    r1.status == EqualityStatus::Unknown
                    && r2.status == EqualityStatus::Unknown);
    }
    // B07 — UNKNOWN (§5.2): symbolic self-relation proves nothing new here.
    {
        auto r = check_equality(*parse("f(x)"), *parse("x*f(x - 1)"), gamma_ctx());
        test::check("AXM-B07 symbolic f(x)=x*f(x-1) → Unknown (§5.2 gate)",
                    r.status == EqualityStatus::Unknown);
    }
    // B08 — Design boundary (§5.1/6a): an ALL-DOMAIN recurrence descends past
    // its knot into f(-1) — the literal scope wall refuses the WHOLE evaluation
    // (a partially unfolded product is never a value); the knot-closed bundle
    // terminates instead. Both verdicts pinned.
    {
        std::vector<Axiom> open_set;
        if (auto a = make_axiom_from_text("C1", "f(x)", "x*f(x - 1)", "True"))
            open_set.push_back(std::move(*a));
        auto open_f = declare_axioms("f", std::move(open_set));
        bool ok = false;
        std::string detail = "bundle refused";
        if (open_f) {
            auto descended = eval_recurrence(*open_f, *parse("1"));
            auto fa_z = mk_gamma_bundle();   // knot-closed twin: terminates at f(0)
            auto closed  = fa_z ? eval_recurrence(*fa_z, *parse("1"))
                                : AxiomEvalResult{};
            ok = descended.status == AxiomEvalStatus::OutOfDomain
              && !descended.value
              && closed.status == AxiomEvalStatus::Value && closed.value
              && closed.value->print() == "1";   // 1·f(0) = 1·1
            detail = descended.reason;
        }
        test::check("AXM-B08 all-domain descent refuses; knot-closed terminates",
                    ok, detail);
    }
    // B09 — RESOURCE_LIMIT maps to ResourceLimit, never a value: a huge
    // literal exhausts the firing budget honestly.
    {
        auto fa = mk_gamma_bundle();
        bool ok = fa && eval_recurrence(*fa, *parse("1000000"),
                                        AxiomEvalBudget{64, 200}).status
                  == AxiomEvalStatus::ResourceLimit;
        test::check("AXM-B09 oversized literal → ResourceLimit (never a claim)", ok);
    }

    // Rows whose semantics need machinery this tree registers as future work —
    // deferred WITH the reason, per the house contract (never silently dropped).
    test::defer("AXM-B10 ∀n∈ℕ₀, f(n)=0 proved for ALL n",
                "Batch D membership (n ∈ Nat) + 6b induction engine — research tier");
    test::defer("AXM-B11 additivity ⊬ linearity without continuity (§5.3)",
                "family mechanics (non-unary lhs f(x+y)) registered in Future Work");
    test::defer("AXM-B12 parity reflection f(−x)=f(x) derived from axioms",
                "define_function covers declared parity today; axiom-derived families pending");
    test::defer("AXM-B13 periodicity f(x+2π)=f(x) argument reduction",
                "family mechanics registered in Future Work (PLANO §6 pós-plano)");
    test::defer("AXM-B14 Γ identification from recurrence + f(0)=1",
                "needs a real Gamma (TODO_CAPACIDAD §4); Unknown until then (§5.2)");
    test::defer("AXM-B15 symbolic induction ∀n proofs / e-graph saturation",
                "rejected permanently (PLANO_FUNCOES_IMPLICITAS §5) — not deferred work");
}

} // namespace expr_tests