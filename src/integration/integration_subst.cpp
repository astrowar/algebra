// ── Symbolic integration: exact proportionality core ─────────────────────────
// The reusable discovery primitive of the derivative-substitution family.
//
//   exact_proportional(A, B, lim)
//       Does A equal c*B for an exact rational constant c? Discovered by
//       atomizing the shared functional subexpressions of A and B and asking,
//       in the polynomial layer, whether the ratio A/B is a rational constant.
//       This is strictly stronger than a simplify(A/B)-is-numeric test: it
//       handles negative constants, exact rational constants and arbitrary
//       association/commutation of the arithmetic factors, and it never divides
//       by a derivative (so zeros of g' are not excluded).
//
// The generalized substitution driver and its kernel table live in
// integration_subst_kernels.cpp.
#include "integration/integration_detail.hpp"

#include <algebra/matching/matching.hpp>
#include <algebra/core/key_list.hpp>   // um corpo de sort para a biblioteca inteira
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational_extract.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace integration {

using E = Expr;

// ── Fresh-symbol facility ─────────────────────────────────────────────────────
// Temporary atom names must not collide with a free variable of the input, or a
// distinct monomial basis would merge with a real one. A control character in
// the prefix makes an ordinary name impossible; the set-membership guard makes
// it exact.
auto fresh_atom_name(const std::set<std::string>& taken, int& counter)
    -> std::string {
    for (;;) {
        auto name = std::string{"\x01atm"} + std::to_string(counter++);
        if (!taken.count(name)) return name;
    }
}

// AC-canonical structural key over an opaque subexpression. Addition and
// multiplication are flattened and their (sub)terms sorted by key, so
// 1+x^2 and x^2+1 map to the same atom; subtraction and division stay ordered.
// Two occurrences of the same functional expression get the same key while
// distinct ones do not; a canonical string (not a hash) avoids collisions.
auto opaque_key(const E& e) -> std::string {
    auto key = [](const auto& self, const E& n) -> std::string {
        std::string out;
        switch (n.op) {
            case E::Op::Number:   out += "#"; out += std::to_string(n.num().to_rational().numerator());
                                         out += '/'; out += std::to_string(n.num().to_rational().denominator()); break;
            case E::Op::Variable: out += "v"; out += n.name(); break;
            case E::Op::Neg:      out += "N"; out += self(self, *n.lhs); break;
            case E::Op::Add: {
                // Flatten nested Adds into a multiset of term keys, sorted.
                detail::KeyList terms;
                auto gather = [&](const auto& gs, const E& t) -> void {
                    if (t.op == E::Op::Add) { gs(gs, *t.lhs); gs(gs, *t.rhs); }
                    else terms.add(self(self, t));
                };
                gather(gather, n);
                terms.sort_asc();
                out += "A[";
                for (std::size_t i = 0; i < terms.size(); ++i) { out += std::string(terms.at(i)); out += ";"; }
                out += "]"; break;
            }
            case E::Op::Sub:      out += "(S "; out += self(self, *n.lhs);
                                         out += " "; out += self(self, *n.rhs); out += ")"; break;
            case E::Op::Mul: {
                detail::KeyList factors;
                auto gather = [&](const auto& gs, const E& t) -> void {
                    if (t.op == E::Op::Mul) { gs(gs, *t.lhs); gs(gs, *t.rhs); }
                    else factors.add(self(self, t));
                };
                gather(gather, n);
                factors.sort_asc();
                out += "M[";
                for (std::size_t i = 0; i < factors.size(); ++i) { out += std::string(factors.at(i)); out += ";"; }
                out += "]"; break;
            }
            case E::Op::Div:      out += "(D "; out += self(self, *n.lhs);
                                         out += " "; out += self(self, *n.rhs); out += ")"; break;
            case E::Op::Pow:      out += "P("; out += self(self, *n.lhs);
                                         out += " "; out += self(self, *n.rhs); out += ")"; break;
            case E::Op::Apply:    out += "@"; out += n.name(); out += "[";
                                         for (const auto& a : n.args()) {
                                             out += self(self, *a); out += ";";
                                         }
                                         out += "]"; break;
        }
        return out;
    };
    return key(key, e);
}

// Atomize one tree. Every opaque subexpression is collapsed to a fresh leaf
// symbol, consistently across the shared registry; transparent arithmetic is
// rebuilt verbatim so it still flows into the rational-form extraction.
auto atomize_tree(const E& e, std::map<std::string, std::string>& reg,
                 std::set<std::string>& taken) -> UExpr {
    const auto opaque = [&e]() -> bool {
        switch (e.op) {
            case E::Op::Apply: return true;
            case E::Op::Pow:
                return e.rhs && !(is_int_number(*e.rhs).has_value());
            default: return false;
        }
    };
    if (opaque()) {
        auto key = opaque_key(e);
        auto it = reg.find(key);
        if (it == reg.end()) {
            int counter = 0;
            auto name = fresh_atom_name(taken, counter);
            taken.insert(name); // keep the next fresh name distinct from this one
            reg.emplace(key, name);
            return E::variable(name);
        }
        return E::variable(it->second);
    }
    switch (e.op) {
        case E::Op::Number:   return E::number(e.num());
        case E::Op::Variable: return E::variable(e.name());
        case E::Op::Neg:
            return E::neg(atomize_tree(*e.lhs, reg, taken));
        case E::Op::Add:
            return E::add(atomize_tree(*e.lhs, reg, taken),
                           atomize_tree(*e.rhs, reg, taken));
        case E::Op::Sub:
            return E::sub(atomize_tree(*e.lhs, reg, taken),
                           atomize_tree(*e.rhs, reg, taken));
        case E::Op::Mul:
            return E::mul(atomize_tree(*e.lhs, reg, taken),
                           atomize_tree(*e.rhs, reg, taken));
        case E::Op::Div:
            return E::div(atomize_tree(*e.lhs, reg, taken),
                           atomize_tree(*e.rhs, reg, taken));
        case E::Op::Pow:
            return E::pow(atomize_tree(*e.lhs, reg, taken),
                           atomize_tree(*e.rhs, reg, taken));
        case E::Op::Apply: return E::variable(e.name()); // unreachable; guarded above
    }
    return E::number_int(0);
}

// ── exact_proportional ────────────────────────────────────────────────────────
// Returns c when A = c*B holds over the shared atom space (c an exact rational,
// hence independent of every variable), and nullopt otherwise. A failed
// extraction is a genuine "not a rational multiple here", never a zero.
auto exact_proportional(const E& A, const E& B,
                        PolyLimits lim)
    -> std::optional<Rational> {
    // Cheap, exact shortcuts first: preserve the fast path the old ratio used.
    if (algebra::structurally_equal(A, B)) return Rational{1};
    if (algebra::structurally_equal(A, *E::neg(UExpr(B.clone()))))
        return Rational{-1};

    std::set<std::string> taken;
    {
        auto collect = [](const auto& self, const E& n)
            -> std::set<std::string> {
            std::set<std::string> s;
            if (n.op == E::Op::Variable) s.insert(std::string(n.name()));
            if (n.lhs) for (auto& v : self(self, *n.lhs)) s.insert(v);
            if (n.rhs) for (auto& v : self(self, *n.rhs)) s.insert(v);
            for (const auto& a : n.args())
                for (auto& v : self(self, *a)) s.insert(v);
            return s;
        };
        for (auto& v : collect(collect, A)) taken.insert(v);
        for (auto& v : collect(collect, B)) taken.insert(v);
    }

    std::map<std::string, std::string> reg;
    auto aA = atomize_tree(A, reg, taken);
    auto aB = atomize_tree(B, reg, taken);

    rational::RationalForm fA = rational::RationalForm::zero(),
                             fB = rational::RationalForm::zero();
    if (!rational::try_to_rational_form(*aA, fA, lim)
        || !rational::try_to_rational_form(*aB, fB, lim))
        return std::nullopt;

    using CM = polynomial::CoefficientMap;
    // A/B = (fA.num * fB.den) / (fA.den * fB.num).  A = c*B  <=>  P = c*Q where
    // P = fA.num*fB.den and Q = fA.den*fB.num.  (Q empty means B is zero: not a
    // valid ratio.)
    auto P = polynomial::mul_map(fA.num, fB.den);
    auto Q = polynomial::mul_map(fA.den, fB.num);
    if (!P || !Q || Q->empty()) return std::nullopt;

    // Candidate c from the least monomial of Q, then verify P == c*Q in full.
    Rational c{0};
    bool have = false;
    for (const auto& [mon, cq] : *Q) {
        auto pit = P->find(mon);
        if (pit == P->end()) return std::nullopt;
        if (cq == Rational{0}) return std::nullopt;
        auto r = pit->second / cq;
        if (!have) { c = r; have = true; }
        else if (r != c) return std::nullopt;
    }
    if (!have) return std::nullopt;
    CM scaled;
    for (const auto& [mon, cq] : *Q)
        if (!polynomial::add_term(scaled, mon, c * cq)) return std::nullopt;
    if (scaled != *P) return std::nullopt;
    return c;
}

} // namespace integration
} // namespace detail
} // namespace algebra
