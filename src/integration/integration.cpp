// ── Symbolic integration: driver + first-stage rule table ────────────────────
// One-variable indefinite integration over exact real expressions.
//
// Scope (Plano_Integracao_Simbolica.md, stages 1–3): preflight, the polynomial
// MVP and the elementary affine table, plus honest out-of-fragment failures.
// A search failure is an Unevaluated result with an explicit reason — never a
// claim that no elementary primitive exists. Real leaves are refused (no
// implicit rationalization). The rational backend, inner-derivative
// substitution and integration by parts are later stages.
//
#include <algebra/integration/integration.hpp>

#include <algebra/equality/equality_check.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace algebra {

namespace {

using E = Expr;

// ── Tree preflight ────────────────────────────────────────────────────────────

auto tree_size(const E& e) -> long long {
    long long n = 1;
    if (e.lhs) n += tree_size(*e.lhs);
    if (e.rhs) n += tree_size(*e.rhs);
    for (const auto& a : e.args) n += tree_size(*a);
    return n;
}

auto tree_depth(const E& e) -> int {
    int d = 1;
    if (e.lhs) d = std::max(d, 1 + tree_depth(*e.lhs));
    if (e.rhs) d = std::max(d, 1 + tree_depth(*e.rhs));
    for (const auto& a : e.args) d = std::max(d, 1 + tree_depth(*a));
    return d;
}

// A Real leaf anywhere means the input is not exact; the first stage refuses
// it rather than silently rationalizing (IN-33).
auto has_real_leaf(const E& e) -> bool {
    if (e.op == E::Op::Number) return e.num.is_real();
    if (e.lhs && has_real_leaf(*e.lhs)) return true;
    if (e.rhs && has_real_leaf(*e.rhs)) return true;
    for (const auto& a : e.args)
        if (has_real_leaf(*a)) return true;
    return false;
}

// The integration variable among the free variables? Math constants (pi, e)
// are free_variables entries but are not integration variables.
auto has_free_var(const E& e, std::string_view var) -> bool {
    for (const auto& n : e.free_variables())
        if (n == var && !is_math_constant(n)) return true;
    return false;
}

// ── Exact-number / rational helpers ──────────────────────────────────────────

auto is_int_number(const E& e) -> std::optional<std::int64_t> {
    if (e.op == E::Op::Number) return e.num.as_int();
    if (e.op == E::Op::Neg && e.lhs && e.lhs->op == E::Op::Number)
        if (auto k = e.lhs->num.as_int()) return -*k;
    return std::nullopt;
}

auto is_rational_number(const E& e) -> std::optional<Rational> {
    if (e.op != E::Op::Number) return std::nullopt;
    return std::optional<Rational>{e.num.to_rational()};
}

auto number_zero() -> UExpr { return E::number_int(0); }
auto number_int(std::int64_t v) -> UExpr { return E::number_int(v); }
auto number_rat(const Rational& r) -> UExpr {
    return E::number(NumValue{r});
}
auto var_node(std::string_view v) -> UExpr { return E::variable(v); }
auto add2(UExpr l, UExpr r) -> UExpr { return E::add(std::move(l), std::move(r)); }
auto sub2(UExpr l, UExpr r) -> UExpr { return E::sub(std::move(l), std::move(r)); }
auto mul2(UExpr l, UExpr r) -> UExpr { return E::mul(std::move(l), std::move(r)); }
auto div2(UExpr l, UExpr r) -> UExpr { return E::div(std::move(l), std::move(r)); }
auto pow2(UExpr b, UExpr e) -> UExpr { return E::pow(std::move(b), std::move(e)); }
auto apply1(std::string_view name, UExpr a) -> UExpr {
    std::vector<UExpr> args;
    args.push_back(std::move(a));
    return E::apply(name, std::move(args));
}

// Does `e` denote exactly a*var + b for exact rationals a,b, with only
// linear var-dependence? Fails on any other shape (other variables, powers,
// functions) — those are not known rational constants.
auto as_affine(const E& e, std::string_view var, Rational& a, Rational& b)
    -> bool {
    switch (e.op) {
        case E::Op::Number:
            a = 0; b = e.num.to_rational(); return true;
        case E::Op::Variable:
            if (e.name == var) { a = 1; b = 0; return true; }
            return false;   // a different symbol is a parameter, not a constant
        case E::Op::Neg: {
            Rational aa, bb;
            if (!as_affine(*e.lhs, var, aa, bb)) return false;
            a = -aa; b = -bb; return true;
        }
        case E::Op::Mul: {
            // Exactly one factor is a known constant; the other is affine.
            if (e.lhs && is_rational_number(*e.lhs)) {
                Rational aa, bb;
                if (!as_affine(*e.rhs, var, aa, bb)) return false;
                Rational c = e.lhs->num.to_rational();
                a = c * aa; b = c * bb; return true;
            }
            if (e.rhs && is_rational_number(*e.rhs)) {
                Rational aa, bb;
                if (!as_affine(*e.lhs, var, aa, bb)) return false;
                Rational c = e.rhs->num.to_rational();
                a = c * aa; b = c * bb; return true;
            }
            return false;
        }
        case E::Op::Add: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la + ra; b = lb + rb; return true;
        }
        case E::Op::Sub: {
            Rational la, lb, ra, rb;
            if (!as_affine(*e.lhs, var, la, lb)) return false;
            if (!as_affine(*e.rhs, var, ra, rb)) return false;
            a = la - ra; b = lb - rb; return true;
        }
        default:
            return false;
    }
}

// The integrand is a single (non-additive) term we attempt to integrate.
struct TermOutcome {
    UExpr                       primitive;   // empty when unresolved
    IntegrationCompletion        completion = IntegrationCompletion::Unevaluated;
    IntegrationStopReason        stop_reason = IntegrationStopReason::Finished;
    IntegrationCoverage         coverage    = IntegrationCoverage::Unresolved;
    std::vector<std::string>    conditions;
    std::string                 diagnostic;
    bool                        fired       = false;
};

// Recognize c * var^n (c an exact rational, n an integer). c is 1 for a bare
// var^n; a leading rational coefficient (3*x^2) is captured too.
auto as_cvar_pow(const E& e, std::string_view var, Rational& c,
                std::int64_t& n) -> bool {
    if (e.op == E::Op::Pow && e.lhs && e.rhs && e.lhs->is_var(var)) {
        if (auto k = is_int_number(*e.rhs)) { c = 1; n = *k; return true; }
        return false;
    }
    if (e.op == E::Op::Mul && e.lhs && e.rhs) {
        auto one_side = [&](const E& num, const E& pw) -> bool {
            if (!is_rational_number(num)) return false;
            if (pw.op != E::Op::Pow || !pw.lhs || !pw.rhs) return false;
            if (!pw.lhs->is_var(var)) return false;
            auto k = is_int_number(*pw.rhs);
            if (!k) return false;
            c = num.num.to_rational(); n = *k; return true;
        };
        if (one_side(*e.lhs, *e.rhs)) return true;
        if (one_side(*e.rhs, *e.lhs)) return true;
    }
    return false;
}

// Recognize `1 + var^2` (either order of the sum).
auto is_one_plus_var_sq(const E& e, std::string_view var) -> bool {
    if (e.op != E::Op::Add || !e.lhs || !e.rhs) return false;
    auto side_is_one   = [&](const E& s) { return is_int_number(s) == 1; };
    auto side_is_vsq   = [&](const E& s) {
        return s.op == E::Op::Pow && s.lhs && s.rhs && s.lhs->is_var(var)
            && is_int_number(*s.rhs) && (*is_int_number(*s.rhs) == 2);
    };
    return (side_is_one(*e.lhs) && side_is_vsq(*e.rhs))
        || (side_is_vsq(*e.lhs) && side_is_one(*e.rhs));
}

// ── The elementary affine / table integrator for one term ────────────────────
auto integrate_term(const E& e, std::string_view var) -> TermOutcome {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    TermOutcome o;

    // Zero.
    if (e.is_zero()) {
        o.primitive = number_zero();
        o.completion = C::Complete; o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.fired = true;
        return o;
    }
    // A constant in `var` (a pure literal, or an expression in other
    // parameters): the integral is c * var. A genuine parameter may carry a
    // pole in that parameter (1/y needs y != 0); a pure literal has none.
    if (!has_free_var(e, var)) {
        o.primitive = mul2(e.clone(), var_node(var));
        o.completion = C::Complete; o.fired = true;
        bool has_param = false;
        std::function<void(const E&)> scan = [&](const E& n) {
            if (n.op == E::Op::Variable && !is_math_constant(n.name)) { has_param = true; return; }
            if (n.lhs) scan(*n.lhs);
            if (n.rhs) scan(*n.rhs);
            for (const auto& a : n.args) scan(*a);
        };
        scan(e);
        if (has_param) {
            o.coverage = IntegrationCoverage::ConditionalRegion;
            o.conditions = {"(parameters of the integrand kept constant)"};
        } else {
            o.coverage = IntegrationCoverage::OriginalDomainCovered;
        }
        return o;
    }

    Rational a = 0, b = 0;

    // c * var^n with integer n (c a rational; c = 1 for a bare power).
    {
        Rational c = 1; std::int64_t n = 0;
        if (as_cvar_pow(e, var, c, n)) {
            if (n == -1) {   // c / var
                UExpr core = apply1("log", apply1("abs", var_node(var)));
                o.primitive = (c == Rational{1}) ? std::move(core)
                                                 : mul2(number_rat(c), std::move(core));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
            } else if (n >= 0) {   // c * var^(n+1) / (n+1)
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1}) top = mul2(number_rat(c), std::move(top));
                o.primitive = div2(std::move(top), number_int(n + 1));
                o.coverage = IntegrationCoverage::OriginalDomainCovered;
            } else {   // n <= -2: c * var^(n+1) / (n+1), var != 0
                UExpr top = pow2(var_node(var), number_int(n + 1));
                if (c != Rational{1}) top = mul2(number_rat(c), std::move(top));
                o.primitive = div2(std::move(top), number_int(n + 1));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
            }
            o.completion = C::Complete; o.fired = true;
            return o;
        }
    }

    // 1/(1 + var^2) -> atan(var).
    if (e.op == E::Op::Div && e.lhs && e.lhs->is_one()
        && is_one_plus_var_sq(*e.rhs, var)) {
        o.primitive = apply1("atan", var_node(var));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    // log(var) -> var*log(var) - var.
    if (e.op == E::Op::Apply && e.name == "log" && e.args.size() == 1
        && e.args[0]->is_var(var)) {
        o.primitive = sub2(mul2(e.args[0]->clone(), apply1("log", e.args[0]->clone())),
                           e.args[0]->clone());
        o.conditions = {std::string(var) + " > 0"};
        o.coverage = IntegrationCoverage::ConditionalRegion;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    // exp(var^2) and other non-affine arguments: outside the fragment.
    if (e.op == E::Op::Apply && e.args.size() == 1
        && e.args[0]->op == E::Op::Pow && e.args[0]->lhs
        && e.args[0]->lhs->is_var(var)) {
        o.completion = C::Unevaluated;
        o.stop_reason = S::UnsupportedExpression;
        o.diagnostic = "non-affine argument of " + e.name;
        return o;
    }

    // Power / reciprocal / exp·sin·cos applied to an affine a*var+b.
    // The WRAPPED ARGUMENT is tested for affinity, so shapes like 1/(a*var+b)
    // and exp(a*var+b) are caught even though the whole term is not affine.
    {
        Rational aa = 0, ab = 0;
        const E* base = nullptr;
        if (e.op == E::Op::Pow && e.lhs) base = e.lhs.get();
        else if (e.op == E::Op::Div && e.lhs && e.lhs->is_one() && e.rhs) base = e.rhs.get();
        else if (e.op == E::Op::Apply && e.args.size() == 1) base = e.args[0].get();
        if (base && as_affine(*base, var, aa, ab) && aa != Rational{0}) {
            a = aa;
            if (e.op == E::Op::Pow && e.rhs) {
                if (auto n = is_int_number(*e.rhs)) {
                    if (*n != -1) {
                        o.primitive = div2(pow2(UExpr(base->clone()),
                                                 number_int(*n + 1)),
                                           number_rat(a * Rational(*n + 1)));
                        o.conditions = {std::string(var) + " != 0"};
                        o.coverage = IntegrationCoverage::ConditionalRegion;
                        o.completion = C::Complete; o.fired = true;
                        return o;
                    }
                }
            } else if (e.op == E::Op::Div) {
                o.primitive = div2(apply1("log", apply1("abs", UExpr(base->clone()))),
                                   number_rat(a));
                o.conditions = {std::string(var) + " != 0"};
                o.coverage = IntegrationCoverage::ConditionalRegion;
                o.completion = C::Complete; o.fired = true;
                return o;
            } else if (e.op == E::Op::Apply) {
                if (e.name == "exp") {
                    o.primitive = div2(apply1("exp", UExpr(base->clone())), number_rat(a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
                if (e.name == "sin") {
                    o.primitive = div2(apply1("cos", UExpr(base->clone())), number_rat(-a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
                if (e.name == "cos") {
                    o.primitive = div2(apply1("sin", UExpr(base->clone())), number_rat(a));
                    o.coverage = IntegrationCoverage::OriginalDomainCovered;
                    o.completion = C::Complete; o.fired = true; return o;
                }
            }
        }
    }

    // A plain affine a*var+b (nothing wrapped): a*var^2/2 + b*var.
    if (as_affine(e, var, a, b) && a != Rational{0}) {
        o.primitive = add2(div2(mul2(number_rat(a),
                                     pow2(var_node(var), number_int(2))),
                                number_int(2)),
                           mul2(number_rat(b), var_node(var)));
        o.coverage = IntegrationCoverage::OriginalDomainCovered;
        o.completion = C::Complete; o.fired = true;
        return o;
    }

    // A single unknown function of var (or any other shape) is outside the
    // first-stage fragment: an honest Unevaluated, never NonElementary.
    o.completion = C::Unevaluated;
    o.stop_reason = S::UnsupportedExpression;
    o.diagnostic = "integrand outside the first-stage fragment";
    return o;
}

// ── Validation ───────────────────────────────────────────────────────────────
// Certify a candidate primitive F against the integrand f by proving dF/dx ==
// f through the equality engine. A positive Equal promotes the result to
// DerivativeChecked; an inconclusive check leaves the (hand-audited)
// RuleChecked standing — Unknown never refutes the rule.
auto validate(const E& primitive, const E& integrand, std::string_view var,
               IntegrationValidation start) -> IntegrationValidation {
    auto df = derivative(UExpr(primitive.clone()), var);
    auto eq = equals(*df, integrand);
    if (eq.status == EqualityStatus::Equal) return IntegrationValidation::DerivativeChecked;
    return start;
}

} // namespace

// ── Top-level driver ─────────────────────────────────────────────────────────

auto integrate(const Expr& integrand, std::string_view variable,
               const IntegrationContext& context,
               const IntegrationOptions& options) -> IntegrationResult {
    using C = IntegrationCompletion;
    using S = IntegrationStopReason;
    IntegrationResult res;

    // 1. Preflight — before any clone/recursion.
    if (context.contradictory) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::InvalidContext;
        res.coverage = IntegrationCoverage::Unresolved;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "contradictory context; refusing a vacuous Complete";
        return res;
    }
    if (tree_size(integrand) > options.max_nodes || tree_depth(integrand) > 200) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::ResourceLimit;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "tree beyond the preflight bound; query preserved";
        return res;
    }
    if (has_real_leaf(integrand)) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::UnsupportedSemantics;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "Real leaf present; the first stage keeps exact inputs only";
        return res;
    }
    res.usage.nodes_generated = tree_size(integrand);

    // 2. Additive decomposition: integrate each signed term.
    auto signed_terms = [](const E& e) -> std::vector<std::pair<bool, UExpr>> {
        std::vector<std::pair<bool, UExpr>> out;   // (positive, term)
        std::function<void(const E&, bool)> rec = [&](const E& n, bool pos) {
            if (n.op == E::Op::Add && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, pos); return;
            }
            if (n.op == E::Op::Sub && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, !pos); return;
            }
            if (n.op == E::Op::Neg && n.lhs) { rec(*n.lhs, !pos); return; }
            std::pair<bool, UExpr> p;
            p.first  = pos;
            p.second = n.clone();
            out.push_back(std::move(p));
        };
        rec(e, true);
        return out;
    };

    std::vector<UExpr> primitives;
    std::vector<ResidualTerm> residuals;
    std::vector<std::string> conditions;
    bool any_complete = false;
    bool any_unresolved = false;
    IntegrationStopReason worst = S::Finished;
    std::string diagnostic;

    auto fold_stop = [&](S s) {
        if (s == S::UnsupportedExpression || s == S::UnsupportedSemantics)
            worst = s;
    };

    for (auto& [pos, term] : signed_terms(integrand)) {
        auto t = integrate_term(*term, variable);
        if (t.fired && t.completion == C::Complete) {
            any_complete = true;
            UExpr p = std::move(t.primitive);
            if (!pos) p = E::neg(std::move(p));
            primitives.push_back(std::move(p));
            for (auto& c : t.conditions) conditions.push_back(std::move(c));
        } else {
            any_unresolved = true;
            fold_stop(t.stop_reason);
            if (diagnostic.empty()) diagnostic = t.diagnostic;
            ResidualTerm rt;
            rt.expression = std::move(term);
            rt.variable = std::string(variable);
            rt.conditions = std::move(t.conditions);
            residuals.push_back(std::move(rt));
        }
    }

    // Combine the complete primitives.
    if (!primitives.empty()) {
        UExpr sum = std::move(primitives.front());
        for (size_t i = 1; i < primitives.size(); ++i)
            sum = E::add(std::move(sum), std::move(primitives[i]));
        res.primitive = simplify(std::move(sum));
    }

    if (any_complete && !any_unresolved) {
        res.completion = C::Complete;
        res.coverage = conditions.empty() ? IntegrationCoverage::OriginalDomainCovered
                                          : IntegrationCoverage::ConditionalRegion;
        res.validity_conditions = std::move(conditions);
        res.validation = validate(*res.primitive, integrand, variable,
                                  IntegrationValidation::RuleChecked);
        res.stop_reason = S::Finished;
    } else if (any_complete && any_unresolved) {
        res.completion = C::Partial;
        res.coverage = IntegrationCoverage::ConditionalRegion;
        for (auto& r : residuals) res.residual_terms.push_back(std::move(r));
        res.validation = res.primitive
            ? validate(*res.primitive, integrand, variable,
                        IntegrationValidation::RuleChecked)
            : IntegrationValidation::Unverified;
        res.stop_reason = worst == S::Finished ? S::Finished : worst;
        for (auto& c : conditions) res.validity_conditions.push_back(std::move(c));
    } else {
        // No primitive produced: preserve the whole integrand as the residual.
        res.completion = C::Unevaluated;
        res.stop_reason = worst == S::Finished ? S::Finished : worst;
        ResidualTerm rt; rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = diagnostic.empty() ? "integrand outside the first-stage fragment"
                                           : std::move(diagnostic);
    }
    return res;
}

} // namespace algebra
