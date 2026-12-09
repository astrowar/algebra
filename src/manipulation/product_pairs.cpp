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
    std::vector<std::string> leaves;
    std::vector<const Expr*> stack{&e};
    while (!stack.empty()) {
        const Expr* p = stack.back();
        stack.pop_back();
        if (p->op == Expr::Op::Mul && p->lhs && p->rhs) {
            stack.push_back(p->lhs.get());
            stack.push_back(p->rhs.get());
        } else {
            leaves.push_back(p->print());
        }
    }
    std::sort(leaves.begin(), leaves.end());
    std::string key;
    for (auto& l : leaves) {
        key += l;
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

struct EnumResult {
    std::vector<ProductPair> pairs;
    bool truncated = false;
};

// All splits of the bag into two non-empty sides, each rebuilt as a fraction
// and verified by re-multiplying. Unit sides and bare reciprocals never surface.
EnumResult enumerate(const Bag& bag, const std::string& target, const std::string& target_key,
                     std::set<std::string>& seen) {
    EnumResult out;
    if (bag.empty())
        return out;

    const size_t n = bag.size();
    long long combos = 1;
    for (const auto& fct : bag)
        combos *= (fct.count + 1);
    combos -= 2; // exclude all-zero and all-max (empty sides)
    if (combos <= 0)
        return out; // single atomic factor: nothing to split

    std::vector<int> sel(n, 0);
    for (long long code = 0; code < combos; ++code) {
        if (static_cast<int>(out.pairs.size()) >= kMaxPairs) {
            out.truncated = true;
            break;
        }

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
        out.pairs.push_back(ProductPair{std::move(g), std::move(h), true});
    }
    return out;
}

} // namespace

auto product_pairs(const Expr& f) -> std::vector<ProductPair> {
    std::vector<ProductPair> out;

    // Honest depth guard: too deep means no structural pass at all, not a crash.
    // Empty result rather than fabricated pairs.
    if (f.too_deep())
        return out;

    std::set<std::string> seen;
    // One simplified/normalised target per run; every candidate is re-multiplied
    // and compared against it.
    const auto target = squash(together(simplify(UExpr(f.clone())))->print());
    const auto target_key = flat_mul_key(f);

    const auto run_pass = [&](UExpr source) {
        if (!source)
            return;
        Bag bag;
        collect(*source, bag, /*neg=*/false);
        for (auto& p : enumerate(bag, target, target_key, seen).pairs)
            out.push_back(std::move(p));
    };

    // Pass 1: f's own multiplicative structure.
    run_pass(f.clone());

    // Pass 2: algebraic factoring can expose splits the raw shape hides
    // (x^2-1 -> (x-1)(x+1)), when factor() changes the tree.
    {
        FactorResult fr = factor(UExpr(f.clone()));
        if (fr.changed && fr.factored)
            run_pass(std::move(fr.factored));
    }

    // Pass 3: common-monomial extraction per free variable (x^3+x -> x*(x^2+1)).
    // factor() does not reach that shape; factor_terms is exactly this GCD.
    for (const auto& var : f.free_variables()) {
        auto ft = factor_terms(UExpr(f.clone()), var);
        if (ft && squash(ft->print()) != target)
            run_pass(std::move(ft));
    }

    // Final dedup by unordered printed keys. No trivial pairs and no reciprocal
    // wraps close the list: 1*f and h*(1/k) assert nothing; an expression with
    // no non-trivial split legitimately yields an empty list.
    std::set<std::string> final_seen;
    std::vector<ProductPair> deduped;
    for (auto& p : out) {
        if (final_seen.insert(pair_key(p.g, p.h)).second)
            deduped.push_back(std::move(p));
    }
    return deduped;
}

auto only_product_pair(const Expr& f) -> std::optional<ProductPair> {
    const auto pairs = product_pairs(f);
    if (pairs.size() != 1)
        return std::nullopt; // zero: nothing to decompose; many: real ambiguity
    ProductPair answer{pairs[0].g->clone(), pairs[0].h->clone(), true};
    return answer;
}

} // namespace algebra