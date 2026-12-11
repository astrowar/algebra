// ── Product-pair decomposition ────────────────────────────────────────────────
// The positioned-bag model: every factor carries a position — numerator or
// denominator — extracted from the tree's multiplicative structure:
//   Mul(a,b): both operands keep the position;
//   Div(n,d): n is numerator-position, d denominator-position;
//   Neg(a):   -1 joins as a numerator factor, a keeps the position;
//   Pow(b,k): k >= 2 places b with count k; k <= -2 flips the position;
//   otherwise the node is an atomic factor.
// Every split of the multiplicities into two non-empty sides yields one pair;
// each side is REBUILT AS A FRACTION (Expr::div), never as a product wrapped in
// a reciprocal — h = 1/(x²+1) printing as "(1 / (x²+1))" next to the numerator
// product is redundant noise, the consumer wants "x/(x²+1)", not "x·(1/(x²+1))".
// Sides that come out as the unit 1 or as a bare reciprocal (no numerator factor
// at all) carry no decomposition information and are dropped — an irreducible
// fraction with no splittable factors honestly yields an empty list.
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/core/key_list.hpp>   // um corpo de sort para a biblioteca inteira

#include <algebra/manipulation/factor.hpp>
#include <algebra/manipulation/factor_terms.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/simplify/simplify.hpp>

#include <algorithm>
#include <set>
#include <string>

namespace algebra {

namespace {

// One distinct factor of the bag: base, multiplicity, and which side of the
// fraction line it sits on. The same base may appear in both positions
// (x/(x*y) keeps two entries); they split independently.
struct BagFactor {
    UExpr base; // owned
    int count = 1;
    bool neg = false; // true: denominator position
};

using Bag = std::vector<BagFactor>;

auto squash(std::string s) -> std::string {
    s.erase(std::remove(s.begin(), s.end(), ' '), s.end());
    return s;
}

void add_factor(Bag& bag, UExpr base, int count, bool neg) {
    const auto key = base->print();
    for (auto& f : bag) {
        if (f.base->print() == key && f.neg == neg) {
            f.count += count;
            return;
        }
    }
    bag.push_back(BagFactor{std::move(base), count, neg});
}

// Recursive collector over the multiplicative structure. Inputs deeper than the
// transform ceiling are refused upstream, so this recursion stays bounded like
// every other tree walk in the library.
void collect(const Expr& e, Bag& bag, bool neg) {
    switch (e.op) {
    case Expr::Op::Mul:
        collect(*e.lhs, bag, neg);
        collect(*e.rhs, bag, neg);
        break;
    case Expr::Op::Neg:
        add_factor(bag, Expr::number_int(-1), 1, false);
        collect(*e.lhs, bag, neg);
        break;
    case Expr::Op::Div:
        collect(*e.lhs, bag, false); // numerator position
        collect(*e.rhs, bag, true);  // denominator position
        break;
    case Expr::Op::Pow: {
        const auto n =
            (e.rhs && e.rhs->op == Expr::Op::Number) ? e.rhs->num().as_int() : std::nullopt;
        if (n && *n >= 2) {
            add_factor(bag, e.lhs->clone(), static_cast<int>(*n), neg);
        } else if (n && *n <= -2) {
            add_factor(bag, e.lhs->clone(), static_cast<int>(-*n), !neg);
        } else {
            add_factor(bag, e.clone(), 1, neg); // x, x^(1/2), x^y: atomic
        }
        break;
    }
    default: // Number, Variable, Add, Sub, Apply: atomic factors
        add_factor(bag, e.clone(), 1, neg);
        break;
    }
}

// Builds one side: product of the selected copies, folded over the fraction
// line. Returns nullptr together with num_used=false when the side ended up
// with no numerator factor — a bare reciprocal, which we never emit.
auto build_side(const Bag& bag, const std::vector<int>& sel, bool& num_used) -> UExpr {
    UExpr num_acc, den_acc;
    num_used = false;
    for (size_t i = 0; i < bag.size(); ++i) {
        if (sel[i] <= 0)
            continue;
        UExpr term = (sel[i] == 1) ? bag[i].base->clone()
                                   : Expr::pow(bag[i].base->clone(), Expr::number_int(sel[i]));
        if (bag[i].neg) {
            den_acc = den_acc ? Expr::mul(std::move(den_acc), std::move(term)) : std::move(term);
        } else {
            num_used = true;
            num_acc = num_acc ? Expr::mul(std::move(num_acc), std::move(term)) : std::move(term);
        }
    }
    if (!num_used)
        return nullptr; // bare reciprocal: redundant, never emitted
    if (!den_acc)
        return num_acc;
    return Expr::div(std::move(num_acc), std::move(den_acc));
}

// Unordered printed key: g*h deduplicates against h*g (commutativity) and
// against pairs already emitted by the earlier passes.
auto pair_key(const UExpr& g, const UExpr& h) -> std::string {
    const auto pg = g->print();
    const auto ph = h->print();
    return pg < ph ? pg + "||" + ph : ph + "||" + pg;
}

// Flatten-and-sort key over the multiplication tree: every Mul collapses into
// its leaves and the FULL list is sorted, so (cos·2)·x and cos·(2·x) share one
// key. (Merging pairwise-sorted halves is NOT associative — ((a|b)|c) and
// (a|(b|c)) diverge — so the sort must be global.) Textual normalisation alone
// keeps parenthesisation, which makes structurally identical products compare
// unequal; this key fixes exactly that hole.
auto flat_mul_key(const Expr& e) -> std::string {
    detail::KeyList leaves;                 // um corpo de sort para a biblioteca
    std::vector<const Expr*> stack{&e};
    while (!stack.empty()) {
        const Expr* p = stack.back();
        stack.pop_back();
        if (p->op == Expr::Op::Mul && p->lhs && p->rhs) {
            stack.push_back(p->lhs.get());
            stack.push_back(p->rhs.get());
        } else {
            leaves.add(p->print());
        }
    }
    leaves.sort_asc();
    std::string key;
    for (std::size_t i = 0; i < leaves.size(); ++i) {
        key += std::string(leaves.at(i));
        key += "|";
    }
    return key;
}

// Verification oracle, two normalisations of the re-multiplied product:
//   1. the flattened multiplication key — associative/order-insensitive, catches
//      parenthesisation drift ((cos·2)·x vs cos·(2·x));
//   2. together∘simplify printed form — catches semantic rewrites the plain key
//      cannot see (x·(x²+1) versus its expanded f), and puts fraction products
//      into single-fraction form.
// A pair verifies when EITHER matches the corresponding target form of f.
// Unit sides are rejected here too: multiplying by the multiplicative identity
// asserts nothing about the shape of f, so those pairs never surface.
auto verifies(const UExpr& g, const UExpr& h, const std::string& target,
              const std::string& target_key) -> bool {
    if (squash(g->print()) == "1" || squash(h->print()) == "1")
        return false;
    auto prod = Expr::mul(g->clone(), h->clone());
    if (flat_mul_key(*prod) == target_key)
        return true;
    auto norm = together(simplify(UExpr(prod->clone())));
    return norm && squash(norm->print()) == target;
}

// Coroutine form of the enumeration: same order, same per-pass cap, same
// seen-set dedup -- but every verified pair is yielded the moment it survives,
// so a consumer that stops early never pays for the combos after it. (The old
// internal `truncated` flag never crossed the public boundary, so the stream
// simply ends at the cap like any other exhaustion.)
auto enumerate_gen(const Bag& bag, const std::string& target, const std::string& target_key,
                   std::set<std::string>& seen) -> lazy::generator<ProductPair> {
    if (bag.empty())
        co_return;

    const size_t n = bag.size();
    long long combos = 1;
    for (const auto& fct : bag)
        combos *= (fct.count + 1);
    combos -= 2; // exclude all-zero and all-max (empty sides)
    if (combos <= 0)
        co_return; // single atomic factor: nothing to split

    std::vector<int> sel(n, 0);
    int produced = 0;
    for (long long code = 0; code < combos; ++code) {
        if (produced >= kMaxPairs)
            co_return;   // per-pass cap: only earlier pairs survive

        long long rest = code;
        bool empty_g = true, empty_h = true;
        for (size_t i = 0; i < n; ++i) {
            sel[i] = static_cast<int>(rest % (bag[i].count + 1));
            rest /= (bag[i].count + 1);
            if (sel[i] > 0)
                empty_g = false;
            if (sel[i] < bag[i].count)
                empty_h = false;
        }
        if (empty_g || empty_h)
            continue;

        std::vector<int> comp(n);
        for (size_t i = 0; i < n; ++i)
            comp[i] = bag[i].count - sel[i];

        bool g_num = false, h_num = false;
        auto g = build_side(bag, sel, g_num);
        auto h = build_side(bag, comp, h_num);
        // A side without numerator factors is a bare reciprocal (the 1/(1/h)
        // redundancy): neither side may be one.
        if (!g || !h)
            continue;

        const auto key = pair_key(g, h);
        if (!seen.insert(key).second)
            continue;

        // Unit sides are dropped without surfacing (verifies rejects them); the
        // seen-slot stays consumed so no later pass can re-emit the duplicate.
        if (!verifies(g, h, target, target_key))
            continue;
        co_yield ProductPair{std::move(g), std::move(h), true};
        ++produced;
    }
}

// One pass as its own coroutine: collect the multiplicative bag, then stream
// the enumerated pairs. Passing the source BY VALUE keeps ownership honest
// across suspension points.
auto pass_pairs(UExpr source, const std::string& target, const std::string& target_key,
                std::set<std::string>& seen) -> lazy::generator<ProductPair> {
    if (!source)
        co_return;
    Bag bag;
    collect(*source, bag, /*neg=*/false);
    for (auto&& p : enumerate_gen(bag, target, target_key, seen))
        co_yield std::move(p);
}

} // namespace

auto product_pairs(const Expr& f) -> lazy::generator<ProductPair> {
    // Honest depth guard: too deep means no structural pass at all, not a crash.
    // Empty stream rather than fabricated pairs.
    if (expr_too_deep(f))
        co_return;

    std::set<std::string> seen;
    // One simplified/normalised target per run; every candidate is re-multiplied
    // and compared against it.
    const auto target = squash(together(simplify(UExpr(f.clone())))->print());
    const auto target_key = flat_mul_key(f);
    std::set<std::string> final_seen;   // first occurrence per printed key wins

    // Cross-pass dedup happens AT YIELD TIME: first occurrence wins with the
    // same order the old collect-all-then-dedup produced, but the consumer sees
    // pairs before later passes run -- and skips those passes entirely when it
    // stops early. No trivial pairs and no reciprocal wraps ever surface:
    // 1*f and h*(1/k) assert nothing; an expression with no non-trivial split
    // legitimately yields an empty stream.

    // Pass 1: f's own multiplicative structure.
    for (auto&& p : pass_pairs(UExpr(f.clone()), target, target_key, seen))
        if (final_seen.insert(pair_key(p.g, p.h)).second)
            co_yield std::move(p);

    // Pass 2: algebraic factoring can expose splits the raw shape hides
    // (x^2-1 -> (x-1)(x+1)), when factor() changes the tree.
    {
        FactorResult fr = factor(UExpr(f.clone()));
        if (fr.changed && fr.factored)
            for (auto&& p : pass_pairs(std::move(fr.factored), target, target_key, seen))
                if (final_seen.insert(pair_key(p.g, p.h)).second)
                    co_yield std::move(p);
    }

    // Pass 3: common-monomial extraction per free variable (x^3+x -> x*(x^2+1)).
    // factor() does not reach that shape; factor_terms is exactly this GCD.
    for (const auto& var : expr_free_variable_names(f)) {   // factor_terms recebe NOME
        auto ft = factor_terms(UExpr(f.clone()), var);
        if (ft && squash(ft->print()) != target)
            for (auto&& p : pass_pairs(std::move(ft), target, target_key, seen))
                if (final_seen.insert(pair_key(p.g, p.h)).second)
                    co_yield std::move(p);
    }
}

auto collect_product_pairs(const Expr& f) -> std::vector<ProductPair> {
    std::vector<ProductPair> out;
    for (auto&& p : product_pairs(f))
        out.push_back(std::move(p));
    return out;
}

auto only_product_pair(const Expr& f) -> std::optional<ProductPair> {
    std::optional<ProductPair> first;
    for (auto&& p : product_pairs(f)) {
        if (!first) {
            first = ProductPair{p.g->clone(), p.h->clone(), true};
            continue;
        }
        return std::nullopt; // second pair surfaced: genuine ambiguity -- stop here
    }
    return first; // zero pairs (nothing to decompose) or exactly one
}

} // namespace algebra