#pragma once
// ── Internal declarations for simplify_elementary split ───────────────────────
#include <algebra/expr/expr.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/elementary/elementary_types.hpp>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary::simplify {

using E = Expr;
using UExpr = std::unique_ptr<Expr>;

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

auto one(UExpr a) -> std::vector<UExpr>;
auto has_real_leaf(const Expr& e) -> bool;
auto count_nodes(const Expr& e) -> int;
auto tree_depth(const Expr& e) -> int;
auto count_divs(const Expr& e) -> int;
auto compute_cost(const Expr& e) -> Cost;
auto args_match(const Expr& a, const Expr& b) -> bool;

auto audited_local_reduce(UExpr n,
                          std::vector<DomainGuard>& out_restrictions,
                          const EqualityContext& ctx,
                          const SimplifyOptions& opts) -> UExpr;

auto match_tan_double_angle(const Expr& num, const Expr& den) -> const Expr*;

auto transform_pass(UExpr& n,
                    std::vector<DomainGuard>& out_restrictions,
                    const EqualityContext& ctx,
                    const SimplifyOptions& opts,
                    std::vector<std::string>* rule_log) -> bool;

}  // namespace algebra::detail::elementary::simplify
