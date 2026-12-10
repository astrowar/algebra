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
#include <algebra/funclib/funclib.hpp>


namespace algebra::detail::elementary::simplify {
namespace fl = algebra::funclib;

using E = Expr;


auto one(UExpr a) -> std::vector<UExpr> {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return v;
}

auto has_real_leaf(const Expr& e) -> bool {
    if (e.op == E::Op::Number && e.num().kind == NumValue::Kind::RealValue) return true;
    if (e.lhs && has_real_leaf(*e.lhs)) return true;
    if (e.rhs && has_real_leaf(*e.rhs)) return true;
    for (const auto& a : e.args()) {
        if (a && has_real_leaf(*a)) return true;
    }
    return false;
}

auto count_nodes(const Expr& e) -> int {
    int c = 1;
    if (e.lhs) c += count_nodes(*e.lhs);
    if (e.rhs) c += count_nodes(*e.rhs);
    for (const auto& a : e.args()) {
        if (a) c += count_nodes(*a);
    }
    return c;
}

auto tree_depth(const Expr& e) -> int {
    int d = 1;
    int child_max = 0;
    if (e.lhs) child_max = std::max(child_max, tree_depth(*e.lhs));
    if (e.rhs) child_max = std::max(child_max, tree_depth(*e.rhs));
    for (const auto& a : e.args()) {
        if (a) child_max = std::max(child_max, tree_depth(*a));
    }
    return d + child_max;
}

auto count_divs(const Expr& e) -> int {
    int c = (e.op == E::Op::Div ? 1 : 0);
    if (e.lhs) c += count_divs(*e.lhs);
    if (e.rhs) c += count_divs(*e.rhs);
    for (const auto& a : e.args()) {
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
auto match_tan_double_angle(const Expr& num, const Expr& den) -> const Expr* {
    if (num.op != E::Op::Mul || !num.lhs || !num.rhs) return nullptr;
    const Expr* tan_node = nullptr;
    if (num.lhs->op == E::Op::Number && num.lhs->num() == NumValue{std::int64_t{2}}) {
        tan_node = num.rhs.get();
    } else if (num.rhs->op == E::Op::Number && num.rhs->num() == NumValue{std::int64_t{2}}) {
        tan_node = num.lhs.get();
    }
    if (!tan_node || tan_node->op != E::Op::Apply || fl::kind_of(tan_node->name()) != fl::Kind::Tan || tan_node->args().size() != 1)
        return nullptr;

    if (den.op != E::Op::Add || !den.lhs || !den.rhs) return nullptr;
    const Expr* pow_node = nullptr;
    if (den.lhs->op == E::Op::Number && den.lhs->num() == NumValue{std::int64_t{1}}) {
        pow_node = den.rhs.get();
    } else if (den.rhs->op == E::Op::Number && den.rhs->num() == NumValue{std::int64_t{1}}) {
        pow_node = den.lhs.get();
    }
    if (!pow_node || pow_node->op != E::Op::Pow || !pow_node->lhs || !pow_node->rhs) return nullptr;
    if (pow_node->rhs->op != E::Op::Number || pow_node->rhs->num() != NumValue{std::int64_t{2}}) return nullptr;

    const auto& base = *pow_node->lhs;
    if (base.op != E::Op::Apply || fl::kind_of(base.name()) != fl::Kind::Tan || base.args().size() != 1) return nullptr;
    if (!args_match(*tan_node->args()[0], *base.args()[0])) return nullptr;

    return tan_node->args()[0].get();
}

// Single bottom-up pass applying elementary rules
}  // namespace algebra::detail::elementary::simplify
