#pragma once
// ── Domain — analysis entry point ─────────────────────────────────────────────
// analyze_domain: walks a tree and collects its original-domain guards
// (see the header comment in <algebra/domain.hpp>). Split out of domain.hpp;
// requires the core types from <algebra/domain.hpp>.
#include <algebra/domain_detail.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace algebra {
// ── Domain analysis ───────────────────────────────────────────────────────────

[[nodiscard]] inline auto analyze_domain(const Expr<Rational>& e,
                                         const FunctionRegistry& registry) -> DomainInfo {
    using E = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:
        case E::Op::Variable:
            return {};
        case E::Op::Neg:
            return analyze_domain(*e.lhs, registry);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul: {
            auto info = analyze_domain(*e.lhs, registry);
            detail::merge_domain(info, analyze_domain(*e.rhs, registry));
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Div: {
            auto info = analyze_domain(*e.lhs, registry);
            detail::merge_domain(info, analyze_domain(*e.rhs, registry));
            info.guards.emplace_back(GuardKind::NonZero, e.rhs->clone());
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Pow: {
            auto info = analyze_domain(*e.lhs, registry);
            if (auto ex = try_eval(*e.rhs, {})) {
                if (ex->denominator() == 1) {
                    if (static_cast<std::int64_t>(*ex) < 0)
                        info.guards.emplace_back(GuardKind::NonZero, e.lhs->clone());
                    // exponent ≥ 0: total (evaluation convention 0^0 = 1)
                } else {
                    info.guards.emplace_back(GuardKind::NonNegative, e.lhs->clone());
                }
            } else {
                info.unresolved = true;
                info.unresolved_reason = "symbolic or non-numeric exponent";
            }
            detail::simplify_guards(info);
            return info;
        }
        case E::Op::Apply: {
            DomainInfo info;
            for (const auto& a : e.args)
                detail::merge_domain(info, analyze_domain(*a, registry));
            auto it = registry.find(e.name);
            if (it == registry.end()) {
                info.unresolved = true;
                info.unresolved_reason =
                    "function '" + e.name + "' has no registered domain semantics";
            } else if (it->second.uncharacterizable) {
                info.unresolved = true;
                info.unresolved_reason =
                    "domain of '" + e.name + "' requires interval predicates "
                    "(not yet expressible)";
            } else {
                switch (it->second.arg_requirement) {
                    case ArgDomain::Any: break;
                    case ArgDomain::Positive:
                        for (const auto& a : e.args)
                            info.guards.emplace_back(GuardKind::Positive, a->clone());
                        break;
                    case ArgDomain::NonNegative:
                        for (const auto& a : e.args)
                            info.guards.emplace_back(GuardKind::NonNegative, a->clone());
                        break;
                    case ArgDomain::CosNonZero: {
                        for (const auto& a : e.args) {
                            std::vector<std::unique_ptr<Expr<Rational>>> args;
                            args.push_back(a->clone());
                            info.guards.emplace_back(
                                GuardKind::NonZero,
                                Expr<Rational>::apply("cos", std::move(args)));
                        }
                        break;
                    }
                }
            }
            detail::simplify_guards(info);
            return info;
        }
    }
    return {};
}

template <Numeric N>
[[nodiscard]] auto analyze_domain(const Expr<N>& e,
                                  const FunctionRegistry& registry) -> DomainInfo {
    return analyze_domain(*coerce_to_rational(e), registry);
}
} // namespace algebra
