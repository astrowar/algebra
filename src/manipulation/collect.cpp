// ── Definitions for <algebra/collect.hpp> (compiled once, not per TU)─────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/collect.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/parser/parser.hpp>
#include "expr/expr_shape.hpp"

#include <algorithm>
#include <limits>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra::detail::collect {

// U6 adapter over the shared walker (detail::expr::scalar_powers): degree-style
// tolerance — unknown subtrees contribute nothing, siblings still count. The
// R24 narrowing history stays HERE (the index ceiling is this caller's decision,
// as expr_shape.hpp documents): int64 exponent that does not fit an int is
// reported as not indexable (-1), never silently narrowed.
auto degree_in(const Expr& node, std::string_view var) -> int {
    const auto sp = detail::expr::scalar_powers(node, detail::expr::UnknownPolicy::Ignore);
    using S = detail::expr::ScalarPowers;
    if (sp.status == S::Status::BadExponent) return -1;
    const auto it = sp.powers.find(std::string(var));
    if (it == sp.powers.end()) return 0;
    const std::int64_t k = it->second;
    if (k < 0 || k > std::numeric_limits<int>::max()) return -1;
    return static_cast<int>(k);
}

auto strip_var(const Expr& node, int d, std::string_view var)
    -> UExpr {
    using E = Expr;
    using NV = NumValue;
    if (d == 0)
        return node.clone();
    switch (node.op) {
        case E::Op::Variable:
            // Either it's our var (consumed) or a different var (kept).
            return (name_eq(node.name(), var))
                ? nullptr  // caller handles: this factor was consumed
                : node.clone();
        case E::Op::Neg: {
            // The sign is a -1 factor of the term: it survives even when every
            // power of `var` was consumed. Returning null here ("nothing left")
            // dropped it, and collect() turned `-(x^2+1)` into `x^2 - 1`
            // (ISSUES.md R30).
            auto rest = strip_var(*node.lhs, d, var);
            if (!rest) return E::number(NV{std::int64_t{-1}});
            if (rest->op == E::Op::Number && rest->num() == NV{std::int64_t{1}})
                return E::number(NV{std::int64_t{-1}});
            return E::neg(std::move(rest));
        }
        case E::Op::Mul: {
            int dl = degree_in(*node.lhs, var);
            int dr = degree_in(*node.rhs, var);
            if (dl < 0 || dr < 0) return node.clone();   // not indexable: keep it whole
            auto rl = strip_var(*node.lhs, dl, var);
            auto rr = strip_var(*node.rhs, dr, var);
            std::vector<UExpr> parts;
            if (rl) parts.push_back(std::move(rl));
            if (rr) parts.push_back(std::move(rr));
            if (parts.empty()) return E::number(NV{std::int64_t{1}});
            auto acc = std::move(parts.front());
            for (std::size_t i = 1; i < parts.size(); ++i)
                acc = E::mul(std::move(acc), std::move(parts[i]));
            return acc;   // local: returning it by value keeps elision
        }
        case E::Op::Pow:
            if (node.lhs->op == E::Op::Variable && name_eq(node.lhs->name(), var))
                return nullptr;  // fully consumed
            return node.clone();
        default:
            return node.clone();
    }
}
}  // namespace algebra::detail::collect

namespace algebra {

auto collect(UExpr e, std::string_view var)
    -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (e->too_deep()) return e;
    using E = Expr;
    using NV = NumValue;

    auto expanded = expand(std::move(e));

    // Group terms by their degree in `var`.
    std::map<int, std::vector<UExpr>> by_degree;
    bool indexable = true;   // false when some term's exponent is not a degree index

    auto walk = [&](auto&& self, const E& node) -> void {
        if (!indexable) return;
        if (node.op == E::Op::Add) {
            self(self, *node.lhs);
            self(self, *node.rhs);
            return;
        }
        if (node.op == E::Op::Sub) {
            self(self, *node.lhs);
            auto neg = E::neg(node.rhs->clone());
            self(self, *neg);
            return;
        }
        int deg = detail::collect::degree_in(node, var);
        if (deg < 0) { indexable = false; return; }   // refuse the whole grouping
        if (deg == 0) {
            by_degree[0].push_back(node.clone());
        } else {
            auto rest = detail::collect::strip_var(node, deg, var);
            if (!rest) rest = E::number(NV{std::int64_t{1}});
            by_degree[deg].push_back(std::move(rest));
        }
    };
    walk(walk, *expanded);

    if (by_degree.empty() || !indexable)
        return expanded;

    // Rebuild: c_0 + var * c_1 + var^2 * c_2 + ...
    std::vector<UExpr> terms;
    for (auto& [deg, exprs] : by_degree) {
        UExpr sum;
        for (auto& e2 : exprs) {
            if (!sum)
                sum = std::move(e2);
            else
                sum = E::add(std::move(sum), std::move(e2));
        }
        if (!sum) continue;
        if (deg == 0) {
            terms.push_back(std::move(sum));
        } else {
            auto v = E::variable(var);
            auto varpow = (deg == 1)
                ? std::move(v)
                : E::pow(std::move(v), E::number(NV{static_cast<std::int64_t>(deg)}));
            terms.push_back(E::mul(std::move(sum), std::move(varpow)));
        }
    }

    if (terms.empty())
        return expanded;
    if (terms.size() == 1)
        return simplify(std::move(terms.front()));
    auto result = std::move(terms.front());
    for (std::size_t i = 1; i < terms.size(); ++i)
        result = E::add(std::move(result), std::move(terms[i]));
    return simplify(std::move(result));
}
}  // namespace algebra
