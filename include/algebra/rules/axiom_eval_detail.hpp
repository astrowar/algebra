#pragma once
// ── Axiom evaluation internals (house precedent: equality/equality_detail.hpp) ─
// Shared pieces of the Batch B derivations (rules/axiom_eval.hpp): the tri-state
// domain gate, the small tree helpers, and the evaluation context threaded
// through the recursive literal evaluator. INTERNAL module header — users reach
// everything through the public umbrella; nothing here is API.
//
// Split per concern (PLANO_DIVISAO_ARQUIVOS.md — every TU stays under the
// 200-line contract):
//   axiom_eval_detail.hpp   this file: types + declarations
//   axiom_eval_domain.cpp   app1 / num_of / eval_tri (the domain gate)
//   axiom_eval_literal.cpp  eval_call / unfold_calls / eval_recurrence
//   axiom_eval_expand.cpp   expand_recurrence / derive_shift_quotient

#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/numeric/num_value.hpp>
#include <algebra/rules/axiom_eval.hpp>

#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace axeval {

// Tri-state truth over CLOSED numeric condition trees: True/False when every
// atom evaluates to a valid comparison, Unknown otherwise (poisoned leaf,
// complex side, unverifiable atom). Unknown never masquerades as False — both
// refuse to fire, but only False carries the "outside the domain" story.
enum class Tri { True, False, Unknown };

// Single-argument application (initializer_list copies UExpr — a move-only
// tree needs the explicit vector route, same as rules/definitions.cpp).
[[nodiscard]] auto app1(const std::string& fn, UExpr a) -> UExpr;

// N() wrapped as an option: nullopt on poison (unbound variable, overflow,
// domain error). Callers that care test the option, never guess.
[[nodiscard]] auto num_of(const Expr& e) -> std::optional<NumValue>;

// Evaluates a (already instantiated) domain condition: atoms compare closed
// numerics through the captured bindings; connectives combine tri-state.
[[nodiscard]] auto eval_tri(const Condition& c, const Bindings& bound) -> Tri;

// State threaded through one literal evaluation: the bundle, its budget, and
// the firing counter (reported, never silently spent).
struct EvalCtx {
    const FunctionAxioms* fa = nullptr;
    AxiomEvalBudget       budget;
    int                   fires = 0;
    std::vector<std::string> fired_ids;   // provenance of every firing so far
};

// Compiles one axiom's lhs into a matchable Pattern whose captures are exactly
// its free variables — the idiom every derivation site used to spell out (and
// once got WRONG by calling free_variables() twice: two temporaries, iterators
// that never meet). ONE vector, ONE set, ONE pattern.
[[nodiscard]] auto compile_lhs(const Axiom& a) -> Pattern;

// Instantiates one axiom's rhs against a successful match: captures are exactly
// the pattern's declared variables (lhs free vars); any other symbol stays
// literal — universally quantified over the domain, never bound by accident.
[[nodiscard]] auto instantiate_rhs(const Axiom& a, const Pattern& pat,
                                   const MatchResult& m) -> UExpr;

// One unfolding step on an f-call node (defined in axiom_eval_literal.cpp).
[[nodiscard]] auto eval_call(EvalCtx& ctx, const Expr& call, int depth)
    -> AxiomEvalResult;

} // namespace axeval
} // namespace detail
} // namespace algebra