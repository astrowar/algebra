// GENERATED FILE — do not edit by hand.
// Source of truth: tests/data/formulas_gerais_2_02.tsv
// Regenerate:     python tools/gen_formula_matrix.py tests/data/formulas_gerais_2_02.tsv tests/integration_formula_matrix_tests.cpp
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

namespace expr_tests {

using namespace algebra;

namespace {

// The oracle (same shape as integration_engine_tests.cpp / integ_matrix_probe).
auto fg_deriv_ok(const UExpr& candidate, const Expr& integrand, std::string_view var) -> bool {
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
}

struct FgCase {
    std::string_view id;
    std::string_view rule;
    std::string_view level;
    std::string_view kind;
    std::string_view var;
    std::string_view input;
    std::string_view expected;   // "-" when the row carries no antiderivative
};

}  // namespace

auto run_formula_matrix() -> void {
    test::section("§2.02 general formulas (FG matrix)");

    static const FgCase cases[] = {
        {"R01-001", "1", "basic", "integrate", "x", "7*cos(x)", "7*sin(x)"},  // R01-001 rule #1, basic
        {"R01-002", "1", "basic", "integrate", "x", "-3*exp(x)/7", "-3*exp(x)/7"},  // R01-002 rule #1, basic
        {"R01-003", "1", "edge", "integrate", "x", "0", "0"},  // R01-003 rule #1, edge, zero multiplier
        {"R01-004", "1", "symbolic", "integrate", "x", "a*sin(x)", "-a*cos(x)"},  // R01-004 rule #1, symbolic, a constant in x
        {"R02-001", "2", "basic", "integrate", "x", "3*x^2 + exp(x) - 4*sin(x)", "x^3 + exp(x) + 4*cos(x)"},  // R02-001 rule #2, basic
        {"R02-002", "2", "edge", "integrate", "x", "-x + x", "0"},  // R02-002 rule #2, edge, cancellation
        {"R02-003", "2", "symbolic", "integrate", "x", "a*x + b*cos(x)", "a*x^2/2 + b*sin(x)"},  // R02-003 rule #2, symbolic
        {"R03-001", "3", "basic", "integrate", "x", "3*x^2 + cos(x)", "x^3 + sin(x)"},  // R03-001 rule #3, basic, oracle check
        {"R04-001", "4", "basic", "integrate", "x", "3*x^2 + cos(x)", "x^3 + sin(x)"},  // R04-001 rule #4, basic
        {"R03-002", "3", "basic", "integrate", "x", "2*x*exp(x^2)", "exp(x^2)"},  // R03-002 rule #3, basic, oracle check
        {"R04-002", "4", "basic", "integrate", "x", "2*x*exp(x^2)", "exp(x^2)"},  // R04-002 rule #4, basic
        {"R03-003", "3", "basic", "integrate", "x", "2*x/(x^2 + 1)", "log(x^2 + 1)"},  // R03-003 rule #3, basic, oracle check
        {"R04-003", "4", "basic", "integrate", "x", "2*x/(x^2 + 1)", "log(x^2 + 1)"},  // R04-003 rule #4, basic
        {"R03-004", "3", "basic", "integrate", "x", "-2*x^2/(x^2 + 1)^2 + 1/(x^2 + 1)", "x/(x^2 + 1)"},  // R03-004 rule #3, basic, oracle check
        {"R04-004", "4", "basic", "integrate", "x", "-2*x^2/(x^2 + 1)^2 + 1/(x^2 + 1)", "x/(x^2 + 1)"},  // R04-004 rule #4, basic
        {"R04-005", "4", "composition", "integrate", "x", "exp(x)*cos(exp(x))", "sin(exp(x))"},  // R04-005 rule #4, composition
        {"R04-006", "4", "edge", "integrate", "x", "0", "5"},  // R04-006 rule #4, edge, any constant primitive
        {"R05-001", "5", "basic", "integrate", "x", "x*exp(x)", "(x - 1)*exp(x)"},  // R05-001 rule #5, basic
        {"R05-002", "5", "basic", "integrate", "x", "x*cos(x)", "x*sin(x) + cos(x)"},  // R05-002 rule #5, basic
        {"R05-003", "5", "basic", "integrate", "x", "log(x)", "x*log(x) - x"},  // R05-003 rule #5, basic
        {"R05-004", "5", "basic", "integrate", "x", "x*log(x)", "x^2*log(x)/2 - x^2/4"},  // R05-004 rule #5, basic
        {"R05-005", "5", "basic", "integrate", "x", "x*exp(-x)", "(-x - 1)*exp(-x)"},  // R05-005 rule #5, basic
        {"R06-001", "6", "composition", "integrate", "x", "x^2*exp(x)", "(x^2 - 2*x + 2)*exp(x)"},  // R06-001 rule #6, composition, order 2
        {"R06-002", "6", "composition", "integrate", "x", "x^3*exp(x)", "(x^3 - 3*x^2 + 6*x - 6)*exp(x)"},  // R06-002 rule #6, composition, order 3
        {"R06-003", "6", "stress", "integrate", "x", "x^5*exp(x)", "(x^5 - 5*x^4 + 20*x^3 - 60*x^2 + 120*x - 120)*exp(x)"},  // R06-003 rule #6, stress, order 5
        {"R06-004", "6", "stress", "integrate", "x", "x^8*exp(x)", "(x^8 - 8*x^7 + 56*x^6 - 336*x^5 + 1680*x^4 - 6720*x^3 + 20160*x^2 - 40320*x + 40320)*exp(x)"},  // R06-004 rule #6, stress, order 8
        {"R06-005", "6", "basic", "integrate", "x", "x^2*sin(x)", "-x^2*cos(x) + 2*x*sin(x) + 2*cos(x)"},  // R06-005 rule #6, basic
        {"R07-001", "7", "formal", "formal_reference", "t", "x", "Integral(2*t^3, t)"},  // R07-001 rule #7, formal, phi=t^2
        {"R07-002", "7", "composition", "integrate", "x", "2*x^3", "x^4/2"},  // R07-002 rule #7, composition, after substitution
        {"R07-003", "7", "formal", "formal_reference", "t", "exp(x)", "Integral(3*t^2*exp(t^3), t)"},  // R07-003 rule #7, formal, phi=t^3
        {"R07-004", "7", "composition", "integrate", "x", "3*x^2*exp(x^3)", "exp(x^3)"},  // R07-004 rule #7, composition
        {"R07-005", "7", "formal", "formal_reference", "t", "1/(x^2 + 1)", "Integral(1/((t + 1)^2 + 1), t)"},  // R07-005 rule #7, formal, phi=t+1
        {"R07-006", "7", "composition", "integrate", "x", "1/((x + 1)^2 + 1)", "atan(x + 1)"},  // R07-006 rule #7, composition
        {"R07-007", "7", "formal", "formal_reference", "t", "1/x", "Integral(1, t)"},  // R07-007 rule #7, formal, phi=exp(t)
        {"R07-008", "7", "composition", "integrate", "x", "1", "x"},  // R07-008 rule #7, composition
        {"R08-001", "8", "basic", "integrate", "x", "2*x*(x^2 + 1)^3", "(x^2 + 1)^4/4"},  // R08-001 rule #8, basic
        {"R08-002", "8", "edge", "integrate", "x", "2*x/(x^2 + 1)", "log(x^2 + 1)"},  // R08-002 rule #8, edge, n=-1
        {"R08-003", "8", "edge", "integrate", "x", "2*x/(x^2 + 1)^2", "-1/(x^2 + 1)"},  // R08-003 rule #8, edge, n=-2
        {"R08-004", "8", "symbolic", "integrate", "x", "2*x*(x^2 + 1)^n", "(x^2 + 1)^(n + 1)/(n + 1)"},  // R08-004 rule #8, symbolic
        {"R09-001", "9", "basic", "integrate", "x", "2*x*(3*x^2 + 7)^4", "(3*x^2 + 7)^5/15"},  // R09-001 rule #9, basic
        {"R09-002", "9", "edge", "integrate", "x", "2*x/(3*x^2 + 7)", "log(3*x^2 + 7)/3"},  // R09-002 rule #9, edge, n=-1
        {"R09-003", "9", "edge", "integrate", "x", "686*x", "343*x^2"},  // R09-003 rule #9, edge, a=0 branch
        {"R09-004", "9", "symbolic", "integrate", "x", "2*x*(a*x^2 + b)^n", "(a*x^2 + b)^(n + 1)/(a*(n + 1))"},  // R09-004 rule #9, symbolic
        {"R10-001", "10", "basic", "integrate", "x", "2*x/sqrt(3*x^2 + 7)", "2*sqrt(3*x^2 + 7)/3"},  // R10-001 rule #10, basic
        {"R10-002", "10", "edge", "integrate", "x", "2*sqrt(7)*x/7", "sqrt(7)*x^2/7"},  // R10-002 rule #10, edge, a=0 separate case
        {"R10-003", "10", "edge", "integrate", "x", "2*x/sqrt(7 - 3*x^2)", "-2*sqrt(7 - 3*x^2)/3"},  // R10-003 rule #10, edge, negative a
        {"R11-001", "11", "basic", "integrate", "x", "(-x^2 + 2*x*(x + 1) - 1)/(x + 1)^2", "(x^2 + 1)/(x + 1)"},  // R11-001 rule #11, basic
        {"R11-002", "11", "basic", "integrate", "x", "((x + 2)*exp(x) - exp(x))/(x + 2)^2", "exp(x)/(x + 2)"},  // R11-002 rule #11, basic
        {"R11-003", "11", "edge", "integrate", "x", "0", "1"},  // R11-003 rule #11, edge, f=phi any constant
        {"R12-001", "12", "basic", "integrate", "x", "(-x^2 + 2*x*(x + 1) - 1)/((x + 1)*(x^2 + 1))", "log((x^2 + 1)/(x + 1))"},  // R12-001 rule #12, basic
        {"R12-002", "12", "algebraic", "integrate", "x", "-1/(x + 1) + 1/x", "log(x/(x + 1))"},  // R12-002 rule #12, algebraic
        {"R12-003", "12", "edge", "integrate", "x", "0", "0"},  // R12-003 rule #12, edge, f=phi
        {"R12-004", "12", "edge", "integrate", "x", "-1/(x + 1) + 1/x", "log(x/(x + 1))"},  // R12-004 rule #12, edge, negative ratio needs abs
        {"R13-001", "13", "basic", "integrate", "x", "1/(x*(x + 2))", "log(x)/2 - log(x + 2)/2"},  // R13-001 rule #13, basic
        {"R13-002", "13", "edge", "integrate", "x", "1/(x*(x - 2))", "-log(x)/2 + log(x - 2)/2"},  // R13-002 rule #13, edge, minus branch
        {"R14-001", "14", "basic", "integrate", "x", "1/sqrt(x^2 + 4)", "asinh(x/2)"},  // R14-001 rule #14, basic
        {"R14-002", "14", "basic", "integrate", "x", "2*x/sqrt(x^4 + 9)", "log(x^2 + sqrt(x^4 + 9))"},  // R14-002 rule #14, basic
        {"R14-003", "14", "edge", "integrate", "x", "1/x", "log(x)"},  // R14-003 rule #14, edge, a=0 f positive
        {"R14-004", "14", "edge", "integrate", "x", "-1/x", "-log(x)"},  // R14-004 rule #14, edge, a=0 f=-x sign branch
        {"R14-005", "14", "edge", "integrate", "x", "1/sqrt(x^2 - 4)", "acosh(x/2)"},  // R14-005 rule #14, edge
        {"R14-006", "14", "edge", "integrate", "x", "-1/sqrt(x^2 - 4)", "-acosh(x/2)"},  // R14-006 rule #14, edge
        {"R15-001", "15", "basic", "integrate", "x", "x/((x + 2)*(x + 3))", "-2*log(x + 2) + 3*log(x + 3)"},  // R15-001 rule #15, basic
        {"R15-002", "15", "edge", "integrate", "x", "x/(x + 2)^2", "log(x + 2) + 2/(x + 2)"},  // R15-002 rule #15, edge, a=b
        {"R15-003", "15", "edge", "integrate", "x", "1/(x + 3)", "log(x + 3)"},  // R15-003 rule #15, edge, a=0 b=3
        {"R15-004", "15", "edge", "integrate", "x", "1/x", "log(x)"},  // R15-004 rule #15, edge, a=b=0
        {"R16-001", "16", "basic", "integrate", "x", "x/(x + 2)^3", "-1/(x + 2) + (x + 2)^(-2)"},  // R16-001 rule #16, basic
        {"R16-002", "16", "edge", "integrate", "x", "x/(x + 2)", "x - 2*log(x + 2)"},  // R16-002 rule #16, edge, n=1
        {"R16-003", "16", "edge", "integrate", "x", "x", "x^2/2"},  // R16-003 rule #16, edge, n=0
        {"R16-004", "16", "edge", "integrate", "x", "x*(x + 2)", "x^3/3 + x^2"},  // R16-004 rule #16, edge, n=-1
        {"R17-001", "17", "basic", "integrate", "x", "2*x/(9*x^4 + 4)", "atan(3*x^2/2)/6"},  // R17-001 rule #17, basic
        {"R17-002", "17", "basic", "integrate", "x", "1/(9*x^2 + 4)", "atan(3*x/2)/6"},  // R17-002 rule #17, basic
        {"R17-003", "17", "edge", "integrate", "x", "1/(9*x^2)", "-1/(9*x)"},  // R17-003 rule #17, edge, p=0 inverse power
        {"R17-004", "17", "edge", "integrate", "x", "1/4", "x/4"},  // R17-004 rule #17, edge, q=0 constant denominator (dataset originally 0.25)
        {"R17-005", "17", "symbolic", "integrate", "x", "1/(p^2 + q^2*x^2)", "atan(q*x/p)/(p*q)"},  // R17-005 rule #17, symbolic
        {"R17-006", "17", "edge", "integrate", "x", "1/(9*x^2 + 4)", "atan(3*x/2)/6"},  // R17-006 rule #17, edge, q<0
        {"R01-005", "1", "formal", "formal_reference", "x", "a*f(x)", "a*Integral(f(x), x)"},  // R01-005 rule #1, formal
        {"R02-004", "2", "formal", "formal_reference", "x", "a*f(x) - b*h(x)", "a*Integral(f(x), x) - b*Integral(h(x), x)"},  // R02-004 rule #2, formal
        {"R03-005", "3", "formal", "formal_reference", "x", "Integral(f(x), x)", "f(x)"},  // R03-005 rule #3, formal
        {"R04-007", "4", "formal", "formal_reference", "x", "Derivative(f(x), x)", "f(x)"},  // R04-007 rule #4, formal
        {"R05-006", "5", "formal", "formal_reference", "x", "h(x)*Derivative(f(x), x)", "f(x)*h(x) - Integral(f(x)*Derivative(h(x), x), x)"},  // R05-006 rule #5, formal
        {"R06-006", "6", "formal", "formal_reference", "x", "h(x)*Derivative(f(x), (x, 2))", "-f(x)*Derivative(h(x), x) + h(x)*Derivative(f(x), x) + Integral(f(x)*Derivative(h(x), (x, 2)), x)"},  // R06-006 rule #6, formal, n=1 residual integral
        {"R06-007", "6", "formal", "formal_reference", "x", "h(x)*Derivative(f(x), (x, 3))", "f(x)*Derivative(h(x), (x, 2)) + h(x)*Derivative(f(x), (x, 2)) - Derivative(f(x), x)*Derivative(h(x), x) - Integral(f(x)*Derivative(h(x), (x, 3)), x)"},  // R06-007 rule #6, formal, n=2 residual
        {"R06-008", "6", "formal", "formal_reference", "x", "h(x)*Derivative(f(x), (x, 5))", "f(x)*Derivative(h(x), (x, 4)) + h(x)*Derivative(f(x), (x, 4)) - Derivative(f(x), x)*Derivative(h(x), (x, 3)) + Derivative(f(x), (x, 2))*Derivative(h(x), (x, 2)) - Derivative(f(x), (x, 3))*Derivative(h(x), x) - Integral(f(x)*Derivative(h(x), (x, 5)), x)"},  // R06-008 rule #6, formal, n=4 residual
        {"R06-009", "6", "formal", "formal_reference", "x", "h(x)*Derivative(f(x), (x, 8))", "-f(x)*Derivative(h(x), (x, 7)) + h(x)*Derivative(f(x), (x, 7)) + Derivative(f(x), x)*Derivative(h(x), (x, 6)) - Derivative(f(x), (x, 2))*Derivative(h(x), (x, 5)) + Derivative(f(x), (x, 3))*Derivative(h(x), (x, 4)) - Derivative(f(x), (x, 4))*Derivative(h(x), (x, 3)) + Derivative(f(x), (x, 5))*Derivative(h(x), (x, 2)) - Derivative(f(x), (x, 6))*Derivative(h(x), x) + Integral(f(x)*Derivative(h(x), (x, 8)), x)"},  // R06-009 rule #6, formal, n=7 residual
        {"R13-003", "13", "formal", "formal_reference", "x", "1/((f(x) + h(x))*f(x))", "-Integral(1/((f(x) + h(x))*h(x)), x) + Integral(1/(f(x)*h(x)), x)"},  // R13-003 rule #13, formal, sign +
        {"R13-004", "13", "formal", "formal_reference", "x", "1/((f(x) - h(x))*f(x))", "Integral(1/((f(x) - h(x))*h(x)), x) - Integral(1/(f(x)*h(x)), x)"},  // R13-004 rule #13, formal, sign -
        {"R15-005", "15", "formal", "formal_reference", "x", "f(x)/((a + f(x))*(b + f(x)))", "a*Integral(1/(a + f(x)), x)/(a - b) - b*Integral(1/(b + f(x)), x)/(a - b)"},  // R15-005 rule #15, formal
        {"R15-006", "15", "formal", "formal_reference", "x", "f(x)/(a + f(x))^2", "-a*Integral((a + f(x))^(-2), x) + Integral(1/(a + f(x)), x)"},  // R15-006 rule #15, formal, equal-parameter branch
        {"R16-005", "16", "formal", "formal_reference", "x", "(f(x) + h(x))*f(x)", "-Integral((f(x) + h(x))*h(x), x) + Integral((f(x) + h(x))^2, x)"},  // R16-005 rule #16, formal, n=-1
        {"R16-006", "16", "formal", "formal_reference", "x", "f(x)", "Integral(f(x) + h(x), x) - Integral(h(x), x)"},  // R16-006 rule #16, formal, n=0
        {"R16-007", "16", "formal", "formal_reference", "x", "f(x)/(f(x) + h(x))", "Integral(1, x) - Integral(h(x)/(f(x) + h(x)), x)"},  // R16-007 rule #16, formal, n=1
        {"R16-008", "16", "formal", "formal_reference", "x", "f(x)/(f(x) + h(x))^2", "-Integral(h(x)/(f(x) + h(x))^2, x) + Integral(1/(f(x) + h(x)), x)"},  // R16-008 rule #16, formal, n=2
        {"R16-009", "16", "formal", "formal_reference", "x", "f(x)/(f(x) + h(x))^5", "-Integral(h(x)/(f(x) + h(x))^5, x) + Integral((f(x) + h(x))^(-4), x)"},  // R16-009 rule #16, formal, n=5
        {"R08-005", "8", "formal", "formal_reference", "x", "f(x)^3*Derivative(f(x), x)", "f(x)^4/4"},  // R08-005 rule #8, formal, n=3
        {"R08-006", "8", "formal", "formal_reference", "x", "Derivative(f(x), x)/f(x)", "log(f(x))"},  // R08-006 rule #8, formal, n=-1
        {"R09-005", "9", "formal", "formal_reference", "x", "(a*f(x) + b)^2*Derivative(f(x), x)", "(a*f(x) + b)^3/(3*a)"},  // R09-005 rule #9, formal, n=2
        {"R10-004", "10", "formal", "formal_reference", "x", "Derivative(f(x), x)/sqrt(a*f(x) + b)", "2*sqrt(a*f(x) + b)/a"},  // R10-004 rule #10, formal
        {"R11-004", "11", "formal", "formal_reference", "x", "(-f(x)*Derivative(h(x), x) + h(x)*Derivative(f(x), x))/h(x)^2", "f(x)/h(x)"},  // R11-004 rule #11, formal
        {"R12-005", "12", "formal", "formal_reference", "x", "(-f(x)*Derivative(h(x), x) + h(x)*Derivative(f(x), x))/(f(x)*h(x))", "log(f(x)/h(x))"},  // R12-005 rule #12, formal
        {"R14-007", "14", "formal", "formal_reference", "x", "Derivative(f(x), x)/sqrt(a + f(x)^2)", "log(sqrt(a + f(x)^2) + f(x))"},  // R14-007 rule #14, formal
        {"R17-007", "17", "formal", "formal_reference", "x", "Derivative(f(x), x)/(p^2 + q^2*f(x)^2)", "atan(q*f(x)/p)/(p*q)"},  // R17-007 rule #17, formal
        {"R01-006", "1", "edge", "reject_binding", "x", "x*sin(x)", "-"},  // R01-006 rule #1, edge, bindings a=x,f=sin(x): coefficient depends on x
        {"R02-005", "2", "edge", "reject_binding", "x", "x*sin(x) + exp(x)", "-"},  // R02-005 rule #2, edge, bindings a=x: cannot extract as constant
        {"R07-009", "7", "edge", "reject_binding", "x", "x", "-"},  // R07-009 rule #7, edge, bindings phi(t)=3: not locally invertible
        {"R08-007", "8", "edge", "reject_binding", "x", "2*x/(x^2 + 1)", "-"},  // R08-007 rule #8, edge, power branch only; log branch valid
        {"R08-008", "8", "edge", "reject_binding", "x", "(x^2 + 1)^3", "-"},  // R08-008 rule #8, edge, missing derivative factor 2*x
        {"R09-006", "9", "edge", "reject_binding", "x", "98*x", "-"},  // R09-006 rule #9, edge, division by a=0 in printed formula
        {"R09-007", "9", "edge", "reject_binding", "x", "2*x/(3*x^2 + 7)", "-"},  // R09-007 rule #9, edge, division by n+1=0; use log branch
        {"R10-005", "10", "edge", "reject_binding", "x", "2*sqrt(7)*x/7", "-"},  // R10-005 rule #10, edge, division by a=0
        {"R11-005", "11", "edge", "reject_binding", "x", "2*x/(x + 1)^2", "-"},  // R11-005 rule #11, edge, numerator is not fprime*phi-phiprime*f
        {"R12-006", "12", "edge", "reject_binding", "x", "1/(x + 1) + 1/x", "-"},  // R12-006 rule #12, edge, wrong sign for log quotient
        {"R13-005", "13", "edge", "reject_binding", "x", "x^(-2)", "-"},  // R13-005 rule #13, edge, rewrite divides by zero
        {"R14-008", "14", "edge", "reject_binding", "x", "-1/x", "-"},  // R14-008 rule #14, edge, printed log argument exactly zero
        {"R15-007", "15", "edge", "reject_binding", "x", "x/(x + 2)^2", "-"},  // R15-007 rule #15, edge, distinct-parameter branch only
        {"R17-008", "17", "edge", "reject_binding", "x", "1/(9*x^2)", "-"},  // R17-008 rule #17, edge, p=0 invalid for arctan formula
        {"R17-009", "17", "edge", "reject_binding", "x", "1/4", "-"},  // R17-009 rule #17, edge, q=0 invalid for arctan formula
        {"R01-007", "1", "composition", "integrate", "x", "5*(-20*x^3 - 6)*exp(-5*x^4 - 6*x - 7)/6", "5*exp(-5*x^4 - 6*x - 7)/6"},  // R01-007 rule #1, composition
        {"R01-008", "1", "composition", "integrate", "x", "121*x*cos(11*x^2 + 10*x + 6)/5 + 11*cos(11*x^2 + 10*x + 6)", "11*sin(11*x^2 + 10*x + 6)/10"},  // R01-008 rule #1, composition
        {"R01-009", "1", "composition", "integrate", "x", "-4*(12*x^2 + 11)*exp(-10)*exp(-11*x)*exp(-4*x^3)/11", "4*exp(-4*x^3 - 11*x - 10)/11"},  // R01-009 rule #1, composition
        {"R01-010", "1", "composition", "integrate", "x", "4*(4*x^2 + 1)*cos(4*x^3 + 3*x + 5)", "4*sin(4*x^3 + 3*x + 5)/3"},  // R01-010 rule #1, composition
        {"R01-011", "1", "composition", "integrate", "x", "7*(-35*x^4 - 1)*exp(-7*x^5 - x - 5)", "7*exp(-7*x^5 - x - 5)"},  // R01-011 rule #1, composition
        {"R01-012", "1", "composition", "integrate", "x", "196*x^3*cos(7*x^4 + 5*x + 11)/5 + 7*cos(7*x^4 + 5*x + 11)", "7*sin(7*x^4 + 5*x + 11)/5"},  // R01-012 rule #1, composition
        {"R01-013", "1", "composition", "integrate", "x", "-4*(20*x^4 + 7)*exp(-3)*exp(-7*x)*exp(-4*x^5)/7", "4*exp(-4*x^5 - 7*x - 3)/7"},  // R01-013 rule #1, composition
        {"R01-014", "1", "composition", "integrate", "x", "10*(20*x + 11)*cos(10*x^2 + 11*x + 2)/11", "10*sin(10*x^2 + 11*x + 2)/11"},  // R01-014 rule #1, composition
        {"R01-015", "1", "stress", "integrate", "x", "4*(-8*x - 7)*exp(-4*x^2 - 7*x - 5)/7", "4*exp(-4*x^2 - 7*x - 5)/7"},  // R01-015 rule #1, stress
        {"R01-016", "1", "stress", "integrate", "x", "x*cos(x^2 + 10*x + 3)/5 + cos(x^2 + 10*x + 3)", "sin(x^2 + 10*x + 3)/10"},  // R01-016 rule #1, stress
        {"R01-017", "1", "stress", "integrate", "x", "-9*(18*x^3 + 1)*exp(-4)*exp(-2*x)*exp(-9*x^4)", "9*exp(-9*x^4 - 2*x - 4)/2"},  // R01-017 rule #1, stress
        {"R01-018", "1", "stress", "integrate", "x", "9*(9*x + 2)*cos(9*x^2 + 4*x + 6)/2", "9*sin(9*x^2 + 4*x + 6)/4"},  // R01-018 rule #1, stress
        {"R01-019", "1", "stress", "integrate", "x", "5*(-15*x^2 - 9)*exp(-5*x^3 - 9*x - 7)/9", "5*exp(-5*x^3 - 9*x - 7)/9"},  // R01-019 rule #1, stress
        {"R01-020", "1", "stress", "integrate", "x", "18*x^3*cos(3*x^4 + 10*x + 8)/5 + 3*cos(3*x^4 + 10*x + 8)", "3*sin(3*x^4 + 10*x + 8)/10"},  // R01-020 rule #1, stress
        {"R01-021", "1", "stress", "integrate", "x", "-11*(22*x^3 + 1)*exp(-4)*exp(-2*x)*exp(-11*x^4)", "11*exp(-11*x^4 - 2*x - 4)/2"},  // R01-021 rule #1, stress
        {"R01-022", "1", "stress", "integrate", "x", "7*(7*x^2 + 1)*cos(7*x^3 + 3*x + 1)", "7*sin(7*x^3 + 3*x + 1)/3"},  // R01-022 rule #1, stress
        {"R01-023", "1", "stress", "integrate", "x", "3*(-30*x^4 - 10)*exp(-6*x^5 - 10*x - 11)/5", "3*exp(-6*x^5 - 10*x - 11)/5"},  // R01-023 rule #1, stress
        {"R01-024", "1", "stress", "integrate", "x", "27*x^2*cos(3*x^3 + 5*x + 9)/5 + 3*cos(3*x^3 + 5*x + 9)", "3*sin(3*x^3 + 5*x + 9)/5"},  // R01-024 rule #1, stress
        {"R01-025", "1", "stress", "integrate", "x", "-5*(20*x^3 + 9)*exp(-8)*exp(-9*x)*exp(-5*x^4)/9", "5*exp(-5*x^4 - 9*x - 8)/9"},  // R01-025 rule #1, stress
        {"R01-026", "1", "stress", "integrate", "x", "6*(12*x + 1)*cos(6*x^2 + x + 5)", "6*sin(6*x^2 + x + 5)"},  // R01-026 rule #1, stress
        {"R01-027", "1", "stress", "integrate", "x", "5*(-15*x^2 - 2)*exp(-5*x^3 - 2*x - 3)/2", "5*exp(-5*x^3 - 2*x - 3)/2"},  // R01-027 rule #1, stress
        {"R01-028", "1", "stress", "integrate", "x", "32*x*cos(4*x^2 + 11*x + 8)/11 + 4*cos(4*x^2 + 11*x + 8)", "4*sin(4*x^2 + 11*x + 8)/11"},  // R01-028 rule #1, stress
        {"R01-029", "1", "stress", "integrate", "x", "-4*(20*x^4 + 7)*exp(-2)*exp(-7*x)*exp(-4*x^5)/7", "4*exp(-4*x^5 - 7*x - 2)/7"},  // R01-029 rule #1, stress
        {"R01-030", "1", "stress", "integrate", "x", "7*(7*x^3 + 1)*cos(7*x^4 + 4*x + 2)", "7*sin(7*x^4 + 4*x + 2)/4"},  // R01-030 rule #1, stress
        {"R02-006", "2", "composition", "integrate", "x", "8*x + 14*x/(x^2 + 1) + 6*sin(x)", "4*x^2 + 7*log(x^2 + 1) - 6*cos(x)"},  // R02-006 rule #2, composition
        {"R02-007", "2", "composition", "integrate", "x", "45*x^4 + 10*x/(x^2 + 1) + 6*sin(x)", "9*x^5 + 5*log(x^2 + 1) - 6*cos(x)"},  // R02-007 rule #2, composition
        {"R02-008", "2", "composition", "integrate", "x", "(24*x^4 + 11*x^2*sin(x) + 24*x^2 + 18*x + 11*sin(x))/(x^2 + 1)", "8*x^3 + 9*log(x^2 + 1) - 11*cos(x)"},  // R02-008 rule #2, composition
        {"R02-009", "2", "composition", "integrate", "x", "2*(x*(x^2 + 1) + 7*x + 5*(x^2 + 1)*sin(x))/(x^2 + 1)", "x^2 + 7*log(x^2 + 1) - 10*cos(x)"},  // R02-009 rule #2, composition
        {"R02-010", "2", "composition", "integrate", "x", "55*x^4 + 4*x/(x^2 + 1) + 6*sin(x)", "11*x^5 + 2*log(x^2 + 1) - 6*cos(x)"},  // R02-010 rule #2, composition
        {"R02-011", "2", "composition", "integrate", "x", "35*x^4 + 20*x/(x^2 + 1) + 9*sin(x)", "7*x^5 + 10*log(x^2 + 1) - 9*cos(x)"},  // R02-011 rule #2, composition
        {"R02-012", "2", "composition", "integrate", "x", "(10*x^3 + x^2*sin(x) + 28*x + sin(x))/(x^2 + 1)", "5*x^2 + 9*log(x^2 + 1) - cos(x)"},  // R02-012 rule #2, composition
        {"R02-013", "2", "composition", "integrate", "x", "2*(6*x^2*(x^2 + 1) + 10*x + (x^2 + 1)*sin(x))/(x^2 + 1)", "4*x^3 + 10*log(x^2 + 1) - 2*cos(x)"},  // R02-013 rule #2, composition
        {"R02-014", "2", "stress", "integrate", "x", "12*x^3 + 20*x/(x^2 + 1) + 9*sin(x)", "3*x^4 + 10*log(x^2 + 1) - 9*cos(x)"},  // R02-014 rule #2, stress
        {"R02-015", "2", "stress", "integrate", "x", "18*x^2 + 18*x/(x^2 + 1) + 3*sin(x)", "6*x^3 + 9*log(x^2 + 1) - 3*cos(x)"},  // R02-015 rule #2, stress
        {"R02-016", "2", "stress", "integrate", "x", "(55*x^6 + 55*x^4 + x^2*sin(x) + 18*x + sin(x))/(x^2 + 1)", "11*x^5 + 9*log(x^2 + 1) - cos(x)"},  // R02-016 rule #2, stress
        {"R02-017", "2", "stress", "integrate", "x", "2*(10*x*(x^2 + 1) + 8*x + (x^2 + 1)*sin(x))/(x^2 + 1)", "10*x^2 + 8*log(x^2 + 1) - 2*cos(x)"},  // R02-017 rule #2, stress
        {"R02-018", "2", "stress", "integrate", "x", "18*x + 20*x/(x^2 + 1) + sin(x)", "9*x^2 + 10*log(x^2 + 1) - cos(x)"},  // R02-018 rule #2, stress
        {"R02-019", "2", "stress", "integrate", "x", "32*x^3 + 10*x/(x^2 + 1) + 11*sin(x)", "8*x^4 + 5*log(x^2 + 1) - 11*cos(x)"},  // R02-019 rule #2, stress
        {"R02-020", "2", "stress", "integrate", "x", "(40*x^5 + 40*x^3 + 5*x^2*sin(x) + 8*x + 5*sin(x))/(x^2 + 1)", "10*x^4 + 4*log(x^2 + 1) - 5*cos(x)"},  // R02-020 rule #2, stress
        {"R02-021", "2", "stress", "integrate", "x", "(18*x^2*(x^2 + 1) + 14*x + (x^2 + 1)*sin(x))/(x^2 + 1)", "6*x^3 + 7*log(x^2 + 1) - cos(x)"},  // R02-021 rule #2, stress
        {"R02-022", "2", "stress", "integrate", "x", "16*x^3 + 4*x/(x^2 + 1) + 3*sin(x)", "4*x^4 + 2*log(x^2 + 1) - 3*cos(x)"},  // R02-022 rule #2, stress
        {"R02-023", "2", "stress", "integrate", "x", "20*x^4 + 4*x/(x^2 + 1) + 8*sin(x)", "4*x^5 + 2*log(x^2 + 1) - 8*cos(x)"},  // R02-023 rule #2, stress
        {"R02-024", "2", "stress", "integrate", "x", "2*(20*x^5 + 20*x^3 + 3*x^2*sin(x) + 9*x + 3*sin(x))/(x^2 + 1)", "10*x^4 + 9*log(x^2 + 1) - 6*cos(x)"},  // R02-024 rule #2, stress
        {"R02-025", "2", "stress", "integrate", "x", "(18*x*(x^2 + 1) + 14*x + 11*(x^2 + 1)*sin(x))/(x^2 + 1)", "9*x^2 + 7*log(x^2 + 1) - 11*cos(x)"},  // R02-025 rule #2, stress
        {"R02-026", "2", "stress", "integrate", "x", "4*x + 6*x/(x^2 + 1) + 9*sin(x)", "2*x^2 + 3*log(x^2 + 1) - 9*cos(x)"},  // R02-026 rule #2, stress
        {"R02-027", "2", "stress", "integrate", "x", "12*x + 10*x/(x^2 + 1) + 7*sin(x)", "6*x^2 + 5*log(x^2 + 1) - 7*cos(x)"},  // R02-027 rule #2, stress
        {"R02-028", "2", "stress", "integrate", "x", "(35*x^6 + 35*x^4 + 10*x^2*sin(x) + 8*x + 10*sin(x))/(x^2 + 1)", "7*x^5 + 4*log(x^2 + 1) - 10*cos(x)"},  // R02-028 rule #2, stress
        {"R02-029", "2", "stress", "integrate", "x", "2*(4*x*(x^2 + 1) + x + 4*(x^2 + 1)*sin(x))/(x^2 + 1)", "4*x^2 + log(x^2 + 1) - 8*cos(x)"},  // R02-029 rule #2, stress
        {"R03-006", "3", "composition", "integrate", "x", "(35*x^4 + 5)*cos(7*x^5 + 5*x + 8)", "sin(7*x^5 + 5*x + 8)"},  // R03-006 rule #3, composition
        {"R03-007", "3", "composition", "integrate", "x", "(-22*x - 8)*exp(-5)*exp(-8*x)*exp(-11*x^2)", "exp(-11*x^2 - 8*x - 5)"},  // R03-007 rule #3, composition
        {"R03-008", "3", "composition", "integrate", "x", "(12*x^3 + 7)/(3*x^4 + 7*x + 1)", "log(3*x^4 + 7*x + 1)"},  // R03-008 rule #3, composition
        {"R03-009", "3", "composition", "integrate", "x", "((-12*x - 5)*(10*x^3 + 6*x + 5) + 6*(5*x^2 + 1)*(6*x^2 + 5*x + 10))/(6*x^2 + 5*x + 10)^2", "(10*x^3 + 6*x + 5)/(6*x^2 + 5*x + 10)"},  // R03-009 rule #3, composition
        {"R03-010", "3", "composition", "integrate", "x", "(3*x^2 + 2)/((x^3 + 2*x + 10)^2 + 1)", "atan(x^3 + 2*x + 10)"},  // R03-010 rule #3, composition
        {"R03-011", "3", "composition", "integrate", "x", "24*x^3*cos(6*x^4 + 10*x + 8) + 10*cos(6*x^4 + 10*x + 8)", "sin(6*x^4 + 10*x + 8)"},  // R03-011 rule #3, composition
        {"R03-012", "3", "composition", "integrate", "x", "-2*(5*x + 4)*exp(-11)*exp(-8*x)*exp(-5*x^2)", "exp(-5*x^2 - 8*x - 11)"},  // R03-012 rule #3, composition
        {"R03-013", "3", "composition", "integrate", "x", "(24*x^3 + 5)/(6*x^4 + 5*x + 9)", "log(6*x^4 + 5*x + 9)"},  // R03-013 rule #3, composition
        {"R03-014", "3", "stress", "integrate", "x", "(-12*x - 11)*(9*x^4 + 6*x + 11)/(6*x^2 + 11*x + 9)^2 + (36*x^3 + 6)/(6*x^2 + 11*x + 9)", "(9*x^4 + 6*x + 11)/(6*x^2 + 11*x + 9)"},  // R03-014 rule #3, stress
        {"R03-015", "3", "stress", "integrate", "x", "(20*x^4 + 5)/(16*x^10 + 40*x^6 + 88*x^5 + 25*x^2 + 110*x + 122)", "atan(4*x^5 + 5*x + 11)"},  // R03-015 rule #3, stress
        {"R03-016", "3", "stress", "integrate", "x", "2*(2*x^3 + 1)*cos(x^4 + 2*x + 9)", "sin(x^4 + 2*x + 9)"},  // R03-016 rule #3, stress
        {"R03-017", "3", "stress", "integrate", "x", "4*(-6*x^3 - 1)*exp(-6*x^4 - 4*x - 9)", "exp(-6*x^4 - 4*x - 9)"},  // R03-017 rule #3, stress
        {"R03-018", "3", "stress", "integrate", "x", "(10*x^4 + 9)/(2*x^5 + 9*x + 4)", "log(2*x^5 + 9*x + 4)"},  // R03-018 rule #3, stress
        {"R03-019", "3", "stress", "integrate", "x", "-32*x^3/(64*x^4 + 112*x^3 + 81*x^2 + 28*x + 4) - 142*x^2/(64*x^4 + 112*x^3 + 81*x^2 + 28*x + 4) - 168*x/(64*x^4 + 112*x^3 + 81*x^2 + 28*x + 4) + 4*x/(8*x^2 + 7*x + 2) - 49/(64*x^4 + 112*x^3 + 81*x^2 + 28*x + 4) + 8/(8*x^2 + 7*x + 2)", "(2*x^2 + 8*x + 7)/(8*x^2 + 7*x + 2)"},  // R03-019 rule #3, stress
        {"R03-020", "3", "stress", "integrate", "x", "2*(10*x^3 + 1)/(25*x^8 + 20*x^5 + 80*x^4 + 4*x^2 + 32*x + 65)", "atan(5*x^4 + 2*x + 8)"},  // R03-020 rule #3, stress
        {"R03-021", "3", "stress", "integrate", "x", "3*(8*x^2 + 1)*cos(8*x^3 + 3*x + 6)", "sin(8*x^3 + 3*x + 6)"},  // R03-021 rule #3, stress
        {"R03-022", "3", "stress", "integrate", "x", "(-14*x - 3)*exp(-7*x^2 - 3*x - 4)", "exp(-7*x^2 - 3*x - 4)"},  // R03-022 rule #3, stress
        {"R03-023", "3", "stress", "integrate", "x", "(40*x^4 + 6)/(8*x^5 + 6*x + 2)", "log(8*x^5 + 6*x + 2)"},  // R03-023 rule #3, stress
        {"R03-024", "3", "stress", "integrate", "x", "(231*x^6 + 132*x^5 + 605*x^4 - 49*x^2 - 42*x + 68)/(7*x^2 + 3*x + 11)^2", "(11*x^5 + 7*x + 3)/(7*x^2 + 3*x + 11)"},  // R03-024 rule #3, stress
        {"R03-025", "3", "stress", "integrate", "x", "(40*x^3 + 11)/((10*x^4 + 11*x + 8)^2 + 1)", "atan(10*x^4 + 11*x + 8)"},  // R03-025 rule #3, stress
        {"R03-026", "3", "stress", "integrate", "x", "(14*x + 1)*cos(7*x^2 + x + 11)", "sin(7*x^2 + x + 11)"},  // R03-026 rule #3, stress
        {"R03-027", "3", "stress", "integrate", "x", "(-20*x - 7)*exp(-2)*exp(-7*x)*exp(-10*x^2)", "exp(-10*x^2 - 7*x - 2)"},  // R03-027 rule #3, stress
        {"R03-028", "3", "stress", "integrate", "x", "5*(x^4 + 1)/(x^5 + 5*x + 9)", "log(x^5 + 5*x + 9)"},  // R03-028 rule #3, stress
        {"R03-029", "3", "stress", "integrate", "x", "((-4*x - 9)*(10*x^3 + 2*x + 9) + 2*(15*x^2 + 1)*(2*x^2 + 9*x + 10))/(2*x^2 + 9*x + 10)^2", "(10*x^3 + 2*x + 9)/(2*x^2 + 9*x + 10)"},  // R03-029 rule #3, stress
        {"R04-008", "4", "composition", "integrate", "x", "(32*x^3 + 6)*cos(8*x^4 + 6*x + 4)", "sin(8*x^4 + 6*x + 4)"},  // R04-008 rule #4, composition
        {"R04-009", "4", "composition", "integrate", "x", "(-15*x^2 - 1)*exp(-4)*exp(-x)*exp(-5*x^3)", "exp(-5*x^3 - x - 4)"},  // R04-009 rule #4, composition
        {"R04-010", "4", "composition", "integrate", "x", "(30*x^2 + 11)/(10*x^3 + 11*x + 5)", "log(10*x^3 + 11*x + 5)"},  // R04-010 rule #4, composition
        {"R04-011", "4", "composition", "integrate", "x", "((-10*x - 11)*(9*x^3 + 5*x + 11) + (27*x^2 + 5)*(5*x^2 + 11*x + 9))/(5*x^2 + 11*x + 9)^2", "(9*x^3 + 5*x + 11)/(5*x^2 + 11*x + 9)"},  // R04-011 rule #4, composition
        {"R04-012", "4", "composition", "integrate", "x", "(10*x^4 + 4)/((2*x^5 + 4*x + 11)^2 + 1)", "atan(2*x^5 + 4*x + 11)"},  // R04-012 rule #4, composition
        {"R04-013", "4", "composition", "integrate", "x", "4*x^3*cos(x^4 + 11*x + 3) + 11*cos(x^4 + 11*x + 3)", "sin(x^4 + 11*x + 3)"},  // R04-013 rule #4, composition
        {"R04-014", "4", "composition", "integrate", "x", "-(18*x + 1)*exp(-6)*exp(-x)*exp(-9*x^2)", "exp(-9*x^2 - x - 6)"},  // R04-014 rule #4, composition
        {"R04-015", "4", "composition", "integrate", "x", "(32*x^3 + 5)/(8*x^4 + 5*x + 9)", "log(8*x^4 + 5*x + 9)"},  // R04-015 rule #4, composition
        {"R04-016", "4", "stress", "integrate", "x", "(-10*x - 9)*(7*x^4 + 5*x + 9)/(5*x^2 + 9*x + 7)^2 + (28*x^3 + 5)/(5*x^2 + 9*x + 7)", "(7*x^4 + 5*x + 9)/(5*x^2 + 9*x + 7)"},  // R04-016 rule #4, stress
        {"R04-017", "4", "stress", "integrate", "x", "(15*x^2 + 11)/(25*x^6 + 110*x^4 + 100*x^3 + 121*x^2 + 220*x + 101)", "atan(5*x^3 + 11*x + 10)"},  // R04-017 rule #4, stress
        {"R04-018", "4", "stress", "integrate", "x", "2*(3*x + 4)*cos(3*x^2 + 8*x + 7)", "sin(3*x^2 + 8*x + 7)"},  // R04-018 rule #4, stress
        {"R04-019", "4", "stress", "integrate", "x", "(-33*x^2 - 5)*exp(-11*x^3 - 5*x - 1)", "exp(-11*x^3 - 5*x - 1)"},  // R04-019 rule #4, stress
        {"R04-020", "4", "stress", "integrate", "x", "(24*x^3 + 2)/(6*x^4 + 2*x + 1)", "log(6*x^4 + 2*x + 1)"},  // R04-020 rule #4, stress
        {"R04-021", "4", "stress", "integrate", "x", "-18*x^4/(81*x^4 + 90*x^3 + 43*x^2 + 10*x + 1) - 5*x^3/(81*x^4 + 90*x^3 + 43*x^2 + 10*x + 1) - 162*x^2/(81*x^4 + 90*x^3 + 43*x^2 + 10*x + 1) + 3*x^2/(9*x^2 + 5*x + 1) - 135*x/(81*x^4 + 90*x^3 + 43*x^2 + 10*x + 1) - 25/(81*x^4 + 90*x^3 + 43*x^2 + 10*x + 1) + 9/(9*x^2 + 5*x + 1)", "(x^3 + 9*x + 5)/(9*x^2 + 5*x + 1)"},  // R04-021 rule #4, stress
        {"R04-022", "4", "stress", "integrate", "x", "3*(10*x^2 + 1)/(100*x^6 + 60*x^4 + 220*x^3 + 9*x^2 + 66*x + 122)", "atan(10*x^3 + 3*x + 11)"},  // R04-022 rule #4, stress
        {"R04-023", "4", "stress", "integrate", "x", "(40*x^3 + 1)*cos(10*x^4 + x + 8)", "sin(10*x^4 + x + 8)"},  // R04-023 rule #4, stress
        {"R04-024", "4", "stress", "integrate", "x", "(-36*x^3 - 10)*exp(-9*x^4 - 10*x - 2)", "exp(-9*x^4 - 10*x - 2)"},  // R04-024 rule #4, stress
        {"R04-025", "4", "stress", "integrate", "x", "(28*x^3 + 1)/(7*x^4 + x + 5)", "log(7*x^4 + x + 5)"},  // R04-025 rule #4, stress
        {"R04-026", "4", "stress", "integrate", "x", "5*(21*x^6 + 56*x^5 + 49*x^4 - 5*x^2 - 20*x - 13)/(5*x^2 + 10*x + 7)^2", "(7*x^5 + 5*x + 10)/(5*x^2 + 10*x + 7)"},  // R04-026 rule #4, stress
        {"R04-027", "4", "stress", "integrate", "x", "2*(12*x^3 + 1)/((6*x^4 + 2*x + 9)^2 + 1)", "atan(6*x^4 + 2*x + 9)"},  // R04-027 rule #4, stress
        {"R04-028", "4", "stress", "integrate", "x", "(10*x + 9)*cos(5*x^2 + 9*x + 4)", "sin(5*x^2 + 9*x + 4)"},  // R04-028 rule #4, stress
        {"R04-029", "4", "stress", "integrate", "x", "(-12*x^3 - 10)*exp(-11)*exp(-10*x)*exp(-3*x^4)", "exp(-3*x^4 - 10*x - 11)"},  // R04-029 rule #4, stress
        {"R04-030", "4", "stress", "integrate", "x", "(20*x^3 + 3)/(5*x^4 + 3*x + 4)", "log(10*x^4 + 6*x + 8)"},  // R04-030 rule #4, stress
        {"R04-031", "4", "stress", "integrate", "x", "(2*(-7*x - 2)*(2*x^4 + 7*x + 4) + (8*x^3 + 7)*(7*x^2 + 4*x + 2))/(7*x^2 + 4*x + 2)^2", "(2*x^4 + 7*x + 4)/(7*x^2 + 4*x + 2)"},  // R04-031 rule #4, stress
        {"R05-007", "5", "composition", "integrate", "x", "x*cos(2*x)", "x*sin(2*x)/2 + cos(2*x)/4"},  // R05-007 rule #5, composition
        {"R05-008", "5", "composition", "integrate", "x", "log(11*x + 1)", "-x + (11*x + 1)*log(11*x + 1)/11 - 1/11"},  // R05-008 rule #5, composition
        {"R05-009", "5", "composition", "integrate", "x", "x*cos(3*x)", "x*sin(3*x)/3 + cos(3*x)/9"},  // R05-009 rule #5, composition
        {"R05-010", "5", "composition", "integrate", "x", "log(2*x + 6)", "-x + (2*x + 6)*log(2*x + 6)/2 - 3"},  // R05-010 rule #5, composition
        {"R05-011", "5", "composition", "integrate", "x", "x*cos(9*x)", "x*sin(9*x)/9 + cos(9*x)/81"},  // R05-011 rule #5, composition
        {"R05-012", "5", "composition", "integrate", "x", "log(10*x + 7)", "-x + (10*x + 7)*log(10*x + 7)/10 - 7/10"},  // R05-012 rule #5, composition
        {"R05-013", "5", "composition", "integrate", "x", "x*cos(3*x)", "x*sin(3*x)/3 + cos(3*x)/9"},  // R05-013 rule #5, composition
        {"R05-014", "5", "composition", "integrate", "x", "log(6*x + 3)", "-x + (6*x + 3)*log(6*x + 3)/6 - 1/2"},  // R05-014 rule #5, composition
        {"R05-015", "5", "stress", "integrate", "x", "x*cos(x)", "x*sin(x) + cos(x)"},  // R05-015 rule #5, stress
        {"R05-016", "5", "stress", "integrate", "x", "log(7*x + 6)", "-x + (7*x + 6)*log(7*x + 6)/7 - 6/7"},  // R05-016 rule #5, stress
        {"R05-017", "5", "stress", "integrate", "x", "x*cos(5*x)", "x*sin(5*x)/5 + cos(5*x)/25"},  // R05-017 rule #5, stress
        {"R05-018", "5", "stress", "integrate", "x", "log(4*x + 2)", "-x + (4*x + 2)*log(4*x + 2)/4 - 1/2"},  // R05-018 rule #5, stress
        {"R05-019", "5", "stress", "integrate", "x", "x*cos(11*x)", "x*sin(11*x)/11 + cos(11*x)/121"},  // R05-019 rule #5, stress
        {"R05-020", "5", "stress", "integrate", "x", "log(8*x + 1)", "-x + (8*x + 1)*log(8*x + 1)/8 - 1/8"},  // R05-020 rule #5, stress
        {"R05-021", "5", "stress", "integrate", "x", "x*cos(6*x)", "x*sin(6*x)/6 + cos(6*x)/36"},  // R05-021 rule #5, stress
        {"R05-022", "5", "stress", "integrate", "x", "log(3*x + 6)", "-x + (3*x + 6)*log(3*x + 6)/3 - 2"},  // R05-022 rule #5, stress
        {"R05-023", "5", "stress", "integrate", "x", "x*cos(8*x)", "x*sin(8*x)/8 + cos(8*x)/64"},  // R05-023 rule #5, stress
        {"R05-024", "5", "stress", "integrate", "x", "log(9*x + 6)", "-x + (9*x + 6)*log(9*x + 6)/9 - 2/3"},  // R05-024 rule #5, stress
        {"R05-025", "5", "stress", "integrate", "x", "x*cos(8*x)", "x*sin(8*x)/8 + cos(8*x)/64"},  // R05-025 rule #5, stress
        {"R05-026", "5", "stress", "integrate", "x", "log(8*x + 6)", "-x + (8*x + 6)*log(8*x + 6)/8 - 3/4"},  // R05-026 rule #5, stress
        {"R05-027", "5", "stress", "integrate", "x", "x*cos(8*x)", "x*sin(8*x)/8 + cos(8*x)/64"},  // R05-027 rule #5, stress
        {"R05-028", "5", "stress", "integrate", "x", "log(6*x + 5)", "-x + (6*x + 5)*log(6*x + 5)/6 - 5/6"},  // R05-028 rule #5, stress
        {"R05-029", "5", "stress", "integrate", "x", "x*cos(x)", "x*sin(x) + cos(x)"},  // R05-029 rule #5, stress
        {"R05-030", "5", "stress", "integrate", "x", "log(9*x + 5)", "-x + (9*x + 5)*log(9*x + 5)/9 - 5/9"},  // R05-030 rule #5, stress
        {"R06-010", "6", "composition", "integrate", "x", "x^6*exp(6*x)", "(x^6/6 - x^5/6 + 5*x^4/36 - 5*x^3/54 + 5*x^2/108 - 5*x/324 + 5/1944)*exp(6*x)"},  // R06-010 rule #6, composition
        {"R06-011", "6", "composition", "integrate", "x", "x^7*exp(2*x)", "(x^7/2 - 7*x^6/4 + 21*x^5/4 - 105*x^4/8 + 105*x^3/4 - 315*x^2/8 + 315*x/8 - 315/16)*exp(2*x)"},  // R06-011 rule #6, composition
        {"R06-012", "6", "composition", "integrate", "x", "x^6*exp(6*x)", "(x^6/6 - x^5/6 + 5*x^4/36 - 5*x^3/54 + 5*x^2/108 - 5*x/324 + 5/1944)*exp(6*x)"},  // R06-012 rule #6, composition
        {"R06-013", "6", "composition", "integrate", "x", "x^2*exp(10*x)", "(x^2/10 - x/50 + 1/500)*exp(10*x)"},  // R06-013 rule #6, composition
        {"R06-014", "6", "composition", "integrate", "x", "x^4*exp(3*x)", "(x^4/3 - 4*x^3/9 + 4*x^2/9 - 8*x/27 + 8/81)*exp(3*x)"},  // R06-014 rule #6, composition
        {"R06-015", "6", "composition", "integrate", "x", "x^8*exp(x)", "(x^8 - 8*x^7 + 56*x^6 - 336*x^5 + 1680*x^4 - 6720*x^3 + 20160*x^2 - 40320*x + 40320)*exp(x)"},  // R06-015 rule #6, composition
        {"R06-016", "6", "composition", "integrate", "x", "x^6*exp(8*x)", "(x^6/8 - 3*x^5/32 + 15*x^4/256 - 15*x^3/512 + 45*x^2/4096 - 45*x/16384 + 45/131072)*exp(8*x)"},  // R06-016 rule #6, composition
        {"R06-017", "6", "composition", "integrate", "x", "x^6*exp(10*x)", "(x^6/10 - 3*x^5/50 + 3*x^4/100 - 3*x^3/250 + 9*x^2/2500 - 9*x/12500 + 9/125000)*exp(10*x)"},  // R06-017 rule #6, composition
        {"R06-018", "6", "stress", "integrate", "x", "x^2*exp(10*x)", "(x^2/10 - x/50 + 1/500)*exp(10*x)"},  // R06-018 rule #6, stress
        {"R06-019", "6", "stress", "integrate", "x", "x^8*exp(x)", "(x^8 - 8*x^7 + 56*x^6 - 336*x^5 + 1680*x^4 - 6720*x^3 + 20160*x^2 - 40320*x + 40320)*exp(x)"},  // R06-019 rule #6, stress
        {"R06-020", "6", "stress", "integrate", "x", "x^8*exp(3*x)", "(x^8/3 - 8*x^7/9 + 56*x^6/27 - 112*x^5/27 + 560*x^4/81 - 2240*x^3/243 + 2240*x^2/243 - 4480*x/729 + 4480/2187)*exp(3*x)"},  // R06-020 rule #6, stress
        {"R06-021", "6", "stress", "integrate", "x", "x^9*exp(10*x)", "(x^9/10 - 9*x^8/100 + 9*x^7/125 - 63*x^6/1250 + 189*x^5/6250 - 189*x^4/12500 + 189*x^3/31250 - 567*x^2/312500 + 567*x/1562500 - 567/15625000)*exp(10*x)"},  // R06-021 rule #6, stress
        {"R06-022", "6", "stress", "integrate", "x", "x^3*exp(x)", "(x^3 - 3*x^2 + 6*x - 6)*exp(x)"},  // R06-022 rule #6, stress
        {"R06-023", "6", "stress", "integrate", "x", "x^6*exp(11*x)", "(x^6/11 - 6*x^5/121 + 30*x^4/1331 - 120*x^3/14641 + 360*x^2/161051 - 720*x/1771561 + 720/19487171)*exp(11*x)"},  // R06-023 rule #6, stress
        {"R06-024", "6", "stress", "integrate", "x", "x^7*exp(3*x)", "(x^7/3 - 7*x^6/9 + 14*x^5/9 - 70*x^4/27 + 280*x^3/81 - 280*x^2/81 + 560*x/243 - 560/729)*exp(3*x)"},  // R06-024 rule #6, stress
        {"R06-025", "6", "stress", "integrate", "x", "x^8*exp(11*x)", "(x^8/11 - 8*x^7/121 + 56*x^6/1331 - 336*x^5/14641 + 1680*x^4/161051 - 6720*x^3/1771561 + 20160*x^2/19487171 - 40320*x/214358881 + 40320/2357947691)*exp(11*x)"},  // R06-025 rule #6, stress
        {"R06-026", "6", "stress", "integrate", "x", "x^7*exp(9*x)", "(x^7/9 - 7*x^6/81 + 14*x^5/243 - 70*x^4/2187 + 280*x^3/19683 - 280*x^2/59049 + 560*x/531441 - 560/4782969)*exp(9*x)"},  // R06-026 rule #6, stress
        {"R06-027", "6", "stress", "integrate", "x", "x^9*exp(2*x)", "(x^9/2 - 9*x^8/4 + 9*x^7 - 63*x^6/2 + 189*x^5/2 - 945*x^4/4 + 945*x^3/2 - 2835*x^2/4 + 2835*x/4 - 2835/8)*exp(2*x)"},  // R06-027 rule #6, stress
        {"R06-028", "6", "stress", "integrate", "x", "x^4*exp(x)", "(x^4 - 4*x^3 + 12*x^2 - 24*x + 24)*exp(x)"},  // R06-028 rule #6, stress
        {"R06-029", "6", "stress", "integrate", "x", "x^5*exp(x)", "(x^5 - 5*x^4 + 20*x^3 - 60*x^2 + 120*x - 120)*exp(x)"},  // R06-029 rule #6, stress
        {"R06-030", "6", "stress", "integrate", "x", "x^9*exp(11*x)", "(x^9/11 - 9*x^8/121 + 72*x^7/1331 - 504*x^6/14641 + 3024*x^5/161051 - 15120*x^4/1771561 + 60480*x^3/19487171 - 181440*x^2/214358881 + 362880*x/2357947691 - 362880/25937424601)*exp(11*x)"},  // R06-030 rule #6, stress
        {"R06-031", "6", "stress", "integrate", "x", "x^2*exp(6*x)", "(x^2/6 - x/18 + 1/108)*exp(6*x)"},  // R06-031 rule #6, stress
        {"R06-032", "6", "stress", "integrate", "x", "x^7*exp(11*x)", "(x^7/11 - 7*x^6/121 + 42*x^5/1331 - 210*x^4/14641 + 840*x^3/161051 - 2520*x^2/1771561 + 5040*x/19487171 - 5040/214358881)*exp(11*x)"},  // R06-032 rule #6, stress
        {"R06-033", "6", "stress", "integrate", "x", "x^7*exp(3*x)", "(x^7/3 - 7*x^6/9 + 14*x^5/9 - 70*x^4/27 + 280*x^3/81 - 280*x^2/81 + 560*x/243 - 560/729)*exp(3*x)"},  // R06-033 rule #6, stress
        {"R07-010", "7", "composition", "integrate", "x", "(-9*x^2 - 9)*exp(-3*x^3 - 9*x - 4)", "exp(-3*x^3 - 9*x - 4)"},  // R07-010 rule #7, composition
        {"R07-011", "7", "composition", "integrate", "x", "(30*x^2 + 5)/(10*x^3 + 5*x + 2)", "log(10*x^3 + 5*x + 2)"},  // R07-011 rule #7, composition
        {"R07-012", "7", "composition", "integrate", "x", "(20*x^3 + 1)/(25*x^8 + 10*x^5 + 20*x^4 + x^2 + 4*x + 5)", "atan(5*x^4 + x + 2)"},  // R07-012 rule #7, composition
        {"R07-013", "7", "composition", "integrate", "x", "2*(4*x + 5)*cos(4*x^2 + 10*x + 6)", "sin(4*x^2 + 10*x + 6)"},  // R07-013 rule #7, composition
        {"R07-014", "7", "composition", "integrate", "x", "(-6*x^2 - 5)*exp(-2*x^3 - 5*x - 11)", "exp(-2*x^3 - 5*x - 11)"},  // R07-014 rule #7, composition
        {"R07-015", "7", "composition", "integrate", "x", "(15*x^4 + 1)/(3*x^5 + x + 2)", "log(3*x^5 + x + 2)"},  // R07-015 rule #7, composition
        {"R07-016", "7", "composition", "integrate", "x", "(21*x^2 + 4)/(49*x^6 + 56*x^4 + 84*x^3 + 16*x^2 + 48*x + 37)", "atan(7*x^3 + 4*x + 6)"},  // R07-016 rule #7, composition
        {"R07-017", "7", "composition", "integrate", "x", "(40*x^3 + 9)*cos(10*x^4 + 9*x + 3)", "sin(10*x^4 + 9*x + 3)"},  // R07-017 rule #7, composition
        {"R07-018", "7", "stress", "integrate", "x", "(-16*x^3 - 8)*exp(-4*x^4 - 8*x - 5)", "exp(-4*x^4 - 8*x - 5)"},  // R07-018 rule #7, stress
        {"R07-019", "7", "stress", "integrate", "x", "(44*x^3 + 3)/(11*x^4 + 3*x + 8)", "log(11*x^4 + 3*x + 8)"},  // R07-019 rule #7, stress
        {"R07-020", "7", "stress", "integrate", "x", "(12*x^2 + 1)/(16*x^6 + 8*x^4 + 56*x^3 + x^2 + 14*x + 50)", "atan(4*x^3 + x + 7)"},  // R07-020 rule #7, stress
        {"R07-021", "7", "stress", "integrate", "x", "(45*x^4 + 11)*cos(9*x^5 + 11*x + 7)", "sin(9*x^5 + 11*x + 7)"},  // R07-021 rule #7, stress
        {"R07-022", "7", "stress", "integrate", "x", "(-30*x^4 - 3)*exp(-6*x^5 - 3*x - 11)", "exp(-6*x^5 - 3*x - 11)"},  // R07-022 rule #7, stress
        {"R07-023", "7", "stress", "integrate", "x", "(8*x + 5)/(4*x^2 + 5*x + 10)", "log(4*x^2 + 5*x + 10)"},  // R07-023 rule #7, stress
        {"R07-024", "7", "stress", "integrate", "x", "(25*x^4 + 4)/(25*x^10 + 40*x^6 + 60*x^5 + 16*x^2 + 48*x + 37)", "atan(5*x^5 + 4*x + 6)"},  // R07-024 rule #7, stress
        {"R07-025", "7", "stress", "integrate", "x", "3*(3*x^2 + 2)*cos(3*x^3 + 6*x + 5)", "sin(3*x^3 + 6*x + 5)"},  // R07-025 rule #7, stress
        {"R07-026", "7", "stress", "integrate", "x", "(-20*x^3 - 11)*exp(-5*x^4 - 11*x - 3)", "exp(-5*x^4 - 11*x - 3)"},  // R07-026 rule #7, stress
        {"R07-027", "7", "stress", "integrate", "x", "(55*x^4 + 7)/(11*x^5 + 7*x + 3)", "log(11*x^5 + 7*x + 3)"},  // R07-027 rule #7, stress
        {"R07-028", "7", "stress", "integrate", "x", "(14*x + 3)/(49*x^4 + 42*x^3 + 149*x^2 + 60*x + 101)", "atan(7*x^2 + 3*x + 10)"},  // R07-028 rule #7, stress
        {"R07-029", "7", "stress", "integrate", "x", "2*(18*x^3 + 1)*cos(9*x^4 + 2*x + 3)", "sin(9*x^4 + 2*x + 3)"},  // R07-029 rule #7, stress
        {"R07-030", "7", "stress", "integrate", "x", "(-21*x^2 - 2)*exp(-7*x^3 - 2*x - 5)", "exp(-7*x^3 - 2*x - 5)"},  // R07-030 rule #7, stress
        {"R07-031", "7", "stress", "integrate", "x", "(4*x + 6)/(2*x^2 + 6*x + 7)", "log(2*x^2 + 6*x + 7)"},  // R07-031 rule #7, stress
        {"R07-032", "7", "stress", "integrate", "x", "3*(15*x^4 + 1)/(81*x^10 + 54*x^6 + 18*x^5 + 9*x^2 + 6*x + 2)", "atan(9*x^5 + 3*x + 1)"},  // R07-032 rule #7, stress
        {"R07-033", "7", "stress", "integrate", "x", "3*(10*x^2 + 1)*cos(10*x^3 + 3*x + 7)", "sin(10*x^3 + 3*x + 7)"},  // R07-033 rule #7, stress
        {"R08-009", "8", "composition", "integrate", "x", "(50*x^4 + 3)/(10*x^5 + 3*x + 5)^3", "-1/(2*(10*x^5 + 3*x + 5)^2)"},  // R08-009 rule #8, composition
        {"R08-010", "8", "composition", "integrate", "x", "(15*x^2 + 3)/(25*x^6 + 30*x^4 + 110*x^3 + 9*x^2 + 66*x + 121)", "-1/(5*x^3 + 3*x + 11)"},  // R08-010 rule #8, composition
        {"R08-011", "8", "composition", "integrate", "x", "2*(2*x^3 + 5)/(x^4 + 10*x + 7)", "log(x^4 + 10*x + 7)"},  // R08-011 rule #8, composition
        {"R08-012", "8", "composition", "integrate", "x", "2*(25*x^4 + 1)", "10*x^5 + 2*x + 7"},  // R08-012 rule #8, composition
        {"R08-013", "8", "composition", "integrate", "x", "(22*x + 4)*(11*x^2 + 4*x + 6)^2", "(11*x^2 + 4*x + 6)^3/3"},  // R08-013 rule #8, composition
        {"R08-014", "8", "composition", "integrate", "x", "139968*x^17 + 995328*x^15 + 816480*x^14 + 2903040*x^13 + 4717440*x^12 + 6328800*x^11 + 10644480*x^10 + 12153600*x^9 + 13834800*x^8 + 15120384*x^7 + 12936000*x^6 + 10590364*x^5 + 7732480*x^4 + 4312000*x^3 + 2058686*x^2 + 768320*x + 134456", "(6*x^3 + 8*x + 7)^6/6"},  // R08-014 rule #8, composition
        {"R08-015", "8", "composition", "integrate", "x", "3*(4*x + 3)*sqrt(6*x^2 + 9*x + 5)", "2*(6*x^2 + 9*x + 5)^(3/2)/3"},  // R08-015 rule #8, composition
        {"R08-016", "8", "composition", "integrate", "x", "(10*x^4 + 3)/(2*x^5 + 3*x + 4)^(3/2)", "-2/sqrt(2*x^5 + 3*x + 4)"},  // R08-016 rule #8, composition
        {"R08-017", "8", "stress", "integrate", "x", "(40*x^4 + 10)/(8*x^5 + 10*x + 4)^3", "-1/(2*(8*x^5 + 10*x + 4)^2)"},  // R08-017 rule #8, stress
        {"R08-018", "8", "stress", "integrate", "x", "(8*x^3 + 6)/(4*x^8 + 24*x^5 + 44*x^4 + 36*x^2 + 132*x + 121)", "-1/(2*x^4 + 6*x + 11)"},  // R08-018 rule #8, stress
        {"R08-019", "8", "stress", "integrate", "x", "3*(2*x^2 + 3)/(2*x^3 + 9*x + 6)", "log(2*x^3 + 9*x + 6)"},  // R08-019 rule #8, stress
        {"R08-020", "8", "stress", "integrate", "x", "2*(9*x + 5)", "9*x^2 + 10*x + 3"},  // R08-020 rule #8, stress
        {"R08-021", "8", "stress", "integrate", "x", "(10*x + 1)*(5*x^2 + x + 10)^2", "(5*x^2 + x + 10)^3/3"},  // R08-021 rule #8, stress
        {"R08-022", "8", "stress", "integrate", "x", "20480*x^29 + 79872*x^25 + 256000*x^24 + 126720*x^21 + 806400*x^20 + 1280000*x^19 + 103680*x^17 + 979200*x^16 + 3072000*x^15 + 3200000*x^14 + 45360*x^13 + 561600*x^12 + 2592000*x^11 + 5280000*x^10 + 4009720*x^9 + 145800*x^8 + 864000*x^7 + 2520000*x^6 + 3600729*x^5 + 2012150*x^4 + 81000*x^3 + 270000*x^2 + 450000*x + 300000", "(4*x^5 + 3*x + 10)^6/6"},  // R08-022 rule #8, stress
        {"R08-023", "8", "stress", "integrate", "x", "3*(x^2 + 1)*sqrt(x^3 + 3*x + 11)", "2*(x^3 + 3*x + 11)^(3/2)/3"},  // R08-023 rule #8, stress
        {"R08-024", "8", "stress", "integrate", "x", "(20*x^4 + 3)/(4*x^5 + 3*x + 6)^(3/2)", "-2/sqrt(4*x^5 + 3*x + 6)"},  // R08-024 rule #8, stress
        {"R08-025", "8", "stress", "integrate", "x", "(4*x^3 + 5)/(x^4 + 5*x + 2)^3", "-1/(2*(x^4 + 5*x + 2)^2)"},  // R08-025 rule #8, stress
        {"R08-026", "8", "stress", "integrate", "x", "(4*x + 10)/(4*x^4 + 40*x^3 + 112*x^2 + 60*x + 9)", "-1/(2*x^2 + 10*x + 3)"},  // R08-026 rule #8, stress
        {"R08-027", "8", "stress", "integrate", "x", "(18*x^2 + 11)/(6*x^3 + 11*x + 1)", "log(6*x^3 + 11*x + 1)"},  // R08-027 rule #8, stress
        {"R08-028", "8", "stress", "integrate", "x", "3*(5*x^4 + 2)", "3*x^5 + 6*x + 8"},  // R08-028 rule #8, stress
        {"R08-029", "8", "stress", "integrate", "x", "(18*x + 4)*(9*x^2 + 4*x + 1)^2", "(9*x^2 + 4*x + 1)^3/3"},  // R08-029 rule #8, stress
        {"R08-030", "8", "stress", "integrate", "x", "5314683*x^17 + 7730448*x^15 + 4831530*x^14 + 4611915*x^13 + 5709990*x^12 + 3194400*x^11 + 2635380*x^10 + 1842225*x^9 + 907500*x^8 + 544104*x^7 + 265650*x^6 + 101049*x^5 + 42030*x^4 + 13800*x^3 + 3216*x^2 + 720*x + 96", "(11*x^3 + 3*x + 2)^6/6"},  // R08-030 rule #8, stress
        {"R08-031", "8", "stress", "integrate", "x", "10*(x + 1)*sqrt(5*x^2 + 10*x + 9)", "2*(5*x^2 + 10*x + 9)^(3/2)/3"},  // R08-031 rule #8, stress
        {"R08-032", "8", "stress", "integrate", "x", "(4*x^3 + 5)/(x^4 + 5*x + 9)^(3/2)", "-2/sqrt(x^4 + 5*x + 9)"},  // R08-032 rule #8, stress
        {"R09-008", "9", "composition", "integrate", "x", "(40*x^4 + 7)/(64*x^5 + 56*x + 31)^3", "-1/(16*(64*x^5 + 56*x + 31)^2)"},  // R09-008 rule #9, composition
        {"R09-009", "9", "composition", "integrate", "x", "(4*x + 6)/(4*x^2 + 12*x + 8)", "log(4*x^2 + 12*x + 8)/2"},  // R09-009 rule #9, composition
        {"R09-010", "9", "composition", "integrate", "x", "4*(9*x^3 + 1)*(81*x^4 + 36*x + 94)^2", "(81*x^4 + 36*x + 94)^3/27"},  // R09-010 rule #9, composition
        {"R09-011", "9", "composition", "integrate", "x", "32*(16*x^3 + 1)*(32*x^4 + 8*x + 29)^4", "(64*x^4 + 16*x + 58)^5/40"},  // R09-011 rule #9, composition
        {"R09-012", "9", "composition", "integrate", "x", "(2*x + 5)*(x^2 + 5*x + 9)^(3/2)", "2*(x^2 + 5*x + 9)^(5/2)/5"},  // R09-012 rule #9, composition
        {"R09-013", "9", "composition", "integrate", "x", "(16*x + 6)/sqrt(64*x^2 + 48*x + 94)", "sqrt(64*x^2 + 48*x + 94)/4"},  // R09-013 rule #9, composition
        {"R09-014", "9", "composition", "integrate", "x", "(20*x^4 + 11)/(16*x^5 + 44*x + 47)^3", "-1/(8*(16*x^5 + 44*x + 47)^2)"},  // R09-014 rule #9, composition
        {"R09-015", "9", "composition", "integrate", "x", "2*(x + 3)/(x^2 + 6*x + 11)", "log(x^2 + 6*x + 11)"},  // R09-015 rule #9, composition
        {"R09-016", "9", "stress", "integrate", "x", "(21*x^2 + 4)*(49*x^3 + 28*x + 67)^2", "(49*x^3 + 28*x + 67)^3/21"},  // R09-016 rule #9, stress
        {"R09-017", "9", "stress", "integrate", "x", "5000000000*x^24 + 18900000000*x^20 + 23800000000*x^19 + 27540000000*x^16 + 68544000000*x^15 + 42483000000*x^14 + 18954000000*x^12 + 69400800000*x^11 + 84116340000*x^10 + 33703180000*x^9 + 5904900000*x^8 + 27760320000*x^7 + 48175722000*x^6 + 36399434400*x^5 + 10617186050*x^4 + 3123036000*x^3 + 6194021400*x^2 + 5459915160*x + 1804805289", "(100*x^5 + 90*x + 119)^5/50"},  // R09-017 rule #9, stress
        {"R09-018", "9", "stress", "integrate", "x", "(18*x + 11)*(81*x^2 + 99*x + 101)^(3/2)", "2*(81*x^2 + 99*x + 101)^(5/2)/45"},  // R09-018 rule #9, stress
        {"R09-019", "9", "stress", "integrate", "x", "(30*x^2 + 1)/sqrt(100*x^3 + 10*x + 111)", "sqrt(100*x^3 + 10*x + 111)/5"},  // R09-019 rule #9, stress
        {"R09-020", "9", "stress", "integrate", "x", "(15*x^2 + 4)/(25*x^3 + 20*x + 49)^3", "-1/(10*(25*x^3 + 20*x + 49)^2)"},  // R09-020 rule #9, stress
        {"R09-021", "9", "stress", "integrate", "x", "(35*x^4 + 5)/(49*x^5 + 35*x + 26)", "log(49*x^5 + 35*x + 26)/7"},  // R09-021 rule #9, stress
        {"R09-022", "9", "stress", "integrate", "x", "(10*x^4 + 3)*(4*x^5 + 6*x + 13)^2", "(4*x^5 + 6*x + 13)^3/6"},  // R09-022 rule #9, stress
        {"R09-023", "9", "stress", "integrate", "x", "4*(7*x^3 + 2)*(49*x^4 + 56*x + 71)^4", "(49*x^4 + 56*x + 71)^5/35"},  // R09-023 rule #9, stress
        {"R09-024", "9", "stress", "integrate", "x", "(32*x^3 + 5)*(64*x^4 + 40*x + 53)^(3/2)", "(64*x^4 + 40*x + 53)^(5/2)/20"},  // R09-024 rule #9, stress
        {"R09-025", "9", "stress", "integrate", "x", "(4*x + 8)/sqrt(4*x^2 + 16*x + 22)", "sqrt(4*x^2 + 16*x + 22)"},  // R09-025 rule #9, stress
        {"R09-026", "9", "stress", "integrate", "x", "(2*x + 3)/(32*(x^2 + 3*x + 3)^3)", "-1/(4*(4*x^2 + 12*x + 12)^2)"},  // R09-026 rule #9, stress
        {"R09-027", "9", "stress", "integrate", "x", "(5*x^4 + 2)/(2*x^5 + 4*x + 13)", "log(4*x^5 + 8*x + 26)/2"},  // R09-027 rule #9, stress
        {"R09-028", "9", "stress", "integrate", "x", "(6*x^2 + 6)*(4*x^3 + 12*x + 22)^2", "(4*x^3 + 12*x + 22)^3/6"},  // R09-028 rule #9, stress
        {"R09-029", "9", "stress", "integrate", "x", "786432*x^14 + 851968*x^12 + 4128768*x^11 + 360448*x^10 + 3440640*x^9 + 8202240*x^8 + 1032192*x^7 + 4748800*x^6 + 7241472*x^5 + 846976*x^4 + 2376192*x^3 + 2376108*x^2 + 148176*x + 194481", "(16*x^3 + 4*x + 21)^5/20"},  // R09-029 rule #9, stress
        {"R09-030", "9", "stress", "integrate", "x", "625*(3*x^2 + 2)*(x^3 + 2*x + 2)^(3/2)", "2*(25*x^3 + 50*x + 50)^(5/2)/25"},  // R09-030 rule #9, stress
        {"R09-031", "9", "stress", "integrate", "x", "(8*x^3 + 7)/sqrt(4*x^4 + 14*x + 17)", "sqrt(4*x^4 + 14*x + 17)"},  // R09-031 rule #9, stress
        {"R10-006", "10", "composition", "integrate", "x", "(28*x^3 + 9)/sqrt(49*x^4 + 63*x + 65)", "2*sqrt(49*x^4 + 63*x + 65)/7"},  // R10-006 rule #10, composition
        {"R10-007", "10", "composition", "integrate", "x", "(24*x^3 + 4)/sqrt(36*x^4 + 24*x + 10)", "sqrt(36*x^4 + 24*x + 10)/3"},  // R10-007 rule #10, composition
        {"R10-008", "10", "composition", "integrate", "x", "3*(4*x^2 + 1)/sqrt(16*x^3 + 12*x + 39)", "sqrt(16*x^3 + 12*x + 39)/2"},  // R10-008 rule #10, composition
        {"R10-009", "10", "composition", "integrate", "x", "(8*x^3 + 7)/sqrt(4*x^4 + 14*x + 17)", "sqrt(4*x^4 + 14*x + 17)"},  // R10-009 rule #10, composition
        {"R10-010", "10", "composition", "integrate", "x", "(6*x^2 + 6)/sqrt(4*x^3 + 12*x + 24)", "sqrt(4*x^3 + 12*x + 24)"},  // R10-010 rule #10, composition
        {"R10-011", "10", "composition", "integrate", "x", "(36*x^3 + 8)/sqrt(81*x^4 + 72*x + 98)", "2*sqrt(81*x^4 + 72*x + 98)/9"},  // R10-011 rule #10, composition
        {"R10-012", "10", "composition", "integrate", "x", "sqrt(3)*(4*x + 3)/sqrt(12*x^2 + 18*x + 11)", "sqrt(36*x^2 + 54*x + 33)/3"},  // R10-012 rule #10, composition
        {"R10-013", "10", "composition", "integrate", "x", "sqrt(2)*(8*x + 5)/sqrt(32*x^2 + 40*x + 49)", "sqrt(64*x^2 + 80*x + 98)/4"},  // R10-013 rule #10, composition
        {"R10-014", "10", "stress", "integrate", "x", "(4*x^3 + 3)/sqrt(x^4 + 3*x + 5)", "2*sqrt(x^4 + 3*x + 5)"},  // R10-014 rule #10, stress
        {"R10-015", "10", "stress", "integrate", "x", "(50*x^4 + 3)/sqrt(100*x^5 + 30*x + 73)", "sqrt(100*x^5 + 30*x + 73)/5"},  // R10-015 rule #10, stress
        {"R10-016", "10", "stress", "integrate", "x", "sqrt(3)*(4*x^3 + 3)/sqrt(3*x^4 + 9*x + 13)", "2*sqrt(9*x^4 + 27*x + 39)/3"},  // R10-016 rule #10, stress
        {"R10-017", "10", "stress", "integrate", "x", "2*sqrt(2)*(5*x + 2)/sqrt(50*x^2 + 40*x + 39)", "sqrt(100*x^2 + 80*x + 78)/5"},  // R10-017 rule #10, stress
        {"R10-018", "10", "stress", "integrate", "x", "(45*x^4 + 11)/sqrt(81*x^5 + 99*x + 74)", "2*sqrt(81*x^5 + 99*x + 74)/9"},  // R10-018 rule #10, stress
        {"R10-019", "10", "stress", "integrate", "x", "(18*x + 10)/sqrt(81*x^2 + 90*x + 73)", "2*sqrt(81*x^2 + 90*x + 73)/9"},  // R10-019 rule #10, stress
        {"R10-020", "10", "stress", "integrate", "x", "(20*x + 7)/sqrt(100*x^2 + 70*x + 87)", "sqrt(100*x^2 + 70*x + 87)/5"},  // R10-020 rule #10, stress
        {"R10-021", "10", "stress", "integrate", "x", "(14*x + 1)/sqrt(49*x^2 + 7*x + 36)", "2*sqrt(49*x^2 + 7*x + 36)/7"},  // R10-021 rule #10, stress
        {"R10-022", "10", "stress", "integrate", "x", "(15*x^4 + 4)/sqrt(9*x^5 + 12*x + 25)", "2*sqrt(9*x^5 + 12*x + 25)/3"},  // R10-022 rule #10, stress
        {"R10-023", "10", "stress", "integrate", "x", "(15*x^4 + 4)/sqrt(9*x^5 + 12*x + 7)", "2*sqrt(9*x^5 + 12*x + 7)/3"},  // R10-023 rule #10, stress
        {"R10-024", "10", "stress", "integrate", "x", "(28*x^3 + 9)/sqrt(49*x^4 + 63*x + 44)", "2*sqrt(49*x^4 + 63*x + 44)/7"},  // R10-024 rule #10, stress
        {"R10-025", "10", "stress", "integrate", "x", "(25*x^4 + 4)/sqrt(25*x^5 + 20*x + 12)", "sqrt(100*x^5 + 80*x + 48)/5"},  // R10-025 rule #10, stress
        {"R10-026", "10", "stress", "integrate", "x", "(6*x^2 + 7)/sqrt(4*x^3 + 14*x + 13)", "sqrt(4*x^3 + 14*x + 13)"},  // R10-026 rule #10, stress
        {"R10-027", "10", "stress", "integrate", "x", "(8*x + 3)/sqrt(16*x^2 + 12*x + 39)", "sqrt(16*x^2 + 12*x + 39)/2"},  // R10-027 rule #10, stress
        {"R10-028", "10", "stress", "integrate", "x", "sqrt(2)*(9*x^2 + 4)/sqrt(18*x^3 + 24*x + 13)", "sqrt(36*x^3 + 48*x + 26)/3"},  // R10-028 rule #10, stress
        {"R10-029", "10", "stress", "integrate", "x", "(28*x^3 + 5)/sqrt(49*x^4 + 35*x + 61)", "2*sqrt(49*x^4 + 35*x + 61)/7"},  // R10-029 rule #10, stress
        {"R11-006", "11", "composition", "integrate", "x", "(-(10*x + 6)*(9*x^4 + 5*x + 6) + (36*x^3 + 5)*(5*x^2 + 6*x + 9))/(5*x^2 + 6*x + 9)^2", "(9*x^4 + 5*x + 6)/(5*x^2 + 6*x + 9)"},  // R11-006 rule #11, composition
        {"R11-007", "11", "composition", "integrate", "x", "(77*x^4 + 198*x^3 + 314*x^2 - 126*x - 4)/(49*x^4 + 126*x^3 + 235*x^2 + 198*x + 121)", "(11*x^3 + 7*x + 9)/(7*x^2 + 9*x + 11)"},  // R11-007 rule #11, composition
        {"R11-008", "11", "composition", "integrate", "x", "(18*x^6 + 20*x^5 + 5*x^4 - 36*x^2 - 60*x - 19)/((2*x + 1)^2*(3*x + 1)^2)", "(x^5 + 6*x + 5)/(6*x^2 + 5*x + 1)"},  // R11-008 rule #11, composition
        {"R11-009", "11", "composition", "integrate", "x", "(-(6*x + 5)*(x^5 + 3*x + 5) + (5*x^4 + 3)*(3*x^2 + 5*x + 1))/(3*x^2 + 5*x + 1)^2", "(x^5 + 3*x + 5)/(3*x^2 + 5*x + 1)"},  // R11-009 rule #11, composition
        {"R11-010", "11", "composition", "integrate", "x", "(-(12*x + 3)*(8*x^5 + 6*x + 3) + (40*x^4 + 6)*(6*x^2 + 3*x + 8))/(6*x^2 + 3*x + 8)^2", "(8*x^5 + 6*x + 3)/(6*x^2 + 3*x + 8)"},  // R11-010 rule #11, composition
        {"R11-011", "11", "composition", "integrate", "x", "(-15*x^2 - 126*x - 67)/(81*x^4 + 198*x^3 + 229*x^2 + 132*x + 36)", "(6*x^2 + 9*x + 11)/(9*x^2 + 11*x + 6)"},  // R11-011 rule #11, composition
        {"R11-012", "11", "composition", "integrate", "x", "-(x + 3)*(27*x + 25)/(6*x^2 + 9*x + 1)^2", "(x^2 + 6*x + 9)/(6*x^2 + 9*x + 1)"},  // R11-012 rule #11, composition
        {"R11-013", "11", "composition", "integrate", "x", "(-3*(4*x + 3)*(5*x^5 + 6*x + 9) + (25*x^4 + 6)*(6*x^2 + 9*x + 5))/(6*x^2 + 9*x + 5)^2", "(5*x^5 + 6*x + 9)/(6*x^2 + 9*x + 5)"},  // R11-013 rule #11, composition
        {"R11-014", "11", "stress", "integrate", "x", "(-(14*x + 1)*(2*x^5 + 7*x + 1) + (10*x^4 + 7)*(7*x^2 + x + 2))/(7*x^2 + x + 2)^2", "(2*x^5 + 7*x + 1)/(7*x^2 + x + 2)"},  // R11-014 rule #11, stress
        {"R11-015", "11", "stress", "integrate", "x", "(40*x^4 + 40*x^3 + 284*x^2 - 16*x + 36)/(16*x^4 + 16*x^3 + 84*x^2 + 40*x + 100)", "(10*x^3 + 4*x + 2)/(4*x^2 + 2*x + 10)"},  // R11-015 rule #11, stress
        {"R11-016", "11", "stress", "integrate", "x", "(30*x^6 + 60*x^5 + 125*x^4 - 4*x^2 - 12*x + 1)/(2*x^2 + 3*x + 5)^2", "(5*x^5 + 2*x + 3)/(2*x^2 + 3*x + 5)"},  // R11-016 rule #11, stress
        {"R11-017", "11", "stress", "integrate", "x", "(-(10*x + 7)*(11*x^5 + 5*x + 7) + 5*(11*x^4 + 1)*(5*x^2 + 7*x + 11))/(5*x^2 + 7*x + 11)^2", "(11*x^5 + 5*x + 7)/(5*x^2 + 7*x + 11)"},  // R11-017 rule #11, stress
        {"R11-018", "11", "stress", "integrate", "x", "((8*x + 9)*(9*x^2 + 8*x + 4) - (18*x + 8)*(4*x^2 + 9*x + 8))/(9*x^2 + 8*x + 4)^2", "(4*x^2 + 9*x + 8)/(9*x^2 + 8*x + 4)"},  // R11-018 rule #11, stress
        {"R11-019", "11", "stress", "integrate", "x", "(33*x^4 + 12*x^3 - 94*x^2 - 44*x + 29)/(121*x^4 + 44*x^3 + 70*x^2 + 12*x + 9)", "(3*x^3 + 11*x + 2)/(11*x^2 + 2*x + 3)"},  // R11-019 rule #11, stress
        {"R11-020", "11", "stress", "integrate", "x", "(22*x^5 + 330*x^4 + 484*x^3 - x^2 - 20*x - 89)/(x^2 + 10*x + 11)^2", "(11*x^4 + x + 10)/(x^2 + 10*x + 11)"},  // R11-020 rule #11, stress
        {"R11-021", "11", "stress", "integrate", "x", "(-(4*x + 1)*(3*x^3 + 2*x + 1) + (9*x^2 + 2)*(2*x^2 + x + 3))/(2*x^2 + x + 3)^2", "(9*x^3 + 6*x + 3)/(6*x^2 + 3*x + 9)"},  // R11-021 rule #11, stress
        {"R11-022", "11", "stress", "integrate", "x", "(-(2*x + 11)*(3*x^2 + x + 11) + (6*x + 1)*(x^2 + 11*x + 3))/(x^2 + 11*x + 3)^2", "(3*x^2 + x + 11)/(x^2 + 11*x + 3)"},  // R11-022 rule #11, stress
        {"R11-023", "11", "stress", "integrate", "x", "(21*x^6 + 224*x^5 + 245*x^4 - x^2 - 16*x - 57)/(x^4 + 16*x^3 + 78*x^2 + 112*x + 49)", "(7*x^5 + x + 8)/(x^2 + 8*x + 7)"},  // R11-023 rule #11, stress
        {"R11-024", "11", "stress", "integrate", "x", "-(10*x^2 + 72*x + 33)/(8*x^2 + 9*x + 6)^2", "(6*x^2 + 8*x + 9)/(8*x^2 + 9*x + 6)"},  // R11-024 rule #11, stress
        {"R11-025", "11", "stress", "integrate", "x", "(-2*(x + 5)*(2*x^4 + x + 10) + (8*x^3 + 1)*(x^2 + 10*x + 2))/(x^2 + 10*x + 2)^2", "(2*x^4 + x + 10)/(x^2 + 10*x + 2)"},  // R11-025 rule #11, stress
        {"R11-026", "11", "stress", "integrate", "x", "((8*x + 7)*(7*x^2 + 10*x + 4) - (14*x + 10)*(4*x^2 + 7*x + 10))/(7*x^2 + 10*x + 4)^2", "(4*x^2 + 7*x + 10)/(7*x^2 + 10*x + 4)"},  // R11-026 rule #11, stress
        {"R11-027", "11", "stress", "integrate", "x", "(231*x^6 + 84*x^5 + 245*x^4 - 121*x^2 - 66*x + 68)/(121*x^4 + 66*x^3 + 163*x^2 + 42*x + 49)", "(7*x^5 + 11*x + 3)/(11*x^2 + 3*x + 7)"},  // R11-027 rule #11, stress
        {"R11-028", "11", "stress", "integrate", "x", "(168*x^6 + 84*x^5 + 245*x^4 - 64*x^2 - 48*x + 47)/(8*x^2 + 3*x + 7)^2", "(7*x^5 + 8*x + 3)/(8*x^2 + 3*x + 7)"},  // R11-028 rule #11, stress
        {"R11-029", "11", "stress", "integrate", "x", "(-(4*x + 11)*(9*x^3 + 2*x + 11) + (27*x^2 + 2)*(2*x^2 + 11*x + 9))/(2*x^2 + 11*x + 9)^2", "(9*x^3 + 2*x + 11)/(2*x^2 + 11*x + 9)"},  // R11-029 rule #11, stress
        {"R12-007", "12", "composition", "integrate", "x", "(-(22*x + 1)*(10*x^3 + 11*x + 1) + (30*x^2 + 11)*(11*x^2 + x + 10))/((11*x^2 + x + 10)*(10*x^3 + 11*x + 1))", "log((10*x^3 + 11*x + 1)/(11*x^2 + x + 10))"},  // R12-007 rule #12, composition
        {"R12-008", "12", "composition", "integrate", "x", "(20*x^4 + 28*x^3 - 88*x^2 - 140*x - 29)/(20*x^5 + 14*x^4 + 104*x^3 + 140*x^2 + 69*x + 14)", "log((2*x^3 + 10*x + 7)/(10*x^2 + 7*x + 2))"},  // R12-008 rule #12, composition
        {"R12-009", "12", "composition", "integrate", "x", "(2*x^4 + 16*x^3 - x^2 - 32*x - 62)/((2*x^2 + 8*x + 1)*(x^3 + 2*x + 8))", "log((x^3 + 2*x + 8)/(2*x^2 + 8*x + 1))"},  // R12-009 rule #12, composition
        {"R12-010", "12", "composition", "integrate", "x", "(-(8*x + 3)*(x^3 + 4*x + 3) + (3*x^2 + 4)*(4*x^2 + 3*x + 1))/((4*x^2 + 3*x + 1)*(x^3 + 4*x + 3))", "log((2*x^3 + 8*x + 6)/(8*x^2 + 6*x + 2))"},  // R12-010 rule #12, composition
        {"R12-011", "12", "composition", "integrate", "x", "(-(20*x + 11)*(x^3 + 10*x + 11) + (3*x^2 + 10)*(10*x^2 + 11*x + 1))/((10*x^2 + 11*x + 1)*(x^3 + 10*x + 11))", "log((x^3 + 10*x + 11)/(10*x^2 + 11*x + 1))"},  // R12-011 rule #12, composition
        {"R12-012", "12", "composition", "integrate", "x", "(24*x^6 + 320*x^5 + 320*x^4 - x^2 - 20*x - 92)/(8*x^7 + 80*x^6 + 64*x^5 + x^3 + 20*x^2 + 108*x + 80)", "log((8*x^5 + x + 10)/(x^2 + 10*x + 8))"},  // R12-012 rule #12, composition
        {"R12-013", "12", "composition", "integrate", "x", "(189*x^6 + 396*x^5 + 405*x^4 - 49*x^2 - 154*x - 58)/((7*x^2 + 11*x + 9)*(9*x^5 + 7*x + 11))", "log((9*x^5 + 7*x + 11)/(7*x^2 + 11*x + 9))"},  // R12-013 rule #12, composition
        {"R12-014", "12", "composition", "integrate", "x", "(-(2*x + 11)*(10*x^2 + x + 11) + (20*x + 1)*(x^2 + 11*x + 10))/((x^2 + 11*x + 10)*(10*x^2 + x + 11))", "log((10*x^2 + x + 11)/(x^2 + 11*x + 10))"},  // R12-014 rule #12, composition
        {"R12-015", "12", "stress", "integrate", "x", "((14*x + 8)*(8*x^2 + 3*x + 7) - (16*x + 3)*(7*x^2 + 8*x + 3))/((7*x^2 + 8*x + 3)*(8*x^2 + 3*x + 7))", "log((7*x^2 + 8*x + 3)/(8*x^2 + 3*x + 7))"},  // R12-015 rule #12, stress
        {"R12-016", "12", "stress", "integrate", "x", "(48*x^5 + 36*x^4 + 36*x^3 - 64*x^2 - 64*x + 8)/(24*x^6 + 12*x^5 + 9*x^4 + 64*x^3 + 64*x^2 + 40*x + 12)", "log((3*x^4 + 8*x + 4)/(8*x^2 + 4*x + 3))"},  // R12-016 rule #12, stress
        {"R12-017", "12", "stress", "integrate", "x", "-(53*x^2 + 94*x + 13)/((4*x^2 + 9*x + 7)*(9*x^2 + 7*x + 4))", "log((4*x^2 + 9*x + 7)/(9*x^2 + 7*x + 4))"},  // R12-017 rule #12, stress
        {"R12-018", "12", "stress", "integrate", "x", "(-2*(2*x + 5)*(9*x^5 + 2*x + 10) + (45*x^4 + 2)*(2*x^2 + 10*x + 9))/((2*x^2 + 10*x + 9)*(9*x^5 + 2*x + 10))", "log((9*x^5 + 2*x + 10)/(2*x^2 + 10*x + 9))"},  // R12-018 rule #12, stress
        {"R12-019", "12", "stress", "integrate", "x", "(-(22*x + 5)*(4*x^3 + 11*x + 5) + (12*x^2 + 11)*(11*x^2 + 5*x + 4))/((11*x^2 + 5*x + 4)*(4*x^3 + 11*x + 5))", "log((4*x^3 + 11*x + 5)/(11*x^2 + 5*x + 4))"},  // R12-019 rule #12, stress
        {"R12-020", "12", "stress", "integrate", "x", "(77*x^4 + 14*x^3 + 26*x^2 - 22*x + 76)/(77*x^5 + 7*x^4 + 170*x^3 + 22*x^2 + 78*x + 7)", "log((7*x^3 + 11*x + 1)/(11*x^2 + x + 7))"},  // R12-020 rule #12, stress
        {"R12-021", "12", "stress", "integrate", "x", "(2*x^4 + 12*x^3 - x^2 - 24*x - 34)/((2*x^2 + 6*x + 1)*(x^3 + 2*x + 6))", "log((x^3 + 2*x + 6)/(2*x^2 + 6*x + 1))"},  // R12-021 rule #12, stress
        {"R12-022", "12", "stress", "integrate", "x", "(-2*(x + 5)*(4*x^4 + x + 10) + (16*x^3 + 1)*(x^2 + 10*x + 4))/((x^2 + 10*x + 4)*(4*x^4 + x + 10))", "log((4*x^4 + x + 10)/(x^2 + 10*x + 4))"},  // R12-022 rule #12, stress
        {"R12-023", "12", "stress", "integrate", "x", "(-(20*x + 2)*(5*x^3 + 10*x + 2) + (15*x^2 + 10)*(10*x^2 + 2*x + 5))/((10*x^2 + 2*x + 5)*(5*x^3 + 10*x + 2))", "log((5*x^3 + 10*x + 2)/(10*x^2 + 2*x + 5))"},  // R12-023 rule #12, stress
        {"R12-024", "12", "stress", "integrate", "x", "(80*x^5 + 96*x^4 + 256*x^3 - 25*x^2 - 40*x + 24)/(40*x^6 + 32*x^5 + 64*x^4 + 25*x^3 + 40*x^2 + 56*x + 32)", "log((8*x^4 + 5*x + 4)/(5*x^2 + 4*x + 8))"},  // R12-024 rule #12, stress
        {"R12-025", "12", "stress", "integrate", "x", "-(37*x^2 - 114*x - 63)/((8*x^2 + 3*x + 9)*(9*x^2 + 8*x + 3))", "log((9*x^2 + 8*x + 3)/(8*x^2 + 3*x + 9))"},  // R12-025 rule #12, stress
        {"R12-026", "12", "stress", "integrate", "x", "5*(-(4*x + 1)*(6*x^5 + 10*x + 5) + 2*(3*x^4 + 1)*(10*x^2 + 5*x + 6))/((10*x^2 + 5*x + 6)*(6*x^5 + 10*x + 5))", "log((6*x^5 + 10*x + 5)/(10*x^2 + 5*x + 6))"},  // R12-026 rule #12, stress
        {"R12-027", "12", "stress", "integrate", "x", "(-(2*x + 3)*(5*x^5 + x + 3) + (25*x^4 + 1)*(x^2 + 3*x + 5))/((x^2 + 3*x + 5)*(5*x^5 + x + 3))", "log((5*x^5 + x + 3)/(x^2 + 3*x + 5))"},  // R12-027 rule #12, stress
        {"R12-028", "12", "stress", "integrate", "x", "(-76*x^2 - 88*x - 16)/(9*x^4 + 86*x^3 + 91*x^2 + 34*x + 5)", "log((x^2 + 9*x + 5)/(9*x^2 + 5*x + 1))"},  // R12-028 rule #12, stress
        {"R12-029", "12", "stress", "integrate", "x", "-6*(16*x^2 + 13*x + 1)/((x^2 + 10*x + 4)*(10*x^2 + 4*x + 1))", "log((x^2 + 10*x + 4)/(10*x^2 + 4*x + 1))"},  // R12-029 rule #12, stress
        {"R12-030", "12", "stress", "integrate", "x", "(-(4*x + 3)*(4*x^3 + 2*x + 3) + 2*(6*x^2 + 1)*(2*x^2 + 3*x + 4))/((2*x^2 + 3*x + 4)*(4*x^3 + 2*x + 3))", "log((4*x^3 + 2*x + 3)/(2*x^2 + 3*x + 4))"},  // R12-030 rule #12, stress
        {"R13-006", "13", "composition", "integrate", "x", "1/((x + 3)*(x + 13))", "log(x + 3)/10 - log(x + 13)/10"},  // R13-006 rule #13, composition
        {"R13-007", "13", "composition", "integrate", "x", "1/(x^2 + 18*x + 80)", "log(x + 8)/2 - log(x + 10)/2"},  // R13-007 rule #13, composition
        {"R13-008", "13", "composition", "integrate", "x", "1/((x + 11)*(x + 19))", "log(x + 11)/8 - log(x + 19)/8"},  // R13-008 rule #13, composition
        {"R13-009", "13", "composition", "integrate", "x", "1/((x + 9)*(x + 11))", "log(x + 9)/2 - log(x + 11)/2"},  // R13-009 rule #13, composition
        {"R13-010", "13", "composition", "integrate", "x", "1/((x + 11)*(x + 19))", "log(x + 11)/8 - log(x + 19)/8"},  // R13-010 rule #13, composition
        {"R13-011", "13", "composition", "integrate", "x", "1/(x^2 + 34*x + 280)", "log(x + 14)/6 - log(x + 20)/6"},  // R13-011 rule #13, composition
        {"R13-012", "13", "composition", "integrate", "x", "1/((x + 10)*(x + 11))", "log(x + 10) - log(x + 11)"},  // R13-012 rule #13, composition
        {"R13-013", "13", "composition", "integrate", "x", "1/((x + 13)*(x + 16))", "log(x + 13)/3 - log(x + 16)/3"},  // R13-013 rule #13, composition
        {"R13-014", "13", "stress", "integrate", "x", "1/((x + 7)*(x + 12))", "log(x + 7)/5 - log(x + 12)/5"},  // R13-014 rule #13, stress
        {"R13-015", "13", "stress", "integrate", "x", "1/(x^2 + 14*x + 45)", "log(x + 5)/4 - log(x + 9)/4"},  // R13-015 rule #13, stress
        {"R13-016", "13", "stress", "integrate", "x", "1/((x + 4)*(x + 15))", "log(x + 4)/11 - log(x + 15)/11"},  // R13-016 rule #13, stress
        {"R13-017", "13", "stress", "integrate", "x", "1/((x + 13)*(x + 16))", "log(x + 13)/3 - log(x + 16)/3"},  // R13-017 rule #13, stress
        {"R13-018", "13", "stress", "integrate", "x", "1/((x + 4)*(x + 10))", "log(x + 4)/6 - log(x + 10)/6"},  // R13-018 rule #13, stress
        {"R13-019", "13", "stress", "integrate", "x", "1/(x^2 + 39*x + 350)", "log(x + 14)/11 - log(x + 25)/11"},  // R13-019 rule #13, stress
        {"R13-020", "13", "stress", "integrate", "x", "1/((x + 7)*(x + 18))", "log(x + 7)/11 - log(x + 18)/11"},  // R13-020 rule #13, stress
        {"R13-021", "13", "stress", "integrate", "x", "1/((x + 14)*(x + 17))", "log(x + 14)/3 - log(x + 17)/3"},  // R13-021 rule #13, stress
        {"R13-022", "13", "stress", "integrate", "x", "1/((x + 8)*(x + 19))", "log(x + 8)/11 - log(x + 19)/11"},  // R13-022 rule #13, stress
        {"R13-023", "13", "stress", "integrate", "x", "1/(x^2 + 32*x + 231)", "log(x + 11)/10 - log(x + 21)/10"},  // R13-023 rule #13, stress
        {"R13-024", "13", "stress", "integrate", "x", "1/((x + 7)*(x + 13))", "log(x + 7)/6 - log(x + 13)/6"},  // R13-024 rule #13, stress
        {"R13-025", "13", "stress", "integrate", "x", "1/((x + 17)*(x + 27))", "log(x + 17)/10 - log(x + 27)/10"},  // R13-025 rule #13, stress
        {"R13-026", "13", "stress", "integrate", "x", "1/((x + 7)*(x + 15))", "log(x + 7)/8 - log(x + 15)/8"},  // R13-026 rule #13, stress
        {"R13-027", "13", "stress", "integrate", "x", "1/(x^2 + 21*x + 104)", "log(x + 8)/5 - log(x + 13)/5"},  // R13-027 rule #13, stress
        {"R13-028", "13", "stress", "integrate", "x", "1/((x + 2)*(x + 10))", "log(x + 2)/8 - log(x + 10)/8"},  // R13-028 rule #13, stress
        {"R13-029", "13", "stress", "integrate", "x", "1/((x + 18)*(x + 29))", "log(x + 18)/11 - log(x + 29)/11"},  // R13-029 rule #13, stress
        {"R02-030", "2", "combined", "integrate", "x", "(3*x^2*(x + 2)*(x^2 + 1)*exp(x) - (x + 2)*(x^2 + 1)*(x^6 + 1) + (x^6 + 1)*(-x^2 + 2*x*(x + 2) - 1)*exp(x))*exp(-x)/((x + 2)*(x^2 + 1)*(x^6 + 1))", "log((x^2 + 1)/(x + 2)) + atan(x^3) + exp(-x)"},  // R02-030 rule #2, combined, multiple rule families
        {"R06-034", "6", "combined", "integrate", "x", "x*(x^2*(x^2 + 1)*exp(x) + 2)/(x^2 + 1)", "x^3*exp(x) - 3*x^2*exp(x) + 6*x*exp(x) - 6*exp(x) + log(x^2 + 1)"},  // R06-034 rule #6, combined, multiple rule families
        {"R11-030", "11", "combined", "integrate", "x", "x*(10*x^2*(x^2 + 2)^2 + 3*x*(x^2 + 2)*sqrt(5*x^4 + 3) - 2*(x^3 + 1)*sqrt(5*x^4 + 3))/((x^2 + 2)^2*sqrt(5*x^4 + 3))", "sqrt(5*x^4 + 3) + (x^3 + 1)/(x^2 + 2)"},  // R11-030 rule #11, combined, multiple rule families
    };

    int solved = 0, wrong = 0, declined = 0, formal_skipped = 0, heavy_skipped = 0;
    for (const auto& c : cases) {
        // Formal rows dispatch BEFORE parsing: they are written with unevaluated
        // Integral()/Derivative() nodes, which this grammar does not have.
        if (c.kind == "formal_reference") {
            test::defer(c.id, "formal case: needs unevaluated Integral/Derivative nodes");
            ++formal_skipped;
            continue;
        }
        // Heavy tier (level "stress"/"combined") runs only under ALGEBRA_STRESS=1;
        // otherwise it defers visibly instead of silently disappearing.
        if (!test::level_enabled(c.level)) {
            test::defer(c.id, std::string("heavy level '") + std::string(c.level)
                              + "' (ALGEBRA_STRESS=1 runs it)");
            ++heavy_skipped;
            continue;
        }
        auto e = parse(c.input);
        if (!e) {
            test::check(c.id, false, std::string("parse failed: ") + std::string(c.input));
            ++wrong;
            continue;
        }
        auto res = engine::integrate(*e, c.var);
        const bool success = (res.status == engine::Status::Success);
        const bool oracle = success && fg_deriv_ok(res.antiderivative, *e, c.var);
        if (c.kind == "reject_binding") {
            // The mis-bound formula must not ship a primitive that does not
            // differentiate back to the integrand.
            const bool ok = (!success) || oracle;
            test::check(c.id, ok, std::string(c.input) + " -> "
                + (res.antiderivative ? res.antiderivative->print() : std::string("(refused)")));
            if (!ok) ++wrong; else ++declined;
            continue;
        }
        if (!oracle) {
            // A primitive failing the oracle is a fabricated answer: fail. An honest
            // decline (no primitive at all) is DEFERRED — visible and counted, never
            // silently dropped.
            if (res.antiderivative) {
                test::check(c.id, false,
                            std::string(c.input) + " -> WRONG F=" + res.antiderivative->print());
                ++wrong;
            } else {
                test::defer(c.id, "engine declined (§2.02 gap)");
                ++declined;
            }
            continue;
        }
        ++solved;
        // The matrix row itself must be a true antiderivative: a wrong row would
        // otherwise silently bless whatever the engine returns.
        auto exp_e = parse(c.expected);
        test::check((std::string(c.id) + " row"), exp_e && fg_deriv_ok(exp_e, *e, c.var),
                    std::string("expected ") + std::string(c.expected));
    }
    std::cout << "  FG summary: solved=" << solved << " declined=" << declined
              << " heavy_skipped=" << heavy_skipped << " formal_skipped=" << formal_skipped
              << " wrong=" << wrong << "\n";
    TEST_ASSERT(wrong == 0);
}

}  // namespace expr_tests
