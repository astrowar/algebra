// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

std::optional<UExpr> combine_mul_terms(const Expr& lhs, const Expr& rhs) {
    using E = Expr;

    // Exponents are int64 in the tree. Adding them in `int` overflowed
    // (signed, UB): simplify(x^2147483647 * x) used to return x^-2147483648.
    // The addition is checked; on overflow the combine is refused and the
    // product is left alone.
    auto add_exp = [](std::int64_t a, std::int64_t b, bool& overflow) -> std::int64_t {
        if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
            (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b)) {
            overflow = true;
            return a;
        }
        return a + b;
    };

    auto collect_factors = [](auto& self, const Expr& t, NumValue& coeff, int& num_count,
                              std::map<std::string, std::int64_t>& var_powers,
                              std::vector<UExpr>& other_factors,
                              bool& did_combine,
                              const std::function<std::int64_t(std::int64_t, std::int64_t)>& add) -> void {
        if (t.op == E::Op::Number) {
            coeff = coeff * t.num;
            ++num_count;
            return;
        }
        if (t.op == E::Op::Mul) {
            self(self, *t.lhs, coeff, num_count, var_powers, other_factors, did_combine, add);
            self(self, *t.rhs, coeff, num_count, var_powers, other_factors, did_combine, add);
            return;
        }
        // Neg is a -1 factor, exactly as `term_coeff`/`mul_non_num_parts` treat
        // it. Without this the product keeps a nested sign (x^2 * -(2x)) that
        // the parent Add then double-counts (R27).
        if (t.op == E::Op::Neg) {
            coeff = coeff * NumValue{std::int64_t{-1}};
            self(self, *t.lhs, coeff, num_count, var_powers, other_factors, did_combine, add);
            return;
        }
        if (t.op == E::Op::Variable) {
            auto it = var_powers.find(t.name);
            if (it != var_powers.end()) {
                it->second = add(it->second, 1);
                did_combine = true;
            } else {
                var_powers[t.name] = 1;
            }
            return;
        }
        if (auto vp = detail::expr::as_var_power(t)) {
            const std::string base{vp->var};
            auto it = var_powers.find(base);
            if (it != var_powers.end()) {
                it->second = add(it->second, vp->exponent);
                did_combine = true;
            } else {
                var_powers[base] = vp->exponent;
            }
            return;
        }
        other_factors.push_back(t.clone());
    };

    NumValue coeff{std::int64_t{1}};
    int num_count = 0;
    std::map<std::string, std::int64_t> var_powers;
    std::vector<UExpr> other_factors;
    bool did_combine = false;
    bool exp_overflow = false;
    std::function<std::int64_t(std::int64_t, std::int64_t)> add =
        [&](std::int64_t a, std::int64_t b) { return add_exp(a, b, exp_overflow); };

    collect_factors(collect_factors, lhs, coeff, num_count, var_powers, other_factors,
                    did_combine, add);
    collect_factors(collect_factors, rhs, coeff, num_count, var_powers, other_factors,
                    did_combine, add);

    // Exponent overflow: refuse to combine rather than rebuild the product
    // with a wrapped exponent (which changed the value, and its sign).
    if (exp_overflow) return std::nullopt;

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
        return;
    }
    // A Neg is a -1 factor: `term_coeff` counts it into the coefficient, so
    // the shape (the term *without* its coefficient) has to give it up too.
    // Leaving it in the shape makes combine_add_terms multiply the term by a
    // sign it never stripped — `x*-(2y) + y*-(2x)` used to become +8xy (R27).
    if (t.op == Expr::Op::Neg) {
        mul_non_num_parts(*t.lhs, out);
        return;
    }
    if (t.op != Expr::Op::Number) {
        out.push_back(&t);
    }
}
}  // namespace algebra::detail::simplify
