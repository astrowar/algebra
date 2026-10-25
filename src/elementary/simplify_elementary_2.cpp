// ── Elementary simplification engine (Plano_Simplificacao_Elementar.md) ──────
#include <algebra/elementary/simplify_elementary.hpp>
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/canonicalize/canonicalize_detail.hpp>
#include <algebra/domain/domain_analyze.hpp>
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/elementary/elementary_factors.hpp>
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/elementary/simplify_elementary_detail.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>


namespace algebra::detail::elementary::simplify {
using E = Expr;
auto audited_local_reduce(UExpr n,
                          std::vector<DomainGuard>& out_restrictions,
                          const EqualityContext& ctx,
                          const SimplifyOptions& opts) -> UExpr {
    if (!n) return nullptr;

    if (n->lhs) n->lhs = audited_local_reduce(std::move(n->lhs), out_restrictions, ctx, opts);
    if (n->rhs) n->rhs = audited_local_reduce(std::move(n->rhs), out_restrictions, ctx, opts);
    for (auto& a : n->args()) {
        if (a) a = audited_local_reduce(std::move(a), out_restrictions, ctx, opts);
    }

    // Neg
    if (n->op == E::Op::Neg && n->lhs) {
        if (n->lhs->op == E::Op::Neg && n->lhs->lhs) {
            return std::move(n->lhs->lhs); // -(-x) -> x
        }
        if (n->lhs->op == E::Op::Number) {
            return E::number(-n->lhs->num());
        }
    }

    // Constant folding between numbers
    if (n->lhs && n->rhs && n->lhs->op == E::Op::Number && n->rhs->op == E::Op::Number) {
        const auto& l = n->lhs->num();
        const auto& r = n->rhs->num();
        if (n->op == E::Op::Add) return E::number(l + r);
        if (n->op == E::Op::Sub) return E::number(l - r);
        if (n->op == E::Op::Mul) return E::number(l * r);
        if (n->op == E::Op::Div && r != NumValue{std::int64_t{0}}) return E::number(l / r);
        if (n->op == E::Op::Pow && r.kind == NumValue::Kind::Int) {
            auto exp_val = r.as_int();
            if (exp_val && *exp_val >= 0 && *exp_val <= 10) {
                NumValue acc{std::int64_t{1}};
                for (std::int64_t i = 0; i < *exp_val; ++i) acc = acc * l;
                return E::number(acc);
            }
        }
    }

    // Add identities
    if (n->op == E::Op::Add && n->lhs && n->rhs) {
        if (n->lhs->op == E::Op::Number && n->lhs->num() == NumValue{std::int64_t{0}})
            return std::move(n->rhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{0}})
            return std::move(n->lhs);
    }

    // Sub identities (keeping Sub as operator!)
    if (n->op == E::Op::Sub && n->lhs && n->rhs) {
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{0}})
            return std::move(n->lhs);

        // a - a -> 0
        if (args_match(*n->lhs, *n->rhs)) {
            auto d = detail::domain::analyze_domain(*n->lhs, ctx.functions);
            bool all_proved = true;
            for (const auto& g : d.guards) {
                if (g.kind == GuardKind::Positive) {
                    if (!detail::elementary::is_provably_positive(*g.arg, ctx)) all_proved = false;
                } else if (g.kind == GuardKind::NonNegative) {
                    if (!detail::elementary::is_provably_nonnegative(*g.arg, ctx)) all_proved = false;
                } else if (g.kind == GuardKind::NonZero) {
                    if (!detail::elementary::is_provably_nonzero(*g.arg, ctx)) all_proved = false;
                }
            }
            if (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain || all_proved) {
                for (const auto& g : d.guards) out_restrictions.push_back(g);
                return E::number(NumValue{std::int64_t{0}});
            }
        }
    }

    // Mul identities
    if (n->op == E::Op::Mul && n->lhs && n->rhs) {
        if (n->lhs->op == E::Op::Number && n->lhs->num() == NumValue{std::int64_t{1}})
            return std::move(n->rhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{1}})
            return std::move(n->lhs);

        // 0 * a -> 0 (with domain checks!)
        const Expr* zero_side = nullptr;
        const Expr* other_side = nullptr;
        if (n->lhs->op == E::Op::Number && n->lhs->num() == NumValue{std::int64_t{0}}) {
            zero_side = n->lhs.get(); other_side = n->rhs.get();
        } else if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{0}}) {
            zero_side = n->rhs.get(); other_side = n->lhs.get();
        }
        if (zero_side && other_side) {
            auto d = detail::domain::analyze_domain(*other_side, ctx.functions);
            if (d.guards.empty()) {
                return E::number(NumValue{std::int64_t{0}});
            }
            bool all_proved = true;
            for (const auto& g : d.guards) {
                if (g.kind == GuardKind::NonZero) {
                    if (!detail::elementary::is_provably_nonzero(*g.arg, ctx)) all_proved = false;
                } else if (g.kind == GuardKind::Positive) {
                    if (!detail::elementary::is_provably_positive(*g.arg, ctx)) all_proved = false;
                }
            }
            if (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain || all_proved) {
                for (const auto& g : d.guards) out_restrictions.push_back(g);
                return E::number(NumValue{std::int64_t{0}});
            }
        }
    }

    // Div identities
    if (n->op == E::Op::Div && n->lhs && n->rhs) {
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{1}})
            return std::move(n->lhs);

        // x / x -> 1
        if (args_match(*n->lhs, *n->rhs)) {
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      detail::elementary::is_provably_nonzero(*n->rhs, ctx);
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, n->rhs->clone()});
                return E::number(NumValue{std::int64_t{1}});
            }
        }
    }

    // Pow identities
    if (n->op == E::Op::Pow && n->lhs && n->rhs) {
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{1}})
            return std::move(n->lhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{0}}) {
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      detail::elementary::is_provably_nonzero(*n->lhs, ctx);
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, n->lhs->clone()});
                return E::number(NumValue{std::int64_t{1}});
            }
        }
    }

    return n;
}

// Check 2 * tan(u) / (1 + tan(u)^2) or 2 * tan(u) / (tan(u)^2 + 1)
}  // namespace algebra::detail::elementary::simplify
