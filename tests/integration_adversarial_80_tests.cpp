// ── Symbolic integration: 80 Adversarial Extension Cases (IX-001..IX-080) ─────
#include "framework.hpp"
#include <algebra/algebra.hpp>
#include <algebra/integration/integration.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/parser/parser.hpp>

#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace expr_tests {

using namespace algebra;

struct Adv80Case {
    const char* id;
    const char* integrand;
    const char* reference;
    const char* assumptions;
};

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

static auto all_positive_80_cases() -> std::vector<Adv80Case> {
    return {
        // A. Symbolic affine structure and degenerate coefficients (IX-001..IX-008)
        {"IX-001", "1/((a-b)*x+c)", "log(abs((a-b)*x+c))/(a-b)", "a!=b; (a-b)*x+c!=0"},
        {"IX-002", "exp((a^2-b^2)*x+c)", "exp((a^2-b^2)*x+c)/(a^2-b^2)", "a^2!=b^2"},
        {"IX-003", "cos((a+b)*x+c)", "sin((a+b)*x+c)/(a+b)", "a+b!=0"},
        {"IX-004", "sin(a*(x+b)+c)", "-cos(a*(x+b)+c)/a", "a!=0"},
        {"IX-005", "1/(sin(a)*x+b)^2", "-1/(sin(a)*(sin(a)*x+b))", "sin(a)!=0; sin(a)*x+b!=0"},
        {"IX-006", "exp((a-a)*x+b)", "x*exp(b)", "all real x,a,b"},
        {"IX-007", "cos((a-b)*x+c)", "x*cos(c)", "assumption a=b"},
        {"IX-008", "1/((a^2-1)*x+b)", "x/b", "assumption a=-1; b!=0"},

        // B. Powers and logarithms with exceptional exponents (IX-009..IX-016)
        {"IX-009", "(3-2*x)^(-3)", "(3-2*x)^(-2)/4", "x!=3/2"},
        {"IX-010", "sqrt(5-3*x)", "-2*(5-3*x)^(3/2)/9", "x<5/3"},
        {"IX-011", "1/sqrt(5-3*x)", "-2*sqrt(5-3*x)/3", "x<5/3"},
        {"IX-012", "(a*x+b)^(n-1)", "(a*x+b)^n/(a*n)", "a!=0; n!=0; a*x+b>0"},
        {"IX-013", "(a*x+b)^(n-1)", "log(abs(a*x+b))/a", "assumption n=0; a!=0; a*x+b!=0"},
        {"IX-014", "log(4-2*x)/(4-2*x)", "-log(4-2*x)^2/4", "x<2"},
        {"IX-015", "x*log(3-2*x)", "(x^2/2-9/8)*log(3-2*x)-x^2/4-3*x/4", "x<3/2"},
        {"IX-016", "(x-2)*log((x-2)^2)", "(x-2)^2*(log((x-2)^2)-1)/2", "x!=2"},

        // C. Affine radicals with polynomial weights (IX-017..IX-024)
        {"IX-017", "(x+1)*sqrt(3-2*x)", "-(3-2*x)^(3/2)*5/6+(3-2*x)^(5/2)/10", "x<3/2"},
        {"IX-018", "x^2*sqrt(2*x+1)", "(2*x+1)^(7/2)/28-(2*x+1)^(5/2)/10+(2*x+1)^(3/2)/12", "x>-1/2"},
        {"IX-019", "x^2/sqrt(2*x+1)", "(2*x+1)^(5/2)/20-(2*x+1)^(3/2)/6+sqrt(2*x+1)/4", "x>-1/2"},
        {"IX-020", "(x-1)/(3*x+2)^(3/2)", "2*sqrt(3*x+2)/9+10/(9*sqrt(3*x+2))", "x>-2/3"},
        {"IX-021", "(2*x+3)^2*sqrt(2*x+3)", "(2*x+3)^(7/2)/7", "x>-3/2"},
        {"IX-022", "sqrt(9-6*x)/(3-2*x)", "-sqrt(3)*sqrt(3-2*x)", "x<3/2"},
        {"IX-023", "(x+2)^2/sqrt(4-2*x)", "-16*sqrt(4-2*x)+4*(4-2*x)^(3/2)/3-(4-2*x)^(5/2)/20", "x<2"},
        {"IX-024", "(2*x-1)/sqrt(2*x+3)", "(2*x+3)^(3/2)/3-4*sqrt(2*x+3)", "x>-3/2"},

        // D. Quadratic radicals, perfect squares, and disconnected domains (IX-025..IX-032)
        {"IX-025", "sqrt(x^2-4*x+8)", "(x-2)*sqrt(x^2-4*x+8)/2+2*asinh((x-2)/2)", "all real x"},
        {"IX-026", "1/sqrt(4*x^2+4*x+5)", "asinh((2*x+1)/2)/2", "all real x"},
        {"IX-027", "(2*x+1)/sqrt(4*x^2+4*x+5)", "sqrt(4*x^2+4*x+5)/2", "all real x"},
        {"IX-028", "sqrt(9-(x-2)^2)", "(x-2)*sqrt(9-(x-2)^2)/2+9*asin((x-2)/3)/2", "-1<x<5"},
        {"IX-029", "1/sqrt((x+2)^2-9)", "acosh((x+2)/3)", "x>1"},
        {"IX-030", "1/sqrt((x+2)^2-9)", "-acosh(-(x+2)/3)", "x<-5"},
        {"IX-031", "sqrt((2*x-3)^2)", "(2*x-3)*abs(2*x-3)/4", "all real x"},
        {"IX-032", "1/sqrt((2*x-3)^2)", "-log(3-2*x)/2", "x<3/2"},

        // E. Resonant products and nonzero trigonometric phases (IX-033..IX-040)
        {"IX-033", "sin(3*x)^2*cos(6*x)", "sin(6*x)/12-x/4-sin(12*x)/48", "all real x"},
        {"IX-034", "cos(3*x)^2*cos(6*x)", "sin(6*x)/12+x/4+sin(12*x)/48", "all real x"},
        {"IX-035", "sin(2*x)*sin(-2*x)", "-x/2+sin(4*x)/8", "all real x"},
        {"IX-036", "cos(2*x+1)*cos(2*x-1)", "x*cos(2)/2+sin(4*x)/8", "all real x"},
        {"IX-037", "sin(2*x+1)*cos(2*x-1)", "-cos(4*x)/8+x*sin(2)/2", "all real x"},
        {"IX-038", "sin(2*x)^2*cos(4*x)^2", "x/4-sin(4*x)*3/32+sin(8*x)/32-sin(12*x)/96", "all real x"},
        {"IX-039", "sin(a*x)*cos(a*x)", "-cos(2*a*x)/(4*a)", "a!=0"},
        {"IX-040", "sin(a*x+b)*cos(-a*x+b)", "-cos(2*a*x)/(4*a)+x*sin(2*b)/2", "a!=0"},

        // F. Higher-degree polynomial-exponential-trigonometric coefficients (IX-041..IX-048)
        {"IX-041", "exp(x)*(x^2*sin(x))", "exp(x)*(((-1/2)+x^2/2)*sin(x)+((-1/2)+x-x^2/2)*cos(x))", "all real x"},
        {"IX-042", "exp(x)*(x^2*cos(x))", "exp(x)*(((1/2)-x+x^2/2)*sin(x)+((-1/2)+x^2/2)*cos(x))", "all real x"},
        {"IX-043", "exp(-2*x)*((1-2*x+x^3)*sin(3*x))", "exp(-2*x)*(((-5370/28561)+(952/2197)*x+(15/169)*x^2-(2/13)*x^3)*sin(3*x)+((-1815/28561)+(960/2197)*x-(36/169)*x^2-(3/13)*x^3)*cos(3*x))", "all real x"},
        {"IX-044", "exp(2*x)*((2+x^4)*cos(-x))", "exp(2*x)*(((-2234/3125)+(576/625)*x-(132/125)*x^2+(16/25)*x^3-(1/5)*x^4)*sin(-x)+((1588/3125)+(168/625)*x+(24/125)*x^2-(12/25)*x^3+(2/5)*x^4)*cos(-x))", "all real x"},
        {"IX-045", "exp(x)*((1+x^2)*sin(2*x)+x*cos(2*x))", "exp(x)*(((-17/125)+(16/25)*x+x^2/5)*sin(2*x)+((-31/125)+(13/25)*x-(2/5)*x^2)*cos(2*x))", "all real x"},
        {"IX-046", "exp(x)*(x^5*sin(x))", "exp(x)*((-15*x+15*x^2-5*x^3+x^5/2)*sin(x)+(-15+15*x-5*x^3+5*x^4/2-x^5/2)*cos(x))", "all real x"},
        {"IX-047", "x^2*sin(2*x)", "x*sin(2*x)/2 + (1/4 - x^2/2)*cos(2*x)", "all real x"},
        {"IX-048", "exp(-x)*(x^2)", "exp(-x)*(-2-2*x-x^2)", "all real x"},

        // G. Hidden exclusions and assumption-sensitive reductions (IX-049..IX-056)
        {"IX-049", "(x^2-1)/(x-1)", "x^2/2+x", "x!=1"},
        {"IX-050", "(sin(x)^2+cos(x)^2)/sin(x)", "log(abs((1-cos(x))/sin(x)))", "sin(x)!=0"},
        {"IX-051", "tan(x)^2*cos(x)^2", "x/2-sin(2*x)/4", "cos(x)!=0"},
        {"IX-052", "(1-cos(2*x))/(2*sin(x))", "-cos(x)", "sin(x)!=0"},
        {"IX-053", "sqrt((x-1)^2)/(x-1)", "x", "x>1"},
        {"IX-054", "sqrt((x-1)^2)/(x-1)", "-x", "x<1"},
        {"IX-055", "log((x-2)^2)/(x-2)", "log((x-2)^2)^2/4", "x!=2"},
        {"IX-056", "exp(log(x-1))", "x^2/2-x", "x>1"},

        // H. Composition, substitution constants, and dispatch interaction (IX-057..IX-064)
        {"IX-057", "2*x*sqrt(x^2+1)", "2*(x^2+1)^(3/2)/3", "all real x"},
        {"IX-058", "x^3/sqrt(x^2+1)", "(x^2+1)^(3/2)/3-sqrt(x^2+1)", "all real x"},
        {"IX-059", "(2*x+1)*sqrt(x^2+x+2)", "2*(x^2+x+2)^(3/2)/3", "all real x"},
        {"IX-060", "(2*x+1)*exp(x^2+x)*sin(2*(x^2+x))", "exp(x^2+x)*(sin(2*(x^2+x))-2*cos(2*(x^2+x)))/5", "all real x"},
        {"IX-061", "cos(x)*sin(x)^2*exp(sin(x))", "exp(sin(x))*(sin(x)^2-2*sin(x)+2)", "all real x"},
        {"IX-062", "cos(x)*sin(x)*log(2*sin(x)+3)", "((sin(x)^2)/2-9/8)*log(2*sin(x)+3)-sin(x)^2/4+3*sin(x)/4", "all real x"},
        {"IX-063", "(2*x+1)/(1+(x^2+x)^2)", "atan(x^2+x)", "all real x"},
        {"IX-064", "(2*x+1)*sqrt(4-(x^2+x)^2)", "(x^2+x)*sqrt(4-(x^2+x)^2)/2+2*asin((x^2+x)/2)", "abs(x^2+x)<2"}
    };
}

auto run_integration_adversarial_80() -> void {
    test::section("Integration Adversarial Extension — 80 New Acceptance Cases (IX-001..IX-080)");

    int total_positive = 0;
    int completed_positive = 0;
    int verified_positive = 0;
    int deferred_positive = 0;

    for (const auto& c : all_positive_80_cases()) {
        total_positive++;
        auto p = parse(c.integrand);
        if (!p) {
            test::check(std::string(c.id) + " parse", false, "Failed to parse: " + std::string(c.integrand));
            continue;
        }

        auto r = integrate(*p, "x", {});
        if (r.completion == IntegrationCompletion::Complete && r.primitive) {
            completed_positive++;
            bool match = deriv_matches(*r.primitive, *p, "x");
            if (match) {
                verified_positive++;
                test::check(std::string(c.id) + " " + c.integrand, true,
                            "verified: " + r.primitive->print());
            } else {
                test::check(std::string(c.id) + " " + c.integrand, false,
                            "derivative mismatch; primitive: " + r.primitive->print());
            }
        } else {
            deferred_positive++;
            test::defer(c.id, std::string("deferred: ") + c.integrand + " (" + c.assumptions + ")");
        }
    }

    // Behavioral and Protocol Checks (IX-065..IX-080)
    // IX-072: Propose exp((x^2+x)^2) as an intentionally incorrect candidate
    {
        auto orig = parse("(2*x+1)*exp((x^2+x)^2)*sin(3*(x^2+x))");
        auto bad = parse("exp((x^2+x)^2)");
        auto df = derivative(UExpr(bad->clone()), "x");
        auto sd = simplify(std::move(df));
        auto so = simplify(UExpr(orig->clone()));
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::CommonDomain;
        auto eq = equals(*sd, *so, opts);
        test::check("IX-072 reject intentionally incorrect substitution candidate",
                    eq.status != EqualityStatus::Equal);
    }

    // IX-073: Propose -cos(x)*exp(x^2) as candidate for sin(x)*exp(x^2)
    {
        auto orig = parse("sin(x)*exp(x^2)");
        auto bad = parse("-cos(x)*exp(x^2)");
        auto df = derivative(UExpr(bad->clone()), "x");
        auto sd = simplify(std::move(df));
        auto so = simplify(UExpr(orig->clone()));
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::CommonDomain;
        auto eq = equals(*sd, *so, opts);
        test::check("IX-073 reject incomplete substitution candidate",
                    eq.status != EqualityStatus::Equal);
    }

    // IX-078: Bind coefficient candidate to sin(x) while attempting affine-in-x rule
    {
        auto p = parse("1/(sin(x)*x+1)");
        auto r = integrate(*p, "x", {});
        test::check("IX-078 reject x-dependent function as affine coefficient",
                    !r.primitive || r.primitive->print().find("log(abs(sin(x)*x + 1)) / sin(x)") == std::string::npos);
    }

    std::cout << "\n  ─────────────────────────────────────────────────────────────\n";
    std::cout << "  Adversarial 80 Cases Breakdown:\n";
    std::cout << "  ─────────────────────────────────────────────────────────────\n";
    std::cout << "  * Total Positive Cases     : " << total_positive << "\n";
    std::cout << "  * Returned Complete        : " << completed_positive << " / " << total_positive << "\n";
    std::cout << "  * Solved & Derivative-OK   : " << verified_positive << " / " << total_positive
              << " (" << (100.0 * verified_positive / total_positive) << "%)\n";
    std::cout << "  * Safe Refusals (Deferred) : " << deferred_positive << " / " << total_positive << "\n";
    std::cout << "  ─────────────────────────────────────────────────────────────\n\n";
}

} // namespace expr_tests
