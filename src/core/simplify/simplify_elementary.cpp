// ── Definitions for <algebra/simplify_elementary.hpp> ─────────────────────────
// fold_elementary is now a DISPATCHER: funclib::family_of(kind) picks the rule
// family file (src/rules/rules_trig|hyper|explog.cpp), and what remains here are
// the STRUCTURAL predicates — abs/sign/floor/ceil, which are not CAS functions
// and have no registry row by design. pythagorean_fold stays in this TU because
// its identity spans two families (sin²+cos² AND cosh²−sinh²).
#include <algebra/simplify/simplify_elementary.hpp>
#include <algebra/simplify/simplify_flatten.hpp>
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/canonicalize/canonicalize.hpp>

#include <algebra/funclib/funclib.hpp>
#include "core/rules/rules.hpp"

#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {
namespace {

// Canonicalise-with-cache for the O(n²) pair scan: repeated pairs (and repeated
// guard iterations) ask about the same argument subtree again, and `skey` is an
// injective structural key, so a hit means the trees are identical. It was two
// mutually-capturing lambdas (`canon_of` + `args_equal` over `[&]`); as a type with
// a member each, the dependency is the object instead of an invisible capture.
struct CanonCache {
    // Original node -> its canonical form. Lookup is structural (pointer identity
    // first, then a tree comparison): the cache used to key on `skey`, i.e. it spent
    // a string build per lookup to answer a question that is a tree comparison. The
    // set is small — one entry per distinct argument subtree in the expression.
    std::vector<std::pair<const Expr*, UExpr>> entries;

    [[nodiscard]] auto of(const Expr* e) -> const UExpr& {
        for (const auto& [orig, canon] : entries)
            if (orig == e || structurally_equal(*orig, *e))
                return canon;
        entries.emplace_back(e, algebra::canonicalize(e->clone()));
        return entries.back().second;
    }

    [[nodiscard]] auto args_equal(const Expr* a, const Expr* b) -> bool {
        if (a == b) return true;   // shared node: no canonicalisation needed
        return structurally_equal(*of(a), *of(b));
    }
};

}  // namespace


std::optional<UExpr> fold_elementary(const Expr& node,
                                     const Expr& arg) {
    using E = Expr;
    namespace fl = algebra::funclib;
    // Identity dispatch: the node carries a SymbolId, so the kind comes from an
    // integer compare — no std::string of the name, no decode, no memcmp chain.
    const auto k = fl::kind_of(node.sym_id());

    // Family dispatch: each family's knowledge lives in exactly one rules/ TU
    // and every consumer of this dispatch reaches it (see rules.hpp recipe).
    switch (fl::family_of(k)) {
    case fl::Family::Trig:
        if (auto r = rules::trig_fold(node, arg)) return r;
        break;
    case fl::Family::Hyper:
        if (auto r = rules::hyper_fold(node, arg)) return r;
        break;
    case fl::Family::ExpLog:
        if (auto r = rules::explog_fold(node, arg)) return r;
        break;
    case fl::Family::Other:
        break;
    }


    // abs / sign / floor / ceil on exact numbers: registry kinds (H1 promoted them),
    // reached by identity like every other function.
    if (k == fl::Kind::Abs && arg.op == E::Op::Number)
        return E::number(arg.num() < NumValue{std::int64_t{0}} ? -arg.num() : arg.num());
    if (k == fl::Kind::Sign && arg.op == E::Op::Number)
        return E::number(arg.num() < NumValue{std::int64_t{0}} ? NumValue{std::int64_t{-1}}
                            : (arg.num() == NumValue{std::int64_t{0}}
                                   ? NumValue{std::int64_t{0}}
                                   : NumValue{std::int64_t{1}}));
    if ((k == fl::Kind::Floor || k == fl::Kind::Ceil) && arg.op == E::Op::Number) {
        if (arg.num().is_real()) {
            double d = arg.num().d;
            if (d == std::floor(d)) return E::number(arg.num());
        } else if (arg.num().is_rational()) {
            if (arg.num().q.denominator() == 1) return E::number(arg.num());
        } else {
            return E::number(arg.num());
        }
    }
    // abs rules (SF-11): abs(-u) → abs(u), abs(abs(u)) → abs(u).
    if (k == fl::Kind::Abs) {
        if (arg.op == E::Op::Neg)
            return E::app1(fl::name_of(fl::Kind::Abs), arg.lhs->clone());
        if (fl::is_call(arg, fl::Kind::Abs) && arg.args().size() == 1)
            return E::app1(fl::name_of(fl::Kind::Abs), arg.args()[0]->clone());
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
        if (p->lhs->op != E::Op::Apply || fl::kind_of(p->lhs->sym_id()) != fn
            || p->lhs->args().size() != 1)
            return std::nullopt;
        return PTerm{sign, p->lhs->args()[0].get()};
    };
    // Canonicalize-with-cache: repeated pairs across the O(n²) scan (and across
    // guard iterations) ask about the same argument subtree again; skey is an
    // injective structural key, so a hit means the trees are identical.
    CanonCache canon;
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
                if (si && cj && si->sign == cj->sign && canon.args_equal(si->u, cj->u)) {
                    isin = i; icos = j; sgn = si->sign; break;
                }
                const auto& ci = cls[i].cos;
                const auto& sj = cls[j].sin;
                if (ci && sj && ci->sign == sj->sign && canon.args_equal(ci->u, sj->u)) {
                    isin = j; icos = i; sgn = ci->sign; break;
                }
                const auto& ch_i = cls[i].cosh;
                const auto& sh_j = cls[j].sinh;
                if (ch_i && sh_j && ch_i->sign == -sh_j->sign && canon.args_equal(ch_i->u, sh_j->u)) {
                    isin = i; icos = j; sgn = ch_i->sign; break;
                }
                const auto& sh_i = cls[i].sinh;
                const auto& ch_j = cls[j].cosh;
                if (sh_i && ch_j && ch_j->sign == -sh_i->sign && canon.args_equal(sh_i->u, ch_j->u)) {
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