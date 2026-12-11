// ── Factor view and factor simplifications (Plano_Simplificacao_Elementar.md)
#include "core/elementary/elementary_factors.hpp"
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/matching/matching.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::elementary {
namespace fl = algebra::funclib;


void flatten_mul(UExpr e, std::vector<UExpr>& out) {
    if (!e) return;
    if (e->op == Expr::Op::Mul) {
        flatten_mul(std::move(e->lhs), out);
        flatten_mul(std::move(e->rhs), out);
    } else {
        out.push_back(std::move(e));
    }
}

auto rebuild_mul(std::vector<UExpr> factors) -> UExpr {
    using E = Expr;
    if (factors.empty()) return E::number(NumValue{std::int64_t{1}});

    if (factors.size() > 1) {
        std::vector<UExpr> non_ones;
        for (auto& f : factors) {
            if (f && f->op == E::Op::Number && f->num() == NumValue{std::int64_t{1}})
                continue;
            non_ones.push_back(std::move(f));
        }
        if (!non_ones.empty()) factors = std::move(non_ones);
        else factors.push_back(E::number(NumValue{std::int64_t{1}}));
    }

    auto acc = std::move(factors.front());
    for (size_t i = 1; i < factors.size(); ++i) {
        acc = E::mul(std::move(acc), std::move(factors[i]));
    }
    return acc;
}

static auto one(UExpr a) -> std::vector<UExpr> {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return v;
}

static auto args_match(const Expr& a, const Expr& b) -> bool {
    if (structurally_equal(a, b)) return true;
    auto ca = algebra::canonicalize(a.clone());
    auto cb = algebra::canonicalize(b.clone());
    return structurally_equal(*ca, *cb);
}

auto is_provably_nonzero(const Expr& e, const EqualityContext& ctx) -> bool {
    if (e.op == Expr::Op::Number) {
        return e.num() != NumValue{std::int64_t{0}};
    }
    if (e.op == Expr::Op::Variable) {
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = ctx.symbols.find(e.name(), cs, kMaxConstraintProbe);
        if (n != detail::ConstraintMap::kNotFound) {
            for (std::size_t i = 0; i < n && i < kMaxConstraintProbe; ++i) {
                const auto c = static_cast<Constraint>(cs[i]);
                if (c == Constraint::NonZero || c == Constraint::Positive || c == Constraint::Negative)
                    return true;
            }
        }
    }
    for (const auto& g : ctx.assumptions) {
        if (g.arg && args_match(*g.arg, e)) {
            if (g.kind == GuardKind::NonZero || g.kind == GuardKind::Positive)
                return true;
        }
    }
    if (auto eq = domain::to_exact(e)) {
        unsigned s = sign_of(**eq, ctx);
        if ((s & 2u) == 0 && s != 0) return true;
    }
    return false;
}

auto is_provably_positive(const Expr& e, const EqualityContext& ctx) -> bool {
    if (auto eq = domain::to_exact(e)) {
        if (prove_positive(**eq, ctx)) return true;
    }
    for (const auto& g : ctx.assumptions) {
        if (g.arg && args_match(*g.arg, e)) {
            if (g.kind == GuardKind::Positive) return true;
        }
    }
    return false;
}

auto is_provably_nonnegative(const Expr& e, const EqualityContext& ctx) -> bool {
    if (auto eq = domain::to_exact(e)) {
        if (prove_nonnegative(**eq, ctx)) return true;
    }
    for (const auto& g : ctx.assumptions) {
        if (g.arg && args_match(*g.arg, e)) {
            if (g.kind == GuardKind::NonNegative || g.kind == GuardKind::Positive) return true;
        }
    }
    return false;
}

// Helper to inspect if factor is tan(u) or tan(u)^k (literal positive int)
struct TrigPow {
    const Expr* base = nullptr;
    const Expr* arg = nullptr;
    std::int64_t exp = 1;
};

static auto extract_trig_pow(const Expr& e, std::string_view func) -> std::optional<TrigPow> {
    if (e.op == Expr::Op::Apply && name_eq(e.name(), func) && e.args().size() == 1) {
        return TrigPow{&e, e.args()[0].get(), 1};
    }
    if (e.op == Expr::Op::Pow && e.lhs && e.rhs) {
        if (e.lhs->op == Expr::Op::Apply && name_eq(e.lhs->name(), func) && e.lhs->args().size() == 1) {
            if (e.rhs->op == Expr::Op::Number && e.rhs->num().kind == NumValue::Kind::Int) {
                auto val = e.rhs->num().as_int();
                if (val && *val > 0) {
                    return TrigPow{e.lhs.get(), e.lhs->args()[0].get(), *val};
                }
            }
        }
    }
    return std::nullopt;
}

auto simplify_factors(std::vector<UExpr>& factors,
                      std::vector<DomainGuard>& out_restrictions,
                      const EqualityContext& ctx,
                      SimplifyDomainMode mode,
                      std::vector<std::string>* rule_log) -> bool {
    using E = Expr;
    bool changed = false;

    // Pass 1: tan(u)^n * cos(u)^m → sin(u)^k * ...
    for (size_t i = 0; i < factors.size(); ++i) {
        if (!factors[i]) continue;
        auto tan_info = extract_trig_pow(*factors[i], fl::name_of(fl::Kind::Tan));
        if (!tan_info) continue;

        for (size_t j = 0; j < factors.size(); ++j) {
            if (i == j || !factors[j]) continue;
            auto cos_info = extract_trig_pow(*factors[j], fl::name_of(fl::Kind::Cos));
            if (!cos_info) continue;

            if (!args_match(*tan_info->arg, *cos_info->arg)) continue;

            // In PreserveDomain, we must prove cos(u) != 0
            auto cos_expr = E::apply(fl::name_of(fl::Kind::Cos), one(tan_info->arg->clone()));
            if (mode == SimplifyDomainMode::PreserveDomain) {
                if (!is_provably_nonzero(*cos_expr, ctx)) {
                    continue;  // cannot apply
                }
            }

            // Valid application!
            std::int64_t k = std::min(tan_info->exp, cos_info->exp);
            out_restrictions.push_back(DomainGuard{GuardKind::NonZero, cos_expr->clone()});

            if (rule_log) {
                rule_log->push_back("tan(" + tan_info->arg->print() + ")^" + std::to_string(k)
                                    + " * cos(" + cos_info->arg->print() + ")^" + std::to_string(k)
                                    + " -> sin(" + tan_info->arg->print() + ")^" + std::to_string(k)
                                    + " [cos != 0]");
            }

            auto make_pow = [](std::string_view f, UExpr arg, std::int64_t power) -> UExpr {
                auto app = E::apply(f, one(std::move(arg)));
                if (power == 1) return app;
                return E::pow(std::move(app), E::number(NumValue{power}));
            };

            auto sin_term = make_pow(fl::name_of(fl::Kind::Sin), tan_info->arg->clone(), k);

            // Update factor i (tan)
            if (tan_info->exp == k) {
                factors[i] = std::move(sin_term);
            } else {
                factors[i] = make_pow(fl::name_of(fl::Kind::Tan), tan_info->arg->clone(), tan_info->exp - k);
                factors.push_back(std::move(sin_term));
            }

            // Update factor j (cos)
            if (cos_info->exp == k) {
                factors[j] = nullptr;
            } else {
                factors[j] = make_pow(fl::name_of(fl::Kind::Cos), cos_info->arg->clone(), cos_info->exp - k);
            }

            changed = true;
            break;
        }
    }

    // Clean nulls
    factors.erase(std::remove_if(factors.begin(), factors.end(),
                                 [](const UExpr& p) { return p == nullptr; }),
                  factors.end());

    // Pass 2: (a / b) * b^k → a * b^(k-1)
    for (size_t i = 0; i < factors.size(); ++i) {
        if (!factors[i] || factors[i]->op != E::Op::Div) continue;
        auto& div_node = factors[i];
        if (!div_node->lhs || !div_node->rhs) continue;

        for (size_t j = 0; j < factors.size(); ++j) {
            if (i == j || !factors[j]) continue;

            const Expr* base = nullptr;
            std::int64_t k = 1;

            if (factors[j]->op == E::Op::Pow && factors[j]->rhs
                && factors[j]->rhs->op == E::Op::Number
                && factors[j]->rhs->num().kind == NumValue::Kind::Int) {
                auto val = factors[j]->rhs->num().as_int();
                k = (val ? *val : 1);
                base = factors[j]->lhs.get();
            } else {
                base = factors[j].get();
                k = 1;
            }

            if (k <= 0) continue; // SN-05: k <= 0 does not cancel
            if (!base || !args_match(*div_node->rhs, *base)) continue;

            // In PreserveDomain, b != 0 must be provable
            if (mode == SimplifyDomainMode::PreserveDomain) {
                if (!is_provably_nonzero(*div_node->rhs, ctx)) {
                    continue;
                }
            }

            out_restrictions.push_back(DomainGuard{GuardKind::NonZero, div_node->rhs->clone()});
            if (rule_log) {
                rule_log->push_back("(a / " + div_node->rhs->print() + ") * "
                                    + base->print() + "^" + std::to_string(k)
                                    + " -> a * b^" + std::to_string(k - 1) + " [b != 0]");
            }

            auto a = std::move(div_node->lhs);
            if (k == 1) {
                factors[i] = std::move(a);
                factors[j] = nullptr;
            } else if (k == 2) {
                factors[i] = std::move(a);
                factors[j] = base->clone();
            } else {
                factors[i] = std::move(a);
                factors[j] = E::pow(base->clone(), E::number(NumValue{k - 1}));
            }

            changed = true;
            break;
        }
    }

    factors.erase(std::remove_if(factors.begin(), factors.end(),
                                 [](const UExpr& p) { return p == nullptr; }),
                  factors.end());

    return changed;
}

}  // namespace algebra::detail::elementary
