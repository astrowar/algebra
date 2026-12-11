// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>
#include "core/expr/expr_shape.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {
namespace {

// Exponents are int64 in the tree. Adding them in `int` overflowed
// (signed, UB): simplify(x^2147483647 * x) used to return x^-2147483648.
// The addition is checked; on overflow the combine is refused and the
// product is left alone.
//
// File-scope on purpose: it used to be a lambda handed down through a
// `std::function<int64_t(int64_t,int64_t)>` parameter, which bought nothing —
// there is exactly one implementation — and cost an invoker, a thunk and a
// heap allocation per call. A plain function says the same thing.
auto checked_exp_add(std::int64_t a, std::int64_t b, bool& overflow) -> std::int64_t {
    if ((b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) ||
        (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b)) {
        overflow = true;
        return a;
    }
    return a + b;
}

}  // namespace

namespace {

// The factor walk. It used to be a generic lambda carrying itself as its first
// parameter plus seven state references — the `self` idiom exists only because a
// lambda cannot name itself. A named function over one state struct says the same
// thing with direct recursion (no callback indirection of any kind: there is
// exactly one implementation, so a pointer would buy an indirect call and nothing
// else) and the accumulator stops being eight arguments that must stay in sync.
struct FactorState {
    NumValue coeff{std::int64_t{1}};
    int num_count = 0;
    std::map<std::string, std::int64_t> var_powers;
    std::vector<UExpr> other_factors;
    bool did_combine = false;
    bool exp_overflow = false;
};

auto collect_factors(const Expr& t, FactorState& st) -> void {
    using E = Expr;

    if (t.op == E::Op::Number) {
        st.coeff = st.coeff * t.num();
        ++st.num_count;
        return;
    }
    if (t.op == E::Op::Mul) {
        collect_factors(*t.lhs, st);
        collect_factors(*t.rhs, st);
        return;
    }
    // Neg is a -1 factor, exactly as `term_coeff` treats it. Without this the product keeps a nested sign (x^2 * -(2x)) that
    // the parent Add then double-counts (R27).
    if (t.op == E::Op::Neg) {
        st.coeff = st.coeff * NumValue{std::int64_t{-1}};
        collect_factors(*t.lhs, st);
        return;
    }
    if (t.op == E::Op::Variable) {
        auto it = st.var_powers.find(std::string(t.name()));
        if (it != st.var_powers.end()) {
            it->second = checked_exp_add(it->second, 1, st.exp_overflow);
            st.did_combine = true;
        } else {
            st.var_powers[std::string(t.name())] = 1;
        }
        return;
    }
    if (auto vp = detail::expr::as_var_power(t)) {
        const std::string base{vp->var};
        auto it = st.var_powers.find(base);
        if (it != st.var_powers.end()) {
            it->second = checked_exp_add(it->second, vp->exponent, st.exp_overflow);
            st.did_combine = true;
        } else {
            st.var_powers[base] = vp->exponent;
        }
        return;
    }
    st.other_factors.push_back(t.clone());
}

}  // namespace

std::optional<UExpr> combine_mul_terms(const Expr& lhs, const Expr& rhs) {
    using E = Expr;



    FactorState st;
    collect_factors(lhs, st);
    collect_factors(rhs, st);

    // Exponent overflow: refuse to combine rather than rebuild the product
    // with a wrapped exponent (which changed the value, and its sign).
    if (st.exp_overflow) return std::nullopt;

    bool should_combine = (st.did_combine || st.num_count > 1) && st.other_factors.empty();
    if (!should_combine)
        return std::nullopt;

    const NumValue zero{std::int64_t{0}};
    const NumValue one{std::int64_t{1}};
    const NumValue neg_one{std::int64_t{-1}};

    if (st.coeff == zero) return E::number(zero);

    std::vector<UExpr> terms;
    for (auto& [var, p] : st.var_powers) {
        if (p == 0) continue;
        if (p == 1) {
            terms.push_back(E::variable(var));
        } else {
            terms.push_back(E::pow(E::variable(var), E::number_int(p)));
        }
    }

    if (terms.empty()) return E::number(st.coeff);

    if (st.coeff == one) {
        UExpr acc = std::move(terms.front());
        for (std::size_t i = 1; i < terms.size(); ++i)
            acc = E::mul(std::move(acc), std::move(terms[i]));
        return acc;
    }

    if (st.coeff == neg_one && terms.size() == 1) {
        return E::neg(std::move(terms.front()));
    }

    UExpr first = E::mul(E::number(st.coeff), std::move(terms.front()));
    UExpr acc = std::move(first);
    for (std::size_t i = 1; i < terms.size(); ++i)
        acc = E::mul(std::move(acc), std::move(terms[i]));
    return acc;
}
}  // namespace algebra::detail::simplify
