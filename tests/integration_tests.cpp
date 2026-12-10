// ── Symbolic integration: first-stage acceptance (spec
//    docs/archive/Plano_Integracao_Simbolica.md, §12 matrix) ──────────────────────────────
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

// Full substitution of a variable (descends into Apply args, which
// algebra::replace does not). Functional: builds a fresh tree.
static auto subst_var(const Expr& n, std::string_view v, const UExpr& rep)
    -> UExpr {
    using Op = Expr::Op;
    if (n.op == Op::Variable && n.name() == v) return rep->clone();
    switch (n.op) {
        case Op::Number:   return Expr::number(n.num());
        case Op::Variable: return Expr::variable(n.name());
        case Op::Neg:
            return n.lhs ? Expr::neg(subst_var(*n.lhs, v, rep))
                         : UExpr(n.clone());
        case Op::Add: case Op::Sub: case Op::Mul: case Op::Div: case Op::Pow:
            if (n.lhs && n.rhs) {
                auto l = subst_var(*n.lhs, v, rep);
                auto r = subst_var(*n.rhs, v, rep);
                switch (n.op) {
                    case Op::Add: return Expr::add(std::move(l), std::move(r));
                    case Op::Sub: return Expr::sub(std::move(l), std::move(r));
                    case Op::Mul: return Expr::mul(std::move(l), std::move(r));
                    case Op::Div: return Expr::div(std::move(l), std::move(r));
                    default:      return Expr::pow(std::move(l), std::move(r));
                }
            }
            return UExpr(n.clone());
        case Op::Apply: {
            std::vector<UExpr> a;
            a.reserve(n.args().size());
            for (const auto& arg : n.args()) a.push_back(subst_var(*arg, v, rep));
            return Expr::apply(n.name(), std::move(a));
        }
    }
    return UExpr(n.clone());
}

// Gold-standard oracle for the x^2-c^2 fabrication fix, independent of the
// equality engine. The engine is unreliable on these radical identities:
// CommonDomain reports Unknown when the domains are disjoint (masking the
// fabricated asin), and SameDomain returns a FALSE NotEqual for the correct
// acosh primitive (it samples boundary points x=+-1 where the derivative has
// 1/sqrt(0)). So we evaluate instead: differentiate the primitive, then check
// that d/dx(primitive) and the integrand agree numerically at a sample point
// safely inside the integrand's domain. A fabricated primitive's derivative
// is a domain error (poison) at that point, or a different value.
static auto assert_deriv_matches_at(const char* id,
                                    const IntegrationResult& r,
                                    const std::string& integrand,
                                    double x0) -> void {
    if (!r.primitive) {
        test::check(id, true, "declined (no primitive)");
        return;
    }
    std::string derr;
    auto d = derivative(UExpr(r.primitive->clone()), "x", &derr);
    if (!d) {
        test::check(id, false, "derivative of primitive failed: " + derr);
        return;
    }
    auto f = parse(integrand);
    auto rep = Expr::number_real(x0);
    auto dv = subst_var(*d, "x", rep)->evaluate();
    auto fv = subst_var(*f, "x", rep)->evaluate();
    bool ok = dv.ok() && fv.ok()
        && std::abs(dv.to_real() - fv.to_real())
           <= 1e-7 * (1.0 + std::abs(fv.to_real()));
    test::check(id, ok,
        "d/dx prim at x=" + std::to_string(x0) + " = " +
        (dv.ok() ? std::to_string(dv.to_real()) : std::string("undefined")) +
        ", integrand = " +
        (fv.ok() ? std::to_string(fv.to_real()) : std::string("undefined")) +
        " | prim: " + r.primitive->print());
}

// Direct fabrication check, independent of the equality engine: for an
// x^2 - c^2 kernel the correct primitive is acosh/log based, NEVER asin/acos
// (those belong to c^2 - x^2). Some fabricated primitives (e.g.
// (asin(x)-x*sqrt(x^2-1))/2) carry a derivative with sqrt(1-x^2), which is
// imaginary on the integrand's domain, so SameDomain equality stays Unknown
// instead of NotEqual — this check catches them anyway. The "(" guard keeps
// acosh/asinh from matching the asin/acos prefixes.
static auto assert_no_fabricated_trig(const char* id,
                                      const IntegrationResult& r) -> void {
    if (!r.primitive) {
        test::check(id, true, "declined (no primitive)");
        return;
    }
    auto s = r.primitive->print();
    bool fabricated = s.find("asin(") != std::string::npos
                   || s.find("acos(") != std::string::npos;
    test::check(id, !fabricated,
          fabricated ? "fabricated asin/acos for an x^2-c^2 kernel: " + s
                     : "clean: " + s);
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

    // ── IN-50: x^2 - c^2 radical kernels must NOT fabricate asin/acos ────────
    // The K-family lookup used to match {const, x^2} in either order and sent
    // both `c^2 - x^2` (asin) and `x^2 - c^2` (acosh/log) to the asin branch.
    // These cases pin the corrected, order-aware behaviour: a Complete result
    // must carry a primitive whose derivative is NOT refuted, and the wrong
    // asin/acos forms must be gone.
    {
      // 1/sqrt(x^2-4) = 1/sqrt(x^2 - 2^2)  ->  acosh(x/2),  x > 2.
      // (was fabricated as asin(x/2), whose derivative 1/sqrt(4-x^2) is
      //  NotEqual — disjoint domains.)
      auto r = integ("1/sqrt(x^2-4)", "x");
      test::check("IN-50 1/sqrt(x^2-4) -> Complete (not asin)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50 derivative @ x=3", r, "1/sqrt(x^2-4)", 3.0);
      assert_no_fabricated_trig("IN-50 no fabricated asin/acos", r);
    }
    {
      // 1/sqrt(x^2-1)  ->  acosh(x),  x > 1.   (was asin(x).)
      auto r = integ("1/sqrt(x^2-1)", "x");
      test::check("IN-50b 1/sqrt(x^2-1) -> Complete (not asin)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50b derivative @ x=2", r, "1/sqrt(x^2-1)", 2.0);
      assert_no_fabricated_trig("IN-50b no fabricated asin/acos", r);
    }
    {
      // sqrt(x^2-1)  ->  (x*sqrt(x^2-1) - acosh(x))/2,  x > 1.
      // (was (x*sqrt(x^2-1)+asin(x))/2.)
      auto r = integ("sqrt(x^2-1)", "x");
      test::check("IN-50c sqrt(x^2-1) -> Complete (not asin)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50c derivative @ x=2", r, "sqrt(x^2-1)", 2.0);
      assert_no_fabricated_trig("IN-50c no fabricated asin/acos", r);
    }
    {
      // x^2/sqrt(x^2-1)  ->  (x*sqrt(x^2-1) + acosh(x))/2,  x > 1.
      // (was (asin(x)-x*sqrt(x^2-1))/2.)
      auto r = integ("x^2/sqrt(x^2-1)", "x");
      test::check("IN-50d x^2/sqrt(x^2-1) -> Complete (not asin)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50d derivative @ x=2", r, "x^2/sqrt(x^2-1)", 2.0);
      assert_no_fabricated_trig("IN-50d no fabricated asin/acos", r);
    }
    {
      // 1/(x*sqrt(1-x^2)): the acos(1/x) form is only valid for x^2-1, so this
      // ConstMinusSq order must decline honestly OR return a verified primitive
      // (-atanh(sqrt(1-x^2))). Never the fabricated acos(1/x).
      auto r = integ("1/(x*sqrt(1-x^2))", "x");
      if (r.completion == IntegrationCompletion::Complete && r.primitive) {
        // Numerical oracle at x=0.5 (inside 0<|x|<1). The fabricated
        // acos(1/x) has a derivative that is a domain error here (sqrt(-3)),
        // so it fails; a correct primitive (-atanh(sqrt(1-x^2))) matches.
        assert_deriv_matches_at("IN-50e derivative @ x=0.5", r,
                                "1/(x*sqrt(1-x^2))", 0.5);
      } else {
        test::check("IN-50e honest decline", !r.diagnostic.empty(),
                    r.diagnostic);
      }
      // Belt-and-braces: check the fabricated kernel directly.
      assert_no_fabricated_trig("IN-50e no fabricated acos", r);
    }
    // Regressions: the already-correct orders must keep working.
    {
      auto r = integ("1/sqrt(4-x^2)", "x");
      test::check("IN-50f 1/sqrt(4-x^2) still asin(x/2)",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50f derivative @ x=1", r, "1/sqrt(4-x^2)", 1.0);
    }
    {
      auto r = integ("1/sqrt(x^2+4)", "x");
      test::check("IN-50g 1/sqrt(x^2+4) still log form",
                  r.completion == IntegrationCompletion::Complete &&
                  r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-50g derivative @ x=1", r, "1/sqrt(x^2+4)", 1.0);
    }

    // ── IN-51: sqrt(base^n) quotient substitution (the x/sqrt((1-x^2)^3)
    // piece of the asin integration-by-parts integral). denominator
    // sqrt((1-x^2)^3) = (1-x^2)^(3/2); with g = 1-x^2, g' = -2x, the
    // integrand x*g^(-3/2) = c*g'*g^(-3/2) (c = -1/2) is the power rule
    // p = -n/2, primitive c*g^(1-n/2)/(1-n/2) = g^(-1/2) = 1/sqrt(1-x^2).
    // Oracle: differentiate the primitive and compare to the integrand at a
    // point inside |x| < 1 (the domain where 1-x^2 > 0).
    {
      auto r = integ("x/sqrt((1-x^2)^3)", "x");
      test::check("IN-51 x/sqrt((1-x^2)^3) -> Complete",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-51 derivative @ x=0.5", r,
                              "x/sqrt((1-x^2)^3)", 0.5);
    }
    // IN-51b: the formula generalises — n = 5 gives (1/3)*(1-x^2)^(-3/2).
    {
      auto r = integ("x/sqrt((1-x^2)^5)", "x");
      test::check("IN-51b x/sqrt((1-x^2)^5) -> Complete",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-51b derivative @ x=0.5", r,
                              "x/sqrt((1-x^2)^5)", 0.5);
    }

    // ── IN-52: the GENERAL power rule (try_power_rule). It reads the rational
    // exponent p of an inner g straight from the integrand's power structure
    // (f = A * g^p, A = c * g') instead of enumerating exponents, so any
    // rational p works — not just the integer fast path. The Mul form with an
    // explicit fractional exponent is the case the old integer kernel missed.
    {
      auto r = integ("x*(1-x^2)^(-3/2)", "x");
      test::check("IN-52 x*(1-x^2)^(-3/2) -> Complete (general power rule)",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-52 derivative @ x=0.5", r,
                              "x*(1-x^2)^(-3/2)", 0.5);
    }
    // IN-52b: sqrt(g) with a coefficient — the radical rules were
    // coefficient-sensitive (2*x*sqrt(1-x^2) used to decline); the power rule
    // recognises sqrt(g) = g^(1/2) on its natural domain g >= 0 and fires for
    // any constant. (sqrt(g^n), n != 1, is deliberately left to the radical
    // rules: sqrt(g^2) = |g| and the power rule must not fabricate it.)
    {
      auto r = integ("2*x*sqrt(1-x^2)", "x");
      test::check("IN-52b 2*x*sqrt(1-x^2) -> Complete (sqrt(g) any coefficient)",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-52b derivative @ x=0.5", r,
                              "2*x*sqrt(1-x^2)", 0.5);
    }
    // IN-52c: honest decline — (1-x^2)^(-3/2) alone has no g' factor (A = 1 is
    // not proportional to g' = -2x), so the power rule must NOT fire.
    {
      auto r = integ("(1-x^2)^(-3/2)", "x");
      test::check("IN-52c (1-x^2)^(-3/2) declines (no g' factor)",
                  r.completion != IntegrationCompletion::Complete,
                  r.primitive ? r.primitive->print() : "declined as expected");
    }

    // ── IN-53: transcendental × algebraic parts (try_trans_parts). The
    // canonical case: ∫x·asin(x)/(1-x²)^(3/2)dx. By parts with T = asin(x),
    // dv = x·(1-x²)^(-3/2)dx, V = ∫dv = (1-x²)^(-1/2) (the power rule), the
    // residual ∫V·T′ = ∫1/(1-x²)dx is rational → log form. Result
    // asin(x)/sqrt(1-x²) − ½log|x+1| + ½log|x−1| ≡ asin(x)/sqrt(1-x²)
    // − atanh(x) ≡ asin(x)/sqrt(1-x²) − ½log|(1+x)/(1−x)|.
    {
      auto r = integ("x*asin(x)/(1-x^2)^(3/2)", "x");
      test::check("IN-53 x*asin(x)/(1-x^2)^(3/2) -> Complete (trans parts)",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-53 derivative @ x=0.5", r,
                              "x*asin(x)/(1-x^2)^(3/2)", 0.5);
    }
    // IN-53b: the sibling ∫x·asin(x)/sqrt(1-x²)dx = x − asin(x)·sqrt(1-x²)
    // (V = ∫x/sqrt(1-x²)dx = −sqrt(1-x²); residual ∫(−sqrt(1-x²))·
    // (1/sqrt(1-x²))dx = ∫−1 dx = −x).
    {
      auto r = integ("x*asin(x)/sqrt(1-x^2)", "x");
      test::check("IN-53b x*asin(x)/sqrt(1-x^2) -> Complete",
                  r.completion == IntegrationCompletion::Complete && r.primitive,
                  r.primitive ? r.primitive->print() : r.diagnostic);
      assert_deriv_matches_at("IN-53b derivative @ x=0.5", r,
                              "x*asin(x)/sqrt(1-x^2)", 0.5);
    }
    // IN-53c: honest decline — ∫atan(x)/(1+x²)^(3/2)dx needs V = ∫(1+x²)^(-3/2)dx
    // (a QR12-family reduction the engine does not have yet), so the parts
    // strategy must decline rather than fabricate. (Documented in
    // SQRT_INTEGRALS_VALIDATION.md; the corrected primitive is
    // (x·atan(x)+1)/sqrt(1+x²).)
    {
      auto r = integ("atan(x)/(1+x^2)^(3/2)", "x");
      test::check("IN-53c atan(x)/(1+x^2)^(3/2) declines (V not integrable)",
                  r.completion != IntegrationCompletion::Complete,
                  r.primitive ? r.primitive->print() : "declined as expected");
    }

}

auto run_integration() -> void { in_suite(); }

} // namespace expr_tests
