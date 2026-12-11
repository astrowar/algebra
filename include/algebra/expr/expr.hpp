#pragma once
// ── Expression tree ───────────────────────────────────────────────────────────
// Expr is a move-only expression tree. Numeric type is a property of each
// Number leaf (NumValue: Int / Rational / Real), not of the tree — a single
// tree may mix kinds (e.g. 1 + 3.14). Leaves are Number / Variable; internal
// nodes are unary Neg, binary Add/Sub/Mul/Div/Pow, or variadic
// Apply(name, args...).
//
// This header carries the tree SHAPE and the trivial accessors/predicates;
// every body with real work (destructor, factories, clone, walks, printing)
// lives in src/expr/expr_ops.cpp so TUs including this file pay for
// declarations only. Refusal contract: factories return a null UExpr rather
// than fabricating a node.
//

#include <algebra/core/limits.hpp>
#include <algebra/expr/expr_core.hpp>
#include <algebra/expr/symbol_store.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

class Expr {
public:

    enum class Op : uint8_t { Number, Variable, Neg, Add, Sub, Mul, Div, Pow, Apply };

    Op            op    = Op::Number;
    UExpr lhs;
    UExpr rhs;

    struct Extra {
        NumValue num;
        // The leaf's symbol identity (TODO_PRIORITARIO.md P4, id revision):
        // a 32-bit id into the symbol table — the "context" that owns every
        // name's memory (symbol_store.hpp). The node stores NO name container
        // and NO borrowed pointer: clone/rebuild share ids trivially and no
        // tree can dangle. kNoSymbol means unnamed (a Number leaf); written
        // once at construction, never mutated afterwards.
        SymbolId sym = kNoSymbol;
        std::vector<UExpr> args;
        Extra() = default;
    };
    std::unique_ptr<Extra> extra;


    // Bodies live in expr_ops.cpp (one TU, not per includer): materializing
    // Extra on demand, id decode, empty-object singletons.
    NumValue& num();
    const NumValue& num() const;
    // Read-only access to the leaf's SYMBOL ID (fast path: matchers and
    // canonical keys should compare ids, not names). name() decodes through
    // the symbol table for presentation/key-building code.
    [[nodiscard]] SymbolId sym_id() const;
    // Decoded name (empty view when unnamed). For comparisons prefer ids or
    // the SameVar()/name_eq() helpers.
    [[nodiscard]] std::string_view name() const;
    std::vector<UExpr>& args();
    const std::vector<UExpr>& args() const;



    Expr() = default;
    Expr(Expr&&) noexcept = default;
    Expr& operator=(Expr&&) noexcept = default;
    Expr(const Expr&) = delete;
    Expr& operator=(const Expr&) = delete;

    // Iterative destruction (defined in expr_ops.cpp): the implicit member-wise
    // version would chain one frame per level and overflow the stack on deep
    // trees.
    ~Expr();

    // ── Factories (defined in expr_ops.cpp) ────────────────────────────────

    [[nodiscard]] static auto number(NumValue v) -> UExpr;

    [[nodiscard]] static auto number_int(std::int64_t v) -> UExpr;
    [[nodiscard]] static auto number_rational(Rational v) -> UExpr;
    [[nodiscard]] static auto number_real(double v) -> UExpr;

    // n must be stable storage owned by the caller/context (route runtime-
    // built identifiers through intern_name()). A null result is the refusal
    // shape parse() uses for malformed input — never a mangled name.
    [[nodiscard]] static auto variable(std::string_view n) -> UExpr;

    [[nodiscard]] static auto neg(UExpr operand) -> UExpr;
    [[nodiscard]] static auto add(UExpr l, UExpr r) -> UExpr;
    [[nodiscard]] static auto sub(UExpr l, UExpr r) -> UExpr;
    [[nodiscard]] static auto mul(UExpr l, UExpr r) -> UExpr;
    [[nodiscard]] static auto div(UExpr l, UExpr r) -> UExpr;
    [[nodiscard]] static auto pow(UExpr base, UExpr exp) -> UExpr;

    // Function application: name(arg1, arg2, ..., argN). Null result iff the
    // name cannot be interned or the children list refuses the transfer.
    [[nodiscard]] static auto apply(std::string_view name,
                                    std::vector<UExpr> a) -> UExpr;

    // Shell: a fresh node with n's SHAPE — its op plus the leaf payload
    // (number value / symbol id), NO children. Rebuild passes start from a
    // shell and fill lhs/rhs/args themselves; this is what keeps Extra an
    // implementation detail of THIS module — no other TU touches it.
    [[nodiscard]] static auto shell(const Expr& n) -> UExpr;

    // Single-argument application — the shape most of the tree builds (every
    // unary fold, every axiom call). An initializer_list would COPY the UExpr
    // (move-only), so each module grew its own vector+push_back lambda; this
    // is the ONE builder they now share.
    [[nodiscard]] static auto app1(std::string_view name, UExpr a) -> UExpr;

    // ── Evaluation / printing (defined in expr_ops.cpp) ────────────────────

    // Evaluates the tree to a single promoted NumValue. Mathematical
    // constants (pi, e) evaluate to Real values; transcendentals require a
    // Real argument. Throws on unbound variables or domain errors.
    [[nodiscard]] auto evaluate() const -> NumValue;

    [[nodiscard]] auto print() const -> std::string;
    [[nodiscard]] auto short_print(int max_depth = 2) const -> std::string;

    // ── Structural helpers ─────────────────────────────────────────────────

    [[nodiscard]] auto is_number(const NumValue& v) const -> bool;
    [[nodiscard]] auto is_zero() const -> bool;
    [[nodiscard]] auto is_one() const -> bool;
    [[nodiscard]] auto is_neg_one() const -> bool;
    [[nodiscard]] auto is_var(std::string_view n) const -> bool;
    // Opaque handle to this node's identity when it IS a Variable, else an
    // invalid Var. External code should steer its logic through Var/SameVar —
    // decoded names are presentation (see symbol_store.hpp for the indexed-
    // variable roadmap: X[i,j] keeps the same handle semantics).
    [[nodiscard]] auto as_var() const -> Var;

    // Sorted list of distinct variable names occurring in the tree (iterative,
    // stack-safe on deep trees).
    [[nodiscard]] auto free_variables() const -> std::vector<std::string>;

    // Iterative (stack-safe) deep copy — same reason as the destructor.
    [[nodiscard]] auto clone() const -> UExpr;

    // True when the tree is deeper than the recursive passes can safely walk;
    // entry points ask this once and refuse instead of running the stack out.
    [[nodiscard]] auto too_deep(int cap = kMaxTransformDepth) const -> bool;

    // Longest root-to-leaf path (1 for a leaf), capped at kMaxReportedDepth.
    [[nodiscard]] auto depth() const -> int;

private:
    // ── INTERNAL plumbing (not API — free to change) ───────────────────────
    // THE move funnel for this node's children (TODO_PRIORITARIO.md P3):
    // ownership transfers ONE CHILD AT A TIME instead of assigning whole
    // containers — backend-agnostic (today std::vector; a bounded ETL/pool
    // children list swaps in HERE, not across the call sites). Only the
    // factories in expr_ops.cpp may call it; capacity overflow becomes an
    // honest refusal at this single point.
    [[nodiscard]] auto adopt_children(std::vector<UExpr>&& children) -> bool;

};

// ── N(): the numeric version of a closed expression ─────────────────────────
// The closest NumValue, never an error where a value exists: pi/e and
// irrational square roots promote to Real (N(sqrt(5)) = 2.236...), while
// anything exactly representable stays exact (N(sqrt(4)) = 2, N(1/3+1/6) =
// 1/2). This is the ONLY place floating point enters on purpose — until N()
// (or evaluate()) is invoked, the tree keeps its closest representation and
// sqrt(2)/sqrt(2) is exactly 1, never 1.000001. Unbound variables and domain
// errors yield a poison value (ok() == false), never a fabricated number.
// The single-letter name is the mathematical notation, on purpose: N(e).
[[nodiscard]] auto N(const Expr& e) -> NumValue;

// ── Symbol-identity helpers (TODO_PRIORITARIO.md P4) ─────────────────────────
// SameVar(a, b): both nodes are Variables AND carry the same symbol id —
// identity comparison in O(1), no name decoding, no string temporaries.
// This is THE way to ask "same variable?"; plain == on decoded names is the
// slow path reserved for diagnostics and key building.
[[nodiscard]] auto SameVar(const Expr& a, const Expr& b) -> bool;

} // namespace algebra
#include <algebra/expr/expr_print.hpp>