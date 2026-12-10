// Expression tests — Batch C: the axiom bundles inside EqualityContext as
// PREMISSSES (AXM-C series). Literal calls fold through the declared recurrences
// before the tiers run; symbolic calls keep answering an honest Unknown, and a
// context without bundles behaves exactly as before (zero behaviour change).
#include "expression_framework.hpp"

#include <algebra/equality/equality_check.hpp>
#include <algebra/rules/axioms.hpp>

#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace expr_tests {

namespace {
// f(x)=x·f(x−1) ∀x>0 + knot f(0)=0 — every literal folds to 0 (the blueprint's
// f(10)=0 → PROVED row of DESIGN §8).
auto mk_zero_bundle() -> std::optional<algebra::FunctionAxioms> {
    using namespace algebra;
    std::vector<Axiom> set;
    if (auto a = make_axiom_from_text("A1", "f(x)", "x*f(x - 1)", "x > 0"))
        set.push_back(std::move(*a));
    if (auto a = make_axiom_from_text("A2", "f(0)", "0", "True"))
        set.push_back(std::move(*a));
    return declare_axioms("f", std::move(set));
}
} // namespace

auto run_axiom_equality() -> void {
    using namespace algebra;
    std::cout << "\n== Axioms in the equality engine (AXM-C, Batch C) ==\n";

    // AXM-C01: check_equality(f(10), 0, ctx{axioms}) == Equal, and the trace
    // carries the premiss events referencing A1/A2 (Detailed mode).
    {
        auto fa = mk_zero_bundle();
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            EqualityContext ctx;
            ctx.axioms.push_back(std::move(*fa));
            EqualityOptions opt;
            opt.evidence_mode = EvidenceMode::Detailed;
            auto r = check_equality(*parse("f(10)"), *parse("0"), ctx, opt);
            bool seen_premiss = false;
            for (const auto& ev : r.trace.events)
                if (ev.kind == TraceStepKind::AxiomPremiss && ev.note.find("A1") != std::string::npos)
                    seen_premiss = true;
            ok = r.status == EqualityStatus::Equal && seen_premiss
              && r.explanation.summary.find("axiom premisses") != std::string::npos;
            detail = r.explanation.summary;
        }
        test::check("AXM-C01 f(10)=0 proves Equal with A1/A2 in the trace", ok, detail);
    }

    // AXM-C02: the DISPROVED path — f(2)=1 refutes decisively (the folded value
    // reaches the verified-witness machinery like any other constant mismatch).
    {
        auto fa = mk_zero_bundle();
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            EqualityContext ctx;
            ctx.axioms.push_back(std::move(*fa));
            auto r = check_equality(*parse("f(2)"), *parse("1"), ctx);
            ok = r.status == EqualityStatus::NotEqual;
            detail = r.diagnostic;
        }
        test::check("AXM-C02 f(2)=1 reports NotEqual via the folded value", ok, detail);
    }

    // AXM-C03: symbolic stays Unknown — DESIGN §5.2: recurrence + knot do NOT
    // identify a closed form; nothing rewrites, the engine must not fabricate.
    {
        auto fa = mk_zero_bundle();
        bool ok = false;
        std::string detail = "bundle refused";
        if (fa) {
            EqualityContext ctx;
            ctx.axioms.push_back(std::move(*fa));
            auto r = check_equality(*parse("f(x)"), *parse("x*f(x - 1)"), ctx);
            ok = r.status == EqualityStatus::Unknown;
            detail = r.diagnostic;
        }
        test::check("AXM-C03 symbolic f(x)=x*f(x-1) stays Unknown (§5.2)", ok, detail);
    }

    // AXM-C04: regression — WITHOUT the bundle the very same query is still
    // Unknown: the premiss channel changes nothing for existing callers.
    {
        bool ok = false;
        std::string detail = "";
        {
            EqualityContext ctx;   // no axioms
            auto r = check_equality(*parse("f(10)"), *parse("0"), ctx);
            ok = r.status == EqualityStatus::Unknown;
            detail = r.diagnostic;
        }
        test::check("AXM-C04 no-bundle context: unchanged Unknown behavior", ok, detail);
    }
}

} // namespace expr_tests