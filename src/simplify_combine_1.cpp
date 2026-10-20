// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify_combine.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

std::optional<UExpr> combine_mul_terms(const Expr& lhs, const Expr& rhs) {
    using E = Expr;
    // Extract (coeff, var_name, power) from:
    //   Num(n)          → (n, "", 0)
    //   Var(x)          → (1, "x", 1)
    //   Pow(Var, Num)   → (1, "x", n)
    //   Mul(Num, Var)   → (n, "x", 1)
    //   Mul(Num, Pow)   → (n, "x", p)
    auto extract = [](const E& t, NumValue& coeff, std::string& var, int& power) -> bool {
        if (t.op == E::Op::Number) { coeff = t.num; var.clear(); power = 0; return true; }
        if (t.op == E::Op::Variable) { coeff = NumValue{std::int64_t{1}}; var = t.name; power = 1; return true; }
        if (t.op == E::Op::Pow) {
            if (t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number) {
                auto p = t.rhs->num.as_int();
                coeff = NumValue{std::int64_t{1}}; var = t.lhs->name;
                power = p ? static_cast<int>(*p) : 0;
                return true;
            }
        }
        if (t.op == E::Op::Mul) {
            // Mul(Num, Var) or Mul(Var, Num)
            if (t.lhs->op == E::Op::Number && t.rhs->op == E::Op::Variable) {
                coeff = t.lhs->num; var = t.rhs->name; power = 1; return true;
            }
            if (t.rhs->op == E::Op::Number && t.lhs->op == E::Op::Variable) {
                coeff = t.rhs->num; var = t.lhs->name; power = 1; return true;
            }
            // Mul(Num, Pow(Var, n)) or Mul(Pow(Var, n), Num)
            if (t.lhs->op == E::Op::Number && t.rhs->op == E::Op::Pow &&
                t.rhs->lhs->op == E::Op::Variable && t.rhs->rhs->op == E::Op::Number) {
                auto p = t.rhs->rhs->num.as_int();
                coeff = t.lhs->num; var = t.rhs->lhs->name;
                power = p ? static_cast<int>(*p) : 0; return true;
            }
            if (t.rhs->op == E::Op::Number && t.lhs->op == E::Op::Pow &&
                t.lhs->lhs->op == E::Op::Variable && t.lhs->rhs->op == E::Op::Number) {
                auto p = t.lhs->rhs->num.as_int();
                coeff = t.rhs->num; var = t.lhs->lhs->name;
                power = p ? static_cast<int>(*p) : 0; return true;
            }
        }
        return false;
    };

    NumValue ca, cb;
    std::string va, vb;
    int pa = 0, pb = 0;
    if (!extract(lhs, ca, va, pa) || !extract(rhs, cb, vb, pb))
        return std::nullopt;

    const NumValue one{std::int64_t{1}};

    // Both have the same variable → combine: (ca*cb) * var^(pa+pb)
    if (!va.empty() && va == vb) {
        auto new_coeff = ca * cb;
        auto new_power = pa + pb;
        auto base = E::variable(va);
        if (new_power == 1) {
            if (new_coeff == one) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number_int(new_power));
        if (new_coeff == one) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    // One is pure number, other is coeff*var^p → multiply coefficients
    if (va.empty() && !vb.empty()) {
        auto new_coeff = ca * cb;
        auto base = E::variable(vb);
        if (pb == 1) {
            if (new_coeff == one) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number_int(pb));
        if (new_coeff == one) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    if (!va.empty() && vb.empty()) {
        auto new_coeff = ca * cb;
        auto base = E::variable(va);
        if (pa == 1) {
            if (new_coeff == one) return base;
            return E::mul(E::number(new_coeff), std::move(base));
        }
        auto pow_node = E::pow(std::move(base), E::number_int(pa));
        if (new_coeff == one) return pow_node;
        return E::mul(E::number(new_coeff), std::move(pow_node));
    }
    return std::nullopt;
}

void mul_non_num_parts(const Expr& t, std::vector<const Expr*>& out) {
    if (t.op == Expr::Op::Mul) {
        mul_non_num_parts(*t.lhs, out);
        mul_non_num_parts(*t.rhs, out);
    } else if (t.op != Expr::Op::Number) {
        out.push_back(&t);
    }
}
}  // namespace algebra::detail::simplify
