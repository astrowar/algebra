// ── Elementary simplification engine (Plano_Simplificacao_Elementar.md) ──────
#include <algebra/elementary/simplify_elementary.hpp>
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/canonicalize/canonicalize_detail.hpp>
#include <algebra/domain/domain_analyze.hpp>
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/elementary/elementary_factors.hpp>
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/matching/matching.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>

namespace algebra {

namespace {

using E = Expr;

auto one(UExpr a) -> std::vector<UExpr> {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return v;
}

auto has_real_leaf(const Expr& e) -> bool {
    if (e.op == E::Op::Number && e.num.kind == NumValue::Kind::RealValue) return true;
    if (e.lhs && has_real_leaf(*e.lhs)) return true;
    if (e.rhs && has_real_leaf(*e.rhs)) return true;
    for (const auto& a : e.args) {
        if (a && has_real_leaf(*a)) return true;
    }
    return false;
}

auto count_nodes(const Expr& e) -> int {
    int c = 1;
    if (e.lhs) c += count_nodes(*e.lhs);
    if (e.rhs) c += count_nodes(*e.rhs);
    for (const auto& a : e.args) {
        if (a) c += count_nodes(*a);
    }
    return c;
}

auto tree_depth(const Expr& e) -> int {
    int d = 1;
    int child_max = 0;
    if (e.lhs) child_max = std::max(child_max, tree_depth(*e.lhs));
    if (e.rhs) child_max = std::max(child_max, tree_depth(*e.rhs));
    for (const auto& a : e.args) {
        if (a) child_max = std::max(child_max, tree_depth(*a));
    }
    return d + child_max;
}

auto count_divs(const Expr& e) -> int {
    int c = (e.op == E::Op::Div ? 1 : 0);
    if (e.lhs) c += count_divs(*e.lhs);
    if (e.rhs) c += count_divs(*e.rhs);
    for (const auto& a : e.args) {
        if (a) c += count_divs(*a);
    }
    return c;
}

struct Cost {
    int nodes = 0;
    int divs = 0;
    int depth = 0;

    auto operator<(const Cost& o) const -> bool {
        if (nodes != o.nodes) return nodes < o.nodes;
        if (divs != o.divs) return divs < o.divs;
        return depth < o.depth;
    }
};

auto compute_cost(const Expr& e) -> Cost {
    return Cost{count_nodes(e), count_divs(e), tree_depth(e)};
}

auto args_match(const Expr& a, const Expr& b) -> bool {
    if (structurally_equal(a, b)) return true;
    auto ca = algebra::canonicalize(a.clone());
    auto cb = algebra::canonicalize(b.clone());
    return structurally_equal(*ca, *cb);
}

// Audited constant folding & identities (preserving Sub as first-class operator)
auto audited_local_reduce(UExpr n,
                          std::vector<DomainGuard>& out_restrictions,
                          const EqualityContext& ctx,
                          const SimplifyOptions& opts) -> UExpr {
    if (!n) return nullptr;

    if (n->lhs) n->lhs = audited_local_reduce(std::move(n->lhs), out_restrictions, ctx, opts);
    if (n->rhs) n->rhs = audited_local_reduce(std::move(n->rhs), out_restrictions, ctx, opts);
    for (auto& a : n->args) {
        if (a) a = audited_local_reduce(std::move(a), out_restrictions, ctx, opts);
    }

    // Neg
    if (n->op == E::Op::Neg && n->lhs) {
        if (n->lhs->op == E::Op::Neg && n->lhs->lhs) {
            return std::move(n->lhs->lhs); // -(-x) -> x
        }
        if (n->lhs->op == E::Op::Number) {
            return E::number(-n->lhs->num);
        }
    }

    // Constant folding between numbers
    if (n->lhs && n->rhs && n->lhs->op == E::Op::Number && n->rhs->op == E::Op::Number) {
        const auto& l = n->lhs->num;
        const auto& r = n->rhs->num;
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
        if (n->lhs->op == E::Op::Number && n->lhs->num == NumValue{std::int64_t{0}})
            return std::move(n->rhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{0}})
            return std::move(n->lhs);
    }

    // Sub identities (keeping Sub as operator!)
    if (n->op == E::Op::Sub && n->lhs && n->rhs) {
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{0}})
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
        if (n->lhs->op == E::Op::Number && n->lhs->num == NumValue{std::int64_t{1}})
            return std::move(n->rhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{1}})
            return std::move(n->lhs);

        // 0 * a -> 0 (with domain checks!)
        const Expr* zero_side = nullptr;
        const Expr* other_side = nullptr;
        if (n->lhs->op == E::Op::Number && n->lhs->num == NumValue{std::int64_t{0}}) {
            zero_side = n->lhs.get(); other_side = n->rhs.get();
        } else if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{0}}) {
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
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{1}})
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
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{1}})
            return std::move(n->lhs);
        if (n->rhs->op == E::Op::Number && n->rhs->num == NumValue{std::int64_t{0}}) {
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
auto match_tan_double_angle(const Expr& num, const Expr& den) -> const Expr* {
    if (num.op != E::Op::Mul || !num.lhs || !num.rhs) return nullptr;
    const Expr* tan_node = nullptr;
    if (num.lhs->op == E::Op::Number && num.lhs->num == NumValue{std::int64_t{2}}) {
        tan_node = num.rhs.get();
    } else if (num.rhs->op == E::Op::Number && num.rhs->num == NumValue{std::int64_t{2}}) {
        tan_node = num.lhs.get();
    }
    if (!tan_node || tan_node->op != E::Op::Apply || tan_node->name != "tan" || tan_node->args.size() != 1)
        return nullptr;

    if (den.op != E::Op::Add || !den.lhs || !den.rhs) return nullptr;
    const Expr* pow_node = nullptr;
    if (den.lhs->op == E::Op::Number && den.lhs->num == NumValue{std::int64_t{1}}) {
        pow_node = den.rhs.get();
    } else if (den.rhs->op == E::Op::Number && den.rhs->num == NumValue{std::int64_t{1}}) {
        pow_node = den.lhs.get();
    }
    if (!pow_node || pow_node->op != E::Op::Pow || !pow_node->lhs || !pow_node->rhs) return nullptr;
    if (pow_node->rhs->op != E::Op::Number || pow_node->rhs->num != NumValue{std::int64_t{2}}) return nullptr;

    const auto& base = *pow_node->lhs;
    if (base.op != E::Op::Apply || base.name != "tan" || base.args.size() != 1) return nullptr;
    if (!args_match(*tan_node->args[0], *base.args[0])) return nullptr;

    return tan_node->args[0].get();
}

// Single bottom-up pass applying elementary rules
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
    for (auto& a : n->args) {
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
                if (f[i]->op == E::Op::Number && f[i]->num == NumValue{std::int64_t{2}} && two_idx == f.size()) {
                    two_idx = i;
                } else if (f[i]->op == E::Op::Apply && f[i]->args.size() == 1) {
                    if (f[i]->name == "sin" && sin_idx == f.size()) {
                        sin_idx = i;
                        u = f[i]->args[0].get();
                    } else if (f[i]->name == "cos" && cos_idx == f.size()) {
                        cos_idx = i;
                        v = f[i]->args[0].get();
                    }
                }
            }
            if (two_idx < f.size() && sin_idx < f.size() && cos_idx < f.size() && u && v && args_match(*u, *v)) {
                auto double_arg = E::mul(E::number(NumValue{std::int64_t{2}}), u->clone());
                auto sin_2u = E::apply("sin", one(algebra::canonicalize(std::move(double_arg))));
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
            auto cos_u = E::apply("cos", one(u->clone()));
            bool ok = (opts.domain_mode == SimplifyDomainMode::OnOriginalDomain) ||
                      detail::elementary::is_provably_nonzero(*cos_u, ctx);
            if (ok) {
                out_restrictions.push_back(DomainGuard{GuardKind::NonZero, cos_u->clone()});
                auto double_arg = E::mul(E::number(NumValue{std::int64_t{2}}), u->clone());
                n = E::apply("sin", one(algebra::canonicalize(std::move(double_arg))));
                return true;
            }
        }

        // 2.2 tan(u) / sin(u) -> 1 / cos(u) (SE-12)
        if (n->lhs->op == E::Op::Apply && n->lhs->name == "tan" && n->lhs->args.size() == 1
            && n->rhs->op == E::Op::Apply && n->rhs->name == "sin" && n->rhs->args.size() == 1
            && args_match(*n->lhs->args[0], *n->rhs->args[0])) {
            const auto& arg = *n->lhs->args[0];
            auto cos_u = E::apply("cos", one(arg.clone()));
            auto sin_u = E::apply("sin", one(arg.clone()));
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
            && n->rhs->lhs->op == E::Op::Number && n->rhs->lhs->num == NumValue{std::int64_t{1}}) {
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
    if (n->op == E::Op::Apply && n->args.size() == 1) {
        const auto& arg = *n->args[0];

        // sqrt(x^2) -> abs(x) (SD-15)
        if (n->name == "sqrt" && arg.op == E::Op::Pow && arg.rhs
            && arg.rhs->op == E::Op::Number && arg.rhs->num == NumValue{std::int64_t{2}}) {
            n = E::apply("abs", one(arg.lhs->clone()));
            return true;
        }

        // abs(u) -> u if u >= 0, -> -u if u < 0
        if (n->name == "abs") {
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
        if (n->name == "log" && arg.op == E::Op::Div && arg.lhs && arg.rhs) {
            if (detail::elementary::is_provably_positive(*arg.lhs, ctx)
                && detail::elementary::is_provably_positive(*arg.rhs, ctx)) {
                n = E::sub(E::apply("log", one(arg.lhs->clone())),
                           E::apply("log", one(arg.rhs->clone())));
                return true;
            }
        }

        // sqrt(a / b) -> sqrt(a) / sqrt(b) if a >= 0 && b > 0 (SD-13, SD-14)
        if (n->name == "sqrt" && arg.op == E::Op::Div && arg.lhs && arg.rhs) {
            if (detail::elementary::is_provably_nonnegative(*arg.lhs, ctx)
                && detail::elementary::is_provably_positive(*arg.rhs, ctx)) {
                n = E::div(E::apply("sqrt", one(arg.lhs->clone())),
                           E::apply("sqrt", one(arg.rhs->clone())));
                return true;
            }
        }
    }

    return changed;
}

}  // namespace

auto simplify_elementary(const Expr& input,
                         const EqualityContext& context,
                         const SimplifyOptions& options) -> SimplificationResult {
    return simplify_elementary(input.clone(), context, options);
}

auto simplify_elementary(UExpr input,
                         const EqualityContext& context,
                         const SimplifyOptions& options) -> SimplificationResult {
    if (!input) {
        return SimplificationResult{nullptr, {}, SimplifyStop::FixedPoint, {}, {}};
    }

    // 1. Check Real leaves (CT-03 / SN-07 / SN-09)
    if (has_real_leaf(*input)) {
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::UnsupportedSemantics, {}, {}
        };
    }

    // 2. Check context consistency (PL-04 / SD-16)
    if (!context.validate().empty()) {
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::UnsupportedSemantics, {}, {}
        };
    }

    // 3. Step budget check (SB-01)
    if (options.max_steps <= 0) {
        ResourceUsage usage;
        usage.budget_stop = true;
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::ResourceLimit, usage, {}
        };
    }

    // 4. Preflight depth check (SB-05)
    if (tree_depth(*input) > options.max_depth) {
        ResourceUsage usage;
        usage.budget_stop = true;
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::ResourceLimit, usage, {}
        };
    }

    auto current = std::move(input);
    std::vector<DomainGuard> all_restrictions;
    std::vector<std::string> rule_log;
    ResourceUsage usage;

    std::unordered_set<std::string> visited_keys;

    auto best_tree = current->clone();
    Cost best_cost = compute_cost(*best_tree);

    SimplifyStop stop_reason = SimplifyStop::FixedPoint;

    for (int step = 0; step < options.max_steps; ++step) {
        usage.rewrite_steps = step + 1;
        int nodes = count_nodes(*current);
        usage.ast_nodes_peak = std::max<std::int64_t>(usage.ast_nodes_peak, nodes);

        // Check node budget (SB-04)
        if (nodes > options.max_nodes) {
            usage.budget_stop = true;
            stop_reason = SimplifyStop::ResourceLimit;
            break;
        }

        // Check depth
        if (tree_depth(*current) > options.max_depth) {
            usage.budget_stop = true;
            stop_reason = SimplifyStop::ResourceLimit;
            break;
        }

        std::string key = detail::canonicalize::sort_key(*current);
        if (visited_keys.count(key)) {
            stop_reason = SimplifyStop::CycleDetected;
            break;
        }
        visited_keys.insert(key);

        // Run audited local reduction first
        current = audited_local_reduce(std::move(current), all_restrictions, context, options);

        // Then run transform pass (factor simplifications, trig, etc.)
        bool changed = transform_pass(current, all_restrictions, context, options,
                                      options.record_trace ? &rule_log : nullptr);

        // Audited reduce again
        current = audited_local_reduce(std::move(current), all_restrictions, context, options);

        Cost c = compute_cost(*current);
        if (c < best_cost) {
            best_tree = current->clone();
            best_cost = c;
        }

        std::string new_key = detail::canonicalize::sort_key(*current);
        if (new_key == key && !changed) {
            stop_reason = SimplifyStop::FixedPoint;
            break;
        }
    }

    // If limit was reached at last step
    if (usage.rewrite_steps >= options.max_steps && stop_reason == SimplifyStop::FixedPoint) {
        usage.budget_stop = true;
        stop_reason = SimplifyStop::ResourceLimit;
    }

    // Use best confirmed candidate (SB-02)
    if (stop_reason == SimplifyStop::ResourceLimit) {
        current = std::move(best_tree);
    }

    // Deduplicate restrictions
    std::vector<DomainGuard> dedup;
    std::unordered_set<std::string> seen_keys;
    for (auto& g : all_restrictions) {
        auto k = g.key();
        if (seen_keys.insert(k).second) {
            dedup.push_back(std::move(g));
        }
    }

    return SimplificationResult{
        std::move(current),
        std::move(dedup),
        stop_reason,
        usage,
        std::move(rule_log)
    };
}

}  // namespace algebra
