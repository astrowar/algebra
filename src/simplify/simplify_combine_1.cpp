// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

std::optional<UExpr> combine_mul_terms(const Expr& lhs, const Expr& rhs) {
    using E = Expr;

    auto collect_factors = [](auto& self, const Expr& t, NumValue& coeff, int& num_count,
                              std::map<std::string, int>& var_powers,
                              std::vector<UExpr>& other_factors,
                              bool& did_combine) -> void {
        if (t.op == E::Op::Number) {
            coeff = coeff * t.num;
            ++num_count;
            return;
        }
        if (t.op == E::Op::Mul) {
            self(self, *t.lhs, coeff, num_count, var_powers, other_factors, did_combine);
            self(self, *t.rhs, coeff, num_count, var_powers, other_factors, did_combine);
            return;
        }
        if (t.op == E::Op::Variable) {
            auto it = var_powers.find(t.name);
            if (it != var_powers.end()) {
                it->second += 1;
                did_combine = true;
            } else {
                var_powers[t.name] = 1;
            }
            return;
        }
        if (t.op == E::Op::Pow && t.lhs->op == E::Op::Variable && t.rhs->op == E::Op::Number) {
            auto p = t.rhs->num.as_int();
            if (p) {
                auto it = var_powers.find(t.lhs->name);
                if (it != var_powers.end()) {
                    it->second += static_cast<int>(*p);
                    did_combine = true;
                } else {
                    var_powers[t.lhs->name] = static_cast<int>(*p);
                }
                return;
            }
        }
        other_factors.push_back(t.clone());
    };

    NumValue coeff{std::int64_t{1}};
    int num_count = 0;
    std::map<std::string, int> var_powers;
    std::vector<UExpr> other_factors;
    bool did_combine = false;

    collect_factors(collect_factors, lhs, coeff, num_count, var_powers, other_factors, did_combine);
    collect_factors(collect_factors, rhs, coeff, num_count, var_powers, other_factors, did_combine);

    bool should_combine = (did_combine || num_count > 1) && other_factors.empty();
    if (!should_combine)
        return std::nullopt;

    const NumValue zero{std::int64_t{0}};
    const NumValue one{std::int64_t{1}};
    const NumValue neg_one{std::int64_t{-1}};

    if (coeff == zero) return E::number(zero);

    std::vector<UExpr> terms;
    for (auto& [var, p] : var_powers) {
        if (p == 0) continue;
        if (p == 1) {
            terms.push_back(E::variable(var));
        } else {
            terms.push_back(E::pow(E::variable(var), E::number_int(p)));
        }
    }

    if (terms.empty()) return E::number(coeff);

    if (coeff == one) {
        UExpr acc = std::move(terms.front());
        for (std::size_t i = 1; i < terms.size(); ++i)
            acc = E::mul(std::move(acc), std::move(terms[i]));
        return acc;
    }

    if (coeff == neg_one && terms.size() == 1) {
        return E::neg(std::move(terms.front()));
    }

    UExpr first = E::mul(E::number(coeff), std::move(terms.front()));
    UExpr acc = std::move(first);
    for (std::size_t i = 1; i < terms.size(); ++i)
        acc = E::mul(std::move(acc), std::move(terms[i]));
    return acc;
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
