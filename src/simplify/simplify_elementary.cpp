// ── Definitions for <algebra/simplify_elementary.hpp> (compiled once, not per TU)─────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_elementary.hpp>

#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

std::optional<UExpr> fold_elementary(const Expr& node,
                                     const Expr& arg) {
    using E = Expr;
    const std::string& name = node.name();

    auto apply1 = [](std::string_view fn, UExpr a) {
        std::vector<UExpr> v;
        v.push_back(std::move(a));
        return E::apply(fn, std::move(v));
    };
    auto half_pi = [] { return E::div(E::variable("pi"), E::number_int(2)); };

    // Exact values at 0.
    if (arg.is_zero()) {
        if (name == "sin" || name == "tan" || name == "sinh" || name == "tanh"
            || name == "asin" || name == "atan" || name == "asinh" || name == "atanh")
            return E::number_int(0);
        if (name == "cos" || name == "cosh" || name == "exp")
            return E::number_int(1);
        if (name == "acos") return half_pi();
    }
    // Exact values at ±1.
    if (arg.is_one()) {
        if (name == "log" || name == "acosh") return E::number_int(0);
        if (name == "acos") return E::number_int(0);
        if (name == "asin") return half_pi();
    }
    if (arg.is_neg_one()) {
        if (name == "acos") return E::variable("pi");
        if (name == "asin") return E::neg(half_pi());
    }
    // log(e) → 1 (e is the reserved constant Variable).
    if (name == "log" && arg.is_var("e")) return E::number_int(1);
    // abs / sign / floor / ceil on exact numbers.
    if (name == "abs" && arg.op == E::Op::Number)
        return E::number(arg.num() < NumValue{std::int64_t{0}} ? -arg.num() : arg.num());
    if (name == "sign" && arg.op == E::Op::Number)
        return E::number(arg.num() < NumValue{std::int64_t{0}} ? NumValue{std::int64_t{-1}}
                            : (arg.num() == NumValue{std::int64_t{0}}
                                   ? NumValue{std::int64_t{0}}
                                   : NumValue{std::int64_t{1}}));
    if ((name == "floor" || name == "ceil") && arg.op == E::Op::Number) {
        if (arg.num().is_real()) {
            double d = arg.num().d;
            if (d == std::floor(d)) return E::number(arg.num());
        } else if (arg.num().is_rational()) {
            if (arg.num().q.denominator() == 1) return E::number(arg.num());
        } else {
            return E::number(arg.num());
        }
    }
    // Exact pi multiples (SF-14): sin(pi/2) → 1, cos(pi) → -1, tan(pi) → 0.
    if (name == "sin" || name == "cos" || name == "tan") {
        if (auto k = match_pi_multiple(arg)) {
            if (name == "sin") {
                if (auto v = sin_pi_multiple(*k)) return E::number_int(*v);
            } else if (name == "cos") {
                if (auto v = cos_pi_multiple(*k)) return E::number_int(*v);
            } else {
                if (auto v = tan_pi_multiple(*k)) return E::number_int(*v);
            }
            return std::nullopt;   // k·pi outside the table: keep as-is
        }
    }
    // log/exp inverses (SF-07/08). exp(log u) → u is a value-level rule;
    // the u > 0 restriction is carried by the original tree's domain.
    if (arg.op == E::Op::Apply && arg.args().size() == 1) {
        if (name == "log" && arg.name() == "exp") return arg.args()[0]->clone();
        if (name == "exp" && arg.name() == "log") return arg.args()[0]->clone();
    }
    // Odd / even symmetry (SF-01..03 and hyperbolic analogues).
    if (arg.op == E::Op::Neg) {
        if (name == "sin" || name == "tan" || name == "sinh" || name == "tanh"
            || name == "asinh" || name == "atanh")
            return E::neg(apply1(name, arg.lhs->clone()));
        if (name == "cos" || name == "cosh")
            return apply1(name, arg.lhs->clone());
    }
    // abs rules (SF-11): abs(-u) → abs(u), abs(abs(u)) → abs(u).
    if (name == "abs") {
        if (arg.op == E::Op::Neg)
            return apply1("abs", arg.lhs->clone());
        if (arg.op == E::Op::Apply && arg.name() == "abs" && arg.args().size() == 1)
            return apply1("abs", arg.args()[0]->clone());
    }
    return std::nullopt;
}

UExpr pythagorean_fold(UExpr node) {
    using E = Expr;
    struct PTerm { int sign; const E* u; };
    auto signed_pow_fn = [](const E& t, const char* fn) -> std::optional<PTerm> {
        int sign = 1;
        const E* p = &t;
        if (p->op == E::Op::Neg) { sign = -1; p = p->lhs.get(); }
        if (p->op != E::Op::Pow || p->rhs->op != E::Op::Number
            || p->rhs->num() != NumValue{std::int64_t{2}})
            return std::nullopt;
        if (p->lhs->op != E::Op::Apply || p->lhs->name() != fn
            || p->lhs->args().size() != 1)
            return std::nullopt;
        return PTerm{sign, p->lhs->args()[0].get()};
    };
    // Canonicalize-with-cache: repeated pairs across the O(n²) scan (and across
    // guard iterations) ask about the same argument subtree again; skey is an
    // injective structural key, so a hit means the trees are identical.
    std::map<std::string, UExpr> canon_cache;
    auto canon_of = [&](const E* e) -> const UExpr& {
        auto key = skey(*e);
        auto it = canon_cache.find(key);
        if (it != canon_cache.end()) return it->second;
        return canon_cache.emplace(std::move(key), algebra::canonicalize(e->clone())).first->second;
    };
    // Per-term classification computed once per pass: the pair scan below then
    // compares precomputed tags instead of re-deriving name()/arity four times
    // per (i,j) pair.
    struct Classified {
        std::optional<PTerm> sin, cos, sinh, cosh;
    };

    for (int guard = 0; guard < 64; ++guard) {
        if (node->op != E::Op::Add && node->op != E::Op::Sub) return node;
        std::vector<Term> terms;
        flatten_add(node->clone(), terms);

        auto args_equal = [&](const E* a, const E* b) -> bool {
            if (a == b) return true;   // shared node: no canonicalisation needed
            const UExpr& ca = canon_of(a);
            const UExpr& cb = canon_of(b);
            return structurally_equal(*ca, *cb);
        };
        std::vector<Classified> cls(terms.size());
        for (std::size_t i = 0; i < terms.size(); ++i)
            cls[i] = Classified{signed_pow_fn(*terms[i].expr, "sin"),
                                signed_pow_fn(*terms[i].expr, "cos"),
                                signed_pow_fn(*terms[i].expr, "sinh"),
                                signed_pow_fn(*terms[i].expr, "cosh")};
        std::optional<std::size_t> isin, icos;
        int sgn = 1;
        for (std::size_t i = 0; i < terms.size() && !isin; ++i) {
            for (std::size_t j = i + 1; j < terms.size(); ++j) {
                const auto& si = cls[i].sin;
                const auto& cj = cls[j].cos;
                if (si && cj && si->sign == cj->sign && args_equal(si->u, cj->u)) {
                    isin = i; icos = j; sgn = si->sign; break;
                }
                const auto& ci = cls[i].cos;
                const auto& sj = cls[j].sin;
                if (ci && sj && ci->sign == sj->sign && args_equal(ci->u, sj->u)) {
                    isin = j; icos = i; sgn = ci->sign; break;
                }
                const auto& ch_i = cls[i].cosh;
                const auto& sh_j = cls[j].sinh;
                if (ch_i && sh_j && ch_i->sign == -sh_j->sign && args_equal(ch_i->u, sh_j->u)) {
                    isin = i; icos = j; sgn = ch_i->sign; break;
                }
                const auto& sh_i = cls[i].sinh;
                const auto& ch_j = cls[j].cosh;
                if (sh_i && ch_j && ch_j->sign == -sh_i->sign && args_equal(sh_i->u, ch_j->u)) {
                    isin = j; icos = i; sgn = ch_j->sign; break;
                }
            }
        }
        if (!isin) return node;

        // Rebuild: drop the pair, add sgn·1, recombine.
        std::vector<UExpr> rest;
        rest.reserve(terms.size() - 1);
        for (std::size_t i = 0; i < terms.size(); ++i)
            if (i != *isin && i != *icos) rest.push_back(std::move(terms[i].expr));
        rest.push_back(E::number_int(sgn));
        UExpr acc = std::move(rest.front());
        for (std::size_t i = 1; i < rest.size(); ++i)
            acc = E::add(std::move(acc), std::move(rest[i]));
        node = combine_add_terms(std::move(acc));
    }
    return node;
}
}  // namespace algebra::detail::simplify
