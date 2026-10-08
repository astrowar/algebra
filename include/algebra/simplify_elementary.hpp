#pragma once
// ── Simplification — elementary-function folds (Phase 5, internal) ───────────
// Context-free folds: single-argument elementary rules (zero/±1/pi-multiple
// values, log/exp inverses, odd/even symmetry, abs rules) and the
// Pythagorean identity sin(u)^2 + cos(u)^2 → 1. Part of the split of the
// former simplify_detail.hpp.
#include <algebra/canonicalize.hpp>
#include <algebra/expr.hpp>
#include <algebra/matching.hpp>
#include <algebra/numeric.hpp>
#include <algebra/simplify_combine.hpp>
#include <algebra/simplify_flatten.hpp>
#include <algebra/simplify_pi.hpp>
#include <algebra/simplify_term.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
// Single-argument elementary-function rules (Phase 5): unconditional,
// domain-preserving folds. Context-dependent rules (sign-dependent abs,
// log/sqrt of products, tan → sin/cos) live in the equality engine's
// elementary pass (elementary.hpp).
template <Numeric N>
std::optional<std::unique_ptr<Expr<N>>> fold_elementary(const Expr<N>& node,
                                                        const Expr<N>& arg) {
    using E = Expr<N>;
    const std::string& name = node.name;

    auto apply1 = [](std::string_view fn, std::unique_ptr<E> a) {
        std::vector<std::unique_ptr<E>> v;
        v.push_back(std::move(a));
        return E::apply(fn, std::move(v));
    };
    auto half_pi = [] { return E::div(E::variable("pi"), E::number(N{2})); };

    // Exact values at 0.
    if (arg.is_number(N{0})) {
        if (name == "sin" || name == "tan" || name == "sinh" || name == "tanh"
            || name == "asin" || name == "atan")
            return E::number(N{0});
        if (name == "cos" || name == "cosh" || name == "exp")
            return E::number(N{1});
        if (name == "acos") return half_pi();
    }
    // Exact values at ±1.
    if (arg.is_number(N{1})) {
        if (name == "log")  return E::number(N{0});
        if (name == "acos") return E::number(N{0});
        if (name == "asin") return half_pi();
    }
    if (arg.is_number(N{-1})) {
        if (name == "acos") return E::variable("pi");
        if (name == "asin") return E::neg(half_pi());
    }
    // log(e) → 1 (e is the reserved constant Variable).
    if (name == "log" && arg.is_var("e")) return E::number(N{1});
    // abs / sign / floor / ceil on exact numbers.
    if (name == "abs" && arg.op == E::Op::Number)
        return E::number(arg.value < N{0} ? -arg.value : arg.value);
    if (name == "sign" && arg.op == E::Op::Number)
        return E::number(arg.value < N{0} ? N{-1}
                            : (arg.value == N{0} ? N{0} : N{1}));
    if ((name == "floor" || name == "ceil") && arg.op == E::Op::Number) {
        if constexpr (std::is_floating_point_v<N>) {
            double d = static_cast<double>(arg.value);
            if (d == std::floor(d)) return E::number(arg.value);
        } else if constexpr (std::same_as<N, Rational>) {
            if (arg.value.denominator() == 1) return E::number(arg.value);
        } else {
            return E::number(arg.value);
        }
    }
    // Exact pi multiples (SF-14): sin(pi/2) → 1, cos(pi) → -1, tan(pi) → 0.
    if (name == "sin" || name == "cos" || name == "tan") {
        if (auto k = match_pi_multiple(arg)) {
            if (name == "sin") {
                if (auto v = sin_pi_multiple(*k)) return E::number(static_cast<N>(*v));
            } else if (name == "cos") {
                if (auto v = cos_pi_multiple(*k)) return E::number(static_cast<N>(*v));
            } else {
                if (auto v = tan_pi_multiple(*k)) return E::number(static_cast<N>(*v));
            }
            return std::nullopt;   // k·pi outside the table: keep as-is
        }
    }
    // log/exp inverses (SF-07/08). exp(log u) → u is a value-level rule;
    // the u > 0 restriction is carried by the original tree's domain.
    if (arg.op == E::Op::Apply && arg.args.size() == 1) {
        if (name == "log" && arg.name == "exp") return arg.args[0]->clone();
        if (name == "exp" && arg.name == "log") return arg.args[0]->clone();
    }
    // Odd / even symmetry (SF-01..03 and hyperbolic analogues).
    if (arg.op == E::Op::Neg) {
        if (name == "sin" || name == "tan" || name == "sinh" || name == "tanh")
            return E::neg(apply1(name, arg.lhs->clone()));
        if (name == "cos" || name == "cosh")
            return apply1(name, arg.lhs->clone());
    }
    // abs rules (SF-11): abs(-u) → abs(u), abs(abs(u)) → abs(u).
    if (name == "abs") {
        if (arg.op == E::Op::Neg)
            return apply1("abs", arg.lhs->clone());
        if (arg.op == E::Op::Apply && arg.name == "abs" && arg.args.size() == 1)
            return apply1("abs", arg.args[0]->clone());
    }
    return std::nullopt;
}

// sin(u)^2 + cos(u)^2 → 1  (and -sin(u)^2 - cos(u)^2 → -1): the two terms must
// carry equal unit coefficients and structurally equal arguments (after
// canonicalize, so sin(x*x)^2 matches sin(x^2)^2). Repeated until stable.
template <Numeric N>
std::unique_ptr<Expr<N>> pythagorean_fold(std::unique_ptr<Expr<N>> node) {
    using E = Expr<N>;
    struct PTerm { int sign; const E* u; };
    auto signed_pow_fn = [](const E& t, const char* fn) -> std::optional<PTerm> {
        int sign = 1;
        const E* p = &t;
        if (p->op == E::Op::Neg) { sign = -1; p = p->lhs.get(); }
        if (p->op != E::Op::Pow || p->rhs->op != E::Op::Number
            || p->rhs->value != N{2})
            return std::nullopt;
        if (p->lhs->op != E::Op::Apply || p->lhs->name != fn
            || p->lhs->args.size() != 1)
            return std::nullopt;
        return PTerm{sign, p->lhs->args[0].get()};
    };

    for (int guard = 0; guard < 64; ++guard) {
        if (node->op != E::Op::Add && node->op != E::Op::Sub) return node;
        std::vector<Term<N>> terms;
        flatten_add(node->clone(), terms);

        auto args_equal = [&](const E* a, const E* b) -> bool {
            auto ca = canonicalize(a->clone());
            auto cb = canonicalize(b->clone());
            return structurally_equal(*ca, *cb);
        };
        std::optional<std::size_t> isin, icos;
        for (std::size_t i = 0; i < terms.size() && !isin; ++i) {
            for (std::size_t j = i + 1; j < terms.size(); ++j) {
                auto si = signed_pow_fn(*terms[i].expr, "sin");
                auto cj = signed_pow_fn(*terms[j].expr, "cos");
                auto ci = signed_pow_fn(*terms[i].expr, "cos");
                auto sj = signed_pow_fn(*terms[j].expr, "sin");
                if (si && cj && si->sign == cj->sign && args_equal(si->u, cj->u)) {
                    isin = i; icos = j; break;
                }
                if (ci && sj && ci->sign == sj->sign && args_equal(ci->u, sj->u)) {
                    isin = j; icos = i; break;
                }
            }
        }
        if (!isin) return node;

        // Rebuild: drop the pair, add sign·1, recombine.
        const int sgn = signed_pow_fn(*terms[*isin].expr, "sin")->sign;
        std::vector<std::unique_ptr<E>> rest;
        rest.reserve(terms.size() - 1);
        for (std::size_t i = 0; i < terms.size(); ++i)
            if (i != *isin && i != *icos) rest.push_back(std::move(terms[i].expr));
        rest.push_back(E::number(sgn == 1 ? N{1} : N{-1}));
        std::unique_ptr<E> acc = std::move(rest.front());
        for (std::size_t i = 1; i < rest.size(); ++i)
            acc = E::add(std::move(acc), std::move(rest[i]));
        node = combine_add_terms(std::move(acc));
    }
    return node;
}


} // namespace detail
} // namespace algebra
