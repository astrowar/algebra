// Expression tests — variational calculus (EL): Euler–Lagrange in jet coords.
#include "expression_framework.hpp"

#include <algebra/variational/euler_lagrange.hpp>

#include <iostream>
#include <string>
#include <vector>

namespace expr_tests {

auto run_variational() -> void {
    using namespace algebra;
    namespace va = algebra::variational;
    std::cout << "\n== Variational / Euler-Lagrange (EL) ==\n";

    // EL-01: harmonic Lagrangian L = v²/2 − q²/2  →  EL = a + q  (ẍ + x = 0).
    {
        auto el = va::euler_lagrange(*parse("v^2/2 - q^2/2"), "q", "v", "a");
        bool ok = el && simplify(UExpr(el->clone()))->print() == "a + q";
        test::check("EL-01 harmonic: d/dt(dL/dv) - dL/dq = a + q", ok,
                    el ? el->print() : std::string{"<refused>"});
    }

    // EL-02: explicit time dependence contributes the ṫ = 1 term:
    // L = v²/2 + t·v  →  d/dt(v + t) = a + 1 ; ∂L/∂q = 0  →  a + 1.
    {
        auto el = va::euler_lagrange(*parse("v^2/2 + t*v"), "q", "v", "a", "t");
        bool ok = el && simplify(UExpr(el->clone()))->print() == "a + 1";
        test::check("EL-02 explicit-t Lagrangian adds the unit term", ok,
                    el ? el->print() : std::string{"<refused>"});
    }

    // EL-03: nonlinear residue — L = v²/2 + cos(q):  ∂L/∂q = −sin(q),
    // EL = a + sin(q) (pendulum family, acceleration left formal).
    {
        auto el = va::euler_lagrange(*parse("v^2/2 + cos(q)"), "q", "v", "a");
        auto s = el ? simplify(UExpr(el->clone()))->print() : std::string{};
        test::check("EL-03 pendulum family: a + sin(q)", s == "a + sin(q)", s);
    }

    // EL-04: field recipe (wave/Lagrangian density separated per direction):
    // L = ut²/2 − ux²/2 → each direction yields its own second derivative.
    {
        auto et = va::euler_lagrange(*parse("ut^2/2 - ux^2/2"), "u", "ut", "utt");
        auto ex = va::euler_lagrange(*parse("ut^2/2 - ux^2/2"), "u", "ux", "uxx");
        // the x-side yields −uxx by the same formula; set to zero it IS
        // uxx = 0 — the sign is the formula's, not a defect.
        bool ok = et && ex
                && simplify(UExpr(et->clone()))->print() == "utt"
                && simplify(UExpr(ex->clone()))->print() == "-uxx";
        test::check("EL-04 wave: per-direction jets give utt = 0 and uxx = 0", ok,
                    et ? et->print() + " | " + ex->print() : std::string{"<refused>"});
    }

    // EL-05: coordinates absent from L degenerate honestly — every partial is
    // legitimately 0, so the equation of motion reduces to the identity 0 = 0;
    // nothing is fabricated, the degeneracy is just visible.
    {
        auto el = va::euler_lagrange(*parse("sin(q*v)"), "zzz", "yyy", "aaa");
        bool ok = el && simplify(UExpr(el->clone()))->print() == "0";
        test::check("EL-05 absent coordinates degenerate to the identity 0", ok,
                    el ? el->print() : std::string{"<refused>"});
    }
}

} // namespace expr_tests