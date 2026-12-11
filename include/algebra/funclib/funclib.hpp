#pragma once
// ── Function registry (U_SUBSTITUTION.md §6) ─────────────────────────────────
// The single table that knows which functions exist: name → kind + rule hooks.
// Modules consult it instead of scattering `"sin"`/`"cos"`/… string literals;
// adding a function is (mostly) ONE row here, not edits across strategies.
//
// Size discipline (same as the integration engine): a plain array of rows with
// function-pointer hooks — no virtuals, no RTTI, no std::function. Rows carry
// two optional rules:
//
//   anti_composed(g)  chain-rule reversal for u-substitution: F(g) such that
//                     d/dx F(g(x)) = f(g(x))·g'(x). Null ⇒ the engine cannot
//                     antidifferentiate the composite family yet.
//
//   integrate_self(x) direct rule ∫ f(x) dx for inner == x (the variable);
//                     null ⇒ no direct rule. Callers check their own
//                     preconditions (e.g. that x really is the variable).
//
// Construction strings live HERE only; consumers pass around Kind / Entry*.
#include <algebra/expr/expr.hpp>

#include <algebra/expr/symbol_store.hpp>

#include <string_view>

namespace algebra::funclib {

enum class Kind : unsigned char {
    Unknown,
    Exp,
    Log,
    Sin,
    Cos,
    Tan,
    Cot,
    Sec,
    Csc,
    Atan,
    Asin,
    Acos,
    Sinh,
    Cosh,
    Tanh,
    Sqrt,
    Asinh,
    Acosh,
    Atanh,
    // Primitive unaries the modules already knew by name — promoted HERE so
    // the registry stays the single owner of name→kind (H1 audit, 2026-12):
    // dispatch sites compare KINDS, never string literals. They carry no
    // anti-derivative/integration hooks and no parity row yet; family_of maps
    // them to Other (no probe runs — behaviour identical, ownership clearer).
    Fact,
    Abs,
    Sign,
    Floor,
    Ceil,
};

// Mathematical symmetry metadata: the parity of a known function. Consumers
// that need a STRICTER subset than parity (e.g. domain-restricted folds such
// as asin(-x)) enumerate kinds explicitly — parity is knowledge, not licence.
enum class Parity : unsigned char {
    None,
    Odd,   // f(-x) = -f(x) wherever defined
    Even,  // f(-x) =  f(x) wherever defined
};

// Rule families: the mathematical neighbourhood a known function belongs to.
// This is the extension point for rule organization — each family's rewrite
// knowledge lives in its own rules/ TU (trig, hyperbolic, exp/log, …) and the
// simplify dispatch consults it by family, so every module that walks Apply
// nodes reaches the same rules. Adding a family (e.g. special functions such
// as Gamma/factorial with knots like f(1) and recurrences like f(x)=x·f(x-1))
// is ONE enum value + ONE rules file + ONE dispatch line — see
// <algebra/rules/rules.hpp> for the recipe.
enum class Family : unsigned char {
    Other,     // unknown, or no family knowledge yet (sqrt falls here today)
    Trig,      // sin cos tan cot sec csc asin acos atan
    Hyper,     // sinh cosh tanh asinh acosh atanh
    ExpLog,    // exp log — the inverse pair and their knots
};

struct Entry {
    std::string_view name = {};
    Kind kind = Kind::Unknown;
    UExpr (*anti_composed)(const Expr& g) = nullptr;
    UExpr (*integrate_self)(const Expr& x) = nullptr;
    Parity parity = Parity::None;
};

// The row for `name`, or nullptr for an unknown function. Linear scan over a
// compact table — cheaper than any hash for ~20 entries, allocation-free.
[[nodiscard]] auto lookup(std::string_view name) -> const Entry*;

[[nodiscard]] auto kind_of(std::string_view name) -> Kind;

// Mathematical parity of a kind (Parity::None for Unknown and for functions
// with no symmetry: exp, log, sqrt, acos, acosh).
[[nodiscard]] auto parity_of(Kind k) -> Parity;

// The rule family of a kind (Family::Other for Unknown and kindless nodes).
[[nodiscard]] auto family_of(Kind k) -> Family;

// The canonical name of a known kind ("" for Kind::Unknown), so consumers can
// build result nodes without holding string literals of their own.
[[nodiscard]] auto name_of(Kind k) -> std::string_view;

[[nodiscard]] auto known(std::string_view name) -> bool;

// ── Identity dispatch (the CORE holds no text) ───────────────────────────────
// Text comparison is the boundary's business; inside the tree, function identity
// is a SymbolId. These three resolve a kind to its interned id ONCE (lazily —
// interning order varies per process, so an id is never hard-coded here) and
// afterwards every check is an integer compare.
//
//   id_of(k)      -> the interned id of the kind's canonical name, kNoSymbol when
//                    the registry REFUSES it (tiny ALGEBRA_SYMBOL_CAPACITY budgets).
//   kind_of(id)   -> Kind for an id, Unknown for kNoSymbol/unseen ids.
//   is_call(e, k) -> e is Apply(k)(...)  [op + id, no decode, no memcmp]
//
// Cache lives in a fixed array of one SymbolId per Kind (no container, no heap,
// single-threaded contract like the registry itself). Lookup cost stays a scan of
// <= kKindCount INTEGER compares — deliberately not a dense id->Kind table, which
// would cost bytes per interned symbol on the embedded target.
inline constexpr auto kKindCount = std::size_t{static_cast<unsigned>(Kind::Ceil) + 1u};
[[nodiscard]] auto id_of(Kind k) -> SymbolId;
[[nodiscard]] auto kind_of(SymbolId id) -> Kind;
[[nodiscard]] auto is_call(const Expr& e, Kind k) -> bool;

// Warm the STANDARD VOCABULARY: intern every known function name, the reserved constants
// (pi/e/i) and the operator-shaped names (conj/re/im) ONCE, so after this call every
// dispatch is an integer compare against a static id table. Idempotent and cheap; the
// application may call it at boot (ESP32 `setup()`), before the first expression exists --
// otherwise the first dispatch does it lazily by itself.
//
// Returns how many of them could NOT be resolved (kNoSymbol = registry refusal). Zero on
// any normal build; non-zero only under a deliberately tiny ALGEBRA_SYMBOL_CAPACITY, where
// it says "this budget cannot hold the whole vocabulary" instead of pretending it can.
// Callers keep working: an unresolved kind simply never matches a node.
[[nodiscard]] auto warm_standard_vocabulary() -> std::size_t;

} // namespace algebra::funclib