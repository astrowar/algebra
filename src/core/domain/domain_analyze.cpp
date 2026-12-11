// ── Definitions for <algebra/domain_analyze.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <domain.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/domain/domain.hpp>
#include "core/domain/domain_analyze.hpp"

#include <map>
#include <memory>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::domain {
namespace fl = algebra::funclib;


auto analyze_domain(const Expr& e,
                    const FunctionRegistry& registry) -> DomainInfo {
    using E = Expr;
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
            merge_domain(info, analyze_domain(*e.rhs, registry));
            simplify_guards(info);
            return info;
        }
        case E::Op::Div: {
            auto info = analyze_domain(*e.lhs, registry);
            merge_domain(info, analyze_domain(*e.rhs, registry));
            info.guards.emplace_back(GuardKind::NonZero, e.rhs->clone());
            simplify_guards(info);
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
            simplify_guards(info);
            return info;
        }
        case E::Op::Apply: {
            DomainInfo info;
            for (const auto& a : e.args())
                merge_domain(info, analyze_domain(*a, registry));
            auto it = registry.find(std::string(e.name()));
            if (it == registry.end()) {
                info.unresolved = true;
                info.unresolved_reason =
                    "function '" + std::string(e.name()) + "' has no registered domain semantics";
            } else if (it->second.uncharacterizable) {
                info.unresolved = true;
                info.unresolved_reason =
                    "domain of '" + std::string(e.name()) + "' requires interval predicates "
                    "(not yet expressible)";
            } else {
                switch (it->second.arg_requirement) {
                    case ArgDomain::Any: break;
                    case ArgDomain::Positive:
                        for (const auto& a : e.args())
                            info.guards.emplace_back(GuardKind::Positive, a->clone());
                        break;
                    case ArgDomain::NonNegative:
                        for (const auto& a : e.args())
                            info.guards.emplace_back(GuardKind::NonNegative, a->clone());
                        break;
                    case ArgDomain::CosNonZero: {
                        for (const auto& a : e.args()) {
                            std::vector<UExpr> args;
                            args.push_back(a->clone());
                            info.guards.emplace_back(
                                GuardKind::NonZero,
                                Expr::apply(fl::name_of(fl::Kind::Cos), std::move(args)));
                        }
                        break;
                    }
                }
            }
            simplify_guards(info);
            return info;
        }
    }
    return {};
}
}  // namespace algebra::detail::domain
