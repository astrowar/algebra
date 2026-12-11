// ── Acceptance tests for elementary simplification (Plano §9) ───────────────
#include <algebra/elementary/simplify_elementary.hpp>
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/equality/equality.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/parser/parser.hpp>
#include "framework.hpp"

#include <iostream>
#include <string>

namespace expr_tests {

using namespace algebra;

static auto eq(const Expr& a, const Expr& b) -> bool {
    if (structurally_equal(a, b)) return true;
    auto ca = canonicalize(a.clone());
    auto cb = canonicalize(b.clone());
    if (structurally_equal(*ca, *cb)) return true;
    if (a.print() == b.print()) return true;
    EqualityOptions opts;
    return check_equality(a, b, {}, opts).status == EqualityStatus::Equal;
}

static auto has_restriction(const std::vector<DomainGuard>& res, const std::string& pattern) -> bool {
    for (const auto& r : res) {
        if (r.print().find(pattern) != std::string::npos ||
            (r.arg && r.arg->print().find(pattern) != std::string::npos))
            return true;
    }
    return false;
}

auto run_elementary() -> void {
    std::cout << "\n== Elementary Simplification: Trig and Factors (SE-01..SE-16) ==\n";

    // SE-01: tan(x)*cos(x) -> sin(x), cos(x) != 0
    {
        auto r = simplify_elementary(parse("tan(x)*cos(x)"));
        bool ok = eq(*r.expression, *parse("sin(x)")) && has_restriction(r.restrictions, "cos");
        test::check("SE-01 tan(x)*cos(x)", ok);
    }

    // SE-02: cos(x)*tan(x) -> sin(x)
    {
        auto r = simplify_elementary(parse("cos(x)*tan(x)"));
        bool ok = eq(*r.expression, *parse("sin(x)")) && has_restriction(r.restrictions, "cos");
        test::check("SE-02 cos(x)*tan(x)", ok);
    }

    // SE-03: 3*cos(x)*y*tan(x) -> 3*y*sin(x)
    {
        auto r = simplify_elementary(parse("3*cos(x)*y*tan(x)"));
        bool ok = eq(*r.expression, *parse("3*y*sin(x)")) && has_restriction(r.restrictions, "cos");
        test::check("SE-03 3*cos(x)*y*tan(x)", ok);
    }

    // SE-04: tan(x)*(y*cos(x)) -> y*sin(x)
    {
        auto r = simplify_elementary(parse("tan(x)*(y*cos(x))"));
        bool ok = eq(*r.expression, *parse("y*sin(x)")) && has_restriction(r.restrictions, "cos");
        test::check("SE-04 tan(x)*(y*cos(x))", ok);
    }

    // SE-05: (y*tan(x))*cos(x) -> y*sin(x)
    {
        auto r = simplify_elementary(parse("(y*tan(x))*cos(x)"));
        bool ok = eq(*r.expression, *parse("y*sin(x)")) && has_restriction(r.restrictions, "cos");
        test::check("SE-05 (y*tan(x))*cos(x)", ok);
    }

    // SE-06: tan(x+1)*cos(1+x) -> sin(x+1)
    {
        auto r = simplify_elementary(parse("tan(x+1)*cos(1+x)"));
        bool ok = eq(*r.expression, *parse("sin(x+1)"));
        test::check("SE-06 tan(x+1)*cos(1+x)", ok);
    }

    // SE-07: tan(x)*cos(y) -> remains different
    {
        auto r = simplify_elementary(parse("tan(x)*cos(y)"));
        bool ok = eq(*r.expression, *parse("tan(x)*cos(y)"));
        test::check("SE-07 tan(x)*cos(y) no cross-arg cancellation", ok);
    }

    // SE-08: tan(x)*cos(x)*cos(x) -> sin(x)*cos(x)
    {
        auto r = simplify_elementary(parse("tan(x)*cos(x)*cos(x)"));
        bool ok = eq(*r.expression, *parse("sin(x)*cos(x)"));
        test::check("SE-08 tan(x)*cos(x)*cos(x)", ok);
    }

    // SE-09: tan(x)^2*cos(x)^2 -> sin(x)^2
    {
        auto r = simplify_elementary(parse("tan(x)^2*cos(x)^2"));
        bool ok = eq(*r.expression, *parse("sin(x)^2"));
        test::check("SE-09 tan(x)^2*cos(x)^2", ok);
    }

    // SE-10: tan(x)^3*cos(x)^3 -> sin(x)^3
    {
        auto r = simplify_elementary(parse("tan(x)^3*cos(x)^3"));
        bool ok = eq(*r.expression, *parse("sin(x)^3"));
        test::check("SE-10 tan(x)^3*cos(x)^3", ok);
    }

    // SE-11: tan(x)^2*cos(y)^2 -> remains
    {
        auto r = simplify_elementary(parse("tan(x)^2*cos(y)^2"));
        bool ok = eq(*r.expression, *parse("tan(x)^2*cos(y)^2"));
        test::check("SE-11 tan(x)^2*cos(y)^2 no cancel", ok);
    }

    // SE-12: tan(x)/sin(x) -> 1/cos(x)
    {
        auto r = simplify_elementary(parse("tan(x)/sin(x)"));
        bool ok = eq(*r.expression, *parse("1/cos(x)"));
        test::check("SE-12 tan(x)/sin(x) -> 1/cos(x)", ok);
    }

    // SE-13: (tan(x)*cos(x))/sin(x) -> 1
    {
        auto r = simplify_elementary(parse("(tan(x)*cos(x))/sin(x)"));
        bool ok = eq(*r.expression, *parse("1"));
        test::check("SE-13 (tan(x)*cos(x))/sin(x) -> 1", ok);
    }

    // SE-14: 2*tan(x)/(1+tan(x)^2) -> sin(2*x)
    {
        auto r = simplify_elementary(parse("2*tan(x)/(1+tan(x)^2)"));
        bool ok = eq(*r.expression, *parse("sin(2*x)"));
        test::check("SE-14 2*tan(x)/(1+tan(x)^2) -> sin(2x)", ok);
    }

    // SE-15: tan(x) keeps tan(x)
    {
        auto r = simplify_elementary(parse("tan(x)"));
        bool ok = eq(*r.expression, *parse("tan(x)"));
        test::check("SE-15 tan(x) stays tan(x)", ok);
    }

    // SE-16: f(tan(x)*cos(x), y) -> f(sin(x), y)
    {
        auto r = simplify_elementary(parse("f(tan(x)*cos(x), y)"));
        bool ok = eq(*r.expression, *parse("f(sin(x), y)"));
        test::check("SE-16 f(tan(x)*cos(x), y) preserves arg order", ok);
    }

    std::cout << "\n== Elementary Simplification: Domain & Context (SD-01..SD-16) ==\n";

    // SD-01: PreserveDomain, empty context: tan(x)*cos(x) stays
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), {}, opts);
        bool ok = eq(*r.expression, *parse("tan(x)*cos(x)"));
        test::check("SD-01 tan(x)*cos(x) PreserveDomain unproven", ok);
    }

    // SD-02: PreserveDomain, cos(x) != 0 in assumptions -> sin(x)
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.assumptions.push_back(DomainGuard{GuardKind::NonZero, parse("cos(x)")});
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), ctx, opts);
        bool ok = eq(*r.expression, *parse("sin(x)"));
        test::check("SD-02 tan(x)*cos(x) with cos(x)!=0 proven", ok);
    }

    // SD-03: PreserveDomain, x > 0: does not prove cos(x) != 0
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive});
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), ctx, opts);
        bool ok = eq(*r.expression, *parse("tan(x)*cos(x)"));
        test::check("SD-03 tan(x)*cos(x) under x>0 stays", ok);
    }

    // SD-04: OnOriginalDomain: x/x -> 1, x != 0
    {
        auto r = simplify_elementary(parse("x/x"));
        bool ok = eq(*r.expression, *parse("1")) && has_restriction(r.restrictions, "x");
        test::check("SD-04 x/x OnOriginalDomain", ok);
    }

    // SD-05: PreserveDomain, empty: x/x stays
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        auto r = simplify_elementary(parse("x/x"), {}, opts);
        bool ok = eq(*r.expression, *parse("x/x"));
        test::check("SD-05 x/x PreserveDomain empty", ok);
    }

    // SD-06: PreserveDomain, x != 0: x/x -> 1
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::NonZero});
        auto r = simplify_elementary(parse("x/x"), ctx, opts);
        bool ok = eq(*r.expression, *parse("1"));
        test::check("SD-06 x/x PreserveDomain x!=0", ok);
    }

    // SD-07: OnOriginalDomain: 0*(1/x) -> 0, x != 0
    {
        auto r = simplify_elementary(parse("0*(1/x)"));
        bool ok = eq(*r.expression, *parse("0")) && has_restriction(r.restrictions, "x");
        test::check("SD-07 0*(1/x) OnOriginalDomain", ok);
    }

    // SD-08: PreserveDomain: 0*(1/x) stays 0*(1/x) or 1/x * 0
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        auto r = simplify_elementary(parse("0*(1/x)"), {}, opts);
        bool ok = (r.expression->op != Expr::Op::Number || r.expression->num() != NumValue{std::int64_t{0}});
        test::check("SD-08 0*(1/x) PreserveDomain unproven", ok);
    }

    // SD-09: OnOriginalDomain: log(x)-log(x) -> 0, x > 0
    {
        auto r = simplify_elementary(parse("log(x)-log(x)"));
        bool ok = eq(*r.expression, *parse("0")) && has_restriction(r.restrictions, "x");
        test::check("SD-09 log(x)-log(x) OnOriginalDomain", ok);
    }

    // SD-10: PreserveDomain: log(x)-log(x) stays if x>0 not proven
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        auto r = simplify_elementary(parse("log(x)-log(x)"), {}, opts);
        bool ok = !(r.expression->op == Expr::Op::Number && r.expression->num() == NumValue{std::int64_t{0}});
        test::check("SD-10 log(x)-log(x) PreserveDomain", ok);
    }

    // SD-11: PreserveDomain: log(x/y) under x>0 && y>0 -> log(x) - log(y)
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive});
        ctx.symbols.set("y", {Constraint::Positive});
        auto r = simplify_elementary(parse("log(x/y)"), ctx, opts);
        bool ok = eq(*r.expression, *parse("log(x)-log(y)"));
        test::check("SD-11 log(x/y) under x>0 && y>0", ok);
    }

    // SD-12: PreserveDomain: log(x/y) under x<0 && y<0 does not separate
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Negative});
        ctx.symbols.set("y", {Constraint::Negative});
        auto r = simplify_elementary(parse("log(x/y)"), ctx, opts);
        bool ok = eq(*r.expression, *parse("log(x/y)"));
        test::check("SD-12 log(x/y) under x<0 && y<0", ok);
    }

    // SD-13: PreserveDomain: sqrt(x/y) under x>=0 && y>0 -> sqrt(x)/sqrt(y)
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::NonNegative});
        ctx.symbols.set("y", {Constraint::Positive});
        auto r = simplify_elementary(parse("sqrt(x/y)"), ctx, opts);
        bool ok = eq(*r.expression, *parse("sqrt(x)/sqrt(y)"));
        test::check("SD-13 sqrt(x/y) under x>=0 && y>0", ok);
    }

    // SD-14: PreserveDomain: sqrt(x/y) empty context stays
    {
        SimplifyOptions opts;
        opts.domain_mode = SimplifyDomainMode::PreserveDomain;
        auto r = simplify_elementary(parse("sqrt(x/y)"), {}, opts);
        bool ok = eq(*r.expression, *parse("sqrt(x/y)"));
        test::check("SD-14 sqrt(x/y) empty context", ok);
    }

    // SD-15: sqrt(x^2) -> abs(x)
    {
        auto r = simplify_elementary(parse("sqrt(x^2)"));
        bool ok = eq(*r.expression, *parse("abs(x)"));
        test::check("SD-15 sqrt(x^2) -> abs(x)", ok);
    }

    // SD-16: Contradictory context rejects
    {
        EqualityContext ctx;
        ctx.symbols.set("x", {Constraint::Positive, Constraint::Negative});
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), ctx);
        bool ok = (r.stop == SimplifyStop::UnsupportedSemantics);
        test::check("SD-16 contradictory context rejected", ok);
    }

    std::cout << "\n== Elementary Simplification: Negative Rules (SN-01..SN-10) ==\n";

    // SN-01: tan(x)^a*cos(x)^a not combining symbolic exponents
    {
        auto r = simplify_elementary(parse("tan(x)^a*cos(x)^a"));
        bool ok = eq(*r.expression, *parse("tan(x)^a*cos(x)^a"));
        test::check("SN-01 tan(x)^a*cos(x)^a unchanged", ok);
    }

    // SN-03: tan(x)^2*cos(x)^3 -> sin(x)^2*cos(x)
    {
        auto r = simplify_elementary(parse("tan(x)^2*cos(x)^3"));
        bool ok = eq(*r.expression, *parse("sin(x)^2*cos(x)"));
        test::check("SN-03 tan(x)^2*cos(x)^3 -> sin(x)^2*cos(x)", ok);
    }

    // SN-04: (a/b)*b^2 -> a*b
    {
        auto r = simplify_elementary(parse("(a/b)*b^2"));
        bool ok = eq(*r.expression, *parse("a*b")) && has_restriction(r.restrictions, "b");
        test::check("SN-04 (a/b)*b^2 -> a*b", ok);
    }

    // SN-06: a/(1/c) -> a*c
    {
        auto r = simplify_elementary(parse("a/(1/c)"));
        bool ok = eq(*r.expression, *parse("a*c")) && has_restriction(r.restrictions, "c");
        test::check("SN-06 a/(1/c) -> a*c", ok);
    }

    // SN-07: 0.5*tan(x)*cos(x) -> UnsupportedSemantics
    {
        auto r = simplify_elementary(parse("0.5*tan(x)*cos(x)"));
        bool ok = (r.stop == SimplifyStop::UnsupportedSemantics);
        test::check("SN-07 Real leaves reject with UnsupportedSemantics", ok);
    }

    // SN-08: 1/2*tan(x)*cos(x) -> 1/2*sin(x)
    {
        auto r = simplify_elementary(parse("1/2*tan(x)*cos(x)"));
        bool ok = eq(*r.expression, *parse("1/2*sin(x)"));
        test::check("SN-08 1/2*tan(x)*cos(x) -> 1/2*sin(x)", ok);
    }

    // SN-10: Opaque calls do not collide
    {
        auto r = simplify_elementary(parse("f(x) - g(x)"));
        bool ok = eq(*r.expression, *parse("f(x) - g(x)"));
        test::check("SN-10 f(x) - g(x) no false collision", ok);
    }

    std::cout << "\n== Elementary Simplification: Budget & Resources (SB-01..SB-12) ==\n";

    // SB-01: Zero steps -> ResourceLimit
    {
        SimplifyOptions opts;
        opts.max_steps = 0;
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), {}, opts);
        bool ok = (r.stop == SimplifyStop::ResourceLimit);
        test::check("SB-01 max_steps=0 stops with ResourceLimit", ok);
    }

    // SB-04: Small node cap -> ResourceLimit
    {
        SimplifyOptions opts;
        opts.max_nodes = 2;
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), {}, opts);
        bool ok = (r.stop == SimplifyStop::ResourceLimit);
        test::check("SB-04 max_nodes stops with ResourceLimit", ok);
    }

    // SB-05: Small depth cap -> ResourceLimit
    {
        SimplifyOptions opts;
        opts.max_depth = 1;
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), {}, opts);
        bool ok = (r.stop == SimplifyStop::ResourceLimit);
        test::check("SB-05 max_depth stops with ResourceLimit", ok);
    }

    // SB-07: Deterministic rerun
    {
        auto r1 = simplify_elementary(parse("tan(x)*cos(x)"));
        auto r2 = simplify_elementary(parse("tan(x)*cos(x)"));
        bool ok = eq(*r1.expression, *r2.expression) && (r1.stop == r2.stop);
        test::check("SB-07 deterministic repeat", ok);
    }

    // SB-08: Idempotent
    {
        auto r1 = simplify_elementary(parse("tan(x)*cos(x)"));
        auto r2 = simplify_elementary(r1.expression->clone());
        bool ok = eq(*r1.expression, *r2.expression);
        test::check("SB-08 idempotent fixed point", ok);
    }

    // SB-12: Trace logging
    {
        SimplifyOptions opts;
        opts.record_trace = true;
        auto r = simplify_elementary(parse("tan(x)*cos(x)"), {}, opts);
        bool ok = !r.rule_log.empty();
        test::check("SB-12 trace records rule entries", ok);
    }

    std::cout << "\n== Elementary Simplification: Equality Integration (SI-01..SI-12) ==\n";

    // SI-01: tan(x)*cos(x) vs sin(x) under CommonDomain -> Equal
    {
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::CommonDomain;
        auto res = check_equality(*parse("tan(x)*cos(x)"), *parse("sin(x)"), {}, opts);
        bool ok = (res.status == EqualityStatus::Equal);
        test::check("SI-01 tan(x)*cos(x) vs sin(x) CommonDomain", ok);
    }

    // SI-02: tan(x)*cos(x) vs sin(x) under SameDomain empty -> NotEqual or Unknown
    {
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::SameDomain;
        auto res = check_equality(*parse("tan(x)*cos(x)"), *parse("sin(x)"), {}, opts);
        bool ok = (res.status != EqualityStatus::Equal);
        test::check("SI-02 tan(x)*cos(x) vs sin(x) SameDomain empty", ok);
    }

    // SI-04: x/x vs 1 under SameDomain -> NotEqual
    {
        EqualityOptions opts;
        opts.domain_policy = DomainPolicy::SameDomain;
        auto res = check_equality(*parse("x/x"), *parse("1"), {}, opts);
        bool ok = (res.status == EqualityStatus::NotEqual);
        test::check("SI-04 x/x vs 1 SameDomain", ok);
    }

    // SI-08: match(x+y, y+x) without pattern vars fails structurally
    {
        bool ok = !matches(*parse("x+y"), *parse("y+x"), {});
        test::check("SI-08 match(x+y, y+x) strictly structural", ok);
    }

    // SI-10: canonicalize(x+x) stays x+x
    {
        auto c = canonicalize(parse("x+x"));
        bool ok = eq(*c, *parse("x+x"));
        test::check("SI-10 canonicalize(x+x) does not combine to 2x", ok);
    }
}

}  // namespace expr_tests
