// ── Elementary simplification engine (Plano_Simplificacao_Elementar.md) ──────
#include <algebra/elementary/simplify_elementary.hpp>
#include "core/expr/expr_shape.hpp"
#include <algebra/canonicalize/canonicalize.hpp>
#include "core/canonicalize/canonicalize_detail.hpp"
#include "core/domain/domain_analyze.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include "core/elementary/elementary_factors.hpp"
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/matching/matching.hpp>
#include "core/elementary/simplify_elementary_detail.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>
#include <algebra/funclib/funclib.hpp>


namespace algebra::detail::elementary::simplify {
namespace fl = algebra::funclib;

using E = Expr;
auto transform_pass(UExpr& n,
                    std::vector<DomainGuard>& out_restrictions,
                    const EqualityContext& ctx,
                    const SimplifyOptions& opts,
                    std::vector<std::string>* rule_log) -> bool {
    if (!n) return false;
    bool changed = false;

    // Recurse first
    if (n->lhs) {
        if (transform_pass(n->lhs, out_restrictions, ctx, opts, rule_log))
            changed = true;
    }
    if (n->rhs) {
        if (transform_pass(n->rhs, out_restrictions, ctx, opts, rule_log))
            changed = true;
    }
    for (auto& a : n->args()) {
        if (a && transform_pass(a, out_restrictions, ctx, opts, rule_log))
            changed = true;
    }

    // 1. Mul transformations (factors)
    if (n->op == E::Op::Mul) {
        std::vector<UExpr> factors;
        detail::elementary::flatten_mul(std::move(n), factors);
        if (detail::elementary::simplify_factors(factors, out_restrictions, ctx, opts.domain_mode, rule_log)) {
            changed = true;
        }
        n = detail::elementary::rebuild_mul(std::move(factors));

        // 2*sin(u)*cos(u) -> sin(2*u)
        if (n->op == E::Op::Mul) {
            std::vector<UExpr> f;
            detail::elementary::flatten_mul(std::move(n), f);
            const Expr* u = nullptr;
            const Expr* v = nullptr;
            size_t two_idx = f.size(), sin_idx = f.size(), cos_idx = f.size();
            for (size_t i = 0; i < f.size(); ++i) {
                if (!f[i]) continue;
                if (f[i]->op == E::Op::Number && f[i]->num() == NumValue{std::int64_t{2}} && two_idx == f.size()) {
                    two_idx = i;
                } else if (f[i]->op == E::Op::Apply && f[i]->args().size() == 1) {
                    if (fl::kind_of(f[i]->sym_id()) == fl::Kind::Sin && sin_idx == f.size()) {
                        sin_idx = i;
                        u = f[i]->args()[0].get();
                    } else if (fl::kind_of(f[i]->sym_id()) == fl::Kind::Cos && cos_idx == f.size()) {
                        cos_idx = i;
                        v = f[i]->args()[0].get();
                    }
                }
            }
            if (two_idx < f.size() && sin_idx < f.size() && cos_idx < f.size() && u && v && args_match(*u, *v)) {
                auto double_arg = E::mul(E::number(NumValue{std::int64_t{2}}), u->clone());
                auto sin_2u = E::apply(fl::name_of(fl::Kind::Sin), one(algebra::canonicalize(std::move(double_arg))));
                f[two_idx] = std::move(sin_2u);
                f[sin_idx] = nullptr;
                f[cos_idx] = nullptr;
                f.erase(std::remove_if(f.begin(), f.end(), [](const UExpr& p) { return p == nullptr; }), f.end());
                n = detail::elementary::rebuild_mul(std::move(f));
                changed = true;
            } else {
                n = detail::elementary::rebuild_mul(std::move(f));
            }
        }
    }

    // 2. Div transformations
    if (n->op == E::Op::Div && n->lhs && n->rhs) {
        // 2.1 tan(u) / (1 + tan(u)^2) -> sin(2u)
        if (auto u = match_tan_double_angle(*n->lhs, *n->rhs)) {
            auto cos_u = E::apply(fl::name_of(fl::Kind::Cos), one(u->clone()));
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      detail::elementary::is_provably_nonzero(*cos_u, ctx);
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, cos_u->clone()});
                auto double_arg = E::mul(E::number(NumValue{std::int64_t{2}}), u->clone());
                n = E::apply(fl::name_of(fl::Kind::Sin), one(algebra::canonicalize(std::move(double_arg))));
                return true;
            }
        }

        // 2.2 tan(u) / sin(u) -> 1 / cos(u) (SE-12)
        if (const E* tan_u = detail::expr::as_apply(*n->lhs, fl::name_of(fl::Kind::Tan));
            tan_u && detail::expr::as_apply(*n->rhs, fl::name_of(fl::Kind::Sin))
            && args_match(*tan_u, *n->rhs->args()[0])) {
            const auto& arg = *tan_u;
            auto cos_u = E::apply(fl::name_of(fl::Kind::Cos), one(arg.clone()));
            auto sin_u = E::apply(fl::name_of(fl::Kind::Sin), one(arg.clone()));
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      (detail::elementary::is_provably_nonzero(*cos_u, ctx)
                       && detail::elementary::is_provably_nonzero(*sin_u, ctx));
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, cos_u->clone()});
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, sin_u->clone()});
                n = E::div(E::number(NumValue{std::int64_t{1}}), std::move(cos_u));
                return true;
            }
        }

        // 2.3 a / (1 / c) -> a * c (SN-06)
        if (n->rhs->op == E::Op::Div && n->rhs->lhs && n->rhs->rhs
            && n->rhs->lhs->op == E::Op::Number && n->rhs->lhs->num() == NumValue{std::int64_t{1}}) {
            const auto& c = *n->rhs->rhs;
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      detail::elementary::is_provably_nonzero(c, ctx);
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, c.clone()});
                n = E::mul(std::move(n->lhs), std::move(n->rhs->rhs));
                return true;
            }
        }
    }

    // 3. Apply transformations: log, sqrt, abs
    if (n->op == E::Op::Apply && n->args().size() == 1) {
        const auto& arg = *n->args()[0];

        // sqrt(x^2) -> abs(x) (SD-15)
        if (fl::kind_of(n->sym_id()) == fl::Kind::Sqrt && arg.op == E::Op::Pow && arg.rhs
            && arg.rhs->op == E::Op::Number && arg.rhs->num() == NumValue{std::int64_t{2}}) {
            n = E::apply(fl::name_of(fl::Kind::Abs), one(arg.lhs->clone()));
            return true;
        }

        // abs(u) -> u if u >= 0, -> -u if u < 0   (identity dispatch: Kind::Abs)
        if (fl::is_call(*n, fl::Kind::Abs)) {
            if (detail::elementary::is_provably_nonnegative(arg, ctx)) {
                n = arg.clone();
                return true;
            }
            if (auto eq = detail::domain::to_exact(arg)) {
                if (detail::elementary::prove_nonpositive(**eq, ctx)) {
                    n = E::neg(arg.clone());
                    return true;
                }
            }
        }

        // log(a / b) -> log(a) - log(b) if a > 0 && b > 0 (SD-11, SD-12)
        if (fl::kind_of(n->sym_id()) == fl::Kind::Log && arg.op == E::Op::Div && arg.lhs && arg.rhs) {
            if (detail::elementary::is_provably_positive(*arg.lhs, ctx)
                && detail::elementary::is_provably_positive(*arg.rhs, ctx)) {
                n = E::sub(E::apply(fl::name_of(fl::Kind::Log), one(arg.lhs->clone())),
                           E::apply(fl::name_of(fl::Kind::Log), one(arg.rhs->clone())));
                return true;
            }
        }

        // sqrt(a / b) -> sqrt(a) / sqrt(b) if a >= 0 && b > 0 (SD-13, SD-14)
        if (fl::kind_of(n->sym_id()) == fl::Kind::Sqrt && arg.op == E::Op::Div && arg.lhs && arg.rhs) {
            if (detail::elementary::is_provably_nonnegative(*arg.lhs, ctx)
                && detail::elementary::is_provably_positive(*arg.rhs, ctx)) {
                n = E::div(E::apply(fl::name_of(fl::Kind::Sqrt), one(arg.lhs->clone())),
                           E::apply(fl::name_of(fl::Kind::Sqrt), one(arg.rhs->clone())));
                return true;
            }
        }
    }

    return changed;
}

}  // namespace algebra::detail::elementary::simplify
