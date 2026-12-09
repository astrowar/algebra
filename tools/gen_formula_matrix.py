#!/usr/bin/env python3
"""Generate the §2.02 general-formula acceptance matrix test from its data file.

The matrix lives in tests/data/formulas_gerais_2_02.tsv (one row per formula
case, repo expression syntax — `^` for powers, exact rationals, no SymPy AST
notation).  This script turns it into tests/integration_formula_matrix_tests.cpp
so the C++ suite and the data file can never drift apart:

    python tools/gen_formula_matrix.py \
        tests/data/formulas_gerais_2_02.tsv \
        tests/integration_formula_matrix_tests.cpp

Row kinds and their gate:
  integrate         engine must return Success AND d/dx(F) must re-check against
                    the integrand (the suite's derivative oracle, never printed
                    form); the matrix's own expected form is checked by the same
                    oracle, so a broken row is reported as a row, not as a bug.
  reject_binding    the bound formula must not be applied *and* nothing may be
                    fabricated: either an honest non-Success or a Success whose
                    derivative checks out.
  formal_reference  stated for arbitrary f/phi with unevaluated Integral()/
                    Derivative() nodes; the grammar has no such node, so these
                    are reported through defer() — visible, never counted.
"""
from __future__ import annotations

import sys
from pathlib import Path

HEADER = """// GENERATED FILE — do not edit by hand.
// Source of truth: tests/data/formulas_gerais_2_02.tsv
// Regenerate:     python tools/gen_formula_matrix.py {tsv} {out}
//
// §2.02 general-formula acceptance matrix (formulas #1..#17 of the table).
// Every `integrate` row is gated by the derivative oracle used across the suite:
// differentiate what the engine returned, simplify both sides, and demand that
// nothing refutes equality. Printed forms are never the criterion, and a refusal
// is a pass when it is honest (no primitive, no fabricated claim).
#include "framework.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <string_view>

namespace expr_tests {{

using namespace algebra;

namespace {{

// The oracle (same shape as integration_engine_tests.cpp / integ_matrix_probe).
auto fg_deriv_ok(const UExpr& candidate, const Expr& integrand, std::string_view var) -> bool {{
    if (!candidate)
        return false;
    auto df = derivative(UExpr(candidate->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (!sd || !si)
        return false;
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}}

struct FgCase {{
    std::string_view id;
    std::string_view rule;
    std::string_view level;
    std::string_view kind;
    std::string_view var;
    std::string_view input;
    std::string_view expected;   // "-" when the row carries no antiderivative
}};

}}  // namespace

auto run_formula_matrix() -> void {{
    test::section("§2.02 general formulas (FG matrix)");

    static const FgCase cases[] = {{
"""


def cpp_str(s: str) -> str:
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def main() -> int:
    tsv, out = Path(sys.argv[1]), Path(sys.argv[2])
    rows = []
    with tsv.open(encoding="utf-8") as fh:
        header = fh.readline()  # noqa: F841 (column order is fixed by the data file)
        for line in fh:
            line = line.rstrip("\n")
            if not line:
                continue
            f = line.split("\t")
            if len(f) < 10:
                continue
            rows.append(f)

    body = []
    counts = {"integrate": 0, "reject_binding": 0, "formal_reference": 0}
    for r in rows:
        cid, rule, kind, level, _shape, var, _domain, inp, exp, note = r[:10]
        if kind not in counts:
            raise SystemExit(f"{cid}: unknown kind {kind!r}")
        counts[kind] += 1
        tail = f"  // {cid} rule #{rule}, {level}" + (f", {note}" if note else "")
        body.append(
            "        {"
            + ", ".join(
                [
                    cpp_str(cid),
                    cpp_str(rule),
                    cpp_str(level),
                    cpp_str(kind),
                    cpp_str(var),
                    cpp_str(inp),
                    cpp_str(exp if exp not in ("", "-") else "-"),
                ]
            )
            + "}," + tail + "\n"
        )

    footer = f"""    }};

    int solved = 0, wrong = 0, declined = 0, formal_skipped = 0, heavy_skipped = 0;
    for (const auto& c : cases) {{
        // Formal rows dispatch BEFORE parsing: they are written with unevaluated
        // Integral()/Derivative() nodes, which this grammar does not have.
        if (c.kind == "formal_reference") {{
            test::defer(c.id, "formal case: needs unevaluated Integral/Derivative nodes");
            ++formal_skipped;
            continue;
        }}
        // Heavy tier (level "stress"/"combined") runs only under ALGEBRA_STRESS=1;
        // otherwise it defers visibly instead of silently disappearing.
        if (!test::level_enabled(c.level)) {{
            test::defer(c.id, std::string("heavy level '") + std::string(c.level)
                              + "' (ALGEBRA_STRESS=1 runs it)");
            ++heavy_skipped;
            continue;
        }}
        auto e = parse(c.input);
        if (!e) {{
            test::check(c.id, false, std::string("parse failed: ") + std::string(c.input));
            ++wrong;
            continue;
        }}
        auto res = engine::integrate(*e, c.var);
        const bool success = (res.status == engine::Status::Success);
        const bool oracle = success && fg_deriv_ok(res.antiderivative, *e, c.var);
        if (c.kind == "reject_binding") {{
            // The mis-bound formula must not ship a primitive that does not
            // differentiate back to the integrand.
            const bool ok = (!success) || oracle;
            test::check(c.id, ok, std::string(c.input) + " -> "
                + (res.antiderivative ? res.antiderivative->print() : std::string("(refused)")));
            if (!ok) ++wrong; else ++declined;
            continue;
        }}
        if (!oracle) {{
            // A primitive failing the oracle is a fabricated answer: fail. An honest
            // decline (no primitive at all) is DEFERRED — visible and counted, never
            // silently dropped.
            if (res.antiderivative) {{
                test::check(c.id, false,
                            std::string(c.input) + " -> WRONG F=" + res.antiderivative->print());
                ++wrong;
            }} else {{
                test::defer(c.id, "engine declined (§2.02 gap)");
                ++declined;
            }}
            continue;
        }}
        ++solved;
        // The matrix row itself must be a true antiderivative: a wrong row would
        // otherwise silently bless whatever the engine returns.
        auto exp_e = parse(c.expected);
        test::check((std::string(c.id) + " row"), exp_e && fg_deriv_ok(exp_e, *e, c.var),
                    std::string("expected ") + std::string(c.expected));
    }}
    std::cout << "  FG summary: solved=" << solved << " declined=" << declined
              << " heavy_skipped=" << heavy_skipped << " formal_skipped=" << formal_skipped
              << " wrong=" << wrong << "\\n";
    TEST_ASSERT(wrong == 0);
}}

}}  // namespace expr_tests
"""
    text = HEADER.format(tsv=str(tsv).replace("\\", "/"), out=str(out).replace("\\", "/"))
    text += "".join(body)
    text += footer
    out.write_text(text, encoding="utf-8", newline="\n")
    print(f"wrote {out}: {counts}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
