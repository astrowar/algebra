#pragma once
// ── Expression tree — core (constants + forward declaration) ─────────────────
// The reserved mathematical constants and the Expr forward declaration.
// Shared by expr.hpp, expr_eval.hpp, and expr_print.hpp (split of the former
// single expr.hpp).
//
// Numeric types live on the LEAVES, not the tree: each Number node holds a
// NumValue (Int / Rational / Real, see <algebra/numeric.hpp>), so a single
// tree may mix kinds (e.g. 1 + 3.14). The tree itself is not templated.

#include <algebra/numeric/numeric.hpp>
#include <algebra/expr/symbol_store.hpp>

#include <memory>
#include <string>
#include <string_view>

namespace algebra {

namespace detail {
namespace text {
class Sink;   // defined in core/text_sink.hpp; the printer signatures below only
              // need the name, so every expr.hpp consumer stops paying for the
              // text backend's header (TODO_PRIORITARIO.md P1: thin surface).
}  // namespace text
}  // namespace detail

// Reserved mathematical constants (Phase 5, spec §4): the parser reads them
// as ordinary Variable nodes by convention; this predicate distinguishes
// them from free variables for evaluation and differentiation. They still
// appear in free_variables() — callers that bind symbols must treat them as
// unbindable.
[[nodiscard]] auto is_math_constant(std::string_view n) -> bool;

// Identity dispatch for the same three names: inside the tree a constant IS its
// SymbolId, so core paths compare integers instead of decoding text and running
// memcmp chains (this header's string form stays for callers that only have a name —
// the boundary side). THIS file owns the literals; consumers never repeat them.
//   const_id(c)     -> interned id, kNoSymbol when the registry refuses it
//   math_const_of() -> which constant an id is (None for anything else)
enum class MathConst : unsigned char { None, Pi, E, I };
[[nodiscard]] auto const_id(MathConst c) -> SymbolId;
// The canonical name of a constant ("" for None): the literals live HERE, so a module that
// has to BUILD a constant node asks for its name instead of repeating "pi"/"i".
[[nodiscard]] auto const_name(MathConst c) -> std::string_view;
[[nodiscard]] auto math_const_of(SymbolId id) -> MathConst;

// Same story for the three OPERATOR-shaped names the evaluator folds (conj/re/im).
// They are deliberately NOT funclib rows: `funclib::known()` feeds the rule/axiom
// machinery, and marking them "known functions" would change rewriting behaviour.
// They are unary operators, so they get their own identity table here instead.
enum class CoreOp : unsigned char { None, Conj, Re, Im };
[[nodiscard]] auto core_op_id(CoreOp c) -> SymbolId;
[[nodiscard]] auto core_op_of(SymbolId id) -> CoreOp;

class Expr;

// Every Expr is heap-owned by exactly one parent node, so this handle appears
// in nearly every signature in the library. unique_ptr<T> instantiates with T
// incomplete, so the alias is usable anywhere Expr is merely declared.
using UExpr = std::unique_ptr<Expr>;

// Implemented in <algebra/expr_eval.hpp> / <algebra/expr_print.hpp>, which
// are pulled in at the bottom of <algebra/expr.hpp> (after Expr is complete).
namespace detail {
namespace expr {
// No defaults here: <algebra/expr_eval.hpp> owns them (a parameter may carry
// a default argument in exactly one declaration).
[[nodiscard]] auto evaluate_impl(const Expr&, std::string*, bool /*numeric_mode*/) -> NumValue;
auto print_into_impl(text::Sink& os, const Expr& n, int parent_prec, int depth, int max_depth) -> void;
}  // namespace expr
}  // namespace detail

} // namespace algebra
