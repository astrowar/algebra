// ── Definitions for <algebra/eliminate.hpp> (compiled once, not per TU)───────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/solve/solve_detail.hpp"
#include <algebra/eliminate/eliminate.hpp>
#include <algebra/solve/solve.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/rewrite/replace.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::eliminate {

auto from_equation_list(std::vector<UExpr>& eqs)
    -> UCond {
    if (eqs.empty()) return Condition::true_c();
    std::vector<UCond> atoms;
    for (auto& e : eqs) {
        if (expr_is_zero(e)) continue;
        if (e->op == Expr::Op::Number && !expr_is_zero(e))
            return Condition::false_c();
        atoms.push_back(Condition::eq(std::move(e), Expr::number_int(0)));
    }
    if (atoms.empty()) return Condition::true_c();
    if (atoms.size() == 1) return std::move(atoms[0]);
    return Condition::connective(Condition::Op::And, std::move(atoms));
}

auto eliminate_one(
    std::vector<UExpr> eqs,
    Var target,
    bool* via_resultant)
    -> std::vector<UExpr> {

    // The identity is what the machinery compares; the TEXT form (decoded once,
    // from the registry that owns every name) survives only where a boundary API
    // still takes a name: replace()/variable(). P4 ownership rule.
    const std::string_view var{name_of(target.id())};

    // Try linear isolation.
    int lin_idx = -1;
    for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
        if (expr_is_zero(eqs[i])) continue;
        if (is_linear_in(*eqs[i], target)) { lin_idx = i; break; }
    }

    if (lin_idx >= 0) {
        auto split = split_linear(*eqs[lin_idx], target);
        if (!split) return eqs;
        auto coeff = std::move(split->coeff);
        auto rest = std::move(split->rest);
        if (!rest) rest = Expr::number_int(0);

        // var = -rest / coeff
        auto isolation = Expr::div(Expr::neg(std::move(rest)), std::move(coeff));

        std::vector<UExpr> survivors;
        for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
            if (i == lin_idx) continue;
            if (expr_is_zero(eqs[i])) continue;
            auto sub = algebra::replace(std::move(eqs[i]), var, isolation->clone());
            auto s = algebra::simplify(std::move(sub));
            if (expr_is_zero(s)) continue;
            if (s->op == Expr::Op::Number && !expr_is_zero(s)) {
                // Contradiction: return a single "1" (= 0 means False).
                survivors.clear();
                survivors.push_back(Expr::number_int(1));
                return survivors;
            }
            survivors.push_back(std::move(s));
        }
        return survivors;
    }

    // Try quadratic combination (both at degree 2 in var).
    struct QInfo {
        UExpr lead, mid, c;
        int degree = 0;
        bool high = false;  // a classified term of degree > 2 in `var`
    };
    std::vector<QInfo> infos;
    for (auto& eq : eqs) {
        if (expr_is_zero(eq)) { infos.push_back({}); continue; }
        QInfo q;
        std::map<std::string, UExpr> terms;
        std::function<void(const Expr&)> collect = [&](const Expr& node) {
            if (node.op == Expr::Op::Add) {
                collect(*node.lhs); collect(*node.rhs); return;
            }
            if (node.op == Expr::Op::Sub) {
                auto neg = Expr::neg(node.rhs->clone());
                collect(*node.lhs); collect(*neg); return;
            }
            auto opt = detail::solve::classify_term(node, target);
            if (!opt) {
                if (!terms["c"]) terms["c"] = node.clone();
                else terms["c"] = Expr::add(std::move(terms["c"]), node.clone());
                return;
            }
            if (opt->degree > 2) q.high = true;
            auto key = opt->degree == 2 ? "lead" : (opt->degree == 1 ? "mid" : "c");
            if (!terms[key]) terms[key] = std::move(opt->coeff);
            else terms[key] = Expr::add(std::move(terms[key]), std::move(opt->coeff));
        };
        collect(*eq);
        q.lead = std::move(terms["lead"]);
        q.mid  = std::move(terms["mid"]);
        q.c    = std::move(terms["c"]);
        q.degree = q.lead ? 2 : (q.mid ? 1 : 0);
        infos.push_back(std::move(q));
    }

    // The cross-multiplication combination is only sound when both
    // equations are genuinely at-most quadratic in `var`; a degree-3+ term
    // (previously misfiled as a "constant") must route the system to the
    // general resultant path instead.
    int q1 = -1, q2 = -1;
    for (int i = 0; i < static_cast<int>(infos.size()); ++i)
        if (!infos[i].high && infos[i].degree == 2)
        { if (q1 < 0) q1 = i; else { q2 = i; break; } }

    if (q1 >= 0 && q2 >= 0) {
        auto& A = infos[q1];
        auto& B = infos[q2];
        // Result: (A.lead * B.mid - B.lead * A.mid) * v
        //        + (A.lead * B.c - B.lead * A.c)
        auto mul_or_null = [](const UExpr& a,
                              const UExpr& b)
            -> UExpr {
            if (!a || !b) return nullptr;
            return Expr::mul(a->clone(), b->clone());
        };
        auto sub_expr = [](UExpr a, UExpr b)
            -> UExpr {
            if (!a) return b ? Expr::neg(std::move(b)) : nullptr;
            if (!b) return a;
            return Expr::sub(std::move(a), std::move(b));
        };

        auto lin_a = mul_or_null(A.lead, B.mid);
        auto lin_b = mul_or_null(B.lead, A.mid);
        auto lin = sub_expr(std::move(lin_a), std::move(lin_b));

        auto con_a = mul_or_null(A.lead, B.c);
        auto con_b = mul_or_null(B.lead, A.c);
        auto con = sub_expr(std::move(con_a), std::move(con_b));

        auto v = Expr::variable(var);
        UExpr result;
        if (lin && con)
            result = Expr::add(Expr::mul(std::move(lin), std::move(v)), std::move(con));
        else if (lin)
            result = Expr::mul(std::move(lin), std::move(v));
        else if (con)
            result = std::move(con);
        else
            result = Expr::number_int(0);

        auto s = algebra::simplify(std::move(result));
        std::vector<UExpr> survivors;
        if (!expr_is_zero(s)) survivors.push_back(std::move(s));
        // Keep any non-quadratic equations (linear, constant) untouched.
        for (int i = 0; i < static_cast<int>(eqs.size()); ++i) {
            if (i == q1 || i == q2) continue;
            if (expr_is_zero(eqs[i])) continue;
            survivors.push_back(std::move(eqs[i]));
        }
        return survivors;
    }

    // Resultant: a pair of polynomial equations in `var` (degrees ≥ 1,
    // total degree ≤ 6, all other equations free of `var`) collapses to
    // its Sylvester determinant — the eliminant in the remaining variables.
    if (auto rp = try_resultant(eqs, target)) {
        if (via_resultant) *via_resultant = true;
        return std::move(*rp);
    }

    return eqs;
}
}  // namespace algebra::detail::eliminate
