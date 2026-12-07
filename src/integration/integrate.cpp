// ── Symbolic integration: driver + table rules + public API ─────────────────
// integrate_term, validate, and the top-level integrate() driver.
// Part of the integration_*.cpp split (see integration_detail.hpp).
#include <algebra/integration/integration.hpp>
#include <algebra/integration/integration_detail.hpp>

#include <algebra/equality/equality_check.hpp>
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

auto validate(const E& primitive, const E& integrand,
              std::string_view var, IntegrationValidation start)
    -> IntegrationValidation {
    auto df = algebra::derivative(UExpr(primitive.clone()), var);
    if (!df) return start;   // derivative refused (unknown kernel): never refute
    auto sd = algebra::simplify(std::move(df));
    auto si = algebra::simplify(UExpr(integrand.clone()));
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    auto eq = algebra::equals(*sd, *si, opts);
    if (eq.status == EqualityStatus::Equal)
        return IntegrationValidation::DerivativeChecked;
    if (eq.status == EqualityStatus::NotEqual)
        return start;
    return start;
}

} // namespace integration
} // namespace detail

using C = IntegrationCompletion;
using S = IntegrationStopReason;
namespace di = detail::integration;

auto integrate(const Expr& integrand, std::string_view variable,
               const IntegrationContext& context,
               const IntegrationOptions& options)
    -> IntegrationResult {
    IntegrationResult res;

    if (context.contradictory) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::InvalidContext;
        res.coverage = IntegrationCoverage::Unresolved;
        ResidualTerm rt;
        rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic =
            "contradictory context; refusing a vacuous Complete";
        return res;
    }
    if (di::tree_size(integrand) > options.max_nodes
        || di::tree_depth(integrand) > 200) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::ResourceLimit;
        ResidualTerm rt;
        rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic =
            "tree beyond the preflight bound; query preserved";
        return res;
    }
    if (di::has_real_leaf(integrand)) {
        res.completion = C::Unevaluated;
        res.stop_reason = S::UnsupportedSemantics;
        ResidualTerm rt;
        rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = "Real leaf present; exact inputs only";
        return res;
    }
    res.usage.nodes_generated = di::tree_size(integrand);

    auto signed_terms = [](const Expr& e)
        -> std::vector<std::pair<bool, UExpr>> {
        std::vector<std::pair<bool, UExpr>> out;
        std::function<void(const Expr&, bool)> rec =
            [&](const Expr& n, bool pos) {
            if (n.op == Expr::Op::Add && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, pos); return;
            }
            if (n.op == Expr::Op::Sub && n.lhs && n.rhs) {
                rec(*n.lhs, pos); rec(*n.rhs, !pos); return;
            }
            if (n.op == Expr::Op::Neg && n.lhs) {
                rec(*n.lhs, !pos); return;
            }
            out.push_back({pos, n.clone()});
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
        if (s == S::UnsupportedExpression
            || s == S::UnsupportedSemantics)
            worst = s;
    };

    for (auto& [pos, term] : signed_terms(integrand)) {
        auto t = di::integrate_term(*term, variable);
        if (t.fired && t.completion == C::Complete) {
            any_complete = true;
            UExpr p = std::move(t.primitive);
            if (!pos) p = Expr::neg(std::move(p));
            primitives.push_back(std::move(p));
            for (auto& c : t.conditions)
                conditions.push_back(std::move(c));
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

    if (!primitives.empty()) {
        UExpr sum = std::move(primitives.front());
        for (size_t i = 1; i < primitives.size(); ++i)
            sum = Expr::add(std::move(sum),
                            std::move(primitives[i]));
        res.primitive = algebra::simplify(std::move(sum));
    }

    if (any_complete && !any_unresolved) {
        res.completion = C::Complete;
        res.coverage = conditions.empty()
            ? IntegrationCoverage::OriginalDomainCovered
            : IntegrationCoverage::ConditionalRegion;
        res.validity_conditions = std::move(conditions);
        res.validation = di::validate(
            *res.primitive, integrand, variable,
            IntegrationValidation::RuleChecked);
        res.stop_reason = S::Finished;
    } else if (any_complete && any_unresolved) {
        res.completion = C::Partial;
        res.coverage = IntegrationCoverage::ConditionalRegion;
        for (auto& r : residuals)
            res.residual_terms.push_back(std::move(r));
        res.validation = res.primitive
            ? di::validate(*res.primitive, integrand, variable,
                           IntegrationValidation::RuleChecked)
            : IntegrationValidation::Unverified;
        res.stop_reason =
            worst == S::Finished ? S::Finished : worst;
        for (auto& c : conditions)
            res.validity_conditions.push_back(std::move(c));
    } else {
        res.completion = C::Unevaluated;
        res.stop_reason =
            worst == S::Finished ? S::Finished : worst;
        ResidualTerm rt;
        rt.expression = UExpr(integrand.clone());
        rt.variable = std::string(variable);
        res.residual_terms.push_back(std::move(rt));
        res.diagnostic = diagnostic.empty()
            ? "integrand outside the supported fragment"
            : std::move(diagnostic);
    }
    return res;
}

} // namespace algebra
