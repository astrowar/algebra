#pragma once
// ── Condition trees (Phase 7) ──────────────────────────────────────────────────
// A Condition is the logical layer above Expr: boolean atoms (comparisons
// between two Expr trees) combined with And / Or / Not, plus the True /
// False constants. This is what parse_condition() produces and what
// solve_systems() consumes (see <algebra/systems.hpp>).
//
// The arithmetic layer is untouched: atoms wrap Expr trees (owned), so the
// whole existing pipeline (parser, simplify, canonicalize, matching,
// evaluate) keeps working on the atom sides unchanged.
//
// Grammar (see <algebra/parser.hpp> for the full precedence table):
//   boolean      = and-chain ( '||' and-chain )*
//   and          = comparison ( '&&' comparison )*
//   comparison   = '!' comparison | expr (cmp-op expr)? | True | False
//   cmp-op       = '==' | '!=' | '<' | '<=' | '>' | '>='
// WL-compatible precedence: comparisons bind tighter than '&&', '&&' tighter
// than '||', prefix '!' tighter than '&&' but looser than comparisons, so
// `!a == b && c` parses as And(Not(Eq(a, b)), c).
//
// Split per concern (each header ≤ 200 lines):
//   condition.hpp         this file: type + factories + free_variables
//   condition_detail.hpp  NNF, negation, evaluation, printing

#include <algebra/expr.hpp>

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

class Condition {
public:
    enum class Op { True, False, Not, And, Or, Eq, Ne, Lt, Le, Gt, Ge };

    Op op = Op::True;
    // Atoms (Eq/Ne/Lt/Le/Gt/Ge): the compared Expr trees.
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
    // Not: the negated sub-condition.
    std::unique_ptr<Condition> sub;
    // And / Or: the disjuncts / conjuncts (2..n).
    std::vector<std::unique_ptr<Condition>> children;

    Condition() = default;
    Condition(Condition&&) noexcept = default;
    Condition& operator=(Condition&&) noexcept = default;
    Condition(const Condition&) = delete;
    Condition& operator=(const Condition&) = delete;

    // ── Factories ──────────────────────────────────────────────────────────

    [[nodiscard]] static auto true_c() -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = Op::True;
        return c;
    }
    [[nodiscard]] static auto false_c() -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = Op::False;
        return c;
    }
    // 'not'/'and'/'or' are alternative tokens (keywords) in common compilers,
    // so the negation / connective factories are suffixed like true_c/false_c.
    [[nodiscard]] static auto not_c(std::unique_ptr<Condition> s) -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op  = Op::Not;
        c->sub = std::move(s);
        return c;
    }
    [[nodiscard]] static auto and_c(std::unique_ptr<Condition> a,
                                   std::unique_ptr<Condition> b) -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = Op::And;
        c->children.push_back(std::move(a));
        c->children.push_back(std::move(b));
        return c;
    }
    [[nodiscard]] static auto or_c(std::unique_ptr<Condition> a,
                                  std::unique_ptr<Condition> b) -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = Op::Or;
        c->children.push_back(std::move(a));
        c->children.push_back(std::move(b));
        return c;
    }
    // Variadic connective; nested same-kind connectives are flattened.
    [[nodiscard]] static auto connective(Op k,
                                         std::vector<std::unique_ptr<Condition>> cs)
        -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = k;
        for (auto& child : cs) {
            if (child->op == k)
                for (auto& g : child->children) c->children.push_back(std::move(g));
            else
                c->children.push_back(std::move(child));
        }
        return c;
    }
    // Comparison atom: cmp(lhs, rhs).
    [[nodiscard]] static auto atom(Op cmp, std::unique_ptr<Expr> l,
                                   std::unique_ptr<Expr> r) -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op  = cmp;
        c->lhs = std::move(l);
        c->rhs = std::move(r);
        return c;
    }
    [[nodiscard]] static auto eq(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Eq, std::move(l), std::move(r)); }
    [[nodiscard]] static auto ne(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Ne, std::move(l), std::move(r)); }
    [[nodiscard]] static auto lt(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Lt, std::move(l), std::move(r)); }
    [[nodiscard]] static auto le(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Le, std::move(l), std::move(r)); }
    [[nodiscard]] static auto gt(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Gt, std::move(l), std::move(r)); }
    [[nodiscard]] static auto ge(std::unique_ptr<Expr> l, std::unique_ptr<Expr> r)
        -> std::unique_ptr<Condition> { return atom(Op::Ge, std::move(l), std::move(r)); }

    // ── Structural helpers ─────────────────────────────────────────────────

    [[nodiscard]] auto is_atom() const -> bool {
        switch (op) {
            case Op::Eq: case Op::Ne: case Op::Lt:
            case Op::Le: case Op::Gt: case Op::Ge: return true;
            default: return false;
        }
    }

    [[nodiscard]] auto clone() const -> std::unique_ptr<Condition> {
        auto c = std::make_unique<Condition>();
        c->op = op;
        if (lhs) c->lhs = lhs->clone();
        if (rhs) c->rhs = rhs->clone();
        if (sub) c->sub = sub->clone();
        for (auto& ch : children) c->children.push_back(ch->clone());
        return c;
    }

    // Sorted list of distinct variable names occurring in the condition.
    [[nodiscard]] auto free_variables() const -> std::vector<std::string> {
        std::vector<std::string> out;
        std::function<void(const Condition&)> walk = [&](const Condition& c) {
            switch (c.op) {
                case Condition::Op::True:
                case Condition::Op::False: break;
                case Condition::Op::Not: walk(*c.sub); break;
                case Condition::Op::And:
                case Condition::Op::Or:
                    for (auto& ch : c.children) walk(*ch);
                    break;
                default:
                    for (auto& v : c.lhs->free_variables())
                        if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
                    for (auto& v : c.rhs->free_variables())
                        if (std::find(out.begin(), out.end(), v) == out.end()) out.push_back(v);
            }
        };
        walk(*this);
        std::sort(out.begin(), out.end());
        return out;
    }

    // Implemented in <algebra/condition_detail.hpp>.
    [[nodiscard]] auto print() const -> std::string;
};

// ── Public API ─────────────────────────────────────────────────────────────────

// Normalize to negation normal form: Not pushed to the atoms (De Morgan,
// double-negation elimination, atom flipping Eq<->Ne, Lt<->Ge, Le<->Gt).
// Idempotent; the result contains no Not node.
[[nodiscard]] inline auto to_nnf(std::unique_ptr<Condition> c)
    -> std::unique_ptr<Condition>;

// Evaluate a condition under a full valuation (variable -> integer).
// nullopt when any atom still has an unbound variable; the result is the
// condition's truth value when all its atoms evaluate.
[[nodiscard]] inline auto evaluate_condition(const Condition& c,
                                             const std::map<std::string, std::int64_t>& val)
    -> std::optional<bool>;

} // namespace algebra

#include <algebra/condition_detail.hpp>
