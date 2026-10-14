#pragma once
// ── Simplification — like-term combining strategies (internal) ────────────────
// Product combining (like monomials) and sum combining (group by term key,
// sort by degree). Part of the split of the former simplify_detail.hpp.
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/simplify_flatten.hpp>
#include <algebra/simplify_term.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {
// ── Combine strategies ────────────────────────────────────────────────────────

// Combine like variables in a product: (ca·x^pa) * (cb·x^pb) → (ca*cb)·x^(pa+pb).
// Returns the combined node when both factors are like monomials (or a pure
// coefficient times a monomial), nullopt otherwise.
inline std::optional<std::unique_ptr<Expr>> combine_mul_terms(const Expr& lhs, const Expr& rhs) {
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

// Flatten a nested Mul tree into a flat list of non-Number factors.
inline void mul_non_num_parts(const Expr& t, std::vector<const Expr*>& out) {
    if (t.op == Expr::Op::Mul) {
        mul_non_num_parts(*t.lhs, out);
        mul_non_num_parts(*t.rhs, out);
    } else if (t.op != Expr::Op::Number) {
        out.push_back(&t);
    }
}

// Flatten a sum, combine like terms (by key), and rebuild a left-leaning Add
// tree sorted by degree (descending).
inline std::unique_ptr<Expr> combine_add_terms(std::unique_ptr<Expr> node) {
    using E = Expr;
    std::vector<Term> terms;
    flatten_add(std::move(node), terms);

    // Extract shape (term without its numeric coefficient) — strips ALL
    // numeric factors from a nested Mul tree.
    auto shape_of = [](const E& t) -> std::unique_ptr<E> {
        const E* inner = &t;
        if (inner->op == E::Op::Neg)
            inner = inner->lhs.get();
        if (inner->op == E::Op::Mul) {
            std::vector<const E*> parts;
            mul_non_num_parts(*inner, parts);
            if (parts.empty())
                return E::number(NumValue{std::int64_t{1}});
            std::unique_ptr<E> result = parts.front()->clone();
            for (std::size_t i = 1; i < parts.size(); ++i)
                result = E::mul(std::move(result), parts[i]->clone());
            return result;
        }
        return inner->clone();
    };

    // Group by key: accumulate coefficients.
    struct Entry { NumValue coeff{}; std::unique_ptr<E> shape; };
    std::vector<Entry> entries;
    std::map<std::string, int> index;
    NumValue constant{};

    for (auto& t : terms) {
        auto key = term_key(*t.expr);
        auto coeff = term_coeff(*t.expr);

        if (key.empty()) {
            constant = constant + coeff;
        } else {
            auto it = index.find(key);
            if (it != index.end()) {
                entries[it->second].coeff = entries[it->second].coeff + coeff;
            } else {
                index[key] = static_cast<int>(entries.size());
                entries.push_back({coeff, shape_of(*t.expr)});
            }
        }
    }

    // Build result terms.
    std::vector<Term> result;
    if (constant != NumValue{std::int64_t{0}})
        result.push_back({E::number(constant)});

    for (auto& e : entries) {
        if (e.coeff == NumValue{std::int64_t{0}}) continue;
        if (e.coeff == NumValue{std::int64_t{1}}) {
            result.push_back({std::move(e.shape)});
        } else if (e.coeff == NumValue{std::int64_t{-1}}) {
            result.push_back({E::neg(std::move(e.shape))});
        } else {
            result.push_back({E::mul(E::number(e.coeff), std::move(e.shape))});
        }
    }

    if (result.empty()) return E::number(NumValue{std::int64_t{0}});

    std::stable_sort(result.begin(), result.end(),
        [](const Term& a, const Term& b) {
            return degree_of(*a.expr) > degree_of(*b.expr);
        });

    auto acc = std::move(result.front().expr);
    for (std::size_t i = 1; i < result.size(); ++i)
        acc = E::add(std::move(acc), std::move(result[i].expr));
    return acc;
}

// Merge Div terms of a sum that share an identical denominator:
//   a/d + b/d → (a + b)/d
// Takes ownership of `node` and returns the (rebuilt) sum together with a
// flag set when a merge happened; non-Add nodes pass through unchanged
// (flag false). When the flag is true the caller should run another
// bottom-up pass on the result so the fresh numerator (and any a/a it
// creates) gets reduced.
inline std::pair<std::unique_ptr<Expr>, bool> merge_fractions(std::unique_ptr<Expr> node) {
    using E = Expr;
    if (node->op != E::Op::Add) return {std::move(node), false};
    std::vector<Term> terms;
    flatten_add(std::move(node), terms);

    struct Acc { std::unique_ptr<E> denom; std::unique_ptr<E> numer; };
    std::vector<Acc> groups;
    std::map<std::string, int> index;
    std::vector<std::unique_ptr<E>> out;
    bool changed = false;
    for (auto& t : terms) {
        if (t.expr->op == E::Op::Div) {
            auto dk = skey(*t.expr->rhs);
            auto it = index.find(dk);
            if (it == index.end()) {
                index[dk] = static_cast<int>(groups.size());
                groups.push_back({std::move(t.expr->rhs), std::move(t.expr->lhs)});
            } else {
                groups[it->second].numer =
                    E::add(std::move(groups[it->second].numer),
                           std::move(t.expr->lhs));
                changed = true;
            }
            continue;
        }
        out.push_back(std::move(t.expr));
    }
    for (auto& g : groups)
        out.push_back(E::div(std::move(g.numer), std::move(g.denom)));
    if (out.size() == 1)
        return {std::move(out.front()), changed};
    std::unique_ptr<E> acc = std::move(out.front());
    for (std::size_t i = 1; i < out.size(); ++i)
        acc = E::add(std::move(acc), std::move(out[i]));
    return {std::move(acc), changed};
}

}  // namespace simplify
}  // namespace detail
} // namespace algebra
