// ── Definitions for <algebra/simplify_elementary.hpp> (compiled once, not per TU)─────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_elementary.hpp>

#include <algebra/funclib/funclib.hpp>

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
    namespace fl = algebra::funclib;
    const std::string& name = node.name();
    const auto k = fl::kind_of(name);

    auto apply1 = [](std::string_view fn, UExpr a) {
        std::vector<UExpr> v;
        v.push_back(std::move(a));
        return E::apply(fn, std::move(v));
    };
    auto half_pi = [] { return E::div(E::variable("pi"), E::number_int(2)); };

    // Exact values at 0. The zero set is the ODD registry kinds minus the poles
    // (cot/csc blow up at 0): enumerated explicitly, never derived from parity —
    // parity is knowledge, licence comes from the rule.
    if (arg.is_zero()) {
        switch (k) {
        case fl::Kind::Sin: case fl::Kind::Tan: case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asin: case fl::Kind::Atan: case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::number_int(0);
        case fl::Kind::Cos: case fl::Kind::Cosh: case fl::Kind::Exp:
            return E::number_int(1);
        case fl::Kind::Acos: return half_pi();
        default: break;
        }
    }
    // Exact values at ±1.
    if (arg.is_one()) {
        switch (k) {
        case fl::Kind::Log: case fl::Kind::Acosh: case fl::Kind::Acos:
            return E::number_int(0);
        case fl::Kind::Asin: return half_pi();
        default: break;
        }
    }
    if (arg.is_neg_one()) {
        switch (k) {
        case fl::Kind::Acos: return E::variable("pi");
        case fl::Kind::Asin: return E::neg(half_pi());
        default: break;
        }
    }
    // log(e) → 1 (e is the reserved constant Variable).
    if (k == fl::Kind::Log && arg.is_var("e")) return E::number_int(1);
    // abs / sign / floor / ceil on exact numbers. These four are NOT in the
    // function registry (no Kind row): structural predicates, not CAS functions.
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
    if (k == fl::Kind::Sin || k == fl::Kind::Cos || k == fl::Kind::Tan) {
        if (auto m = match_pi_multiple(arg)) {
            std::optional<std::int64_t> v;
            if (k == fl::Kind::Sin)      v = sin_pi_multiple(*m);
            else if (k == fl::Kind::Cos) v = cos_pi_multiple(*m);
            else                         v = tan_pi_multiple(*m);
            if (v) return E::number_int(*v);
            return std::nullopt;   // k·pi outside the table: keep as-is
        }
    }
    // log/exp inverses (SF-07/08). exp(log u) → u is a value-level rule;
    // the u > 0 restriction is carried by the original tree's domain.
    if (arg.op == E::Op::Apply && arg.args().size() == 1) {
        const auto inner_k = fl::kind_of(arg.name());
        if (k == fl::Kind::Log && inner_k == fl::Kind::Exp) return arg.args()[0]->clone();
        if (k == fl::Kind::Exp && inner_k == fl::Kind::Log) return arg.args()[0]->clone();
    }
    // Odd / even symmetry (SF-01..03 and hyperbolic analogues). The odd set is
    // deliberately the registry parity MINUS asin/atan: their reflection rules
    // are domain-restricted and pinned unchanged by the suite — subsets win.
    if (arg.op == E::Op::Neg) {
        switch (k) {
        case fl::Kind::Sin: case fl::Kind::Tan:
        case fl::Kind::Sinh: case fl::Kind::Tanh:
        case fl::Kind::Asinh: case fl::Kind::Atanh:
            return E::neg(apply1(name, arg.lhs->clone()));
        case fl::Kind::Cos: case fl::Kind::Cosh:
            return apply1(name, arg.lhs->clone());
        default: break;
        }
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
    namespace fl = algebra::funclib;
    struct PTerm { int sign; const E* u; };
    auto signed_pow_fn = [](const E& t, fl::Kind fn) -> std::optional<PTerm> {
        int sign = 1;
        const E* p = &t;
        if (p->op == E::Op::Neg) { sign = -1; p = p->lhs.get(); }
        if (p->op != E::Op::Pow || p->rhs->op != E::Op::Number
            || p->rhs->num() != NumValue{std::int64_t{2}})
            return std::nullopt;
        if (p->lhs->op != E::Op::Apply || fl::kind_of(p->lhs->name()) != fn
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
            cls[i] = Classified{signed_pow_fn(*terms[i].expr, fl::Kind::Sin),
                                signed_pow_fn(*terms[i].expr, fl::Kind::Cos),
                                signed_pow_fn(*terms[i].expr, fl::Kind::Sinh),
                                signed_pow_fn(*terms[i].expr, fl::Kind::Cosh)};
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
