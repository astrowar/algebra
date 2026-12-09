// ── Hyperbolic & inverse-trig suite (HB/IT) ───────────────────────────────────
// Family parity across the whole stack, measured behaviour pinned exactly:
//   HB — hyperbolic integrals through the hub, relation folds in simplify,
//        registry round-trips; honest gaps stay refusals (affine inner).
//   IT — inverse-trig primitives, chain-rule derivatives, the general arctan
//        row, and the acot gap (no direct row yet).
// Correctness oracle everywhere: derivative-difference or equality engine —
// never printed form.
#include "framework.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/integration_engine/engine.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>

namespace expr_tests {

using namespace algebra;

namespace {

// Independent oracle (same policy as integration_engine_tests): differentiate
// the candidate, simplify both sides, compare. NotEqual means wrong;
// Equal/Unknown is acceptable for rule-built primitives.
auto deriv_ok(const UExpr& candidate, const Expr& integrand, std::string_view var) -> bool {
    if (!candidate)
        return false;
    auto df = derivative(UExpr(candidate->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

// Algebraic zero difference after expand+simplify — decisive, no Unknown.
auto zero_diff(const Expr& a, const Expr& b) -> bool {
    auto diff = Expr::sub(UExpr(a.clone()), UExpr(b.clone()));
    auto folded = simplify(expand(std::move(diff)));
    return folded && folded->op == Expr::Op::Number && folded->num().ok()
           && folded->num() == NumValue{std::int64_t{0}};
}

auto check_deriv(const char* id, const char* f, const char* expected) -> void {
    auto e = parse(f);
    if (!e) {
        test::check(id, false, std::string("parse failed: ") + f);
        return;
    }
    auto d = derivative(UExpr(e->clone()), "x");
    auto ex = parse(expected);
    test::check(id, d && ex && zero_diff(*d, *ex), std::string(f) + "' vs " + expected);
}

auto check_simplifies_to(const char* id, const char* src, const char* target) -> void {
    auto e = parse(src);
    if (!e) {
        test::check(id, false, std::string("parse failed: ") + src);
        return;
    }
    auto s = simplify(UExpr(e->clone()));
    auto t = parse(target);
    const bool ok = s && t && zero_diff(*s, *t);
    test::check(id, ok, std::string(src) + " -> " + (s ? s->print() : std::string("(null)")));
}

auto check_integrates(const char* id, const char* src) -> void {
    auto e = parse(src);
    if (!e) {
        test::check(id, false, std::string("parse failed: ") + src);
        return;
    }
    auto r = engine::integrate(*e, "x");
    const bool success = (r.status == engine::Status::Success);
    const bool correct = success && deriv_ok(r.antiderivative, *e, "x");
    test::check(id, success && correct,
                std::string(src) + " -> "
                    + (r.antiderivative ? r.antiderivative->print() : std::string("(none)")));
}

auto check_refuses(const char* id, const char* src) -> void {
    auto e = parse(src);
    if (!e) {
        test::check(id, false, std::string("parse failed: ") + src);
        return;
    }
    auto r = engine::integrate(*e, "x");
    test::check(id, r.status == engine::Status::Unevaluated && !r.antiderivative,
                std::string(src) + " -> refused honestly");
}

} // namespace

auto run_hyperbolic_inverse_trig() -> void {

    // ── Hyperbolic family (HB) ────────────────────────────────────────────────

    test::section("Hyperbolic integrals (HB)");
    // Grouped u-sub over the hyperbolic pair: cosh(x²)·2x is g'·f(g), g = x².
    check_integrates("HB-01 int cosh(x^2)*2*x = sinh(x^2)", "cosh(x^2)*2*x");
    // Direct rows scale through linearity before self_rule fires.
    check_integrates("HB-02 scaled primitive 2*acosh(x)", "acosh(x)*2");
    // Was an honest gap ("affine inner functions of the hyperbolics have no row");
    // closed by the §2.02 constant-scaled chain kernel (∫c·u'·g(u) = c·G(u), with
    // u = 3x, g = sinh/cosh and the registry's anti_composed row supplying G).
    check_integrates("HB-03 affine hyperbolic int sinh(3x) = cosh(3x)/3", "sinh(3*x)");
    check_integrates("HB-04 affine hyperbolic int cosh(3x) = sinh(3x)/3", "cosh(3*x)");
    // Bare composite of a hyperbolic stays out of fragment (u = x² has no
    // anti_composed row to reverse through the composite's OWN derivative).
    check_refuses("HB-05 bare sinh(x^2) stays out of fragment", "sinh(x^2)");

    test::section("Hyperbolic relations (HR)");
    // Pythagorean fold: cosh²−sinh² = 1 for ANY argument, either order.
    check_simplifies_to("HR-01 cosh(x)^2 - sinh(x)^2 folds to 1", "cosh(x)^2 - sinh(x)^2", "1");
    check_simplifies_to("HR-02 reversed order folds to -1", "sinh(y)^2 - cosh(y)^2", "-1");
    check_simplifies_to("HR-03 composite argument folds too", "cosh(x+y)^2 - sinh(x+y)^2", "1");
    // Odd/even negation rules.
    check_simplifies_to("HR-04 sinh(-x) = -sinh(x)", "sinh(-x)", "-sinh(x)");
    check_simplifies_to("HR-05 cosh(-x) = cosh(x)", "cosh(-x)", "cosh(x)");
    check_simplifies_to("HR-06 tanh(-x) = -tanh(x)", "tanh(-x)", "-tanh(x)");

    test::section("Hyperbolic derivatives (HD-ext)");
    check_deriv("HX-01 d/dx sinh(x^2) = cosh(x^2)*2x", "sinh(x^2)", "cosh(x^2)*(2*x)");
    check_deriv("HX-02 d/dx tanh(sin(x)) = cos(x)/cosh(sin(x))^2", "tanh(sin(x))",
                "cos(x)*(1/cosh(sin(x))^2)");
    check_deriv("HX-03 d/dx atanh stays 1/(1-x^2)", "atanh(x)", "1*(1/(1-x^2))");
    check_deriv("HX-04 d/dx acosh(2x+1) chain", "acosh(2*x+1)", "2*(1/sqrt((2*x+1)^2-1))");

    test::section("Function registry — hyperbolic round-trips (RG)");
    {
        // Every family member resolves name → kind → canonical name.
        const char* members[] = {"sinh", "cosh", "tanh", "asinh", "acosh", "atanh"};
        bool all_known = true;
        for (auto m : members) {
            const auto* ent = funclib::lookup(m);
            const auto k = ent ? ent->kind : funclib::Kind::Unknown;
            all_known = all_known && ent && funclib::known(m) && funclib::name_of(k) == m;
        }
        test::check("RG-01 registry round-trip for the hyperbolic family", all_known, "");
        // Unknown names stay unknown (never fabricated rows).
        test::check("RG-02 unknown function refused by the registry",
                    !funclib::known("sinhh") && funclib::lookup("sinhh") == nullptr, "");
    }

    // ── Inverse-trig family (IT) ──────────────────────────────────────────────

    test::section("Inverse-trig primitives (IP)");
    check_integrates("IP-01 int atan(x)", "atan(x)");
    check_integrates("IP-02 int asin(x)", "asin(x)");
    check_integrates("IP-03 int acos(x)", "acos(x)");
    check_integrates("IP-04 general arctan p=3,q=1: 2/(9+x^2)", "2/(9+x^2)");
    check_integrates("IP-05 reciprocal sqrt: 1/sqrt(1-x^2) = asin(x)", "1/sqrt(1-x^2)");
    // Honest gap: acot has a derivative row but no integration row yet.
    check_refuses("IP-06 acot(x) has no direct row yet — refuses", "acot(x)");

    test::section("Inverse-trig derivatives (ID)");
    check_deriv("ID-01 d/dx atan(3x) chain", "atan(3*x)", "3*(1/(1+(3*x)^2))");
    check_deriv("ID-02 d/dx asin(x/2) chain", "asin(x/2)", "(1/2)*(1/sqrt(1-(x/2)^2))");
    check_deriv("ID-03 d/dx acot(x^2) chain (new derivative row)", "acot(x^2)",
                "-(2*x)*(1/(1+(x^2)^2))");
    check_deriv("ID-04 d/dx acot mirrors atan with the sign flip", "acot(x)", "-1*(1/(x^2+1))");
}

} // namespace expr_tests