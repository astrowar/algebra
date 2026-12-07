// ── Symbolic integration: first-stage acceptance (spec
//    Plano_Integracao_Simbolica.md, §12 matrix) ──────────────────────────────
// The first stage delivers the polynomial MVP (IN-01..IN-07), the elementary
// affine table (IN-08..IN-15) and honest out-of-fragment failures. Primitive
// correctness is checked by differentiating the candidate and comparing to the
// integrand — the plan compares derivatives and conditions, not printed form.
// A search failure is never presented as "no elementary primitive exists".
#include "framework.hpp"

#include <algebra/integration/integration.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <string_view>
#include <vector>

namespace expr_tests {

using namespace algebra;

// Derivative the candidate and compare to the integrand. Returns the
// EqualityStatus of the two: Equal / Unknown is acceptable for a
// rule-certified primitive; NotEqual would mean a wrong candidate.
static auto deriv_status(const Expr& candidate, const Expr& integrand,
                        std::string_view var) -> EqualityStatus {
    auto df = derivative(UExpr(candidate.clone()), var);
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (structurally_equal(*sd, *si)) return EqualityStatus::Equal;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status;
}

static auto integ(const std::string& s, std::string_view var,
                  IntegrationContext ctx = {}) -> IntegrationResult {
    auto p = parse(s);
    return integrate(*p, var, ctx);
}

// A Complete result must never carry a primitive whose derivative is proven to
// be NotEqual to the integrand (that would be a wrong candidate).
static auto assert_not_refuted(const char* id, const IntegrationResult& r,
                               const std::string& integrand,
                               std::string_view var) -> void {
    auto f = parse(integrand);
    if (!r.primitive) {
        test::check(id, false, "no primitive to certify");
        return;
    }
    auto st = deriv_status(*r.primitive, *f, var);
    test::check(id, st != EqualityStatus::NotEqual,
          "derivative refutes the candidate (status=" +
              std::to_string((int)st) + "): " + r.primitive->print());
}

static auto in_suite() -> void {
    test::section("Symbolic integration: polynomial MVP + elementary table "
                 "(IN-01..IN-15) and honest failures");

    // ── Polynomial MVP ───────────────────────────────────────────────────────
    { auto r = integ("0", "x");
      test::check("IN-01 0 -> 0 (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive && r.primitive->is_zero(),
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("7", "x");
      test::check("IN-02 7 -> 7*x (Complete, pure literal: full domain)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::OriginalDomainCovered &&
                  r.validation != IntegrationValidation::Unverified,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-02 derivative check", r, "7", "x"); }
    { auto r = integ("y", "x");   // a parameter: constant in x
      test::check("IN-03 y (in x) -> x*y (Complete, conditional on y)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::ConditionalRegion,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("x", "x");
      test::check("IN-04 x -> x^2/2 (Complete, full domain)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::OriginalDomainCovered &&
                  r.validation == IntegrationValidation::DerivativeChecked,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("x^3", "x");
      test::check("IN-05 x^3 -> x^4/4 (Complete, derivative-checked)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.validation == IntegrationValidation::DerivativeChecked,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("3*x^2-2*x+5", "x");   // linear decomposition of a polynomial
      test::check("IN-06 3x^2-2x+5 -> polynomial (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.residual_terms.empty() &&
                  r.validation == IntegrationValidation::DerivativeChecked,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-06 derivative check", r, "3*x^2-2*x+5", "x"); }
    { auto r = integ("(x+1)^3", "x");   // affine power, not via expand
      test::check("IN-07 (x+1)^3 -> (x+1)^4/4 (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.validation == IntegrationValidation::DerivativeChecked,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-07 derivative check", r, "(x+1)^3", "x"); }

    // ── Elementary affine table ──────────────────────────────────────────────
    { auto r = integ("1/x", "x");
      test::check("IN-08 1/x -> log(abs(x)); x != 0 (both branches)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::ConditionalRegion &&
                  !r.validity_conditions.empty(),
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("x^(-2)", "x");
      test::check("IN-09 x^(-2) -> -1/x; x != 0",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::ConditionalRegion,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-09 derivative check", r, "x^(-2)", "x"); }
    { auto r = integ("1/(2*x+3)", "x");
      test::check("IN-10 1/(2x+3) -> log(abs(2x+3))/2; conditional",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::ConditionalRegion,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("exp(3*x+1)", "x");
      test::check("IN-11 exp(3x+1) -> exp(3x+1)/3",
                  r.completion == IntegrationCompletion::Complete &&
                  r.validation != IntegrationValidation::Unverified,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-11 derivative check", r, "exp(3*x+1)", "x"); }
    { auto r = integ("sin(2*x)", "x");
      test::check("IN-12 sin(2x) -> -cos(2x)/2",
                  r.completion == IntegrationCompletion::Complete,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-12 derivative check", r, "sin(2*x)", "x"); }
    { auto r = integ("cos(2*x)", "x");
      test::check("IN-13 cos(2x) -> sin(2x)/2",
                  r.completion == IntegrationCompletion::Complete,
                  r.primitive ? r.primitive->print() : "none");
      assert_not_refuted("IN-13 derivative check", r, "cos(2*x)", "x"); }
    { auto r = integ("1/(1+x^2)", "x");
      test::check("IN-14 1/(1+x^2) -> atan(x); full real domain",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::OriginalDomainCovered,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("log(x)", "x");
      test::check("IN-15 log(x) -> x*log(x)-x; x > 0",
                  r.completion == IntegrationCompletion::Complete &&
                  r.coverage == IntegrationCoverage::ConditionalRegion,
                  r.primitive ? r.primitive->print() : "none"); }

    // ── Honest failures (a search failure is never "no primitive exists") ───
    { auto r = integ("exp(x^2)", "x");   // IN-30
      test::check("IN-30 exp(x^2) -> Unevaluated (not NonElementary)",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  r.stop_reason == IntegrationStopReason::UnsupportedExpression,
                  r.diagnostic); }
    { auto r = integ("f(x)", "x");       // IN-31
      test::check("IN-31 f(x) -> Unevaluated with a reason",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  !r.diagnostic.empty() && !r.primitive,
                  r.diagnostic); }
    { auto r = integ("x+f(x)", "x");     // IN-32
      test::check("IN-32 x+f(x) -> Partial: x^2/2 + residual f(x)",
                  r.completion == IntegrationCompletion::Partial &&
                  r.primitive && r.residual_terms.size() == 1,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto r = integ("0.5*x", "x");     // IN-33
      test::check("IN-33 0.5*x -> UnsupportedSemantics (no implicit rational)",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  r.stop_reason == IntegrationStopReason::UnsupportedSemantics,
                  r.diagnostic); }
    { IntegrationContext ctx; ctx.contradictory = true;   // IN-35
      auto r = integ("x", "x", ctx);
      test::check("IN-35 contradictory context -> InvalidContext, never Complete",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  r.stop_reason == IntegrationStopReason::InvalidContext,
                  r.diagnostic); }
    { IntegrationOptions o; o.max_rule_firings = 0; o.max_nodes = 1;   // IN-36
      auto p = parse("x^5+x^3+1");
      auto r = integrate(*p, "x", {}, o);
      test::check("IN-36 zero budget -> ResourceLimit, query preserved",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  r.stop_reason == IntegrationStopReason::ResourceLimit &&
                  r.residual_terms.size() == 1,
                  r.diagnostic); }

    // ── Independence / ownership ─────────────────────────────────────────────
    { auto r = integ("x^2", "y");       // IN-44: integrate over a different variable
      test::check("IN-44 x^2 (in y) -> x^2*y",
                  r.completion == IntegrationCompletion::Complete &&
                  r.validation != IntegrationValidation::Unverified,
                  r.primitive ? r.primitive->print() : "none"); }
    { auto p = parse("x^2+x");
      auto before = p->clone();
      auto r = integrate(*p, "x", {});   // IN-45
      (void)r;
      test::check("IN-45 integrand intact after integrate",
                  structurally_equal(*p, *before), p->print()); }

    // ── IN-46: unregistered kernels must not crash the substitution rules ────
    // derivative() returns nullptr for unknown functions; the substitution
    // matchers dereferenced it unchecked and segfaulted (originally found on
    // integrate("sec(x)*tan(x)") — sec/csc/cot are registered now, IN-47, so
    // the regression uses still-unknown kernels: gamma/zeta). The honest
    // outcome is Unevaluated with a reason — never a fault, never a
    // fabricated primitive.
    {
      bool crashed = false;
      IntegrationResult r;
      try {
        r = integ("gamma(x)*tan(x)", "x");
      } catch (...) { crashed = true; }
      test::check("IN-46 gamma(x)*tan(x) -> honest outcome, no fault",
                  !crashed &&
                  r.completion == IntegrationCompletion::Unevaluated &&
                  !r.primitive && !r.diagnostic.empty(),
                  crashed ? "threw" : r.diagnostic);
    }
    { auto r = integ("zeta(x)", "x");    // single unknown kernel
      test::check("IN-46b zeta(x) -> Unevaluated, no fault",
                  r.completion == IntegrationCompletion::Unevaluated &&
                  !r.primitive, r.diagnostic); }

    // ── IN-47: sec/csc/cot kernels (stage 9) ────────────────────────────────
    // The derivative registration (sec'=sec*tan, csc'=-csc*cot, cot'=-1/sin^2)
    // unlocks the integration rules and the DerivativeChecked validation.
    {
      auto r = integ("sec(x)^2", "x");
      test::check("IN-47 sec(x)^2 -> tan(x) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-47 derivative check", r, "sec(x)^2", "x");
    }
    {
      auto r = integ("sec(x)*tan(x)", "x");
      test::check("IN-47b sec(x)*tan(x) -> sec(x) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-47b derivative check", r, "sec(x)*tan(x)", "x");
    }
    {
      auto r = integ("csc(x)^2", "x");
      test::check("IN-47c csc(x)^2 -> -cot(x) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-47c derivative check", r, "csc(x)^2", "x");
    }
    {
      auto r = integ("csc(x)*cot(x)", "x");
      test::check("IN-47d csc(x)*cot(x) -> -csc(x) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-47d derivative check", r, "csc(x)*cot(x)", "x");
    }
    {
      auto r = integ("sec(2*x)^2", "x");   // scaled argument
      test::check("IN-47e sec(2x)^2 -> tan(2x)/2 (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-47e derivative check", r, "sec(2*x)^2", "x");
    }

    // ── IN-48: inverse-trig primitives (parts, closed form) ─────────────────
    {
      auto r = integ("asin(x)", "x");
      test::check("IN-48 asin(x) -> x*asin(x)+sqrt(1-x^2) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-48 derivative check", r, "asin(x)", "x");
    }
    {
      auto r = integ("acos(x)", "x");
      test::check("IN-48b acos(x) -> x*acos(x)-sqrt(1-x^2) (Complete)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-48b derivative check", r, "acos(x)", "x");
    }
    // ── IN-49: Euler-style rationalizing substitution for sqrt(x) kernels ────
    // ∫R(x, sqrt(x)) dx with x = u², sqrt(x) = u, dx = 2u du becomes a
    // rational integral in u (integrate_rational), then u = sqrt(x) back.
    {
      auto r = integ("1/(sqrt(x)+1)", "x");
      test::check("IN-49 1/(sqrt(x)+1) -> Complete",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-49 derivative check", r, "1/(sqrt(x)+1)", "x");
    }
    {
      // (sqrt(x)+1)/sqrt(x) = 1 + 1/sqrt(x)  ->  x + 2*sqrt(x)
      auto r = integ("(sqrt(x)+1)/sqrt(x)", "x");
      test::check("IN-49b (sqrt(x)+1)/sqrt(x) -> Complete",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_not_refuted("IN-49b derivative check", r,
                         "(sqrt(x)+1)/sqrt(x)", "x");
    }
    {
      // Honest boundary: sqrt(x+1) is NOT sqrt(x) — the rule must decline
      // (never fabricate). A future rule may solve it; then only the
      // not-refuted derivative matters.
      auto r = integ("1/(sqrt(x+1)+1)", "x");
      bool ok = true;
      if (r.completion != IntegrationCompletion::Complete) {
        ok = !r.diagnostic.empty();          // honest Unevaluated carries a reason
      } else if (r.primitive) {
        auto f = parse("1/(sqrt(x+1)+1)");
        ok = deriv_status(*r.primitive, *f, "x") != EqualityStatus::NotEqual;
      } else {
        ok = false;                          // Complete without a primitive
      }
      test::check("IN-49c sqrt(x+1) kernel -> no fabrication",
                  ok, r.primitive ? r.primitive->print() : r.diagnostic);
    }
    {
      // Parameters are out of scope for the univariate rational backend:
      // the rule must decline, never mix y into the u-integral.
      auto r = integ("1/(y*sqrt(x)+1)", "x");
      bool ok = true;
      if (r.completion == IntegrationCompletion::Complete && r.primitive) {
        auto f = parse("1/(y*sqrt(x)+1)");
        ok = deriv_status(*r.primitive, *f, "x") != EqualityStatus::NotEqual;
      } else {
        ok = !r.diagnostic.empty();
      }
      test::check("IN-49d parameter y -> decline or verified, never mixed",
                  ok, r.primitive ? r.primitive->print() : r.diagnostic);
    }

}

auto run_integration() -> void { in_suite(); }

} // namespace expr_tests
