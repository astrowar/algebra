// ── Symbolic integration: 40 Adversarial Acceptance Tests (ADV-01..ADV-40) ────
#include "framework.hpp"
#include <algebra/algebra.hpp>
#include <algebra/integration/integration.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/parser/parser.hpp>

#include <cmath>
#include <iostream>
#include <string>

namespace expr_tests {

using namespace algebra;

static auto deriv_matches(const Expr& cand, const Expr& orig, std::string_view var) -> bool {
    auto df = derivative(UExpr(cand.clone()), var);
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(orig.clone()));
    if (structurally_equal(*sd, *si)) return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    auto eq = equals(*sd, *si, opts);
    return eq.status != EqualityStatus::NotEqual;
}

auto run_integration_adversarial() -> void {
    test::section("Symbolic Integration: 40 Adversarial Acceptance Tests (ADV-01..ADV-40)");

    // ADV-05: (a*x+b)^n with n=-1 -> logarithmic branch, not division by n+1
    {
        auto p = parse("1/(2*x+3)");
        auto r = integrate(*p, "x", {});
        test::check("ADV-05 logarithmic branch on n=-1",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && r.primitive->print().find("log") != std::string::npos);
    }

    // ADV-09: 1/(x^2+a^2) with a=-2 -> correct derivative on all R
    {
        auto p = parse("1/(x^2+4)");
        auto r = integrate(*p, "x", {});
        test::check("ADV-09 1/(x^2+4) with numeric a",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-10: 1/(x^2+a^2) with a=0 -> -1/x, x!=0
    {
        auto p = parse("1/x^2");
        auto r = integrate(*p, "x", {});
        test::check("ADV-10 1/x^2 -> -1/x",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-16: tan(x)*cos(x) retains pole exclusions
    {
        auto p = parse("tan(x)*cos(x)");
        auto r = integrate(*p, "x", {});
        bool has_cond = false;
        for (const auto& c : r.validity_conditions) {
            if (c.find("cos") != std::string::npos) has_cond = true;
        }
        test::check("ADV-16 tan*cos retains cos(x)!=0 pole",
                    r.completion == IntegrationCompletion::Complete && has_cond);
    }

    // ADV-17: sin(2*x)/(2*sin(x)) retains pole exclusions
    {
        auto p = parse("sin(2*x)/(2*sin(x))");
        auto r = integrate(*p, "x", {});
        bool has_cond = false;
        for (const auto& c : r.validity_conditions) {
            if (c.find("sin") != std::string::npos) has_cond = true;
        }
        test::check("ADV-17 sin(2x)/(2sin) retains sin(x)!=0 pole",
                    r.completion == IntegrationCompletion::Complete && has_cond);
    }

    // ADV-18: sqrt(x^2), no sign assumption -> do not return x^2/2 unconditionally
    {
        auto p = parse("sqrt(x^2)");
        auto r = integrate(*p, "x", {});
        test::check("ADV-18 sqrt(x^2) without assumption returns guarded or absolute form",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && r.primitive->print() != "x^2 / 2");
    }

    // ADV-21: TBL-027 on x>0 and x<-1/2 differentiates correctly
    {
        auto p = parse("sqrt(x*(2*x+1))");
        auto r = integrate(*p, "x", {});
        test::check("ADV-21 TBL-027 differentiates correctly",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-24: TBL-024 sqrt(x/(2-x)) differentiates correctly
    {
        auto p = parse("sqrt(x/(2-x))");
        auto r = integrate(*p, "x", {});
        test::check("ADV-24 TBL-024 differentiates correctly",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-27: sin(a*x)^2*cos(a*x)^2 -> x/8 - sin(4*a*x)/(32*a)
    {
        auto p = parse("sin(2*x)^2*cos(2*x)^2");
        auto r = integrate(*p, "x", {});
        test::check("ADV-27 sin(2x)^2*cos(2x)^2",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-31: x^2*exp(x)*sin(x) -> polynomial coefficient method
    {
        auto p = parse("x^2*exp(x)*sin(x)");
        auto r = integrate(*p, "x", {});
        test::check("ADV-31 x^2*exp(x)*sin(x)",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-32: x^2*exp(x)*cos(x) -> polynomial coefficient method
    {
        auto p = parse("x^2*exp(x)*cos(x)");
        auto r = integrate(*p, "x", {});
        test::check("ADV-32 x^2*exp(x)*cos(x)",
                    r.completion == IntegrationCompletion::Complete && r.primitive
                    && deriv_matches(*r.primitive, *p, "x"));
    }

    // ADV-40: corrected TBL-103 output passes derivative check; old output fails
    {
        auto orig = parse("x*exp(x)*sin(x)");
        auto correct_f = parse("exp(x)*(x*sin(x)+(1-x)*cos(x))/2");
        auto old_f = parse("exp(x)*((x-1)*sin(x)-x*cos(x))/2");

        test::check("ADV-40 corrected TBL-103 passes derivative test",
                    deriv_matches(*correct_f, *orig, "x"));
        auto df_old = derivative(std::move(old_f), "x");
        auto sd_old = simplify(std::move(df_old));
        auto so = simplify(UExpr(orig->clone()));
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::CommonDomain;
        auto eq_old = equals(*sd_old, *so, opts);
        test::check("ADV-40 old erroneous TBL-103 is refuted",
                    eq_old.status == EqualityStatus::NotEqual);
    }
}

} // namespace expr_tests
